# Win Island for macOS

This directory is the native macOS edition of Win Island. It is an independent AppKit/SwiftUI executable; it does not use Wine, Windhawk, or the Windows C++/Direct2D implementation.

The native edition provides the floating island, date/time, a prototype media-status display, shared `RUSTYFILES_LOOK` following, settings persistence under `~/Library/Application Support/WinIsland`, and a topmost click-through lock with hover dwell unlock. The MediaPlayer-framework path is not verified as a system-wide now-playing reader; its buttons only change Win Island's local display state and do not control external players. It accepts `--theme`, `--lang`, and `--uninstall` without requiring them.

The native macOS target is arm64-only (minimum macOS 13). Starting with v0.1.5, both `CFBundleShortVersionString` and `CFBundleVersion` are generated from the repository's `VERSION` file and checked during packaging; this corrects v0.1.4, whose immutable macOS ZIP still identified itself as 0.1.3. This is not an Intel or universal build, and no real Mac GUI/input/compositor acceptance is recorded.

Build on macOS 13 or newer:

```sh
bash macos/build.sh
```

The result is `dist/win-island-<version>-macos.zip` containing `WinIsland.app`. The Windows-only modules (DirectWrite karaoke adapters, WinRT notifications, DWM materials, Windows startup registry and Windows hardware providers) are intentionally not called by this target; their native macOS equivalents must be added as separate modules rather than silently emulated.
