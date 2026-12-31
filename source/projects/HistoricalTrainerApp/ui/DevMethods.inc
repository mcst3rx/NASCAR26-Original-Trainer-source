bool MainWindow::active26(unsigned id)const{
    if(!n26catalog::byId(id)||n26catalog::gated(id))return false;
    if(id==14)return visitSession&&visitSession->active();
    if(id>=4&&id<=11)return vehicleSession&&vehicleSession->active(id);
    return (careerSession&&careerSession->active(id))||(batchSession&&batchSession->active(id));
}
// Local V7 presentation/routing extension. NASCAR25 controller/core remain unmodified.
class DevMockMemory final:public n26::Memory {
public:
    bool live=false,valid=true,fail=false;unsigned writes=0;
    n26::Bytes bytes=n26::Original;
    bool connect(std::string& s)override{live=valid;s=valid?"Verified research build 25401836 (MOCK)":"BUILD MISMATCH";return live;}
    bool alive()const override{return live;}
    bool verify(std::string& s)override{if(!valid)s="BUILD MISMATCH";return live&&valid;}
    bool read(n26::Bytes& b)override{b=bytes;return live;}
    n26::Result change(const n26::Bytes& before,const n26::Bytes& after)override{
        if(fail||bytes!=before)return {false,false,"TARGET MISMATCH / RESTORE FAILURE"};
        bytes=after;++writes;return {true,false,"verified"};
    }
    void close()override{live=false;}
};
class DevMockBatchMemory final:public batch::Memory {
public:
    inline static DevMockBatchMemory* latest=nullptr;
    DevMockBatchMemory(){latest=this;}
    bool live=false,dirty=false,queued=false,fail=false;unsigned installs=0,removes=0,arms=0;
    bool connect(std::string& s)override{live=true;s="Batch mock connected";return true;}
    bool alive()const override{return live;}
    batch::Result install(const batch::Target& t,std::uint32_t)override{if(batch::diagnostic(t.id))return {false,false,"FAILED binding / diagnostic saved; no hook"};if(fail)return {false,false,"TARGET MISMATCH"};++installs;dirty=true;queued=t.pulse;return {true,false,"MOCK experimental installation"};}
    batch::Result remove()override{if(fail)return {false,true,"RESTORE FAILURE"};++removes;dirty=queued=false;return {true,false,"Exact source restored (mock)"};}
    batch::Result arm()override{++arms;queued=true;return {true,false,"MOCK one-shot armed"};}
    bool pending()override{return queued;}
    void close()override{live=dirty=queued=false;}
};
static int selectDetectedGame(unsigned n25,unsigned n26,int requested){
    if(requested==25)return n25==1?25:0;
    if(requested==26)return n26==1?26:0;
    return n25==1&&n26==0?25:n26==1&&n25==0?26:0;
}
static int detectGame(int,std::string& why){why="Live discovery disabled in MOCK build";return 0;}
void MainWindow::reset26Editors(){
    bool prior=building;building=true;
    for(unsigned i=0;i<6;++i)SetWindowTextW(numericEditors[i],wide(historical::Editors[i].initialText).c_str());
    SetWindowTextW(numericEditors[5],L"99");building=prior;
}
bool MainWindow::switchGame(bool use26){
    if(use26==nascar26)return true;
    if((n26integration&&(n26integration->connected()||n26integration->dirty()))||
       (controller&&controller->state()!=State::Disconnected&&controller->state()!=State::Stopped)){
        devMessage="Disconnect / restore before selecting another game.";refresh();return false;
    }
    // The inactive NASCAR25 backend is never connected, scanned or dispatched for NASCAR26.
    if(controller&&!controller->stop())return false;
    nascar26=use26;devMessage.clear();hotkeys->setCount(use26?20:19);
    for(unsigned i=0;i<20;++i){
        const auto* d=n26catalog::byId(i+1);
        bool visible=use26||i<19;
        for(auto c:{numbers[i],optionButtons[i],keyLabels[i],optionStates[i]})ShowWindow(c,visible?SW_SHOW:SW_HIDE);
        if(!visible)continue;
        SetWindowTextW(numbers[i],std::to_wstring(use26?d->row:i==18?4:i>=3?i+2:i+1).c_str());
        SetWindowTextW(optionButtons[i],wide(use26?d->name:historical::Options[i].caption).c_str());
        SetWindowTextW(keyLabels[i],wide(use26?d->keyName:historical::Options[i].hotkeyCaption).c_str());
    }
    SetWindowTextW(GetDlgItem(window,25),use26?L"20 OPTIONS / NASCAR 26 / NUMPAD HOTKEYS":L"19 OPTIONS / NUMPAD HOTKEYS / LIVE VALUE EDITORS");
    SetWindowTextW(groupLabels[4],use26?L"AI / ACTIONS / LAPS":L"OPPONENTS");
    if(use26){
        devStates.fill("RESEARCH");for(const auto& t:batch::Targets)devStates[t.id-1]="FAILED";for(unsigned id:{5u,6u,7u,8u,9u,10u,15u,16u,17u})devStates[id-1]="EXPERIMENTAL";for(unsigned id:{1u,2u,3u,4u,11u,12u,13u,18u})devStates[id-1]="PASS";repaint26=true;reset26Editors();
    }else{
        bool prior=building;building=true;controller->initializeView();building=prior;
        for(unsigned i=0;i<19;++i)SetWindowTextW(optionStates[i],historical::Options[i].toggle?L"OFF":L"READY");
    }
    configureHotkeys(SendMessageW(hotkeysBox,BM_GETCHECK,0,0)==BST_CHECKED);layout();refresh();return true;
}
void MainWindow::connectSelected(){
    if(readOnlyMode && requestedGame!=25){switchGame(true);readOnlySession.start();refreshReadOnly();return;}
    devMessage.clear();int game=smoke?(requestedGame==26?26:25):detectGame(requestedGame,devMessage);
    if(!game){refresh();return;}
    if(!switchGame(game==26))return;
    if(nascar26){
        if(!n26memory){if(smoke)n26memory=std::make_unique<DevMockMemory>();else n26memory=n26::windowsMemory();n26integration=std::make_unique<n26::Integration>(*n26memory);}
        n26integration->connect();devMessage=n26integration->status;
        if(n26integration->connected()){
            if(!batchSession)batchSession=std::make_unique<batch::Fleet>([this]()->std::unique_ptr<batch::Memory>{if(smoke)return std::make_unique<DevMockBatchMemory>();return batch::windowsMemory();});
            if(!batchSession->connect())devMessage+=" / "+batchSession->status;
            if(!careerSession){std::unique_ptr<batch::Memory> m;if(smoke)m=std::make_unique<career::Mock>();else m=batch::windowsMemory();careerSession=std::make_unique<career::Session>(std::move(m));}
            careerSession->begin(!smoke);devMessage+=" / "+careerSession->status;
            if(!vehicleSession){std::unique_ptr<batch::Memory> m;if(smoke)m=std::make_unique<vehicle::Mock>();else m=batch::windowsMemory();vehicleSession=std::make_unique<vehicle::Session>(std::move(m));}
            if(!visitSession)visitSession=std::make_unique<visits::Session>(*vehicleSession);
            if(!fuelLifecycle)fuelLifecycle=std::make_unique<vehicle::FuelLifecycle>(*vehicleSession,*batchSession);
            vehicleSession->begin(!smoke,false);if(smoke)vehicleSession->confirm();
        }
    }else{controller->connect();controller->setMute(SendMessageW(mute,BM_GETCHECK,0,0)==BST_CHECKED);}
    configureHotkeys(SendMessageW(hotkeysBox,BM_GETCHECK,0,0)==BST_CHECKED);refresh();
}
bool MainWindow::stopSelected(){
    if(readOnlyMode && nascar26){readOnlySession.stop();refreshReadOnly();return true;}
    if(nascar26){
        if(vehicleSession)vehicleSession->quiesceAcquisition();
        if(visitSession&&!visitSession->disconnect()){devMessage=visitSession->status;refresh();return false;}
        if(fuelLifecycle)fuelLifecycle->cancel();
        if(careerSession)careerSession->disconnect();
        bool vehicleOk=!vehicleSession||vehicleSession->disconnect();
        bool batchOk=!batchSession||batchSession->disconnect();
        bool lapOk=!n26integration||n26integration->disconnect();bool ok=batchOk&&lapOk&&vehicleOk;
        if(!vehicleOk){devMessage=vehicleSession->status;refresh();return false;}
        if(!ok&&batchSession&&batchSession->dirty()){devMessage=batchSession->status;refresh();return false;}
        if(n26integration)devMessage=n26integration->status;
        if(!ok)devStates[17]="FAILED";
        refresh();return ok;
    }
    return !controller||controller->stop();
}
bool MainWindow::ensureVehicleBinding(){
    if(!vehicleSession){devMessage="Vehicle backend not connected";return false;}
    vehicleSession->poll();
    if(!vehicleSession->ready()){
        if(!vehicleSession->busy())vehicleSession->begin(!smoke,!smoke);
        if(!vehicleSession->ready()){devMessage=vehicleSession->status;return false;}
    }
    if(!vehicleSession->confirmed()){
        if(!smoke&&MessageBoxW(window,wide(vehicleSession->summary()).c_str(),L"Confirm current offline player vehicle",MB_YESNO|MB_ICONQUESTION|MB_DEFBUTTON2)!=IDYES){devMessage="Offline player/session not confirmed; no writes. Online binding remains unsupported.";return false;}
        vehicleSession->confirm();
    }
    if(!vehicleSession->current()){devMessage=vehicleSession->status;return false;}return true;
}
void MainWindow::confirmPendingVehicle(){
    if(confirmationOpen||!vehicleSession||!vehicleSession->hasPreference()||vehicleSession->busy()||!vehicleSession->ready()||vehicleSession->confirmed())return;
    confirmationOpen=true;
    const bool accepted=ensureVehicleBinding();
    confirmationOpen=false;
    if(!accepted){if(fuelLifecycle)fuelLifecycle->cancel();vehicleSession->cancelUnconfirmed();devMessage=vehicleSession->status;return;}
    // Re-read current user intent after the modal dialog. OFF/Disconnect wins.
    vehicleSession->poll(true);if(fuelLifecycle)fuelLifecycle->poll();devMessage=vehicleSession->status;
}
void MainWindow::featureAction(unsigned id){
    if(readOnlyMode && nascar26 && !ro::permitsGameplay(id)){devMessage="Phase 2D: gameplay activation unavailable. Read-only connection only.";SetWindowTextW(status,wide(devMessage).c_str());return;}
    if(id<1||id>(nascar26?20u:19u))return;
    if(!nascar26){
        if(id==19){std::uint32_t value=0;auto input=text(rdEditor);auto parsed=std::from_chars(input.data(),input.data()+input.size(),value);
            if(input.empty()||parsed.ec!=std::errc()||parsed.ptr!=input.data()+input.size()||value>999999999u){SetWindowTextW(status,L"RD: enter a whole value 0..999999999 (application limit)");return;}}
        controller->dispatch(id);return;
    }
    ++devActions[id-1];
    if(n26catalog::gated(id)){
        if(vehicle::pulse(id)&&vehicleSession){vehicleSession->action(id,0);}
        devMessage=n26catalog::reason(id);refresh();return;
    }
    if(!n26integration||!n26integration->connected()){devMessage="Connect to NASCAR 26 first.";refresh();return;}
    if(id>=14&&id<=17){
        if(confirmationOpen){devMessage="Reentrant action refused";refresh();return;}
        if(id==14&&visitSession&&visitSession->active()){
            visitSession->toggleAi();devMessage=visitSession->status;refresh();return;
        }
        confirmationOpen=true;const bool bound=ensureVehicleBinding();confirmationOpen=false;
        if(!bound){if(vehicleSession)vehicleSession->visitMemory().recordAudit("visit_request_refused feature="+std::to_string(id)+" stage=player_acquisition reason="+devMessage+" command_published=0");refresh();return;}
        bool ok=visitSession&&(id==14?visitSession->toggleAi():visitSession->action(id));
        devMessage=visitSession?visitSession->status:"Visit session unavailable";
        if(ok&&SendMessageW(mute,BM_GETCHECK,0,0)!=BST_CHECKED)sounds->confirmed(true);
        refresh();return;
    }
    if(career::available(id)){
        if(!careerSession){devMessage="Career backend not connected";refresh();return;}
        std::uint32_t value=0;
        if(!careerSession->active(id)){
            std::string input=text(id==19?rdEditor:numericEditors[id-1]);const std::string strip=id==19?"":historical::Editors[id-1].strip;
            if(!strip.empty())for(std::size_t pos=0;(pos=input.find(strip,pos))!=std::string::npos;)input.erase(pos,strip.size());
            auto parsed=std::from_chars(input.data(),input.data()+input.size(),value);
            if(input.empty()||parsed.ec!=std::errc()||parsed.ptr!=input.data()+input.size()||value>999999999u){devMessage="Enter a whole Career value from 0 to 999999999";refresh();return;}
        }
        bool ok=careerSession->action(id,value);devMessage=careerSession->status;
        if(ok&&SendMessageW(mute,BM_GETCHECK,0,0)!=BST_CHECKED)sounds->confirmed(careerSession->active(id));
        refresh();return;
    }
    bool turningOff=(vehicleSession&&vehicleSession->active(id));
    if(vehicle::pulse(id)&&!ensureVehicleBinding()){refresh();return;}
    if(id==4){
        bool ok=fuelLifecycle&&fuelLifecycle->toggle();devMessage=fuelLifecycle?fuelLifecycle->status:"Fuel lifecycle unavailable";
        if(ok&&!turningOff){if(!vehicleSession->ready()&&!vehicleSession->busy())vehicleSession->begin(!smoke);confirmPendingVehicle();}
        if(ok&&SendMessageW(mute,BM_GETCHECK,0,0)!=BST_CHECKED)sounds->confirmed(fuelLifecycle->wanted());
        refresh();return;
    }
    if(vehicle::available(id)){
        double value=0;
        if((id==10||id==11)&&!vehicleSession->active(id)){
            const unsigned index=id==10?3:4;std::string input=text(numericEditors[index]);const auto strip=std::string(historical::Editors[index].strip);
            if(!strip.empty())for(std::size_t pos=0;(pos=input.find(strip,pos))!=std::string::npos;)input.erase(pos,strip.size());
            char* end=nullptr;value=std::strtod(input.c_str(),&end);
            if(input.empty()||end!=input.c_str()+input.size()||!std::isfinite(value)){devMessage="Enter a valid editor value";refresh();return;}
        }
        bool ok=false;
        if(!vehicle::pulse(id)&&!turningOff&&!vehicleSession->current()){
            ok=vehicleSession->requestPersistent(id,value);
            if(ok&&!vehicleSession->ready()&&!vehicleSession->busy())vehicleSession->begin(!smoke);
            if(ok)confirmPendingVehicle();
        }else ok=vehicleSession->action(id,value);
        devMessage=vehicleSession->status;
        if(ok&&SendMessageW(mute,BM_GETCHECK,0,0)!=BST_CHECKED)sounds->confirmed(vehicleSession->active(id)||vehicle::pulse(id));
        refresh();return;
    }
    if(!n26::Integration::available(id)&&!batch::available(id)){
        devMessage="RESEARCH / "+std::string(historical::Options[id-1].caption)+": no concrete experimental mutation target yet.";
        refresh();return;
    }
    if(id!=18){
        if(!batchSession||!batchSession->connected()){devMessage="Experimental backend disconnected. Disconnect and reconnect.";refresh();return;}
        double value=0;
        if((id==10||id==11)&&!batchSession->dirty()){
            std::string input=text(numericEditors[id==10?3:4]);
            const std::string strip=historical::Editors[id==10?3:4].strip;
            if(!strip.empty())for(std::size_t pos=0;(pos=input.find(strip,pos))!=std::string::npos;)input.erase(pos,strip.size());
            char* end=nullptr;value=std::strtod(input.c_str(),&end);
            if(input.empty()||end!=input.c_str()+input.size()||!std::isfinite(value)){devMessage="Enter a valid numeric editor value.";refresh();return;}
        }
        bool ok=batchSession->action(id,value);devMessage=batchSession->status;
        if(!ok&&devMessage.find("MISMATCH")!=std::string::npos)devStates[id-1]="FAILED";
        if(ok&&SendMessageW(mute,BM_GETCHECK,0,0)!=BST_CHECKED)sounds->confirmed(batchSession->active(id)||batch::target(id)->pulse);
        refresh();return;
    }
    std::string input=text(numericEditors[5]);unsigned laps=0;
    auto parsed=std::from_chars(input.data(),input.data()+input.size(),laps);
    if(parsed.ec!=std::errc()||parsed.ptr!=input.data()+input.size()||laps<1||laps>10000){devMessage="Enter 1-10000 whole laps of progress, then PGUP.";refresh();return;}
    bool ok=n26integration->pulse(laps);
    devMessage=n26integration->status;

    if(devMessage.find("SOURCE MISMATCH")!=std::string::npos)devMessage="TARGET MISMATCH: no patch attempted.";
    if(!ok&&(devMessage.find("MISMATCH")!=std::string::npos||devMessage.find("UNCERTAIN")!=std::string::npos))devStates[17]="FAILED"; // Busy is not a gameplay failure.
    if(ok&&SendMessageW(mute,BM_GETCHECK,0,0)!=BST_CHECKED)sounds->confirmed(true);
    refresh();
}
void MainWindow::hotkeyAction(WPARAM key){
    auto id=HotkeyManager::optionForMessage(static_cast<std::int64_t>(key),nascar26?20:19);
    if(!id||!hotkeys||!hotkeys->registered(*id-1)||editorFocused||SendMessageW(hotkeysBox,BM_GETCHECK,0,0)!=BST_CHECKED)return;
    featureAction(*id);refresh();
}
void MainWindow::refresh26(){
    if(readOnlyMode){refreshReadOnly();return;}
    bool connected=n26integration&&n26integration->connected();
    bool dirty=(n26integration&&n26integration->dirty())||(batchSession&&batchSession->dirty());
    bool selectable=!connected&&!dirty;
    if((IsWindowEnabled(connectButton)!=FALSE)!=selectable)EnableWindow(connectButton,selectable);
    if((IsWindowEnabled(gameChoice)!=FALSE)!=selectable)EnableWindow(gameChoice,selectable);
    for(auto button:optionButtons)if((IsWindowEnabled(button)!=FALSE)!=connected)EnableWindow(button,connected);
    const wchar_t* label=smoke?(connected?L"ON":L"OFF"):L"OFF";
    if(wide(text(GetDlgItem(window,27)))!=label)SetWindowTextW(GetDlgItem(window,27),label);
    for(unsigned i=0;i<20;++i){
        const auto* descriptor=n26catalog::byId(i+1);
        std::string state=descriptor->toggle?(active26(i+1)?"ON":"OFF"):"READY";
        if(vehicleSession&&vehicleSession->active(i+1)){
            bool fault=i==3?(fuelLifecycle&&fuelLifecycle->faulted()):vehicleSession->faulted(i+1);
            bool applied=i==3?(fuelLifecycle&&fuelLifecycle->applied()):vehicleSession->applied(i+1);
            state=fault?"ERROR":vehicleSession->writeStateBlocked()?"BLOCKED":applied?"ON":"WAITING";
        }
        if(i==3&&fuelLifecycle&&fuelLifecycle->faulted())state="ERROR";
        if(i>=14&&i<=16&&visitSession)state=visitSession->faulted()?"UNKNOWN":visitSession->busy()?"PENDING":"READY";
        if(text(optionStates[i])!=state){SetWindowTextW(optionStates[i],wide(state).c_str());InvalidateRect(optionStates[i],nullptr,FALSE);}
        bool active=active26(i+1);
        if(repaint26||last26Active[i]!=active){++repaint26Count;last26Active[i]=active;InvalidateRect(optionButtons[i],nullptr,FALSE);InvalidateRect(optionStates[i],nullptr,FALSE);}
    }
    repaint26=false;
    std::string message=devMessage.empty()?(connected?"All 20 routes connected. Offline live acceptance required; no automatic gameplay PASS.":"NASCAR 26 / 20-feature live-acceptance candidate."):devMessage;
    
    if(connected&&vehicleSession){
        const std::string binding=vehicleSession->busy()?"ACQUIRING (player capture)":!vehicleSession->ready()?"UNBOUND":!vehicleSession->confirmed()?"AWAITING OFFLINE CONFIRMATION":vehicleSession->writeStateBlocked()?"VALIDATED / WRITES BLOCKED":"VALIDATED";
        message="Vehicle binding: "+binding+" | "+message;
    }
    bool failure=false;
    for(auto control:optionStates){const auto state=text(control);if(state=="ERROR"||state=="BLOCKED"||state=="UNKNOWN")failure=true;}
    publishStatus(message,failure);
}

