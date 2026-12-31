#pragma once
#include "ProcessMemory.h"
#include "Scheduler.h"
#include "NumericInputAdapter.h"
#include "ErrorHandling.h"
#include <map>
namespace app {
struct ViewCallbacks {
    std::function<void(unsigned,const std::string&)> editor;
    std::function<bool(unsigned,unsigned,unsigned)> hotkey;
    std::function<void(unsigned,bool)> option;
    std::function<void(bool,bool)> beep;
};
class AppController final:public historical::Ports {
    using Address=historical::Address;using Bytes=historical::Bytes;using Done=historical::Done;
    enum class TaskKind { Option,Update };
    struct Context { TaskKind kind=TaskKind::Option;unsigned option=0; } context;
    struct Cave { unsigned size;int slot=-1;Address source=0; };
    struct Site { int slot;Address at,allocation;Bytes original;bool restored=false; };
    struct Protection { unsigned size;std::uint32_t original; };
    ProcessMemory& memory;
    Scheduler& scheduler;
    Behavior behavior;
    ViewCallbacks view;
    std::unique_ptr<historical::Trainer> core;
    std::map<Address,Cave> caves;
    std::map<Address,Site> sites;
    std::map<Address,Protection> protections;
    std::map<unsigned,std::string> editors;
    std::array<bool,19> visuals{};
    std::atomic<bool> cancelScan{false};
    unsigned scans=0;
    int openedPid=0; // Separate from core.pid, which OpenGame zeroes before enumeration.
    bool restoring=false;
    State current=State::Disconnected;
    void guarded(Done,Context);
    void refreshState();
    void checkScanCancelled();
    const historical::Hook* identifyCave(const Bytes&)const;
    bool protectedWrite(Address,Address,const Bytes&);
    bool restoreSite(Site&);
    void restoreProtections();
    void noteSite(Address,const Bytes&,bool);
    void inspectCapturedPointer();
public:
    ErrorHandling errors;
    AppController(ProcessMemory&,Scheduler&,Behavior=Behavior::SafeIntegration,ViewCallbacks={});
    ~AppController()override;
    historical::Trainer& engine(){return *core;}
    const historical::Trainer& engine()const{return *core;}
    State state()const{return current;}
    bool active(unsigned n)const{return visuals.at(n-1);}
    std::size_t retainedAllocations()const{return caves.size();}
    void initializeView();
    void connect();
    void dispatch(unsigned number);
    void hotkeyMessage(std::int64_t id);
    bool stop();
    void setEditor(unsigned field,const std::string& text){editors[field]=text;}
    void setMute(bool value){core->mute=value;}
    void setAllHotkeys(bool value){core->allHotkeys=value;}
    void pump(){scheduler.pump();}
    historical::SystemInfo systemInfo()override;
    bool query(Address,Address,historical::Region&)override;
    Address allocate(Address,Address,std::uint32_t,std::uint32_t,std::uint32_t)override;
    bool free(Address,Address,Address,std::uint32_t)override;
    bool read(Address,Address,std::uint8_t*,std::size_t)override;
    bool write(Address,Address,const Bytes&,bool)override;
    bool protect(Address,Address,unsigned,std::uint32_t,std::uint32_t&)override;
    Bytes readScanBuffer(Address,Address,Address)override;
    std::vector<historical::Process> processes()override;
    bool processNameEqualsComparison1(const std::string&,const std::string&)override;
    bool processResponding(int)override;
    Address openProcess(std::uint32_t,bool,int)override;
    void setDebugPrivilege(unsigned)override;
    bool isWow64(Address,bool&)override;
    historical::Module firstModule(int)override;
    void processOpenError(int)override;
    void runScan(std::function<std::vector<Address>()>,historical::ScanDone)override;
    std::vector<Address> parallelScanRegions(std::vector<std::function<std::vector<Address>()>>)override;
    void delay(unsigned,Done)override;
    Bytes numericBytes(const char*,const std::optional<std::string>&)override;
    std::string scaleFloatText(const std::optional<std::string>&,float)override;
    std::optional<std::string> editorText(unsigned)override;
    void initializeEditor(unsigned,const char*)override;
    void registerHotkey(unsigned,unsigned,unsigned)override;
    void optionVisual(unsigned,std::uint32_t)override;
    void playOptionBeep(bool,bool)override;
    void resetOptionVisuals()override;
    void scanError(int,Address,Address,const char*)override;
    void baseWndProc(unsigned,std::int64_t)override{}
};
}
