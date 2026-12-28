import ctypes as c, ctypes.wintypes as w, pathlib, subprocess, time, json, shutil
p=pathlib.Path(__file__).resolve().parent.parent
u=c.WinDLL('user32',use_last_error=True)
u.SendMessageW.argtypes=[w.HWND,w.UINT,w.WPARAM,w.LPARAM];u.SendMessageW.restype=c.c_ssize_t
u.SendMessageTimeoutW.argtypes=[w.HWND,w.UINT,w.WPARAM,w.LPARAM,w.UINT,w.UINT,c.POINTER(c.c_size_t)]
u.GetDlgItem.argtypes=[w.HWND,c.c_int];u.GetDlgItem.restype=w.HWND
u.IsWindowEnabled.argtypes=[w.HWND]
u.GetWindowThreadProcessId.argtypes=[w.HWND,c.POINTER(w.DWORD)]
u.GetWindowTextW.argtypes=[w.HWND,w.LPWSTR,c.c_int]
u.GetWindowRect.argtypes=[w.HWND,c.POINTER(w.RECT)]
u.GetClientRect.argtypes=[w.HWND,c.POINTER(w.RECT)]
u.ScreenToClient.argtypes=[w.HWND,c.POINTER(w.POINT)]
u.IsWindowVisible.argtypes=[w.HWND];u.PostMessageW.argtypes=[w.HWND,w.UINT,w.WPARAM,w.LPARAM]
EnumProc=c.WINFUNCTYPE(w.BOOL,w.HWND,w.LPARAM)
def windows(pid):
 out=[]
 @EnumProc
 def cb(h,lp):
  n=w.DWORD();u.GetWindowThreadProcessId(h,c.byref(n))
  if n.value==pid:
   b=c.create_unicode_buffer(256);u.GetWindowTextW(h,b,len(b));out.append((h,b.value))
  return True
 u.EnumWindows(cb,0);return out
fixture=p/'.build/test-ui';fixture.mkdir(parents=True,exist_ok=True)
shutil.copyfile(p/'assets/defaults.json',fixture/'settings.json')
(fixture/'runtime-values.json').write_text('{}',encoding='utf-8')
before=json.loads((fixture/'settings.json').read_text('utf-8-sig'))
runtime=json.loads((fixture/'runtime-values.json').read_text('utf-8-sig'))
runtime['ExpandOnHoverOverride']=0
(fixture/'runtime-values.json').write_text(json.dumps(runtime),encoding='utf-8')
before['Modules.MainPillMediaSourceOrder']=['source-a','source-b']
before['Modules.Language']='zh'
before['Modules.ExpandedTabOrder']='calendar,weather,air-quality,transfers,hardware,file-tray,clipboard,bluetooth'
for key in ['Modules.HolidayTab','Modules.HolidayCountdown','Modules.LyricsLongLineMode']:
 before.pop(key,None)
for key in ['Modules.LyricsFontFamily','Modules.LyricsFontSizePt','Modules.MainPillColumnCount','Modules.MainPillUnifiedStyle']:
 before.pop(key,None)
(fixture/'settings.json').write_text(json.dumps(before,ensure_ascii=False,indent=2),encoding='utf-8')
(fixture/'media-sources.json').write_text('[{"aumid":"source-a","name":"测试 A"},{"aumid":"source-b","name":"测试 B"}]',encoding='utf-8')
checks=[]
def test(ok,label):
 print(('PASS ' if ok else 'FAIL ')+label,flush=True);checks.append({'pass':bool(ok),'label':label})
 if not ok:raise AssertionError(label)