void MainWindow::recordResult(HWND control,LPARAM position){
    if(!nascar26)return;
    if(control==window&&position!=-1){POINT point{static_cast<short>(LOWORD(position)),static_cast<short>(HIWORD(position))};ScreenToClient(window,&point);control=ChildWindowFromPointEx(window,point,CWP_SKIPINVISIBLE);}
    int id=GetDlgCtrlID(control);unsigned feature=id>=100&&id<120?static_cast<unsigned>(id-99):id>=600&&id<620?static_cast<unsigned>(id-599):0;
    if(!feature)return;
    if(n26catalog::gated(feature)){devMessage=n26catalog::reason(feature);refresh();return;}
    if(!career::available(feature)&&!n26::Integration::available(feature)&&!batch::available(feature)){devMessage="RESEARCH: no implementation to test for this slot.";refresh();return;}
    if(vehicleSession){for(unsigned i=5;i<=11;++i)if(vehicleSession->active(i)){devMessage="Turn vehicle data controls OFF before recording results.";refresh();return;}}
    if(careerSession&&(careerSession->active(1)||careerSession->active(2)||careerSession->active(3))){devMessage="Turn Career edits OFF before recording a result.";refresh();return;}
    if(n26integration){n26integration->poll();if(n26integration->dirty()){devMessage="Disable / restore before recording a result. If the game crashed, wait for process-exit detection.";refresh();return;}}
    if(batchSession&&batchSession->dirty()){devMessage="Disconnect / restore before recording a result.";refresh();return;}
    const wchar_t* names[]={L"PASS",L"NO EFFECT",L"WRONG EFFECT",L"CRASH",L"TARGET MISMATCH",L"RESTORE FAILURE"};
    auto menu=CreatePopupMenu();for(unsigned i=0;i<6;++i)AppendMenuW(menu,MF_STRING,i+1,names[i]);
    POINT point{static_cast<short>(LOWORD(position)),static_cast<short>(HIWORD(position))};
    if(point.x==-1&&point.y==-1){RECT r{};GetWindowRect(control,&r);point={r.left,r.bottom};}
    unsigned result=TrackPopupMenu(menu,TPM_RETURNCMD|TPM_NONOTIFY,point.x,point.y,0,window,nullptr);DestroyMenu(menu);
    if(!result||result>6)return;
    devStates[feature-1]=result==1?"PASS":result==2?"NO EFFECT":"FAILED";
    std::string name;for(auto p=names[result-1];*p;++p)name+=static_cast<char>(*p);
    if(!smoke){
        wchar_t exe[32768]{};GetModuleFileNameW(nullptr,exe,32768);
        auto path=std::filesystem::path(exe).parent_path()/"practice-results.csv";
        std::ofstream out(path,std::ios::app);SYSTEMTIME time{};GetSystemTime(&time);
        out<<time.wYear<<'-'<<time.wMonth<<'-'<<time.wDay<<'T'<<time.wHour<<':'<<time.wMinute<<':'<<time.wSecond<<"Z,"<<feature<<','<<name<<",runtime-journal-build,see RESOLVER_CATALOG and nascar26-batch or nascar26-dev process journal for source and installed bytes\n";
        if(!out.good()){devMessage="FAILED: result log could not be saved. Record the result manually.";refresh();return;}
    }
    devMessage="Manual result recorded: "+name+" / Feature "+std::to_string(feature)+". This is a user observation, not automatic verification.";refresh();
}

