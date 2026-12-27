// Native settings: lazy bilingual pages, persistent navigation and actions.
constexpr int kUiLanguage=100,kUiCity=101,kUiShape=102;
constexpr int kUiBanners=110,kUiAppList=111,kUiAppRefresh=112;
constexpr int kUiPillWeather=124,kUiPillHardware=125,kUiHardwareCpu=126,kUiHardwareRam=127,kUiHardwareGpu=128,kUiHardwareDisk=129,kUiHardwareUpload=130,kUiHardwareDownload=131,kUiHardwareActiveDisk=132;
constexpr int kUiMediaKeepMain=133,kUiLyrics=134,kUiCollapsedLyrics=135,kUiMediaTabLyrics=136,kUiCollapsedLyricsStyle=137,kUiLyricsFontFamily=138,kUiLyricsFontSize=139;
constexpr int kUiExpandMode=140,kUiHold=141,kUiTabOrder=150,kUiTabUp=151,kUiTabDown=152;
constexpr int kUiSave=160,kUiAdvanced=161,kUiCancel=162,kUiMediaSourcesVertical=166,kUiMediaSourceList=167,kUiMediaSourceRefresh=168,kUiMediaSourceUp=169,kUiMediaSourceDown=170,kUiCalendarLunar=171,kUiTransfersInPill=172;
constexpr int kUiDateFormat=173,kUiTimeFormat=174,kUiWeekdayFormat=175,kUiPillUnifiedStyle=180;
constexpr int kUiLyricsPlayedColor=220,kUiLyricsUnplayedColor=221,kUiLyricsShadowColor=222,kUiLyricsPreviousColor=223,kUiLyricsNextColor=224,kUiLyricsLongMode=225;
constexpr int kUiColumnCount=230,kUiColumnSelect=231,kUiColumnFont=232,kUiColumnSize=233,kUiColumnGap=234,kUiColumnContentBase=240;
constexpr int kUiTimeRows=300,kUiTimeRowSelect=301,kUiTimeInfoCount=302,kUiTimeInfoBase=310;
constexpr int kUiHolidayEnabled=330,kUiHolidayPrevious=331,kUiHolidayNext=332,kUiHolidayRegional=333,kUiHolidayOnline=334,kUiHolidayCustom=335,kUiHolidaySync=336,kUiHolidayStatus=337;
constexpr int kUiVisualizer=350,kUiSpectrumStyle=351,kUiSpectrumRefresh=352,kUiSpectrumStatus=353,kUiStatus=500,kUiSectionBase=2000;
constexpr UINT kUiSyncDone=WM_APP+321;
enum class UiRole { Note, Label, Input, Combo, Color, Switch, Action, List };
constexpr int kUiWeatherModule=370,kUiTransferModule=371,kUiClipboardModule=372;
constexpr int kUiHolidayTab=338,kUiCatalogEnable=360,kUiCatalogDisable=361,kUiCatalogStatus=362;
constexpr int kUiPillZMode=380,kUiOverlapHideMode=381,kUiPillTransparency=382,kUiStartup=383,kUiIdleHide=384,kUiGlobalFont=385,kUiVersion=386,kUiFollowRustyFilesLook=387,kUiInteractionLock=388,kUiInteractionUnlockDelay=389;
constexpr UiTabOption kUiPillZModes[]={{L"自动：有重叠时让前台软件优先，鼠标悬停时置顶",L"auto"},{L"置顶：始终显示在其他窗口上方",L"topmost"},{L"重叠时自动隐藏",L"hide-overlap"}};
constexpr UiTabOption kUiOverlapHideModes[]={{L"全部收起",L"all"},{L"只隐藏主胶囊信息",L"main-info"},{L"只隐藏媒体信息",L"media-info"}};
constexpr UiTabOption kUiContents[]={{L"节日倒计时",L"holiday"},{L"时间行",L"time"},{L"天气",L"weather"},{L"硬件",L"hardware"},{L"总网速",L"network"},{L"传输任务（不是总网速）",L"transfer"}};
constexpr UiTabOption kUiTimeFields[]={{L"不显示",L"none"},{L"时间",L"time"},{L"公历日期",L"date"},{L"星期",L"weekday"},{L"农历 · 干支年-月-日",L"lunar"},{L"公历节日",L"holiday"},{L"农历节日",L"lunar-holiday"},{L"法定节日",L"legal-holiday"}};
struct UiItem {
    HWND hwnd;int category,x,y,w,h,id;
    UiRole role=UiRole::Note;int timeField=-1;
    std::wstring caption;
    std::vector<UiTabOption> options;
};
struct UiCategory{PCWSTR title,description;HWND header=nullptr;bool open=false,created=false,dirty=false;int height=0,scroll=0;};
struct UiAppEntry{std::wstring name;bool allowed=true;};
struct UiMediaEntry{std::wstring aumid,name;};
struct SettingsUiState{
    HWND hwnd=nullptr,viewport=nullptr;HFONT font=nullptr,titleFont=nullptr,headerFont=nullptr;HBRUSH background=nullptr,panel=nullptr;
    HFONT iconFont=nullptr,smallFont=nullptr;HBRUSH input=nullptr;int page=0;bool english=false;
    HMODULE theme=nullptr;int scrollY=0,building=-1,column=0,row=0;bool updating=true,closing=false;HANDLE syncThread=nullptr;
    bool orderDirty=false, modeDirty=false, holdDirty=false, idleDirty=false, startupInitial=false;
    std::vector<std::wstring> fonts;
    WNDPROC appListPreviousProc=nullptr;
    Settings model;std::vector<UiItem> items;std::vector<UiAppEntry> apps;std::vector<UiMediaEntry> mediaSources;
    std::array<UiCategory,11> categories{{
        {L"基本与外观",L"界面语言、天气城市与胶囊形状"},{L"主胶囊栏位与排版",L"显示几栏、每栏内容、字体与统一格式"},
        {L"时间行与显示格式",L"逐行选择信息，独立时间 / 日期 / 星期格式"},{L"硬件、网速与天气",L"CPU / RAM、GPU / SYS、活动盘与云端图标"},
        {L"节日与重要日期",L"倒计时、地区节日、自定义日期与联网同步"},{L"媒体与音乐可视化",L"主信息保留、媒体来源、真实频谱样式"},
        {L"歌词排版与颜色",L"上句 / 当前 / 下句颜色，长句滚动或胶囊加宽"},{L"通知与软件来源",L"发现后默认允许，按精确名称屏蔽"},
        {L"展开行为与卡片顺序",L"离岛倒计时，卡片排序"},{L"媒体来源顺序",L"刷新已发现来源与保存选择顺序"},
        {L"窗口层级与重叠",L"窗口层级、透明度、点击穿透锁定与 RustyFiles 外观"}}};
};
SettingsUiState g_settingsUi;
#include "dynamic-island-settings-strings.inc"
#include "dynamic-island-settings-paint.inc"
std::string UiJsonString(std::string_view value) { return PortEscapeJson(value); }
std::string UiJsonStringArray(const std::vector<std::wstring>& values) {
    std::string out = "[";
    for (size_t i = 0; i < values.size(); ++i) {
        if (i) out += ",";
        out += UiJsonString(PortUtf8(values[i]));
    }
    out += "]";
    return out;
}

bool ReplaceOrAddJsonValue(std::string& json, std::string_view key, const std::string& encodedValue) {
    const std::string token = "\"" + std::string(key) + "\"";
    size_t p = json.find(token);
    if (p != std::string::npos) {
        size_t value = json.find(':', p + token.size());
        if (value == std::string::npos) return false;
        ++value;
        while (value < json.size() && (json[value] == ' ' || json[value] == '\t' || json[value] == '\r' || json[value] == '\n')) ++value;
        size_t end = value;
        if (end < json.size() && json[end] == '"') {
            ++end;
            bool escaped = false;
            while (end < json.size()) {
                const char c = json[end++];
                if (escaped) { escaped = false; continue; }
                if (c == '\\') { escaped = true; continue; }
                if (c == '"') break;
            }
            if (end > json.size() || json[end - 1] != '"') return false;
        } else if (end < json.size() && json[end] == '[') {
            int depth = 0;
            bool inString = false, escaped = false;
            for (; end < json.size(); ++end) {
                const char c = json[end];
                if (inString) {
                    if (escaped) escaped = false;
                    else if (c == '\\') escaped = true;
                    else if (c == '"') inString = false;
                } else if (c == '"') inString = true;
                else if (c == '[') ++depth;
                else if (c == ']' && --depth == 0) { ++end; break; }
            }
            if (depth != 0 || inString) return false;
        } else {
            while (end < json.size() && json[end] != ',' && json[end] != '}') ++end;
            while (end > value && (json[end - 1] == ' ' || json[end - 1] == '\t' || json[end - 1] == '\r' || json[end - 1] == '\n')) --end;
        }
        json.replace(value, end - value, encodedValue);
        return true;
    }
    const size_t close = json.find_last_of('}');
    if (close == std::string::npos) return false;
    size_t before = close;
    while (before > 0 && (json[before - 1] == ' ' || json[before - 1] == '\t' || json[before - 1] == '\r' || json[before - 1] == '\n')) --before;
    const bool empty = before > 0 && json[before - 1] == '{';
    std::string insert = empty ? "\n" : ",\n";
    insert += "  \"" + std::string(key) + "\": " + encodedValue + "\n";
    json.insert(close, insert);
    return true;
}



