// RustyFiles 1.3.4 reads one catalog. Keep the override opt-in, outside the
// version folder, and scoped to the Windows account (never change the host).
namespace IslandCatalog {
constexpr wchar_t variable[] = L"RUSTYFILES_ADDONS_MANIFEST";
constexpr wchar_t id[] = L"win-island";
constexpr wchar_t entry[] = LR"json({
    "id":"win-island", "name":"Win Island",
    "version":")json" WIN_ISLAND_VERSION LR"json(", "license":"MIT", "by":"community", "experimental":true,
    "author":"vinci0007 (derived from devcode90)",
    "source":"https://github.com/vinci0007/win-island",
    "summary":"Local installation · lyrics, spectrum, holidays and system information.",
    "description":"Opens the installed standalone island. No download or automatic installation is provided.",
    "usage":"Open the installed app. Right-click the island for Settings. The local catalog can be disabled under General.",
    "uninstall":"--uninstall"
})json";
constexpr DWORD maxBytes = 1024 * 1024;
std::wstring Path() { return g_portStoragePath + L"\\addons.manifest.json"; }
std::wstring ExePath() {
    wchar_t file[32768]{};
    const DWORD n = GetModuleFileNameW(nullptr, file, ARRAYSIZE(file));
    return n && n < ARRAYSIZE(file) ? std::wstring(file,n) : L"";
}
bool IsInstalled() {
    const std::wstring exe = ExePath();
    const auto parent = g_portStoragePath.substr(0, g_portStoragePath.find_last_of(L"\\/"));
    if (!EqualsNoCase(parent + L"\\data", g_portStoragePath) ||
        !EqualsNoCase(parent.substr(parent.find_last_of(L"\\/")+1), id) ||
        !EqualsNoCase(exe, parent + L"\\" WIN_ISLAND_VERSION L"\\win-island.exe")) return false;
    SharedJson::Json info;
    return PortReadJson(parent + L"\\installed.json", &info) && info.Str("version") == WIN_ISLAND_VERSION_UTF8 &&
           info.Str("exe") == "win-island.exe";
}

bool Read(const std::wstring& path, std::string& content) {
    HANDLE file = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ|FILE_SHARE_DELETE, nullptr,
                              OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE) return false;
    LARGE_INTEGER bytes{}; DWORD n = 0;
    bool ok = GetFileSizeEx(file,&bytes) && bytes.QuadPart > 0 && bytes.QuadPart <= maxBytes;
    if (ok) {
        content.resize(static_cast<size_t>(bytes.QuadPart));
        ok = ReadFile(file,content.data(),static_cast<DWORD>(content.size()),&n,nullptr) && n == content.size();
    }
    CloseHandle(file);
    return ok;
}

// Reject incomplete, incompatible or ambiguous catalogs instead of replacing a
// working cache. Keep the upstream objects (including unfamiliar fields) intact.
bool Merge(std::string_view input, bool cached, std::string& output) {
    if (input.empty() || input.size() > maxBytes) return false;
    using namespace winrt::Windows::Data::Json;
    try {
        const auto raw = winrt::to_hstring(input);
        if (PortUtf8(raw) != input) return false;
        auto root = JsonObject::Parse(raw);
        auto list = root.GetNamedArray(L"addons");
        std::vector<std::wstring> ids;
        auto validFile = [](const JsonObject& file) {
            const std::wstring hash(file.GetNamedString(L"sha256"));
            const double size = file.GetNamedNumber(L"size", 0.0);
            return std::wstring_view(file.GetNamedString(L"url")).starts_with(L"https://") &&
                   hash.size()==64 && hash.find_first_not_of(L"0123456789abcdefABCDEF")==hash.npos &&
                   size >= 0 && size <= 9007199254740991.0 && std::floor(size)==size;
        };
        if (list.Size()>2048) return false;
        for (uint32_t i=0; i<list.Size(); ++i) {
            auto item = list.GetObjectAt(i);
            const std::wstring key(item.GetNamedString(L"id"));
            if (key.empty() || key.size()>128 || key.find_first_not_of(L"abcdefghijklmnopqrstuvwxyz0123456789-_")!=key.npos ||
                std::find(ids.begin(),ids.end(),key)!=ids.end()) return false;
            ids.push_back(key);
            if (key==id) {
                // Never turn an upstream package into a local uninstall action.
                if (!cached || i+1!=list.Size() || item.GetNamedString(L"uninstall")!=L"--uninstall") return false;
                list.RemoveAt(i);
                break;
            }
            for (PCWSTR field : {L"name", L"version", L"license", L"source"})
                if (item.GetNamedString(field).empty()) return false;
            for (PCWSTR field : {L"author",L"icon",L"summary",L"description",L"usage",L"by",L"uninstall"})
                if (item.HasKey(field) && item.GetNamedValue(field).ValueType()!=JsonValueType::Null) item.GetNamedString(field);
            if (item.HasKey(L"experimental")) item.GetNamedBoolean(L"experimental");
            if (item.HasKey(L"screenshots")) for (auto const& shot : item.GetNamedArray(L"screenshots")) shot.GetString();
            if (item.HasKey(L"files")) for (auto const& pair : item.GetNamedObject(L"files"))
                if (!validFile(pair.Value().GetObject())) return false;
            if (item.HasKey(L"extension") && item.GetNamedValue(L"extension").ValueType()!=JsonValueType::Null &&
                !validFile(item.GetNamedObject(L"extension"))) return false;
        }
        if (list.Size()==0) return false;
        list.Append(JsonValue::Parse(entry));
        auto merged = PortUtf8(root.Stringify());
        if (merged.empty() || merged.size()>maxBytes) return false;
        output = std::move(merged);
        return true;
    } catch (...) { return false; }
}

