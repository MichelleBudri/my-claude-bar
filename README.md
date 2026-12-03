<div align="center">

<img src="assets/logo.svg" width="112" alt="ClaudeBar logo">

# ClaudeBar

**Your Claude usage, one glance away.**<br>
A tiny native app for the macOS menu bar and the Windows system tray that shows how much of your Claude plan you've used.

[![Build](https://img.shields.io/github/actions/workflow/status/MichelleBudri/my-claude-bar/build.yml?branch=main&style=for-the-badge&logo=github&label=build)](https://github.com/MichelleBudri/my-claude-bar/actions/workflows/build.yml)
[![Release](https://img.shields.io/github/v/release/MichelleBudri/my-claude-bar?style=for-the-badge&color=D97757)](https://github.com/MichelleBudri/my-claude-bar/releases/latest)
[![macOS 13+](https://img.shields.io/badge/macOS-13%2B-1C1C1E?style=for-the-badge&logo=apple&logoColor=white)](#install)
[![Windows 10+](https://img.shields.io/badge/Windows-10%2B-0078D4?style=for-the-badge&logo=windows&logoColor=white)](#windows)
[![Swift 5.9+](https://img.shields.io/badge/Swift-5.9%2B-F05138?style=for-the-badge&logo=swift&logoColor=white)](Package.swift)
[![License: MIT](https://img.shields.io/badge/license-MIT-D97757?style=for-the-badge)](LICENSE)

**English** · [Português](README.pt-BR.md)

[Features](#features) · [Install](#install) · [Windows](#windows) · [How it works](#how-it-works) · [Privacy](#privacy) · [Troubleshooting](#troubleshooting)

<br>

<img src="assets/preview.svg" width="760" alt="Animated preview: the menu bar item turns yellow above 50% and red above 80%">

</div>

<br>

<a id="features"></a>

## ✨ Features

<table>
<tr>
<td width="50%" valign="top">

### 👀 Always visible
Your 5-hour session usage sits in the menu bar next to a Claude-style starburst, so you don't need to open anything.

</td>
<td width="50%" valign="top">

### 🚦 Color by level
The item stays the default color up to 50%, turns **🟡 yellow** above 50% and **🔴 red** above 80%.

</td>
</tr>
<tr>
<td valign="top">

### 📊 Session + weekly
Click it to see the 5-hour **session** and the 7-day **weekly** limits, and when each one resets.

</td>
<td valign="top">

### 🔄 Always fresh
It refreshes every 2 minutes on its own and right after the computer wakes up. Press <kbd>⌘</kbd> <kbd>R</kbd> on macOS, or choose **Refresh now** on Windows.

</td>
</tr>
<tr>
<td valign="top">

### ⚡ Zero setup
It reuses the login you already have in Claude Code. You don't need an API key or any configuration.

</td>
<td valign="top">

### 🪶 Native and light
Pure Swift and SwiftUI on macOS, a single 340 KB executable on Windows. No dependencies, no window, and it can start when you log in.

</td>
</tr>
</table>

<a id="install"></a>

## 📦 Install

### 🍎 macOS

> [!NOTE]
> **Requirements:** macOS 13 (Ventura) or later · Xcode or the Command Line Tools (Swift 5.9+) · [Claude Code](https://claude.com/claude-code) installed and logged in

```bash
git clone https://github.com/MichelleBudri/my-claude-bar.git
cd my-claude-bar
make install
```

This builds `ClaudeBar.app`, copies it to `/Applications` and opens it. To start it automatically, turn on **Abrir ao iniciar sessão** (launch at login) in its menu.

<details>
<summary><b>All <code>make</code> commands</b></summary>
<br>

| Command | What it does |
|---|---|
| `make app` | Builds `build/ClaudeBar.app` |
| `make run` | Builds and opens the app from `build/` |
| `make install` | Builds and installs to `/Applications` |
| `make uninstall` | Quits the app and removes it from `/Applications` |
| `make clean` | Deletes build output |

</details>

> [!TIP]
> On macOS the menu text is in Brazilian Portuguese for now.

<a id="windows"></a>

### 🪟 Windows

> [!NOTE]
> **Requirements:** Windows 10 or 11, 64-bit · [Claude Code](https://claude.com/claude-code) installed and logged in

1. Download `ClaudeBar.exe` from the [latest release](https://github.com/MichelleBudri/my-claude-bar/releases/latest) and put it anywhere (for example `%LOCALAPPDATA%\Programs\ClaudeBar`).
2. Open it. The ClaudeBar icon shows up in the system tray, next to the clock: a ring around the Claude starburst that fills up as you use your 5-hour session, turning yellow above 50% and red above 80%. Hover over it to see the exact percentage. If you don't see it, click the <kbd>^</kbd> arrow and drag the icon onto the taskbar.
3. Click the icon for the menu. Turn on **Start with Windows** to open it automatically.

<p align="center"><img src="assets/windows-tray.png" width="620" alt="The tray icon on a dark and a light taskbar: the starburst while loading, then the ring at 42% in the default color, 67% in yellow and 93% in red"></p>

The menu follows the Windows language (English or Portuguese). The executable isn't code-signed, so the first time Windows SmartScreen may say it "protected your PC": click **More info → Run anyway**. It's built from this repository by the [build workflow](.github/workflows/build.yml).

<details>
<summary><b>Build it yourself</b></summary>
<br>

You only need [Zig](https://ziglang.org/download/) 0.17 (`winget install zig.zig`), which ships the C++ compiler and the Windows libraries.

```bat
windows\build.cmd
```

Or `sh windows/build.sh` in Git Bash or WSL. The program is written to `windows\dist\ClaudeBar.exe`.

| Command | What it does |
|---|---|
| `ClaudeBar.exe --test` | Runs the built-in tests (JSON, dates, levels) and exits |
| `ClaudeBar.exe --icons <folder>` | Saves sample tray icons as PNG and exits |
| `ClaudeBar.exe --usage <file.json>` | Shows the usage from a file instead of asking the server |

</details>

<a id="how-it-works"></a>

## ⚙️ How it works

```mermaid
sequenceDiagram
    autonumber
    participant Bar as ClaudeBar
    participant KC as macOS Keychain
    participant API as api.anthropic.com
    loop every 2 minutes
        Bar->>KC: read "Claude Code-credentials"
        KC-->>Bar: OAuth access token
        Bar->>API: GET /api/oauth/usage
        API-->>Bar: five_hour · seven_day
        Bar->>Bar: update percentage and color
    end
```

1. **Reads the token:** on macOS, ClaudeBar reads the OAuth token that Claude Code keeps in the Keychain, using `/usr/bin/security`. On Windows, Claude Code keeps it in `%USERPROFILE%\.claude\.credentials.json`, and ClaudeBar reads that file.
2. **Calls the usage endpoint:** it calls the same endpoint as Claude Code's `/usage` command.
3. **Shows two numbers:** from the response it shows `five_hour` (session) and `seven_day` (weekly), each with `utilization` (0-100) and `resets_at`.

ClaudeBar **never refreshes the token itself**. A refresh rotates the token, which would log Claude Code out. When the token expires, just open Claude Code and it renews it. On Windows, ClaudeBar checks the expiry date in the file first and doesn't even send an expired token.

> [!WARNING]
> The usage endpoint isn't officially documented by Anthropic and may change without notice.

<a id="privacy"></a>

## 🔒 Privacy

- **Where the token goes:** it's only ever sent to `api.anthropic.com`.
- **What the app stores:** no data is stored, logged or sent anywhere else. On Windows, the only thing written is the optional **Start with Windows** entry in the registry.
- **Access to credentials:** read-only; ClaudeBar never changes your Claude Code credentials.

<a id="troubleshooting"></a>

## 🩺 Troubleshooting

<details>
<summary><b>The menu bar shows <code>…</code></b></summary>
<br>
The first request is still loading. Wait a few seconds or press <kbd>⌘</kbd> <kbd>R</kbd>.
</details>

<details>
<summary><b><code>!</code> and "Faça login no Claude Code"</b></summary>
<br>
There are no Claude Code credentials in the Keychain. Run <code>claude</code> in a terminal and log in.
</details>

<details>
<summary><b><code>!</code> and "Token expirado"</b></summary>
<br>
The OAuth token expired. Open Claude Code and send any message so it renews the token, then press <kbd>⌘</kbd> <kbd>R</kbd>.
</details>

<details>
<summary><b><code>!</code> and "Erro HTTP 429" or "5xx"</b></summary>
<br>
Rate limit or a temporary server issue. ClaudeBar retries every 2 minutes on its own.
</details>

<details>
<summary><b>The icon doesn't show up</b></summary>
<br>
It may be hidden behind the MacBook notch. Quit some other menu bar apps and check that it's running with <code>pgrep -lx ClaudeBar</code>.
</details>

<details>
<summary><b>macOS asks for my Keychain password</b></summary>
<br>
Choose <b>Always Allow</b>. ClaudeBar only reads the item.
</details>

<details>
<summary><b>Windows: the icon doesn't show up</b></summary>
<br>
New tray icons often start in the overflow area. Click the <kbd>^</kbd> arrow next to the clock and drag ClaudeBar onto the taskbar, or turn it on in <b>Settings → Personalization → Taskbar → Other system tray icons</b>.
</details>

<details>
<summary><b>Windows: "Log in to Claude Code" but I'm logged in</b></summary>
<br>
ClaudeBar reads <code>%USERPROFILE%\.claude\.credentials.json</code>, or <code>%CLAUDE_CONFIG_DIR%\.credentials.json</code> if that variable is set. Check that the file exists for the same Windows user that runs ClaudeBar.
</details>

## 🗂️ Project structure

```
Sources/ClaudeBar/
├── ClaudeBarApp.swift      # Entry point, MenuBarExtra
├── UsageModel.swift        # App state and periodic refresh
├── UsageService.swift      # Keychain token + HTTP request
├── Usage.swift             # API response models
├── UsageLevel.swift        # 50% / 80% thresholds, colors, markers
├── MenuBarLabel.swift      # Icon + percentage in the menu bar
├── MenuContent.swift       # Menu items
└── ClaudeIcon.swift        # Starburst icon drawing
Resources/Info.plist        # App bundle metadata (no Dock icon)
assets/                     # README images
scripts/generate-assets.py  # Regenerates the README images
Makefile                    # Build, run, install
windows/
├── src/
│   ├── main.cpp            # Tray icon, menu, refresh timer, start with Windows
│   ├── usage.cpp           # Credentials file + WinHTTP request, reset times
│   ├── json.cpp            # Small JSON parser
│   ├── icon.cpp            # Tray icon drawing (Direct2D)
│   └── app.h               # Shared types
├── res/                    # App icon, manifest and version information
├── tools/                  # make_icon.py, tray_preview.py
└── build.cmd · build.sh    # Build with Zig
```

## 🛣️ Roadmap

- [x] Session usage in the menu bar
- [x] Yellow and red levels
- [x] Launch at login
- [ ] Show session and weekly together (`7% · 10%`)
- [ ] Notifications at 80% and 90%
- [ ] Usage breakdown by product (Claude Code, Chat, Cowork)
- [x] Windows version (system tray)
- [ ] English menu on macOS (follows the system language; done on Windows)
- [ ] Configurable refresh interval

## 🤝 Contributing

Ideas and fixes are welcome: read [CONTRIBUTING.md](CONTRIBUTING.md) and see [CHANGELOG.md](CHANGELOG.md) for what changed in each version.

## 📄 License

[MIT](LICENSE) © Michelle Budri Bognar · Windows version by [Emilly Budri](https://github.com/emillybudri)

<br>

<div align="center">
<sub>ClaudeBar is an independent project and is not affiliated with, endorsed by or sponsored by Anthropic.<br>"Claude" is a trademark of Anthropic, PBC.</sub>
</div>
