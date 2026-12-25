# RustyFiles add-on PR package

This file records the material prepared for the upstream `addons.json` pull request. It is not an upstream registration and does not set `RUSTYFILES_ADDONS_MANIFEST`.

- Suggested title: **Win Island joins the add-on list**
- Entry draft: [`assets/rustyfiles-addon-entry.v0.1.2.json`](../assets/rustyfiles-addon-entry.v0.1.2.json)
- Source: <https://github.com/vinci0007/win-island>
- CI: [`release.yml`](../.github/workflows/release.yml) builds the Windows ZIP from the tag and attaches it through `github-actions[bot]`; [`ci.yml`](../.github/workflows/ci.yml) checks the source and entry contract on pull requests.
- The entry pins the published x64 ZIP's SHA-256 and size. It does not claim an ARM64 build.
- `win-island.exe` is at the ZIP root. `--uninstall` removes only the exact HKCU Run value owned by this installation and then removes its own local catalog override; it does not alter RustyFiles itself.
- Network behavior is documented in the entry: optional weather/lyrics/RustyFiles catalog requests; no self-update and no automatic startup or elevation.
- `RUSTYFILES_LOOK` is read at startup and polled for atomic file changes while running. Theme, colors, accent, font, text size, language and material are applied together. `glass` uses the native Acrylic fallback in this C++ build when HyperGlass is not available.
- `assets/screenshots/` contains synthetic, offline regression renders of the karaoke and holiday/media views. They contain no personal media or account data.

## Verification boundary

The Win Island Windows regression suite and isolated settings UI run without a player and without changing the installed RustyFiles process. The upstream RustyFiles source test command is:

```powershell
cd H:\Documents\9999_Caches\Temp\rustyfiles-upstream-port-review
cargo test -p rf-app --lib addons_page
```

The checked-out source was attempted in an isolated review tree. At the time of the 0.1.2 preparation it could not finish because its pinned `rf-gpui` dependency uses the unstable `trim_prefix_suffix` API with the installed stable Rust compiler. No RustyFiles executable was restarted or modified. The final upstream PR must still report the maintainer's isolated Windows Install / Open / Remove / upgrade interaction and the Windows versions tried.
