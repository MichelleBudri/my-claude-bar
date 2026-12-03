// ClaudeBar for Windows · (c) 2026 Emilly Budri · MIT License · https://github.com/MichelleBudri/my-claude-bar
#include "app.h"

#include <objbase.h>
#include <shellapi.h>

#include <cstdio>

namespace {

constexpr wchar_t kWindowClass[] = L"ClaudeBarWindows";
constexpr wchar_t kMutexName[] = L"Local\\ClaudeBarWindows";
constexpr wchar_t kRunKey[] = L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";
constexpr wchar_t kRunValue[] = L"ClaudeBar";
constexpr wchar_t kProjectUrl[] = L"https://github.com/MichelleBudri/my-claude-bar";

constexpr UINT kMsgTray = WM_APP + 1;
constexpr UINT kMsgResult = WM_APP + 2;
constexpr UINT_PTR kTimerRefresh = 1;
constexpr UINT_PTR kTimerResume = 2;
constexpr UINT kRefreshMs = 120 * 1000;  // same pace as the macOS app

enum : UINT { kCmdRefresh = 100, kCmdStartup, kCmdAbout, kCmdQuit, kCmdInfo };

HWND g_window = nullptr;
UINT g_taskbarCreated = 0;
HICON g_icon = nullptr;
bool g_trayAdded = false;
bool g_fetching = false;
std::wstring g_usageFile;

FetchResult g_last;
bool g_hasResult = false;
bool g_hasUsage = false;
Usage g_usage;
int64_t g_updatedAt = 0;

// ---------------------------------------------------------------- state

IconState CurrentIconState() {
    IconState state;
    if (g_hasUsage && g_usage.session.present && g_last.error == FetchError::None) {
        state.kind = IconState::Value;
        state.percent = g_usage.session.percent;
    } else if (g_hasResult && g_last.error != FetchError::None) {
        state.kind = IconState::Error;
    }
    return state;
}

int IconSize() {
    UINT dpi = g_window ? GetDpiForWindow(g_window) : GetDpiForSystem();
    return GetSystemMetricsForDpi(SM_CXSMICON, dpi ? dpi : 96);
}

std::wstring Tooltip() {
    std::wstring tip = L"ClaudeBar";
    if (g_hasResult && g_last.error != FetchError::None) return tip + L"\n" + ErrorText(g_last);
    if (!g_hasUsage) return tip + L"\n" + T(L"Carregando…", L"Loading…");
    if (g_usage.session.present) tip += Format(T(L"\nSessão: %d%%", L"\nSession: %d%%"), g_usage.session.percent);
    if (g_usage.weekly.present) tip += Format(T(L"\nSemanal: %d%%", L"\nWeekly: %d%%"), g_usage.weekly.percent);
    return tip.substr(0, 127);
}

void UpdateTray(DWORD message) {
    HICON icon = MakeIcon(RenderIcon(CurrentIconState(), IconSize(), TaskbarIsLight()), IconSize());
    NOTIFYICONDATAW data{};
    data.cbSize = sizeof(data);
    data.hWnd = g_window;
    data.uID = 1;
    data.uFlags = NIF_ICON | NIF_TIP | NIF_MESSAGE | NIF_SHOWTIP;
    data.uCallbackMessage = kMsgTray;
    data.hIcon = icon;
    std::wstring tip = Tooltip();
    wcsncpy_s(data.szTip, tip.c_str(), _TRUNCATE);
    bool ok = Shell_NotifyIconW(message, &data) != FALSE;
    if (message == NIM_ADD && ok) {
        data.uVersion = NOTIFYICON_VERSION_4;
        Shell_NotifyIconW(NIM_SETVERSION, &data);
        g_trayAdded = true;
    }
    if (g_icon) DestroyIcon(g_icon);
    g_icon = icon;
}

void RefreshTray() { UpdateTray(g_trayAdded ? NIM_MODIFY : NIM_ADD); }

DWORD WINAPI FetchThread(void*) {
    FetchResult* result = new FetchResult(FetchUsage(g_usageFile));
    if (!PostMessageW(g_window, kMsgResult, 0, reinterpret_cast<LPARAM>(result))) delete result;
    return 0;
}

void Refresh() {
    if (g_fetching) return;
    g_fetching = true;
    HANDLE thread = CreateThread(nullptr, 0, FetchThread, nullptr, 0, nullptr);
    if (thread) CloseHandle(thread);
    else g_fetching = false;
}

void OnResult(FetchResult* result) {
    g_fetching = false;
    g_last = *result;
    g_hasResult = true;
    if (result->error == FetchError::None) {
        g_usage = result->usage;
        g_hasUsage = true;
        g_updatedAt = NowUnix();
    }
    delete result;
    RefreshTray();
}

// ---------------------------------------------------------------- start with Windows

std::wstring ExePath() {
    wchar_t path[MAX_PATH];
    DWORD n = GetModuleFileNameW(nullptr, path, MAX_PATH);
    return std::wstring(path, n);
}

bool StartsWithWindows() {
    wchar_t value[MAX_PATH * 2];
    DWORD size = sizeof(value);
    if (RegGetValueW(HKEY_CURRENT_USER, kRunKey, kRunValue, RRF_RT_REG_SZ, nullptr, value, &size) != ERROR_SUCCESS) return false;
    return std::wstring(value) == L"\"" + ExePath() + L"\"";
}

void SetStartsWithWindows(bool on) {
    HKEY key;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, kRunKey, 0, KEY_SET_VALUE, &key) != ERROR_SUCCESS) return;
    if (on) {
        std::wstring cmd = L"\"" + ExePath() + L"\"";
        RegSetValueExW(key, kRunValue, 0, REG_SZ, reinterpret_cast<const BYTE*>(cmd.c_str()),
                       static_cast<DWORD>((cmd.size() + 1) * sizeof(wchar_t)));
    } else {
        RegDeleteValueW(key, kRunValue);
    }
    RegCloseKey(key);
}