std::wstring UiSettingString(PCWSTR key,PCWSTR fallback=L""){auto value=GetStringSettingCopy(key);return value.empty()?std::wstring(fallback):value;}
bool UiBool(PCWSTR key,bool fallback){std::lock_guard lock(g_portSettingsMutex);const auto* v=g_portSettingsJson.Get(PortUtf8(key));if(!v)return fallback;if(v->type==SharedJson::Json::Type::Bool)return v->b;if(v->type==SharedJson::Json::Type::Number)return v->num!=0;return fallback;}
Settings UiReadModel(){
    Settings m;m.language=UiSettingString(L"Modules.Language",L"zh");m.weatherCity=UiSettingString(L"Modules.WeatherCity",L"Shanghai");
    m.followRustyFilesLook=UiBool(L"Themes.FollowRustyFilesLook",true);
    m.interactionLock=UiBool(L"Behavior.InteractionLock",false);
    m.interactionUnlockDelayMs=ClampInt(PortGetIntSetting(L"Behavior.InteractionUnlockDelayMs",1000),250,5000);
    m.fontFamily=GetStringSettingWithFallback(L"Themes.FontFamily",L"Appearance.FontFamily");m.notchStyle=UiSettingString(L"Appearance.ShapeStyle",L"notch")==L"notch";
    m.hardwareMonitorInPill=UiBool(L"Modules.HardwareMonitorInPill",false);
    m.mainPillHardwareCpu=UiBool(L"Modules.MainPillHardwareCpu",m.hardwareMonitorInPill);m.mainPillHardwareRam=UiBool(L"Modules.MainPillHardwareRam",m.hardwareMonitorInPill);
    m.mainPillHardwareGpu=UiBool(L"Modules.MainPillHardwareGpu",false);m.mainPillHardwareDisk=UiBool(L"Modules.MainPillHardwareDisk",false);
    m.mainPillHardwareUpload=UiBool(L"Modules.MainPillHardwareUpload",false);m.mainPillHardwareDownload=UiBool(L"Modules.MainPillHardwareDownload",false);
    m.mainPillShowTime=UiBool(L"Modules.MainPillShowTime",true);m.mainPillShowDate=UiBool(L"Modules.MainPillShowDate",false);m.mainPillShowWeekday=UiBool(L"Modules.MainPillShowWeekday",false);
    m.mainPillShowLunar=UiBool(L"Modules.MainPillShowLunar",false);m.mainPillShowHoliday=UiBool(L"Modules.MainPillShowHoliday",false);
    m.mainPillShowLunarHoliday=UiBool(L"Modules.MainPillShowLunarHoliday",false);m.mainPillShowLegalHoliday=UiBool(L"Modules.MainPillShowLegalHoliday",false);
    m.mainPillShowWeather=UiBool(L"Modules.MainPillShowWeather",true);m.calendarShowLunar=UiBool(L"Modules.CalendarShowLunar",true);m.transfersInPill=UiBool(L"Modules.TransfersInPill",true);
    m.mediaKeepMainInfo=UiBool(L"Modules.MediaKeepMainInfo",false);m.mainPillMediaSourcesVertical=UiBool(L"Modules.MainPillMediaSourcesVertical",false);
    m.lyrics=UiBool(L"Modules.Lyrics",false);m.lyricsVisualizer=UiBool(L"Modules.LyricsVisualizer",true);
    m.collapsedLyrics=Wh_GetIntValue(L"CollapsedLyrics",Wh_GetIntSetting(L"Modules.CollapsedLyrics"))!=0;
    m.mediaTabLyrics=Wh_GetIntValue(L"MediaTabLyricsOverride",-1)>=0?Wh_GetIntValue(L"MediaTabLyricsOverride",-1)!=0:UiBool(L"Modules.MediaTabLyrics",false);
    m.collapsedLyricsRoller=UiSettingString(L"Modules.CollapsedLyricsStyle",L"roller")!=L"line";
    m.lyricsFontFamily=UiSettingString(L"Modules.LyricsFontFamily",L"华文行楷");m.lyricsFontSizePt=ClampInt(PortGetIntSetting(L"Modules.LyricsFontSizePt",13),6,72);
    m.lyricsPlayedColor=PortColorFromHex(GetStringSettingCopy(L"Modules.LyricsPlayedColor"),D2D1::ColorF(0xFFFFFF));
    m.lyricsUnplayedColor=PortColorFromHex(GetStringSettingCopy(L"Modules.LyricsUnplayedColor"),D2D1::ColorF(0xAAB3C2));
    m.lyricsShadowColor=PortColorFromHex(GetStringSettingCopy(L"Modules.LyricsShadowColor"),D2D1::ColorF(0,0.72f));
    m.mainPillTimeFormat=UiSettingString(L"Modules.MainPillTimeFormat",L"24");m.mainPillDateFormat=UiSettingString(L"Modules.MainPillDateFormat",L"locale");m.mainPillWeekdayFormat=UiSettingString(L"Modules.MainPillWeekdayFormat",L"long");
    m.mainPillUnifiedStyle=UiBool(L"Modules.MainPillUnifiedStyle",true);m.mainPillUnifiedTextStyle.fontFamily=GetStringSettingCopy(L"Modules.MainPillUnifiedFontFamily");
    m.mainPillUnifiedTextStyle.fontSizePt=ClampInt(PortGetIntSetting(L"Modules.MainPillUnifiedFontSizePt",10),6,32);m.mainPillUnifiedTextStyle.lineSpacingPx=ClampInt(PortGetIntSetting(L"Modules.MainPillUnifiedLineSpacingPx",10),0,32);
    for(size_t i=0;i<kPillTextColumnCount;++i){auto& style=m.mainPillColumnStyles[i];const auto col=static_cast<PillTextColumn>(i);style.fontFamily=GetStringSettingCopy(MainPillStyleKey(col,L"FontFamily").c_str());
        style.fontSizePt=ClampInt(PortGetIntSetting(MainPillStyleKey(col,L"FontSizePt").c_str(),10),6,32);style.lineSpacingPx=ClampInt(PortGetIntSetting(MainPillStyleKey(col,L"LineSpacingPx").c_str(),10),0,32);}
    m.expandOnHover=Wh_GetIntValue(L"ExpandOnHoverOverride",-1)>=0?Wh_GetIntValue(L"ExpandOnHoverOverride",-1)!=0:UiBool(L"Behavior.ExpandOnHover",true);
    m.expandHoldSeconds=ClampInt(PortGetIntSetting(L"Behavior.ExpandHoldSeconds",3),0,30);m.autoHideIdleSeconds=PortGetIntSetting(L"Behavior.AutoHideIdleSeconds",0);m.expandedTabOrder=UiSettingString(L"Modules.ExpandedTabOrder",m.expandedTabOrder.c_str());
    m.notificationBanners=UiBool(L"Modules.NotificationBanners",true);m.mainPillMediaSourceOrder=PortGetStringArraySetting(L"Modules.MainPillMediaSourceOrder");
    const auto spectrum=UiSettingString(L"Appearance.SpectrumStyle",L"bars");m.spectrumStyle=spectrum==L"orb"?SpectrumStyle::Orb:spectrum==L"plasma"?SpectrumStyle::Plasma:spectrum==L"led"?SpectrumStyle::Led:SpectrumStyle::Bars;
    LoadMainPillConfiguration(m);if(m.mainPillUnifiedStyle)for(auto& column:m.mainPillColumns)column.style=m.mainPillUnifiedTextStyle;
    return m;
}
HWND UiItemWindow(HWND root,int id){HWND h=GetDlgItem(root,id);return h?h:GetDlgItem(g_settingsUi.viewport,id);}
LRESULT UiSend(HWND root,int id,UINT msg,WPARAM wp=0,LPARAM lp=0){return SendMessageW(UiItemWindow(root,id),msg,wp,lp);}
std::wstring UiText(HWND root,int id){std::wstring text(8193,L'\0');const int n=GetWindowTextW(UiItemWindow(root,id),text.data(),static_cast<int>(text.size()));text.resize(std::max(0,n));return text;}
void UiSet(HWND root,int id,const std::wstring& value){SetWindowTextW(UiItemWindow(root,id),value.c_str());}
bool UiChecked(HWND root,int id){return UiSend(root,id,BM_GETCHECK)==BST_CHECKED;}
int UiNumber(HWND root,int id,int fallback,int low,int high){auto text=UiText(root,id);wchar_t* end=nullptr;long n=wcstol(text.c_str(),&end,10);return end!=text.c_str()&&*end==0?ClampInt(static_cast<int>(n),low,high):fallback;}
std::wstring UiColorText(D2D1_COLOR_F color){wchar_t text[20]{};swprintf_s(text,L"#%02X%02X%02X%02X",int(color.r*255+0.5f),int(color.g*255+0.5f),int(color.b*255+0.5f),int(color.a*255+0.5f));return text;}
HWND UiControl(HWND root,int id,PCWSTR cls,PCWSTR text,DWORD style,int x,int y,int width,int height,UiRole role=UiRole::Note){
    auto& s=g_settingsUi; const int category=s.building; HWND parent=category>=0?s.viewport:root;
    if(wcscmp(cls,L"BUTTON")==0&&(style&BS_TYPEMASK)!=BS_AUTOCHECKBOX){style=(style&~BS_TYPEMASK)|BS_OWNERDRAW;role=UiRole::Action;}
    if(wcscmp(cls,L"LISTBOX")==0)role=UiRole::List;
    if(role==UiRole::Note||role==UiRole::Label)style|=SS_NOPREFIX;
    if(role==UiRole::Input)style|=WS_BORDER;
    UiItem item{nullptr,category,x,y,width,height,id,role};
    if(role!=UiRole::Input&&text&&*text)item.caption=text;
    HWND control=CreateWindowExW(0,cls,item.caption.empty()?text:UiTr(text),WS_CHILD|style,x,y,width,height,parent,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),GetModuleHandleW(nullptr),nullptr);
    if(control){
        item.hwnd=control;
        SendMessageW(control,WM_SETFONT,reinterpret_cast<WPARAM>(role==UiRole::Note?s.smallFont:s.font),FALSE);
        using ThemeFn=HRESULT(WINAPI*)(HWND,LPCWSTR,LPCWSTR);
        auto theme=reinterpret_cast<ThemeFn>(s.theme?GetProcAddress(s.theme,"SetWindowTheme"):nullptr);
        if(theme)theme(control,L"DarkMode_Explorer",nullptr);
        if(category>=0&&(style&WS_TABSTOP))UiStyleField(control,role==UiRole::Switch?1:role==UiRole::Combo?2:0);
        s.items.push_back(std::move(item));
    }
    return control;
}
void UiLabel(HWND root,PCWSTR text,int& y,int height=40){UiControl(root,-1,L"STATIC",text,SS_LEFT,34,y,616,height);y+=height+8;}
void UiCheck(HWND root,int id,PCWSTR text,bool checked,int& y){
    auto h=UiControl(root,id,L"BUTTON",text,BS_AUTOCHECKBOX|WS_TABSTOP,34,y,610,42,UiRole::Switch);
    SendMessageW(h,BM_SETCHECK,checked?BST_CHECKED:BST_UNCHECKED,0);y+=kUiRow;
}
void UiFieldLabel(HWND root,PCWSTR label,int& y,int id){
    UiControl(root,-1,L"STATIC",label,SS_LEFT|SS_CENTERIMAGE,34,y,200,30,UiRole::Label);
    if(id>=kUiTimeInfoBase&&id<kUiTimeInfoBase+4)g_settingsUi.items.back().timeField=id-kUiTimeInfoBase;
}
void UiEdit(HWND root,int id,PCWSTR label,const std::wstring& text,int& y,bool numeric=false,int height=30){
    UiFieldLabel(root,label,y,id);
    auto h=UiControl(root,id,L"EDIT",text.c_str(),WS_TABSTOP|(height>30?ES_MULTILINE|ES_AUTOVSCROLL|ES_WANTRETURN|WS_VSCROLL:ES_AUTOHSCROLL)|(numeric?ES_NUMBER:0),242,y,408,height,UiRole::Input);
    if(id>=kUiLyricsPlayedColor&&id<=kUiLyricsNextColor)UiControl(root,id+1000,L"STATIC",L"",SS_OWNERDRAW,616,y,32,30,UiRole::Color);
    SendMessageW(h,EM_SETMARGINS,EC_LEFTMARGIN|EC_RIGHTMARGIN,MAKELPARAM(8,8));
    SendMessageW(h,EM_SETLIMITTEXT,height>30?8192:256,0);y+=height+28;
}
HWND UiComboField(HWND root,int id,PCWSTR label,int& y){
    UiFieldLabel(root,label,y,id);
    auto h=UiControl(root,id,L"COMBOBOX",L"",CBS_DROPDOWNLIST|WS_VSCROLL|WS_TABSTOP,242,y,408,240,UiRole::Combo);
    if(id>=kUiTimeInfoBase&&id<kUiTimeInfoBase+4)g_settingsUi.items.back().timeField=id-kUiTimeInfoBase;
    SendMessageW(h,CB_SETITEMHEIGHT,static_cast<WPARAM>(-1),24);SendMessageW(h,CB_SETDROPPEDWIDTH,350,0);
    y+=kUiRow;return h;
}
void UiCombo(HWND root,int id,PCWSTR label,const UiTabOption* options,size_t count,const std::wstring& selected,int& y){
    auto h=UiComboField(root,id,label,y);int selection=0;
    g_settingsUi.items.back().options.assign(options,options+count);
    for(size_t i=0;i<count;++i){auto n=SendMessageW(h,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(UiTr(options[i].label)));
        SendMessageW(h,CB_SETITEMDATA,n,reinterpret_cast<LPARAM>(options[i].token));if(selected==options[i].token)selection=i;}
    SendMessageW(h,CB_SETCURSEL,selection,0);
}
std::wstring UiComboValue(HWND root,int id,PCWSTR fallback=L""){const auto n=UiSend(root,id,CB_GETCURSEL);const auto p=n>=0?UiSend(root,id,CB_GETITEMDATA,n):CB_ERR;return p!=CB_ERR&&p?reinterpret_cast<PCWSTR>(p):fallback;}
void UiSelectCombo(HWND root,int id,std::wstring_view token){const auto count=UiSend(root,id,CB_GETCOUNT);for(int i=0;i<count;++i){auto* value=reinterpret_cast<PCWSTR>(UiSend(root,id,CB_GETITEMDATA,i));if(value&&value!=reinterpret_cast<PCWSTR>(CB_ERR)&&token==value){UiSend(root,id,CB_SETCURSEL,i);return;}}UiSend(root,id,CB_SETCURSEL,0);}
int CALLBACK UiCollectFont(const LOGFONTW* lf,const TEXTMETRICW*,DWORD type,LPARAM data){
    if(type==TRUETYPE_FONTTYPE&&lf->lfFaceName[0])reinterpret_cast<std::vector<std::wstring>*>(data)->emplace_back(lf->lfFaceName);
    return 1;
}
void UiFont(HWND root,int id,PCWSTR label,const std::wstring& selected,int& y){
    if(g_settingsUi.fonts.empty()){
        HDC dc=GetDC(root);LOGFONTW query{};query.lfCharSet=DEFAULT_CHARSET;
        EnumFontFamiliesExW(dc,&query,UiCollectFont,reinterpret_cast<LPARAM>(&g_settingsUi.fonts),0);ReleaseDC(root,dc);
        std::sort(g_settingsUi.fonts.begin(),g_settingsUi.fonts.end(),[](const auto& a,const auto& b){return _wcsicmp(a.c_str(),b.c_str())<0;});
        g_settingsUi.fonts.erase(std::unique(g_settingsUi.fonts.begin(),g_settingsUi.fonts.end(),[](const auto& a,const auto& b){return EqualsNoCase(a,b);}),g_settingsUi.fonts.end());
    }
    auto h=UiComboField(root,id,label,y);auto& item=g_settingsUi.items.back();
    item.options.push_back({L"系统默认 / 跟随全局",L""});const auto first=SendMessageW(h,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(UiTr(L"系统默认 / 跟随全局")));SendMessageW(h,CB_SETITEMDATA,first,reinterpret_cast<LPARAM>(L""));
    int choice=0;
    for(const auto& font:g_settingsUi.fonts){const auto n=SendMessageW(h,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(font.c_str()));SendMessageW(h,CB_SETITEMDATA,n,reinterpret_cast<LPARAM>(font.c_str()));item.options.push_back({font.c_str(),font.c_str()});if(EqualsNoCase(font,selected))choice=static_cast<int>(item.options.size()-1);}
    SendMessageW(h,CB_SETCURSEL,choice,0);
}
std::wstring UiFontValue(HWND root,int id){const auto n=UiSend(root,id,CB_GETCURSEL);const auto v=n>=0?UiSend(root,id,CB_GETITEMDATA,n):CB_ERR;return v==CB_ERR||!v?L"":std::wstring(reinterpret_cast<PCWSTR>(v));}
void UiSelectFont(HWND root,int id,std::wstring_view family){auto h=UiItemWindow(root,id);for(int i=0,n=static_cast<int>(SendMessageW(h,CB_GETCOUNT,0,0));i<n;++i){const auto v=SendMessageW(h,CB_GETITEMDATA,i,0);if(v!=CB_ERR&&family==reinterpret_cast<PCWSTR>(v)){SendMessageW(h,CB_SETCURSEL,i,0);return;}}SendMessageW(h,CB_SETCURSEL,0,0);}
void UiCountCombo(HWND root,int id,PCWSTR label,int count,int selected,int& y){std::vector<std::wstring> labels;for(int n=1;n<=count;++n)labels.push_back(std::to_wstring(n));
    auto h=UiComboField(root,id,label,y);
    for(const auto& value:labels)SendMessageW(h,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(value.c_str()));
    SendMessageW(h,CB_SETCURSEL,ClampInt(selected-1,0,count-1),0);}
