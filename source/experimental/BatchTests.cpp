#include "Batch.h"
#include <iostream>
#include <stdexcept>
#include <set>
struct Mock:batch::Memory {
 bool live=false,valid=true,dirty=false,queued=false,fail=false,uncertain=false;unsigned writes=0,arms=0;batch::Bytes source;
 bool connect(std::string& s)override{live=valid;s=valid?"ok":"BUILD MISMATCH";return live;}
 bool alive()const override{return live;}
 batch::Result install(const batch::Target& t,std::uint32_t)override{if(fail)return{false,uncertain,"TARGET MISMATCH"};source=t.original;dirty=true;queued=t.pulse;++writes;return{true,false,"installed"};}
 batch::Result remove()override{if(fail)return{false,true,"RESTORE FAILURE"};dirty=queued=false;++writes;return{true,false,"restored"};}
 batch::Result arm()override{if(fail)return{false,uncertain,"arm failed"};queued=true;++arms;return{true,false,"armed"};}
 bool pending()override{return queued;}
 void close()override{live=dirty=queued=false;}
};
int main(){unsigned checks=0;auto ck=[&](bool b){++checks;if(!b)throw std::runtime_error("check "+std::to_string(checks));};std::set<unsigned> ids;
 for(const auto&t:batch::Targets){
  ck(ids.insert(t.id).second);ck(t.original.size()>=5&&t.original.size()<=8);ck(t.guardRva<=t.site);ck(t.site+t.original.size()<=t.guardRva+t.guard.size());ck(t.code.size()<4091);
  Mock m;batch::Session s(m);ck(!s.action(t.id,90));ck(s.connect());ck(s.action(t.id,90));ck(s.id()==t.id&&s.dirty());ck(!s.action(t.id==4?5:4,90));ck(m.writes==1);
  if(t.pulse){ck(!s.action(t.id,90));ck(m.arms==0);m.queued=false;ck(s.action(t.id,90));ck(m.arms==1);ck(s.dirty());}else{ck(s.action(t.id,90));ck(!s.dirty());ck(s.action(t.id,90));}
  m.fail=true;ck(!s.disconnect());ck(s.dirty()&&s.connected());ck(!s.action(t.id,90));m.fail=false;ck(s.disconnect());ck(!s.dirty()&&!s.connected());
  ck(s.connect());ck(s.action(t.id,90));m.live=false;s.poll();ck(!s.connected()&&!s.dirty()&&s.id()==0);
 }
 for(unsigned id:{1u,2u,3u,18u}){Mock m;batch::Session s(m);ck(s.connect());ck(!s.action(id,90));ck(m.writes==0);}
 for(unsigned id:{10u,11u})for(double v:{-1.,301.,std::numeric_limits<double>::infinity(),std::numeric_limits<double>::quiet_NaN()}){Mock m;batch::Session s(m);ck(s.connect());ck(!s.action(id,v));ck(m.writes==0);}
 {Mock m;batch::Session s(m);m.valid=false;ck(!s.connect());ck(!s.action(4,0));ck(m.writes==0);}
 {Mock m;batch::Session s(m);ck(s.connect());m.fail=true;ck(!s.action(4,0));ck(!s.dirty());m.uncertain=true;ck(!s.action(4,0));ck(s.dirty());ck(!s.disconnect());m.live=false;s.poll();ck(!s.dirty());}
 std::uint32_t bits=0;float expected=90.0f/1.7916660308837890625f+254.0f;std::uint32_t expectedBits;std::memcpy(&expectedBits,&expected,4);ck(batch::valueBits(10,90,bits)&&bits==expectedBits);ck(batch::valueBits(11,125,bits)&&bits==0x3fa00000);
 std::cout<<checks<<" checks PASS; batch mock only\n";
}
