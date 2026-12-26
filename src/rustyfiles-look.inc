// RustyFiles look.json integration. The file is read-only from Win Island's side;
// RustyFiles owns its atomic writes and the RUSTYFILES_LOOK environment variable.
struct RustyFilesLook {
    bool valid = false;
    std::wstring path;
    std::wstring theme;
    std::wstring language;
    std::wstring accent;
    std::wstring font;
    std::wstring material;
    int textPercent = 100;
    std::wstring windowColor;
    std::wstring contentColor;
    std::wstring cardColor;
    std::wstring textColor;
    std::wstring secondaryColor;
    std::wstring tertiaryColor;
    std::wstring borderColor;
    std::wstring dividerColor;
    std::wstring accentTextColor;
    std::wstring hoverColor;
    std::wstring pressedColor;
    std::wstring selectionColor;
    std::wstring dangerColor;
};

namespace {
std::mutex g_rustyFilesLookMutex;
RustyFilesLook g_rustyFilesLook;
std::wstring g_rustyFilesLookPath;
FILETIME g_rustyFilesLookWrite{};
bool g_rustyFilesLookExists = false;
ULONGLONG g_rustyFilesLookNextProbe = 0;

bool SameFileTime(const FILETIME& a, const FILETIME& b) {
    return a.dwLowDateTime == b.dwLowDateTime && a.dwHighDateTime == b.dwHighDateTime;
}

std::wstring RustyFilesLookPath() {
    wchar_t value[32768]{};
    const DWORD count = GetEnvironmentVariableW(L"RUSTYFILES_LOOK", value, ARRAYSIZE(value));
    if (count > 0 && count < ARRAYSIZE(value)) return value;

    wchar_t exe[32768]{};
    const DWORD n = GetModuleFileNameW(nullptr, exe, ARRAYSIZE(exe));
    if (!n || n >= ARRAYSIZE(exe)) return {};
    std::wstring directory(exe, n);
    const size_t slash = directory.find_last_of(L"\\/");
    if (slash == std::wstring::npos) return {};
    directory.resize(slash);
    // RustyFiles starts an add-on from <addons>\\<id>\\<version>.exe and
    // keeps the shared look.json at <addons>\\look.json.
    const size_t parent = directory.find_last_of(L"\\/");
    if (parent == std::wstring::npos) return {};
    directory.resize(parent);
    const size_t addons = directory.find_last_of(L"\\/");
    if (addons == std::wstring::npos) return {};
    directory.resize(addons);
    return directory + L"\\look.json";
}

std::wstring LookString(const SharedJson::Json& object, std::string_view key, size_t limit = 512) {
    const auto value = object.Str(key);
    if (value.empty() || value.size() > limit) return {};
    return SharedJson::FromUtf8(value);
}

void ReadLookColors(const SharedJson::Json& object, RustyFilesLook* look) {
    const auto* colors = object.Get("colors");
    if (!colors || colors->type != SharedJson::Json::Type::Object) return;
    look->windowColor = LookString(*colors, "window", 32);
    look->contentColor = LookString(*colors, "content", 32);
    look->cardColor = LookString(*colors, "card", 32);
    look->textColor = LookString(*colors, "text", 32);
    look->secondaryColor = LookString(*colors, "text_secondary", 32);
    look->tertiaryColor = LookString(*colors, "text_tertiary", 32);
    look->borderColor = LookString(*colors, "border", 32);
    look->dividerColor = LookString(*colors, "divider", 32);
    look->accentTextColor = LookString(*colors, "accent_text", 32);
    look->hoverColor = LookString(*colors, "hover", 32);
    look->pressedColor = LookString(*colors, "pressed", 32);
    look->selectionColor = LookString(*colors, "selection", 32);
    look->dangerColor = LookString(*colors, "danger", 32);
    if (look->accent.empty()) look->accent = LookString(*colors, "accent", 32);
}
}

RustyFilesLook CurrentRustyFilesLook() {
    std::lock_guard lock(g_rustyFilesLookMutex);
    return g_rustyFilesLook;
}

// Returns true when callers should reload Settings. A malformed or half-written
// look is ignored and the last valid look remains active; RustyFiles writes the
// file atomically, but keeping the old value is safer during an update.
bool RefreshRustyFilesLook(bool force) {
    if (g_portIsolated) return false;
    const ULONGLONG now = GetTickCount64();
    if (!force && now < g_rustyFilesLookNextProbe) return false;
    g_rustyFilesLookNextProbe = now + 1000;

    const std::wstring path = RustyFilesLookPath();
    WIN32_FILE_ATTRIBUTE_DATA data{};
    const bool exists = !path.empty() && GetFileAttributesExW(path.c_str(), GetFileExInfoStandard, &data) != FALSE &&
                        !(data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY);
    const FILETIME write = exists ? data.ftLastWriteTime : FILETIME{};
    {
        std::lock_guard lock(g_rustyFilesLookMutex);
        if (path == g_rustyFilesLookPath && exists == g_rustyFilesLookExists &&
            (!exists || SameFileTime(write, g_rustyFilesLookWrite))) return false;
    }

    if (!exists) {
        std::lock_guard lock(g_rustyFilesLookMutex);
        const bool changed = g_rustyFilesLook.valid || g_rustyFilesLookPath != path || g_rustyFilesLookExists;
        g_rustyFilesLook = {};
        g_rustyFilesLook.path = path;
        g_rustyFilesLookPath = path;
        g_rustyFilesLookWrite = {};
        g_rustyFilesLookExists = false;
        return changed;
    }

    SharedJson::Json root;
    if (!PortReadJson(path, &root) || root.type != SharedJson::Json::Type::Object) return false;
    RustyFilesLook parsed;
    parsed.valid = true;
    parsed.path = path;
    parsed.theme = LookString(root, "theme");
    parsed.language = LookString(root, "language");
    parsed.accent = LookString(root, "accent", 32);
    parsed.font = LookString(root, "font");
    parsed.material = LookString(root, "material");
    parsed.textPercent = std::clamp(static_cast<int>(root.Num("text_percent", 100)), 50, 200);
    ReadLookColors(root, &parsed);

    std::lock_guard lock(g_rustyFilesLookMutex);
    g_rustyFilesLook = std::move(parsed);
    g_rustyFilesLookPath = path;
    g_rustyFilesLookWrite = write;
    g_rustyFilesLookExists = true;
    return true;
}
