#include "Fleet.h"
#include <iostream>
#include <stdexcept>
struct Mock:batch::Memory {
 bool live=true,queued=false,dirty=false,failRestore=false;unsigned installed=0,removed=0;
 bool connect(std::string&)override{live=true;return true;}
 bool alive()const override{return live;}
 batch::Result install(const batch::Target& t,std::uint32_t)override{++installed;dirty=true;queued=t.pulse||batch::diagnostic(t.id);return{true,false,"installed"};}
 batch::Result remove()override{if(failRestore)return{false,true,"RESTORE FAILURE"};++removed;dirty=queued=false;return{true,false,"restored"};}
 batch::Result arm()override{queued=true;return{true,false,"armed"};}
 bool pending()override{return queued;}void close()override{live=false;}
};
int main(){unsigned checks=0;auto ck=[&](bool b){++checks;if(!b){std::cerr<<"FAIL Fleet check "<<checks<<std::endl;std::exit(1);}};
 std::vector<Mock*> refs;batch::Fleet f([&](){auto p=std::make_unique<Mock>();refs.push_back(p.get());return p;});
 ck(f.connect());ck(f.action(4,0));ck(f.active(4));ck(f.action(8,0));ck(refs.size()==2);ck(f.active(4)); // separate owned sites (native failed bindings remain blocked)
 ck(f.action(12,0));ck(f.active(4)&&!f.active(12));ck(!f.action(13,0));ck(refs[2]->installed==1);
 refs[2]->queued=false;f.poll();ck(f.status.find("READY")!=std::string::npos);ck(f.action(13,0));ck(refs[2]->removed==1&&refs[2]->installed==2);ck(f.active(4));
 ck(f.action(4,0));ck(!f.active(4));ck(refs[1]->dirty&&refs[2]->dirty); // OFF one does not stop another
 ck(f.action(4,0));refs[0]->failRestore=true;ck(!f.disconnect());ck(f.dirty());ck(!refs[1]->dirty&&!refs[2]->dirty); // restore every other entry even after a failure
 refs[0]->failRestore=false;ck(f.disconnect());ck(!f.dirty()&&!f.connected());
 ck(f.connect());ck(f.action(4,0));refs.back()->live=false;f.poll();ck(!f.active(4));ck(f.disconnect());
 std::cout<<checks<<" Fleet lifecycle checks PASS; mock only, not gameplay validation\n";
}
