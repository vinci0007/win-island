# Changelog

## 0.1.5

- Fixed native macOS app bundle metadata so `CFBundleShortVersionString` and `CFBundleVersion` are generated from `VERSION` and checked during packaging. This corrects the v0.1.4 macOS ZIP, whose app bundle still identified itself as 0.1.3; the v0.1.4 tag and assets remain unchanged.

## 0.1.4

- Privacy hotfix: new profiles no longer contain a preset weather city. Weather, in-pill weather, synchronized lyrics and notification banners are off by default; they do not contact external services or display captured notifications until the user enables the relevant feature. Existing user settings are not overwritten.
- macOS documentation now describes the arm64-only build and clearly limits media controls to Win Island's local display state; the v0.1.3 tag and assets remain unchanged.

## 0.1.3

- Added an optional click-through interaction lock for the topmost island. While locked, pointer input passes to the app underneath; hovering for the configured 250–5000 ms delay temporarily unlocks the island until the pointer leaves. It is off by default.
- RustyFiles AddOn launches now persist settings in `%APPDATA%\\WinIsland`, outside the replaceable version folder; an inherited `RUSTYFILES_CONFIG_DIR` instead keeps the profile under the isolated host's config root. A matching old version folder's local data is copied only when the stable profile does not already contain that file; portable launches remain EXE-local.
- The `--uninstall` path now signals a running instance in the same profile to exit before RustyFiles removes its version directory; it still removes only the exact startup value and local catalog override owned by this installation.
- RustyFiles-managed instances now use a mutex, window class and quit event scoped to their stable data profile, so Open can run alongside a portable Win Island without attaching to it or being rejected as a duplicate.
- The RustyFiles look bridge now consumes the documented surface palette tokens, keeps `black` opaque without a backdrop, and selects native Mica / Mica Alt where Windows supports them; unsupported system materials still fall back conservatively to Acrylic.
- The active karaoke line now paints directly from its cached DirectWrite layout for both wipe hit-testing and glyph drawing, avoiding duplicate per-frame text layout work.
- Added a native macOS SwiftUI/AppKit target with a floating island, now-playing display, local playback-state controls, shared look.json following, settings persistence and the same topmost click-through hover-unlock policy. The macOS app is released separately from the Windows x64 add-on; Windows-only providers are not silently emulated.

## 0.1.2

- Added an original underwater bouncing-color-balls logo in SVG, PNG and Windows icon formats; the icon is embedded in the EXE and included in the portable package.
- Added an explicit per-user Windows startup option, version display and installed-font dropdowns for the global, main-pill and lyrics font fields. Isolated tests cannot change the real startup entry.
- Notification sources can be discovered from registered Windows notification senders without waiting for a new toast; refreshes retain known and blocked entries during transient read failures.
- Renamed the setting to main-pill **transparency**. It applies in every window-order mode, and larger values mean more transparency. Legacy opacity keys remain readable for migration.
- Separated expanded-page leave delay from idle whole-island hiding. A zero expanded delay disables that collapse timer; overlap-hide scope is now inert in other z-order modes and partial hiding remeasures the remaining layout.
- Portable settings and runtime data are created beside the EXE. The optional RustyFiles catalog remains an explicit account-level override, does not modify the host, and removes only its own startup entry during matching uninstall.

- Karaoke lyrics now use a cached text-layout path, a bounded multi-line measurement cache and a reusable wipe glow. The unplayed-to-played transition avoids per-frame DirectWrite and gradient allocations while preserving fractional wipe progress.
- Added live `RUSTYFILES_LOOK` / `look.json` integration for selected theme, color, accent, font, text-size and language fields, with a one-second change probe and opt-out. `window` / `content` map to the same pill fill (`content` wins); other palette fields and HyperGlass parameters are not applied. Mica / Mica Alt currently use the existing generic Blur backdrop; Glass uses Acrylic when HyperGlass is unavailable.
- Added repository-only add-on contract CI, a pinned v0.1.2 RustyFiles entry draft and synthetic market screenshots; no user manifest or host installation is changed by CI.

## 0.1.1

- Added a three-mode window-order setting: automatic (default), always-on-top, and hide-on-overlap.
- Automatic mode yields the main capsule to overlapping application windows and raises it while hovered. Always-on-top mode has selectable main-capsule opacity.
- Hide-on-overlap can hide the complete island, hide only the main-capsule information, or hide media information.
- Added policy regression checks and native settings UI coverage.
- Added GitHub Actions Linux/macOS jobs that publish checksummed **source archives only**. They are not native runnable applications; Windows x64 remains the only binary target.

## 0.1.0

- Initial standalone Win Island release for Windows x64.
- Independent versioning, configuration, process identity, packaging, regression tests, and GitHub Actions release workflow.
