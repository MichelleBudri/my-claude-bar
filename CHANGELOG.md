# Changelog

All notable changes to this project are documented here.
The format follows [Keep a Changelog](https://keepachangelog.com/en/1.1.0/)
and the project uses [Semantic Versioning](https://semver.org/).

## [Unreleased]

### Added
- Windows version: the session usage in the system tray, as a ring around the Claude
  starburst that fills up clockwise, drawn to match the taskbar (light or dark) and
  turning yellow above 50% and red above 80%. The tooltip shows the exact percentage.
- Windows menu with session (5h) and weekly (7 days) usage, reset times, last update,
  **Refresh now**, **Start with Windows** and **About**, in English or Portuguese
  following the Windows language.
- Reads the token from `%USERPROFILE%\.claude\.credentials.json` (or
  `%CLAUDE_CONFIG_DIR%`), never refreshes it and skips the request when it has expired.
- Refreshes every 2 minutes and a few seconds after the computer wakes up; comes back
  if Explorer restarts; runs only one copy at a time.
- `--test`, `--icons` and `--usage` command-line options for checks and screenshots.
- CI builds and tests the Windows version and publishes `ClaudeBar.exe` on each release.
- Contributing guide and issue and pull request templates.

### Changed
- READMEs cover both platforms, with a Windows install guide and troubleshooting.
- GitHub Actions use `actions/checkout@v7` (Node.js 24).

## [1.0.0] - 2026-10-22

- Menu bar item with the Claude 5-hour session usage percentage and a Claude-style starburst icon.
- Menu with session (5h) and weekly (7 days) usage and time until each resets.
- Yellow above 50% and red above 80%.
- Auto-refresh every 2 minutes, manual refresh with ⌘R.
- Launch at login.