void UiStatus(HWND root,PCWSTR message){UiSet(root,kUiStatus,UiTr(message));}
void UiRefreshApps(HWND root){
    DesktopIntegration::DiscoverNotificationSources();
    const auto blocked=PortGetStringArraySetting(L"Modules.NotificationBlockedApps");auto sources=PortReadNotificationSources();std::vector<UiAppEntry> next;
    // A transient read failure must never erase the visible list or draft choices.
    for(const auto& app:g_settingsUi.apps)if(std::none_of(sources.begin(),sources.end(),[&](const auto& n){return EqualsNoCase(n,app.name);}))sources.push_back(app.name);
    for(const auto& name:blocked)if(std::none_of(sources.begin(),sources.end(),[&](const auto& n){return EqualsNoCase(n,name);}))sources.push_back(name);
    for(const auto& name:sources){auto old=std::find_if(g_settingsUi.apps.begin(),g_settingsUi.apps.end(),[&](const auto& a){return a.name==name;});
        const bool allowed=old!=g_settingsUi.apps.end()?old->allowed:std::none_of(blocked.begin(),blocked.end(),[&](const auto& a){return EqualsNoCase(a,name);});next.push_back({name,allowed});}
    g_settingsUi.apps=std::move(next);UiSend(root,kUiAppList,WM_SETREDRAW,FALSE);UiSend(root,kUiAppList,LB_RESETCONTENT);
    if(g_settingsUi.apps.empty())UiSend(root,kUiAppList,LB_ADDSTRING,0,reinterpret_cast<LPARAM>(UiTr(L"尚未发现通知来源；新来源默认允许。")));
    for(const auto& app:g_settingsUi.apps)UiSend(root,kUiAppList,LB_ADDSTRING,0,reinterpret_cast<LPARAM>(app.name.c_str()));UiSend(root,kUiAppList,WM_SETREDRAW,TRUE);InvalidateRect(UiItemWindow(root,kUiAppList),nullptr,FALSE);
}
void UiRefreshMediaSources(HWND root){
    std::vector<std::wstring> order=g_settingsUi.model.mainPillMediaSourceOrder;
    if(!g_settingsUi.mediaSources.empty()){order.clear();for(const auto& entry:g_settingsUi.mediaSources)order.push_back(entry.aumid);}
    const auto discovered=PortReadMediaSourceRegistry();std::vector<UiMediaEntry> next;
    for(const auto& token:order){auto found=std::find_if(discovered.begin(),discovered.end(),[&](const auto& item){return EqualsNoCase(item.aumid,token);});next.push_back({token,found!=discovered.end()?found->name:UiTr(L"已保存来源 · ")+token.substr(0,64)});}
    for(const auto& item:discovered)if(std::none_of(next.begin(),next.end(),[&](const auto& entry){return EqualsNoCase(entry.aumid,item.aumid);}))next.push_back({item.aumid,item.name});
    g_settingsUi.mediaSources=std::move(next);UiSend(root,kUiMediaSourceList,WM_SETREDRAW,FALSE);UiSend(root,kUiMediaSourceList,LB_RESETCONTENT);
    for(size_t i=0;i<g_settingsUi.mediaSources.size();++i){const auto& entry=g_settingsUi.mediaSources[i];auto n=UiSend(root,kUiMediaSourceList,LB_ADDSTRING,0,reinterpret_cast<LPARAM>(entry.name.c_str()));UiSend(root,kUiMediaSourceList,LB_SETITEMDATA,n,i);}
    UiSend(root,kUiMediaSourceList,LB_SETCURSEL,0);UiSend(root,kUiMediaSourceList,WM_SETREDRAW,TRUE);InvalidateRect(UiItemWindow(root,kUiMediaSourceList),nullptr,FALSE);
}
void UiReadColumn(HWND root,int changed=0){
    auto& model=g_settingsUi.model;auto& column=model.mainPillColumns[g_settingsUi.column];
    if(!changed||changed==kUiColumnFont)column.style.fontFamily=UiFontValue(root,kUiColumnFont);
    if(!changed||changed==kUiColumnSize)column.style.fontSizePt=UiNumber(root,kUiColumnSize,column.style.fontSizePt,6,32);
    if(!changed||changed==kUiColumnGap)column.style.lineSpacingPx=UiNumber(root,kUiColumnGap,column.style.lineSpacingPx,0,32);
    std::vector<std::wstring> contents;for(int i=0;i<6;++i)if(UiChecked(root,kUiColumnContentBase+i))contents.push_back(kUiContents[i].token);column.contents=PillJoin(contents);
    if(model.mainPillUnifiedStyle){
        if(!changed||changed==kUiColumnFont)model.mainPillUnifiedTextStyle.fontFamily=column.style.fontFamily;
        if(!changed||changed==kUiColumnSize)model.mainPillUnifiedTextStyle.fontSizePt=column.style.fontSizePt;
        if(!changed||changed==kUiColumnGap)model.mainPillUnifiedTextStyle.lineSpacingPx=column.style.lineSpacingPx;
        for(auto& current:model.mainPillColumns)current.style=model.mainPillUnifiedTextStyle;
    }
}
void UiShowColumn(HWND root){bool old=g_settingsUi.updating;g_settingsUi.updating=true;const auto& column=g_settingsUi.model.mainPillColumns[g_settingsUi.column];
    UiSelectFont(root,kUiColumnFont,column.style.fontFamily);UiSet(root,kUiColumnSize,std::to_wstring(column.style.fontSizePt));UiSet(root,kUiColumnGap,std::to_wstring(column.style.lineSpacingPx));
    const auto tokens=PillTokens(column.contents);for(int i=0;i<6;++i)UiSend(root,kUiColumnContentBase+i,BM_SETCHECK,std::find(tokens.begin(),tokens.end(),kUiContents[i].token)!=tokens.end()?BST_CHECKED:BST_UNCHECKED);g_settingsUi.updating=old;
}
void UiReadTimeRow(HWND root){const int count=ClampInt(static_cast<int>(UiSend(root,kUiTimeInfoCount,CB_GETCURSEL))+1,1,4);std::vector<std::wstring> values;
    for(int i=0;i<count;++i)values.push_back(UiComboValue(root,kUiTimeInfoBase+i,L"none"));g_settingsUi.model.mainPillTimeRows[g_settingsUi.row]=PillJoin(values);}
