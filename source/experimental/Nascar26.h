#pragma once
#include <array>
#include <cstdint>
#include <memory>
#include <string>
#include <chrono>
namespace n26 {
using Bytes=std::array<unsigned char,20>;
inline constexpr std::uint64_t LapGetterRva=0x443fbc0;
inline constexpr Bytes Original{0x8b,0x02,0x48,0x8d,0x92,0x70,0x01,0,0,0x3b,0xc8,0x0f,0x4f,0xc1,0x8b,0xc8,0x49,0x83,0xe8,0x01};
inline constexpr const char* BuildHash="fc57a3c3f5ae063daa9e4346f551a1b61eb741784aa0004111b1303c4d2f30bb";
// Independent NASCAR26 loop replacement. Current record dword only; no one-past write.
inline Bytes replacement(unsigned laps){return {0xb8,static_cast<unsigned char>(laps),static_cast<unsigned char>(laps>>8),static_cast<unsigned char>(laps>>16),static_cast<unsigned char>(laps>>24),0x89,0x02,0x48,0x8d,0x92,0x70,0x01,0,0,0x8b,0xc8,0x49,0x83,0xe8,0x01};}
// Retry eligibility is narrower than !uncertain. Only a proven pre-patch
// thread-census refusal may defer cleanup; access denial and attempted writes never do.
enum class CleanupDisposition { None, DeferredNoPatch };
struct Result { bool ok=false; bool uncertain=false; std::string message;
    CleanupDisposition cleanup=CleanupDisposition::None; bool neutralVerified=false;
};
struct Memory {
    virtual ~Memory()=default;
    virtual bool connect(std::string&)=0;
    virtual bool alive()const=0;
    virtual bool verify(std::string&)=0;
    virtual bool read(Bytes&)=0;
    virtual Result change(const Bytes&,const Bytes&)=0;
    virtual void close()=0;
};
class Integration {
    Memory& memory;
    Bytes installed{};
    bool connected_=false,on_=false,uncertain_=false;
    bool timed_=false;std::chrono::steady_clock::time_point deadline_;
public:
    std::string status="Disconnected. NASCAR 26 development / unreleased.";
    explicit Integration(Memory& m):memory(m){}
    bool connected()const{return connected_;}
    bool on()const{return on_;}
    bool dirty()const{return on_||uncertain_;}
    static bool available(unsigned id){return id==18;}
    bool connect(){
        if(connected_)return true;
        connected_=memory.connect(status);return connected_;
    }
    void poll(){if(connected_&&!memory.alive()){memory.close();connected_=on_=uncertain_=false;status="Process exited. Session invalidated; reconnect explicitly.";}}
    bool pulse(unsigned laps){if(!enable(18,laps))return false;timed_=true;deadline_=std::chrono::steady_clock::now()+std::chrono::milliseconds(250);status="Edit Laps sent / 250 ms action window. Gameplay PASS requires in-game observation.";return true;}
    void pump(){poll();if(timed_&&std::chrono::steady_clock::now()>=deadline_){timed_=false;disable();}}
    bool enable(unsigned id,unsigned laps){
        poll();
        if(!available(id)){status="UNAVAILABLE - RESEARCH REQUIRED";return false;}
        if(!connected_){status="Connect to the exact NASCAR 26 build first.";return false;}
        if(dirty()){status="Disable and verify restoration before another change.";return false;}
        if(laps<1||laps>10000){status="Enter a progress value from 1 to 10000. Active-race completion experiment.";return false;}
        if(!memory.verify(status))return false;
        Bytes read{};if(!memory.read(read)||read!=Original){status="SOURCE MISMATCH / READ FAILED: no patch attempted.";return false;}
        installed=replacement(laps);auto r=memory.change(Original,installed);uncertain_=r.uncertain;on_=r.ok;
        status=r.ok?"ON - active race-progress experiment. Gameplay effect UNVERIFIED; return to the same race.":r.message;return r.ok;
    }
    bool disable(){
        timed_=false;poll();if(!connected_||!dirty())return true;
        if(uncertain_){status="RESTORE UNCERTAIN: stop testing. Keep this app open and exit the game normally; preserve the log.";return false;}
        auto r=memory.change(installed,Original);uncertain_=r.uncertain;
        if(r.ok){on_=false;status="OFF - original active-race loop restored. Already changed progress/results are not rolled back.";return true;}
        status=r.message;return false;
    }
    bool disconnect(){if(!disable())return false;memory.close();connected_=false;status="Disconnected; no owned code patch remains.";return true;}
};
std::unique_ptr<Memory> windowsMemory();
int chooseGame();
int runWindow(void* instance,bool smoke=false);
}
