// Exactly one page per viewport. Navigation and the action area never scroll.
bool UiVisible(const UiItem& item) {
    auto& s=g_settingsUi;
    return item.category==s.page && (item.timeField<0 || item.timeField<=UiSend(s.hwnd,kUiTimeInfoCount,CB_GETCURSEL));
}
void UiLayout(HWND root) {
    auto& s=g_settingsUi;if(!s.viewport)return;
    RECT client{};GetClientRect(root,&client);
    const int width=std::max(800L,client.right),height=std::max(440L,client.bottom);
    const int navStep=std::clamp((height-74)/11,34,41);
    for(int i=0;i<11;++i) MoveWindow(s.categories[i].header,12,58+i*navStep,kUiRail-18,navStep-3,TRUE);
    MoveWindow(s.viewport,kUiRail+14,82,width-kUiRail-26,height-162,TRUE);
    RECT view{};GetClientRect(s.viewport,&view);
    int total=s.categories[s.page].height;
    if(s.page==2)total-=(3-ClampInt(static_cast<int>(UiSend(root,kUiTimeInfoCount,CB_GETCURSEL)),0,3))*kUiRow;
    s.scrollY=ClampInt(s.scrollY,0,std::max(0,total-static_cast<int>(view.bottom)));
    SCROLLINFO si{sizeof(si),SIF_RANGE|SIF_PAGE|SIF_POS};si.nMax=std::max(0,total-1);si.nPage=view.bottom;si.nPos=s.scrollY;
    SetScrollInfo(s.viewport,SB_VERT,&si,TRUE);GetClientRect(s.viewport,&view);
    const int right=view.right-26,field=std::max(228,static_cast<int>(view.right)*39/100);
    HDWP batch=BeginDeferWindowPos(static_cast<int>(s.items.size()));
    for(const auto& item:s.items) {
        if(item.category<0)continue;
        const bool show=UiVisible(item);
        if(!show&&!(GetWindowLongPtrW(item.hwnd,GWL_STYLE)&WS_VISIBLE))continue;
        int x=26,y=item.y-s.scrollY,w=right-x,h=item.h;
        switch(item.role) {
        case UiRole::Label: w=field-x-8;y+=11;break;
        case UiRole::Input:case UiRole::Combo:
            x=field;w=right-x;y+=11;
            if(item.id>=kUiLyricsPlayedColor&&item.id<=kUiLyricsNextColor)w-=42;
            break;
        case UiRole::Color:x=right-32;y+=11;w=32;break;
        case UiRole::Switch:y+=5;break;
        case UiRole::Action:x+=item.x-34;w=std::min(item.w,right-x);break;
        case UiRole::Note:x=12;w=view.right-24;break;
        case UiRole::List:break;
        }
        UINT flags=SWP_NOZORDER|SWP_NOACTIVATE|(show?SWP_SHOWWINDOW:SWP_HIDEWINDOW);
        if(batch)batch=DeferWindowPos(batch,item.hwnd,nullptr,x,y,w,h,flags);
        else SetWindowPos(item.hwnd,nullptr,x,y,w,h,flags);
    }
    if(batch)EndDeferWindowPos(batch);
    MoveWindow(UiItemWindow(root,kUiStatus),kUiRail+26,height-74,width-kUiRail-54,20,TRUE);
    MoveWindow(UiItemWindow(root,kUiAdvanced),kUiRail+26,height-46,146,33,TRUE);
    MoveWindow(UiItemWindow(root,kUiSave),width-262,height-46,134,33,TRUE);
    MoveWindow(UiItemWindow(root,kUiCancel),width-117,height-46,91,33,TRUE);
    InvalidateRect(s.viewport,nullptr,FALSE);
}
void UiVisit(HWND root,int index) {
    auto& s=g_settingsUi;
    s.categories[s.page].scroll=s.scrollY;s.page=index;s.scrollY=s.categories[index].scroll;
    for(int n=0;n<11;++n){auto& cat=s.categories[n];cat.open=n==index;InvalidateRect(cat.header,nullptr,FALSE);}
    UiBuildCategory(root,index);UiLayout(root);InvalidateRect(root,nullptr,FALSE);
}
void UiRelabel(HWND root,bool english) {
    auto& s=g_settingsUi; s.english=english;s.updating=true;
    SetWindowTextW(root,UiTr(L"Win Island 设置"));
    for(auto& c:s.categories)SetWindowTextW(c.header,UiTr(c.title));
    for(auto& i:s.items) {
        if(!i.caption.empty())SetWindowTextW(i.hwnd,UiTr(i.caption.c_str()));
        if(!i.options.empty()) {
            int sel=static_cast<int>(SendMessageW(i.hwnd,CB_GETCURSEL,0,0));
            SendMessageW(i.hwnd,CB_RESETCONTENT,0,0);
            for(const auto& opt:i.options){
                auto n=SendMessageW(i.hwnd,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(UiTr(opt.label)));
                SendMessageW(i.hwnd,CB_SETITEMDATA,n,reinterpret_cast<LPARAM>(opt.token));
            }
            SendMessageW(i.hwnd,CB_SETCURSEL,sel,0);
        }
    }
    if(s.categories[0].created)UiCatalogStatus(root);
    if(s.categories[8].created) {
        auto list=UiItemWindow(root,kUiTabOrder);auto sel=SendMessageW(list,LB_GETCURSEL,0,0);
        for(int i=0;i<SendMessageW(list,LB_GETCOUNT,0,0);++i){
            auto key=SendMessageW(list,LB_GETITEMDATA,i,0);if(key<0||key>=static_cast<int>(std::size(kUiTabs)))continue;
            SendMessageW(list,LB_DELETESTRING,i,0);
            SendMessageW(list,LB_INSERTSTRING,i,reinterpret_cast<LPARAM>(UiTr(kUiTabs[key].label)));
            SendMessageW(list,LB_SETITEMDATA,i,key);
        }
        SendMessageW(list,LB_SETCURSEL,sel,0);
    }
    s.updating=false;RedrawWindow(root,nullptr,nullptr,RDW_INVALIDATE|RDW_ALLCHILDREN);
}
void UiPaintRows(HWND hwnd) {
    using namespace SettingsPalette;
    auto& s=g_settingsUi; PAINTSTRUCT ps{};HDC dc=BeginPaint(hwnd,&ps);RECT r{};GetClientRect(hwnd,&r);
    FillRect(dc,&ps.rcPaint,s.background);
    for(const auto& i:s.items) {
        if(i.category<0||!UiVisible(i))continue;
        if(i.role!=UiRole::Switch&&i.role!=UiRole::Input&&i.role!=UiRole::Combo)continue;
        const int y=i.y-s.scrollY,h=i.role==UiRole::Input?i.h+22:52;
        if(y+h<ps.rcPaint.top||y>ps.rcPaint.bottom)continue;
        UiBox(dc,{10,y,r.right-10,y+h},card,edge,14);
    }
    EndPaint(hwnd,&ps);
}