void UiShowTimeRow(HWND root){bool old=g_settingsUi.updating;g_settingsUi.updating=true;auto values=PillTokens(g_settingsUi.model.mainPillTimeRows[g_settingsUi.row]);
    UiSend(root,kUiTimeInfoCount,CB_SETCURSEL,ClampInt(static_cast<int>(values.size()),1,4)-1);
    for(int i=0;i<4;++i)UiSelectCombo(root,kUiTimeInfoBase+i,i<static_cast<int>(values.size())?values[i]:L"none");g_settingsUi.updating=old;
}
LRESULT CALLBACK UiAppListProc(HWND hwnd,UINT msg,WPARAM wp,LPARAM lp){
    if(msg==WM_KEYDOWN&&(wp==VK_SPACE||wp==VK_RETURN)){SendMessageW(g_settingsUi.hwnd,WM_COMMAND,MAKEWPARAM(kUiAppList,LBN_DBLCLK),reinterpret_cast<LPARAM>(hwnd));return 0;}
    return CallWindowProcW(g_settingsUi.appListPreviousProc,hwnd,msg,wp,lp);
}
void UiCatalogStatus(HWND root) {
    using namespace IslandCatalog;
    const auto mode = CurrentMode();
    const bool installed = IsInstalled();
    EnableWindow(UiItemWindow(root,kUiCatalogEnable), installed && mode == Mode::Default);
    EnableWindow(UiItemWindow(root,kUiCatalogDisable), installed && mode == Mode::Ours);
    UiSet(root,kUiCatalogStatus,UiTr(!installed ? L"清单管理仅限当前可执行文件旁的设置目录。" :
        mode == Mode::Ours ? L"已启用。普通启动即可；已经运行的 RustyFiles 需正常退出后重新打开。" :
        mode == Mode::Other ? L"已有其他清单设置或无法读取，未改动。" : L"未启用本地卡片。灵动岛可以独立运行。"));
}
void UiChangeCatalog(HWND root, bool enable) {
    const auto prompt = enable ? L"将设置当前 Windows 用户的 RUSTYFILES_ADDONS_MANIFEST，影响该用户所有 RustyFiles 副本。只引用当前可执行文件目录中的清单；不修改 RustyFiles 主程序。继续？" :
        L"移除此安装设置的用户清单变量，恢复官方清单？";
    if (MessageBoxW(root,UiTr(prompt),L"RustyFiles",MB_YESNO|MB_DEFBUTTON2|MB_ICONQUESTION)!=IDYES) return;
    const bool ok = IslandCatalog::SetEnabled(enable);
    UiCatalogStatus(root);
    UiSet(root,kUiStatus,UiTr(ok ? L"清单已切换。请正常退出并重新打开 RustyFiles。" : L"清单切换失败，未覆盖其他清单。"));
}
void UiBuildCategory(HWND root,int index){auto& category=g_settingsUi.categories[index];if(category.created)return;category.created=true;g_settingsUi.building=index;g_settingsUi.updating=true;int y=3;auto& m=g_settingsUi.model;
    if(index==0){const UiTabOption langs[]={{L"简体中文",L"zh"},{L"English",L"en"},{L"日本語",L"ja"},{L"跟随系统",L"auto"}};UiCombo(root,kUiLanguage,L"界面语言",langs,4,m.language,y);
        UiEdit(root,kUiCity,L"天气城市",m.weatherCity,y);const UiTabOption shapes[]={{L"刘海",L"notch"},{L"胶囊",L"pill"},{L"圆角矩形",L"w11"}};UiCombo(root,kUiShape,L"胶囊形状",shapes,3,UiSettingString(L"Appearance.ShapeStyle",L"notch"),y);
        UiControl(root,kUiVersion,L"STATIC",L"Win Island · v" WIN_ISLAND_VERSION,SS_LEFT,34,y,610,28);y+=34;
        g_settingsUi.startupInitial=DesktopIntegration::StartupEnabled();
        UiCheck(root,kUiStartup,L"登录 Windows 后自动启动（当前用户）",g_settingsUi.startupInitial,y);
        if(g_portIsolated)EnableWindow(UiItemWindow(root,kUiStartup),FALSE);
        UiFont(root,kUiGlobalFont,L"全局字体",m.fontFamily,y);
        UiLabel(root,L"保存只应用你修改过的分类，不会覆盖其他分类的新设置。",y);
        UiLabel(root,L"RustyFiles 本地插件卡片 · 可选。使用当前 Windows 用户的清单变量，影响该用户的所有 RustyFiles 副本。灵动岛运行时定期合并官方清单。",y,60);
        UiControl(root,kUiCatalogEnable,L"BUTTON",L"启用本地卡片…",WS_TABSTOP,34,y,198,32);
        UiControl(root,kUiCatalogDisable,L"BUTTON",L"恢复官方清单…",WS_TABSTOP,242,y,198,32);y+=40;
        UiControl(root,kUiCatalogStatus,L"STATIC",L"",SS_LEFT,34,y,610,52);y+=60;
        UiCatalogStatus(root);}
    else if(index==1){UiCountCombo(root,kUiColumnCount,L"主胶囊显示几栏",8,m.mainPillColumnCount,y);UiCheck(root,kUiPillUnifiedStyle,L"统一字体 / 字号 / 行间距；关闭后保留最近修改值",m.mainPillUnifiedStyle,y);
        UiCountCombo(root,kUiColumnSelect,L"正在设置的栏位",8,1,y);UiFont(root,kUiColumnFont,L"字体（跟随全局或选择已安装字体）",m.mainPillColumns[0].style.fontFamily,y);
        UiEdit(root,kUiColumnSize,L"文字大小 · pt",std::to_wstring(m.mainPillColumns[0].style.fontSizePt),y,true);UiEdit(root,kUiColumnGap,L"行间距 · px",std::to_wstring(m.mainPillColumns[0].style.lineSpacingPx),y,true);
        UiLabel(root,L"本栏显示内容（可多选，按下列顺序上下排列）：",y,28);const auto values=PillTokens(m.mainPillColumns[0].contents);
        for(int i=0;i<6;++i)UiCheck(root,kUiColumnContentBase+i,kUiContents[i].label,std::find(values.begin(),values.end(),kUiContents[i].token)!=values.end(),y);
        UiLabel(root,L"默认：节日 / 时间 / 天气 / 硬件 / 总网速。每栏独立保存；隐藏的后续栏位保留配置。",y);}
    else if(index==2){const UiTabOption time[]={{L"24 小时 · HH:mm:ss",L"24"},{L"12 小时 · h:mm:ss",L"12"},{L"英文 12 小时 · AM / PM",L"en-long"},{L"跟随系统",L"locale"}};
        const UiTabOption date[]={{L"中文 / 系统",L"locale"},{L"ISO · yyyy-MM-dd",L"iso"},{L"完整英文 · December 24, 2026",L"en-long"},{L"美国 · MM/dd/yyyy",L"us"},{L"英国 · dd/MM/yyyy",L"uk"}};
        const UiTabOption weekday[]={{L"完整名称",L"long"},{L"简短名称",L"short"},{L"英文完整名称",L"en-long"},{L"英文简短名称",L"en-short"}};
        UiCombo(root,kUiTimeFormat,L"时间格式",time,4,m.mainPillTimeFormat,y);UiCombo(root,kUiDateFormat,L"公历日期格式",date,5,m.mainPillDateFormat,y);UiCombo(root,kUiWeekdayFormat,L"星期格式",weekday,4,m.mainPillWeekdayFormat,y);
        UiLabel(root,L"农历按干支年-月-日显示，如 丙午-01-01；闰月单独标注。每行最多选择四项。",y);
        UiCountCombo(root,kUiTimeRows,L"时间栏显示几行",4,m.mainPillTimeRowCount,y);UiCountCombo(root,kUiTimeRowSelect,L"正在设置的行",4,1,y);
        const auto values=PillTokens(m.mainPillTimeRows[0]);UiCountCombo(root,kUiTimeInfoCount,L"本行信息数量",4,ClampInt(static_cast<int>(values.size()),1,4),y);
        for(int i=0;i<4;++i){const auto label=L"本行信息 "+std::to_wstring(i+1);UiCombo(root,kUiTimeInfoBase+i,label.c_str(),kUiTimeFields,std::size(kUiTimeFields),i<static_cast<int>(values.size())?values[i]:L"none",y);}}
    else if(index==3){UiCheck(root,kUiPillHardware,L"启用主胶囊硬件内容",m.hardwareMonitorInPill,y);UiCheck(root,kUiHardwareCpu,L"CPU · 上行左列",m.mainPillHardwareCpu,y);UiCheck(root,kUiHardwareRam,L"RAM · 下行左列",m.mainPillHardwareRam,y);
        UiCheck(root,kUiHardwareGpu,L"GPU · 上行右列",m.mainPillHardwareGpu,y);UiCheck(root,kUiHardwareDisk,L"SYS · 系统盘空间使用率（不是网速）",m.mainPillHardwareDisk,y);
        UiCheck(root,kUiHardwareActiveDisk,L"IO · 显示读写最忙的逻辑盘及 R / W 速率",m.mainPillHardwareActiveDisk,y);
        UiLabel(root,L"IO 是磁盘读写计数，不等于前台程序正在使用的盘符；无读写时显示 idle，不猜测盘符。",y);
        UiCheck(root,kUiHardwareUpload,L"总上传网速 · Lucide 云上传图标",m.mainPillHardwareUpload,y);UiCheck(root,kUiHardwareDownload,L"总下载网速 · Lucide 云下载图标",m.mainPillHardwareDownload,y);
        UiLabel(root,L"总网速按活动物理网卡计算，自动使用 B/s、KB/s、MB/s、GB/s；不是传输任务的单应用速率。",y);
        UiCheck(root,kUiWeatherModule,L"启用天气（联网查询城市）",UiBool(L"Modules.Weather",false),y);
        UiCheck(root,kUiTransferModule,L"启用传输监测",UiBool(L"Modules.Transfers",false),y);
        UiCheck(root,kUiClipboardModule,L"启用剪贴板提示",UiBool(L"Modules.Clipboard",false),y);
        UiCheck(root,kUiPillWeather,L"天气 · 温度在上、图标在下，中心对齐",m.mainPillShowWeather,y);UiCheck(root,kUiCalendarLunar,L"展开日历显示农历",m.calendarShowLunar,y);UiCheck(root,kUiTransfersInPill,L"允许显示活动传输任务（还需给某栏选中“传输任务”）",m.transfersInPill,y);}
    else if(index==4){UiCheck(root,kUiHolidayTab,L"展开时显示独立节日卡片",m.holidayTab,y);
        UiCheck(root,kUiHolidayEnabled,L"主胶囊显示最近节日倒计时（默认最左栏）",m.holidayCountdown,y);UiCheck(root,kUiHolidayPrevious,L"同时显示上一个节日",m.holidayShowPrevious,y);UiCheck(root,kUiHolidayNext,L"节日期间同时显示下一个节日",m.holidayShowNext,y);
        UiCheck(root,kUiHolidayRegional,L"包含壮族三月三、彝族火把节等地区性传统日期",m.holidayIncludeRegional,y);UiCheck(root,kUiHolidayOnline,L"自动联网更新年度法定放假 / 调休数据",m.holidayOnlineSync,y);
        UiLabel(root,L"已附带 2026 / 2027 年公告整理数据。联网源为 holiday-cn，非政府 API；地区性节日不是全国法定假期。藏历 / 伊斯兰节日及地方日期可按当地公告自定义。",y,64);
        UiEdit(root,kUiHolidayCustom,L"重要日期 · 每行一项",m.holidayCustomDates,y,false,140);UiLabel(root,L"例：生日|06-18   纪念日|2027-03-08|annual\n农历日期：家人生日|lunar:08-15；固定 YYYY-MM-DD 默认不重复。",y,48);
        UiControl(root,kUiHolidaySync,L"BUTTON",L"现在同步年度放假数据",WS_TABSTOP,34,y,300,32);y+=40;
        UiControl(root,kUiHolidayStatus,L"STATIC",L"同步在后台进行，不阻塞界面；失败时保留本地数据。",SS_LEFT,34,y,610,40);y+=48;}
    else if(index==5){UiCheck(root,kUiMediaKeepMain,L"媒体播放时保留主胶囊信息",m.mediaKeepMainInfo,y);UiCheck(root,kUiMediaSourcesVertical,L"主胶囊纵向显示媒体来源",m.mainPillMediaSourcesVertical,y);UiCheck(root,kUiVisualizer,L"歌词页显示音乐可视化",m.lyricsVisualizer,y);
        const UiTabOption styles[]={{L"纵向频谱柱",L"bars"},{L"脉冲球",L"orb"},{L"等离子曲线",L"plasma"},{L"LED 矩阵",L"led"}};
        const wchar_t* selected=m.spectrumStyle==SpectrumStyle::Orb?L"orb":m.spectrumStyle==SpectrumStyle::Plasma?L"plasma":m.spectrumStyle==SpectrumStyle::Led?L"led":L"bars";
        UiCombo(root,kUiSpectrumStyle,L"音乐可视化样式",styles,4,selected,y);
        UiControl(root,kUiSpectrumRefresh,L"BUTTON",L"刷新实际音频采集 / 绘制状态",WS_TABSTOP,34,y,350,32);y+=40;
        UiControl(root,kUiSpectrumStatus,L"STATIC",L"点击读取运行中灵动岛的真实采集与绘制计数，不控制播放器。",SS_LEFT,34,y,610,48);y+=56;
        UiLabel(root,L"读取系统输出的真实音频，不依赖 SMTC 单独决定是否采集；静音时不伪造跳动。它不是某一播放器的专属音轨隔离。",y,56);}
    else if(index==6){UiCheck(root,kUiLyrics,L"启用歌词（LX Music 本地接口；其他来源通用匹配）",m.lyrics,y);UiCheck(root,kUiCollapsedLyrics,L"收起胶囊显示歌词",m.collapsedLyrics,y);UiCheck(root,kUiMediaTabLyrics,L"媒体卡片歌词面板",m.mediaTabLyrics,y);
        const UiTabOption styles[]={{L"3D 圆柱滚筒 + Gaussian 景深模糊",L"roller"},{L"单行",L"line"}};UiCombo(root,kUiCollapsedLyricsStyle,L"歌词样式",styles,2,m.collapsedLyricsRoller?L"roller":L"line",y);
        UiFont(root,kUiLyricsFontFamily,L"歌词字体",m.lyricsFontFamily,y);UiEdit(root,kUiLyricsFontSize,L"歌词字号 · pt",std::to_wstring(m.lyricsFontSizePt),y,true);
        const UiTabOption modes[]={{L"横向滚动 · 默认，不压扁文字",L"scroll"},{L"自动加宽胶囊 · 达到屏幕上限后滚动",L"resize"}};UiCombo(root,kUiLyricsLongMode,L"当前句过长时",modes,2,m.lyricsLongLineMode==LyricsLongLineMode::Scroll?L"scroll":L"resize",y);
        UiEdit(root,kUiLyricsPlayedColor,L"当前句 · 已播放颜色",UiColorText(m.lyricsPlayedColor),y);UiEdit(root,kUiLyricsUnplayedColor,L"当前句 · 未播放颜色",UiColorText(m.lyricsUnplayedColor),y);
        UiEdit(root,kUiLyricsPreviousColor,L"上一句颜色",UiColorText(m.lyricsPreviousColor),y);UiEdit(root,kUiLyricsNextColor,L"下一句颜色",UiColorText(m.lyricsNextColor),y);UiEdit(root,kUiLyricsShadowColor,L"阴影颜色",UiColorText(m.lyricsShadowColor),y);
        UiLabel(root,L"颜色为 #RRGGBB 或 #RRGGBBAA（最后两位为透明度）。歌词字号 6–72 pt；无时间戳的歌词不声称真实同步。",y);}
    else if(index==7){UiCheck(root,kUiBanners,L"显示 Windows 通知横幅",m.notificationBanners,y);UiLabel(root,L"注册过通知的应用无需等待新通知；已发现来源会保留。双击或空格切换允许 / 屏蔽；只按精确名称匹配。",y,56);
        UiControl(root,kUiAppList,L"LISTBOX",L"",LBS_OWNERDRAWFIXED|LBS_HASSTRINGS|LBS_NOTIFY|WS_VSCROLL|WS_TABSTOP,34,y,610,200);y+=210;UiControl(root,kUiAppRefresh,L"BUTTON",L"刷新已发现来源",WS_TABSTOP,34,y,240,32);y+=40;UiRefreshApps(root);g_settingsUi.appListPreviousProc=reinterpret_cast<WNDPROC>(SetWindowLongPtrW(UiItemWindow(root,kUiAppList),GWLP_WNDPROC,reinterpret_cast<LONG_PTR>(UiAppListProc)));}
    else if(index==8){const UiTabOption mode[]={{L"悬停展开",L"hover"},{L"点击展开",L"click"}};UiCombo(root,kUiExpandMode,L"展开方式",mode,2,m.expandOnHover?L"hover":L"click",y);UiEdit(root,kUiHold,L"离岛后收起展开页 · 秒（0=不自动）",std::to_wstring(m.expandHoldSeconds),y,true);
        UiEdit(root,kUiIdleHide,L"空闲隐藏整岛 · 秒（0=不隐藏）",std::to_wstring(std::max(0,m.autoHideIdleSeconds)),y,true);
        UiLabel(root,L"鼠标离岛开始计时；岛外活动不延长，返回岛内取消。基本胶囊隐藏逻辑独立。",y);
        UiLabel(root,L"次级展开卡片顺序（时间 / 媒体页固定在首位）：",y,30);auto list=UiControl(root,kUiTabOrder,L"LISTBOX",L"",LBS_HASSTRINGS|LBS_NOTIFY|WS_VSCROLL|WS_TABSTOP,34,y,610,174);y+=184;
        const auto values=DashboardOrder(m.expandedTabOrder);
        for(const auto& value:values)for(size_t i=0;i<std::size(kUiTabs);++i)if(value==kUiTabs[i].token){auto n=SendMessageW(list,LB_ADDSTRING,0,reinterpret_cast<LPARAM>(UiTr(kUiTabs[i].label)));SendMessageW(list,LB_SETITEMDATA,n,i);}
        SendMessageW(list,LB_SETCURSEL,0,0);UiControl(root,kUiTabUp,L"BUTTON",L"上移",WS_TABSTOP,34,y,140,32);UiControl(root,kUiTabDown,L"BUTTON",L"下移",WS_TABSTOP,186,y,140,32);y+=40;}
    else if(index==9){UiLabel(root,L"这里只刷新已发现 / 已保存的 SMTC 来源，不启动播放器。关闭的来源仍保留排序。",y);UiControl(root,kUiMediaSourceList,L"LISTBOX",L"",LBS_HASSTRINGS|LBS_NOTIFY|WS_VSCROLL|WS_TABSTOP,34,y,610,190);y+=200;
        UiControl(root,kUiMediaSourceRefresh,L"BUTTON",L"刷新来源",WS_TABSTOP,34,y,160,32);UiControl(root,kUiMediaSourceUp,L"BUTTON",L"上移",WS_TABSTOP,206,y,140,32);UiControl(root,kUiMediaSourceDown,L"BUTTON",L"下移",WS_TABSTOP,358,y,140,32);y+=40;UiRefreshMediaSources(root);}
    else if(index==10){
        auto zMode=UiSettingString(L"Behavior.PillZOrderMode",L"");
        if(zMode.empty())zMode=UiBool(L"Behavior.AlwaysOnTop",false)?L"topmost":L"auto";
        const auto hideMode=UiSettingString(L"Behavior.OverlapHideMode",L"all");
        const auto transparency=std::to_wstring(Wh_GetIntValue(L"PillTransparencyOverride",-1)>=0?Wh_GetIntValue(L"PillTransparencyOverride",-1):ConfiguredPillTransparency());
        UiCombo(root,kUiPillZMode,L"窗口层级模式",kUiPillZModes,std::size(kUiPillZModes),zMode,y);
        UiCombo(root,kUiOverlapHideMode,L"重叠时隐藏范围",kUiOverlapHideModes,std::size(kUiOverlapHideModes),hideMode,y);
        UiCheck(root,kUiInteractionLock,L"锁定灵动岛点击穿透（点击操作下层窗口）",m.interactionLock,y);
        UiEdit(root,kUiInteractionUnlockDelay,L"停留多久后临时解锁 · 毫秒（250–5000）",std::to_wstring(m.interactionUnlockDelayMs),y,true);
        UiCheck(root,kUiFollowRustyFilesLook,L"跟随 RustyFiles 外观（look.json）",m.followRustyFilesLook,y);
        UiLabel(root,L"只影响由 RustyFiles 启动并提供 look.json 的插件实例；关闭后使用 Win Island 本地主题、字体、字号和材质。",y,56);
        UiEdit(root,kUiPillTransparency,L"主胶囊透明度 · %",transparency,y,true);
        EnableWindow(UiItemWindow(root,kUiOverlapHideMode),zMode==L"hide-overlap");
        UiLabel(root,L"透明度适用于所有层级模式：0% 完全不透明，100% 背景完全透明；文字不变透明。",y,48);
        UiLabel(root,L"自动模式：重叠时将主胶囊放到其他软件下方；鼠标悬停时临时置顶。检测仅作用于主胶囊范围，不改变其他窗口设置。",y,64);
        UiLabel(root,L"隐藏范围只在重叠隐藏模式生效。只隐藏信息会回收信息栏位并保留媒体；只隐藏媒体会重新测量主信息，不缩放文字。全部收起会隐藏整岛与并排卡片。",y,64);
    }
    category.height=y+8;g_settingsUi.building=-1;g_settingsUi.updating=false;
}
#include "dynamic-island-settings-pages.inc"
void UiMoveList(HWND root,int id,int direction){auto list=UiItemWindow(root,id);const int selected=static_cast<int>(SendMessageW(list,LB_GETCURSEL,0,0)),target=selected+direction,count=static_cast<int>(SendMessageW(list,LB_GETCOUNT,0,0));if(selected<0||target<0||target>=count)return;
    wchar_t text[512]{};SendMessageW(list,LB_GETTEXT,selected,reinterpret_cast<LPARAM>(text));const auto data=SendMessageW(list,LB_GETITEMDATA,selected,0);SendMessageW(list,LB_DELETESTRING,selected,0);
    auto n=SendMessageW(list,LB_INSERTSTRING,target,reinterpret_cast<LPARAM>(text));SendMessageW(list,LB_SETITEMDATA,n,data);SendMessageW(list,LB_SETCURSEL,n,0);
}
std::wstring UiTabOrder(HWND root){std::vector<std::wstring> values;const auto count=UiSend(root,kUiTabOrder,LB_GETCOUNT);for(int i=0;i<count;++i){auto n=UiSend(root,kUiTabOrder,LB_GETITEMDATA,i);if(n>=0&&n<static_cast<LRESULT>(std::size(kUiTabs)))values.push_back(kUiTabs[n].token);}return PillJoin(values);}
bool SaveSettingsUi(HWND root){
    std::string json;HANDLE file=CreateFileW(g_portSettingsPath.c_str(),GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);if(file==INVALID_HANDLE_VALUE)return false;
    LARGE_INTEGER length{};if(!GetFileSizeEx(file,&length)||length.QuadPart<=0||length.QuadPart>16*1024*1024){CloseHandle(file);return false;}json.resize(static_cast<size_t>(length.QuadPart));DWORD read=0;const bool ok=ReadFile(file,json.data(),static_cast<DWORD>(json.size()),&read,nullptr)&&read==json.size();CloseHandle(file);
    SharedJson::Json current;if(!ok||!SharedJson::ParseJson(json,&current))return false;
    auto string=[&](PCWSTR key,std::wstring_view value){return ReplaceOrAddJsonValue(json,PortUtf8(key),UiJsonString(PortUtf8(value)));};
    auto boolean=[&](PCWSTR key,bool value){return ReplaceOrAddJsonValue(json,PortUtf8(key),value?"true":"false");};
    auto number=[&](PCWSTR key,int value){return string(key,std::to_wstring(value));};auto& m=g_settingsUi.model;const auto& cat=g_settingsUi.categories;
    if(cat[0].dirty&&(!string(L"Modules.Language",UiComboValue(root,kUiLanguage,L"zh"))||!string(L"Modules.WeatherCity",UiText(root,kUiCity))||!string(L"Appearance.ShapeStyle",UiComboValue(root,kUiShape,L"notch"))))return false;
    if(cat[0].dirty && !string(L"Themes.FontFamily",UiFontValue(root,kUiGlobalFont)))return false;
    if(cat[1].dirty){UiReadColumn(root);m.mainPillColumnCount=static_cast<int>(UiSend(root,kUiColumnCount,CB_GETCURSEL))+1;
        if(!boolean(L"Modules.MainPillColumnLayoutEnabled",true)||!number(L"Modules.MainPillColumnCount",ClampInt(m.mainPillColumnCount,1,8))||!boolean(L"Modules.MainPillUnifiedStyle",m.mainPillUnifiedStyle)||
            !string(L"Modules.MainPillUnifiedFontFamily",m.mainPillUnifiedTextStyle.fontFamily)||!number(L"Modules.MainPillUnifiedFontSizePt",m.mainPillUnifiedTextStyle.fontSizePt)||!number(L"Modules.MainPillUnifiedLineSpacingPx",m.mainPillUnifiedTextStyle.lineSpacingPx))return false;
        for(size_t i=0;i<m.mainPillColumns.size();++i){const auto prefix=L"Modules.MainPillColumn"+std::to_wstring(i+1);const auto& c=m.mainPillColumns[i];if(!string((prefix+L"Contents").c_str(),c.contents)||!string((prefix+L"FontFamily").c_str(),c.style.fontFamily)||!number((prefix+L"FontSizePt").c_str(),c.style.fontSizePt)||!number((prefix+L"LineSpacingPx").c_str(),c.style.lineSpacingPx))return false;}}
    if(cat[2].dirty){UiReadTimeRow(root);if(!number(L"Modules.MainPillTimeRowCount",static_cast<int>(UiSend(root,kUiTimeRows,CB_GETCURSEL))+1)||!string(L"Modules.MainPillTimeFormat",UiComboValue(root,kUiTimeFormat,L"24"))||!string(L"Modules.MainPillDateFormat",UiComboValue(root,kUiDateFormat,L"locale"))||!string(L"Modules.MainPillWeekdayFormat",UiComboValue(root,kUiWeekdayFormat,L"long")))return false;
        for(size_t i=0;i<4;++i)if(!string((L"Modules.MainPillTimeRow"+std::to_wstring(i+1)+L"Contents").c_str(),m.mainPillTimeRows[i]))return false;}
    if(cat[3].dirty){const std::pair<PCWSTR,int> keys[]={{L"Modules.Weather",kUiWeatherModule},{L"Modules.Transfers",kUiTransferModule},{L"Modules.Clipboard",kUiClipboardModule},{L"Modules.HardwareMonitorInPill",kUiPillHardware},{L"Modules.MainPillHardwareCpu",kUiHardwareCpu},{L"Modules.MainPillHardwareRam",kUiHardwareRam},{L"Modules.MainPillHardwareGpu",kUiHardwareGpu},{L"Modules.MainPillHardwareDisk",kUiHardwareDisk},{L"Modules.MainPillHardwareActiveDisk",kUiHardwareActiveDisk},{L"Modules.MainPillHardwareUpload",kUiHardwareUpload},{L"Modules.MainPillHardwareDownload",kUiHardwareDownload},{L"Modules.MainPillShowWeather",kUiPillWeather},{L"Modules.CalendarShowLunar",kUiCalendarLunar},{L"Modules.TransfersInPill",kUiTransfersInPill}};for(const auto& [key,id]:keys)if(!boolean(key,UiChecked(root,id)))return false;}
    if(cat[4].dirty){const std::pair<PCWSTR,int> keys[]={{L"Modules.HolidayTab",kUiHolidayTab},{L"Modules.HolidayCountdown",kUiHolidayEnabled},{L"Modules.HolidayShowPrevious",kUiHolidayPrevious},{L"Modules.HolidayShowNext",kUiHolidayNext},{L"Modules.HolidayIncludeRegional",kUiHolidayRegional},{L"Modules.HolidayOnlineSync",kUiHolidayOnline}};for(const auto& [key,id]:keys)if(!boolean(key,UiChecked(root,id)))return false;if(!string(L"Modules.HolidayCustomDates",UiText(root,kUiHolidayCustom)))return false;}
    if(cat[5].dirty&&(!boolean(L"Modules.MediaKeepMainInfo",UiChecked(root,kUiMediaKeepMain))||!boolean(L"Modules.MainPillMediaSourcesVertical",UiChecked(root,kUiMediaSourcesVertical))||!boolean(L"Modules.LyricsVisualizer",UiChecked(root,kUiVisualizer))||!string(L"Appearance.SpectrumStyle",UiComboValue(root,kUiSpectrumStyle,L"bars"))))return false;
    if(cat[6].dirty){const std::pair<PCWSTR,int> colors[]={{L"Modules.LyricsPlayedColor",kUiLyricsPlayedColor},{L"Modules.LyricsUnplayedColor",kUiLyricsUnplayedColor},{L"Modules.LyricsPreviousColor",kUiLyricsPreviousColor},{L"Modules.LyricsNextColor",kUiLyricsNextColor},{L"Modules.LyricsShadowColor",kUiLyricsShadowColor}};
        for(const auto& [key,id]:colors){auto value=UiText(root,id);std::wstring_view v(value);if(!v.empty()&&v.front()==L'#')v.remove_prefix(1);if((v.size()!=6&&v.size()!=8)||!std::all_of(v.begin(),v.end(),[](wchar_t c){return std::iswxdigit(c)!=0;})){UiStatus(root,L"颜色格式错误：请使用 #RRGGBB 或 #RRGGBBAA。");return false;}if(!string(key,value))return false;}
        const auto family=UiFontValue(root,kUiLyricsFontFamily);
        if(!boolean(L"Modules.Lyrics",UiChecked(root,kUiLyrics))||!boolean(L"Modules.MediaTabLyrics",UiChecked(root,kUiMediaTabLyrics))||!string(L"Modules.LyricsFontFamily",family)||!number(L"Modules.LyricsFontSizePt",UiNumber(root,kUiLyricsFontSize,13,6,72))||!string(L"Modules.CollapsedLyricsStyle",UiComboValue(root,kUiCollapsedLyricsStyle,L"roller"))||!string(L"Modules.LyricsLongLineMode",UiComboValue(root,kUiLyricsLongMode,L"scroll")))return false;}
    if(cat[7].dirty){std::vector<std::wstring> blocked;const auto* array=current.Get("Modules.NotificationBlockedApps");if(array&&array->type==SharedJson::Json::Type::Array)for(const auto& value:array->arr)if(value.type==SharedJson::Json::Type::String)blocked.push_back(SharedJson::FromUtf8(value.str));
        for(const auto& app:g_settingsUi.apps){blocked.erase(std::remove_if(blocked.begin(),blocked.end(),[&](const auto& value){return EqualsNoCase(value,app.name);}),blocked.end());if(!app.allowed)blocked.push_back(app.name);}if(!boolean(L"Modules.NotificationBanners",UiChecked(root,kUiBanners))||!ReplaceOrAddJsonValue(json,"Modules.NotificationBlockedApps",UiJsonStringArray(blocked)))return false;}
    // A card move must not change the hold duration/type or reset a runtime override.
    if(g_settingsUi.modeDirty && !boolean(L"Behavior.ExpandOnHover",UiComboValue(root,kUiExpandMode,L"hover")==L"hover"))return false;
    if(g_settingsUi.holdDirty && !ReplaceOrAddJsonValue(json,"Behavior.ExpandHoldSeconds",std::to_string(UiNumber(root,kUiHold,3,0,30))))return false;
    if(g_settingsUi.idleDirty && !number(L"Behavior.AutoHideIdleSeconds",UiNumber(root,kUiIdleHide,0,0,3600)))return false;
    if(g_settingsUi.orderDirty && !string(L"Modules.ExpandedTabOrder",UiTabOrder(root)))return false;
    if(cat[9].dirty){std::vector<std::wstring> order;for(int i=0;i<UiSend(root,kUiMediaSourceList,LB_GETCOUNT);++i){const auto data=UiSend(root,kUiMediaSourceList,LB_GETITEMDATA,i);if(data>=0&&data<static_cast<LRESULT>(g_settingsUi.mediaSources.size()))order.push_back(g_settingsUi.mediaSources[data].aumid);}if(!ReplaceOrAddJsonValue(json,"Modules.MainPillMediaSourceOrder",UiJsonStringArray(order)))return false;}
    if(cat[10].dirty){
        const auto selected=UiComboValue(root,kUiPillZMode,L"auto");
        if(!string(L"Behavior.PillZOrderMode",selected)||
           !string(L"Behavior.OverlapHideMode",UiComboValue(root,kUiOverlapHideMode,L"all"))||
           !number(L"Themes.PillTransparency",UiNumber(root,kUiPillTransparency,0,0,100))||
           !boolean(L"Behavior.AlwaysOnTop",selected==L"topmost")||
           !boolean(L"Behavior.InteractionLock",UiChecked(root,kUiInteractionLock))||
           !number(L"Behavior.InteractionUnlockDelayMs",UiNumber(root,kUiInteractionUnlockDelay,1000,250,5000))||
           !boolean(L"Themes.FollowRustyFilesLook",UiChecked(root,kUiFollowRustyFilesLook)))return false;
    }
    if(!SharedJson::ParseJson(json,&current)||!PortWriteAtomic(g_portSettingsPath,json))return false;
    if(cat[6].dirty){Wh_SetIntValue(L"CollapsedLyrics",UiChecked(root,kUiCollapsedLyrics)?1:0);Wh_SetIntValue(L"MediaTabLyricsOverride",-1);}
    if(g_settingsUi.modeDirty)Wh_SetIntValue(L"ExpandOnHoverOverride",-1);
    if(cat[0].dirty && UiChecked(root,kUiStartup)!=g_settingsUi.startupInitial){
        if(!DesktopIntegration::SetStartup(UiChecked(root,kUiStartup))){UiStatus(root,L"开机启动设置失败：未覆盖其他安装或测试环境。请检查权限。 ");return false;}
        g_settingsUi.startupInitial=UiChecked(root,kUiStartup);
    }
    if(cat[10].dirty){Wh_SetIntValue(L"PillTransparencyOverride",-1);Wh_SetIntValue(L"PillOpacityOverride",-1);}
    g_settingsUi.modeDirty=g_settingsUi.holdDirty=g_settingsUi.orderDirty=g_settingsUi.idleDirty=false;
    {std::lock_guard lock(g_portSettingsMutex);g_portSettingsJson=std::move(current);}HWND island=FindWindowW(kWindowClass,L"Win Island");if(island)PostMessageW(island,WM_APP_RELOAD_PORT_SETTINGS,0,0);
    for(auto& category:g_settingsUi.categories){category.dirty=false;InvalidateRect(category.header,nullptr,FALSE);}UiStatus(root,L"已保存，并发送即时应用请求。");return true;
}
struct UiSyncRequest{HWND hwnd;};
DWORD WINAPI UiSyncThreadProc(void* value){std::unique_ptr<UiSyncRequest> request(static_cast<UiSyncRequest*>(value));SYSTEMTIME date{};GetLocalTime(&date);int result=SyncHolidayCalendars(date.wYear);g_holidaySyncBusy=false;
    if(IsWindow(request->hwnd))PostMessageW(request->hwnd,kUiSyncDone,result,0);if(result){HWND island=FindWindowW(kWindowClass,L"Win Island");if(island)PostMessageW(island,WM_APP_RELOAD_PORT_SETTINGS,0,0);}return 0;}
