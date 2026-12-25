// Independent main-pill configuration, calendar and lyric-text helpers.
// Render-time helpers are pure: no disk/network access while drawing.
std::vector<std::wstring> PillTokens(std::wstring_view raw) {
    std::vector<std::wstring> result;
    for (size_t first=0;first<raw.size() && result.size()<16;) {
        const size_t end=raw.find(L',',first);
        std::wstring token(raw.substr(first,end==std::wstring_view::npos?raw.size()-first:end-first));
        const size_t a=token.find_first_not_of(L" \t\r\n"),b=token.find_last_not_of(L" \t\r\n");
        if(a!=std::wstring::npos)result.push_back(token.substr(a,b-a+1));
        if(end==std::wstring_view::npos)break;
        first=end+1;
    }
    return result;
}
std::wstring PillJoin(const std::vector<std::wstring>& values,PCWSTR separator=L",",size_t limit=16) {
    std::wstring result;
    for(size_t i=0;i<std::min(values.size(),limit);++i)if(!values[i].empty()) {
        if(!result.empty())result+=separator;
        result+=values[i];
    }
    return result;
}
int PillDayNumber(const SYSTEMTIME& date) {
    SYSTEMTIME day=date;day.wHour=day.wMinute=day.wSecond=day.wMilliseconds=0;
    FILETIME ft{};if(!SystemTimeToFileTime(&day,&ft))return -1;
    return static_cast<int>(((uint64_t(ft.dwHighDateTime)<<32)|ft.dwLowDateTime)/864000000000ULL);
}
SYSTEMTIME PillDateFromDay(int day) {
    const uint64_t ticks=static_cast<uint64_t>(std::max(0,day))*864000000000ULL;
    FILETIME ft{static_cast<DWORD>(ticks),static_cast<DWORD>(ticks>>32)};
    SYSTEMTIME date{};FileTimeToSystemTime(&ft,&date);return date;
}
int PillDateDay(int year,int month,int day) {
    if(year<1901||year>2100||month<1||month>12||day<1||day>31)return -1;
    SYSTEMTIME date{};date.wYear=static_cast<WORD>(year);date.wMonth=static_cast<WORD>(month);date.wDay=static_cast<WORD>(day);
    const int number=PillDayNumber(date);if(number<0)return -1;
    const auto checked=PillDateFromDay(number);
    return checked.wYear==year&&checked.wMonth==month&&checked.wDay==day?number:-1;
}
std::wstring PillLunarIso(const ChineseLunarDate& lunar) {
    if(!lunar.valid)return {};
    static constexpr wchar_t stems[]=L"甲乙丙丁戊己庚辛壬癸";
    static constexpr wchar_t branches[]=L"子丑寅卯辰巳午未申酉戌亥";
    const int index=(lunar.year-4)%60;
    wchar_t text[64]{};
    swprintf_s(text,L"%c%c-%02d-%02d",stems[(index+60)%10],branches[(index+60)%12],lunar.month,lunar.day);
    return std::wstring(text)+(lunar.leapMonth?L"（闰月）":L"");
}
std::wstring MainPillFieldText(std::wstring_view token,const SYSTEMTIME& date,const Settings& settings) {
    const bool chinese=g_uiLanguage.load(std::memory_order_relaxed)==static_cast<int>(UiLanguage::ChineseSimplified);
    if(token==L"time")return FormatIslandTime(date,settings.mainPillTimeFormat==L"locale",
        settings.mainPillTimeFormat!=L"12"&&settings.mainPillTimeFormat!=L"en-long",true,
        settings.mainPillTimeFormat==L"en-long"?L"en-US":LOCALE_NAME_USER_DEFAULT);
    if(token==L"date") {
        PCWSTR pattern=settings.mainPillDateFormat==L"en-long"?L"MMMM d, yyyy":settings.mainPillDateFormat==L"iso"?L"yyyy-MM-dd":
            settings.mainPillDateFormat==L"us"?L"MM/dd/yyyy":settings.mainPillDateFormat==L"uk"?L"dd/MM/yyyy":
            chinese?L"yyyy年MM月dd日":L"yyyy/MM/dd";
        return FormatIslandDate(date,pattern,pattern,settings.mainPillDateFormat==L"en-long"?L"en-US":LOCALE_NAME_USER_DEFAULT);
    }
    if(token==L"weekday") {
        const bool shortName=settings.mainPillWeekdayFormat==L"short"||settings.mainPillWeekdayFormat==L"en-short";
        const bool english=settings.mainPillWeekdayFormat==L"en-long"||settings.mainPillWeekdayFormat==L"en-short";
        return FormatIslandDate(date,shortName?L"ddd":L"dddd",shortName?L"ddd":L"dddd",english?L"en-US":LOCALE_NAME_USER_DEFAULT);
    }
    const auto lunar=ChineseLunarFor(date);
    if(token==L"lunar")return PillLunarIso(lunar);
    if(token==L"holiday")return MainPillHoliday(date);
    if(token==L"lunar-holiday")return MainPillLunarHolidays(lunar);
    if(token==L"legal-holiday")return MainPillLegalHoliday(date,lunar);
    return {};
}
std::vector<std::wstring> MainPillConfiguredTimeRows(const Settings& settings,const SYSTEMTIME& date) {
    std::vector<std::wstring> result;
    for(int row=0;row<ClampInt(settings.mainPillTimeRowCount,1,4);++row) {
        std::vector<std::wstring> values;
        for(const auto& token:PillTokens(settings.mainPillTimeRows[row])) {
            if(values.size()>=4)break;
            const auto value=MainPillFieldText(token,date,settings);if(!value.empty())values.push_back(value);
        }
        const auto text=PillJoin(values,L" · ",4);if(!text.empty())result.push_back(text);
    }
    return result;
}
float LyricMarqueeOffset(double now,double start,float width,float available) {
    if(width<=available||start<0)return 0.0f;
    return std::fmod(static_cast<float>(std::max(0.0,now-start-0.6))*32.0f,width+40.0f);
}
std::wstring NormalizeLyricText(std::wstring_view input,bool trimTail=true) {
    std::wstring text;
    for(size_t i=0;i<input.size();++i) {
        wchar_t ch=input[i];
        if(ch==0xfeff||ch==0x200b||ch==0x2060)continue;
        if(ch==L'&') {
            const size_t end=input.find(L';',i+1);
            if(end!=std::wstring_view::npos&&end-i<12) {
                const auto entity=input.substr(i,end-i+1);
                if(entity==L"&nbsp;"||entity==L"&#160;"||entity==L"&#32;")ch=L' ';
                else if(entity==L"&amp;")ch=L'&';
                else if(entity==L"&lt;")ch=L'<';
                else if(entity==L"&gt;")ch=L'>';
                else if(entity==L"&quot;")ch=L'"';
                else if(entity==L"&apos;")ch=L'\'';
                else {text.push_back(ch);continue;}
                i=end;
            }
        }
        if(ch<0x20||ch==0x7f||ch==0xa0||(ch>=0x2000&&ch<=0x200a)||ch==0x202f||ch==0x3000)ch=L' ';
        text.push_back(ch);
    }
    if(trimTail)while(!text.empty()&&text.back()==L' ')text.pop_back();
    return text;
}

