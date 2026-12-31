#include "MainWindow.h"
#include "../../../experimental/N26Catalog.h"
#include "../RuntimeAudit.h"
#include "../tests/MockProcessMemory.h"
#include "Theme.h"
#include "../resources/resource.h"
#include <algorithm>
#include <fstream>
#include <filesystem>
#include <stdexcept>
#include <shellapi.h>
#include <uxtheme.h>
#include <dwmapi.h>
#include <tlhelp32.h>
#include <charconv>
#include "../../../experimental/CareerMock.h"
#include "../../../experimental/VehicleMock.h"
namespace app {
static constexpr DWORD WindowStyle=WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX|WS_CLIPCHILDREN;
static constexpr int ClientWidth=1080,ClientHeight=664;
static RECT fixedFrame(unsigned dpi){RECT r{0,0,theme::px(ClientWidth,dpi),theme::px(ClientHeight,dpi)};AdjustWindowRectExForDpi(&r,WindowStyle,FALSE,0,dpi);return r;}

MainWindow::~MainWindow(){if(!smoke)stopFeedbackTone();for(auto f:{bodyFont,boldFont,titleFont})if(f)DeleteObject(f);for(auto b:{background,surface,field})if(b)DeleteObject(b);}
static std::wstring wide(const std::string& value){
    int n=MultiByteToWideChar(CP_UTF8,0,value.data(),static_cast<int>(value.size()),nullptr,0);
    std::wstring result(static_cast<std::size_t>(n),0);if(n)MultiByteToWideChar(CP_UTF8,0,value.data(),static_cast<int>(value.size()),result.data(),n);return result;
}
static std::string text(HWND control){
    int n=GetWindowTextLengthW(control);std::wstring value(static_cast<std::size_t>(n)+1,0);GetWindowTextW(control,value.data(),n+1);value.resize(n);
    int count=WideCharToMultiByte(CP_UTF8,0,value.data(),n,nullptr,0,nullptr,nullptr);std::string result(static_cast<std::size_t>(count),0);
    if(count)WideCharToMultiByte(CP_UTF8,0,value.data(),n,result.data(),count,nullptr,nullptr);return result;
}
void MainWindow::publishStatus(const std::string& details,bool failure){
    bool logged=true;
    if(details!=lastStatus){
        OutputDebugStringW((wide(details)+L"\n").c_str());
        wchar_t temp[MAX_PATH]{};
        if(!GetTempPathW(MAX_PATH,temp))logged=false;
        else{
            std::ofstream log(std::filesystem::path(temp)/L"MCST3RX-Race-Control-diagnostics.log",std::ios::app);
            SYSTEMTIME now{};GetSystemTime(&now);
            log<<now.wYear<<'-'<<now.wMonth<<'-'<<now.wDay<<'T'<<now.wHour<<':'<<now.wMinute<<':'<<now.wSecond<<"Z "<<details<<'\n';
            log.flush();logged=log.good();
        }
        if(logged)lastStatus=details;
    }
    // Keep actionable failures visible; routine technical state is retained in the log.
    const bool issue=failure||details.find("ERROR")!=std::string::npos||details.find("FAIL")!=std::string::npos||details.find("MISMATCH")!=std::string::npos||details.find("BLOCKED")!=std::string::npos;
    std::string shown=!logged?"Diagnostics could not be saved. See developer debug output.":issue?details:smoke?"Live gameplay features are not yet enabled.":"Not Connected";
    if(text(status)!=shown)SetWindowTextW(status,wide(shown).c_str());
}
static LRESULT CALLBACK checkboxPaint(HWND control,UINT message,WPARAM wparam,LPARAM lparam){
    auto original=reinterpret_cast<WNDPROC>(GetPropW(control,L"MCST3RX.OriginalPaintProc"));
    if(message==WM_PAINT||message==WM_PRINTCLIENT){
        PAINTSTRUCT ps{};HDC dc=message==WM_PAINT?BeginPaint(control,&ps):reinterpret_cast<HDC>(wparam);
        DRAWITEMSTRUCT item{};item.CtlID=GetDlgCtrlID(control);item.hwndItem=control;item.hDC=dc;GetClientRect(control,&item.rcItem);
        if(GetFocus()==control)item.itemState|=ODS_FOCUS;
        SendMessageW(GetParent(control),WM_DRAWITEM,item.CtlID,reinterpret_cast<LPARAM>(&item));
        if(message==WM_PAINT)EndPaint(control,&ps);return 0;
    }
    if(message==WM_NCDESTROY)RemovePropW(control,L"MCST3RX.OriginalPaintProc");
    return CallWindowProcW(original,control,message,wparam,lparam);
}
static HWND child(HWND parent,const wchar_t* klass,const std::wstring& caption,DWORD style,int id){
    HWND control=CreateWindowExW(0,klass,caption.c_str(),WS_CHILD|WS_VISIBLE|style,0,0,1,1,parent,reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),GetModuleHandleW(nullptr),nullptr);
    if(!control)throw std::runtime_error("Could not create a UI control.");
    SendMessageW(control,WM_SETFONT,reinterpret_cast<WPARAM>(GetStockObject(DEFAULT_GUI_FONT)),TRUE);return control;
}
bool MainWindow::create(HINSTANCE instance){
    WNDCLASSEXW klass{};klass.cbSize=sizeof klass;klass.hInstance=instance;klass.lpfnWndProc=procedure;klass.lpszClassName=L"HistoricalTrainerIntegration";
    klass.hCursor=LoadCursorW(nullptr,IDC_ARROW);klass.hbrBackground=nullptr;
    klass.hIcon=LoadIconW(instance,MAKEINTRESOURCEW(IDI_MCST3RX_RACE_CONTROL));
    klass.hIconSm=static_cast<HICON>(LoadImageW(instance,MAKEINTRESOURCEW(IDI_MCST3RX_RACE_CONTROL),IMAGE_ICON,GetSystemMetrics(SM_CXSMICON),GetSystemMetrics(SM_CYSMICON),LR_SHARED));
    if(!RegisterClassExW(&klass))return false;
    dpi=GetDpiForSystem();RECT rect=fixedFrame(dpi);
    int width=rect.right-rect.left,height=rect.bottom-rect.top,x=CW_USEDEFAULT,y=CW_USEDEFAULT;
    MONITORINFO monitor{};monitor.cbSize=sizeof monitor;
    if(GetMonitorInfoW(MonitorFromPoint(POINT{0,0},MONITOR_DEFAULTTOPRIMARY),&monitor)){
        auto work=monitor.rcWork;
        x=work.left+std::max(0L,(work.right-work.left-width)/2);y=work.top+std::max(0L,(work.bottom-work.top-height)/2);
    }
    window=CreateWindowExW(0,klass.lpszClassName,L"MCST3RX Race Control",WindowStyle,x,y,width,height,nullptr,nullptr,instance,this);
    return window!=nullptr;
}
void MainWindow::build(){
    building=true;
    dpi=GetDpiForWindow(window);background=CreateSolidBrush(theme::Background);surface=CreateSolidBrush(theme::Surface);field=CreateSolidBrush(theme::Field);
    BOOL dark=TRUE;(void)DwmSetWindowAttribute(window,DWMWA_USE_IMMERSIVE_DARK_MODE,&dark,sizeof dark);
    connectButton=child(window,L"BUTTON",L"Connect",BS_OWNERDRAW|WS_TABSTOP,10);
    stopButton=child(window,L"BUTTON",L"Disconnect / restore",BS_OWNERDRAW|WS_TABSTOP,11);
    mute=child(window,L"BUTTON",L"Mute",BS_AUTOCHECKBOX|WS_TABSTOP,12);SendMessageW(mute,BM_SETCHECK,BST_CHECKED,0);
    hotkeysBox=child(window,L"BUTTON",L"Global hotkeys",BS_AUTOCHECKBOX|WS_TABSTOP,13);SendMessageW(hotkeysBox,BM_SETCHECK,BST_CHECKED,0);
    SetWindowTheme(mute,L"",L"");SetWindowTheme(hotkeysBox,L"",L"");
    for(auto check:{mute,hotkeysBox}){auto original=GetWindowLongPtrW(check,GWLP_WNDPROC);SetPropW(check,L"MCST3RX.OriginalPaintProc",reinterpret_cast<HANDLE>(original));SetWindowLongPtrW(check,GWLP_WNDPROC,reinterpret_cast<LONG_PTR>(checkboxPaint));}
    child(window,L"STATIC",L"Enter a value and enable the option, or use its assigned hotkey.",0,14);
    child(window,L"STATIC",L"MCST3RX Race Control",SS_OWNERDRAW,24);
    child(window,L"STATIC",L"19 OPTIONS / NUMPAD HOTKEYS / LIVE VALUE EDITORS",0,25);
    child(window,L"STATIC",L"GAME STATUS",0,26);child(window,L"STATIC",L"Not Connected",SS_OWNERDRAW,27);
    const wchar_t* groups[]={L"CAREER",L"VEHICLE CONDITION",L"HANDLING",L"RACE TIMING",L"OPPONENTS"};
    for(unsigned i=0;i<5;++i)groupLabels[i]=child(window,L"STATIC",groups[i],SS_OWNERDRAW,30+static_cast<int>(i));
    for(const auto& option:historical::Options){unsigned i=option.number-1;
        numbers[i]=child(window,L"STATIC",std::to_wstring(option.number),0,400+static_cast<int>(i));
        optionButtons[i]=child(window,L"BUTTON",wide(option.caption),BS_OWNERDRAW|WS_TABSTOP,100+static_cast<int>(i));
        keyLabels[i]=child(window,L"STATIC",wide(option.hotkeyCaption),0,500+static_cast<int>(i));
        optionStates[i]=child(window,L"STATIC",option.toggle?L"OFF":L"READY",SS_OWNERDRAW,600+static_cast<int>(i));
    }
    for(unsigned i=19;i<20;++i){
        numbers[i]=child(window,L"STATIC",L"",0,400+static_cast<int>(i));
        optionButtons[i]=child(window,L"BUTTON",L"",BS_OWNERDRAW|WS_TABSTOP,100+static_cast<int>(i));
        keyLabels[i]=child(window,L"STATIC",L"",0,500+static_cast<int>(i));
        optionStates[i]=child(window,L"STATIC",L"VALIDATION REQ",SS_OWNERDRAW,600+static_cast<int>(i));
        for(auto c:{numbers[i],optionButtons[i],keyLabels[i],optionStates[i]})ShowWindow(c,SW_HIDE);
    }
    for(unsigned i=0;i<6;++i)numericEditors[i]=child(window,L"EDIT",L"",ES_AUTOHSCROLL|WS_TABSTOP,200+static_cast<int>(i));
    rdEditor=child(window,L"EDIT",L"9999",ES_AUTOHSCROLL|WS_TABSTOP,206);ShowWindow(rdEditor,SW_SHOW);
    status=child(window,L"STATIC",L"Ready to connect.",SS_NOTIFY|SS_ENDELLIPSIS,19);
    child(window,L"STATIC",L"Community / support",0,20);
    for(unsigned i=0;i<OfficialLinks.size();++i){const auto& link=OfficialLinks[i];linkButtons[i]=child(window,L"BUTTON",link.caption,BS_OWNERDRAW|WS_TABSTOP,static_cast<int>(link.controlId));}
    communityIcons=std::make_unique<CommunityIcons>();themeAssets=std::make_unique<ThemeAssets>();
    for(auto editor:numericEditors)SendMessageW(editor,EM_SETMARGINS,EC_LEFTMARGIN|EC_RIGHTMARGIN,MAKELPARAM(4,4));
    SendMessageW(rdEditor,EM_SETMARGINS,EC_LEFTMARGIN|EC_RIGHTMARGIN,MAKELPARAM(4,4));
    child(window,L"STATIC",L"SUPPORTED GAME",0,28);
    gameChoice=child(window,L"COMBOBOX",L"",CBS_DROPDOWNLIST|WS_TABSTOP|WS_VSCROLL,29);
    for(auto name:{L"Auto Detect",L"NASCAR 25",L"NASCAR 26"})SendMessageW(gameChoice,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(name));
    SendMessageW(gameChoice,CB_SETCURSEL,requestedGame==26?2:requestedGame==25?1:0,0);
    fonts();
    externalLinks=std::make_unique<ExternalLinks>([this](const wchar_t* url)->std::intptr_t{
        if(smoke){mockLinkRequests.emplace_back(url);return 33;}
        return reinterpret_cast<std::intptr_t>(ShellExecuteW(window,L"open",url,nullptr,nullptr,SW_SHOWNORMAL));
    });
    scheduler=std::make_unique<Scheduler>([]{return static_cast<std::uint64_t>(GetTickCount64());});
    if(smoke)memory=std::make_unique<MockProcessMemory>();else{
        wchar_t exe[32768]{};GetModuleFileNameW(nullptr,exe,32768);
        auto path=std::filesystem::path(exe).parent_path()/("runtime-memory-"+std::to_string(GetCurrentProcessId())+".jsonl");
        memory=std::make_unique<RuntimeAudit>(makeWindowsProcessMemory(),path);
    }
    hotkeys=std::make_unique<HotkeyManager>([this](unsigned id,unsigned mods,unsigned vk){return smoke&&!nativeHotkeyTest?true:RegisterHotKey(window,static_cast<int>(id),mods,vk)!=FALSE;},[this](unsigned id){if(!smoke||nativeHotkeyTest)UnregisterHotKey(window,static_cast<int>(id));});
    ViewCallbacks view;
    view.editor=[this](unsigned field,const std::string& value){if(field==0x508)SetWindowTextW(rdEditor,wide(value).c_str());for(unsigned i=0;i<6;++i)if(historical::Editors[i].formField==field)SetWindowTextW(numericEditors[i],wide(value).c_str());};
    view.hotkey=[this](unsigned id,unsigned mods,unsigned vk){bool ok=hotkeys->install(id,mods,vk);memory->auditEvent("hotkey_registration option="+std::to_string(id+1)+" vk="+std::to_string(vk)+" success="+(ok?"true":"false"));return ok;};
    view.option=[this](unsigned number,bool on){bool toggle=historical::Options.at(number-1).toggle;SetWindowTextW(optionStates.at(number-1),toggle?(on?L"ON":L"OFF"):(on?L"SENT":L"READY"));InvalidateRect(optionStates.at(number-1),nullptr,FALSE);InvalidateRect(optionButtons.at(number-1),nullptr,FALSE);};
    sounds=std::make_unique<SoundFeedback>([this](bool on){if(smoke){mockSounds.push_back(on);return true;}return playFeedbackTone(on);});
    // The unchanged core emits this callback only after a verified action,
    // and suppresses it when its existing mute flag is set.
    view.beep=[this](bool on,bool){sounds->confirmed(on);};
    controller=std::make_unique<AppController>(*memory,*scheduler,Behavior::SafeIntegration,std::move(view));
    hotkeys->setCount(19);controller->initializeView();controller->setMute(true);building=false;
    layout();refresh();SetTimer(window,1,15,nullptr);SetTimer(window,2,600,nullptr);
    memory->auditEvent("UI_ready controls=19 editors=7 state=disconnected");
    if(requestedGame==26)switchGame(true);
    else for(unsigned i=0;i<19;++i)SetWindowTextW(numbers[i],std::to_wstring(i==18?4:i>=3?i+2:i+1).c_str());
    if(!smoke)SetWindowTextW(window,L"MCST3RX Race Control / FINAL CANDIDATE / LIVE ACCEPTANCE REQUIRED");
}
void MainWindow::fonts(){
    for(auto f:{bodyFont,boldFont,titleFont})if(f)DeleteObject(f);
    auto make=[this](int points,int weight){return CreateFontW(-MulDiv(points,static_cast<int>(dpi),72),0,0,0,weight,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");};
    bodyFont=make(9,FW_NORMAL);boldFont=make(9,FW_SEMIBOLD);titleFont=make(18,FW_SEMIBOLD);
    for(HWND item=GetWindow(window,GW_CHILD);item;item=GetWindow(item,GW_HWNDNEXT))SendMessageW(item,WM_SETFONT,reinterpret_cast<WPARAM>(bodyFont),FALSE);
    SendMessageW(GetDlgItem(window,24),WM_SETFONT,reinterpret_cast<WPARAM>(titleFont),FALSE);
    for(auto label:groupLabels)SendMessageW(label,WM_SETFONT,reinterpret_cast<WPARAM>(boldFont),FALSE);
}
void MainWindow::layout(){
    RECT client{};GetClientRect(window,&client);int w=MulDiv(client.right,96,static_cast<int>(dpi)),h=MulDiv(client.bottom,96,static_cast<int>(dpi));
    auto move=[this](HWND control,int x,int y,int width,int height){
        if(nascar26)SetWindowPos(control,nullptr,theme::px(x,dpi),theme::px(y,dpi),theme::px(width,dpi),theme::px(height,dpi),SWP_NOZORDER|SWP_NOACTIVATE|SWP_NOREDRAW|SWP_NOCOPYBITS);
        else MoveWindow(control,theme::px(x,dpi),theme::px(y,dpi),theme::px(width,dpi),theme::px(height,dpi),TRUE);
    };
    move(GetDlgItem(window,24),24,12,390,65);move(GetDlgItem(window,25),25,101,540,18);
    move(GetDlgItem(window,28),600,101,124,18);move(gameChoice,738,96,318,190);
    move(GetDlgItem(window,26),24,139,90,18);move(GetDlgItem(window,27),120,136,220,24);
    move(connectButton,w-690,132,132,30);move(stopButton,w-550,132,168,30);
    move(mute,w-350,135,75,24);move(hotkeysBox,w-265,135,150,24);
    int column=(w-64)/2,row=28;
    auto group=[&](unsigned g,int x,int y,std::initializer_list<unsigned> options){
        int height=22+static_cast<int>(options.size())*row;
        panels[g]={theme::px(x,dpi),theme::px(y,dpi),theme::px(x+column,dpi),theme::px(y+height+4,dpi)};
        move(groupLabels[g],x+12,y+3,column-24,22);
        unsigned index=0;
        for(unsigned number:options){unsigned i=number-1;int top=y+22+static_cast<int>(index++)*row;
            int labelWidth=column-236,key=x+column-196,value=x+column-144,state=x+column-62;
            move(numbers[i],x+10,top+6,21,20);move(optionButtons[i],x+32,top+2,labelWidth,row-4);
            move(keyLabels[i],key,top+6,50,20);move(optionStates[i],state,top+3,52,row-6);
            // Compact status vocabulary; full Experimental label for the implemented lap row.
            if(nascar26&&number==18){move(optionButtons[i],x+32,top+2,column-292,row-4);move(keyLabels[i],x+column-248,top+6,50,20);value=x+column-196;move(optionStates[i],x+column-112,top+3,102,row-6);}
            else if(nascar26){move(optionButtons[i],x+32,top+2,labelWidth-52,row-4);move(keyLabels[i],key-52,top+6,50,20);value-=52;move(optionStates[i],state-52,top+3,104,row-6);}
            if(nascar26&&n26catalog::gated(number))move(optionStates[i],state-124,top+3,176,row-6);
            if(number==19){move(rdEditor,value,top+4,74,row-8);}
            for(unsigned e=0;e<6;++e)if(i<18&&historical::Editors[e].slot==historical::Options[i].slot)move(numericEditors[e],value,top+4,74,row-8);
        }
        return y+height+16;
    };
    ShowWindow(rdEditor,SW_SHOW);
    if(nascar26){
        int y=group(0,24,174,{1,2,3,19});group(1,24,y,{4,5,6,7,8,9});
        int x=40+column;y=group(2,x,174,{10,11,20});y=group(3,x,y,{12,13});group(4,x,y,{14,15,16,17,18});
    }else{
        int y=group(0,24,174,{1,2,3,19});group(1,24,y,{4,5,6,7,8,9});
        int x=40+column;y=group(2,x,174,{10,11,15,16,17});y=group(3,x,y,{12,13,18});group(4,x,y,{14});
    }
    move(GetDlgItem(window,14),24,h-84,w-48,16);
    move(status,24,h-63,w-48,16);
    move(GetDlgItem(window,20),166,h-27,150,18);
    int linkWidth=132;for(unsigned i=0;i<4;++i)move(linkButtons[i],330+static_cast<int>(i)*(linkWidth+8),h-38,linkWidth,30);
    InvalidateRect(window,nullptr,TRUE);
    // N26 relocates the old N25 section headers across action rows. Repaint the
    // entire child tree after all moves; parent-only invalidation preserves
    // copied pixels inside WS_CLIPCHILDREN controls during the game switch.
    if(nascar26)RedrawWindow(window,nullptr,nullptr,RDW_INVALIDATE|RDW_ERASE|RDW_ALLCHILDREN|RDW_UPDATENOW);
}
void MainWindow::paint(HDC dc){
    RECT r{};GetClientRect(window,&r);FillRect(dc,&r,background);
    auto asset=[&](unsigned id,int x,int y,int w,int h){bool ok=themeAssets&&themeAssets->draw(dc,id,theme::px(x,dpi),theme::px(y,dpi),theme::px(w,dpi),theme::px(h,dpi));if(smoke)themeDrawn[id]=themeDrawn[id]||ok;};
    asset(0,380,0,570,112);asset(2,24,MulDiv(r.bottom,96,static_cast<int>(dpi))-35,130,26);
    SetBkMode(dc,TRANSPARENT);SetTextColor(dc,theme::Muted);auto savedFont=SelectObject(dc,bodyFont);
    RECT slogan{theme::px(948,dpi),theme::px(18,dpi),r.right-theme::px(24,dpi),theme::px(92,dpi)};DrawTextW(dc,L"R A C E\nC O N T R O L\nYOUR WAY",-1,&slogan,DT_CENTER|DT_NOPREFIX);
    RECT brand{theme::px(927,dpi),r.bottom-theme::px(40,dpi),r.right-theme::px(16,dpi),r.bottom-theme::px(5,dpi)};DrawTextW(dc,L"RACE CONTROL\nMCST3RX",-1,&brand,DT_CENTER|DT_NOPREFIX);SelectObject(dc,savedFont);

    HPEN pen=CreatePen(PS_SOLID,1,theme::Border);auto previousPen=SelectObject(dc,pen);auto previousBrush=SelectObject(dc,surface);
    for(auto panel:panels)RoundRect(dc,panel.left,panel.top,panel.right,panel.bottom,theme::px(10,dpi),theme::px(10,dpi));
    SelectObject(dc,previousPen);SelectObject(dc,previousBrush);DeleteObject(pen);
    pen=CreatePen(PS_SOLID,1,theme::Accent);previousPen=SelectObject(dc,pen);
    for(auto panel:panels){MoveToEx(dc,panel.left+theme::px(12,dpi),panel.top,nullptr);LineTo(dc,panel.left+theme::px(68,dpi),panel.top);}
    SelectObject(dc,previousPen);DeleteObject(pen);
    RECT line{theme::px(24,dpi),r.bottom-theme::px(46,dpi),r.right-theme::px(24,dpi),r.bottom-theme::px(45,dpi)};HBRUSH separator=CreateSolidBrush(theme::Border);FillRect(dc,&line,separator);DeleteObject(separator);
    for(auto editor:numericEditors)if(editor){RECT box{};GetWindowRect(editor,&box);MapWindowPoints(nullptr,window,reinterpret_cast<POINT*>(&box),2);InflateRect(&box,theme::px(2,dpi),theme::px(2,dpi));
        auto border=CreatePen(PS_SOLID,theme::px(1,dpi),GetFocus()==editor?theme::Accent:theme::Border);auto oldPen=SelectObject(dc,border);auto oldBrush=SelectObject(dc,GetStockObject(NULL_BRUSH));RoundRect(dc,box.left,box.top,box.right,box.bottom,theme::px(5,dpi),theme::px(5,dpi));SelectObject(dc,oldPen);SelectObject(dc,oldBrush);DeleteObject(border);
    }
}
void MainWindow::drawControl(const DRAWITEMSTRUCT& item){
    int id=static_cast<int>(item.CtlID);HDC dc=item.hDC;RECT r=item.rcItem;
    if(id==24){FillRect(dc,&r,background);bool ok=themeAssets&&themeAssets->draw(dc,1,0,0,r.right,r.bottom);if(smoke)themeDrawn[1]=themeDrawn[1]||ok;return;}
    if(id==27||(id>=30&&id<=34)||id==12||id==13){
        bool section=id>=30&&id<=34;FillRect(dc,&r,section?surface:background);auto old=SelectObject(dc,section?boldFont:bodyFont);SetBkMode(dc,TRANSPARENT);SetTextColor(dc,section?theme::Text:theme::Muted);
        if(section){unsigned index=3+id-30;bool ok=themeAssets&&themeAssets->draw(dc,index,0,0,theme::px(20,dpi),theme::px(20,dpi));if(smoke)themeDrawn[index]=themeDrawn[index]||ok;r.left+=theme::px(30,dpi);}
        else if(id==27){COLORREF color=(nascar26?(readOnlyMode?readOnlySession.snapshot().verified:(n26integration&&n26integration->connected())):(controller&&controller->state()==State::Ready))?RGB(0,230,90):RGB(255,55,70);if(!statusFlashBright)color=RGB(GetRValue(color)/2,GetGValue(color)/2,GetBValue(color)/2);SetTextColor(dc,color);}
        else {bool checked=SendMessageW(item.hwndItem,BM_GETCHECK,0,0)==BST_CHECKED;RECT box{0,theme::px(4,dpi),theme::px(14,dpi),theme::px(18,dpi)};auto brush=CreateSolidBrush(checked?theme::Accent:theme::Field);FillRect(dc,&box,brush);DeleteObject(brush);FrameRect(dc,&box,GetSysColorBrush(COLOR_GRAYTEXT));if(checked){auto pen=CreatePen(PS_SOLID,theme::px(2,dpi),theme::Text);auto prev=SelectObject(dc,pen);MoveToEx(dc,theme::px(3,dpi),theme::px(10,dpi),nullptr);LineTo(dc,theme::px(6,dpi),theme::px(14,dpi));LineTo(dc,theme::px(12,dpi),theme::px(7,dpi));SelectObject(dc,prev);DeleteObject(pen);}r.left+=theme::px(22,dpi);}
        auto label=wide(text(item.hwndItem));DrawTextW(dc,label.c_str(),-1,&r,DT_SINGLELINE|DT_VCENTER|DT_NOPREFIX);if(item.itemState&ODS_FOCUS)DrawFocusRect(dc,&r);SelectObject(dc,old);return;
    }
    bool option=id>=100&&id<(nascar26?120:119),badge=id>=600&&id<(nascar26?620:619);
    FillRect(dc,&r,(option||badge)?surface:background);
    bool active=(option||badge)&&(nascar26?active26(static_cast<unsigned>(id-(option?99:599))):(controller&&controller->active(static_cast<unsigned>(id-(option?99:599)))));
    bool readyBadge=badge&&!nascar26&&!historical::Options.at(static_cast<unsigned>(id-600)).toggle;
    COLORREF fill=badge?(readyBadge?theme::Ready:active?theme::AccentDark:theme::Field):id==10?theme::Success:theme::Surface;
    COLORREF ink=id==10?theme::Background:active?theme::Success:option?theme::Muted:theme::Text;
    if(!IsWindowEnabled(item.hwndItem)){ink=theme::Disabled;if(id==10)fill=theme::Surface;}
    if(item.itemState&ODS_SELECTED)fill=theme::AccentDark;
    HBRUSH brush=CreateSolidBrush(fill);HPEN pen=CreatePen(PS_SOLID,1,(item.itemState&ODS_FOCUS)?theme::Accent:badge||!option?theme::Border:fill);
    auto oldBrush=SelectObject(dc,brush);auto oldPen=SelectObject(dc,pen);RoundRect(dc,r.left,r.top,r.right,r.bottom,theme::px((badge&&!readyBadge)||ExternalLinks::find(static_cast<unsigned>(id))?24:7,dpi),theme::px((badge&&!readyBadge)||ExternalLinks::find(static_cast<unsigned>(id))?24:7,dpi));
    SelectObject(dc,oldBrush);SelectObject(dc,oldPen);DeleteObject(brush);DeleteObject(pen);
    auto font=SelectObject(dc,option?bodyFont:boldFont);SetBkMode(dc,TRANSPARENT);SetTextColor(dc,ink);
    r.left+=theme::px(option?4:6,dpi);r.right-=theme::px(4,dpi);
    auto link=ExternalLinks::find(static_cast<unsigned>(id));
    if(link){unsigned index=0;while(index<OfficialLinks.size()&&OfficialLinks[index].controlId!=static_cast<unsigned>(id))++index;
        int size=theme::px(20,dpi),left=item.rcItem.left+theme::px(12,dpi),top=(item.rcItem.bottom-size)/2;
        bool drawn=communityIcons&&communityIcons->draw(dc,index,left,top,size);if(smoke&&index<4)iconDrawn[index]=iconDrawn[index]||drawn;
        r.left=left+size+theme::px(8,dpi);
    }
    auto caption=wide(text(item.hwndItem));DrawTextW(dc,caption.c_str(),-1,&r,DT_SINGLELINE|DT_VCENTER|DT_NOPREFIX|((option||link)?DT_LEFT:DT_CENTER));
    if(item.itemState&ODS_FOCUS){InflateRect(&r,-2,-2);DrawFocusRect(dc,&r);}SelectObject(dc,font);
}
void MainWindow::refresh(){
    if(nascar26){refresh26();return;}
    if(!controller)return;
    State state=controller->state();bool ready=state==State::Ready;
    for(HWND button:optionButtons)EnableWindow(button,ready);
    EnableWindow(gameChoice,state==State::Disconnected||state==State::Stopped);
    EnableWindow(connectButton,state==State::Disconnected||state==State::Stopped||state==State::Faulted);
    const wchar_t* label=smoke?(ready?L"ON":L"OFF"):L"OFF";
    if(wide(text(GetDlgItem(window,27)))!=label)SetWindowTextW(GetDlgItem(window,27),label);
    std::string value=devMessage.empty()?controller->errors.latest():devMessage;if(value.empty())value=ready?"Connected. Choose a feature or use its displayed hotkey.":"Start the game, then select Connect.";
    publishStatus(value,state==State::Faulted);
}
void MainWindow::command(WPARAM value){
    if(building||!controller)return;unsigned id=LOWORD(value),notification=HIWORD(value);
    if(id==29&&notification==CBN_SELCHANGE){requestedGame=static_cast<int>(SendMessageW(gameChoice,CB_GETCURSEL,0,0));requestedGame=requestedGame==2?26:requestedGame==1?25:0;switchGame(requestedGame==26);return;}
    if(id==206&&notification==EN_CHANGE){
        if(!nascar26)controller->setEditor(0x508,text(rdEditor));
        return; // N26 reads its RD editor through its existing separate route.
    }
    if(id>=200&&id<206&&notification==EN_CHANGE){if(nascar26)return;auto i=id-200;controller->setEditor(historical::Editors[i].formField,text(numericEditors[i]));return;}
    if(id>=200&&id<207&&notification==EN_SETFOCUS){editorFocused=true;configureHotkeys(false);return;}
    if(id>=200&&id<207&&notification==EN_KILLFOCUS){editorFocused=false;configureHotkeys(SendMessageW(hotkeysBox,BM_GETCHECK,0,0)==BST_CHECKED);return;}
    if(id==19&&notification==STN_CLICKED){if(!smoke)MessageBoxW(window,wide(lastStatus).c_str(),L"Status details",MB_OK|MB_ICONINFORMATION);return;}
    if(notification!=BN_CLICKED)return;
    if(ExternalLinks::find(id)){
        if(!externalLinks->open(id)&&!smoke)MessageBoxW(window,L"Windows could not open this link. Check your default browser.",L"Link could not be opened",MB_OK|MB_ICONINFORMATION);
        return; // Community links never enter trainer option dispatch.
    }
    if(id==10)connectSelected();
    else if(id==11)stopSelected();
    else if(id==12&&!nascar26)controller->setMute(SendMessageW(mute,BM_GETCHECK,0,0)==BST_CHECKED);
    else if(id==13)configureHotkeys(SendMessageW(hotkeysBox,BM_GETCHECK,0,0)==BST_CHECKED);
    else if(id>=100&&id<(nascar26?120u:119u))featureAction(id-100+1);
    refresh();
}
void MainWindow::configureHotkeys(bool enabled){
    if(!enabled||editorFocused){hotkeys->clear();return;}
    if(nascar26){
        for(const auto& d:n26catalog::Options)if(!hotkeys->install(d.id-1,0x4000,d.key))devMessage="HOTKEY CONFLICT: "+std::string(d.keyName)+". Use its button.";
        return;
    }
    for(const auto& option:historical::Options)if(!hotkeys->install(option.number-1,0x4000,option.virtualKey)){
        if(nascar26)devMessage="HOTKEY CONFLICT: "+std::string(option.hotkeyCaption)+" could not be registered. Use its button.";
        else controller->errors.report(ErrorCode::HotkeyConflict,"A default global hotkey could not be registered. Use its option button.");
    }
}
LRESULT CALLBACK MainWindow::procedure(HWND window,UINT message,WPARAM wparam,LPARAM lparam){
    MainWindow* self=reinterpret_cast<MainWindow*>(GetWindowLongPtrW(window,GWLP_USERDATA));
    if(message==WM_NCCREATE){self=static_cast<MainWindow*>(reinterpret_cast<CREATESTRUCTW*>(lparam)->lpCreateParams);self->window=window;SetWindowLongPtrW(window,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(self));}
    if(!self)return DefWindowProcW(window,message,wparam,lparam);
    try{
        switch(message){
        case WM_CREATE:self->build();return 0;
        case WM_ERASEBKGND:if(self->background){self->paint(reinterpret_cast<HDC>(wparam));return 1;}break;
        case WM_PAINT:{PAINTSTRUCT ps{};auto dc=BeginPaint(window,&ps);if(self->background)self->paint(dc);EndPaint(window,&ps);return 0;}
        case WM_PRINTCLIENT:if(self->background){self->paint(reinterpret_cast<HDC>(wparam));return 0;}break;
        case WM_DRAWITEM:self->drawControl(*reinterpret_cast<DRAWITEMSTRUCT*>(lparam));return TRUE;
        case WM_CTLCOLORSTATIC:case WM_CTLCOLOREDIT:case WM_CTLCOLORBTN:{
            auto dc=reinterpret_cast<HDC>(wparam);int id=GetDlgCtrlID(reinterpret_cast<HWND>(lparam));
            bool entry=message==WM_CTLCOLOREDIT;bool inPanel=(id>=30&&id<=34)||(id>=400&&id<620);
            SetTextColor(dc,id==27?theme::Accent:entry?theme::Text:theme::Muted);SetBkColor(dc,entry?theme::Field:inPanel?theme::Surface:theme::Background);
            return reinterpret_cast<LRESULT>(entry?self->field:inPanel?self->surface:self->background);}
        case WM_DPICHANGED:{self->dpi=HIWORD(wparam);self->fonts();auto r=reinterpret_cast<RECT*>(lparam);SetWindowPos(window,nullptr,r->left,r->top,fixedFrame(self->dpi).right-fixedFrame(self->dpi).left,fixedFrame(self->dpi).bottom-fixedFrame(self->dpi).top,SWP_NOZORDER|SWP_NOACTIVATE);self->layout();return 0;}
        case WM_SIZE:if(self->controller)self->layout();return 0;
        case WM_GETMINMAXINFO:{if(self->smoke&&self->previewSizing)break;auto info=reinterpret_cast<MINMAXINFO*>(lparam);auto r=fixedFrame(self->dpi);info->ptMinTrackSize=info->ptMaxTrackSize={r.right-r.left,r.bottom-r.top};return 0;}
        case WM_SYSCOMMAND:if((wparam&0xfff0)==SC_MAXIMIZE||(wparam&0xfff0)==SC_SIZE)return 0;break;
        case WM_COMMAND:self->command(wparam);if(!self->nascar26)InvalidateRect(window,nullptr,FALSE);return 0;
        case WM_HOTKEY:
            if(lparam){auto id=HotkeyManager::optionForMessage(static_cast<std::int64_t>(wparam),self->nascar26?20:19);if(!id)return 0;auto key=self->nascar26?n26catalog::byId(*id)->key:historical::Options[*id-1].virtualKey;if(HIWORD(lparam)!=key)return 0;}
            self->hotkeyAction(wparam);return 0;
        case WM_TIMER:if(wparam==2){self->statusFlashBright=!self->statusFlashBright;InvalidateRect(GetDlgItem(window,27),nullptr,FALSE);return 0;}if(self->nascar26){
            if(self->readOnlyMode){self->refreshReadOnly();return 0;}
            if(self->batchSession){auto prior=self->batchSession->status;self->batchSession->poll();if(prior!=self->batchSession->status)self->devMessage=self->batchSession->status;}
            if(self->visitSession){auto prior=self->visitSession->status;self->visitSession->poll();if(prior!=self->visitSession->status)self->devMessage=self->visitSession->status;}
            if(self->vehicleSession){auto prior=self->vehicleSession->status;self->vehicleSession->poll();if(prior!=self->vehicleSession->status)self->devMessage=self->vehicleSession->status;}
            self->confirmPendingVehicle();
            if(self->fuelLifecycle){auto prior=self->fuelLifecycle->status;self->fuelLifecycle->poll();if(prior!=self->fuelLifecycle->status)self->devMessage=self->fuelLifecycle->status;}
            if(self->careerSession){auto prior=self->careerSession->status;self->careerSession->poll();if(prior!=self->careerSession->status)self->devMessage=self->careerSession->status;}
            if(self->n26integration){auto prior=self->n26integration->status;self->n26integration->pump();if(prior!=self->n26integration->status){self->devMessage=self->n26integration->status;if(self->n26integration->dirty())self->devStates[17]="FAILED";}}
            self->refresh();
        }else if(self->controller){self->controller->pump();self->refresh();}return 0;
        case WM_CONTEXTMENU:self->recordResult(reinterpret_cast<HWND>(wparam),lparam);return 0;
        case WM_CLOSE:if(!self->stopSelected()){self->refresh();return 0;}DestroyWindow(window);return 0;
        case WM_DESTROY:KillTimer(window,1);KillTimer(window,2);if(self->hotkeys)self->hotkeys->clear();PostQuitMessage(0);return 0;
        }
    }catch(const std::exception& e){++self->uiExceptions;if(self->nascar26)self->devMessage=std::string("FAILED: ")+e.what();else if(self->controller)self->controller->errors.report(ErrorCode::Internal,e.what(),true);if(message==WM_CREATE)return -1;self->refresh();return 0;}
    return DefWindowProcW(window,message,wparam,lparam);
}
bool MainWindow::saveMockPreview(const std::wstring& path){
    if(!smoke)return false; // Render only our offscreen mock window; never capture a desktop.
    // Single-line native EDIT controls require a visible parent to print.
    // This mock-only tool window stays offscreen and never takes focus.
    SetWindowLongPtrW(window,GWL_EXSTYLE,GetWindowLongPtrW(window,GWL_EXSTYLE)|WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE);
    SetWindowPos(window,nullptr,-32000,-32000,0,0,SWP_NOSIZE|SWP_NOZORDER|SWP_NOACTIVATE|SWP_SHOWWINDOW);UpdateWindow(window);
    RECT r{};GetClientRect(window,&r);HDC screen=GetDC(window),dc=CreateCompatibleDC(screen);
    BITMAPINFO info{};info.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);info.bmiHeader.biWidth=r.right;info.bmiHeader.biHeight=-r.bottom;
    info.bmiHeader.biPlanes=1;info.bmiHeader.biBitCount=32;info.bmiHeader.biCompression=BI_RGB;
    void* pixels=nullptr;HBITMAP bitmap=CreateDIBSection(screen,&info,DIB_RGB_COLORS,&pixels,nullptr,0);ReleaseDC(window,screen);
    if(!bitmap||!dc){if(bitmap)DeleteObject(bitmap);if(dc)DeleteDC(dc);return false;}
    auto old=SelectObject(dc,bitmap);paint(dc);
    for(HWND control=GetWindow(window,GW_CHILD);control;control=GetWindow(control,GW_HWNDNEXT)){
        RECT box{};GetWindowRect(control,&box);MapWindowPoints(nullptr,window,reinterpret_cast<POINT*>(&box),2);
        int saved=SaveDC(dc);SetViewportOrgEx(dc,box.left,box.top,nullptr);IntersectClipRect(dc,0,0,box.right-box.left,box.bottom-box.top);
        SendMessageW(control,WM_PRINT,reinterpret_cast<WPARAM>(dc),PRF_CLIENT|PRF_NONCLIENT|PRF_ERASEBKGND);
        int id=GetDlgCtrlID(control);if(id>=200&&id<207)SendMessageW(control,WM_PRINTCLIENT,reinterpret_cast<WPARAM>(dc),PRF_CLIENT|PRF_ERASEBKGND);
        RestoreDC(dc,saved);
    }
    GdiFlush();BITMAPFILEHEADER header{};header.bfType=0x4d42;header.bfOffBits=sizeof header+sizeof(BITMAPINFOHEADER);
    auto size=static_cast<DWORD>(r.right*r.bottom*4);header.bfSize=header.bfOffBits+size;
    std::ofstream out{std::filesystem::path(path),std::ios::binary};out.write(reinterpret_cast<const char*>(&header),sizeof header);
    out.write(reinterpret_cast<const char*>(&info.bmiHeader),sizeof info.bmiHeader);out.write(static_cast<const char*>(pixels),size);
    bool ok=out.good();SelectObject(dc,old);DeleteObject(bitmap);DeleteDC(dc);return ok;
}
bool MainWindow::mockSmokeTest(const std::wstring& path){
    if(!smoke||!memory->mock()||windowsBackendInstances()!=0)return false;
    unsigned captions=0,keys=0,editorsCount=0,actions=0;
    bool cleanupCopy=text(GetDlgItem(window,14))=="Enter a value and enable the option, or use its assigned hotkey."&&text(status)=="Live gameplay features are not yet enabled.";
    auto style=GetWindowLongPtrW(window,GWL_STYLE);
    bool fixed=(style&(WS_THICKFRAME|WS_MAXIMIZEBOX))==0&&(style&WS_MINIMIZEBOX)&&(style&WS_SYSMENU)&&(style&WS_CAPTION);
    SendMessageW(window,WM_SYSCOMMAND,SC_MAXIMIZE,0);fixed=fixed&&!IsZoomed(window);
    MINMAXINFO track{};SendMessageW(window,WM_GETMINMAXINFO,0,reinterpret_cast<LPARAM>(&track));fixed=fixed&&track.ptMinTrackSize.x==track.ptMaxTrackSize.x&&track.ptMinTrackSize.y==track.ptMaxTrackSize.y;
    wchar_t statusClass[32]{};GetClassNameW(status,statusClass,32);bool compactStatus=std::wstring(statusClass)==L"Static";
    bool appIcon=GetClassLongPtrW(window,GCLP_HICON)!=0&&GetClassLongPtrW(window,GCLP_HICONSM)!=0;

    bool brandTitle=text(window)=="MCST3RX Race Control"&&text(GetDlgItem(window,24))=="MCST3RX Race Control";
    bool brandSubtitle=text(GetDlgItem(window,25))=="19 OPTIONS / NUMPAD HOTKEYS / LIVE VALUE EDITORS";
    bool brandFooter=text(linkButtons[0])=="YouTube"&&text(linkButtons[1])=="Ko-fi"&&text(linkButtons[2])=="Discord"&&text(linkButtons[3])=="GitHub";
    bool localStartup=controller->state()==State::Disconnected&&mockLinkRequests.empty();
    for(const auto& link:OfficialLinks)SendMessageW(window,WM_COMMAND,MAKEWPARAM(link.controlId,BN_CLICKED),0);
    bool linksValid=mockLinkRequests==std::vector<std::wstring>{L"https://www.youtube.com/@mcst3rx",L"https://ko-fi.com/mcst3rx",L"https://discord.gg/TyVaFfSsnT",L"https://github.com/mcst3rx"};
    bool linksIsolated=controller->state()==State::Disconnected&&static_cast<MockProcessMemory*>(memory.get())->writes.empty();
    bool nativeChecks=true;
    for(auto check:{mute,hotkeysBox}){
        SendMessageW(check,BM_CLICK,0,0);nativeChecks=nativeChecks&&SendMessageW(check,BM_GETCHECK,0,0)==BST_UNCHECKED;
        if(check==hotkeysBox)for(unsigned i=0;i<19;++i)nativeChecks=nativeChecks&&!hotkeys->registered(i);
        SendMessageW(check,BM_CLICK,0,0);nativeChecks=nativeChecks&&SendMessageW(check,BM_GETCHECK,0,0)==BST_CHECKED;
        if(check==hotkeysBox)for(unsigned i=0;i<19;++i)nativeChecks=nativeChecks&&hotkeys->registered(i);
    }
    for(unsigned i=0;i<19;++i){if(text(optionButtons[i])==historical::Options[i].caption)++captions;if(hotkeys->registered(i))++keys;}
    for(unsigned i=0;i<6;++i)if(text(numericEditors[i])==historical::Editors[i].initialText)++editorsCount;
    if(text(rdEditor)=="9999")++editorsCount;
    SendMessageW(window,WM_COMMAND,MAKEWPARAM(200,EN_SETFOCUS),0);
    bool focusSuspended=true;for(unsigned i=0;i<19;++i)if(hotkeys->registered(i))focusSuspended=false;
    SendMessageW(window,WM_COMMAND,MAKEWPARAM(200,EN_KILLFOCUS),0);
    for(unsigned i=0;i<19;++i)if(!hotkeys->registered(i))focusSuspended=false;
    SendMessageW(window,WM_COMMAND,MAKEWPARAM(10,BN_CLICKED),0);
    // Exercise the real EDIT control notification, not controller.setEditor directly.
    auto& rdMock=*static_cast<MockProcessMemory*>(memory.get());
    SetWindowTextW(rdEditor,L"9998");SendMessageW(window,WM_COMMAND,MAKEWPARAM(118,BN_CLICKED),0);
    {auto until=GetTickCount64()+5000;while(controller->state()==State::Initializing&&GetTickCount64()<until){controller->pump();Sleep(1);}}
    auto rdCave=controller->engine().T[11];
    bool rdUi=rdCave&&rdMock.word(rdCave+0x3b)==9998&&rdMock.word(rdCave+0x37)==1;
    SetWindowTextW(rdEditor,L"12345");
    {auto until=GetTickCount64()+1150;while(GetTickCount64()<until){controller->pump();Sleep(1);}}
    rdUi=rdUi&&rdMock.word(rdCave+0x3b)==12345;
    SendMessageW(window,WM_COMMAND,MAKEWPARAM(118,BN_CLICKED),0);
    SetWindowTextW(rdEditor,L"54321");SendMessageW(window,WM_HOTKEY,18,MAKELPARAM(0x4000,0x63));
    rdUi=rdUi&&rdMock.word(rdCave+0x3b)==54321&&rdMock.word(rdCave+0x37)==1;
    SendMessageW(window,WM_COMMAND,MAKEWPARAM(118,BN_CLICKED),0);
    auto beforeBad=rdMock.writes.size();SetWindowTextW(rdEditor,L"invalid");SendMessageW(window,WM_COMMAND,MAKEWPARAM(118,BN_CLICKED),0);
    rdUi=rdUi&&rdMock.writes.size()==beforeBad&&rdMock.word(rdCave+0x37)==0;
    SetWindowTextW(rdEditor,L"9999");
    for(unsigned i=0;i<19;++i){
        SendMessageW(window,WM_COMMAND,MAKEWPARAM(100+i,BN_CLICKED),0);
        auto deadline=GetTickCount64()+5000;
        while(controller->state()==State::Initializing && GetTickCount64()<deadline){controller->pump();Sleep(1);}
        if(controller->engine().T[historical::Options[i].slot]>0)++actions;
    }
    auto settle=[this]{auto until=GetTickCount64()+550;while(GetTickCount64()<until){controller->pump();Sleep(1);}};
    settle();bool muteDefault=mockSounds.empty();unsigned routeParity=0;
    SendMessageW(mute,BM_SETCHECK,BST_UNCHECKED,0);SendMessageW(window,WM_COMMAND,MAKEWPARAM(12,BN_CLICKED),0);
    auto& mock=*static_cast<MockProcessMemory*>(memory.get());
    for(unsigned i=0;i<19;++i){
        const auto& option=historical::Options[i];auto at=controller->engine().T[option.slot]+option.flagOffset;
        mock.seed(at,historical::little32(0));mockSounds.clear();
        SendMessageW(window,WM_COMMAND,MAKEWPARAM(100+i,BN_CLICKED),0);
        bool on=controller->active(i+1);auto written=mock.word(at);
        if(option.toggle){SendMessageW(window,WM_HOTKEY,i,0);if(on&&!controller->active(i+1)&&mock.word(at)==0&&mockSounds==std::vector<bool>({true,false}))++routeParity;}
        else {settle();mock.seed(at,historical::little32(0));SendMessageW(window,WM_HOTKEY,i,0);if(on==controller->active(i+1)&&written==mock.word(at)&&mockSounds==std::vector<bool>({true,true}))++routeParity;settle();}
    }
    SendMessageW(mute,BM_SETCHECK,BST_CHECKED,0);SendMessageW(window,WM_COMMAND,MAKEWPARAM(12,BN_CLICKED),0);mockSounds.clear();
    SendMessageW(window,WM_COMMAND,MAKEWPARAM(100,BN_CLICKED),0);SendMessageW(window,WM_HOTKEY,0,0);bool mutedAgain=mockSounds.empty();
    unsigned layouts=0;bool previews=true;previewSizing=true;
    for(unsigned scale:{96u,144u,192u}){
        dpi=scale;fonts();RECT frame=fixedFrame(dpi);
        SetWindowPos(window,nullptr,0,0,frame.right-frame.left,frame.bottom-frame.top,SWP_NOMOVE|SWP_NOZORDER|SWP_NOACTIVATE);
        // Mock rendering varies content DPI on one real monitor. Measure its
        // actual non-client frame instead of assuming that monitor also changed.
        RECT actual{},outer{};GetClientRect(window,&actual);GetWindowRect(window,&outer);
        SetWindowPos(window,nullptr,0,0,outer.right-outer.left+theme::px(ClientWidth,dpi)-actual.right,outer.bottom-outer.top+theme::px(ClientHeight,dpi)-actual.bottom,SWP_NOMOVE|SWP_NOZORDER|SWP_NOACTIVATE);layout();
        bool contained=true;RECT client{};GetClientRect(window,&client);
        for(unsigned i=0;i<19;++i){RECT r{};GetWindowRect(optionButtons[i],&r);MapWindowPoints(nullptr,window,reinterpret_cast<POINT*>(&r),2);
            unsigned groups=0;for(const auto& panel:panels)if(r.left>=panel.left&&r.right<=panel.right&&r.top>=panel.top&&r.bottom<=panel.bottom)++groups;
            if(groups!=1||r.right>client.right||r.bottom>client.bottom)contained=false;
        }
        for(auto editor:std::array<HWND,7>{numericEditors[0],numericEditors[1],numericEditors[2],numericEditors[3],numericEditors[4],numericEditors[5],rdEditor}){RECT r{};GetWindowRect(editor,&r);MapWindowPoints(nullptr,window,reinterpret_cast<POINT*>(&r),2);if(r.right-r.left<theme::px(70,dpi)||r.bottom-r.top<theme::px(20,dpi)||r.right>client.right||r.bottom>client.bottom||text(editor).empty())contained=false;}
        RECT hint{};GetWindowRect(GetDlgItem(window,14),&hint);MapWindowPoints(nullptr,window,reinterpret_cast<POINT*>(&hint),2);for(auto panel:panels)if(panel.bottom+theme::px(8,dpi)>hint.top)contained=false;
        RECT previous{};GetWindowRect(GetDlgItem(window,20),&previous);
        for(auto button:linkButtons){RECT r{};GetWindowRect(button,&r);if(r.left<previous.right)contained=false;previous=r;}
        if(contained)++layouts;auto preview=std::filesystem::path(path);preview.replace_extension(std::to_wstring(scale)+L".bmp");previews=saveMockPreview(preview.wstring())&&previews;
    }
    previewSizing=false;
    bool brandIcons=communityIcons&&communityIcons->ready()&&std::all_of(iconDrawn.begin(),iconDrawn.end(),[](bool ok){return ok;});
    // Own offscreen mock window only: exercise normal shell behavior.
    SendMessageW(window,WM_NCLBUTTONDBLCLK,HTCAPTION,0);bool shellBehavior=!IsZoomed(window);
    SendMessageW(window,WM_SYSCOMMAND,SC_MINIMIZE,0);shellBehavior=shellBehavior&&IsIconic(window);
    ShowWindow(window,SW_SHOWNOACTIVATE);shellBehavior=shellBehavior&&!IsIconic(window);
    SetWindowPos(window,nullptr,-31000,-31000,0,0,SWP_NOSIZE|SWP_NOZORDER|SWP_NOACTIVATE);
    RECT moved{};GetWindowRect(window,&moved);shellBehavior=shellBehavior&&moved.left==-31000&&moved.top==-31000;
    bool clean=controller->stop();
    refresh();previewSizing=true;
    bool disconnectedPreviews=clean&&text(GetDlgItem(window,27))=="OFF"&&IsWindowEnabled(connectButton);
    for(unsigned scale:{96u,144u,192u}){
        dpi=scale;fonts();RECT actual{},outer{};GetClientRect(window,&actual);GetWindowRect(window,&outer);
        SetWindowPos(window,nullptr,0,0,outer.right-outer.left+theme::px(ClientWidth,dpi)-actual.right,outer.bottom-outer.top+theme::px(ClientHeight,dpi)-actual.bottom,SWP_NOMOVE|SWP_NOZORDER|SWP_NOACTIVATE);layout();
        auto preview=std::filesystem::path(path);preview.replace_extension(L"disconnected."+std::to_wstring(scale)+L".bmp");disconnectedPreviews=saveMockPreview(preview.wstring())&&disconnectedPreviews;
    }
    previewSizing=false;
    SendMessageW(window,WM_CLOSE,0,0);shellBehavior=shellBehavior&&!IsWindow(window);
    bool themeReady=themeAssets&&themeAssets->ready()&&std::all_of(themeDrawn.begin(),themeDrawn.end(),[](bool ok){return ok;});
    bool pass=rdUi&&uiExceptions==0&&cleanupCopy&&nativeChecks&&disconnectedPreviews&&themeReady&&shellBehavior&&fixed&&compactStatus&&appIcon&&captions==19&&keys==19&&editorsCount==7&&actions==19&&clean&&focusSuspended&&windowsBackendInstances()==0&&localStartup&&linksValid&&linksIsolated&&routeParity==19&&muteDefault&&mutedAgain&&layouts==3&&previews&&brandTitle&&brandSubtitle&&brandFooter&&brandIcons;
    std::ofstream out{std::filesystem::path(path)};
    out<<"{\"rd_editor_path\":"<<(rdUi?"true":"false")<<",\"cleanup_copy_checks\":"<<(cleanupCopy?"true":"false")<<",";
    out<<"\"native_theme_checks\":{\"eight_assets_drawn\":"<<(themeReady?"true":"false")<<",\"native_checkbox_clicks\":"<<(nativeChecks?"true":"false")<<",\"disconnected_previews\":"<<(disconnectedPreviews?"true":"false")<<"},";
    out<<"\"release_polish_checks\":{\"minimize_move_close_and_titlebar\":"<<(shellBehavior?"true":"false")<<",\"fixed_styles_and_maximize_blocked\":"<<(fixed?"true":"false")<<",\"compact_static_status\":"<<(compactStatus?"true":"false")<<",\"class_icons_loaded\":"<<(appIcon?"true":"false")<<"},";
    out<<"\"phase5_ui_checks\":{\"local_startup\":"<<(localStartup?"true":"false")<<",\"exact_links\":"<<(linksValid?"true":"false")<<",\"links_isolated_from_trainer\":"<<(linksIsolated?"true":"false")<<"},";
    out<<"\n\"branding_checks\":{\"title\":"<<(brandTitle?"true":"false")<<",\"subtitle\":"<<(brandSubtitle?"true":"false")<<",\"footer_labels\":"<<(brandFooter?"true":"false")<<",\"four_icons_drawn\":"<<(brandIcons?"true":"false")<<"},";
    out<<"\n\"ui_audio_checks\":{\"actual_click_hotkey_parity\":"<<routeParity<<",\"default_mute\":"<<(muteDefault?"true":"false")<<",\"remute\":"<<(mutedAgain?"true":"false")<<",\"dpi_layouts\":"<<layouts<<",\"offscreen_previews\":"<<(previews?"true":"false")<<"},";
    out<<"\n  \"passed\": "<<(pass?"true":"false")<<",\n  \"captions\": "<<captions<<",\n  \"hotkeys_mock_registered\": "<<keys<<",\n  \"numeric_editors\": "<<editorsCount<<",\n  \"button_actions_routed\": "<<actions<<",\n  \"clean_mock_shutdown\": "<<(clean?"true":"false")<<",\n  \"windows_backend_instances\": "<<windowsBackendInstances()<<",\n  \"game_process_accessed\": false,\n  \"backend\": \"mock only\"\n}\n";
    return pass;
}

#include "DevMethods.inc"
}