bool MainWindow::globalHotkeyTest(const std::wstring& path){
    if(!smoke||!nascar26)return false;
    hotkeys->clear();nativeHotkeyTest=true;configureHotkeys(true);
    unsigned registered=0;for(unsigned i=0;i<20;++i)if(hotkeys->registered(i))++registered;
    // No SendInput/keybd_event: never send a gameplay key to another application.
    connectSelected();unsigned routed=0;
    for(unsigned i=0;i<20;++i){auto before=devActions[i];SendMessageW(window,WM_HOTKEY,i,0);if(devActions[i]==before+1)++routed;}
    stopSelected();hotkeys->clear();unsigned cleared=0;
    for(unsigned i=0;i<20;++i)if(!hotkeys->registered(i))++cleared;
    bool passed=registered==20&&routed==20&&cleared==20;
    std::ofstream out{std::filesystem::path(path)};
    out<<"{\"passed\":"<<(passed?"true":"false")<<",\"native_registered\":"<<registered<<",\"synthetic_message_routes\":"<<routed<<",\"unregistered\":"<<cleared<<",\"keyboard_input_injected\":false,\"physical_key_delivery_tested\":false,\"game_process_accessed\":false}";
    nativeHotkeyTest=false;return passed;
}

bool MainWindow::mockN26SmokeTest(const std::wstring& path){
    unsigned checks=0;std::vector<std::string> failed;
    auto check=[&](bool ok,const char* name){++checks;if(!ok)failed.push_back(name);};
    check(smoke&&nascar26&&windowsBackendInstances()==0,"mock isolation");
    refresh();
    check(text(GetDlgItem(window,27))=="OFF","mock status never claims live connection");
    bool initialFlash=statusFlashBright;SendMessageW(window,WM_TIMER,2,0);
    check(statusFlashBright!=initialFlash,"status flash advances");SendMessageW(window,WM_TIMER,2,0);
    check(statusFlashBright==initialFlash,"status flash completes cycle");
    check(text(GetDlgItem(window,14))=="Enter a value and enable the option, or use its assigned hotkey.","clean editor instructions");
    publishStatus("Vehicle binding: VALIDATED | Verified research build 25401836 (MOCK)");
    check(text(status)=="Live gameplay features are not yet enabled.","routine diagnostics excluded from footer");
    publishStatus("Validation failed - test failure",true);
    check(text(status)=="Validation failed - test failure","failure remains visible");
    wchar_t diagnosticTemp[MAX_PATH]{};GetTempPathW(MAX_PATH,diagnosticTemp);
    std::ifstream diagnosticFile(std::filesystem::path(diagnosticTemp)/L"MCST3RX-Race-Control-diagnostics.log");
    std::string diagnosticContent((std::istreambuf_iterator<char>(diagnosticFile)),std::istreambuf_iterator<char>());
    check(diagnosticContent.find("Verified research build 25401836 (MOCK)")!=std::string::npos,"technical detail retained in developer log");
    refresh();
    check(selectDetectedGame(1,0,0)==25&&selectDetectedGame(0,1,0)==26,"detection");
    check(selectDetectedGame(1,1,0)==0&&selectDetectedGame(1,1,26)==26,"dual explicit choice");
    for(unsigned i=0;i<20;++i){check(text(optionButtons[i])==n26catalog::byId(i+1)->name,"caption");check(text(keyLabels[i])==n26catalog::byId(i+1)->keyName,"key label");check(hotkeys->registered(i),"registered mapping");}
    auto staleRoutes=devActions;
    SendMessageW(window,WM_HOTKEY,3,MAKELPARAM(0x4000,0x63));
    check(devActions==staleRoutes,"stale N25 NUM3 registration cannot route to N26 Fuel");
    check(text(numericEditors[5])=="99","lap default 99");
    SendMessageW(window,WM_COMMAND,MAKEWPARAM(10,BN_CLICKED),0);
    auto& mock=*static_cast<DevMockMemory*>(n26memory.get());
    check(n26integration->connected(),"connect");
    for(unsigned i=0;i<20;++i){
        auto before=devActions[i];
        SendMessageW(window,WM_COMMAND,MAKEWPARAM(100+i,BN_CLICKED),0);
        SendMessageW(window,WM_HOTKEY,i,0);
        check(devActions[i]==before+2,"all20 shared button and hotkey route");
        if(i<3){check(devStates[i]=="PASS","Career live-target status retained");if(careerSession->active(i+1))featureAction(i+1);}
        if(i==13)check(!batchSession->active(i+1),"Easy AI never uses quarantined legacy hook");
        if(n26catalog::gated(i+1))check(!active26(i+1)&&text(optionStates[i])=="VALIDATION REQUIRED","gated row has no active state");
        if(vehicle::available(i+1)){check(!batchSession->active(i+1),"vehicle data never dispatches failed V4 hook");if(vehicleSession->active(i+1))featureAction(i+1);}
        check(batchSession->disable(),"restore mock between routes");
        check(n26integration->disable(),"restore lap action between routes");
    }
    // Fuel and an action coexist; an action is never drawn as a persistent toggle.
    featureAction(4);check(batchSession->active(4),"fuel persistent on");
    featureAction(12);check(batchSession->active(4)&&!batchSession->active(12),"fuel plus timing pulse");
    check(text(optionStates[11])=="READY","timing READY no green");
    DevMockBatchMemory::latest->queued=false;featureAction(13);
    check(batchSession->active(4)&&!batchSession->active(13),"opposite timing action swaps neutral source without disabling fuel");
    SetWindowTextW(numericEditors[5],L"7");featureAction(18);
    check(mock.bytes==n26::replacement(7)&&batchSession->active(4),"END payload current editor and fuel coexist");
    check(text(optionStates[17])=="READY","laps READY no green");
    Sleep(275);n26integration->pump();refresh();
    check(mock.bytes==n26::Original&&!n26integration->dirty(),"lap pulse auto restores exact20 bytes");
    SetWindowTextW(numericEditors[4],L"130");featureAction(11);featureAction(8);
    check(active26(4)&&active26(8)&&active26(11),"UI has three independent persistent preferences");
    auto* vm=vehicle::Mock::latest;auto gen=vehicleSession->generation();vm->populate();vm->put(vehicle::Mock::manager()+0xc2c,2,4);vm->put(vehicle::Mock::manager()+0x800,2,4);
    vehicleSession->poll(true);fuelLifecycle->poll();refresh();
    check(active26(4)&&active26(8)&&active26(11),"UI stays logically ON across retirement");
    check(text(optionStates[3])=="WAITING"&&text(optionStates[7])=="WAITING"&&text(optionStates[10])=="WAITING","UI shows waiting separately from ON preference");
    vehicleSession->poll(true);vehicleSession->poll(true);fuelLifecycle->poll();refresh();
    check(vehicleSession->generation()>gen&&vehicleSession->confirmed(),"UI phase transition has no repeated confirmation");
    check(fuelLifecycle->applied()&&vehicleSession->applied(8)&&vehicleSession->applied(11),"UI automatically reapplies all three controls");
    vm->populate();vm->put(vehicle::Mock::manager()+0xc2c,3,4);vm->put(vehicle::Mock::manager()+0x800,3,4);vehicleSession->poll(true);fuelLifecycle->poll();
    featureAction(11);featureAction(4);check(!active26(11)&&!active26(4)&&active26(8),"UI OFF skips binding/confirmation while waiting");
    vehicleSession->poll(true);vehicleSession->poll(true);fuelLifecycle->poll();refresh();
    check(!fuelLifecycle->applied()&&!vehicleSession->applied(11)&&vehicleSession->applied(8),"late UI reacquisition honors independent OFF intent");
    unsigned repaints=repaint26Count;for(unsigned i=0;i<100;++i)refresh();check(repaint26Count==repaints,"100 idle refreshes do not invalidate feature controls");
    auto actions=devActions;
    SendMessageW(hotkeysBox,BM_SETCHECK,BST_UNCHECKED,0);SendMessageW(window,WM_COMMAND,MAKEWPARAM(13,BN_CLICKED),0);
    for(unsigned i=0;i<20;++i){SendMessageW(window,WM_HOTKEY,i,0);check(!hotkeys->registered(i),"global unregister all");}
    check(actions==devActions,"disabled keys blocked");
    SendMessageW(hotkeysBox,BM_SETCHECK,BST_CHECKED,0);SendMessageW(window,WM_COMMAND,MAKEWPARAM(13,BN_CLICKED),0);
    for(unsigned e=0;e<7;++e){auto before=devActions;SendMessageW(window,WM_COMMAND,MAKEWPARAM(200+e,EN_SETFOCUS),0);SendMessageW(window,WM_HOTKEY,17,0);check(before==devActions,"editor focus blocks keys");SendMessageW(window,WM_COMMAND,MAKEWPARAM(200+e,EN_KILLFOCUS),0);check(hotkeys->registered(17),"editor blur restores keys");}
    for(auto value:{L"-1",L"5.2",L"10001",L"5junk",L""}){SetWindowTextW(numericEditors[5],value);auto before=mock.writes;featureAction(18);check(mock.writes==before,"invalid lap value no write");}
    SetWindowTextW(numericEditors[5],L"99");
    featureAction(18);mock.fail=true;check(!stopSelected()&&n26integration->dirty(),"restore failure retained for explicit recovery");
    mock.fail=false;check(stopSelected()&&mock.bytes==n26::Original,"disconnect restores all");
    connectSelected();featureAction(4);featureAction(12);featureAction(18);mock.live=false;n26integration->pump();check(!n26integration->dirty(),"exited lap process invalidated");mock.bytes=n26::Original;
    check(stopSelected(),"cleanup remaining mocks");connectSelected();
    // Actual UI dispatch during initial asynchronous acquisition: intent survives.
    check(stopSelected(),"initial acquisition test cleanup");connectSelected();
    fuelLifecycle->cancel();vehicleSession->disconnect();vm=vehicle::Mock::latest;
    vm->populate();vm->blockScan=true;vm->scanEntered=false;vehicleSession->begin(true);
    while(!vm->scanEntered)std::this_thread::yield();
    const unsigned initialWrites=vm->writes;
    SetWindowTextW(numericEditors[4],L"130");
    SendMessageW(window,WM_HOTKEY,3,0);SendMessageW(window,WM_HOTKEY,7,0);SendMessageW(window,WM_HOTKEY,10,0);
    check(active26(4)&&active26(8)&&active26(11),"first hotkeys retain Fuel Tire Grip requests during initial scan");
    check(!fuelLifecycle->applied()&&vm->writes==initialWrites,"pending initial acquisition performs zero writes");
    check(text(optionStates[3])=="WAITING"&&text(optionStates[7])=="WAITING"&&text(optionStates[10])=="WAITING","pending initial intent distinctly displayed");
    check(lastStatus.find("ACQUIRING")!=std::string::npos,"binding state distinct from connection or historical PASS");
    SendMessageW(window,WM_HOTKEY,10,0);check(!active26(11),"initial acquisition OFF cancels Grip request");
    SendMessageW(window,WM_HOTKEY,10,0);check(active26(11),"new explicit Grip ON accepted");
    vm->blockScan=false;while(vehicleSession->busy())vehicleSession->poll(true);
    check(vehicleSession->ready()&&!vehicleSession->confirmed()&&vm->writes==initialWrites,"initial acquisition still requires offline confirmation before writes");
    confirmPendingVehicle();
    check(vehicleSession->confirmed()&&fuelLifecycle->applied()&&vehicleSession->applied(8)&&vehicleSession->applied(11),"one confirmation applies all retained initial requests without second hotkeys");
    check(vehicleSession->preferenceValue(11)==130,"initial Grip editor value retained");
    auto wearField=vehicle::Mock::Owner+0x168+2*0x478+0x39c;
    vm->detailAddress=wearField;vm->detailOutcome=batch::DataOutcome::ReadbackChanged;vm->detailRemaining=1;vm->putf(wearField,.9999f);
    vehicleSession->poll(true);fuelLifecycle->poll();refresh();
    check(text(optionStates[7])=="WAITING"&&text(optionStates[3])=="ON"&&text(optionStates[10])=="ON","Tire retry UI isolates Fuel and Grip ACTIVE");
    check(vehicleSession->current()&&lastStatus.find("binding: VALIDATED")!=std::string::npos,"readback race does not invalidate ownership");
    vehicleSession->poll(true);fuelLifecycle->poll();refresh();
    check(text(optionStates[7])=="ON"&&!vehicleSession->faulted(8),"completed tire maintenance propagates ACTIVE without stale ERROR");
    vm->detailOutcome=batch::DataOutcome::WriteFailed;vm->detailRemaining=1;vm->putf(wearField,.9999f);
    vehicleSession->poll(true);fuelLifecycle->poll();refresh();
    check(text(optionStates[7])=="ERROR"&&text(optionStates[3])=="ON"&&text(optionStates[10])=="ON","real tire write failure visible without false Fuel WAITING");

    check(stopSelected(),"initial UI acquisition restores and disconnects");connectSelected();
    devStates[17]="PASS";reset26Editors();refresh();previewSizing=true;
    for(unsigned scale:{96u,144u,192u}){
        dpi=scale;fonts();RECT actual{},outer{};GetClientRect(window,&actual);GetWindowRect(window,&outer);
        SetWindowPos(window,nullptr,0,0,outer.right-outer.left+theme::px(ClientWidth,dpi)-actual.right,outer.bottom-outer.top+theme::px(ClientHeight,dpi)-actual.bottom,SWP_NOMOVE|SWP_NOZORDER|SWP_NOACTIVATE);layout();
        for(unsigned i=0;i<20;++i){RECT button{},key{},badge{};GetWindowRect(optionButtons[i],&button);GetWindowRect(keyLabels[i],&key);GetWindowRect(optionStates[i],&badge);check(button.right<=key.left&&key.right<=badge.left,"row no overlap");}
        for(unsigned i:{15u,16u}){
            for(auto control:{numbers[i],optionButtons[i],keyLabels[i],optionStates[i]}){
                HDC dc=GetDC(control);RECT box{};GetClientRect(control,&box);
                auto old=SelectObject(dc,reinterpret_cast<HFONT>(SendMessageW(control,WM_GETFONT,0,0)));
                auto caption=wide(text(control));SIZE extent{};GetTextExtentPoint32W(dc,caption.c_str(),static_cast<int>(caption.size()),&extent);
                check(extent.cx<=box.right&&extent.cy<=box.bottom,"Brakes/Jump text fits at all DPIs");
                SelectObject(dc,old);SetPixel(dc,1,1,RGB(255,0,255));ReleaseDC(control,dc);
                layout();dc=GetDC(control);
                check(GetPixel(dc,1,1)!=RGB(255,0,255),"N26 layout repaints action child pixels after section relocation");ReleaseDC(control,dc);
            }
        }
        auto preview=std::filesystem::path(path);preview.replace_extension(std::to_wstring(scale)+L".bmp");check(saveMockPreview(preview.wstring()),"polished preview");
    }
    previewSizing=false;check(stopSelected(),"final restore");check(switchGame(false),"switch N25");
    for(unsigned i=0;i<19;++i){check(text(optionButtons[i])==historical::Options[i].caption,"N25 caption restored");check(text(keyLabels[i])==historical::Options[i].hotkeyCaption,"N25 key restored");}check(hotkeys->registered(18)&&!hotkeys->registered(19),"N25 registers RD but excludes Ghost key");check(IsWindowVisible(rdEditor),"N25 exposes its RD editor");
    for(unsigned i=0;i<6;++i)check(text(numericEditors[i])==historical::Editors[i].initialText,"N25 editor defaults unchanged");
    check(static_cast<MockProcessMemory*>(memory.get())->writes.empty()&&windowsBackendInstances()==0,"zero N25 access");
    auto n25Writes=static_cast<MockProcessMemory*>(memory.get())->writes.size();
    SendMessageW(window,WM_HOTKEY,3,MAKELPARAM(0x4000,0x63));
    check(static_cast<MockProcessMemory*>(memory.get())->writes.size()==n25Writes,"stale pre-RD NUM3 cannot activate Fuel");
    check(switchGame(true)&&hotkeys->registered(19),"N25 back to N26 restores20 keys");
    check(switchGame(false)&&hotkeys->registered(18)&&!hotkeys->registered(19),"second switch restores19 keys");
    check(uiExceptions==0,"no hidden UI exceptions across game switching");
    std::ofstream out{std::filesystem::path(path)};out<<"{\"passed\":"<<(failed.empty()?"true":"false")<<",\"checks\":"<<checks<<",\"failed\":[";
    for(std::size_t i=0;i<failed.size();++i)out<<(i?",":"")<<'"'<<failed[i]<<'"';
    out<<"],\"game_process_accessed\":false,\"hotkey_routes\":20,\"backend\":\"mock\"}\n";return failed.empty();
}