#include "holiday-official-calendars.inc"
bool ReadHolidayCalendarJson(const SharedJson::Json& root,std::vector<HolidayEvent>* events) {
    if(!events)return false;
    const auto* year=root.Get("year"),*days=root.Get("days");
    if(!year||year->type!=SharedJson::Json::Type::Number||!days||days->type!=SharedJson::Json::Type::Array||days->arr.size()>1000)return false;
    std::vector<HolidayEvent> parsed;
    for(const auto& item:days->arr) {
        const auto* name=item.Get("name"),*date=item.Get("date"),*off=item.Get("isOffDay");
        if(!name||name->type!=SharedJson::Json::Type::String||name->str.size()>256||!date||date->type!=SharedJson::Json::Type::String||
           !off||off->type!=SharedJson::Json::Type::Bool||!off->b)continue;
        int y=0,m=0,d=0;if(sscanf(date->str.c_str(),"%d-%d-%d",&y,&m,&d)!=3||y!=static_cast<int>(year->num))continue;
        const int number=PillDateDay(y,m,d);if(number<0)continue;
        parsed.push_back({number,number,SharedJson::FromUtf8(name->str),HolidayKind::Official});
    }
    std::sort(parsed.begin(),parsed.end(),[](const auto& a,const auto& b){return a.firstDay<b.firstDay;});
    for(const auto& item:parsed) {
        auto found=std::find_if(events->begin(),events->end(),[&](const auto& current){return current.name==item.name&&current.lastDay+1==item.firstDay&&current.kind==item.kind;});
        if(found!=events->end())found->lastDay=item.lastDay;else events->push_back(item);
    }
    return !parsed.empty();
}
void AddCustomHolidayEvents(const std::wstring& raw,int year,std::vector<HolidayEvent>& events) {
    size_t first=0;int count=0;
    while(first<raw.size()&&++count<=64) {
        const size_t end=raw.find(L'\n',first);const auto line=raw.substr(first,end==std::wstring::npos?raw.size()-first:end-first);
        first=end==std::wstring::npos?raw.size():end+1;
        const auto bar=line.find(L'|');if(bar==std::wstring::npos)continue;
        std::wstring name=line.substr(0,bar),value=line.substr(bar+1);if(name.empty()||name.size()>80)continue;
        const bool annual=value.find(L"annual")!=std::wstring::npos;
        const bool lunar=value.rfind(L"lunar:",0)==0;
        int y=0,m=0,d=0;
        if(lunar) {
            if(swscanf_s(value.c_str()+6,L"%d-%d",&m,&d)!=2)continue;
            const int a=PillDateDay(year,1,1),b=PillDateDay(year,12,31);
            for(int day=a;day<=b;++day){const auto date=ChineseLunarFor(PillDateFromDay(day));if(date.valid&&!date.leapMonth&&date.month==m&&date.day==d){events.push_back({day,day,name,HolidayKind::CustomLunar});break;}}
        } else {
            if(swscanf_s(value.c_str(),L"%d-%d-%d",&y,&m,&d)==3) {if(annual)y=year;else if(y!=year)continue;}
            else if(swscanf_s(value.c_str(),L"%d-%d",&m,&d)==2)y=year;else continue;
            const int day=PillDateDay(y,m,d);if(day>=0)events.push_back({day,day,name,HolidayKind::Custom});
        }
    }
}
void BuildHolidayEvents(Settings& settings, int centerYear = 0) {
    settings.holidayEvents.clear();
    if (!centerYear) { SYSTEMTIME today{}; GetLocalTime(&today); centerYear = today.wYear; }
    settings.holidayYear = centerYear;
    for(int year=std::max(1901,centerYear-1);year<=std::min(2100,centerYear+1);++year) {
        std::vector<HolidayEvent> official;SharedJson::Json json;
        const std::wstring file=g_portStoragePath+L"\\holiday-calendar-"+std::to_wstring(year)+L".json";
        if (PortReadJson(file,&json) && json.Num("year") == year) ReadHolidayCalendarJson(json,&official);
        if (official.empty()) {
            if(year==2026 && SharedJson::ParseJson(kBundledHolidayCalendar2026,&json))ReadHolidayCalendarJson(json,&official);
            if(year==2027 && SharedJson::ParseJson(kBundledHolidayCalendar2027,&json))ReadHolidayCalendarJson(json,&official);
        }
        auto add=[&](int day,int duration,std::wstring name,bool regional=false) {
            if(day<0)return;
            if(std::any_of(official.begin(),official.end(),[&](const auto& item){return item.name==name&&day>=item.firstDay-1&&day<=item.lastDay+1;}))return;
            settings.holidayEvents.push_back({day,day+duration-1,std::move(name),regional ? HolidayKind::Regional : HolidayKind::Rule});
        };
        add(PillDateDay(year,1,1),1,L"元旦");add(PillDateDay(year,5,1),2,L"劳动节");add(PillDateDay(year,10,1),3,L"国庆节");
        const int first=PillDateDay(year,1,1),last=PillDateDay(year,12,31);
        for(int day=first;day<=last;++day) {
            const auto date=PillDateFromDay(day);const auto lunar=ChineseLunarFor(date);
            if(IsQingmingDate(date))add(day,1,L"清明节");
            if(!lunar.valid||lunar.leapMonth)continue;
            if(lunar.month==1&&lunar.day==1)add(day-1,4,L"春节");
            if(lunar.month==1&&lunar.day==15)add(day,1,L"元宵节");
            if(lunar.month==5&&lunar.day==5)add(day,1,L"端午节");
            if(lunar.month==7&&lunar.day==7)add(day,1,L"七夕");
            if(lunar.month==8&&lunar.day==15)add(day,1,L"中秋节");
            if(lunar.month==9&&lunar.day==9)add(day,1,L"重阳节");
            if(lunar.month==12&&lunar.day==8)add(day,1,L"腊八节");
            if(settings.holidayIncludeRegional&&lunar.month==3&&lunar.day==3)add(day,1,L"壮族三月三",true);
            if(settings.holidayIncludeRegional&&lunar.month==6&&lunar.day==24)add(day,1,L"彝族火把节",true);
        }
        settings.holidayEvents.insert(settings.holidayEvents.end(),official.begin(),official.end());
        AddCustomHolidayEvents(settings.holidayCustomDates,year,settings.holidayEvents);
    }
    std::stable_sort(settings.holidayEvents.begin(),settings.holidayEvents.end(),[](const auto& a,const auto& b){return a.firstDay<b.firstDay;});
}
struct HolidaySelection {
    const HolidayEvent *previous = nullptr, *current = nullptr, *next = nullptr;
    const HolidayEvent* focus() const { return current ? current : next; }
};