LRESULT CALLBACK UiViewportProc(HWND hwnd,UINT msg,WPARAM wp,LPARAM lp){HWND root=GetParent(hwnd);
    if(msg==WM_COMMAND||msg==WM_DRAWITEM||msg==WM_MEASUREITEM||msg==WM_CTLCOLORSTATIC||msg==WM_CTLCOLOREDIT||msg==WM_CTLCOLORLISTBOX||msg==WM_CTLCOLORBTN||msg==WM_VSCROLL||msg==WM_MOUSEWHEEL)return SendMessageW(root,msg,wp,lp);
    if(msg==WM_ERASEBKGND)return 1;
    if(msg==WM_PAINT){UiPaintRows(hwnd);return 0;}
    return DefWindowProcW(hwnd,msg,wp,lp);
}
LRESULT CALLBACK SettingsUiProc(HWND root,UINT msg,WPARAM wp,LPARAM lp){
    switch(msg){
    case WM_CREATE:{
        using namespace SettingsPalette;
        auto& s=g_settingsUi;s.hwnd=root;s.model=UiReadModel();s.english=UiUsesEnglish(s.model.language);
        SetWindowTextW(root,UiTr(L"Win Island 设置"));
        s.background=CreateSolidBrush(base);s.panel=CreateSolidBrush(card);s.input=CreateSolidBrush(button);
        auto font=[](int size,int weight,PCWSTR family=L"Segoe UI"){return CreateFontW(-size,0,0,0,weight,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,family);};
        s.font=font(15,FW_NORMAL);s.smallFont=font(13,FW_NORMAL);s.headerFont=font(20,FW_SEMIBOLD);
        s.titleFont=font(27,FW_SEMIBOLD);s.iconFont=font(15,FW_NORMAL,L"Segoe MDL2 Assets");s.theme=LoadLibraryW(L"uxtheme.dll");
        const DWORD darkMode=1;DwmSetWindowAttribute(root,20,&darkMode,sizeof(darkMode));
        for(size_t n=0;n<s.categories.size();++n)s.categories[n].header=CreateWindowExW(0,L"BUTTON",UiTr(s.categories[n].title),WS_CHILD|WS_VISIBLE|BS_OWNERDRAW|WS_TABSTOP,0,0,1,1,root,reinterpret_cast<HMENU>(kUiSectionBase+n),GetModuleHandleW(nullptr),nullptr);
        s.viewport=CreateWindowExW(WS_EX_CONTROLPARENT,L"DynamicIsland.Settings.Viewport",L"",WS_CHILD|WS_VISIBLE|WS_CLIPCHILDREN|WS_VSCROLL,0,88,720,550,root,reinterpret_cast<HMENU>(90),GetModuleHandleW(nullptr),nullptr);
        using ThemeFn=HRESULT(WINAPI*)(HWND,LPCWSTR,LPCWSTR);auto theme=reinterpret_cast<ThemeFn>(s.theme?GetProcAddress(s.theme,"SetWindowTheme"):nullptr);
        if(theme)theme(s.viewport,L"DarkMode_Explorer",nullptr);
        UiControl(root,kUiStatus,L"STATIC",L"",SS_LEFT|SS_CENTERIMAGE,0,0,1,1);
        UiControl(root,kUiSave,L"BUTTON",L"保存并应用",WS_TABSTOP,0,0,1,1);
        UiControl(root,kUiAdvanced,L"BUTTON",L"高级 JSON",WS_TABSTOP,0,0,1,1);
        UiControl(root,kUiCancel,L"BUTTON",L"关闭",WS_TABSTOP,0,0,1,1);
        for(const auto& item:s.items)ShowWindow(item.hwnd,SW_SHOW);
        UiVisit(root,0);SetTimer(root,9,10000,nullptr);return 0;}
    case WM_GETMINMAXINFO:{auto* info=reinterpret_cast<MINMAXINFO*>(lp);info->ptMinTrackSize={824,504};return 0;}
    case WM_ERASEBKGND:return 1;
    case WM_PAINT:{
        using namespace SettingsPalette;
        auto& s=g_settingsUi;PAINTSTRUCT ps{};HDC dc=BeginPaint(root,&ps);RECT r{};GetClientRect(root,&r);
        FillRect(dc,&ps.rcPaint,s.background);
        UiInk(dc,{22,8,kUiRail,52},UiTr(L"设置"),s.headerFont,ink);
        const auto& c=s.categories[s.page];
        UiInk(dc,{kUiRail+24,9,r.right-24,53},UiTr(c.title),s.titleFont,ink);
        UiInk(dc,{kUiRail+26,51,r.right-24,75},UiTr(c.description),s.smallFont,quiet);
        EndPaint(root,&ps);return 0;}
    case WM_CTLCOLORSTATIC:case WM_CTLCOLOREDIT:case WM_CTLCOLORLISTBOX:case WM_CTLCOLORBTN:{
        using namespace SettingsPalette;auto& s=g_settingsUi;HDC dc=reinterpret_cast<HDC>(wp);HWND h=reinterpret_cast<HWND>(lp);
        const bool note=msg==WM_CTLCOLORSTATIC&&!(GetWindowLongPtrW(h,GWL_STYLE)&SS_CENTERIMAGE)||GetDlgCtrlID(h)==kUiStatus;
        const bool input=msg==WM_CTLCOLOREDIT||msg==WM_CTLCOLORLISTBOX;
        SetTextColor(dc,note?quiet:ink);SetBkColor(dc,note?base:input?button:card);
        return reinterpret_cast<LRESULT>(note?s.background:input?s.input:s.panel);}
    case kUiRevealFocus:{
        auto& s=g_settingsUi;const auto child=reinterpret_cast<HWND>(lp);
        if(child!=GetFocus()||!IsChild(s.viewport,child))return 0;
        RECT c{},v{};GetWindowRect(child,&c);GetWindowRect(s.viewport,&v);
        const int delta=c.top<v.top?c.top-v.top-12:c.bottom>v.bottom?c.bottom-v.bottom+12:0;
        if(delta){s.scrollY+=delta;UiLayout(root);}return 0;}
    case WM_MEASUREITEM:{auto* m=reinterpret_cast<MEASUREITEMSTRUCT*>(lp);if(m&&m->CtlID==kUiAppList){m->itemHeight=32;return TRUE;}break;}
    case WM_DRAWITEM:{auto* draw=reinterpret_cast<DRAWITEMSTRUCT*>(lp);if(!draw)break;const int id=draw->CtlID;HDC dc=draw->hDC;SetBkMode(dc,TRANSPARENT);
        if(draw->CtlType==ODT_BUTTON){UiDrawAction(*draw);return TRUE;}
        if(id>=kUiLyricsPlayedColor+1000&&id<=kUiLyricsNextColor+1000){const auto color=PortColorFromHex(UiText(root,id-1000),D2D1::ColorF(0xFFFFFF));
            const auto fill=CreateSolidBrush(RGB(int(color.r*255),int(color.g*255),int(color.b*255)));auto old=SelectObject(dc,fill),pen=SelectObject(dc,GetStockObject(NULL_PEN));
            RoundRect(dc,draw->rcItem.left+2,draw->rcItem.top+2,draw->rcItem.right-2,draw->rcItem.bottom-2,6,6);SelectObject(dc,old);SelectObject(dc,pen);DeleteObject(fill);return TRUE;}
        if(id==kUiAppList){
            FillRect(dc,&draw->rcItem,g_settingsUi.panel);RECT r=draw->rcItem;r.left+=10;
            if(draw->itemID<g_settingsUi.apps.size()){
                const auto& app=g_settingsUi.apps[draw->itemID];
                const auto text=UiTr(app.allowed?L"允许  ·  ":L"屏蔽  ·  ")+app.name;
                UiInk(dc,r,text.c_str(),g_settingsUi.font,app.allowed?RGB(121,200,151):RGB(234,149,146));
            }else if(g_settingsUi.apps.empty())UiInk(dc,r,UiTr(L"尚未发现通知来源；新来源默认允许。"),g_settingsUi.font,SettingsPalette::quiet);
            if(draw->itemState&ODS_FOCUS)DrawFocusRect(dc,&r);return TRUE;}break;}
    case WM_SIZE:UiLayout(root);return 0;
    case WM_VSCROLL:case WM_MOUSEWHEEL:{SCROLLINFO info{sizeof(info),SIF_ALL};GetScrollInfo(g_settingsUi.viewport,SB_VERT,&info);int next=info.nPos;
        if(msg==WM_MOUSEWHEEL)next-=GET_WHEEL_DELTA_WPARAM(wp)/WHEEL_DELTA*56;else switch(LOWORD(wp)){case SB_LINEUP:next-=36;break;case SB_LINEDOWN:next+=36;break;case SB_PAGEUP:next-=info.nPage;break;case SB_PAGEDOWN:next+=info.nPage;break;case SB_THUMBTRACK:next=info.nTrackPos;break;default:return 0;}
        g_settingsUi.scrollY=ClampInt(next,0,std::max(0,info.nMax-static_cast<int>(info.nPage)+1));UiLayout(root);return 0;}
    case WM_TIMER:if(wp==9){if(g_settingsUi.page==7)UiRefreshApps(root);return 0;}if(wp==8){KillTimer(root,8);EnableWindow(UiItemWindow(root,kUiSpectrumRefresh),TRUE);UiSet(root,kUiSpectrumStatus,UiTr(L"读取超时；灵动岛可能未运行或正在处理其他操作。"));return 0;}break;
    case WM_APP+322:{KillTimer(root,8);EnableWindow(UiItemWindow(root,kUiSpectrumRefresh),TRUE);SharedJson::Json data;
        if(PortReadJson(g_portStoragePath+L"\\spectrum-diagnostics.json",&data)) {
            const auto* signal=data.Get("fresh_signal"),*count=data.Get("rendered_spectrum_frames"),*revision=data.Get("audio_revision");
            const std::wstring status=std::wstring(UiTr(L"真实音频："))+(signal&&signal->b?UiTr(L"有信号"):UiTr(L"当前静音 / 未取得信号"))+UiTr(L"；采样更新 ")+std::to_wstring(revision?static_cast<uint64_t>(revision->num):0)+UiTr(L"；频谱绘制 ")+std::to_wstring(count?static_cast<uint64_t>(count->num):0);
            UiSet(root,kUiSpectrumStatus,status);
        }return 0;}
    case kUiSyncDone:{if(g_settingsUi.syncThread){CloseHandle(g_settingsUi.syncThread);g_settingsUi.syncThread=nullptr;}EnableWindow(UiItemWindow(root,kUiHolidaySync),TRUE);UiSet(root,kUiHolidayStatus,wp?UiTr(L"已更新可获取的年度数据；尚未公布的年份保留本地计算。"):UiTr(L"网络同步失败或数据尚未发布；本地数据未覆盖。"));return 0;}
    case WM_COMMAND:{const int id=LOWORD(wp),code=HIWORD(wp);
        if(id>=kUiSectionBase&&id<kUiSectionBase+11){UiVisit(root,id-kUiSectionBase);return 0;}
        if(g_settingsUi.updating)return 0;
        if(id==kUiSave){if(!SaveSettingsUi(root))UiStatus(root,L"保存未完成：请检查输入或设置文件权限。原配置未替换。");return 0;}if(id==kUiCancel){DestroyWindow(root);return 0;}
        if(id==kUiAdvanced){const auto args=L"\""+g_portSettingsPath+L"\"";ShellExecuteW(root,L"open",L"notepad.exe",args.c_str(),nullptr,SW_SHOWNORMAL);return 0;}
        if(id==kUiColumnSelect&&code==CBN_SELCHANGE){UiReadColumn(root);g_settingsUi.column=ClampInt(static_cast<int>(UiSend(root,id,CB_GETCURSEL)),0,7);UiShowColumn(root);return 0;}
        if(id==kUiTimeRowSelect&&code==CBN_SELCHANGE){UiReadTimeRow(root);g_settingsUi.row=ClampInt(static_cast<int>(UiSend(root,id,CB_GETCURSEL)),0,3);UiShowTimeRow(root);UiLayout(root);return 0;}
        if(id==kUiAppRefresh){UiRefreshApps(root);return 0;}if(id==kUiMediaSourceRefresh){UiRefreshMediaSources(root);return 0;}
        if(id==kUiSpectrumRefresh){HWND island=FindWindowW(kWindowClass,L"Win Island");if(!island){UiSet(root,kUiSpectrumStatus,UiTr(L"灵动岛未运行。"));return 0;}
            EnableWindow(UiItemWindow(root,id),FALSE);UiSet(root,kUiSpectrumStatus,UiTr(L"正在异步读取… 不会控制播放器。"));SetTimer(root,8,5000,nullptr);
            PostMessageW(island,WM_APP_SPECTRUM_DIAGNOSTICS,GetTickCount64(),reinterpret_cast<LPARAM>(root));return 0;}
        if(id==kUiCatalogEnable||id==kUiCatalogDisable){UiChangeCatalog(root,id==kUiCatalogEnable);return 0;}
        if(id==kUiHolidaySync){if(g_holidaySyncBusy.exchange(true))return 0;auto* request=new UiSyncRequest{root};g_settingsUi.syncThread=CreateThread(nullptr,0,UiSyncThreadProc,request,0,nullptr);if(!g_settingsUi.syncThread){delete request;g_holidaySyncBusy=false;return 0;}EnableWindow(UiItemWindow(root,id),FALSE);UiSet(root,kUiHolidayStatus,UiTr(L"正在后台同步当前 / 下一年度… 你可以继续操作其他分类。"));return 0;}
        if(id==kUiPillZMode&&code==CBN_SELCHANGE)EnableWindow(UiItemWindow(root,kUiOverlapHideMode),UiComboValue(root,kUiPillZMode)==L"hide-overlap");
        if(id==kUiIdleHide&&code==EN_CHANGE)g_settingsUi.idleDirty=true;
        if(id==kUiExpandMode&&code==CBN_SELCHANGE)g_settingsUi.modeDirty=true;
        if(id==kUiHold&&code==EN_CHANGE)g_settingsUi.holdDirty=true;
        if(id==kUiTabUp||id==kUiTabDown){
            const auto before=UiTabOrder(root);UiMoveList(root,kUiTabOrder,id==kUiTabUp?-1:1);
            if(before!=UiTabOrder(root)){
                g_settingsUi.orderDirty=g_settingsUi.categories[8].dirty=true;
                UiStatus(root,L"有未保存的更改");InvalidateRect(g_settingsUi.categories[8].header,nullptr,FALSE);
            }
            return 0;}
        if(id==kUiMediaSourceUp||id==kUiMediaSourceDown){UiMoveList(root,kUiMediaSourceList,id==kUiMediaSourceUp?-1:1);g_settingsUi.categories[9].dirty=true;return 0;}
        if(id==kUiAppList&&code==LBN_DBLCLK){int n=static_cast<int>(UiSend(root,id,LB_GETCURSEL));if(n>=0&&n<static_cast<int>(g_settingsUi.apps.size())){g_settingsUi.apps[n].allowed=!g_settingsUi.apps[n].allowed;g_settingsUi.categories[7].dirty=true;InvalidateRect(UiItemWindow(root,id),nullptr,FALSE);}return 0;}
        if(id==kUiAppList||id==kUiTabOrder||id==kUiMediaSourceList)return 0;
        if(id==kUiLanguage&&code==CBN_SELCHANGE)UiRelabel(root,UiUsesEnglish(UiComboValue(root,id)));
        for(const auto& item:g_settingsUi.items)if(item.id==id&&item.category>=0&&(code==EN_CHANGE||code==BN_CLICKED||code==CBN_SELCHANGE)){auto& category=g_settingsUi.categories[item.category];if(!category.dirty){category.dirty=true;UiStatus(root,L"有未保存的更改");InvalidateRect(category.header,nullptr,FALSE);}break;}
        if(id>=kUiLyricsPlayedColor&&id<=kUiLyricsNextColor&&code==EN_CHANGE){InvalidateRect(UiItemWindow(root,id+1000),nullptr,FALSE);return 0;}
        if(id==kUiPillUnifiedStyle){const bool enabled=UiChecked(root,id);g_settingsUi.model.mainPillUnifiedStyle=enabled;if(enabled){g_settingsUi.model.mainPillUnifiedTextStyle=g_settingsUi.model.mainPillColumns[g_settingsUi.column].style;for(auto& column:g_settingsUi.model.mainPillColumns)column.style=g_settingsUi.model.mainPillUnifiedTextStyle;UiShowColumn(root);}return 0;}
        if(id==kUiColumnFont||id==kUiColumnSize||id==kUiColumnGap){UiReadColumn(root,id);return 0;}
        if(id>=kUiColumnContentBase&&id<kUiColumnContentBase+6){UiReadColumn(root);return 0;}
        if(id==kUiTimeInfoCount||id>=kUiTimeInfoBase&&id<kUiTimeInfoBase+4){UiReadTimeRow(root);UiLayout(root);return 0;}
        return 0;}
    case WM_CLOSE:DestroyWindow(root);return 0;
    case WM_DESTROY:{auto& s=g_settingsUi;s.closing=true;if(s.syncThread)CloseHandle(s.syncThread);if(s.font)DeleteObject(s.font);if(s.titleFont)DeleteObject(s.titleFont);if(s.headerFont)DeleteObject(s.headerFont);if(s.background)DeleteObject(s.background);if(s.panel)DeleteObject(s.panel);if(s.input)DeleteObject(s.input);if(s.iconFont)DeleteObject(s.iconFont);if(s.smallFont)DeleteObject(s.smallFont);if(s.theme)FreeLibrary(s.theme);PostQuitMessage(0);return 0;}
    }
    return DefWindowProcW(root,msg,wp,lp);
}
int RunSettingsUi(HINSTANCE instance){WNDCLASSEXW viewport{sizeof(viewport)};viewport.lpfnWndProc=UiViewportProc;viewport.hInstance=instance;viewport.hCursor=LoadCursorW(nullptr,IDC_ARROW);viewport.lpszClassName=L"DynamicIsland.Settings.Viewport";RegisterClassExW(&viewport);
    WNDCLASSEXW window{sizeof(window)};window.lpfnWndProc=SettingsUiProc;window.hInstance=instance;window.hCursor=LoadCursorW(nullptr,IDC_ARROW);window.hIcon=LoadIconW(instance,MAKEINTRESOURCEW(1));window.hIconSm=window.hIcon;window.lpszClassName=L"WinIsland.Settings";RegisterClassExW(&window);
    RECT work{};SystemParametersInfoW(SPI_GETWORKAREA,0,&work,0);RECT size{0,0,ClampInt(work.right-work.left-80,810,942),ClampInt(work.bottom-work.top-100,470,718)};const DWORD style=WS_OVERLAPPEDWINDOW|WS_CLIPCHILDREN;AdjustWindowRectEx(&size,style,FALSE,WS_EX_DLGMODALFRAME);
    HWND hwnd=CreateWindowExW(WS_EX_DLGMODALFRAME,window.lpszClassName,L"Win Island 设置",style,CW_USEDEFAULT,CW_USEDEFAULT,size.right-size.left,size.bottom-size.top,nullptr,nullptr,instance,nullptr);if(!hwnd)return 10;
    ShowWindow(hwnd,SW_SHOWNORMAL);MSG msg{};while(GetMessageW(&msg,nullptr,0,0)>0){if(!IsDialogMessageW(hwnd,&msg)){TranslateMessage(&msg);DispatchMessageW(&msg);}}return 0;
}
