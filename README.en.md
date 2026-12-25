# Win Island

**Standalone Windows desktop island** · Windows x64 · `0.1.1` · MIT

Win Island is an independent derivative of [Dynamic Island for Windows](https://github.com/devcode90/Dynamic-Island-for-Windows), originally created by **Himanshu (devcode90)**. The upstream MIT license, copyright notice, and project snapshot are retained in [`LICENSE`](LICENSE), [`THIRD-PARTY-NOTICES.md`](THIRD-PARTY-NOTICES.md), and [`upstream/`](upstream/). Win Island is not an upstream release and is not endorsed by the original author.

[简体中文](README.md) · [Releases and downloads](https://github.com/vinci0007/win-island/releases) · [Issues](https://github.com/vinci0007/win-island/issues)

> Windows x64 is currently the only platform with a runnable binary. Linux/macOS Releases include source archives, **not** executables; native ports are not implemented. Automated regressions and isolated UI tests are not the same as real-desktop interaction or RustyFiles host acceptance.

## Features

Win Island runs as a standalone Windows desktop program. It does not require Windhawk injection, RustyFiles, the upstream mod, or an additional launcher. It builds on upstream functionality while separating the standalone implementation:

- A floating Windows island with media status, lyrics, spectrum, notifications, and interaction settings.
- Time, date, Chinese lunar calendar and holiday information, including an expanded holiday card and custom dates.
- System overview, weather, transfer and clipboard modules, subject to Windows capabilities, permissions, and settings.
- Chinese and English UI, with configurable appearance and layout.
- Window ordering can be automatic, always-on-top, or hide-on-overlap. Topmost mode has selectable opacity; hide mode can hide the whole island, main-pill information, or media information.
- An optional local plugin catalog entry for RustyFiles. It is opt-in and not required to run Win Island.

## Download and run

1. Download `win-island-<version>-x64.zip` from [Releases](https://github.com/vinci0007/win-island/releases).
2. Extract the **entire** ZIP to a writable folder. Do not launch from the archive preview.
3. Run `win-island.exe`. On first run it creates `data/settings.json` and other runtime data alongside the program. Do not commit runtime data or personal settings to the repository.
4. Before updating, exit the program and back up your own `data` directory. There is no installer; separately back up any data you want to keep before deleting the program folder.

Each release includes a SHA-256 file. In PowerShell, compare its value with:

```powershell
Get-FileHash .\win-island-0.1.1-x64.zip -Algorithm SHA256
```

Linux/macOS Releases include `*-linux-source.tar.gz` and `*-macos-source.tar.gz` source archives. They contain no executable or compatibility layer and cannot be run as Linux/macOS versions; see [`docs/PLATFORM-STATUS.md`](docs/PLATFORM-STATUS.md) for native-port status.

The Windows release is unsigned and may show a SmartScreen warning. Download only from this repository's Releases and verify the checksum first.

## Optional RustyFiles catalog

Win Island can merge a local entry into the RustyFiles AddOns catalog. It does not modify the RustyFiles executable and does not use `Open-RustyFiles.cmd`. An official catalog seed is bundled. `--prepare-catalog` uses the local cache/seed; `--refresh-catalog` attempts an online refresh. The Settings page's **Enable local card…** action configures the account-level `RUSTYFILES_ADDONS_MANIFEST` variable only after explicit confirmation. Do not replace another catalog you already use. Exact support, enable/restore instructions, and host acceptance will be documented after testing with the RustyFiles host. This is not a claim of store review or completed host acceptance.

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