// The events are sorted by start date. For overlapping dates the latest start
// wins, and the previous event is selected by its end, not its start.
HolidaySelection SelectHolidays(const Settings& settings, int today) {
    HolidaySelection out;
    for (const auto& event : settings.holidayEvents) {
        if (event.lastDay < today) {
            if (!out.previous || event.lastDay > out.previous->lastDay) out.previous = &event;
        } else if (event.firstDay <= today) {
            if (!out.current || event.firstDay > out.current->firstDay) out.current = &event;
        } else { out.next = &event; break; }
    }
    return out;
}

std::wstring HolidayDistance(const HolidayEvent& event, int today, bool chinese) {
    const bool past = event.lastDay < today, future = event.firstDay > today;
    const int count = past ? today - event.lastDay : future ? event.firstDay - today : event.lastDay - today + 1;
    const std::wstring days = std::to_wstring(count);
    if (chinese) return (past ? L"已过 " : future ? L"还有 " : L"还剩 ") + days + L" 天";
    return days + (count == 1 ? L" day" : L" days") + (past ? L" ago" : future ? L" to go" : L" left");
}

std::vector<std::wstring> HolidayCountdownRows(const Settings& settings,int today) {
    std::vector<std::wstring> rows;
    if (!settings.holidayCountdown) return rows;
    const auto selection = SelectHolidays(settings, today);
    auto append = [&](const HolidayEvent* event, PCWSTR prefix) {
        if (!event) return;
        rows.push_back(std::wstring(prefix) + event->name);
        rows.push_back(HolidayDistance(*event, today, true));
    };
    append(selection.focus(), L"");
    if (settings.holidayShowNext && selection.current) append(selection.next, L"下一节日 · ");
    if (settings.holidayShowPrevious) append(selection.previous, L"上一节日 · ");
    return rows;
}

