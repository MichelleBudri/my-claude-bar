// ClaudeBar for Windows · (c) 2026 Emilly Budri · MIT License · https://github.com/MichelleBudri/my-claude-bar
#include "app.h"

#include <winhttp.h>

#include <cmath>

namespace {

constexpr wchar_t kHost[] = L"api.anthropic.com";
constexpr wchar_t kPath[] = L"/api/oauth/usage";
constexpr wchar_t kUserAgent[] = L"ClaudeBar-Windows/1.1.0";

bool ReadFileBytes(const std::wstring& path, std::string& out) {
    HANDLE h = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr,
                           OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) return false;
    LARGE_INTEGER size{};
    bool ok = GetFileSizeEx(h, &size) && size.QuadPart < (1 << 20);
    if (ok) {
        out.resize(static_cast<size_t>(size.QuadPart));
        DWORD read = 0;
        ok = out.empty() || (ReadFile(h, out.data(), static_cast<DWORD>(out.size()), &read, nullptr) && read == out.size());
    }
    CloseHandle(h);
    return ok;
}

std::wstring Env(const wchar_t* name) {
    wchar_t buffer[MAX_PATH];
    DWORD n = GetEnvironmentVariableW(name, buffer, MAX_PATH);
    return n > 0 && n < MAX_PATH ? std::wstring(buffer, n) : std::wstring();
}

// Days since 1970-01-01 for a proleptic Gregorian date (Howard Hinnant's algorithm).
int64_t DaysFromCivil(int64_t y, unsigned m, unsigned d) {
    y -= m <= 2;
    const int64_t era = (y >= 0 ? y : y - 399) / 400;
    const unsigned yoe = static_cast<unsigned>(y - era * 400);
    const unsigned doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
    const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097 + static_cast<int64_t>(doe) - 719468;
}

bool Digits(const std::wstring& s, size_t pos, size_t count, int& out) {
    if (pos + count > s.size()) return false;
    out = 0;
    for (size_t i = pos; i < pos + count; i++) {
        if (s[i] < L'0' || s[i] > L'9') return false;
        out = out * 10 + (s[i] - L'0');
    }
    return true;
}

bool ParseWindow(const Json* json, UsageWindow& out) {
    out = UsageWindow{};
    if (!json || json->type != Json::Object) return true;  // a missing window is not an error
    const Json* utilization = json->Get(L"utilization");
    if (!utilization || !utilization->IsNumber()) return true;
    out.present = true;
    out.percent = static_cast<int>(std::lround(utilization->number));
    const Json* reset = json->Get(L"resets_at");
    if (reset && reset->IsString()) out.hasReset = ParseIso8601(reset->text, out.resetsAt);
    return true;
}

SYSTEMTIME LocalTime(int64_t unix) {
    ULARGE_INTEGER value;
    value.QuadPart = static_cast<ULONGLONG>(unix) * 10000000ULL + 116444736000000000ULL;
    FILETIME utc{value.LowPart, value.HighPart};
    SYSTEMTIME st{}, local{};
    FileTimeToSystemTime(&utc, &st);
    SystemTimeToTzSpecificLocalTime(nullptr, &st, &local);
    return local;
}

std::wstring TimeOfDay(const SYSTEMTIME& st) {
    wchar_t buffer[64] = L"";
    GetTimeFormatEx(LOCALE_NAME_USER_DEFAULT, TIME_NOSECONDS, &st, nullptr, buffer, 64);
    return buffer;
}

}  // namespace

bool IsPortuguese() {
    static int cached = -1;
    if (cached < 0) cached = PRIMARYLANGID(GetUserDefaultUILanguage()) == LANG_PORTUGUESE ? 1 : 0;
    return cached == 1;
}

int64_t NowUnix() {
    FILETIME ft;
    GetSystemTimeAsFileTime(&ft);
    ULARGE_INTEGER value{{ft.dwLowDateTime, ft.dwHighDateTime}};
    return static_cast<int64_t>((value.QuadPart - 116444736000000000ULL) / 10000000ULL);
}