void MainWindow::refreshReadOnly(){
 auto state=readOnlySession.snapshot();EnableWindow(connectButton,!state.running);EnableWindow(gameChoice,!state.running);
 for(unsigned i=0;i<20;++i){EnableWindow(optionButtons[i],FALSE);if(text(optionStates[i])!="UNAVAILABLE")SetWindowTextW(optionStates[i],L"UNAVAILABLE");}
 auto label=state.verified?L"ON":L"OFF";if(text(GetDlgItem(window,27))!=(state.verified?"ON":"OFF"))SetWindowTextW(GetDlgItem(window,27),label);
 std::string message=state.verified?"Read-only player verified. Gameplay features remain unavailable.":state.detail;
 if(text(status)!=message)SetWindowTextW(status,wide(message).c_str());
}

bool MainWindow::readOnlyUiTest(const std::wstring& path){
 if(!readOnlyMode||!nascar26)return false;refreshReadOnly();bool pass=true;unsigned count=0;
 for(unsigned i=0;i<20;++i){auto* d=n26catalog::byId(i+1);pass=pass&&text(optionButtons[i])==d->name&&text(keyLabels[i])==d->keyName&&!IsWindowEnabled(optionButtons[i]);featureAction(i+1);hotkeyAction(i);++count;}
 pass=pass&&!readOnlySession.snapshot().running&&!readOnlySession.snapshot().verified&&!n26integration&&text(GetDlgItem(window,27))=="OFF";
 std::ofstream f{std::filesystem::path(path)};f<<"{\"passed\":"<<(pass?"true":"false")<<",\"visible_original_options\":"<<count<<",\"game_accessed\":false,\"activation_routes_denied\":true}";return pass;
}