std::wstring HolidayName(const HolidayEvent& event, bool chinese) {
    if (chinese || event.custom()) return event.name;
    static constexpr std::pair<PCWSTR,PCWSTR> names[] = {
        {L"元旦",L"New Year’s Day"}, {L"春节",L"Spring Festival"}, {L"清明节",L"Qingming"},
        {L"劳动节",L"Labour Day"}, {L"国庆节",L"National Day"}, {L"元宵节",L"Lantern Festival"},
        {L"端午节",L"Dragon Boat Festival"}, {L"七夕",L"Qixi"}, {L"中秋节",L"Mid-Autumn Festival"},
        {L"重阳节",L"Double Ninth Festival"}, {L"腊八节",L"Laba Festival"},
        {L"壮族三月三",L"Zhuang Sanyuesan"}, {L"彝族火把节",L"Yi Torch Festival"}
    };
    for (const auto& [cn,en] : names) if (event.name == cn) return en;
    return event.name;
}

PCWSTR HolidayCategory(const HolidayEvent& event, bool chinese) {
    switch (event.kind) {
        case HolidayKind::Official: return chinese ? L"公告放假" : L"Public break";
        case HolidayKind::Regional: return chinese ? L"地区节日" : L"Regional";
        case HolidayKind::Custom: return chinese ? L"重要日期" : L"Personal";
        case HolidayKind::CustomLunar: return chinese ? L"农历纪念" : L"Personal · lunar";
        default: return chinese ? L"节日规则" : L"Calendar rule";
    }
}

