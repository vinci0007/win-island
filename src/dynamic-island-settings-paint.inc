// Win32 controls retain their native keyboard, focus, notification and data APIs.
// Only the closed faces of combo boxes and switches are custom painted.
namespace SettingsPalette {
constexpr COLORREF base = RGB(32,32,32), card = RGB(43,43,43), edge = RGB(56,56,56);
constexpr COLORREF ink = RGB(245,245,245), quiet = RGB(193,193,193), accent = RGB(97,205,255);
constexpr COLORREF button = RGB(55,55,55), pressed = RGB(66,66,66), dark = RGB(18,36,44);
}
constexpr UINT kUiRevealFocus = WM_APP+323;
constexpr int kUiRail = 224, kUiRow = 58;
void UiBox(HDC dc,RECT r,COLORREF fill,COLORREF edge,int d=12) {
    auto brush=CreateSolidBrush(fill); auto pen=CreatePen(PS_SOLID,1,edge);
    auto oldB=SelectObject(dc,brush),oldP=SelectObject(dc,pen);
    RoundRect(dc,r.left,r.top,r.right,r.bottom,d,d);
    SelectObject(dc,oldP);SelectObject(dc,oldB);DeleteObject(pen);DeleteObject(brush);
}
void UiInk(HDC dc,RECT r,PCWSTR text,HFONT font,COLORREF color,UINT align=DT_LEFT) {
    auto old=SelectObject(dc,font);SetBkMode(dc,TRANSPARENT);SetTextColor(dc,color);
    DrawTextW(dc,text,-1,&r,align|DT_SINGLELINE|DT_VCENTER|DT_END_ELLIPSIS|DT_NOPREFIX);SelectObject(dc,old);
}
void UiPaintControl(HWND h,HDC dc,bool toggle) {
    using namespace SettingsPalette;
    auto& s=g_settingsUi; RECT r{};GetClientRect(h,&r);FillRect(dc,&r,s.panel);
    const bool focus=GetFocus()==h; wchar_t label[512]{};GetWindowTextW(h,label,ARRAYSIZE(label));
    if(toggle) {
        const bool on=SendMessageW(h,BM_GETCHECK,0,0)==BST_CHECKED;
        const LONG top=(r.bottom-20)/2,right=r.right-2;
        RECT track{right-40,top,right,top+20};UiBox(dc,track,on?accent:card,on?accent:quiet,20);
        const LONG left=track.left+(on?24:4);const COLORREF knob=on?dark:quiet;
        UiBox(dc,{left,top+4,left+12,top+16},knob,knob,12);
        UiInk(dc,{right-93,0,right-52,r.bottom},UiTr(on?L"开":L"关"),s.font,quiet,DT_RIGHT);
        r.right-=99;
        const int id=GetDlgCtrlID(h);
        PCWSTR detail=id==kUiMediaSourcesVertical?L"纵向列表下方保留所选来源的歌词与频谱":
                       id==kUiVisualizer?L"系统混音 · 静音时不显示频谱柱":nullptr;
        if(detail){RECT sub=r;sub.top=21;UiInk(dc,sub,UiTr(detail),s.smallFont,quiet);r.bottom=21;}
        UiInk(dc,r,label,s.font,ink);if(focus)DrawFocusRect(dc,&r);
    } else {
        UiBox(dc,r,button,focus?accent:pressed,8);
        UiInk(dc,{r.right-27,0,r.right-6,r.bottom},L"\xE70D",s.iconFont,quiet,DT_CENTER);
        r.left+=10;r.right-=30;UiInk(dc,r,label,s.font,ink);
    }
}
LRESULT CALLBACK UiFieldProc(HWND h,UINT msg,WPARAM wp,LPARAM lp) {
    auto original=reinterpret_cast<WNDPROC>(GetPropW(h,L"Island.Original"));
    const auto face=reinterpret_cast<INT_PTR>(GetPropW(h,L"Island.Face"));
    if(msg==WM_SETFOCUS)PostMessageW(g_settingsUi.hwnd,kUiRevealFocus,0,reinterpret_cast<LPARAM>(h));
    if(face&&(msg==WM_PAINT||msg==WM_PRINTCLIENT)) {
        PAINTSTRUCT ps{};HDC dc=msg==WM_PAINT?BeginPaint(h,&ps):reinterpret_cast<HDC>(wp);
        UiPaintControl(h,dc,face==1);if(msg==WM_PAINT)EndPaint(h,&ps);return 0;
    }
    if(face&&msg==WM_ERASEBKGND)return 1;
    if(msg==WM_NCDESTROY){RemovePropW(h,L"Island.Face");RemovePropW(h,L"Island.Original");}
    auto result=CallWindowProcW(original,h,msg,wp,lp);
    if(face&&(msg==BM_SETCHECK||msg==CB_SETCURSEL||msg==WM_ENABLE||msg==WM_SETFOCUS||msg==WM_KILLFOCUS||
       msg==WM_LBUTTONUP||msg==WM_KEYUP||msg==WM_SETTEXT))InvalidateRect(h,nullptr,FALSE);
    return result;
}
void UiStyleField(HWND h,int face) {
    auto proc=GetWindowLongPtrW(h,GWLP_WNDPROC);
    if(!SetPropW(h,L"Island.Original",reinterpret_cast<HANDLE>(proc)))return;
    if(face)SetPropW(h,L"Island.Face",reinterpret_cast<HANDLE>(static_cast<INT_PTR>(face)));
    SetWindowLongPtrW(h,GWLP_WNDPROC,reinterpret_cast<LONG_PTR>(UiFieldProc));
}
void UiDrawAction(const DRAWITEMSTRUCT& d) {
    using namespace SettingsPalette;
    static constexpr PCWSTR icons[]={L"\xE713",L"\xE8A9",L"\xE823",L"\xE9D9",L"\xE787",L"\xE8D6",L"\xE8D2",L"\xEA8F",L"\xE8FD",L"\xE8A4"};
    auto& s=g_settingsUi;HDC dc=d.hDC;RECT r=d.rcItem;const int id=d.CtlID;
    bool nav=id>=kUiSectionBase&&id<kUiSectionBase+10;
    FillRect(dc,&r,GetParent(d.hwndItem)==s.viewport?s.panel:s.background);
    bool down=(d.itemState&ODS_SELECTED)!=0;
    if(nav){
        int n=id-kUiSectionBase;const auto& page=s.categories[n];
        if(page.open||down)UiBox(dc,r,down?pressed:button,button,8);
        if(page.open)UiBox(dc,{0,r.bottom/2-8,4,r.bottom/2+8},accent,accent,4);
        UiInk(dc,{10,0,34,r.bottom},icons[n],s.iconFont,ink,DT_CENTER);
        UiInk(dc,{44,0,r.right-15,r.bottom},UiTr(page.title),s.font,ink);
        if(page.dirty)UiBox(dc,{r.right-13,r.bottom/2-3,r.right-7,r.bottom/2+3},accent,accent,6);
    } else {
        const bool save=id==kUiSave;const COLORREF bg=save?(down?RGB(79,174,215):accent):(down?pressed:button);
        UiBox(dc,r,bg,save?bg:pressed,9);
        wchar_t label[200]{};GetWindowTextW(d.hwndItem,label,ARRAYSIZE(label));
        UiInk(dc,r,label,s.font,(d.itemState&ODS_DISABLED)?quiet:save?dark:ink,DT_CENTER);
    }
    if(d.itemState&ODS_FOCUS){InflateRect(&r,-3,-3);DrawFocusRect(dc,&r);}
}
