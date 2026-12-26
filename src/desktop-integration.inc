// Portable storage, opt-in sign-in launch and registered notification senders.
namespace DesktopIntegration {
std::wstring ExePath() {
    wchar_t path[32768]{};
    DWORD n=GetModuleFileNameW(nullptr,path,ARRAYSIZE(path));
    return n && n<ARRAYSIZE(path) ? std::wstring(path,n) : L"";
}
std::wstring ParentDirectory(std::wstring path) {
    while (!path.empty() && (path.back()==L'\\' || path.back()==L'/')) path.pop_back();
    const size_t slash=path.find_last_of(L"\\/");
    return slash==std::wstring::npos?L"":path.substr(0,slash);
}
std::wstring BaseName(std::wstring_view path) {
    const size_t slash=path.find_last_of(L"\\/");
    return std::wstring(slash==std::wstring_view::npos?path:path.substr(slash+1));
}
bool IsRustyFilesAddonPath(std::wstring_view exePath) {
    const auto versionDir=ParentDirectory(std::wstring(exePath));
    const auto addonDir=ParentDirectory(versionDir);
    const auto addonsDir=ParentDirectory(addonDir);
    return EqualsNoCase(BaseName(addonDir),L"win-island") && EqualsNoCase(BaseName(addonsDir),L"addons");
}
bool HasRustyFilesLookEnvironment() {
    wchar_t value[32768]{};
    const DWORD count=GetEnvironmentVariableW(L"RUSTYFILES_LOOK",value,ARRAYSIZE(value));
    return count>0 && count<ARRAYSIZE(value);
}
std::wstring StableAppDataDirectory() {
    wchar_t isolatedConfig[32768]{};
    const DWORD isolatedCount=GetEnvironmentVariableW(L"RUSTYFILES_CONFIG_DIR",isolatedConfig,ARRAYSIZE(isolatedConfig));
    if (isolatedCount>0 && isolatedCount<ARRAYSIZE(isolatedConfig))
        return std::wstring(isolatedConfig)+L"\\win-island-profile";
    wchar_t appData[MAX_PATH]{};
    if (FAILED(SHGetFolderPathW(nullptr,CSIDL_APPDATA,nullptr,SHGFP_TYPE_CURRENT,appData)) || !appData[0]) return {};
    return std::wstring(appData)+L"\\WinIsland";
}
std::wstring StartupCommand() {
    return L"\""+ExePath()+L"\" --data-dir \""+g_portStoragePath+L"\"";
}
constexpr wchar_t runKey[]=L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";
std::wstring StartupValue() {
    wchar_t value[32768]{};DWORD bytes=sizeof(value);
    if(RegGetValueW(HKEY_CURRENT_USER,runKey,L"WinIsland",RRF_RT_REG_SZ,nullptr,value,&bytes)!=ERROR_SUCCESS)return {};
    return value;
}
bool StartupEnabled() { return !g_portIsolated && EqualsNoCase(StartupValue(),StartupCommand()); }
bool SetStartup(bool enable) {
    // Never let an isolated test/profile change the real account's sign-in state.
    if(g_portIsolated)return false;
    const auto existing=StartupValue();
    if(!existing.empty()&&!EqualsNoCase(existing,StartupCommand()))return false;
    if(!enable&&existing.empty())return true;
    HKEY key{};if(RegCreateKeyExW(HKEY_CURRENT_USER,runKey,0,nullptr,0,KEY_SET_VALUE,nullptr,&key,nullptr)!=ERROR_SUCCESS)return false;
    const auto command=StartupCommand();
    auto rc=enable?RegSetValueExW(key,L"WinIsland",0,REG_SZ,reinterpret_cast<const BYTE*>(command.c_str()),static_cast<DWORD>((command.size()+1)*sizeof(wchar_t))):RegDeleteValueW(key,L"WinIsland");
    RegCloseKey(key);return rc==ERROR_SUCCESS||(!enable&&rc==ERROR_FILE_NOT_FOUND);
}
bool MigrateLegacyData(const std::wstring& directory) {
    // Copy, never move/overwrite: an interrupted migration is safe to retry and
    // the old data folder remains a backup. A corrupt new file is authoritative.
    const wchar_t* files[]={L"settings.json",L"runtime-values.json",L"notification-sources.json",L"media-sources.json",L"holiday-calendar.json"};
    const auto exe=ExePath();const auto exeDir=ParentDirectory(exe);
    std::vector<std::wstring> legacy={directory+L"\\data"};
    if(IsRustyFilesAddonPath(exe)) legacy.push_back(exeDir); // 0.1.2 test installs used the version folder
    const auto parent=ParentDirectory(exeDir);SharedJson::Json marker;
    if(EqualsNoCase(BaseName(parent),L"win-island") &&
       PortReadJson(parent+L"\\installed.json",&marker) && marker.Str("exe")=="win-island.exe")
        legacy.push_back(parent+L"\\data");
    for(auto name:files){
        const auto dest=directory+L"\\"+name;
        if(GetFileAttributesW(dest.c_str())!=INVALID_FILE_ATTRIBUTES)continue;
        for(const auto& source:legacy){const auto old=source+L"\\"+name;
            if(GetFileAttributesW(old.c_str())==INVALID_FILE_ATTRIBUTES)continue;
            if(!CopyFileW(old.c_str(),dest.c_str(),TRUE)&&GetLastError()!=ERROR_FILE_EXISTS)return false;
            break;
        }
    }
    return true;
}
void DiscoverNotificationSources() {
    if(g_portIsolated)return;
    const HRESULT init=CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED);
    // Only registered notification senders, not every installed application.
    HKEY settings{};
    if(RegOpenKeyExW(HKEY_CURRENT_USER,L"Software\\Microsoft\\Windows\\CurrentVersion\\Notifications\\Settings",0,KEY_READ,&settings)==ERROR_SUCCESS){
        for(DWORD i=0;i<512;++i){
            wchar_t id[512]{};DWORD size=ARRAYSIZE(id);
            auto rc=RegEnumKeyExW(settings,i,id,&size,nullptr,nullptr,nullptr,nullptr);
            if(rc==ERROR_NO_MORE_ITEMS)break;if(rc!=ERROR_SUCCESS)continue;
            std::wstring name;
            wchar_t display[1024]{};DWORD bytes=sizeof(display);
            const auto key=L"Software\\Classes\\AppUserModelId\\"+std::wstring(id);
            for(HKEY root:{HKEY_CURRENT_USER,HKEY_LOCAL_MACHINE}){
                bytes=sizeof(display);
                if(RegGetValueW(root,key.c_str(),L"DisplayName",RRF_RT_REG_SZ,nullptr,display,&bytes)==ERROR_SUCCESS){
                    wchar_t resolved[1024]{};
                    if(display[0]==L'@'&&SUCCEEDED(SHLoadIndirectString(display,resolved,ARRAYSIZE(resolved),nullptr)))name=resolved;
                    else if(display[0]!=L'@')name=display;
                    if(!name.empty())break;
                }
            }
            if(name.empty()){
                const auto parsing=L"shell:AppsFolder\\"+std::wstring(id);
                ComPtr<IShellItem> item;
                if(SUCCEEDED(SHCreateItemFromParsingName(parsing.c_str(),nullptr,IID_PPV_ARGS(&item)))){
                    PWSTR text=nullptr;if(SUCCEEDED(item->GetDisplayName(SIGDN_NORMALDISPLAY,&text))){name=text;CoTaskMemFree(text);}
                }
            }
            // Names from live notification history will merge with these later.
            if(name.empty())name=id;
            PortRememberNotificationSource(name);
        }
        RegCloseKey(settings);
    }
    if(SUCCEEDED(init))CoUninitialize();
}
} // namespace DesktopIntegration
