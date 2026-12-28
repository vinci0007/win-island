#define DYNAMIC_ISLAND_REGRESSION
#include "../src/win-island.cpp"
#include <psapi.h>
#include <iostream>
#include <fstream>

int wmain(int argc, wchar_t** argv) {
    if (argc == 2 && std::wstring_view(argv[1]) == L"--network-probe") {
        double up=0.0,down=0.0;GetNetworkUsage(up,down);
        for(int sample=0;sample<3;++sample){
            Sleep(1000);GetNetworkUsage(up,down);
            std::cout<<"sample="<<sample<<" physical_active_adapters="<<g_networkSamples.size()
                     <<" upload_bytes_per_sec="<<up<<" download_bytes_per_sec="<<down<<std::endl;
            if(!std::isfinite(up)||!std::isfinite(down)||up<0||down<0)return 1;
        }
        return 0;
    }
    if (argc == 2 && std::wstring_view(argv[1]) == L"--disk-probe") {
        SystemSnapshot sample;ReadActiveLogicalDisk(sample,true);
        for(int i=0;i<3;++i){Sleep(1000);ReadActiveLogicalDisk(sample,true);
            std::wcout<<L"sample="<<i<<L" supported="<<sample.activeDiskSupported<<L" active="<<sample.activeDisk
                <<L" read_Bps="<<sample.activeDiskReadBytes<<L" write_Bps="<<sample.activeDiskWriteBytes<<std::endl;}
        ReadActiveLogicalDisk(sample,false);return 0;
    }
    if (argc != 3) return 2;
    SetConsoleOutputCP(CP_UTF8);
    CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    g_portStoragePath = argv[1];
    g_portSettingsPath = g_portStoragePath + L"\\settings.json";
    g_portValuesPath = g_portStoragePath + L"\\runtime-values.json";
    g_portLogPath = g_portStoragePath + L"\\regression.log";
    g_portNotificationSourcesPath = g_portStoragePath + L"\\notification-sources.json";
    if (!PortReloadSettingsJson()) return 3;
    PortReloadRuntimeValues();
    LoadSettings();
    // Tests opt into modules disabled by default; no network workers are started.
    int failures = 0, checks = 0;
    auto check = [&](bool ok, const char* name) {
        ++checks;
        std::cout << (ok ? "PASS " : "FAIL ") << name << std::endl;
        if (!ok) ++failures;
    };
    check(ResolvePillZOrderMode(L"",true)==PillZOrderMode::AlwaysOnTop &&
              ResolvePillZOrderMode(L"",false)==PillZOrderMode::Automatic &&
              ResolvePillZOrderMode(L"auto",true)==PillZOrderMode::Automatic,
          "legacy AlwaysOnTop profiles are retained only when the new mode key is absent");
    check(!PillShouldBeTopmost(PillZOrderMode::Automatic,false) &&
              PillShouldBeTopmost(PillZOrderMode::Automatic,true) &&
              PillShouldBeTopmost(PillZOrderMode::AlwaysOnTop,false) &&
              !PillShouldBeTopmost(PillZOrderMode::HideOnOverlap,true),
          "automatic, always-on-top and hide-on-overlap z-order policies are distinct");
    check(!PillShouldHideForOverlap(PillZOrderMode::Automatic,true) &&
              PillShouldHideEntireCapsule(PillZOrderMode::HideOnOverlap,OverlapHideMode::WholeCapsule,true) &&
              !PillShouldHideEntireCapsule(PillZOrderMode::HideOnOverlap,OverlapHideMode::MediaInfo,true),
          "overlap hide scope distinguishes whole capsule from partial media/info hiding");
    check(PillInteractionLockEnabled(true,PillZOrderMode::AlwaysOnTop) &&
              !PillInteractionLockEnabled(true,PillZOrderMode::Automatic) &&
              !PillInteractionLockEnabled(true,PillZOrderMode::HideOnOverlap),
          "click-through interaction lock is effective only in always-on-top mode");
    {
        PillInteractionLockState state;
        check(PillInteractionIsLocked(true,true,10.0,1000,state) &&
                  PillInteractionIsLocked(true,true,10.999,1000,state) &&
                  !PillInteractionIsLocked(true,true,11.0,1000,state) &&
                  !PillInteractionIsLocked(true,true,12.0,1000,state),
              "interaction lock passes clicks until the configured hover dwell, then unlocks until leave");
        check(PillInteractionIsLocked(true,false,12.1,1000,state) &&
                  PillInteractionIsLocked(true,true,12.2,1000,state) &&
                  !PillInteractionIsLocked(false,true,12.3,1000,state),
              "leaving relocks and restarts the dwell while disabling lock restores interaction");
        state = {};
        check(PillInteractionIsLocked(true,true,20.0,1,state) &&
                  !PillInteractionIsLocked(true,true,20.25,1,state) &&
                  PillInteractionIsLocked(true,false,21.0,9000,state) &&
                  PillInteractionIsLocked(true,true,21.1,9000,state) &&
                  PillInteractionIsLocked(true,true,26.099,9000,state) &&
                  !PillInteractionIsLocked(true,true,26.1,9000,state),
              "interaction unlock dwell clamps to 250 ms–5000 ms");
    }
    {
        const auto settingsBeforeLock=g_portSettingsJson;
        SharedJson::Json enabled;enabled.type=SharedJson::Json::Type::Bool;enabled.b=true;
        SharedJson::Json delay;delay.type=SharedJson::Json::Type::Number;delay.num=1375;
        for(auto& [key,value]:g_portSettingsJson.obj) {
            if(key=="Behavior.InteractionLock") value=enabled;
            else if(key=="Behavior.InteractionUnlockDelayMs") value=delay;
        }
        LoadSettings();
        check(CurrentSettings()->interactionLock&&CurrentSettings()->interactionUnlockDelayMs==1375,
              "interaction lock and dwell delay load from the persisted settings types");
        g_portSettingsJson=settingsBeforeLock;LoadSettings();
    }
    check(PillAlphaForTransparency(0)==1.0f && PillAlphaForTransparency(25)==0.75f &&
              PillAlphaForTransparency(100)==0.0f && PillAlphaForTransparency(140)==0.0f,
          "higher user-facing transparency always yields lower surface alpha");
    {
        Settings policy{};policy.pillZOrderMode=PillZOrderMode::Automatic;policy.overlapHideMode=OverlapHideMode::WholeCapsule;
        Activity main{};main.kind=IslandKind::Media;main.width=450;main.height=120;
        std::optional<Activity> extra;policy.mediaKeepMainInfo=true;policy.mediaPillClock=true;
        ApplyOverlapContentPolicy(policy,main,extra,true);
        check(policy.mediaKeepMainInfo&&!policy.suppressMainInfoOnOverlap&&main.kind==IslandKind::Media,
              "overlap scope is inert in automatic mode");
        policy.pillZOrderMode=PillZOrderMode::HideOnOverlap;policy.overlapHideMode=OverlapHideMode::MainPillInfo;
        ApplyOverlapContentPolicy(policy,main,extra,true);
        check(policy.suppressMainInfoOnOverlap&&!policy.mediaKeepMainInfo&&!policy.mediaPillClock&&main.kind==IslandKind::Media,
              "hide-main-info retains media while removing and remeasuring the main section");
        policy.overlapHideMode=OverlapHideMode::MediaInfo;main.kind=IslandKind::Media;main.width=450;main.height=120;
        policy.mediaKeepMainInfo=true;policy.mainPillMediaSourcesVertical=true;policy.collapsedLyrics=true;policy.lyrics=true;
        ApplyOverlapContentPolicy(policy,main,extra,true);
        check(main.kind==IslandKind::Idle&&!policy.mainPillMediaSourcesVertical&&!policy.collapsedLyrics&&!policy.lyrics,
              "hide-media replaces media with normally measured main information");
        policy.overlapHideMode=OverlapHideMode::MainPillInfo;main.kind=IslandKind::Idle;main.width=220;main.height=44;
        extra=Activity{};extra->kind=IslandKind::Idle;extra->width=180;
        ApplyOverlapContentPolicy(policy,main,extra,true);
        check(main.width==0&&main.height==0&&!extra,
              "hide-main-info has no empty info capsule or retained empty layout slots");
    }
    {
        const auto sources=g_notificationSources;
        g_notificationSources.clear();
        PortRememberNotificationSource(L"Synthetic Registered Sender");
        const auto read=PortReadNotificationSources();
        PortRememberNotificationSource(L"Synthetic Registered Sender");
        check(read.size()==1&&read[0]==L"Synthetic Registered Sender"&&PortReadNotificationSources().size()==1,
              "notification sources are persisted idempotently and do not require a visible toast");
        g_notificationSources=sources;PortSaveNotificationSourcesLocked();
    }
    {
        const std::wstring hostExe=L"C:\\Users\\test\\rustyfiles\\data\\addons\\win-island\\0.1.3\\win-island.exe";
        const std::wstring portableExe=L"C:\\Tools\\win-island\\win-island.exe";
        check(DesktopIntegration::IsRustyFilesAddonPath(hostExe),"versioned RustyFiles add-on install is recognized for stable profile storage");
        check(!DesktopIntegration::IsRustyFilesAddonPath(portableExe),"portable Win Island keeps its executable-local profile");
        const auto appData=DesktopIntegration::StableAppDataDirectory();
        check(!appData.empty()&&EqualsNoCase(DesktopIntegration::BaseName(appData),L"WinIsland"),
              "RustyFiles add-on settings use a stable per-user AppData directory");
        wchar_t previousConfig[32768]{};
        const DWORD oldCount=GetEnvironmentVariableW(L"RUSTYFILES_CONFIG_DIR",previousConfig,ARRAYSIZE(previousConfig));
        SetEnvironmentVariableW(L"RUSTYFILES_CONFIG_DIR",L"C:\\isolated-rustyfiles-config");
        const auto isolatedData=DesktopIntegration::StableAppDataDirectory();
        check(EqualsNoCase(isolatedData,L"C:\\isolated-rustyfiles-config\\win-island-profile"),
              "isolated RustyFiles copies keep the add-on profile inside their test config root");
        SetEnvironmentVariableW(L"RUSTYFILES_CONFIG_DIR",oldCount>0&&oldCount<ARRAYSIZE(previousConfig)?previousConfig:nullptr);
    }
    {
        const std::wstring oldClass=kWindowClass,oldQuitEvent=kAppQuitEventName;
        const bool oldScoped=g_portProfileScopedInstance;
        ConfigureProfileScopedInstanceIdentity(L"C:\\Profiles\\WinIsland");
        const std::wstring firstClass=kWindowClass,firstEvent=kAppQuitEventName;
        ConfigureProfileScopedInstanceIdentity(L"c:/profiles/winisland/");
        const bool sameProfile=firstClass==kWindowClass&&firstEvent==kAppQuitEventName;
        ConfigureProfileScopedInstanceIdentity(L"C:\\Profiles\\RustyFiles\\win-island-profile");
        check(sameProfile&&firstClass!=kWindowClass&&firstEvent!=kAppQuitEventName&&g_portProfileScopedInstance,
              "host-managed instance identity is stable per data profile and distinct from portable Win Island");
        wcscpy_s(kWindowClass,oldClass.c_str());wcscpy_s(kAppQuitEventName,oldQuitEvent.c_str());
        g_portProfileScopedInstance=oldScoped;
    }
    {
        const std::wstring lookPath=g_portStoragePath+L"\\rustyfiles-look.json";
        const std::string look=R"({"version":1,"theme":"dark","language":"en","accent":"#29F7FF","font":"Segoe UI","text_percent":112,"material":"acrylic","colors":{"window":"#20202066","content":"#14141473","card":"#2C2C2C","text":"#FFFFFFF0","text_secondary":"#FFFFFFB3","text_tertiary":"#FFFFFF75","border":"#FFFFFF14","divider":"#FFFFFF12","accent_text":"#000000E6","hover":"#FFFFFF0F","pressed":"#FFFFFF1A","selection":"#FFFFFF16","danger":"#FF99A4"}})";
        check(PortWriteAtomic(lookPath,look)&&SetEnvironmentVariableW(L"RUSTYFILES_LOOK",lookPath.c_str())&&
              RefreshRustyFilesLook(true),"RustyFiles look.json is discovered from the process environment");
        const auto parsed=CurrentRustyFilesLook();
        check(parsed.valid&&parsed.theme==L"dark"&&parsed.language==L"en"&&parsed.font==L"Segoe UI"&&
              parsed.textPercent==112&&parsed.material==L"acrylic"&&parsed.secondaryColor==L"#FFFFFFB3"&&
              parsed.cardColor==L"#2C2C2C"&&parsed.tertiaryColor==L"#FFFFFF75"&&
              parsed.dividerColor==L"#FFFFFF12"&&parsed.accentTextColor==L"#000000E6"&&
              parsed.hoverColor==L"#FFFFFF0F"&&parsed.pressedColor==L"#FFFFFF1A"&&
              parsed.selectionColor==L"#FFFFFF16"&&parsed.dangerColor==L"#FF99A4",
              "look.json theme, language, font, text size, material and defined palette fields are parsed");
        LoadSettings();
        const auto looked=CurrentSettings();
        check(looked->fontFamily==L"Segoe UI"&&std::fabs(looked->textScale-1.12f)<0.001f&&
              looked->backdropMaterial==BackdropMaterial::Acrylic&&looked->language==L"en"&&
              looked->rustyFilesLookPalette&&std::fabs(looked->rustyFilesCardColor.r-0.173f)<0.01f&&
              std::fabs(looked->textPrimaryColor.a-240.0f/255.0f)<0.01f,
              "live look values preserve surface tokens and authored text alpha");
        const auto settingsBeforeOptOut=g_portSettingsJson;
        SharedJson::Json optOut;optOut.type=SharedJson::Json::Type::Bool;optOut.b=false;
        for(auto& [key,value]:g_portSettingsJson.obj) {
            if(key=="Themes.FollowRustyFilesLook") { value=optOut; break; }
        }
        LoadSettings();
        check(!CurrentSettings()->rustyFilesLookPalette&&std::fabs(CurrentSettings()->textScale-1.0f)<0.001f,
              "follow-look opt-out returns appearance and text size to local settings");
        g_portSettingsJson=settingsBeforeOptOut;LoadSettings();
        PortWriteAtomic(lookPath,"{ malformed");Sleep(20);
        check(!RefreshRustyFilesLook(true)&&CurrentRustyFilesLook().valid&&
              CurrentRustyFilesLook().theme==L"dark",
              "malformed atomic look updates retain the last valid appearance");
        const std::string blackLook=R"({"version":1,"theme":"black","language":"en","material":"mica","colors":{"window":"#00000000","content":"#00000000"}})";
        PortWriteAtomic(lookPath,blackLook);Sleep(20);RefreshRustyFilesLook(true);LoadSettings();
        check(CurrentSettings()->backdropMaterial==BackdropMaterial::None&&
              CurrentSettings()->pillBgColor.r==0.0f&&CurrentSettings()->pillBgColor.a==1.0f,
              "black look stays opaque and disables material backdrops");
        const std::string micaLook=R"({"version":1,"theme":"dark","language":"en","material":"mica_alt","colors":{"content":"#202020FF"}})";
        PortWriteAtomic(lookPath,micaLook);Sleep(20);RefreshRustyFilesLook(true);LoadSettings();
        check(CurrentSettings()->backdropMaterial==BackdropMaterial::MicaAlt,
              "mica_alt look selects the native Mica Alt path");
        check(DeleteFileW(lookPath.c_str())&&RefreshRustyFilesLook(true)&&!CurrentRustyFilesLook().valid,
              "deleting look.json clears the host override for settings fallback");
        SetEnvironmentVariableW(L"RUSTYFILES_LOOK",nullptr);LoadSettings();
    }
    std::vector<uint8_t> impulse(33 * 33); impulse[16 * 33 + 16] = 255;
    const auto gaussian = CylinderLyrics::GaussianAlpha(impulse, 33, 33, 1.2f);
    check(gaussian[16 * 33 + 16] < 255 && gaussian[16 * 33 + 18] > 0,
          "Gaussian blur spreads pixels, not just opacity");
    check(gaussian[16 * 33 + 14] == gaussian[16 * 33 + 18] &&
          gaussian[14 * 33 + 16] == gaussian[18 * 33 + 16] && gaussian[0] == 0,
          "Gaussian symmetric kernel and transparent outer region");
    check(CylinderLyrics::GaussianAlpha(impulse, 33, 33, 0.0f) == impulse,
          "focal plane retains unblurred mask");
    g_clickExpanded = false; g_clickExpandedUntil = 0;
    UpdateExpandedLeaveHold(100, true, true, 3, false);
    UpdateExpandedLeaveHold(1000, true, true, 3, false);
    check(g_clickExpanded && g_clickExpandedUntil == 0, "hover never starts timeout, even stationary");
    UpdateExpandedLeaveHold(1001, false, true, 3, false);
    check(g_clickExpandedUntil == 1004, "exit starts 3-second deadline");
    UpdateExpandedLeaveHold(1002.9, false, true, 3, false);
    check(g_clickExpanded && g_clickExpandedUntil == 1004, "outside activity cannot refresh deadline");
    UpdateExpandedLeaveHold(1004, false, true, 3, false);
    check(!g_clickExpanded, "exit timeout collapses");
    UpdateExpandedLeaveHold(1005, true, true, 3, false);
    UpdateExpandedLeaveHold(1006, false, true, 3, false);
    UpdateExpandedLeaveHold(1008, true, true, 3, false);
    check(g_clickExpanded && g_clickExpandedUntil == 0, "return cancels timeout");
    g_clickExpanded = false;
    UpdateExpandedLeaveHold(1009, true, false, 3, false);
    check(!g_clickExpanded, "click mode does not expand on hover");
    g_clickExpanded = true;
    UpdateExpandedLeaveHold(1010, false, false, 3, false);
    UpdateExpandedLeaveHold(1013, false, false, 3, false);
    check(!g_clickExpanded, "click mode collapses only after exit delay");
    g_clickExpanded=false;UpdateExpandedLeaveHold(1020,true,true,0,false);UpdateExpandedLeaveHold(1021,false,true,0,false);
    check(g_clickExpanded&&g_clickExpandedUntil==0,"zero delay means an expanded card never auto-collapses");
    g_clickExpanded=false;g_clickExpandedUntil=0;

    SYSTEMTIME date{}; date.wYear=2026; date.wMonth=2; date.wDay=17;
    auto lunar = ChineseLunarFor(date);
    check(lunar.valid && lunar.year == 2026 && lunar.month == 1 && lunar.day == 1, "2026 Spring Festival lunar date");
    date.wYear=2024; date.wMonth=2; date.wDay=9; lunar=ChineseLunarFor(date);
    check(lunar.valid && lunar.month == 12 && lunar.day == 30, "lunar new year eve boundary");
    date.wYear=2023; date.wMonth=3; date.wDay=22; lunar=ChineseLunarFor(date);
    check(lunar.valid && lunar.leapMonth && lunar.month == 2 && lunar.day == 1, "leap lunar month");
    lunar.month = 5; lunar.day = 5;
    check(MainPillLunarHolidays(lunar).empty(), "leap month is not a duplicate festival");

    WNDCLASSW wc{}; wc.lpfnWndProc=DefWindowProcW; wc.hInstance=GetModuleHandleW(nullptr); wc.lpszClassName=L"DynamicIslandRegressionHidden";
    RegisterClassW(&wc);
    HWND hwnd=CreateWindowExW(WS_EX_LAYERED|WS_EX_TOOLWINDOW,wc.lpszClassName,L"Regression hidden",WS_POPUP,0,0,900,400,nullptr,nullptr,wc.hInstance,nullptr);
    Renderer renderer;
    check(renderer.Initialize(hwnd), "D2D and DWrite initialization");
    auto enableTestModules=[](Settings& s){
        s.weather=s.airQuality=s.transfers=s.hardwareMonitorModule=true;
        s.calendarTab=s.holidayTab=s.fileTrayModule=s.bluetoothTab=s.clipboardTab=true;
        s.lyrics=s.media=true;
    };
    Settings settings=GetSettingsCopy();enableTestModules(settings);settings.mainPillColumnLayoutEnabled=false;
    check(settings.lyricsFontFamily==L"华文行楷" && settings.lyricsFontSizePt==17,
          "lyrics default to 华文行楷 17pt");
    check(renderer.LyricsFormatFamilyForTest(settings)==L"华文行楷",
          "DirectWrite resolves the requested lyric family");
    check(renderer.LyricsFamilyInstalledForTest(L"Segoe UI"), "system DirectWrite fallback is available");
    check(std::fabs(renderer.LyricsFormatSizeForTest(settings)-LyricsFontPointsToDip(17))<0.01f,
          "17 typographic points convert to 22.667 DIPs");
    Settings customLyrics=settings; customLyrics.lyricsFontFamily=L"Segoe UI"; customLyrics.lyricsFontSizePt=18;
    check(renderer.LyricsFormatFamilyForTest(customLyrics)==L"Segoe UI" &&
          std::fabs(renderer.LyricsFormatSizeForTest(customLyrics)-24.0f)<0.01f,
          "custom lyric family and point size rebuild the format");
    settings=GetSettingsCopy();enableTestModules(settings);settings.mainPillColumnLayoutEnabled=false;
    SharedState state;
    state.system.cpuPercent=12; state.system.memoryPercent=48; state.system.gpuPercent=7;
    state.system.netUpMbps=1.2; state.system.netDownMbps=3.4;
    state.system.netUpBytesPerSec=1250000.0; state.system.netDownBytesPerSec=24500000.0;
    settings.mainPillShowDate=true; settings.mainPillShowTime=true; settings.mainPillShowWeekday=true;
    settings.mainPillShowHoliday=false; settings.mainPillShowLunar=false;
    settings.mainPillShowLunarHoliday=false; settings.mainPillShowLegalHoliday=false;
    settings.hardwareMonitorInPill=true;
    settings.mainPillHardwareCpu=true; settings.mainPillHardwareGpu=true; settings.mainPillHardwareRam=true;
    settings.mainPillHardwareDisk=false; settings.mainPillHardwareUpload=true; settings.mainPillHardwareDownload=true;
    settings.mainPillMediaSourcesVertical=false;
    auto m=renderer.MeasureIdleStrip(state, settings, NowSeconds());
    check(m.timeTwoRows && m.timeRow1.find(L':')==std::wstring::npos && m.timeRow2.find(L':')!=std::wstring::npos, "date above clock and weekday");
    check(m.hardwareRow1.find(L"CPU")!=std::wstring::npos && m.hardwareRow1.find(L"GPU")!=std::wstring::npos && m.hardwareRow2.find(L"RAM")!=std::wstring::npos, "CPU+GPU above RAM");
    check(m.networkTwoRows && m.networkRow1.find(L"1.3 MB/s")!=std::wstring::npos &&
          m.networkRow2.find(L"24.5 MB/s")!=std::wstring::npos && m.networkRow1.front()!=L'↑' &&
          m.networkRow2.front()!=L'↓', "upload and download use icon slots with dynamic SI units");
    check(FormatNetworkRate(850.0)==L"850 B/s" && FormatNetworkRate(1250000.0)==L"1.3 MB/s" &&
          FormatNetworkRate(2400000000.0)==L"2.4 GB/s", "network rate unit changes with measured throughput");
    SYSTEMTIME formatDate{}; formatDate.wYear=2026; formatDate.wMonth=12; formatDate.wDay=24;
    check(FormatIslandDate(formatDate,L"MMMM d, yyyy",L"MMMM d, yyyy",L"en-US").find(L"December")!=std::wstring::npos,
          "full English date format uses English month names");
    check(PortColorFromHex(L"#123456", D2D1::ColorF(0)).r>0.07f &&
          PortColorFromHex(L"#000000B8", D2D1::ColorF(0)).a>0.70f, "lyric color HEX parsing and alpha");
    settings.mainPillDateFormat=L"en-long";
    m=renderer.MeasureIdleStrip(state, settings, NowSeconds());
    SYSTEMTIME today{};GetLocalTime(&today);
    check(m.timeRow1.find(FormatIslandDate(today,L"MMMM",L"MMMM",L"en-US"))!=std::wstring::npos, "main-pill long English date selection");
    check(m.hardwareText.find(L"系统盘")==std::wstring::npos, "unselected disk absent");
    settings.mainPillDateFormat=L"uk";
    m=renderer.MeasureIdleStrip(state,settings,NowSeconds());
    check(m.timeRow1==FormatIslandDate(today,L"dd/MM/yyyy",L"dd/MM/yyyy"), "UK format uses day before month");
    settings.mainPillTimeFormat=L"en-long";settings.mainPillWeekdayFormat=L"en-long";
    m=renderer.MeasureIdleStrip(state,settings,NowSeconds());
    check((m.timeRow2.find(L"AM")!=std::wstring::npos || m.timeRow2.find(L"PM")!=std::wstring::npos) &&
          m.timeRow2.find(FormatIslandDate(today,L"dddd",L"dddd",L"en-US"))!=std::wstring::npos,
          "independent English time and full weekday formatting");
    settings.mainPillDateFormat=L"locale";settings.mainPillTimeFormat=L"24";settings.mainPillWeekdayFormat=L"long";
    settings.weather=true;settings.weatherInPill=true;settings.mainPillShowWeather=true;
    m=renderer.MeasureIdleStrip(state, settings, NowSeconds());
    check(m.weatherTwoRows && m.weatherWidth>0, "weather reserves a temperature row above an icon row");
    settings.mainPillUnifiedStyle=false;
    settings.mainPillColumnStyles[0].fontSizePt=18;settings.mainPillColumnStyles[0].lineSpacingPx=16;
    const auto large=renderer.MeasureIdleStrip(state,settings,NowSeconds());
    check(large.baseHeight>=102 && large.clockWidth>m.clockWidth, "per-column point size and spacing affect measured geometry");
    settings.mainPillUnifiedStyle=true;
    check(EffectivePillTextStyle(settings,PillTextColumn::Time).fontSizePt==settings.mainPillUnifiedTextStyle.fontSizePt,
          "unified typography overrides individual column styles");
    settings.mainPillUnifiedStyle=false;
    check(EffectivePillTextStyle(settings,PillTextColumn::Time).fontSizePt==18,
          "independent column style survives mode changes");
    settings.mainPillUnifiedStyle=true;
    settings.mainPillHardwareCpu=false; settings.mainPillHardwareGpu=false; settings.mainPillHardwareRam=false;
    settings.mainPillHardwareUpload=false; settings.mainPillHardwareDownload=false;
    m=renderer.MeasureIdleStrip(state, settings, NowSeconds());
    check(!m.hasHardware && !m.hasNetwork && m.networkWidth==0.0f, "all unselected hardware and network absent with zero reserved width");
    settings.mainPillHardwareDownload=true;
    m=renderer.MeasureIdleStrip(state,settings,NowSeconds());
    check(m.hasNetwork && !m.networkTwoRows && m.networkUploadText.empty() && !m.networkDownloadText.empty(),
          "download-only selection does not create an upload row");
    settings.mainPillHardwareDownload=false;
    float envelope=0.025f;
    check(NormalizeWaveformAmplitude(0.0f,0.001f,envelope)==0.0f, "waveform AGC preserves true silence");
    check(NormalizeWaveformAmplitude(0.003f,0.001f,envelope)>0.05f, "quiet measured audio remains visible without fake samples");
    state.media.playing=false;state.lyrics.playerClock=true;state.lyrics.playerClockUpdatedTick=GetTickCount64();
    state.lyrics.playerClockPlaying=true;
    check(MediaAudioPlaying(state), "fresh matching player clock can enable spectrum despite stale SMTC pause state");
    state.lyrics.playerClock=false;
    WAVEFORMATEX audioFormat{};audioFormat.wFormatTag=WAVE_FORMAT_IEEE_FLOAT;audioFormat.nChannels=2;
    audioFormat.wBitsPerSample=32;audioFormat.nSamplesPerSec=48000;audioFormat.nBlockAlign=8;
    std::vector<float> samples(4096*2);
    for(size_t i=0;i<4096;++i)samples[i*2]=samples[i*2+1]=0.1f*std::sin(6.2831853f*1000.0f*i/48000.0f);
    SpectrumAnalyzer analyzer;
    check(analyzer.Feed(reinterpret_cast<BYTE*>(samples.data()),4096,&audioFormat) &&
          *std::max_element(std::begin(analyzer.smooth),std::end(analyzer.smooth))>0.1f,
          "FFT derives frequency bands from synthetic PCM input, no playback");
    TrafficCollect::Item item; item.phase=TransferCore::Phase::Stalled; item.rate=100;
    state.traffic.items.push_back(item);
    m=renderer.MeasureIdleStrip(state, settings, NowSeconds());
    check(!m.transfer, "stalled transfers absent from pill");
    state.traffic.items[0].phase=TransferCore::Phase::Downloading;
    m=renderer.MeasureIdleStrip(state, settings, NowSeconds());
    check(!m.transfer,"no automatic Transfers badge even for live tasks in legacy layout");
    Settings taskSettings=settings; taskSettings.mainPillColumnLayoutEnabled=true;taskSettings.mainPillColumnCount=5;
    check(!renderer.MeasureIdleStrip(state,taskSettings,NowSeconds()).transfer,"default total network columns never append Transfers");
    taskSettings.mainPillColumnCount=6;taskSettings.mainPillColumns[5].contents=L"transfer";
    check(renderer.MeasureIdleStrip(state,taskSettings,NowSeconds()).transfer,"explicit transfer block remains available");
    state.traffic.items[0].progress=1.0f;
    check(!renderer.MeasureIdleStrip(state,settings,NowSeconds()).transfer, "completed task cannot leave a download marker");
    state.traffic.items[0].progress=-1.0f;state.traffic.items[0].rate=std::numeric_limits<double>::quiet_NaN();
    check(!renderer.MeasureIdleStrip(state,settings,NowSeconds()).transfer, "invalid transfer rate cannot leave a download marker");
    state.traffic.items[0].rate=100.0;state.traffic.items[0].id=42;state.traffic.items.push_back(state.traffic.items[0]);
    check(CollapsedTraffic(state.traffic).items.size()==1, "duplicate transfer ids appear only once");
    state.mediaSources.resize(2);
    state.mediaSources[0].aumid=L"one"; state.mediaSources[0].name=L"LX Music";
    state.mediaSources[1].aumid=L"two"; state.mediaSources[1].name=L"哔哩哔哩";
    settings.mainPillMediaSourcesVertical=true; settings.mediaKeepMainInfo=false;
    settings.mainPillMediaSourceOrder={L"two",L"one"};
    auto mp=renderer.MeasureMediaPill(state, settings);
    check(mp.keepMainInfo && mp.mainInfo.baseHeight==0 && mp.height==(CollapsedLyricsActive(state,settings)?124:80) && mp.mainInfo.mediaSources[0].aumid==L"two", "vertical mode independent from keep-main and sorted");
    settings.mainPillMediaSourcesVertical=false;
    mp=renderer.MeasureMediaPill(state, settings);
    check(!mp.keepMainInfo && mp.height==44, "nonvertical mode retains single media row");
    MediaSourceTracker tracker;
    tracker.order={L"one",L"two"}; tracker.wasPlaying[L"one"]=false; tracker.wasPlaying[L"two"]=true;
    RequestMediaSource(L"one");
    check(ChooseMediaSourceAumid(tracker,L"")==L"one", "explicit paused source selected");
    tracker.seqCounter=2; tracker.startedSeq[L"two"]=2;
    check(ChooseMediaSourceAumid(tracker,L"")==L"one", "other source starting does not steal selection");
    auto d1=ComputeDockSlots(5,1), d2=ComputeDockSlots(5,4);
    check(d1.sourceIndex[0]==d2.sourceIndex[0] && d1.sourceIndex[1]==d2.sourceIndex[1], "dock slots stable on selection");
    tracker.order={L"two"};
    check(ChooseMediaSourceAumid(tracker,L"")==L"two", "closed selection falls back");

    // Render fixtures into a hidden layered window. No media controls, network
    // probes, hooks or production threads are started by this executable.
    auto saveFrame=[&](const wchar_t* name) {
        BITMAP bm{}; GetObjectW(renderer.FrameBitmap(),sizeof(bm),&bm);
        BITMAPFILEHEADER fh{}; BITMAPINFOHEADER ih{};
        ih.biSize=sizeof(ih); ih.biWidth=bm.bmWidth; ih.biHeight=-bm.bmHeight;
        ih.biPlanes=1; ih.biBitCount=32; ih.biCompression=BI_RGB;
        fh.bfType=0x4d42; fh.bfOffBits=sizeof(fh)+sizeof(ih); fh.bfSize=fh.bfOffBits+bm.bmWidth*bm.bmHeight*4;
        std::wstring path=std::wstring(argv[2])+L"\\"+name;
        HANDLE f=CreateFileW(path.c_str(),GENERIC_WRITE,0,nullptr,CREATE_ALWAYS,0,nullptr); DWORD n=0;
        if(f==INVALID_HANDLE_VALUE)return false;
        bool ok=WriteFile(f,&fh,sizeof(fh),&n,nullptr)&&n==sizeof(fh);
        ok=ok&&WriteFile(f,&ih,sizeof(ih),&n,nullptr)&&n==sizeof(ih);
        const DWORD bytes=bm.bmWidth*bm.bmHeight*4;
        ok=ok&&WriteFile(f,bm.bmBits,bytes,&n,nullptr)&&n==bytes;
        CloseHandle(f);return ok;
    };
    settings=GetSettingsCopy();enableTestModules(settings);settings.mainPillColumnLayoutEnabled=false; settings.mainPillMediaSourcesVertical=false; settings.mediaKeepMainInfo=true;
    state.traffic={}; state.media.available=true; state.media.title=L"测试媒体标题"; state.media.sourceAppUserModelId=L"one"; state.media.sourceBadge=L"LX";
    state.mediaSources[0].badge=L"LX"; state.mediaSources[1].badge=L"B站";
    // Synthetic sources: CI doesn't require specific players, icons or a live SMTC session.
    for (unsigned i=0;i<2;++i) {
        BitmapPixels image; image.width=image.height=16; image.generation=i+1;
        image.bgra.assign(16*16*4,0xff);
        state.mediaSources[i].icon=PixelsRef(std::move(image));
    }
    check(state.mediaSources[0].icon->generation==1, "first synthetic source icon");
    check(state.mediaSources[1].icon->generation==2, "second synthetic source icon");
    state.media.sourceIcon=state.mediaSources[0].icon;
    state.mediaSources[0].title=L"测试歌曲"; state.mediaSources[1].title=L"测试视频";
    Activity a{}; a.kind=IslandKind::Media;
    mp=renderer.MeasureMediaPill(state,settings); a.width=mp.totalWidth; a.height=mp.height;
    check(renderer.Render(state,settings,a,std::nullopt,a.width,a.height,0,false,false,false,NowSeconds()), "render single source pill"); check(saveFrame(L"fixture-single.bmp"),"render fixture written to the requested output directory");
    settings.mainPillMediaSourcesVertical=true;
    mp=renderer.MeasureMediaPill(state,settings); a.width=mp.totalWidth; a.height=mp.height;
    renderer.Render(state,settings,a,std::nullopt,a.width,a.height,0,false,false,false,NowSeconds()+1); saveFrame(L"fixture-vertical.bmp");
    auto tabs=DashboardTabIds(settings,true); auto it=std::find(tabs.begin(),tabs.end(),1); g_idleTab=static_cast<int>(it-tabs.begin());
    a.width=380; a.height=184;
    renderer.Render(state,settings,a,std::nullopt,380,184,0,true,false,true,NowSeconds()+2);
    renderer.Render(state,settings,a,std::nullopt,380,184,0,true,false,true,NowSeconds()+3); saveFrame(L"fixture-calendar.bmp");
    // Synthetic timed lyrics exercise the real renderer without touching a player.
    settings.mainPillMediaSourcesVertical=false;
    settings.collapsedLyrics=true; settings.collapsedLyricsRoller=true; settings.karaokeLyrics=false;
    settings.mediaKeepMainInfo=true;
    state.media.title=L"圆柱滚筒测试"; state.media.artist=L"离线测试";
    state.media.endTicks=1200000000;
    state.lyrics.hasData=true; state.lyrics.synced=true;
    state.lyrics.matchedTitle=state.media.title; state.lyrics.matchedArtist=state.media.artist;
    state.lyrics.lines=LyricsLines({
        {0,L"上一句沿圆柱向上转动"}, {10000,L"当前句清晰明亮"},
        {20000,L"下一句渐远并模糊"}, {30000,L"跟随真实时间轴滚动"}});
    state.media.positionTicks=150000000; state.media.playing=false;
    mp=renderer.MeasureMediaPill(state,settings); a.width=mp.totalWidth; a.height=mp.height;
    const double fixtureNow=NowSeconds()+10;
    // Begin just before a timestamp boundary, then step the synthetic media clock
    // through the same animation interval used by the live renderer.
    state.media.positionTicks=99500000;
    check(renderer.Render(state,settings,a,std::nullopt,a.width,a.height,0,false,false,false,fixtureNow),
          "render line before cylinder transition");
    saveFrame(L"fixture-cylinder-before-roll.bmp");
    state.media.positionTicks=101000000;
    check(renderer.Render(state,settings,a,std::nullopt,a.width,a.height,0,false,false,false,fixtureNow+.05),
          "render first frame of timestamp-driven cylinder transition");
    saveFrame(L"fixture-cylinder-roll-00.bmp");
    for (int frame=1; frame<=12; ++frame) {
        renderer.Render(state,settings,a,std::nullopt,a.width,a.height,0,false,false,false,fixtureNow+.05+frame*.025);
        wchar_t name[96]; swprintf_s(name,L"fixture-cylinder-roll-%02d.bmp",frame); saveFrame(name);
    }
    check(renderer.Render(state,settings,a,std::nullopt,a.width,a.height,0,false,false,false,fixtureNow+.5),
          "render settled transparent cylinder with Gaussian blur");
    check(renderer.CylinderMasksReadyForTest(), "real WIC Gaussian masks uploaded for both neighbours");
    saveFrame(L"fixture-cylinder-steady.bmp");
    const void* cached=renderer.CylinderMaskForTest();
    renderer.Render(state,settings,a,std::nullopt,a.width,a.height,0,false,false,false,fixtureNow+.6);
    check(cached && cached==renderer.CylinderMaskForTest(), "stationary lyric reuses blur cache");
    settings.karaokeLyrics=true;
    state.media.positionTicks=230000000;
    check(renderer.Render(state,settings,a,std::nullopt,a.width,a.height,0,false,false,false,fixtureNow+2),
          "cylinder Karaoke highlight remains supported"); saveFrame(L"fixture-cylinder-karaoke.bmp");
    settings.collapsedLyricsRoller=false;
    check(renderer.Render(state,settings,a,std::nullopt,a.width,a.height,0,false,false,false,fixtureNow+3),
          "single-line lyrics still render"); saveFrame(L"fixture-lyrics-line.bmp");
    settings.collapsedLyricsRoller=true; settings.textScale=1.4f; settings.sizeScale=1.5f;
    mp=renderer.MeasureMediaPill(state,settings);
    a.width=std::max(mp.totalWidth,kCollapsedLyricsWidth+mp.sectionWidth)*settings.sizeScale;
    a.height=mp.height*settings.sizeScale;
    check(renderer.Render(state,settings,a,std::nullopt,a.width,a.height,0,false,false,false,fixtureNow+4) &&
          renderer.CylinderMasksReadyForTest(), "scaled typography rebuilds Gaussian masks");
    saveFrame(L"fixture-cylinder-scaled.bmp");
    renderer.Shutdown();
    check(renderer.Initialize(hwnd), "render target recreated cleanly");
    check(renderer.Render(state,settings,a,std::nullopt,a.width,a.height,0,false,false,false,fixtureNow+5) &&
          renderer.CylinderMasksReadyForTest(), "Gaussian masks recover after device rebuild");
    settings.sizeScale=1.0f;settings.textScale=1.0f;
    settings.lyricsPlayedColor=D2D1::ColorF(0xFF0000);
    settings.lyricsUnplayedColor=D2D1::ColorF(0x00FF00);
    settings.lyricsPreviousColor=settings.lyricsNextColor=settings.lyricsUnplayedColor;
    settings.lyricsShadowColor=D2D1::ColorF(0x0000FF,0.8f);
    settings.lyricsNeighborLinesVisible=true;
    state.media.positionTicks=109000000; // before the short line has completely been sung
    for(int view=0;view<5;++view){
        // Immersive uses a whole-line time fraction; other views use KaraokeTiming's singing pace.
        state.media.positionTicks=view==3 ? 125000000 : 109000000;
        const bool rendered=renderer.RenderLyricsOnlyForTest(state,settings,view,NowSeconds()+20+view);
        BITMAP bm{};GetObjectW(renderer.FrameBitmap(),sizeof(bm),&bm);
        size_t red=0,green=0,blue=0;
        const auto* px=static_cast<const uint8_t*>(bm.bmBits);
        for(int y=0;px&&y<bm.bmHeight;++y)for(int x=0;x<bm.bmWidth;++x){
            const auto* p=px+y*bm.bmWidthBytes+x*4;
            if(p[2]>p[1]+20 && p[2]>p[0]+20)++red;
            if(p[1]>p[2]+20 && p[1]>p[0]+20)++green;
            if(p[0]>p[2]+20 && p[0]>p[1]+20)++blue;
        }
        std::cout<<"COLOR_PIXELS view="<<view<<" red="<<red<<" green="<<green<<" blue="<<blue<<std::endl;
        check(rendered&&red>5&&green>5&&blue>5,"custom played, unplayed and shadow colors reach the real lyric renderer");
        wchar_t name[64]{};swprintf_s(name,L"fixture-lyrics-colors-%d.bmp",view);saveFrame(name);
    }
    state.lyrics.lines=LyricsLines({{0,L"cached karaoke transition"},{20000,L"next line"}});
    state.media.positionTicks=10000000;
    const uint64_t layoutBuildsBefore=renderer.LyricsMeasureBuildsForTest();
    bool karaokeFramesOk=true;
    for(int frame=0;frame<20;++frame){
        state.media.positionTicks=10000000+static_cast<int64_t>(frame)*250000;
        karaokeFramesOk=renderer.RenderLyricsOnlyForTest(state,settings,2,NowSeconds()+30.0+frame/60.0)&&karaokeFramesOk;
    }
    check(karaokeFramesOk&&renderer.LyricsMeasureBuildsForTest()-layoutBuildsBefore==1,
          "twenty advancing karaoke frames reuse one DirectWrite layout while the wipe moves smoothly");
    // New main-pill configuration and parsing checks are independent of the legacy layout fixtures.
    Settings configured=GetSettingsCopy();enableTestModules(configured);configured.mainPillColumnLayoutEnabled=true;
    configured.hardwareMonitorInPill=true;configured.mainPillHardwareCpu=configured.mainPillHardwareRam=configured.mainPillHardwareGpu=configured.mainPillHardwareDisk=true;
    configured.mainPillHardwareUpload=configured.mainPillHardwareDownload=true;configured.mainPillShowWeather=true;
    configured.mainPillTimeRowCount=2;configured.mainPillTimeRows={L"date,lunar",L"time,weekday",L"",L""};
    const auto configuredMetrics=renderer.MeasureIdleStrip(state,configured,NowSeconds());
    check(configuredMetrics.columns.size()==4&&configuredMetrics.columns.front().index==1,"four configured columns follow the release default layout");
    configured.mainPillColumnCount=3;configured.mainPillColumns[0].contents=L"network";configured.mainPillColumns[1].contents=L"time";configured.mainPillColumns[2].contents=L"weather";
    const auto three=renderer.MeasureIdleStrip(state,configured,NowSeconds());
    check(three.columns.size()==3&&three.columns.front().blocks.front().kind==PillBlockKind::Network,"column count and content assignment control measured layout");
    configured.mainPillUnifiedStyle=false;configured.mainPillColumns[0].style.fontSizePt=18;
    check(renderer.MeasureIdleStrip(state,configured,NowSeconds()).columns.front().rowHeight>=36,"each configured column owns its point size");
    SYSTEMTIME festival{};festival.wYear=2026;festival.wMonth=2;festival.wDay=17;
    check(PillLunarIso(ChineseLunarFor(festival))==L"丙午-01-01","lunar date uses two-character stem-branch year and ISO separators");
    configured.mainPillTimeRowCount=3;configured.mainPillTimeRows={L"date,lunar",L"time,weekday",L"lunar",L""};
    const auto timeRows=MainPillConfiguredTimeRows(configured,festival);
    check(timeRows.size()==3&&timeRows[0].find(L"丙午-01-01")!=std::wstring::npos,"time rows support multiple independently selected items");
    Settings holidays=configured;holidays.holidayCountdown=true;holidays.holidayShowNext=false;holidays.holidayShowPrevious=false;holidays.holidayIncludeRegional=true;
    BuildHolidayEvents(holidays,2026);festival.wDay=18;const auto holidayRows=HolidayCountdownRows(holidays,PillDayNumber(festival));
    check(holidayRows.size()==2&&holidayRows[0]==L"春节"&&holidayRows[1]==L"还剩 6 天","official 2026 holiday interval includes remaining days during festival");
    check(std::any_of(holidays.holidayEvents.begin(),holidays.holidayEvents.end(),[](const auto& h){return h.kind==HolidayKind::Regional&&h.name==L"壮族三月三";}),"regional traditional festivals are explicitly marked non-national");
    holidays.holidayCustomDates=L"测试生日|02-19\n纪念日|2026-02-20\n农历日期|lunar:08-15";BuildHolidayEvents(holidays,2026);
    check(std::any_of(holidays.holidayEvents.begin(),holidays.holidayEvents.end(),[](const auto& h){return h.name==L"农历日期";}),"custom solar and lunar important dates enter the calendar");
    bool wordTimed=false;const auto cleaned=ParseLxPlayerLyrics(L"[00:01.000]<0,300>hello <300,300>world\r\n[00:02.000](0,300)你(300,300)好",&wordTimed);
    check(wordTimed&&cleaned.size()==2&&cleaned[0].text==L"hello world"&&cleaned[1].text==L"你好","LX angle and numeric-parenthesis word tags are removed without losing spaces");
    const auto multi=ParseSyncedLyrics(L"[00:01.20][00:02.345]A&nbsp;B\r\n");
    check(multi.size()==2&&multi[0].timeMs==1200&&multi[1].timeMs==2345&&multi[0].text==L"A B","repeated LRC timestamps and HTML spaces do not appear as glyph noise");
    check(NormalizeLyricText(L"保留 (123) 数字\u200b\ufeff")==L"保留 (123) 数字","legitimate parenthesized numbers are not arbitrarily stripped");
    configured.collapsedLyrics=true;configured.lyricsLongLineMode=LyricsLongLineMode::ResizePill;
    state.lyrics.lines=LyricsLines({{0,L"这是一句很长很长很长很长很长很长很长很长很长很长的完整歌词"}});state.media.positionTicks=0;
    const auto resized=renderer.MeasureMediaPill(state,configured);configured.lyricsLongLineMode=LyricsLongLineMode::Scroll;
    const auto scrolled=renderer.MeasureMediaPill(state,configured);
    check(resized.totalWidth>scrolled.totalWidth,"long-line resize mode widens the pill instead of flattening glyphs");
    configured.mainPillColumnCount=5;configured=GetSettingsCopy();enableTestModules(configured);configured.mainPillColumnLayoutEnabled=true;
    const auto splitMedia=renderer.MeasureMediaPill(state,configured);
    Activity clipboard{};clipboard.kind=IslandKind::Clipboard;clipboard.width=340;clipboard.height=56;
    Activity media{};media.kind=IslandKind::Media;media.width=splitMedia.totalWidth;media.height=splitMedia.height;
    state.clipboard.active=true;state.clipboard.text=L"Synthetic clipboard alert";state.clipboard.expiresAt=NowSeconds()+10;
    check(media.height>=splitMedia.mainInfo.baseHeight+44&&renderer.Render(state,configured,clipboard,media,clipboard.width+12+media.width,std::max(clipboard.height,media.height),0,true,false,true,NowSeconds()),"clipboard and secondary media pair render with complete independent heights");
    check(saveFrame(L"fixture-split-clipboard.bmp"),"split clipboard/media regression fixture saved");
    configured.spectrumStyle=SpectrumStyle::Bars;state.waveform.fill(0);state.bands.fill(0);
    auto bitmapHash=[&]{BITMAP bm{};GetObjectW(renderer.FrameBitmap(),sizeof(bm),&bm);const auto* px=static_cast<const uint8_t*>(bm.bmBits);uint64_t hash=1469598103934665603ULL;
        for(size_t i=0;px&&i<static_cast<size_t>(bm.bmWidthBytes)*bm.bmHeight;++i)hash=(hash^px[i])*1099511628211ULL;return hash;};
    renderer.RenderSpectrumOnlyForTest(state,configured,NowSeconds());const auto silenceHash=bitmapHash();
    for(size_t i=0;i<state.bands.size();++i)state.bands[i]=i%3==0?0.9f:0.3f;
    check(renderer.RenderSpectrumOnlyForTest(state,configured,NowSeconds()+0.016)&&bitmapHash()!=silenceHash,"classic bars paint real frequency energy rather than frozen level dots");
    state.bands.fill(0.1f);renderer.RenderSpectrumOnlyForTest(state,configured,NowSeconds()+0.032);const auto lowHash=bitmapHash();
    state.bands.fill(0.9f);renderer.RenderSpectrumOnlyForTest(state,configured,NowSeconds()+0.048);
    check(bitmapHash()!=lowHash,"spectrum raster changes with new published band values");
    WAVEFORMATEX stereo{};stereo.wFormatTag=WAVE_FORMAT_IEEE_FLOAT;stereo.nChannels=2;stereo.nSamplesPerSec=48000;stereo.wBitsPerSample=32;stereo.nBlockAlign=8;
    std::vector<float> anti(4096*2);for(size_t i=0;i<4096;++i){anti[2*i]=0.1f*std::sin(6.2831853f*1000*i/48000);anti[2*i+1]=-anti[2*i];}
    SpectrumAnalyzer antiAnalyzer;antiAnalyzer.Feed(reinterpret_cast<BYTE*>(anti.data()),4096,&stereo);
    check(*std::max_element(std::begin(antiAnalyzer.smooth),std::end(antiAnalyzer.smooth))>0.1f,"antiphase stereo does not cancel the spectrum to silence");
    check(LyricMarqueeOffset(100.3,100.0,600.0f,250.0f)==0.0f&&LyricMarqueeOffset(101.0,100.0,600.0f,250.0f)>0.0f,
          "long lyric begins at its left edge before horizontal scrolling");
    const auto zeroDuration=ParseLxPlayerLyrics(L"[00:02.00]<0,0> <0,500>A",&wordTimed);
    check(zeroDuration.size()==1&&zeroDuration[0].text.find(L'<')==std::wstring::npos&&zeroDuration[0].text.find(L'A')!=std::wstring::npos,
          "zero-duration whitespace tags do not leak numeric markup into lyrics");
    state.lyrics.lines=LyricsLines({{0,L"上一句独立蓝色"},{10000,L"缓存更新后的当前句"},{20000,L"下一句独立紫色"}});
    state.media.positionTicks=150000000;
    configured.lyricsPreviousColor=D2D1::ColorF(0x0000FF);configured.lyricsNextColor=D2D1::ColorF(0xFF00FF);configured.lyricsShadowColor=D2D1::ColorF(0x000000);
    renderer.RenderLyricsOnlyForTest(state,configured,0,NowSeconds()+50);
    check(renderer.CollapsedLyricTextForTest()==L"缓存更新后的当前句","lyric text update at the same index invalidates stale layouts");
    renderer.RenderLyricsOnlyForTest(state,configured,0,NowSeconds()+51); // settled cylinder, both neighbors visible
    BITMAP colored{};GetObjectW(renderer.FrameBitmap(),sizeof(colored),&colored);size_t previousPixels=0,nextPixels=0;
    const auto* coloredPixels=static_cast<const uint8_t*>(colored.bmBits);
    for(int y=0;coloredPixels&&y<colored.bmHeight;++y)for(int x=0;x<colored.bmWidth;++x){const auto* pixel=coloredPixels+y*colored.bmWidthBytes+x*4;
        if(pixel[0]>pixel[1]+10&&pixel[0]>pixel[2]+10)++previousPixels;
        if(pixel[0]>pixel[1]+10&&pixel[2]>pixel[1]+10)++nextPixels;}
    check(previousPixels>5&&nextPixels>5,"independent previous and next colors reach cylinder neighbor masks");
    saveFrame(L"fixture-independent-neighbor-colors.bmp");
    // Compare the same glyphs across both sides of the wipe. Read premultiplied
    // pixels, not just the settings model. The shadow and neighbours are clear.
    configured.lyricsFontSizePt=17;
    configured.lyricsShadowColor=configured.lyricsNextColor=configured.lyricsPreviousColor=D2D1::ColorF(0x000000,0.0f);
    configured.lyricsPlayedColor=PortColorFromHex(L"#FFFFFF",D2D1::ColorF(0));
    configured.lyricsUnplayedColor=PortColorFromHex(L"#FFFFFFFF",D2D1::ColorF(0));
    state.media.playing=false;state.media.positionTicks=119000000;
    state.lyrics.lines=LyricsLines({{0,L"上一行"},{10000,L"田田田田田田田田田田田田"},{14000,L"下一行"}});
    auto pixels=[&](auto visit){BITMAP bm{};GetObjectW(renderer.FrameBitmap(),sizeof(bm),&bm);
        auto data=static_cast<const uint8_t*>(bm.bmBits);
        for(int y=0;data&&y<bm.bmHeight;++y)for(int x=0;x<bm.bmWidth;++x)visit(x,y,data+y*bm.bmWidthBytes+x*4);};
    for(int view=0;view<=1;++view){
        const auto white=configured.lyricsPlayedColor;
        renderer.RenderLyricsOnlyForTest(state,configured,view,NowSeconds()+60);
        renderer.RenderLyricsOnlyForTest(state,configured,view,NowSeconds()+61);
        int left=0,right=0,neutral=0,tinted=0;
        pixels([&](int x,int y,const uint8_t* p){if(!p[3])return;
            if(p[0]!=p[1]||p[1]!=p[2])++tinted;else ++neutral;
            auto& peak=x<300?left:right;peak=std::max<int>(peak,p[0]);});
        std::cout<<"white raster view="<<view<<" peak L/R="<<left<<"/"<<right<<" neutral="<<neutral<<" tinted="<<tinted<<std::endl;
        check(neutral>100&&!tinted&&left>=253&&right>=253,"white retains full intensity on both sides of the karaoke wipe");
        saveFrame(view?L"fixture-white-line.bmp":L"fixture-white-roller.bmp");
        configured.lyricsPlayedColor=D2D1::ColorF(0x00FF00,0.5f);configured.lyricsUnplayedColor=D2D1::ColorF(0xFFFFFF,0.5f);
        renderer.RenderLyricsOnlyForTest(state,configured,view,NowSeconds()+62);
        int high=0,green=0,gray=0;pixels([&](int,int,const uint8_t* p){high=std::max<int>(p[3],high);if(p[1]>121){if(!p[2])++green;else if(p[1]==p[2])++gray;}});
        check(high>=126&&high<=129&&green&&gray,"authored 50% opacity applies exactly once with no unsung underpaint");
        configured.lyricsPlayedColor=configured.lyricsUnplayedColor=white;
    }
    configured.mainPillMediaSourcesVertical=true;configured.collapsedLyrics=true;configured.media=true;
    state.media.available=true;state.media.sourceAppUserModelId=L"one";state.media.playing=true;
    state.mediaSources.resize(2);state.mediaSources[0].aumid=L"one";state.mediaSources[1].aumid=L"two";
    state.mediaSources[0].name=L"Player A";state.mediaSources[1].name=L"Player B";
    for(size_t n=0;n<state.bands.size();++n)state.bands[n]=0.04f+((n/2)*7%12)*0.085f;
    for(bool keep:{false,true}){
        configured.mediaKeepMainInfo=keep;configured.collapsedLyricsRoller=keep;configured.karaokeLyrics=false;
        configured.lyricsPlayedColor=D2D1::ColorF(0xFF00FF);auto m2=renderer.MeasureMediaPill(state,configured);
        media.width=m2.totalWidth;media.height=m2.height;auto paints=g_spectrumRenderedFrames.load();
        renderer.Render(state,configured,media,std::nullopt,media.width,media.height,0,false,false,false,NowSeconds()+70);
        renderer.Render(state,configured,media,std::nullopt,media.width,media.height,0,false,false,false,NowSeconds()+71);
        int lyricPixels=0;pixels([&](int,int,const uint8_t* p){if(p[0]>180&&p[1]<64&&p[2]>180)++lyricPixels;});
        check(m2.mainInfo.mediaSourceRows==2&&media.height==m2.mainInfo.totalHeight+44&&lyricPixels>10&&g_spectrumRenderedFrames.load()>paints,
            "vertical sources keep the selected lyric raster and spectrum below selectable rows");
        saveFrame(keep?L"fixture-vertical-roller.bmp":L"fixture-vertical-line.bmp");
    }
    renderer.RenderSpectrumOnlyForTest(state,configured,NowSeconds()+80);
    int first=1000,last=0;std::array<int,12> barHeight{};
    pixels([&](int x,int y,const uint8_t* p){if(!p[3])return;first=std::min(first,x);last=std::max(last,x);
        if(x>=20&&x<76&&p[3]>100){int index=(x-20)*12/56;barHeight[index]=std::max(barHeight[index],48-y);}});
    check(last-first+1==56&&barHeight[5]>barHeight[0]+10&&barHeight[0]>0,"56-DIP spectrum has distinct bottom-aligned vertical peaks");
    state.bands.fill(0);state.waveform.fill(1);renderer.RenderSpectrumOnlyForTest(state,configured,NowSeconds()+81);
    check(bitmapHash()==silenceHash,"stale waveform history cannot create a flat horizontal stripe");

    // Use quiet PCM at loopback scale and move the peak across FFT bands.
    auto quietPeak=[&](int frequency){SpectrumAnalyzer quiet;
        for(size_t i=0;i<4096;++i)anti[i*2]=anti[i*2+1]=0.0007f*std::sin(6.2831853f*frequency*i/48000);
        quiet.Feed(reinterpret_cast<BYTE*>(anti.data()),4096,&stereo);
        auto peak=std::max_element(std::begin(quiet.smooth),std::end(quiet.smooth));
        return *peak>0.65f?static_cast<int>(peak-quiet.smooth):-1;};
    const auto bassPeak=quietPeak(250),treblePeak=quietPeak(6000);
    check(bassPeak>=0&&treblePeak>bassPeak+5,"quiet PCM produces visible dynamic peaks at different frequencies");
    configured.pillOpacity=0.55f;configured.lyricsPlayedColor=D2D1::ColorF(0xFFFFFF);
    configured.mainPillMediaSourcesVertical=false;configured.mediaKeepMainInfo=false;configured.collapsedLyricsRoller=true;
    const auto finalPill=renderer.MeasureMediaPill(state,configured);media.width=finalPill.totalWidth;media.height=finalPill.height;
    renderer.Render(state,configured,media,std::nullopt,media.width,media.height,0,false,false,false,NowSeconds()+90);
    int whiteInk=0,translucentSurface=0;
    pixels([&](int,int,const uint8_t* p){if(p[0]==255&&p[1]==255&&p[2]==255&&p[3]==255)++whiteInk;
        if(p[3]>=135&&p[3]<=175)++translucentSurface;});
    check(whiteInk>30&&translucentSurface>500,"55% material remains translucent without dimming white lyric ink in the full pill");
    saveFrame(L"fixture-white-translucent-pill.bmp");
    {
        const int start=PillDateDay(2026,2,15), end=PillDateDay(2026,2,23);
        Settings card=GetSettingsCopy();enableTestModules(card);card.holidayCountdown=false;card.holidayCustomDates.clear();
        card.holidayIncludeRegional=false;BuildHolidayEvents(card,2026);
        auto before=SelectHolidays(card,start-1), first=SelectHolidays(card,start), last=SelectHolidays(card,end);
        check(!before.current && before.next && before.next==first.current && HolidayDistance(*before.next,start-1,true)==L"还有 1 天", "make-up workday is outside the upcoming break");
        check(first.current && first.current->kind==HolidayKind::Official && HolidayRange(*first.current)==L"2026-02-15 – 02-23" && HolidayDistance(*first.current,start,false)==L"9 days left", "published interval, first day included and English label");
        check(last.current==first.current && last.current && HolidayDistance(*last.current,end,true)==L"还剩 1 天" && SelectHolidays(card,end+1).previous==last.current, "last day inclusive, then move to previous");
        const auto jan=SelectHolidays(card,PillDateDay(2026,12,31));
        check(jan.next && jan.next->firstDay==PillDateDay(2027,1,1) && HolidayName(*jan.next,false)==L"New Year’s Day", "next-year New Year countdown");
        check(std::none_of(card.holidayEvents.begin(),card.holidayEvents.end(),[](const auto& h){return h.kind==HolidayKind::Regional;}),"regional opt-out shared by both surfaces");
        check(HolidayCountdownRows(card,start).empty() && first.focus() && card.holidayTab,"card independent of disabled pill");
        card.holidayCountdown=true;
        check(HolidayCountdownRows(card,start+3).at(1)==HolidayDistance(*first.focus(),start+3,true),"card and pill use the same remaining days");
        card.holidayTab=false;
        check(TabIndexFor(card,kHolidayTabId,false)<0 && TabIndexFor(card,kHolidayTabId,true)<0 && !HolidayCountdownRows(card,start).empty(),"hiding card does not remove pill events");
        card.holidayTab=true;card.calendarTab=true;card.weather=true;
        card.expandedTabOrder=L"weather, calendar,air-quality,transfers,hardware,file-tray,clipboard,bluetooth";
        check(TabIndexFor(card,kHolidayTabId,false)==3 && TabIndexFor(card,kHolidayTabId,true)==3 && WeatherTabIndexIn(card,false)==1,"legacy ordering inserts holidays immediately after calendar in both views");
        auto order=DashboardOrder(L"unknown,holiday,calendar,holiday,calendar, ,weather");
        check(order.size()==9 && order[0]==L"holiday" && order[1]==L"calendar" && order[2]==L"weather", "explicit order wins, duplicates and unknowns ignored");
        card.calendarTab=false;card.expandedTabOrder=L"holiday,weather,calendar";
        check(TabIndexFor(card,kHolidayTabId,false)==1 && TabIndexFor(card,0,false)==-1,"holiday tab does not depend on calendar");
        g_lyricsTabAvailable=true;card.lyrics=true;card.lyricsPinnedFirst=true;
        check(TabIndexFor(card,5,true)==0 && MediaTabIndex(card)==1 && TabIndexFor(card,kHolidayTabId,true)==2,"lyrics pin and media slot preserved");
        g_lyricsTabAvailable=false;
        card.holidayCustomDates=L"生日|06-18\n元旦|2026-03-08|annual\n一次|2026-03-09\n农历|lunar:08-15";
        BuildHolidayEvents(card,2026);
        auto occurrences=[&](PCWSTR label){return std::count_if(card.holidayEvents.begin(),card.holidayEvents.end(),[&](const auto& e){return e.custom() && e.name==label;});};
        check(occurrences(L"生日")==3 && occurrences(L"元旦")==3 && occurrences(L"一次")==1 && occurrences(L"农历")==3,"annual, tagged, one-time and lunar dates share one timeline");
        auto named=SelectHolidays(card,PillDateDay(2026,3,8)).focus();
        check(named && named->custom() && HolidayName(*named,false)==L"元旦", "never translate a user-supplied name");
        BuildHolidayEvents(card,2035);
        auto rule=SelectHolidays(card,PillDateDay(2035,1,1)).current;
        check(rule && rule->kind==HolidayKind::Rule && std::wstring(HolidayCategory(*rule,false))==L"Calendar rule", "unpublished year not labelled a confirmed break");
        card=GetSettingsCopy();enableTestModules(card);card.holidayTab=true;card.holidayCountdown=false;
        card.holidayShowPrevious=card.holidayShowNext=true;card.lyricsPinnedFirst=false;
        card.mainPillMediaSourcesVertical=false;card.sizeScale=1.0f;card.textScale=1.0f;
        card.holidayCustomDates.clear();BuildHolidayEvents(card);
        Activity page{};page.kind=IslandKind::Idle;page.width=380;page.height=184;
        g_idleTab=TabIndexFor(card,0,false);const int calendarIndex=g_idleTab.load();double tick=NowSeconds()+100;
        auto frame=[&]{tick+=0.05;return renderer.Render(state,card,page,std::nullopt,page.width,page.height,0,true,false,true,tick);};
        frame();StepIdleTab(1);
        check(calendarIndex>=0 && g_idleTab==TabIndexFor(card,kHolidayTabId,false),"wheel step reaches holidays after the calendar");
        bool ok=frame();ok=frame()&&ok;
        check(ok && g_tabAnimating && saveFrame(L"fixture-holiday-transition.bmp"),"calendar to holiday carousel animation");
        for(int i=0;i<30;++i)ok=frame()&&ok;
        check(ok && !g_tabAnimating && saveFrame(L"fixture-holiday-idle.bmp"),"idle holidays at rest with real local date");
        const int day=PillDayNumber(today);
        card.holidayEvents={{day-20,day-20,L"腊八节",HolidayKind::Rule},{day-3,day+5,L"春节",HolidayKind::Official},
            {day+2,day+2,L"纪念日 · A very long custom anniversary that must not overlap",HolidayKind::Custom},
            {day+12,day+12,L"元宵节",HolidayKind::Rule}};
        g_lyricsTabAvailable=true;page.kind=IslandKind::Media;g_idleTab=TabIndexFor(card,kHolidayTabId,true);
        const auto lang=g_uiLanguage.exchange(static_cast<int>(UiLanguage::English));
        check(frame() && saveFrame(L"fixture-holiday-media-en.bmp"),"English media holiday dashboard with long personal event");
        g_uiLanguage=lang;card.textScale=1.6f;
        card.holidayEvents[1].name=std::wstring(80,L'庆');card.holidayEvents[1].kind=HolidayKind::Custom;
        check(frame() && saveFrame(L"fixture-holiday-large.bmp"),"largest type scale and 80-character name");
        card.holidayEvents.clear();
        check(frame() && saveFrame(L"fixture-holiday-empty.bmp"),"empty holiday page uses a safe placeholder");
        card.textScale=1;card.sizeScale=1.5f;page.width=570;page.height=276;BuildHolidayEvents(card);
        check(frame() && saveFrame(L"fixture-holiday-scaled.bmp"),"150 percent island scale with real holiday data");
        g_lyricsTabAvailable=false;
    }
    {
        using namespace IslandCatalog;
        std::string merged,again;
        const std::string sample=R"({"addons":[{"id":"example","name":"Example","license":"MIT","source":"https://example.org","version":"1.0","future":{"data":true}}]})";
        check(Merge(sample,false,merged) && merged.find("future")!=std::string::npos && merged.find("--uninstall")!=std::string::npos,"merge preserves upstream fields and provides cleanup");
        check(Merge(merged,true,again) && again==merged && !Merge(merged,false,again),"cached local entry is idempotent and upstream ID collision cannot overwrite it");
        std::string duplicate=sample;duplicate.insert(duplicate.size()-2,","+sample.substr(11,sample.size()-13));
        check(!Merge(duplicate,false,merged) && merged==again,"duplicate official IDs rejected without replacing previous catalog");
        check(!Merge("{",false,merged) && !Merge(R"({"addons":[]})",false,merged) && !Merge(std::string(maxBytes+1,'x'),false,merged) && merged==again,"bad/empty/oversize responses leave valid data alone");
        check(Classify(ERROR_FILE_NOT_FOUND,0,L"")==Mode::Default && Classify(ERROR_SUCCESS,REG_SZ,IslandCatalog::Path())==Mode::Ours &&
              Classify(ERROR_SUCCESS,REG_SZ,L"other")==Mode::Other && Classify(ERROR_ACCESS_DENIED,0,L"")==Mode::Other && !IsInstalled(),"only matching installed copy may remove its own override");
    }
    if (const char* cycles=std::getenv("WIN_ISLAND_STRESS")) {
        const int count=std::clamp(atoi(cycles),1,1000);
        #include "stress.inc"
    }
    renderer.Shutdown();
    DestroyWindow(hwnd);
    std::cout << "RESULT " << checks << " checks, " << failures << " failures" << std::endl;
    return failures ? 1 : 0;
}