// ---------------------------------------------------------------- menu

void AddInfo(HMENU menu, const std::wstring& text, Level level, std::vector<HBITMAP>& bitmaps) {
    AppendMenuW(menu, MF_STRING, kCmdInfo, text.c_str());
    if (level == Level::Normal) return;
    int size = GetSystemMetricsForDpi(SM_CXMENUCHECK, GetDpiForWindow(g_window));
    HBITMAP dot = MakeMenuBitmap(RenderDot(level, size), size);
    if (!dot) return;
    bitmaps.push_back(dot);
    MENUITEMINFOW info{};
    info.cbSize = sizeof(info);
    info.fMask = MIIM_BITMAP;
    info.hbmpItem = dot;
    SetMenuItemInfoW(menu, GetMenuItemCount(menu) - 1, TRUE, &info);
}

std::wstring WindowLine(const wchar_t* title, const UsageWindow& window) {
    std::wstring line = Format(L"%s: %d%%", title, window.percent);
    if (window.hasReset) line += L"  ·  " + ResetText(window.resetsAt, NowUnix());
    return line;
}

void ShowMenu(POINT at) {
    HMENU menu = CreatePopupMenu();
    std::vector<HBITMAP> bitmaps;
    if (g_hasResult && g_last.error != FetchError::None) AddInfo(menu, L"⚠  " + ErrorText(g_last), Level::Normal, bitmaps);
    if (g_hasUsage) {
        if (g_usage.session.present)
            AddInfo(menu, WindowLine(T(L"Sessão (5h)", L"Session (5h)"), g_usage.session), LevelFor(g_usage.session.percent), bitmaps);
        if (g_usage.weekly.present)
            AddInfo(menu, WindowLine(T(L"Semanal (7 dias)", L"Weekly (7 days)"), g_usage.weekly), LevelFor(g_usage.weekly.percent), bitmaps);
        AddInfo(menu, Format(T(L"Atualizado às %s", L"Updated at %s"), ClockText(g_updatedAt).c_str()), Level::Normal, bitmaps);
    } else if (!g_hasResult) {
        AddInfo(menu, T(L"Carregando…", L"Loading…"), Level::Normal, bitmaps);
    }
    AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(menu, MF_STRING | (g_fetching ? MF_GRAYED : 0), kCmdRefresh, T(L"Atualizar agora", L"Refresh now"));
    AppendMenuW(menu, MF_STRING | (StartsWithWindows() ? MF_CHECKED : 0), kCmdStartup, T(L"Iniciar com o Windows", L"Start with Windows"));
    AppendMenuW(menu, MF_STRING, kCmdAbout, T(L"Sobre o ClaudeBar", L"About ClaudeBar"));
    AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(menu, MF_STRING, kCmdQuit, T(L"Sair", L"Quit"));

    SetForegroundWindow(g_window);
    UINT flags = TPM_RIGHTBUTTON | TPM_RETURNCMD | TPM_NONOTIFY |
                 (GetSystemMetrics(SM_MENUDROPALIGNMENT) ? TPM_RIGHTALIGN : TPM_LEFTALIGN);
    UINT cmd = TrackPopupMenuEx(menu, flags, at.x, at.y, g_window, nullptr);
    PostMessageW(g_window, WM_NULL, 0, 0);
    DestroyMenu(menu);
    for (HBITMAP b : bitmaps) DeleteObject(b);

    switch (cmd) {
    case kCmdRefresh: Refresh(); break;
    case kCmdStartup: SetStartsWithWindows(!StartsWithWindows()); break;
    case kCmdAbout: ShellExecuteW(nullptr, L"open", kProjectUrl, nullptr, nullptr, SW_SHOWNORMAL); break;
    case kCmdQuit: DestroyWindow(g_window); break;
    }
}