std::wstring HolidayDate(int day, bool year) {
    const auto d = PillDateFromDay(day);
    wchar_t value[16]{};
    swprintf_s(value, L"%04u-%02u-%02u", unsigned(d.wYear), unsigned(d.wMonth), unsigned(d.wDay));
    return year ? value : value + 5;
}
std::wstring HolidayRange(const HolidayEvent& event) {
    auto label = HolidayDate(event.firstDay, true);
    if (event.lastDay != event.firstDay) {
        const bool crossYear = PillDateFromDay(event.firstDay).wYear != PillDateFromDay(event.lastDay).wYear;
        label += L" – " + HolidayDate(event.lastDay, crossYear);
    }
    return label;
}
void LoadMainPillConfiguration(Settings& settings) {
    settings.mainPillColumnLayoutEnabled=PortGetBoolSetting(L"Modules.MainPillColumnLayoutEnabled",true);
    settings.mainPillColumnCount=ClampInt(PortGetIntSetting(L"Modules.MainPillColumnCount",5),1,8);
    for(size_t i=0;i<settings.mainPillColumns.size();++i) {
        auto& column=settings.mainPillColumns[i];const std::wstring prefix=L"Modules.MainPillColumn"+std::to_wstring(i+1);
        {std::lock_guard lock(g_portSettingsMutex);const auto* raw=g_portSettingsJson.Get(PortUtf8(prefix+L"Contents"));
         if(raw&&raw->type==SharedJson::Json::Type::String)column.contents=SharedJson::FromUtf8(raw->str);}
        const size_t legacy=i==1?0:i==2?1:i==3?2:i==4?3:i==5?4:0;
        column.style=settings.mainPillColumnStyles[legacy];
        {std::lock_guard lock(g_portSettingsMutex);const auto* family=g_portSettingsJson.Get(PortUtf8(prefix+L"FontFamily"));
         if(family&&family->type==SharedJson::Json::Type::String)column.style.fontFamily=SharedJson::FromUtf8(family->str);}
        column.style.fontSizePt=ClampInt(PortGetIntSetting((prefix+L"FontSizePt").c_str(),column.style.fontSizePt),6,32);
        column.style.lineSpacingPx=ClampInt(PortGetIntSetting((prefix+L"LineSpacingPx").c_str(),column.style.lineSpacingPx),0,32);
    }
    settings.mainPillTimeRowCount=ClampInt(PortGetIntSetting(L"Modules.MainPillTimeRowCount",2),1,4);
    std::vector<std::wstring> date,clock;
    if(settings.mainPillShowDate)date.push_back(L"date");if(settings.mainPillShowLunar)date.push_back(L"lunar");
    if(settings.mainPillShowHoliday)date.push_back(L"holiday");if(settings.mainPillShowLunarHoliday)date.push_back(L"lunar-holiday");
    if(settings.mainPillShowLegalHoliday)date.push_back(L"legal-holiday");
    if(settings.mainPillShowTime)clock.push_back(L"time");if(settings.mainPillShowWeekday)clock.push_back(L"weekday");
    settings.mainPillTimeRows[0]=PillJoin(date);settings.mainPillTimeRows[1]=PillJoin(clock);
    for(size_t row=0;row<4;++row) {
        const std::wstring key=L"Modules.MainPillTimeRow"+std::to_wstring(row+1)+L"Contents";
        std::lock_guard lock(g_portSettingsMutex);const auto* raw=g_portSettingsJson.Get(PortUtf8(key));
        if(raw&&raw->type==SharedJson::Json::Type::String)settings.mainPillTimeRows[row]=SharedJson::FromUtf8(raw->str);
    }
    settings.mainPillHardwareActiveDisk=PortGetBoolSetting(L"Modules.MainPillHardwareActiveDisk",false);
    settings.lyricsPreviousColor=PortColorFromHex(GetStringSettingCopy(L"Modules.LyricsPreviousColor"),D2D1::ColorF(0x7B8798));
    settings.lyricsNextColor=PortColorFromHex(GetStringSettingCopy(L"Modules.LyricsNextColor"),D2D1::ColorF(0xA2ADBC));
    settings.lyricsLongLineMode=GetStringSettingCopy(L"Modules.LyricsLongLineMode")==L"resize"?LyricsLongLineMode::ResizePill:LyricsLongLineMode::Scroll;
    settings.holidayTab=PortGetBoolSetting(L"Modules.HolidayTab",true);
    settings.holidayCountdown=PortGetBoolSetting(L"Modules.HolidayCountdown",true);
    settings.holidayShowPrevious=PortGetBoolSetting(L"Modules.HolidayShowPrevious",false);
    settings.holidayShowNext=PortGetBoolSetting(L"Modules.HolidayShowNext",true);
    settings.holidayIncludeRegional=PortGetBoolSetting(L"Modules.HolidayIncludeRegional",true);
    settings.holidayOnlineSync=PortGetBoolSetting(L"Modules.HolidayOnlineSync",false);
    settings.holidayCustomDates=GetStringSettingCopy(L"Modules.HolidayCustomDates");
    if(settings.holidayCustomDates.size()>8192)settings.holidayCustomDates.resize(8192);
    BuildHolidayEvents(settings);
}
