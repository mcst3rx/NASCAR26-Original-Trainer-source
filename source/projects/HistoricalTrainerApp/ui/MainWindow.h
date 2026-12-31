#pragma once
#include "../AppController.h"
#include "../ReadOnly26.h"
#include "../HotkeyManager.h"
#include "../ExternalLinks.h"
#include "SoundFeedback.h"
#include "CommunityIcons.h"
#include "ThemeAssets.h"
#include <windows.h>
#include <array>
#include "../../../experimental/Nascar26.h"
#include "../../../experimental/Batch.h"
#include "../../../experimental/Fleet.h"
#include "../../../experimental/Career.h"
#include "../../../experimental/Vehicle.h"
#include "../../../experimental/VisitSession.h"
#include "../../../experimental/FuelLifecycle.h"
namespace app {
class MainWindow {
    bool readOnlyMode=false;
    ro::Session readOnlySession;
    void refreshReadOnly();
    HWND gameChoice=nullptr;
    bool nascar26=false,editorFocused=false,nativeHotkeyTest=false;
    int requestedGame=0;
    std::unique_ptr<n26::Memory> n26memory;
    std::unique_ptr<n26::Integration> n26integration;
    std::unique_ptr<batch::Fleet> batchSession;
    std::unique_ptr<career::Session> careerSession;
    std::unique_ptr<vehicle::Session> vehicleSession;
    std::unique_ptr<visits::Session> visitSession;
    std::unique_ptr<vehicle::FuelLifecycle> fuelLifecycle;
    unsigned uiExceptions=0;
    std::array<bool,20> last26Active{};
    bool repaint26=true;unsigned repaint26Count=0;
    std::string devMessage;
    std::array<std::string,20> devStates{};
    std::array<unsigned,20> devActions{};
    bool active26(unsigned)const;
    bool switchGame(bool);void connectSelected();void featureAction(unsigned);bool ensureVehicleBinding();
    void refresh26();void reset26Editors();bool stopSelected();void hotkeyAction(WPARAM);void recordResult(HWND,LPARAM);
    HWND window=nullptr,connectButton=nullptr,stopButton=nullptr,status=nullptr,mute=nullptr,hotkeysBox=nullptr;
    std::array<HWND,20> optionButtons{},keyLabels{},optionStates{},numbers{};
    std::array<HWND,6> numericEditors{};HWND rdEditor=nullptr;
    std::array<HWND,4> linkButtons{};
    std::unique_ptr<CommunityIcons> communityIcons;
    std::unique_ptr<ThemeAssets> themeAssets;
    std::array<bool,8> themeDrawn{};
    std::array<bool,4> iconDrawn{};
    std::array<RECT,5> panels{};
    std::array<HWND,5> groupLabels{};
    HFONT bodyFont=nullptr,boldFont=nullptr,titleFont=nullptr;
    HBRUSH background=nullptr,surface=nullptr,field=nullptr;
    unsigned dpi=96;
    std::unique_ptr<SoundFeedback> sounds;
    std::vector<bool> mockSounds;
    std::unique_ptr<ExternalLinks> externalLinks;
    std::vector<std::wstring> mockLinkRequests;
    bool confirmationOpen=false;
    void confirmPendingVehicle();
    bool previewSizing=false;bool smoke=false,building=false;
    std::string lastStatus;
    bool statusFlashBright=true;
    void publishStatus(const std::string& details, bool failure=false);
    std::unique_ptr<ProcessMemory> memory;
    std::unique_ptr<Scheduler> scheduler;
    std::unique_ptr<HotkeyManager> hotkeys;
    std::unique_ptr<AppController> controller;
    void build();void layout();void refresh();void command(WPARAM);
    void configureHotkeys(bool enabled);
    void fonts();void paint(HDC);void drawControl(const DRAWITEMSTRUCT&);
    bool saveMockPreview(const std::wstring&);
    static LRESULT CALLBACK procedure(HWND,UINT,WPARAM,LPARAM);
public:
    explicit MainWindow(bool mockSmoke,int game=0):requestedGame(game),smoke(mockSmoke){}
    ~MainWindow();
    void enableReadOnly(){readOnlyMode=true;}
    bool create(HINSTANCE);
    HWND handle()const{return window;}
    void enableNativeMockHotkeys(){hotkeys->clear();nativeHotkeyTest=true;configureHotkeys(true);}
    bool readOnlyUiTest(const std::wstring&);
    bool mockN26SmokeTest(const std::wstring& reportPath);
    bool globalHotkeyTest(const std::wstring& reportPath);
    bool mockSmokeTest(const std::wstring& reportPath);
};
}
