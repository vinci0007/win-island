// Portable storage, opt-in sign-in launch and registered notification senders.
namespace DesktopIntegration {
std::wstring ExePath() {
    wchar_t path[32768]{};
    DWORD n=GetModuleFileNameW(nullptr,path,ARRAYSIZE(path));
    return n && n<ARRAYSIZE(path) ? std::wstring(path,n) : L"";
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
    std::vector<std::wstring> legacy={directory+L"\\data"};
    const auto exe=ExePath();const auto slash=exe.find_last_of(L"\\/");
    const auto exeDir=slash==std::wstring::npos?L".":exe.substr(0,slash);
    const auto parent=exeDir.substr(0,exeDir.find_last_of(L"\\/"));SharedJson::Json marker;
    if(EqualsNoCase(parent.substr(parent.find_last_of(L"\\/")+1),L"win-island") &&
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
