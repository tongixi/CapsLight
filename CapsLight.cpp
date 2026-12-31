#define UNICODE
#define _UNICODE
inline int smaller(int a,int b){return a<b?a:b;}
#include <windows.h>
#include <shellapi.h>
#include <shellscalingapi.h>
#include <commctrl.h>

HWND mainWnd, popup;
NOTIFYICONDATAW tray = {sizeof(tray)};
UINT restartMsg;
bool caps, registered;
ULONGLONG start;
HFONT ui;
const wchar_t *key=L"Software\\CapsLight", *run=L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";
enum {Enabled=1, Click, Fade, Position, Duration, Size, Opacity, Startup, Preview, Reset, Toggle, Settings, Quit};
int defaults[]={0,1,1,1,7,1,1,3}, opt[8];
int times[]={500,1000,1500,2000,3000}, opacity[]={50,65,75,85,95,100};
const wchar_t* names[]={L"",L"Enabled",L"Click",L"Fade",L"Position",L"Duration",L"Size",L"Opacity"};
int limits[]={0,1,1,1,8,4,2,5};
DWORD readValue(const wchar_t* path,const wchar_t* name,DWORD fallback){
    DWORD val, len=4;
    return RegGetValueW(HKEY_CURRENT_USER,path,name,RRF_RT_REG_DWORD,NULL,&val,&len)?fallback:val;
}
bool startup(bool change=false,bool enable=false){
    wchar_t cmd[1024]=L"\"", data[1024];
    DWORD len=sizeof(data);
    GetModuleFileNameW(NULL,cmd+1,1020);
    lstrcatW(cmd,L"\"");
    if(change){
        LONG err=enable?RegSetKeyValueW(HKEY_CURRENT_USER,run,L"CapsLight",REG_SZ,cmd,2*(lstrlenW(cmd)+1)):
            RegDeleteKeyValueW(HKEY_CURRENT_USER,run,L"CapsLight");
        if(err && err!=ERROR_FILE_NOT_FOUND) MessageBoxW(mainWnd,L"无法修改登录启动项。",L"CapsLight",MB_ICONWARNING);
    }
    return !RegGetValueW(HKEY_CURRENT_USER,run,L"CapsLight",RRF_RT_REG_SZ,NULL,data,&len)&&!lstrcmpiW(cmd,data);
}
void label(HDC dc,RECT r,const wchar_t* str,int h,COLORREF color,int weight){
    HFONT font=CreateFontW(-h,0,0,0,weight,0,0,0,DEFAULT_CHARSET,0,0,ANTIALIASED_QUALITY,0,L"Microsoft YaHei UI");
    auto old=SelectObject(dc,font);
    SetBkMode(dc,TRANSPARENT);
    SetTextColor(dc,color);
    DrawTextW(dc,str,-1,&r,DT_CENTER|DT_VCENTER|DT_SINGLELINE|DT_NOPREFIX);
    SelectObject(dc,old);
    DeleteObject(font);
}
void updateTray(){
    int n=GetSystemMetricsForDpi(SM_CXSMICON,GetDpiForSystem());
    BITMAPINFO b={};
    b.bmiHeader={sizeof(BITMAPINFOHEADER),n,-n,1,32,BI_RGB};
    DWORD* bits;
    HDC dc=CreateCompatibleDC(NULL);
    HBITMAP bmp=CreateDIBSection(dc,&b,DIB_RGB_COLORS,(void**)&bits,NULL,0);
    auto old=SelectObject(dc,bmp);
    PatBlt(dc,0,0,n,n,BLACKNESS);
    label(dc,{0,-n/4,n,n+n/4},caps?L"A":L"a",caps?n:n*6/5,RGB(255,255,255),800);
    GdiFlush();
    bool light=readValue(L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",L"SystemUsesLightTheme",0);
    DWORD rgb=caps?(light?0x007450:0x58efb1):(light?0x303848:0xf1f4fa);
    for(int i=0;i<n*n;i++){
        DWORD a=bits[i]&255;
        bits[i]=(a<<24)|((((rgb>>16)*a)/255)<<16)|(((((rgb>>8)&255)*a)/255)<<8)|((rgb&255)*a/255);
    }
    SelectObject(dc,old);
    DeleteDC(dc);
    ICONINFO ii={TRUE,0,0,CreateBitmap(n,n,1,1,NULL),bmp};
    HICON prev=tray.hIcon;
    tray.hIcon=CreateIconIndirect(&ii);
    DeleteObject(ii.hbmMask);
    DeleteObject(bmp);
    lstrcpyW(tray.szTip,caps?L"CapsLight · 大写锁定已开启":L"CapsLight · 大写锁定已关闭");
    registered=Shell_NotifyIconW(registered?NIM_MODIFY:NIM_ADD,&tray);
    if(prev) DestroyIcon(prev);
}
void tick(){
    int t=int(GetTickCount64()-start), total=times[opt[Duration]];
    if(t>=total){
        KillTimer(mainWnd,2);
        ShowWindow(popup,SW_HIDE);
        return;
    }
    int alpha=opacity[opt[Opacity]]*255/100;
    if(opt[Fade]) alpha=alpha*smaller(100,smaller(t+20,total-t))/100;
    SetLayeredWindowAttributes(popup,0,(BYTE)alpha,LWA_ALPHA);
}
void showStatus(){
    HMONITOR m=MonitorFromWindow(GetForegroundWindow(),MONITOR_DEFAULTTOPRIMARY);
    MONITORINFO mi={sizeof(mi)};
    GetMonitorInfoW(m,&mi);
    RECT r=mi.rcWork;
    UINT dpi=96,yDpi;
    GetDpiForMonitor(m,MDT_EFFECTIVE_DPI,&dpi,&yDpi);
    int d=MulDiv(32+8*opt[Size],dpi,96), w=d*4,h=d*3,p=opt[Position];
    int x=r.left+d+(r.right-r.left-w-2*d)*(p%3)/2;
    int y=r.top+d+(r.bottom-r.top-h-2*d)*(p/3)/2;
    start=GetTickCount64();
    tick();
    SetWindowRgn(popup,CreateRoundRectRgn(0,0,w+1,h+1,d*4/5,d*4/5),FALSE);
    SetWindowPos(popup,HWND_TOPMOST,x,y,w,h,SWP_NOACTIVATE|SWP_SHOWWINDOW);
    RedrawWindow(popup,NULL,NULL,RDW_INVALIDATE|RDW_UPDATENOW);
    SetTimer(mainWnd,2,16,NULL);
}
LRESULT CALLBACK overlay(HWND wnd,UINT msg,WPARAM wp,LPARAM lp){
    if(msg==WM_NCHITTEST) return HTTRANSPARENT;
    if(msg==WM_PAINT){
        PAINTSTRUCT ps;
        HDC dc=BeginPaint(wnd,&ps);
        RECT r; GetClientRect(wnd,&r);
        int d=r.bottom/3;
        SetDCBrushColor(dc,RGB(23,29,39));
        FillRect(dc,&r,(HBRUSH)GetStockObject(DC_BRUSH));
        label(dc,{0,0,r.right,2*d},caps?L"A":L"a",d*3/2,caps?RGB(88,239,177):RGB(235,240,248),700);
        label(dc,{0,2*d-d/5,r.right,3*d-d/5},caps?L"大写已开启":L"大写已关闭",d*2/5,RGB(255,255,255),500);
        EndPaint(wnd,&ps); return 0;
    }
    return DefWindowProcW(wnd,msg,wp,lp);
}
void syncControls(){
    for(int i=1;i<=7;i++){
        if(i<=Fade) CheckDlgButton(mainWnd,i,opt[i]);
        else SendDlgItemMessageW(mainWnd,i,CB_SETCURSEL,opt[i],0);
    }
    CheckDlgButton(mainWnd,Startup,startup());
}
void layout(){
    UINT dpi=GetDpiForWindow(mainWnd);
    auto scale=[dpi](int x){return MulDiv(x,dpi,96);};
    RECT r={0,0,scale(348),scale(396)};
    AdjustWindowRectExForDpi(&r,GetWindowLongW(mainWnd,GWL_STYLE),FALSE,0,dpi);
    SetWindowPos(mainWnd,NULL,0,0,r.right-r.left,r.bottom-r.top,SWP_NOMOVE|SWP_NOZORDER|SWP_NOACTIVATE);
    HFONT prev=ui;
    ui=CreateFontW(-scale(15),0,0,0,400,0,0,0,DEFAULT_CHARSET,0,0,0,0,L"Microsoft YaHei UI");
    auto control=[&](int id,const wchar_t* type,const wchar_t* title,DWORD style,int x,int y,int w,int h){
        HWND c=GetDlgItem(mainWnd,id);
        if(!c) c=CreateWindowW(type,title,WS_VISIBLE|WS_CHILD|style,0,0,0,0,mainWnd,(HMENU)(INT_PTR)id,NULL,NULL);
        SendMessageW(c,WM_SETFONT,(WPARAM)ui,TRUE);
        MoveWindow(c,scale(x),scale(y),scale(w),scale(h),TRUE);
        return c;
    };
    const wchar_t* checks[]={L"切换大小写时显示浮窗",L"单击托盘图标切换大小写",L"淡入淡出动画",L"登录 Windows 时启动"};
    for(int i=0;i<4;i++) control(i==3?Startup:i+1,L"BUTTON",checks[i],WS_TABSTOP|BS_AUTOCHECKBOX,24,16+i*35,300,28);
    const wchar_t* titles[]={L"浮窗位置",L"显示时长",L"浮窗大小",L"不透明度"};
    const wchar_t* choices[][9]={{L"左上",L"上方居中",L"右上",L"左侧居中",L"屏幕中央",L"右侧居中",L"左下",L"下方居中",L"右下"},
        {L"0.5 秒",L"1 秒",L"1.5 秒",L"2 秒",L"3 秒"},{L"小",L"标准",L"大"},{L"50%",L"65%",L"75%",L"85%",L"95%",L"100%"}};
    for(int i=0;i<4;i++){
        int y=164+i*42;
        control(30+i,L"STATIC",titles[i],SS_CENTERIMAGE,24,y,114,26);
        HWND c=control(Position+i,L"COMBOBOX",L"",WS_TABSTOP|CBS_DROPDOWNLIST,148,y,176,260);
        if(!SendMessageW(c,CB_GETCOUNT,0,0))
            for(int j=0;j<=limits[Position+i];j++) SendMessageW(c,CB_ADDSTRING,0,(LPARAM)choices[i][j]);
    }
    control(Preview,L"BUTTON",L"预览浮窗",WS_TABSTOP|BS_DEFPUSHBUTTON,24,338,144,36);
    control(Reset,L"BUTTON",L"恢复浮窗默认值",WS_TABSTOP,180,338,144,36);
    syncControls();
    if(prev) DeleteObject(prev);
}
void save(int i,int v){
    opt[i]=v;
    RegSetKeyValueW(HKEY_CURRENT_USER,key,names[i],REG_DWORD,&v,sizeof(v));
    if(i==Enabled&&!v){KillTimer(mainWnd,2); ShowWindow(popup,SW_HIDE);}
}
void menu(){
    HMENU m=CreatePopupMenu();
    AppendMenuW(m,MF_GRAYED,0,caps?L"大写锁定已开启":L"大写锁定已关闭");
    AppendMenuW(m,0,Toggle,L"切换大小写");
    AppendMenuW(m,MF_SEPARATOR,0,NULL);
    AppendMenuW(m,opt[Enabled]?MF_CHECKED:0,Enabled,L"浮窗提示");
    AppendMenuW(m,startup()?MF_CHECKED:0,Startup,L"开机自动启动");
    AppendMenuW(m,0,Settings,L"设置…");
    AppendMenuW(m,0,Quit,L"退出 CapsLight");
    POINT pt; GetCursorPos(&pt);
    SetForegroundWindow(mainWnd);
    int id=TrackPopupMenu(m,TPM_RETURNCMD|TPM_RIGHTBUTTON,pt.x,pt.y,0,mainWnd,NULL);
    DestroyMenu(m);
    PostMessageW(mainWnd,WM_NULL,0,0);
    if(id) PostMessageW(mainWnd,WM_COMMAND,id,0);
}
bool state(){return (GetKeyState(VK_CAPITAL)&1)!=0;}
LRESULT CALLBACK proc(HWND wnd,UINT msg,WPARAM wp,LPARAM lp){
    if(restartMsg && msg==restartMsg){registered=false;updateTray();return 0;}
    switch(msg){
    case WM_TIMER:
        if(wp==2) tick();
        else if(wp==1){
            bool now=state();
            if(now!=caps){caps=now;updateTray();if(opt[Enabled])showStatus();}
        }else if(!registered) updateTray();
        return 0;
    case WM_APP+1:
        if(lp==WM_RBUTTONUP) menu();
        if(lp==WM_LBUTTONUP) PostMessageW(wnd,WM_COMMAND,opt[Click]?Toggle:Settings,0);
        return 0;
    case WM_COMMAND:{
        int id=LOWORD(wp);
        if(id<=0) return 0;
        if(id<=Fade) save(id,!opt[id]);
        else if(id<=Opacity){
            if(HIWORD(wp)!=CBN_SELCHANGE) return 0;
            save(id,(int)SendDlgItemMessageW(wnd,id,CB_GETCURSEL,0,0));
        }else if(id==Startup) startup(true,!startup());
        else if(id==Preview) showStatus();
        else if(id==Reset){for(int i=1;i<=7;i++) if(i!=Click)save(i,defaults[i]);showStatus();}
        else if(id==Toggle){
            INPUT keys[2]={};
            for(auto& k:keys){k.type=INPUT_KEYBOARD;k.ki.wVk=VK_CAPITAL;k.ki.wScan=0x3a;}
            keys[1].ki.dwFlags=KEYEVENTF_KEYUP;
            if(SendInput(2,keys,sizeof(INPUT))!=2) MessageBoxW(wnd,L"切换失败，请使用键盘 Caps Lock 键。",L"CapsLight",MB_ICONWARNING);
        }else if(id==Settings){
            if(!ui) layout();
            ShowWindow(wnd,SW_RESTORE); SetForegroundWindow(wnd);
        }else if(id==Quit){DestroyWindow(wnd);return 0;}
        if(ui) syncControls();
        return 0;
    }
    case WM_DPICHANGED:
        if(ui){
            RECT* r=(RECT*)lp;
            SetWindowPos(wnd,NULL,r->left,r->top,0,0,SWP_NOSIZE|SWP_NOZORDER);
            layout();
        }
        return 0;
    case WM_SETTINGCHANGE: case WM_DISPLAYCHANGE: case WM_THEMECHANGED:
        if(tray.hWnd) updateTray();
        break;
    case WM_CLOSE: ShowWindow(wnd,SW_HIDE); return 0;
    case WM_DESTROY:
        Shell_NotifyIconW(NIM_DELETE,&tray);
        DestroyIcon(tray.hIcon);
        DestroyWindow(popup);
        PostQuitMessage(0); return 0;
    }
    return DefWindowProcW(wnd,msg,wp,lp);
}
int WINAPI WinMain(HINSTANCE inst,HINSTANCE,LPSTR args,int){
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    bool test=!lstrcmpA(args,"--test");
    HANDLE mutex=CreateMutexW(NULL,FALSE,L"Local\\CapsLight.v1");
    if(!mutex) return 1;
    if(GetLastError()==ERROR_ALREADY_EXISTS){
        HWND w=FindWindowW(L"CapsLightMain",NULL);
        if(w&&!test)PostMessageW(w,WM_COMMAND,Settings,0);
        return test?9:0;
    }
    for(int i=1;i<=7;i++){
        DWORD v=readValue(key,names[i],defaults[i]);
        opt[i]=v<=(DWORD)limits[i]?v:defaults[i];
    }
    WNDCLASSW wc={};
    wc.hInstance=inst;wc.hCursor=LoadCursorW(NULL,IDC_ARROW);
    wc.lpszClassName=L"CapsLightMain";wc.lpfnWndProc=proc;
    wc.hbrBackground=(HBRUSH)(COLOR_BTNFACE+1);
    RegisterClassW(&wc);
    wc.lpszClassName=L"CapsLightPopup";wc.lpfnWndProc=overlay;wc.hbrBackground=NULL;
    RegisterClassW(&wc);
    mainWnd=CreateWindowW(L"CapsLightMain",L"CapsLight  ·  设置",WS_CAPTION|WS_SYSMENU,
        CW_USEDEFAULT,CW_USEDEFAULT,360,440,NULL,NULL,inst,NULL);
    popup=CreateWindowExW(WS_EX_LAYERED|WS_EX_TRANSPARENT|WS_EX_NOACTIVATE|WS_EX_TOOLWINDOW|WS_EX_TOPMOST,
        L"CapsLightPopup",NULL,WS_POPUP,0,0,0,0,NULL,NULL,inst,NULL);
    if(!mainWnd||!popup)return 2;
    restartMsg=RegisterWindowMessageW(L"TaskbarCreated");
    tray.hWnd=mainWnd;tray.uID=1;tray.uFlags=NIF_ICON|NIF_TIP|NIF_MESSAGE;tray.uCallbackMessage=WM_APP+1;
    caps=state();updateTray();
    SetTimer(mainWnd,1,50,NULL);
    SetTimer(mainWnd,3,3000,NULL);
    int result=0;
    if(test){
        layout();
        HWND before=GetForegroundWindow();
        showStatus();
        if(!registered||!tray.hIcon)result=3;
        if(!IsWindowVisible(popup)||before!=GetForegroundWindow())result=4;
        if(SendDlgItemMessageW(mainWnd,Position,CB_GETCOUNT,0,0)!=9)result=5;
    }
    MSG m;
    while(GetMessageW(&m,NULL,0,0)>0){
        if(m.message==WM_KEYDOWN&&m.wParam==VK_ESCAPE&&IsWindowVisible(mainWnd)) ShowWindow(mainWnd,SW_HIDE);
        else if(!IsWindowVisible(mainWnd)||m.message!=WM_KEYDOWN||m.wParam!=VK_TAB||!IsDialogMessageW(mainWnd,&m)){
            TranslateMessage(&m);DispatchMessageW(&m);
        }
        if(test&&!IsWindowVisible(popup)&&IsWindow(mainWnd))DestroyWindow(mainWnd);
    }
    if(ui) DeleteObject(ui);
    CloseHandle(mutex);
    return result;
}


