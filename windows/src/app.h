// ClaudeBar for Windows · (c) 2026 Emilly Budri · MIT License · https://github.com/MichelleBudri/my-claude-bar
#pragma once

#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0A00
#endif

#include <windows.h>

#include <cstdint>
#include <string>
#include <utility>
#include <vector>

// ---------------------------------------------------------------- text

// Portuguese when Windows is in Portuguese, English otherwise.
bool IsPortuguese();
inline const wchar_t* T(const wchar_t* pt, const wchar_t* en) { return IsPortuguese() ? pt : en; }
std::wstring Widen(const std::string& utf8);
std::wstring Format(const wchar_t* format, ...);

// ---------------------------------------------------------------- json

struct Json {
    enum Type { Null, Bool, Number, String, Array, Object };
    Type type = Null;
    bool boolean = false;
    double number = 0;
    std::wstring text;
    std::vector<Json> items;
    std::vector<std::pair<std::wstring, Json>> fields;

    const Json* Get(const wchar_t* key) const;
    bool IsNumber() const { return type == Number; }
    bool IsString() const { return type == String; }
};

// Parses UTF-8 JSON. Returns false on malformed input.
bool ParseJson(const std::string& utf8, Json& out);

// ---------------------------------------------------------------- usage

// Seconds since 1970-01-01 UTC.
int64_t NowUnix();
// "2026-12-03T18:00:00.123+00:00" or "...Z" → seconds since 1970 (UTC).
bool ParseIso8601(const std::wstring& text, int64_t& out);

struct UsageWindow {
    bool present = false;
    int percent = 0;
    bool hasReset = false;
    int64_t resetsAt = 0;
};

struct Usage {
    UsageWindow session;  // five_hour
    UsageWindow weekly;   // seven_day
};

enum class Level { Normal, Warning, Critical };
Level LevelFor(int percent);

enum class FetchError { None, NotLoggedIn, TokenExpired, Http, Network, BadResponse };

struct FetchResult {
    FetchError error = FetchError::None;
    int status = 0;
    Usage usage;
};

// Reads the Claude Code OAuth token and asks the usage endpoint. Never refreshes the token.
// If usageFile is not empty, reads the response from that file instead (demos and tests).
FetchResult FetchUsage(const std::wstring& usageFile);
bool ParseUsage(const std::string& utf8, Usage& out);
bool ParseCredentials(const std::string& utf8, std::wstring& token, int64_t& expiresAtMs);
std::wstring CredentialsPath();
std::wstring ErrorText(const FetchResult& result);
// "resets in 2 h 13 min" / "resets Mon 14:00", relative to now.
std::wstring ResetText(int64_t resetsAt, int64_t now);
std::wstring ClockText(int64_t when);

// ---------------------------------------------------------------- drawing

struct IconState {
    enum Kind { Loading, Error, Value } kind = Loading;
    int percent = 0;
};

bool InitGraphics();
void ShutdownGraphics();
bool TaskbarIsLight();
// Premultiplied BGRA pixels, size × size, top-down.
std::vector<uint32_t> RenderIcon(const IconState& state, int size, bool lightTaskbar);
std::vector<uint32_t> RenderDot(Level level, int size);
HICON MakeIcon(const std::vector<uint32_t>& pixels, int size);
HBITMAP MakeMenuBitmap(const std::vector<uint32_t>& pixels, int size);
bool SavePng(const std::vector<uint32_t>& pixels, int size, const std::wstring& path);
