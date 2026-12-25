// Public, read-only annual calendar synchronization. Source is a curated
// transcription of State Council notices, not an official government API.
std::atomic<bool> g_holidaySyncBusy{false};
int SyncHolidayCalendars(int year) {
    int success=0;
    for(int current=year;current<=std::min(2100,year+1);++current) {
        const auto path=L"/NateScarlet/holiday-cn/master/"+std::to_wstring(current)+L".json";
        const auto result=HttpGetEx(L"raw.githubusercontent.com",path.c_str(),true,L"WinIsland-HolidayCalendar/" WIN_ISLAND_VERSION,false);
        if(!result.ok||result.status!=200||result.body.empty()||result.body.size()>256*1024)continue;
        SharedJson::Json root;std::vector<HolidayEvent> validated;
        if(!SharedJson::ParseJson(result.body,&root)||!ReadHolidayCalendarJson(root,&validated))continue;
        const auto* storedYear=root.Get("year");if(!storedYear||static_cast<int>(storedYear->num)!=current)continue;
        const auto file=g_portStoragePath+L"\\holiday-calendar-"+std::to_wstring(current)+L".json";
        if(PortWriteAtomic(file,result.body))++success;
    }
    return success;
}
DWORD WINAPI HolidayCalendarThreadProc(void*) {
    double retry=-1;
    while(WaitForSingleObject(g_stopEvent,60000)==WAIT_TIMEOUT) {
        const auto settings=CurrentSettings();
        SYSTEMTIME date{};GetLocalTime(&date);
        if (settings->holidayYear != date.wYear && g_hwnd) {
            PostMessageW(g_hwnd,WM_APP_RELOAD_PORT_SETTINGS,0,0);
            retry=-1;
        }
        if(!settings->holidayOnlineSync||NowSeconds()<retry)continue;
        if(g_holidaySyncBusy.exchange(true))continue;
        const int result=SyncHolidayCalendars(date.wYear);
        g_holidaySyncBusy=false;retry=NowSeconds()+(result?86400:3600);
        if(result&&g_hwnd)PostMessageW(g_hwnd,WM_APP_RELOAD_PORT_SETTINGS,0,0);
    }
    return 0;
}
