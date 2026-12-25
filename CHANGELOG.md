# Changelog

## 0.1.1

- Added a three-mode window-order setting: automatic (default), always-on-top, and hide-on-overlap.
- Automatic mode yields the main capsule to overlapping application windows and raises it while hovered. Always-on-top mode has selectable main-capsule opacity.
- Hide-on-overlap can hide the complete island, hide only the main-capsule information, or hide media information.
- Added policy regression checks and native settings UI coverage.
- Added GitHub Actions Linux/macOS jobs that publish checksummed **source archives only**. They are not native runnable applications; Windows x64 remains the only binary target.

## 0.1.0

- Initial standalone Win Island release for Windows x64.
- Independent versioning, configuration, process identity, packaging, regression tests, and GitHub Actions release workflow.