// ---------------------------------------------------------------- window

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == g_taskbarCreated && g_taskbarCreated) {
        g_trayAdded = false;  // Explorer restarted: the icon is gone
        RefreshTray();
        return 0;
    }
    switch (msg) {
    case kMsgTray:
        switch (LOWORD(lp)) {
        case NIN_SELECT:
        case NIN_KEYSELECT:
        case WM_CONTEXTMENU: ShowMenu(POINT{static_cast<short>(LOWORD(wp)), static_cast<short>(HIWORD(wp))}); break;
        }
        return 0;
    case kMsgResult: OnResult(reinterpret_cast<FetchResult*>(lp)); return 0;
    case WM_TIMER:
        if (wp == kTimerResume) KillTimer(hwnd, kTimerResume);
        Refresh();
        return 0;
    case WM_POWERBROADCAST:
        // After sleep the network needs a moment; refresh a few seconds later.
        if (wp == PBT_APMRESUMEAUTOMATIC) SetTimer(hwnd, kTimerResume, 5000, nullptr);
        return TRUE;
    case WM_SETTINGCHANGE:
    case WM_DISPLAYCHANGE:
    case WM_DPICHANGED: RefreshTray(); return 0;
    case WM_DESTROY: {
        NOTIFYICONDATAW data{};
        data.cbSize = sizeof(data);
        data.hWnd = hwnd;
        data.uID = 1;
        Shell_NotifyIconW(NIM_DELETE, &data);
        PostQuitMessage(0);
        return 0;
    }
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

// ---------------------------------------------------------------- command line tools

void Print(const std::wstring& text) {
    static HANDLE out = nullptr;
    if (!out) {
        AttachConsole(ATTACH_PARENT_PROCESS);
        out = CreateFileW(L"CONOUT$", GENERIC_WRITE, FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr);
    }
    std::wstring line = text + L"\r\n";
    DWORD written = 0;
    if (out != INVALID_HANDLE_VALUE) WriteConsoleW(out, line.c_str(), static_cast<DWORD>(line.size()), &written, nullptr);
}

// Renders sample tray icons to PNG files: --icons <folder>
int ExportIcons(const std::wstring& folder) {
    CreateDirectoryW(folder.c_str(), nullptr);
    struct Sample { const wchar_t* name; IconState state; };
    const Sample samples[] = {
        {L"loading", {IconState::Loading, 0}}, {L"error", {IconState::Error, 0}},  {L"7", {IconState::Value, 7}},
        {L"42", {IconState::Value, 42}},       {L"67", {IconState::Value, 67}},     {L"93", {IconState::Value, 93}},
        {L"100", {IconState::Value, 100}},
    };
    int count = 0;
    for (int size : {16, 24, 32, 64}) {
        for (bool light : {false, true}) {
            for (const Sample& sample : samples) {
                std::wstring path = Format(L"%s\\%s-%s-%d.png", folder.c_str(), sample.name, light ? L"light" : L"dark", size);
                if (SavePng(RenderIcon(sample.state, size, light), size, path)) count++;
            }
        }
    }
    Print(Format(L"%d icons written to %s", count, folder.c_str()));
    return count == 4 * 2 * 7 ? 0 : 1;
}

// Self-test of the parts that do not need the network: --test
int SelfTest() {
    int failures = 0;
    auto check = [&](bool ok, const wchar_t* what) {
        if (!ok) failures++;
        Print(std::wstring(ok ? L"ok    " : L"FAIL  ") + what);
    };

    Json json;
    check(ParseJson("{\"a\":[1,2.5,-3e2],\"b\":{\"c\":\"x\\u00e9\\n\"},\"d\":null,\"e\":true}", json) &&
              json.Get(L"a")->items.size() == 3 && json.Get(L"a")->items[2].number == -300 &&
              json.Get(L"b")->Get(L"c")->text == L"xé\n" && json.Get(L"d")->type == Json::Null &&
              json.Get(L"e")->boolean,
          L"json: objects, arrays, numbers, escapes");
    check(!ParseJson("{\"a\":1,}", json) && !ParseJson("[1 2]", json) && !ParseJson("{\"a\"", json), L"json: rejects malformed input");

    int64_t t = 0;
    check(ParseIso8601(L"1970-01-01T00:00:00Z", t) && t == 0, L"iso8601: epoch");
    check(ParseIso8601(L"2026-12-03T18:30:00.123456+00:00", t) && t == 1796322600, L"iso8601: fraction and +00:00");
    check(ParseIso8601(L"2026-12-03T15:30:00-03:00", t) && t == 1796322600, L"iso8601: negative offset");
    check(!ParseIso8601(L"2026-12-03T18:30:00", t) && !ParseIso8601(L"yesterday", t), L"iso8601: rejects missing zone");

    Usage usage;
    check(ParseUsage("{\"five_hour\":{\"utilization\":37.4,\"resets_at\":\"2026-12-03T18:30:00+00:00\"},"
                     "\"seven_day\":{\"utilization\":80.6,\"resets_at\":null},\"seven_day_opus\":null}",
                     usage) &&
              usage.session.present && usage.session.percent == 37 && usage.session.hasReset &&
              usage.session.resetsAt == 1796322600 && usage.weekly.present && usage.weekly.percent == 81 &&
              !usage.weekly.hasReset,
          L"usage: five_hour and seven_day");
    check(!ParseUsage("{\"error\":\"nope\"}", usage), L"usage: rejects a response without windows");

    std::wstring token;
    int64_t expires = 0;
    check(ParseCredentials("{\"claudeAiOauth\":{\"accessToken\":\"abc\",\"expiresAt\":1796322600000}}", token, expires) &&
              token == L"abc" && expires == 1796322600000LL,
          L"credentials: token and expiry");
    check(!ParseCredentials("{}", token, expires), L"credentials: missing token");

    check(LevelFor(50) == Level::Normal && LevelFor(51) == Level::Warning && LevelFor(80) == Level::Warning &&
              LevelFor(81) == Level::Critical,
          L"levels: yellow above 50%, red above 80%");
    std::wstring en13 = ResetText(1000 + 13 * 60, 1000), en2h = ResetText(1000 + 2 * 3600 + 13 * 60, 1000);
    check(en13.find(L"13 min") != std::wstring::npos && en2h.find(L"2 h 13 min") != std::wstring::npos,
          L"reset text: minutes and hours");

    Print(failures ? Format(L"%d test(s) failed", failures) : std::wstring(L"all tests passed"));
    return failures ? 1 : 0;
}

}  // namespace

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int) {
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);

    int argc = 0;
    wchar_t** argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    std::wstring icons;
    bool test = false;
    for (int i = 1; i < argc; i++) {
        std::wstring arg = argv[i];
        if (arg == L"--test") test = true;
        else if (arg == L"--icons" && i + 1 < argc) icons = argv[++i];
        else if (arg == L"--usage" && i + 1 < argc) g_usageFile = argv[++i];
    }
    LocalFree(argv);

    if (!InitGraphics()) return 2;
    if (test || !icons.empty()) {
        int code = test ? SelfTest() : 0;
        if (!icons.empty()) code |= ExportIcons(icons);
        ShutdownGraphics();
        CoUninitialize();
        return code;
    }

    HANDLE mutex = CreateMutexW(nullptr, TRUE, kMutexName);
    if (GetLastError() == ERROR_ALREADY_EXISTS) return 0;  // already running

    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = WndProc;
    wc.hInstance = instance;
    wc.lpszClassName = kWindowClass;
    wc.hIcon = LoadIconW(instance, MAKEINTRESOURCEW(1));
    RegisterClassExW(&wc);
    // A hidden top-level window (not message-only) so it receives TaskbarCreated.
    g_window = CreateWindowExW(WS_EX_TOOLWINDOW, kWindowClass, L"ClaudeBar", WS_POPUP, 0, 0, 0, 0, nullptr, nullptr, instance, nullptr);
    if (!g_window) return 1;
    g_taskbarCreated = RegisterWindowMessageW(L"TaskbarCreated");
    ChangeWindowMessageFilterEx(g_window, g_taskbarCreated, MSGFLT_ALLOW, nullptr);

    RefreshTray();
    Refresh();
    SetTimer(g_window, kTimerRefresh, kRefreshMs, nullptr);

    MSG msg;
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    if (g_icon) DestroyIcon(g_icon);
    ShutdownGraphics();
    CoUninitialize();
    if (mutex) CloseHandle(mutex);
    return 0;
}
