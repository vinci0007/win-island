# RustyFiles add-on PR package

This file records the material prepared for the upstream `addons.json` pull request. It is not an upstream registration and does not set `RUSTYFILES_ADDONS_MANIFEST`.

- Suggested title: **Win Island joins the add-on list**
- Entry draft: [`assets/rustyfiles-addon-entry.v0.1.2.json`](../assets/rustyfiles-addon-entry.v0.1.2.json)
- Source: <https://github.com/vinci0007/win-island>
- CI: [`release.yml`](../.github/workflows/release.yml) builds the Windows ZIP from the tag and attaches it through `github-actions[bot]`; [`ci.yml`](../.github/workflows/ci.yml) checks the source and entry contract on pull requests.
- The entry pins the published x64 ZIP's SHA-256 and size. It does not claim an ARM64 build.
- The archive contains `win-island.exe` at its root. `--uninstall` removes only the exact HKCU Run value owned by this installation and its local catalog override; it does not alter RustyFiles itself. Startup and account-level catalog registration are opt-in.
- Network behavior is documented in the entry: optional weather/lyrics/RustyFiles catalog requests; no self-update, elevation or automatic startup.
- The published v0.1.2 binary stores its add-on profile beside the executable, so it is **not yet suitable for an upstream listing that promises settings survive version-folder replacement**. A follow-up on `main` now uses `%APPDATA%\\WinIsland` for the standard RustyFiles add-on path and copies old profile files without overwriting existing stable data. This follow-up is not part of the v0.1.2 tag; do not submit the pinned v0.1.2 entry as the final market PR. A later tag and its bot-built checksum are required.
- The Windows regression suite and isolated settings UI do not substitute for host Install / Open / Remove / upgrade testing. The local attempt to run RustyFiles' `cargo test -p rf-app --lib addons_page` was blocked by its pinned `rf-gpui` dependency using unstable `trim_prefix_suffix` with the installed stable compiler. No RustyFiles process or installation files were changed.
- `RUSTYFILES_LOOK` is read at startup and polled for atomic file changes while running. This is a partial mapping, not yet proof of full look-guide compliance: `theme`, selected colors (`window`, `content`, `text`, `text_secondary`, `border`), accent, font, text size and recognized language tags are applied. `window` and `content` both map to Win Island's single pill fill, with `content` taking precedence; other palette fields, `theme_setting` and the `glass` parameters are currently ignored. `mica` / `mica_alt` use the existing generic Blur backdrop rather than native Mica, and `glass` uses Acrylic because HyperGlass is not bundled. Isolated host and full-field visual acceptance remain outstanding.
- The current follow-up on `main` is not a new release: `v0.1.2` remains pinned to its original tag and package. At commit `5c8d0b1`, before the profile-scoped identity fix, local validation passed 152 regression checks, a 100-cycle / 6,804-frame stress run and 76 isolated UI checks; the synthetic karaoke regression also confirmed that 20 advancing frames reused one cached DirectWrite layout. After the identity fix, local validation passed 153 regression checks, another 100-cycle / 6,804-frame stress run and 76 isolated UI checks. GitHub main CI for the fix is [`51932902142`](https://github.com/vinci0007/win-island/actions/runs/51932902142) and [`51932902229`](https://github.com/vinci0007/win-island/actions/runs/51932902229), both successful. These results do not substitute for real-player frame-time/visual confirmation or RustyFiles host acceptance.
- An isolated Windows 10 Pro host-copy rehearsal on build 26300 used RustyFiles 1.3.4, `RUSTYFILES_ADDONS_MANIFEST`, a separate `RUSTYFILES_CONFIG_DIR` and `RUSTYFILES_MULTI_INSTANCE=1`. The published v0.1.2 package installed with the listed SHA-256. Its old global instance identity conflicted with an unrelated already-running Win Island, so that old package did not successfully Open in this deliberately collision-sensitive rehearsal. A local-only, untagged v0.1.3 candidate built from the profile-scoped fix then upgraded to a new version folder, Open started the candidate beside the unrelated process, and the stable profile remained under the isolated config root. Remove deleted the installed version directory and left only the shared look/profile test artifacts. No live RustyFiles process, installation or account-level environment variable was changed. This is a copied-host rehearsal, not maintainer acceptance; the next tagged package must repeat it from a clean isolated state.
- `assets/screenshots/` contains synthetic, offline regression renders of the karaoke and holiday/media views. They contain no personal media or account data.

## Verification boundary

The Win Island Windows regression suite and isolated settings UI run without a player and without changing the installed RustyFiles process. The upstream RustyFiles source test command is:

```powershell
cd H:\Documents\9999_Caches\Temp\rustyfiles-upstream-port-review
cargo test -p rf-app --lib addons_page
```

The checked-out source was attempted in an isolated review tree. At the time of the 0.1.2 preparation it could not finish because its pinned `rf-gpui` dependency uses the unstable `trim_prefix_suffix` API with the installed stable Rust compiler. No RustyFiles executable was restarted or modified. The final upstream PR must still report the maintainer's isolated Windows Install / Open / Remove / upgrade interaction and the Windows versions tried.
