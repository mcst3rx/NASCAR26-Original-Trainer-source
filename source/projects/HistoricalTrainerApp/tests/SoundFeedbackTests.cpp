#include "MockProcessMemory.h"
#include "../AppController.h"
#include "../ui/SoundFeedback.h"
#include <fstream>
#include <filesystem>
#include <iostream>
using namespace historical;
using namespace app;
static void require(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
struct Fixture {
    std::uint64_t now=0;MockProcessMemory memory;Scheduler scheduler;
    std::vector<bool> heard;bool throwAudio=false,failAudio=false;unsigned calls=0;
    SoundFeedback sound;AppController controller;
    ViewCallbacks view(){ViewCallbacks v;v.beep=[this](bool on,bool){sound.confirmed(on);};return v;}
    Fixture():scheduler([this]{return now;}),sound([this](bool on){++calls;if(throwAudio)throw std::runtime_error("audio unavailable");if(failAudio)return false;heard.push_back(on);return true;}),controller(memory,scheduler,Behavior::SafeIntegration,view()){
        controller.initializeView();controller.connect();auto& c=controller.engine();
        for(const auto& h:Hooks){c.S[h.slot]=memory.sources[h.slot];c.T[h.slot]=memory.addAllocation(0x30000000+static_cast<Address>(h.slot)*0x10000);}
        c.S[12]=memory.sources[12];c.S[13]=memory.sources[13];c.T[12]=c.T[13]=1;memory.writes.clear();
    }
    void advance(unsigned by){now+=by;scheduler.pump();}
};
struct Expected {int slot;unsigned offset,first,delay,second;bool toggle;};
static constexpr Expected spec[]={
    {0,0x26,1,0,0,true},{1,0x26,1,0,0,true},{2,0x26,1,0,0,true},{3,0x29,1,0,0,true},
    {4,0x9a,1,0,0,true},{4,0x9e,1,0,0,true},{4,0xa2,1,0,0,true},{5,0x21,1,0,0,true},
    {4,0xa6,1,0,0,true},{6,0x53,1,0,0,true},{7,0x27,1,0,0,true},{8,0x72,1,500,0,false},
    {8,0x72,2,500,2,false},{10,0x16a,1,0,0,true},{10,0x15e,1,500,0,false},
    {10,0x162,1,500,0,false},{10,0x166,1,500,0,false},{14,0x28,1,250,0,false}
};
struct Result{std::string name;bool pass;};static std::vector<Result> results;
template<class F>void test(std::string name,F f){try{f();results.push_back({name,true});}catch(const std::exception& e){results.push_back({name,false});std::cerr<<name<<": "<<e.what()<<'\n';}}
int wmain(int argc,wchar_t** argv){
    if(argc!=2)return 2;
    for(unsigned i=0;i<18;++i)test("route-and-sound-option-"+std::to_string(i+1),[i]{
        Fixture click,key;click.controller.setMute(false);key.controller.setMute(false);auto e=spec[i];
        auto at=click.controller.engine().T[e.slot]+e.offset;
        click.controller.dispatch(i+1);key.controller.hotkeyMessage(i);
        require(click.memory.word(at)==e.first&&key.memory.word(at)==e.first,"same historical first write");
        require(click.controller.active(i+1)==key.controller.active(i+1),"same visual state");
        require(click.heard==std::vector<bool>{true}&&click.heard==key.heard,"one successful action cue");
        if(e.toggle){click.controller.dispatch(i+1);key.controller.hotkeyMessage(i);require(click.heard==std::vector<bool>({true,false}),"one disable cue");}
        else {click.controller.dispatch(i+1);key.controller.hotkeyMessage(i);require(click.calls==1&&key.calls==1,"busy pulse has no second cue");click.advance(e.delay);key.advance(e.delay);require(click.heard==std::vector<bool>{true},"no invented completion cue");}
        require(click.memory.word(at)==e.second&&key.memory.word(at)==e.second,"historical second write");
        require(click.memory.writes.size()==2&&key.memory.writes.size()==2,"same write count");
        for(unsigned n=0;n<2;++n)require(click.memory.writes[n].address==key.memory.writes[n].address&&click.memory.writes[n].bytes==key.memory.writes[n].bytes,"byte-for-byte route parity");
        require(click.heard==key.heard,"same sound sequence");
    });
    test("existing-mute-default-and-unmute",[]{Fixture f;f.controller.dispatch(1);f.controller.hotkeyMessage(0);require(f.calls==0,"default mute suppresses both");f.controller.setMute(false);f.controller.dispatch(1);f.controller.hotkeyMessage(0);require(f.heard==std::vector<bool>({true,false}),"unmute restores both");f.controller.setMute(true);f.controller.dispatch(1);f.controller.hotkeyMessage(0);require(f.calls==2,"mute suppresses both again");});
    for(bool disabling:{false,true})test(disabling?"failed-disable-silent":"failed-enable-silent",[disabling]{Fixture f;f.controller.setMute(false);if(disabling)f.controller.dispatch(1);f.heard.clear();f.calls=0;auto at=f.controller.engine().T[0]+0x26;f.memory.failingWrites[at]=1;f.controller.dispatch(1);require(f.calls==0,"failed write never sounds");require(f.controller.state()==State::Faulted,"existing failure transition unchanged");});
    for(bool throwing:{false,true})test(throwing?"throwing-audio-cannot-block-feature":"unavailable-audio-cannot-block-feature",[throwing]{Fixture f;f.controller.setMute(false);f.throwAudio=throwing;f.failAudio=!throwing;auto at=f.controller.engine().T[0]+0x26;f.controller.dispatch(1);require(f.controller.active(1)&&f.memory.word(at)==1,"enable unaffected");f.controller.hotkeyMessage(0);require(!f.controller.active(1)&&f.memory.word(at)==0,"disable unaffected");require(f.controller.state()==State::Ready&&f.calls==2,"audio cosmetic only");require(f.controller.stop(),"restore unaffected");require(f.calls==2,"shutdown does not invent disable sound");});
    test("disconnected-actions-silent",[]{Fixture f;f.controller.setMute(false);f.controller.stop();f.controller.dispatch(1);f.controller.hotkeyMessage(0);require(f.calls==0,"no disconnected sound");});
    test("invalid-live-editor-no-extra-cue",[]{Fixture f;f.controller.setMute(false);f.controller.dispatch(1);require(f.calls==1,"successful flag write sounds");auto at=f.controller.engine().T[0]+0x2a;auto before=f.memory.word(at);f.controller.setEditor(0x410,"bad");f.advance(1000);require(f.calls==1&&f.memory.word(at)==before,"invalid editor update neither writes nor adds cue");});
    test("nonbinary-historical-flag-silent",[]{Fixture f;f.controller.setMute(false);auto at=f.controller.engine().T[0]+0x26;f.memory.seed(at,little32(2));f.controller.dispatch(1);require(f.calls==0&&f.memory.word(at)==2,"nonbinary flag is preserved without sound");});
    unsigned passed=0;std::ofstream out{std::filesystem::path(argv[1])};out<<"{\"backend\":\"mock\",\"audio_played\":false,\"game_process_accessed\":false,\"tests\":[";
    for(unsigned i=0;i<results.size();++i){auto& r=results[i];passed+=r.pass?1:0;if(i)out<<',';out<<"{\"name\":\""<<r.name<<"\",\"passed\":"<<(r.pass?"true":"false")<<'}';}
    out<<"],\"passed\":"<<passed<<",\"failed\":"<<results.size()-passed<<"}\n";
    std::cout<<passed<<" passed / "<<results.size()-passed<<" failed\n";return passed==results.size()?0:1;
}
