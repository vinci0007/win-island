"""Repository-only checks for the RustyFiles add-on contract.

This job deliberately does not start RustyFiles or touch a user's account
manifest. Windows rendering and the C++ look.json parser are exercised by the
existing Windows regression job; this file catches packaging/documentation
regressions on every pull request.
"""
from __future__ import annotations

import json
import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def fail(message: str) -> None:
    raise SystemExit(f"FAIL: {message}")


def main() -> None:
    version = (ROOT / "VERSION").read_text(encoding="utf-8").strip()
    if not re.fullmatch(r"\d+\.\d+\.\d+", version):
        fail("VERSION is not semantic-version shaped")
    if version != "0.1.5":
        fail(f"VERSION must be 0.1.5 for this release line, got {version!r}")

    defaults = json.loads((ROOT / "assets" / "defaults.json").read_text(encoding="utf-8-sig"))
    if defaults.get("Modules.Weather") != 0 or defaults.get("Modules.WeatherCity") != "":
        fail("fresh profiles must not request weather or include a preset city")
    if defaults.get("Modules.WeatherInPill") != 0 or defaults.get("Modules.MainPillShowWeather") is not False:
        fail("weather UI must be off until the user enables it")
    if defaults.get("Modules.Lyrics") is not False or defaults.get("Modules.MediaTabLyrics") is not False:
        fail("network-backed lyrics must be off in fresh profiles")
    if defaults.get("Modules.NotificationBanners") is not False:
        fail("notification banners must be opt-in for fresh profiles")
    if defaults.get("Themes.FollowRustyFilesLook") is not True:
        fail("fresh defaults must follow RustyFiles look.json")
    if defaults.get("Behavior.InteractionLock") is not False or defaults.get("Behavior.InteractionUnlockDelayMs") != 1000:
        fail("click-through interaction lock must default off with a one-second hover delay")

    source = (ROOT / "src" / "rustyfiles-look.inc").read_text(encoding="utf-8")
    cpp = (ROOT / "src" / "win-island.cpp").read_text(encoding="utf-8")
    for token in ("RUSTYFILES_LOOK", "RefreshRustyFilesLook", "text_percent", "text_secondary", "text_tertiary", "accent_text", "selection", "danger"):
        if token not in source:
            fail(f"look parser is missing {token}")
    if "CurrentRustyFilesLook()" not in cpp or "FollowRustyFilesLook" not in cpp:
        fail("settings loader is not applying the live look")
    if "BackdropMaterial::Mica" not in cpp or "kDwmwaSystemBackdropType" not in cpp:
        fail("look material mapping is missing native Mica support")
    if "if (nativeBackdropType)" in cpp or "bool ApplyMaterial(" not in cpp:
        fail("native backdrop selection must distinguish Mica from the nonzero NONE enum and fall back explicitly")
    if "const HRESULT result = g_setDwmAttribute" not in cpp or "if (FAILED(result)) return false;" not in cpp:
        fail("system backdrop requests must check HRESULT before caching the active type")
    if "if (!g_setWca(s.hwnd, &data)) return false;" not in cpp or "kDwmBackdropUnknown" not in cpp:
        fail("failed accent requests and hidden native backdrop state must not be cached as active")
    if "PillInteractionIsLocked(" not in cpp or "Behavior.InteractionUnlockDelayMs" not in cpp:
        fail("interaction lock is not connected to the delayed click-through policy")
    if "SetClickThrough(hwnd, interactionLocked ||" not in cpp:
        fail("interaction lock does not feed the real overlay click-through path")
    ui = (ROOT / "src" / "dynamic-island-settings-ui.inc").read_text(encoding="utf-8")
    if 'UiSettingString(L"Modules.WeatherCity",L"")' not in ui:
        fail("the Settings UI must keep the weather city blank for a fresh profile")
    if "kUiFollowRustyFilesLook" not in ui or 'boolean(L"Themes.FollowRustyFilesLook"' not in ui:
        fail("RustyFiles look opt-out must be visible and persist from Settings")
    if "kUiInteractionLock" not in ui or 'boolean(L"Behavior.InteractionLock"' not in ui:
        fail("click-through lock must be visible and persist from Settings")
    desktop = (ROOT / "src" / "desktop-integration.inc").read_text(encoding="utf-8")
    if "IsRustyFilesAddonPath" not in cpp or "StableAppDataDirectory" not in cpp or "RUSTYFILES_CONFIG_DIR" not in desktop:
        fail("RustyFiles add-on data must survive version replacement and respect isolated config roots")
    if "DrawTextLayout(origin, layout" not in cpp:
        fail("karaoke wipe is not painting from its cached DirectWrite layout")
    if "CreateTextLayout(toDraw" in cpp:
        fail("karaoke paint still creates a text layout on every frame")
    if "CreateGradientStopCollection(glowStops" in cpp:
        fail("karaoke glow still allocates gradient resources on every frame")

    expected_entry = ROOT / "assets" / f"rustyfiles-addon-entry.v{version}.json"
    if not expected_entry.is_file():
        fail(f"prepared RustyFiles entry is missing for {version}")
    entry_path = expected_entry
    entry = json.loads(entry_path.read_text(encoding="utf-8"))
    if entry.get("id") != "win-island" or entry.get("by") != "community":
        fail("prepared RustyFiles entry has the wrong identity")
    if not entry.get("experimental") or entry.get("source") != "https://github.com/vinci0007/win-island":
        fail("prepared entry is missing community/experimental/source metadata")
    x64 = entry.get("files", {}).get("x64", {})
    if entry.get("version") != version or not re.fullmatch(r"[0-9a-f]{64}", x64.get("sha256", "")):
        fail("prepared x64 entry must pin the current Release digest")
    if not isinstance(x64.get("size"), int) or x64["size"] <= 0:
        fail("prepared x64 entry must pin a positive byte size")
    for url_key in ("url", "icon"):
        value = entry.get(url_key) or x64.get(url_key)
        if not isinstance(value, str) or not value.startswith("https://"):
            fail(f"{url_key} must use HTTPS")

    mac_main = ROOT / "macos" / "Sources" / "WinIsland" / "main.swift"
    if not mac_main.is_file():
        fail("native macOS target is missing")
    mac_source = mac_main.read_text(encoding="utf-8")
    if "interactionUnlockDelayMs" not in mac_source or "RUSTYFILES_LOOK" not in mac_source:
        fail("native macOS target must include look following and click-through settings")
    mac_plist = (ROOT / "macos" / "Info.plist").read_text(encoding="utf-8")
    mac_build = (ROOT / "macos" / "build.sh").read_text(encoding="utf-8")
    if mac_plist.count("@VERSION@") != 2 or 'sed "s/@VERSION@/$version/g"' not in mac_build:
        fail("macOS app bundle versions must be generated from VERSION")
    if 'PlistBuddy -c \'Print :CFBundleShortVersionString\'' not in mac_build or 'PlistBuddy -c \'Print :CFBundleVersion\'' not in mac_build:
        fail("macOS packaging must validate both bundle version fields")

    for script in (ROOT / "scripts").glob("*.py"):
        result = subprocess.run([sys.executable, "-m", "py_compile", str(script)], cwd=ROOT)
        if result.returncode:
            fail(f"Python syntax check failed for {script.relative_to(ROOT)}")

    print("PASS: source/add-on contract checks")


if __name__ == "__main__":
    main()
