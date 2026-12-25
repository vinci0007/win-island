// Included by the regression driver. No system hooks, players, hardware probes or network.
struct Usage { unsigned long long privKB, workingKB; DWORD handles,gdi,user; };
auto usage=[] {
    PROCESS_MEMORY_COUNTERS_EX pm{};
    DWORD handles=0;
    HANDLE self=GetCurrentProcess();
    if (!GetProcessMemoryInfo(self,reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&pm),sizeof(pm)) ||
        !GetProcessHandleCount(self,&handles)) throw std::runtime_error("process counters");
    return Usage{pm.PrivateUsage/1024,pm.WorkingSetSize/1024,handles,
                 GetGuiResources(self,GR_GDIOBJECTS),GetGuiResources(self,GR_USEROBJECTS)};
};
Settings load=GetSettingsCopy();
load.weather=load.airQuality=load.transfers=load.hardwareMonitorModule=true;
load.calendarTab=load.holidayTab=load.fileTrayModule=load.bluetoothTab=load.clipboardTab=true;
load.holidayShowPrevious=load.holidayShowNext=true;
load.lyrics=load.media=load.collapsedLyrics=load.collapsedLyricsRoller=true;
load.mainPillMediaSourcesVertical=false;
load.sizeScale=load.textScale=1.0f;
SharedState sample=state;
sample.media.available=true;
sample.weather.hasData=true;
sample.weather.weatherDesc=L"Cloudy • light breeze";
sample.media.positionTicks=150000000;
auto handleTypes=[] {
    struct Entry { PVOID object; ULONG_PTR pid; ULONG_PTR value; ULONG access; USHORT trace; USHORT type; ULONG attributes; ULONG reserved; };
    struct Table { ULONG_PTR count; ULONG_PTR reserved; Entry entries[1]; };
    struct UnicodeName { USHORT Length; USHORT MaximumLength; PWSTR Buffer; };
    using QuerySystem=LONG (NTAPI*)(ULONG,PVOID,ULONG,PULONG);
    using QueryObject=LONG (NTAPI*)(HANDLE,ULONG,PVOID,ULONG,PULONG);
    HMODULE native=GetModuleHandleW(L"ntdll.dll");
    auto qsi=reinterpret_cast<QuerySystem>(GetProcAddress(native,"NtQuerySystemInformation"));
    auto qo=reinterpret_cast<QueryObject>(GetProcAddress(native,"NtQueryObject"));
    std::unordered_map<std::wstring,int> counts;
    if (!qsi || !qo) return counts;
    std::vector<uint8_t> buffer(1024*1024);
    ULONG needed=0; LONG status;
    do { status=qsi(64,buffer.data(),static_cast<ULONG>(buffer.size()),&needed);
         if (status<0) buffer.resize(std::max<size_t>(buffer.size()*2,needed+65536));
    } while (status<0 && buffer.size()<64*1024*1024);
    if (status<0) return counts;
    const auto* table=reinterpret_cast<const Table*>(buffer.data());
    const auto pid=static_cast<ULONG_PTR>(GetCurrentProcessId());
    std::array<uint8_t,2048> info{};
    for (ULONG_PTR i=0;i<table->count;++i) {
        const auto& entry=table->entries[i];
        if (entry.pid!=pid || !entry.value) continue;
        if (qo(reinterpret_cast<HANDLE>(entry.value),2,info.data(),static_cast<ULONG>(info.size()),&needed)<0) continue;
        const auto* typeInfo=reinterpret_cast<const UnicodeName*>(info.data());
        if (typeInfo->Buffer && typeInfo->Length && typeInfo->Length<sizeof(info))
            ++counts[std::wstring(typeInfo->Buffer,typeInfo->Length/sizeof(wchar_t))];
    }
    return counts;
};
int frames=0;
int targetRecoveries=0;
const auto startTime=NowSeconds();
double t=startTime+200;
auto cycle=[&](int pass){
    if (pass%4==0) {
        renderer.Shutdown();
        if (!renderer.Initialize(hwnd)) return false;
    }
    sample.lyrics.lines=LyricsLines({{0,L"Previous"},{10000,L"A changing line of text  "+std::to_wstring(pass)},{20000,L"Next"}});
    load.lyricsFontSizePt=12+pass%4;
    load.textScale=1.0f+0.1f*(pass%3);
    for (bool player : {false,true}) {
        Activity panel{};panel.kind=player?IslandKind::Media:IslandKind::Idle;
        const auto render=[&](bool expanded){
            panel.width=expanded?380:520;panel.height=expanded?184:64;
            t+=0.25;sample.weather.lastUpdated=t;++frames;
            bool ok=renderer.Render(sample,load,panel,std::nullopt,panel.width,panel.height,0,expanded,false,expanded,t);
            if (!ok && renderer.NeedsRebuild()) {
                // Mirror the app's target-loss recovery path before declaring a failed frame.
                renderer.Shutdown();
                if (!renderer.Initialize(hwnd)) return false;
                ++targetRecoveries;
                g_layoutDirty=true; g_forceFullPaint=true;
                ok=renderer.Render(sample,load,panel,std::nullopt,panel.width,panel.height,0,expanded,false,expanded,t+0.01);
            }
            return ok;
        };
        g_lyricsTabAvailable=player;
        const auto ids=DashboardTabIds(load,player);
        for (int i=0;i<static_cast<int>(ids.size());++i) {
            g_idleTab=i;
            // A collapsed frame resets the carousel so every page reaches its full render path.
            for (bool expanded : {false,true,true}) {
                if (!render(expanded)) {
                    std::cerr << "STRESS_RENDER_FAIL pass=" << pass << " media=" << player
                              << " tab=" << i << " id=" << ids[i] << " expanded=" << expanded
                              << " size=" << panel.width << 'x' << panel.height
                              << " recreate=" << renderer.NeedsRebuild() << std::endl;
                    return false;
                }
            }
        }
    }
    g_lyricsTabAvailable=false;
    return true;
};
bool ok=true;
for (int i=0;i<8 && ok;++i) ok=cycle(i);
const Usage baseline=usage();
const auto baselineTypes=handleTypes();
Usage last=baseline;
std::unordered_map<std::wstring,int> finalTypes=baselineTypes;
std::cout<<"STRESS cycles="<<count<<" baseline_private_kib="<<baseline.privKB<<" handles="<<baseline.handles
         <<" gdi="<<baseline.gdi<<" user="<<baseline.user<<std::endl;
for (int i=0;i<count && ok;++i) {
    ok=cycle(i+8);
    if ((i+1)%10==0 || i+1==count) {
        last=usage();
        finalTypes=handleTypes();
        std::cout<<"SAMPLE cycle="<<i+1<<" private_kib="<<last.privKB<<" working_kib="<<last.workingKB
                 <<" handles="<<last.handles<<" gdi="<<last.gdi<<" user="<<last.user<<std::endl;
    }
}
check(ok,"repeat idle and media dashboards, lyric changes and target recreation");
check(last.gdi<=baseline.gdi+3 && last.user<=baseline.user+3,"GDI and USER objects remain bounded");
check(last.handles<=baseline.handles+12,"kernel handles remain bounded");
check(last.privKB<=baseline.privKB+32768,"post-warmup private growth below 32 MiB");
for (const auto& [type,after] : finalTypes) {
    const int before=baselineTypes.contains(type)?baselineTypes.at(type):0;
    if (after!=before) std::wcout<<L"HANDLE_TYPE "<<type<<L" baseline="<<before<<L" final="<<after<<std::endl;
}
std::cout<<"STRESS frames="<<frames<<" target_recoveries="<<targetRecoveries
         <<" elapsed_s="<<NowSeconds()-startTime<<std::endl;
