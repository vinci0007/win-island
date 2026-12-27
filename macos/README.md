# Win Island for macOS

This directory is the native macOS edition of Win Island. It is an independent AppKit/SwiftUI executable; it does not use Wine, Windhawk, or the Windows C++/Direct2D implementation.

The native edition provides the floating island, date/time, now-playing media controls through `MPNowPlayingInfoCenter`, shared `RUSTYFILES_LOOK` palette following, settings persistence under `~/Library/Application Support/WinIsland`, and the topmost click-through lock with hover dwell unlock. It accepts `--theme`, `--lang`, and `--uninstall` without requiring them.

Build on macOS 13 or newer:

```sh
bash macos/build.sh
```

The result is `dist/win-island-<version>-macos.zip` containing `WinIsland.app`. The Windows-only modules (DirectWrite karaoke adapters, WinRT notifications, DWM materials, Windows startup registry and Windows hardware providers) are intentionally not called by this target; their native macOS equivalents must be added as separate modules rather than silently emulated.