exe=p/'.build/win-island.exe';start=time.monotonic();proc=subprocess.Popen([str(exe),'--settings',str(fixture/'settings.json'),'--data-dir',str(fixture),'--isolated'])
try:
 hwnd=None
 for _ in range(200):
  for h,title in windows(proc.pid):
   if title=='Win Island 设置' and u.IsWindowVisible(h) and u.GetDlgItem(h,160) and u.GetDlgItem(h,90):hwnd=h;break
  if hwnd:break
  time.sleep(.05)
 if not hwnd:raise RuntimeError('settings window not ready')
 viewport=u.GetDlgItem(hwnd,90)
 def control(cid):return u.GetDlgItem(hwnd,cid) or u.GetDlgItem(viewport,cid)
 def text(cid):
  b=c.create_unicode_buffer(8193);u.SendMessageW(control(cid),0xD,len(b),c.addressof(b));return b.value
 def write(cid,value):
  b=c.create_unicode_buffer(value);u.SendMessageW(control(cid),0xC,0,c.addressof(b))
 def select(cid,index):
  u.SendMessageW(control(cid),0x14E,index,0);u.SendMessageW(hwnd,0x111,cid|(1<<16),control(cid))
 def select_text(cid,value):
  n=u.SendMessageW(control(cid),0x146,0,0)
  for i in range(n):
   b=c.create_unicode_buffer(512);u.SendMessageW(control(cid),0x148,i,c.addressof(b))
   if b.value==value:select(cid,i);return
  raise AssertionError(f'option not found: {cid} {value}')
 def check(cid,on):
  u.SendMessageW(control(cid),0xF1,int(on),0);u.SendMessageW(hwnd,0x111,cid,control(cid))
 def category(index):u.SendMessageW(hwnd,0x111,2000+index,0)
 def card(index):
  b=c.create_unicode_buffer(128);u.SendMessageW(control(150),0x189,index,c.addressof(b));return b.value
 test(control(360) and control(361) and not u.IsWindowEnabled(control(360)) and not u.IsWindowEnabled(control(361)),'isolated settings cannot switch the Windows catalog')
 test(time.monotonic()-start<10,'cold settings window initializes without provider/network work')
 test(all(u.GetDlgItem(hwnd,2000+i) for i in range(11)),'eleven persistent navigation buttons')
 test(control(100) and all(not control(cid) for cid in [230,173,126,335,351,138,111,141,167]),'General initially visible, other pages lazy')
 select(100,1)
 test(text(360)=='Enable local card…' and 'executable' in text(362),'catalog controls and scope are localized')
 test(text(2005)=='Music & video' and text(160)=='Save & apply','English labels and footer update without restart')
 test(f'v{(p/"VERSION").read_text(encoding="utf-8").strip()}' in text(386),'settings shows the running version')
 category(5)
 test(text(166)=='Stack media sources vertically','newly created media controls use English')
 original=u.SendMessageW(control(166),0xF0,0,0)
 u.SendMessageW(control(166),0xF5,0,0)
 test(u.SendMessageW(control(166),0xF0,0,0)!=original,'custom switch handles a real native button click')
 u.SendMessageW(control(166),0xF5,0,0)
 category(0);select(100,0)
 test(text(166)=='主胶囊纵向显示媒体来源' and text(160)=='保存并应用','switching back to Chinese updates previously visited pages')
 test(control(383) and not u.IsWindowEnabled(control(383)) and u.SendMessageW(control(385),0x146,0,0)>10,'startup switch is visible but disabled in isolated settings and global fonts are enumerated')
 def footer_visible():
  r=w.RECT();u.GetWindowRect(control(160),c.byref(r));pt=w.POINT(r.left,r.top);u.ScreenToClient(hwnd,c.byref(pt));cr=w.RECT();u.GetClientRect(hwnd,c.byref(cr));return pt.y>=0 and pt.y+r.bottom-r.top<=cr.bottom
 def visible_in_viewport(cid):
  h=control(cid)
  if not h or not u.IsWindowVisible(h):return False
  r=w.RECT();u.GetWindowRect(h,c.byref(r));top=w.POINT(r.left,r.top);bottom=w.POINT(r.right,r.bottom)
  u.ScreenToClient(viewport,c.byref(top));u.ScreenToClient(viewport,c.byref(bottom));cr=w.RECT();u.GetClientRect(viewport,c.byref(cr))
  return top.x>=cr.left and top.y>=cr.top and bottom.x<=cr.right and bottom.y<=cr.bottom
 test(footer_visible(),'save footer visible without scrolling')
 t=time.monotonic();category(1);test(time.monotonic()-t<1,'opening column category responds within one second')
 test(control(230) and control(232) and u.SendMessageW(control(232),0x146,0,0)>10,'installed-font dropdown is populated for main-pill typography')
 test(u.SendMessageW(control(230),0x147,0,0)==4,'five main-pill columns default')
 test(u.SendMessageW(control(180),0xF0,0,0)==1,'unified formatting defaults enabled')
 write(233,'14');select(231,3)
 test(text(233)=='14','unified point size propagates to another column')
 check(180,False);write(233,'16');select(231,1)
 test(text(233)=='14','independent column change preserves other column value')
 select(231,3);test(text(233)=='16','edited column keeps independent value across navigation')
 check(180,True);select(231,1);test(text(233)=='16','enabling unified adopts the last edited column')
 check(180,False);select_text(232,'Segoe UI');write(233,'12');write(234,'4')
 select(231,2);select_text(232,'宋体');write(233,'16');write(234,'6')
 select(230,5)
 test(u.SendMessageW(control(230),0x147,0,0)==5,'main-pill column count can be selected independently')
 select(231,5);check(240+0,True);check(240+5,False)
 category(0);test(not u.IsWindowVisible(control(232)),'page changes hide old controls')
 test(footer_visible(),'footer stays visible after expanding/collapsing')
 category(2)
 test(all(u.SendMessageW(control(cid),0x146,0,0)==n for cid,n in [(173,5),(174,4),(175,4)]),'independent time date weekday format choices')
 select(173,2);select(174,2);select(175,2)
 select(300,2);select(302,1);select(310,2);select(311,4)
 select(301,1);select(302,1);select(310,1);select(311,3)
 select(301,0);test(u.SendMessageW(control(310),0x147,0,0)==2 and u.SendMessageW(control(311),0x147,0,0)==4,'time row content survives row navigation')
 select(301,1);test(u.SendMessageW(control(310),0x147,0,0)==1,'second row preserves time selection')
 category(2)
 category(3);check(132,True);test(control(132),'busiest logical disk option is exposed');category(3)
 category(4);test(u.SendMessageW(control(330),0xF0,0,0)==1,'holiday countdown defaults enabled')
 test(u.SendMessageW(control(338),0xF0,0,0)==1 and text(338)=='展开时显示独立节日卡片','holiday page enabled by default')
 check(330,False);test(u.SendMessageW(control(338),0xF0,0,0)==1,'disabling pill leaves the holiday card enabled')
 check(338,False);check(330,True)
 check(331,True);check(332,True);check(334,False);write(335,'生日|06-18\r\n纪念日|2027-03-08|annual\r\n农历纪念|lunar:08-15')
 test(control(336) and control(337),'asynchronous holiday sync has action and status controls');category(4)
 category(5);test(u.SendMessageW(control(351),0x146,0,0)==4,'real visualizer styles exposed');category(5)
 category(6);test(text(138)=='华文行楷' and text(139)=='13','independent lyric defaults remain 华文行楷 13pt')
 test(u.SendMessageW(control(225),0x147,0,0)==0,'long lyrics default to horizontal scroll')
 test(all(control(i) for i in [220,221,222,223,224]),'played unplayed previous next and shadow colors are independent')
 select_text(138,'Segoe UI');write(139,'18');select(225,1)
 for cid,value in [(220,'#FF6655'),(221,'#55CC77'),(222,'#102030B8'),(223,'#6677FF'),(224,'#FF77AA')]:write(cid,value)
 category(0);select(100,1);category(6)
 test(text(138)=='Segoe UI' and text(220)=='#FF6655' and u.SendMessageW(control(225),0x147,0,0)==1,'language change preserves draft edits and selection')
 category(0);select(100,0)
 category(7);test(bool(control(111)),'notifications reachable from sidebar')
 category(8);test(control(384) and text(384)=='15' and control(141) and text(141)=='3','idle whole-island hide delay is exposed separately from expanded-page delay')
 test([card(i) for i in range(3)]==['日历','节日','天气'],'legacy order gains one holiday slot, even when hidden')
 u.SendMessageW(control(150),0x186,1,0);u.SendMessageW(hwnd,0x111,151,0)
 category(0);select(100,1);category(8)
 test(card(0)=='Holidays' and card(1)=='Calendar' and u.SendMessageW(control(150),0x188,0,0)==0,'moved holiday card keeps selection through relabel')
 category(10);test(text(380)=='Always on top' and text(381)=='Hide main-pill information only','current release defaults are relabeled in English: '+repr((text(380),text(381))))
 test(visible_in_viewport(388) and u.SendMessageW(control(388),0xF0,0,0)==0 and text(389)=='1000','click-through lock defaults off with a visible 1-second hover delay')
 check(388,True);write(389,'1500');test(u.SendMessageW(control(388),0xF0,0,0)==1 and text(389)=='1500','lock and hover-unlock delay can be edited')
 test(visible_in_viewport(387) and u.SendMessageW(control(387),0xF0,0,0)==1,'RustyFiles look following is enabled by default and the opt-out is visible without scrolling')
 check(387,False);test(u.SendMessageW(control(387),0xF0,0,0)==0,'look following can be disabled without removing the local theme controls')
 category(0);select(100,0)
 category(10)
 test(all(control(cid) for cid in [380,381,382]) and u.SendMessageW(control(380),0x147,0,0)==1 and not u.IsWindowEnabled(control(381)),'current topmost default keeps overlap scope disabled')
 select(380,2);select(381,1);write(382,'70')
 test(u.IsWindowEnabled(control(381)),'hide scope becomes active only in hide-on-overlap mode')
 category(9);test(u.SendMessageW(control(167),0x18B,0,0)==2,'media registry is populated only when its section opens')
 u.SendMessageW(control(167),0x186,1,0);u.SendMessageW(hwnd,0x111,169,0)
 category(9)
 u.SendMessageW(hwnd,0x115,3,0);test(footer_visible(),'save footer remains pinned while content scrolls')
 # Save is intentionally nonmodal, so it cannot deadlock the settings thread.
 response=c.c_size_t();t=time.monotonic();ok=u.SendMessageTimeoutW(hwnd,0x111,160,0,2,3000,c.byref(response))
 test(bool(ok) and time.monotonic()-t<3,'save completes without modal dialog or UI blocking')
 test('已保存' in text(500),'nonmodal save feedback is displayed')
 after=json.loads((fixture/'settings.json').read_text('utf-8-sig'))
 test(json.loads((fixture/'runtime-values.json').read_text('utf-8-sig')).get('ExpandOnHoverOverride')==0 and after['Behavior.ExpandOnHover']==before['Behavior.ExpandOnHover'],'moving holidays preserves the runtime and stored expansion mode')
 test(after['Modules.ExpandedTabOrder']=='holiday,'+before['Modules.ExpandedTabOrder'],'custom card order saved without losing legacy items')
 test(after['Modules.HolidayTab'] is False and after['Modules.HolidayCountdown'] is True,'independent switches persisted')
 test(after.get('Modules.MainPillColumnCount')=='6','column count persists')
 test(after.get('Modules.MainPillUnifiedStyle') is False,'independent formatting switch persists')
 test(after.get('Modules.MainPillColumn2FontFamily')=='Segoe UI' and after.get('Modules.MainPillColumn2FontSizePt')=='12' and after.get('Modules.MainPillColumn2LineSpacingPx')=='4','time column typography persists')
 test(after.get('Modules.MainPillColumn3FontFamily')=='宋体' and after.get('Modules.MainPillColumn3FontSizePt')=='16','weather column typography persists')
 test(after.get('Modules.MainPillColumn6Contents')=='holiday','column content assignment persists')
 test(after.get('Modules.MainPillTimeRow1Contents')=='date,lunar' and after.get('Modules.MainPillTimeRow2Contents')=='time,weekday','per-row item selection persists')
 test(all(after.get(key)=='en-long' for key in ['Modules.MainPillTimeFormat','Modules.MainPillDateFormat','Modules.MainPillWeekdayFormat']),'three full English format choices persist')
 test(after.get('Modules.MainPillHardwareActiveDisk') is True,'busiest disk option persists')
 test(after.get('Modules.HolidayShowPrevious') is True and after.get('Modules.HolidayOnlineSync') is False and 'lunar:08-15' in after.get('Modules.HolidayCustomDates',''),'holiday toggles and custom dates persist')
 test(after.get('Modules.LyricsFontFamily')=='Segoe UI' and after.get('Modules.LyricsFontSizePt')=='18','custom lyric typography persists')
 test(after.get('Modules.LyricsLongLineMode')=='resize','long-line behavior persists')
 test(after.get('Modules.LyricsPreviousColor')=='#6677FF' and after.get('Modules.LyricsNextColor')=='#FF77AA','independent neighbor colors persist')
 test(after.get('Behavior.PillZOrderMode')=='hide-overlap' and after.get('Behavior.OverlapHideMode')=='main-info' and after.get('Themes.PillTransparency')=='70' and after.get('Behavior.AlwaysOnTop') is False,'overlap scope and mode-independent transparency persist')
 test(after.get('Behavior.InteractionLock') is True and after.get('Behavior.InteractionUnlockDelayMs')=='1500','interaction lock and temporary-unlock delay persist')
 test(after.get('Themes.FollowRustyFilesLook') is False,'RustyFiles look opt-out persists independently')
 test(after.get('Modules.MainPillMediaSourceOrder')==['source-b','source-a'],'source order persists')
 for key in ['Appearance.ShapeStyle','Modules.Language','Modules.WeatherCity','Modules.MediaKeepMainInfo','Behavior.ExpandHoldSeconds','Modules.NotificationBlockedApps']:
  test(after.get(key)==before.get(key),'unmodified category preserves '+key)
 # A second isolated session must use the saved language from its first frame.
 category(0);select(100,1);u.SendMessageW(hwnd,0x111,160,0)
 english_data=json.loads((fixture/'settings.json').read_text('utf-8-sig'))
 test(english_data.get('Modules.Language')=='en' and english_data.get('Modules.LyricsFontFamily')=='Segoe UI','save persists English without losing the lyric draft')
 u.PostMessageW(hwnd,0x10,0,0);proc.wait(timeout=10)
 proc=subprocess.Popen([str(exe),'--settings',str(fixture/'settings.json'),'--data-dir',str(fixture),'--isolated'])
 hwnd=None
 for _ in range(200):
  for h,name in windows(proc.pid):
   if name=='Win Island Settings' and u.IsWindowVisible(h) and u.GetDlgItem(h,90) and u.GetDlgItem(h,160):hwnd=h;break
  if hwnd:break
  time.sleep(.05)
 test(hwnd is not None,'saved English language is used at startup')
 viewport=u.GetDlgItem(hwnd,90);category(8)
 test(card(0)=='Holidays' and card(1)=='Calendar','saved holiday position survives restart')
 category(4);test(text(338)=='Show the Holidays card when expanded' and not u.SendMessageW(control(338),0xF0,0,0),'saved visibility survives restart in English')
 category(10);test(u.SendMessageW(control(387),0xF0,0,0)==0 and u.SendMessageW(control(388),0xF0,0,0)==1 and text(389)=='1500','look opt-out and interaction lock survive restart')
 check(338,True);category(10);check(387,True);write(389,'250');category(6)
 test(text(2006)=='Lyrics' and text(160)=='Save & apply' and text(138)=='Segoe UI','reopened page loads English labels and stored inputs')
 category(0);select(100,0);u.SendMessageW(hwnd,0x111,160,0)
 test(json.loads((fixture/'settings.json').read_text('utf-8-sig')).get('Modules.Language')=='zh','language can be saved back to Chinese')
 (p/'.build/ui-regression-result.json').write_text(json.dumps(checks,ensure_ascii=False,indent=2),encoding='utf-8')
 print('PASS',len(checks),'isolated UI checks')
finally:
 if proc.poll() is None:
  for h,title in windows(proc.pid):u.PostMessageW(h,0x10,0,0)
  proc.wait(timeout=10)