bool ParseIso8601(const std::wstring& s, int64_t& out) {
    int year, month, day, hour, minute, second;
    if (!Digits(s, 0, 4, year) || s.size() < 19 || s[4] != L'-' || !Digits(s, 5, 2, month) || s[7] != L'-' ||
        !Digits(s, 8, 2, day) || (s[10] != L'T' && s[10] != L't' && s[10] != L' ') || !Digits(s, 11, 2, hour) ||
        s[13] != L':' || !Digits(s, 14, 2, minute) || s[16] != L':' || !Digits(s, 17, 2, second))
        return false;
    if (month < 1 || month > 12 || day < 1 || day > 31 || hour > 23 || minute > 59 || second > 60) return false;
    size_t pos = 19;
    if (pos < s.size() && s[pos] == L'.') {
        pos++;
        while (pos < s.size() && s[pos] >= L'0' && s[pos] <= L'9') pos++;
    }
    int offset = 0;
    if (pos < s.size() && (s[pos] == L'Z' || s[pos] == L'z')) {
        pos++;
    } else if (pos < s.size() && (s[pos] == L'+' || s[pos] == L'-')) {
        int sign = s[pos] == L'-' ? -1 : 1, oh, om;
        if (!Digits(s, pos + 1, 2, oh)) return false;
        size_t mm = pos + 3;
        if (mm < s.size() && s[mm] == L':') mm++;
        if (!Digits(s, mm, 2, om)) return false;
        offset = sign * (oh * 3600 + om * 60);
        pos = mm + 2;
    } else {
        return false;  // a time without a zone is ambiguous
    }
    if (pos != s.size()) return false;
    out = DaysFromCivil(year, static_cast<unsigned>(month), static_cast<unsigned>(day)) * 86400 + hour * 3600 +
          minute * 60 + second - offset;
    return true;
}

Level LevelFor(int percent) {
    if (percent >= 81) return Level::Critical;
    if (percent >= 51) return Level::Warning;
    return Level::Normal;
}

bool ParseUsage(const std::string& utf8, Usage& out) {
    out = Usage{};
    Json json;
    if (!ParseJson(utf8, json) || json.type != Json::Object) return false;
    ParseWindow(json.Get(L"five_hour"), out.session);
    ParseWindow(json.Get(L"seven_day"), out.weekly);
    return out.session.present || out.weekly.present;
}

bool ParseCredentials(const std::string& utf8, std::wstring& token, int64_t& expiresAtMs) {
    Json json;
    if (!ParseJson(utf8, json)) return false;
    const Json* oauth = json.Get(L"claudeAiOauth");
    const Json* access = oauth ? oauth->Get(L"accessToken") : nullptr;
    if (!access || !access->IsString() || access->text.empty()) return false;
    token = access->text;
    const Json* expires = oauth->Get(L"expiresAt");
    expiresAtMs = expires && expires->IsNumber() ? static_cast<int64_t>(expires->number) : 0;
    return true;
}

std::wstring CredentialsPath() {
    std::wstring dir = Env(L"CLAUDE_CONFIG_DIR");
    if (dir.empty()) {
        std::wstring home = Env(L"USERPROFILE");
        if (home.empty()) return {};
        dir = home + L"\\.claude";
    }
    return dir + L"\\.credentials.json";
}

