#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
version="$(tr -d '\r\n' < VERSION)"
root="$PWD/macos"
work="$root/.build"
dist="$PWD/dist"
rm -rf "$work" "$dist/win-island-$version-macos.app" "$dist/win-island-$version-macos.zip"
mkdir -p "$dist"
(cd "$root" && swift build -c release)
bin="$(find "$root/.build" -type f -path '*/release/WinIsland' -print -quit)"
if [[ -z "$bin" ]]; then
  echo 'Swift executable was not produced' >&2
  exit 1
fi
app="$dist/WinIsland.app"
mkdir -p "$app/Contents/MacOS" "$app/Contents/Resources"
cp "$bin" "$app/Contents/MacOS/WinIsland"
sed "s/@VERSION@/$version/g" "$root/Info.plist" > "$app/Contents/Info.plist"
chmod +x "$app/Contents/MacOS/WinIsland"
short_version="$(/usr/libexec/PlistBuddy -c 'Print :CFBundleShortVersionString' "$app/Contents/Info.plist")"
bundle_version="$(/usr/libexec/PlistBuddy -c 'Print :CFBundleVersion' "$app/Contents/Info.plist")"
if [[ "$short_version" != "$version" || "$bundle_version" != "$version" ]]; then
  echo "Info.plist version mismatch: expected $version, got $short_version / $bundle_version" >&2
  exit 1
fi
zip="$dist/win-island-$version-macos.zip"
(cd "$dist" && ditto -c -k --sequesterRsrc --keepParent WinIsland.app "$zip")
(cd "$dist" && shasum -a 256 "$(basename "$zip")" > "$(basename "$zip").sha256")
printf 'Built %s (%s bytes)\n' "$zip" "$(stat -f '%z' "$zip")"
