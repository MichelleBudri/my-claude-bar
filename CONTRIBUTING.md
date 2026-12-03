# Contributing

Thank you for helping. Issues and pull requests are welcome in English or Portuguese.

## Repository layout

```
Sources/ClaudeBar/      macOS app (Swift, SwiftUI)
Resources/Info.plist    macOS bundle metadata
Makefile                macOS build, run and install
windows/src/            Windows app (C++17, Win32, Direct2D, DirectWrite, WinHTTP)
windows/res/            Windows icon, manifest and version information
windows/tools/          make_icon.py (app icon), tray_preview.py (README image)
assets/                 README images
scripts/                generate-assets.py (README SVGs)
.github/workflows/      build on macOS and Windows, release
```

## Build and check

**macOS** (Xcode or the Command Line Tools, Swift 5.9+):

```bash
make app
make run
```

**Windows** ([Zig](https://ziglang.org/download/) 0.17, `winget install zig.zig`):

```bat
windows\build.cmd
windows\dist\ClaudeBar.exe --test
windows\dist\ClaudeBar.exe --icons icons
windows\dist\ClaudeBar.exe --usage sample.json
```

`--test` runs the built-in tests and sets the exit code, `--icons` renders every tray
state to PNG files, and `--usage` shows the menu with a saved response instead of asking
the server, which is handy for screenshots. The CI runs the first two.

If you changed how the tray icon looks, attach the PNGs from `--icons` (light and dark)
to the pull request, and regenerate the README image:
`python windows/tools/tray_preview.py icons`.

## Ground rules

1. **Never refresh the token.** Refreshing rotates it and logs Claude Code out. Only read
   the credentials; send the token only to `api.anthropic.com`.
2. **Stay light.** No dependencies on either platform; refresh every 2 minutes, not more often.
3. **Keep both platforms in step.** A new feature or fix that applies to both should land on
   both, or be listed in the roadmap for the other one.
4. **Both languages.** User-facing text on Windows goes through `T(L"português", L"English")`,
   and the READMEs exist in English and Portuguese.
5. **Keep the notices.** The copyright lines in `LICENSE`, the header of each source file and
   the version information stay, as the [MIT License](LICENSE) requires.

## Commit messages

Use [Conventional Commits](https://www.conventionalcommits.org), in English:

```
feat: show session and weekly usage together in the tray tooltip
fix: keep the tray icon after Explorer restarts
docs: explain CLAUDE_CONFIG_DIR on Windows
ci: build the macOS app on macos-15
```

Common types: `feat`, `fix`, `docs`, `style`, `refactor`, `perf`, `test`, `build`, `ci`, `chore`.
Add a line to [CHANGELOG.md](CHANGELOG.md) under *Unreleased* for anything users notice.

## Releases

1. Move the *Unreleased* entries in `CHANGELOG.md` to a new version section.
2. Update the version in `Resources/Info.plist` and `windows/res/claudebar.rc`
   (`FILEVERSION`, `PRODUCTVERSION` and both strings).
3. Commit, tag `vX.Y.Z` and push the tag. The workflow builds and tests the Windows app and
   publishes the release with `ClaudeBar.exe` and the notes from the changelog.

## Code of conduct

Be kind, assume good intent, and keep feedback about the work. Report problems to the
maintainer through a private GitHub message or a
[security advisory](https://github.com/MichelleBudri/my-claude-bar/security/advisories/new).