FetchResult FetchUsage(const std::wstring& usageFile) {
    FetchResult result;
    std::string body;

    if (!usageFile.empty()) {
        if (!ReadFileBytes(usageFile, body)) {
            result.error = FetchError::Network;
            return result;
        }
        result.status = 200;
    } else {
        std::string credentials;
        std::wstring token;
        int64_t expiresAtMs = 0;
        if (!ReadFileBytes(CredentialsPath(), credentials) || !ParseCredentials(credentials, token, expiresAtMs)) {
            result.error = FetchError::NotLoggedIn;
            return result;
        }
        // Expired tokens are renewed by Claude Code itself; refreshing here would rotate
        // the token and log Claude Code out.
        if (expiresAtMs > 0 && expiresAtMs / 1000 <= NowUnix()) {
            result.error = FetchError::TokenExpired;
            return result;
        }

        HINTERNET session = WinHttpOpen(kUserAgent, WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, WINHTTP_NO_PROXY_NAME,
                                        WINHTTP_NO_PROXY_BYPASS, 0);
        HINTERNET connect = session ? WinHttpConnect(session, kHost, INTERNET_DEFAULT_HTTPS_PORT, 0) : nullptr;
        HINTERNET request = connect ? WinHttpOpenRequest(connect, L"GET", kPath, nullptr, WINHTTP_NO_REFERER,
                                                         WINHTTP_DEFAULT_ACCEPT_TYPES, WINHTTP_FLAG_SECURE)
                                    : nullptr;
        bool ok = request != nullptr;
        if (ok) {
            WinHttpSetTimeouts(request, 10000, 10000, 20000, 20000);
            std::wstring headers = L"Authorization: Bearer " + token +
                                   L"\r\nanthropic-beta: oauth-2025-04-20\r\nAccept: application/json\r\n";
            ok = WinHttpSendRequest(request, headers.c_str(), static_cast<DWORD>(-1L), WINHTTP_NO_REQUEST_DATA, 0, 0, 0) &&
                 WinHttpReceiveResponse(request, nullptr);
        }
        SecureZeroMemory(token.data(), token.size() * sizeof(wchar_t));
        if (ok) {
            DWORD status = 0, size = sizeof(status);
            WinHttpQueryHeaders(request, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, WINHTTP_HEADER_NAME_BY_INDEX,
                                &status, &size, WINHTTP_NO_HEADER_INDEX);
            result.status = static_cast<int>(status);
            for (;;) {
                DWORD available = 0;
                if (!WinHttpQueryDataAvailable(request, &available) || available == 0) break;
                size_t old = body.size();
                if (old + available > (1 << 20)) break;
                body.resize(old + available);
                DWORD read = 0;
                if (!WinHttpReadData(request, body.data() + old, available, &read)) break;
                body.resize(old + read);
            }
        }
        if (request) WinHttpCloseHandle(request);
        if (connect) WinHttpCloseHandle(connect);
        if (session) WinHttpCloseHandle(session);
        if (!ok) {
            result.error = FetchError::Network;
            return result;
        }
    }

    if (result.status == 401) {
        result.error = FetchError::TokenExpired;
    } else if (result.status != 200) {
        result.error = FetchError::Http;
    } else if (!ParseUsage(body, result.usage)) {
        result.error = FetchError::BadResponse;
    }
    return result;
}

std::wstring ErrorText(const FetchResult& result) {
    switch (result.error) {
    case FetchError::None: return {};
    case FetchError::NotLoggedIn: return T(L"Faça login no Claude Code (claude) primeiro.", L"Log in to Claude Code (claude) first.");
    case FetchError::TokenExpired:
        return T(L"Token expirado: abra o Claude Code para renová-lo.", L"Token expired: open Claude Code to renew it.");
    case FetchError::Http: return Format(T(L"Erro HTTP %d", L"HTTP error %d"), result.status);
    case FetchError::Network: return T(L"Sem conexão com a internet.", L"No internet connection.");
    case FetchError::BadResponse: return T(L"Resposta inesperada do servidor.", L"Unexpected response from the server.");
    }
    return {};
}

std::wstring ResetText(int64_t resetsAt, int64_t now) {
    int64_t left = resetsAt - now;
    if (left <= 60) return T(L"renova em instantes", L"resets in a moment");
    int64_t minutes = (left + 59) / 60;
    if (minutes < 60) return Format(T(L"renova em %lld min", L"resets in %lld min"), minutes);
    if (minutes < 24 * 60) {
        int64_t h = minutes / 60, m = minutes % 60;
        if (m == 0) return Format(T(L"renova em %lld h", L"resets in %lld h"), h);
        return Format(T(L"renova em %lld h %lld min", L"resets in %lld h %lld min"), h, m);
    }
    SYSTEMTIME st = LocalTime(resetsAt);
    wchar_t day[32] = L"";
    GetDateFormatEx(LOCALE_NAME_USER_DEFAULT, 0, &st, L"ddd", day, 32, nullptr);
    return Format(T(L"renova %s %s", L"resets %s %s"), day, TimeOfDay(st).c_str());
}

std::wstring ClockText(int64_t when) { return TimeOfDay(LocalTime(when)); }
