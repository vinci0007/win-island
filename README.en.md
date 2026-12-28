# Win Island

**Standalone Windows desktop island** · Windows x64 · `0.1.4` · MIT

Win Island is an independent derivative of [Dynamic Island for Windows](https://github.com/devcode90/Dynamic-Island-for-Windows), originally created by **Himanshu (devcode90)**. The upstream MIT license, copyright notice, and project snapshot are retained in [`LICENSE`](LICENSE), [`THIRD-PARTY-NOTICES.md`](THIRD-PARTY-NOTICES.md), and [`upstream/`](upstream/). Win Island is not an upstream release and is not endorsed by the original author.

[简体中文](README.md) · [Releases and downloads](https://github.com/vinci0007/win-island/releases) · [Issues](https://github.com/vinci0007/win-island/issues)

![Win Island logo](assets/win-island-logo.png)

> **Windows x64** is the full-featured desktop target. **macOS** gains a native SwiftUI/AppKit application in 0.1.3; Linux and the Windows-only system providers remain separate work. The macOS app is not a Wine compatibility layer; automated regressions still do not replace real desktop interaction or RustyFiles host acceptance.

## Features

Win Island runs as a standalone Windows desktop program. It does not require Windhawk injection, RustyFiles, the upstream mod, or an additional launcher. It builds on upstream functionality while separating the standalone implementation:

- A floating Windows island with media status, lyrics, spectrum, notifications, and interaction settings.
- Time, date, Chinese lunar calendar and holiday information, including an expanded holiday card and custom dates.
- System overview, weather, transfer and clipboard modules, subject to Windows capabilities, permissions, and settings.
- Chinese and English UI, with installed-font dropdowns and configurable appearance and layout.
- Window ordering can be automatic, always-on-top, or hide-on-overlap. An optional click-through lock sends pointer clicks to the app below and temporarily unlocks after a configurable 250–5000 ms hover dwell. Main-pill transparency is independent of window order: a larger value means more transparency. Hide mode can hide the whole island, main-pill information, or media information.
- An optional local plugin catalog entry for RustyFiles. It is opt-in and not required to run Win Island.

## Download and run

1. Download `win-island-0.1.4-x64.zip` from [Releases](https://github.com/vinci0007/win-island/releases).
2. Extract the **entire** ZIP to a writable folder. Do not launch from the archive preview.
3. Run `win-island.exe`. A normal portable launch creates `settings.json`, `runtime-values.json` and logs beside the EXE. When started by RustyFiles AddOns, the app stores its cross-version profile in `%APPDATA%\\WinIsland` so a host upgrade cannot delete it. Do not commit personal runtime data. For a portable folder with a legacy `data/` directory, missing files are copied without overwriting same-named files; the old directory is kept as a backup. The Settings page lets the current Windows user opt into launch at sign-in.
4. Before upgrading a portable copy, exit the app and back up its EXE-local `settings.json` and runtime data. RustyFiles may replace an add-on's version folder; its settings instead live in `%APPDATA%\\WinIsland` and survive version-folder removal. The project has no separate installer.

Each release includes a SHA-256 file. In PowerShell, compare its value with:

```powershell
Get-FileHash .\win-island-0.1.4-x64.zip -Algorithm SHA256
```

The macOS Release also contains `win-island-0.1.4-macos.zip`, an arm64-only native `WinIsland.app` (minimum macOS 13). It has a prototype media-status display; system-wide now-playing access is not verified, and its buttons change only Win Island's local display state rather than controlling external players. It also provides shared look following, settings persistence and a prototype click-through lock. DirectWrite, WinRT, DWM, Windows registry startup and Windows hardware providers are not part of the macOS backend. The Linux Release remains a source archive and contains no executable.

The Windows release is unsigned and may show a SmartScreen warning. Download only from this repository's Releases and verify the checksum first.

## Future Linux support

Only Windows x64 currently has a runnable build. The Linux Release asset is a source archive, not a Linux binary. A native Linux port has not started and has no committed version or date. The planned work is phased:

1. **Separate platform boundaries:** isolate Win32 window creation, z-order/input, Direct2D, media and system-information code from reusable date/holiday logic.
2. **Build a Linux desktop backend:** decide the Wayland/X11 support scope and port window placement, compositor rendering, hover/click interaction and the settings UI.
3. **Integrate Linux services:** evaluate MPRIS, notifications, clipboard and hardware-information APIs, including desktop-specific permission and behavior differences.
4. **Validate and package natively:** add Linux CI and synthetic/desktop tests, then choose an AppImage, Flatpak or distribution-package format. Wine is not a substitute for native support.

Until these phases are complete, source archives will not be described as Linux releases. The native macOS target is documented in [`macos/README.md`](macos/README.md); its Windows-only providers remain explicitly absent rather than being silently emulated.

## Optional RustyFiles catalog

Win Island includes an opt-in **local catalog** integration: after the user explicitly confirms, it can append a local entry to the RustyFiles AddOns page. This is separate from listing in the official add-on market and does not install the program. It does not modify the RustyFiles executable or use `Open-RustyFiles.cmd`; the account-level `RUSTYFILES_ADDONS_MANIFEST` is only set after explicit confirmation. When enabled, it uses the bundled official catalog as an offline seed and refreshes from `raw.githubusercontent.com/gelenmedya/rustyfiles/main/addons.json`; successful refreshes are about every six hours, with cached data retained and a later retry on failure.

### Official add-on market submission

RustyFiles manages its add-on list in the upstream [`addons.json`](https://github.com/gelenmedya/rustyfiles/blob/main/addons.json); adding an entry to Win Island's own repository is not a store submission. Follow the upstream [Making a rustyfiles add-on](https://github.com/gelenmedya/rustyfiles/blob/main/docs/addons.md) and [Contributing](https://github.com/gelenmedya/rustyfiles/blob/main/CONTRIBUTING.md) guides. The main steps are:

1. Keep a public source repository and license. The downloadable ZIP must be built by the add-on repository's GitHub Actions from a `vX.Y.Z` tag and attached to the Release by `github-actions[bot]`; a manually uploaded substitute is not accepted.
2. Provide a ZIP with the executable at the archive root, named after the add-on ID (Win Island's current ID/EXE are `win-island` / `win-island.exe`). The list entry pins the exact version, URL, SHA-256 and byte size. The current Release has x64 only, so it can only declare x64 for now.
3. Open a PR to the RustyFiles repository adding an entry to `addons.json`, with `by: community`, author, source, license, English summary/description/usage, HTTPS icon and screenshots. The guide marks a new community entry experimental. If the program changes anything outside its own install folder/settings, declare and verify an `--uninstall` cleanup argument.
4. Implement and live-follow the `look.json` named by `RUSTYFILES_LOOK` (theme, accent, font, text size, language and material). The current `main` maps theme including opaque black, the single pill's `window`/`content` surface (`content` wins), card/text/tertiary/border/divider/hover/pressed/selection/danger palette values, accent, font, text size and recognized language tags to renderer tokens. `accent_text` is parsed but there is currently no dedicated solid accent-backed text surface in Win Island; `sidebar` is not a separate surface. Native Mica/Mica Alt are selected on supported Windows builds and fall back to Acrylic where native system backdrops are unavailable. `theme_setting` and HyperGlass `glass` parameters are not used by this native renderer; `glass` still falls back to Acrylic because HyperGlass is not bundled. Settings now exposes a follow/opt-out switch; malformed files retain the last valid look and deleting `look.json` returns to local settings, with offline regression coverage for those paths. Full host-side visual parity and every real settings surface still need review, so this is not yet a full visual look-guide claim.
5. Test Install, Open, Remove and upgrade in an isolated RustyFiles copy. The guide specifies `cargo test -p rf-app --lib addons_page` and a test manifest through `RUSTYFILES_ADDONS_MANIFEST`, with separate `RUSTYFILES_CONFIG_DIR` and `RUSTYFILES_MULTI_INSTANCE=1`. The PR should describe the CI run, network behavior, external changes/uninstall, tested and untested Windows versions, and include screenshots; the suggested new-entry title is `Win Island joins the add-on list`. Maintainers review the tagged source and CI-built package, verify its SHA-256, and submit it to VirusTotal.

### Win Island readiness

Win Island has a public source repository, MIT license, tagged v0.1.3 Release, CI-built x64 ZIP and a separate arm64-only native macOS package; `win-island.exe` is at the Windows ZIP root. It includes SVG/PNG/ICO branding and synthetic screenshots. `RUSTYFILES_LOOK` live following, palette fields, opaque-black semantics, native Mica/Mica Alt fallback, Settings opt-out and the topmost click-through lock are implemented; see [the RustyFiles PR notes](docs/RUSTYFILES-PR.md) for limitations. Clean isolated v0.1.3 Install/Open/`--uninstall`/Remove passed, but upgrade, current live manager refresh and complete real-input/compositor acceptance remain open. The exact package is side-by-side in the live portable RustyFiles data tree; its first-run profile disables network/media/notification features and was directly launched, but the existing host has not refreshed the catalog through its manager UI. The latest immutable public binary is v0.1.3; v0.1.4 is a source hotfix candidate awaiting fresh CI and tag Release. Its defaults clear the weather city and keep weather, synchronized lyrics and notification banners disabled until enabled in Settings. The v0.1.3 tag and assets remain unchanged. Maintainer acceptance, VirusTotal and the upstream pinned test remain outstanding.


## Build and test

A build requires Windows, Python 3, the Windows SDK resource compiler `rc.exe`, and a compatible Clang toolchain with Windows and C++/WinRT headers. The supported CI build runs on a Windows GitHub Actions runner. Developers with an equivalent toolchain may try:

```powershell
python scripts/build.py --compiler "C:\path\to\Compiler" --cycles 100
```

The script generates version resources and embedded default settings from `VERSION`, builds the release and regression executables, then checks first-run setup, preservation of existing/corrupt settings, catalog merging, renderer regressions, and bounded post-stress process memory, GDI/USER objects, and handles using an isolated temporary profile. Tests need an interactive Windows desktop and system fonts. Stress tests use synthetic data in an isolated temporary folder; they do not play media or overwrite personal runtime settings. Add `--ui` to run native settings UI tests; those require an interactive desktop:

```powershell
python scripts/build.py --compiler "C:\path\to\Compiler" --cycles 100 --ui
```

`--test-only` and `--compile-only` are development diagnostics. Passing automated tests does not prove acceptance on every user desktop, Windows device, or RustyFiles page. Refer to the corresponding [Actions run](https://github.com/vinci0007/win-island/actions) and Release artifacts for release status.

## Repository layout

- `upstream/` — retained upstream project files and preview images.
- `src/` — standalone Win Island implementation and resources.
- `assets/` — default settings and RustyFiles official catalog seed.
- `tests/` — regression and isolated stress tests.
- `scripts/build.py` — build, test, and packaging entry point.
- `VERSION` — single source of the release version.

## Credits and license

Thanks to Himanshu (devcode90) for creating Dynamic Island for Windows and releasing it under the MIT license. Win Island inherits from and modifies that project. See [`LICENSE`](LICENSE) and [`THIRD-PARTY-NOTICES.md`](THIRD-PARTY-NOTICES.md) for copyright and third-party notices. Except where separately noted, Win Island is provided under the MIT license.
