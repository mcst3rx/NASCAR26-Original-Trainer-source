#include "ui/MainWindow.h"
#include <shellapi.h>
#include <fstream>
#include <filesystem>
int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,LPWSTR,int show){
    (void)SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    int argc=0;LPWSTR* argv=CommandLineToArgvW(GetCommandLineW(),&argc);
    if(argc==3&&std::wstring(argv[1])==L"--readonly-check"){
        std::filesystem::path report=argv[2];LocalFree(argv);ro::Session session;session.start();ro::Status state;
        for(int i=0;i<1000;++i){Sleep(100);state=session.snapshot();if(state.verified||!state.running)break;}
        session.stop();std::ofstream f(report);f<<"pid="<<state.pid<<"\nverified="<<state.verified<<"\nwrites=0\n"<<state.detail<<"\n";return state.verified?0:3;
    }
    bool readonlyUI=argc==3&&std::wstring(argv[1])==L"--readonly-ui-smoke";
    bool startup=argc==2&&std::wstring(argv[1])==L"--startup-smoke";
    bool globaltest=argc==3&&std::wstring(argv[1])==L"--global-hotkey-test";
    bool n26smoke=globaltest||(argc==3&&std::wstring(argv[1])==L"--n26-ui-smoke");
    bool automated=readonlyUI||n26smoke||(argc==3&&std::wstring(argv[1])==L"--ui-smoke-test");
    const bool smoke=true; // All entry paths use synthetic memory only.
    int game=(n26smoke||readonlyUI)?26:automated?25:26;
    if(argc==2&&std::wstring(argv[1])==L"--nascar26")game=26;
    if(argc==2&&std::wstring(argv[1])==L"--nascar25")game=25;
    std::wstring output=automated?argv[2]:L"";
    if(argv)LocalFree(argv);
    app::MainWindow window(smoke,game);if(readonlyUI||(!automated&&!startup))window.enableReadOnly();if(!window.create(instance))return 1;
    if(automated){bool passed=readonlyUI?window.readOnlyUiTest(output):globaltest?window.globalHotkeyTest(output):n26smoke?window.mockN26SmokeTest(output):window.mockSmokeTest(output);DestroyWindow(window.handle());return passed?0:2;}
    window.enableNativeMockHotkeys();
    SetWindowTextW(window.handle(),L"MCST3RX Race Control");
    ShowWindow(window.handle(),show==SW_SHOWMAXIMIZED?SW_SHOWNORMAL:show);UpdateWindow(window.handle());
    if(startup)PostMessageW(window.handle(),WM_CLOSE,0,0);
    MSG message{};while(GetMessageW(&message,nullptr,0,0)>0){if(!IsDialogMessageW(window.handle(),&message)){TranslateMessage(&message);DispatchMessageW(&message);}}
    return static_cast<int>(message.wParam);
}