bool Prepare(bool online) {
    std::string input, merged;
    const auto dest = Path();
    const HRESULT hr = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    if (FAILED(hr) && hr != RPC_E_CHANGED_MODE) return false;
    bool ok = false;
    if (online) {
        const auto reply = HttpGetEx(L"raw.githubusercontent.com", L"/gelenmedya/rustyfiles/main/addons.json",
                                     true, L"WinIsland-Catalog/" WIN_ISLAND_VERSION, false);
        ok = reply.ok && reply.status==200 && Merge(reply.body, false, merged);
    } else {
        ok = Read(dest,input) && Merge(input,true,merged);
        if (!ok) {
            const auto exe = ExePath();
            ok = Read(exe.substr(0,exe.find_last_of(L"\\/")) + L"\\addons.official.json",input) && Merge(input,false,merged);
        }
    }
    if (SUCCEEDED(hr)) CoUninitialize();
    if (!ok) return false;
    if ((online ? Read(dest,input) : true) && input==merged) return true;
    return PortWriteAtomic(dest,merged);
}

enum class Mode { Default, Ours, Other };
Mode Classify(LSTATUS status, DWORD type, std::wstring_view value) {
    if (status == ERROR_FILE_NOT_FOUND) return Mode::Default;
    return status==ERROR_SUCCESS && type==REG_SZ && EqualsNoCase(value,Path()) ? Mode::Ours : Mode::Other;
}
Mode CurrentMode() {
    wchar_t value[32768]{}; DWORD bytes=sizeof(value), type=0;
    const LSTATUS status=RegGetValueW(HKEY_CURRENT_USER,L"Environment",variable,RRF_RT_ANY|RRF_NOEXPAND,&type,value,&bytes);
    auto mode=Classify(status,type,status==ERROR_SUCCESS && type==REG_SZ ? value : L"");
    if (mode!=Mode::Default) return mode;
    // An explicit machine-wide override is not ours to shadow.
    const auto machine=RegGetValueW(HKEY_LOCAL_MACHINE,L"SYSTEM\\CurrentControlSet\\Control\\Session Manager\\Environment",
                                    variable,RRF_RT_ANY|RRF_NOEXPAND,nullptr,nullptr,nullptr);
    return machine==ERROR_FILE_NOT_FOUND ? Mode::Default : Mode::Other;
}
// Called only by an explicit confirmation in Settings or the matching uninstall.
bool SetEnabled(bool enable) {
    if (!IsInstalled()) return false;
    if (enable && (CurrentMode()!=Mode::Default || !Prepare(false))) return false;
    if (CurrentMode()!=(enable ? Mode::Default : Mode::Ours)) return false;
    HKEY key{};
    if (RegOpenKeyExW(HKEY_CURRENT_USER,L"Environment",0,KEY_SET_VALUE,&key)!=ERROR_SUCCESS) return false;
    const auto path = Path();
    const auto rc = enable ? RegSetValueExW(key,variable,0,REG_SZ,reinterpret_cast<const BYTE*>(path.c_str()),
                                          static_cast<DWORD>((path.size()+1)*sizeof(wchar_t))) : RegDeleteValueW(key,variable);
    RegCloseKey(key);
    if (rc!=ERROR_SUCCESS) return false;
    DWORD_PTR ignored{};
    SendMessageTimeoutW(HWND_BROADCAST,WM_SETTINGCHANGE,0,reinterpret_cast<LPARAM>(L"Environment"),
                        SMTO_ABORTIFHUNG|SMTO_BLOCK,250,&ignored);
    return true;
}
bool Uninstall() {
    return CurrentMode()!=Mode::Ours || SetEnabled(false);
}
DWORD WINAPI Worker(void*) {
    double next=0;
    do {
        if (CurrentMode()!=Mode::Ours) { next=0; continue; }
        if (NowSeconds()<next) continue;
        if (GetFileAttributesW(Path().c_str()) == INVALID_FILE_ATTRIBUTES) Prepare(false);
        const bool ok=Prepare(true);
        Wh_Log(ok ? L"RustyFiles local catalog refreshed" : L"RustyFiles refresh unavailable; retaining local catalog");
        next=NowSeconds()+(ok ? 21600 : 1800);
    } while (WaitForSingleObject(g_stopEvent,60000)==WAIT_TIMEOUT);
    return 0;
}
} // namespace IslandCatalog
