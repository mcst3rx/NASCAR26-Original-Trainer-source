#include "CaptureSource.h"
#include "VisitSession.h"
#include "VisitTransaction.h"
#include "VehicleMock.h"
#include <iostream>
using M=vehicle::Mock;
int main(){unsigned checks=0,failed=0;auto ck=[&](bool b,const char* name){++checks;if(!b){++failed;std::cerr<<name<<'\n';}};
 // Same recovered AOB matcher and full source guard used by the Windows backend.
 for(unsigned offset:{0u,1u,4093u,12000u}){
  batch::Bytes image(offset,0x90);image.insert(image.end(),capture26::Guard.begin(),capture26::Guard.end());
  auto hits=capture26::matches(image);ck(hits.size()==1&&hits[0]==offset,"source resolves at arbitrary offset");
  ck(capture26::source(batch::Bytes(image.begin()+offset,image.end())),"complete enclosing instruction guard");
  image.insert(image.end(),capture26::Guard.begin(),capture26::Guard.end());ck(capture26::matches(image).size()==2,"duplicate signature is ambiguous");
 }
 for(std::size_t i=0;i<capture26::Guard.size();++i){auto changed=capture26::Guard;changed[i]^=1;
  ck(!capture26::source(changed),"every changed instruction/context byte refuses strict source");
  ck(capture26::matches(changed).size()==(capture26::Mask[i]?0u:1u),"wildcards distinguished from source instruction validation");
 }
 ck(capture26::matches({}).empty(),"empty executable coverage has no fallback");
 const std::uint64_t otherOwner=0x1500000,otherAdapter=0x1600000,otherPhysics=0x1700000;
 for(auto selected:{M::Physics,otherPhysics}){
  auto memory=std::make_unique<M>();auto* m=memory.get();m->requireCapture=true;m->capturedPhysics=selected;
  m->populate(otherOwner,otherAdapter,otherPhysics);vehicle::Session v(std::move(memory));v.begin(false);v.confirm();vehicle::Binding b;
  ck(v.visitBinding(b)&&b.physics==selected,"two valid registrations resolved by execution capture only");
  ck(m->captureAttempts==1&&m->visitInstalled&&m->writes==0,"capture producer prepared before heap acquisition without gameplay data write");
  m->put(selected+0x128,0x990000);m->put(0x990000,0);m->putf(0x990004,.001f);m->putf(selected+0xe8,20);
  visits::Session visit(v);ck(visit.action(17),"selected player action connected");
  ck(career::q(m->visitState,16)==selected&&career::q(m->visitState,32)==selected,"published capture and validated binding agree");
  ck(!visit.action(15)&&m->visitPublications==1,"no concurrent action or backlog");
  visit.poll(true);ck(!visit.busy(),"one receipt consumes intent");
  m->capturedPhysics=selected==M::Physics?otherPhysics:M::Physics;
  visit.poll(true);ck(!m->visitInstalled&&!v.current(),"changed capture retires published permission and player binding");
  ck(v.disconnect()&&m->writes==0,"disconnect restores producer without motion compensation");
 }
 for(auto selected:{std::uint64_t(0),std::uint64_t(0x12345678)}){
  auto memory=std::make_unique<M>();auto* m=memory.get();m->requireCapture=true;m->capturedPhysics=selected;
  vehicle::Session v(std::move(memory));v.begin(false);ck(!v.ready()&&m->visitInstalled,"no capture or unmatched capture does not authorize heap candidate");
  m->capturedPhysics=M::Physics;v.poll(true);v.confirm();ck(v.current(),"fresh capture automatically reacquires with no saved action");
  ck(m->visitPublications==0&&m->writes==0,"acquisition waiting cannot replay an action");ck(v.disconnect()&&!m->visitInstalled,"capture-only disconnect cleanup");
 }
 for(bool ambiguous:{false,true}){
  auto memory=std::make_unique<M>();auto* m=memory.get();m->requireCapture=true;m->captureFailure=true;m->captureUnknown=ambiguous;
  vehicle::Session v(std::move(memory));v.begin(false);v.poll(true);v.poll(true);
  ck(!v.ready()&&m->captureAttempts==1,"source/install refusal holds automatic reacquisition");ck(m->visitPublications==0&&m->writes==0,"source failure never publishes command");
 }
 {
  auto memory=std::make_unique<M>();auto* m=memory.get();m->requireCapture=true;m->capturedPhysics=M::Physics;
  m->put(M::provider()+0x48,M::provider()+0xa00);vehicle::Session v(std::move(memory));v.begin(false);v.confirm();
  ck(!v.current(),"captured secondary driver still fails primary-driver guard");
 }
 {
  auto memory=std::make_unique<M>();auto* m=memory.get();m->requireCapture=true;m->capturedPhysics=M::Physics;m->blockScan=true;
  vehicle::Session v(std::move(memory));v.begin(true);while(!m->scanEntered)std::this_thread::yield();
  ck(v.disconnect()&&!m->visitInstalled&&!m->alive(),"disconnect joins pending acquisition before restoring producer");
  ck(!v.ready()&&m->visitPublications==0,"delayed acquisition cannot publish after disconnect");
 }
 {
  auto memory=std::make_unique<M>();auto* m=memory.get();m->requireCapture=true;m->capturedPhysics=M::Physics;
  vehicle::Session v(std::move(memory));v.begin(false);v.confirm();m->put(M::Physics+0x128,0x990000);m->put(0x990000,0);m->putf(0x990004,.001f);
  visits::Session visit(v);m->visitFail=true;ck(!visit.action(17)&&visit.faulted(),"ambiguous capture-backed publication remains UNKNOWN");
  visit.poll(true);ck(!visit.action(17)&&m->visitPublications==1,"UNKNOWN no retry even with valid capture");ck(visit.disconnect()&&m->writes==0,"UNKNOWN cleanup does not clear impulse or restore momentum");
 }
 // Coupled installation/removal: three five-byte CALLs plus seven-byte producer.
 const std::vector<batch::Bytes> original={{0xe8,1,2,3,4},{0xe8,2,3,4,5},{0xe8,3,4,5,6},{0x48,0x8b,0x49,0x10,0x48,0x85,0xc9}};
 const std::vector<batch::Bytes> installed={{0xe8,7,8,9,0},{0xe8,8,9,0,1},{0xe8,9,0,1,2},{0xe9,1,2,3,4,0x90,0x90}};
 for(bool removal:{false,true})for(unsigned bad=0;bad<4;++bad)for(unsigned mode=0;mode<4;++mode){
  auto before=removal?installed:original,after=removal?original:installed,memory=before;bool fail=true;unsigned writes=0;
  if(mode==0)memory[bad][1]=0xff;
  auto read=[&](unsigned i,batch::Bytes& b){b=memory[i];return true;};
  auto patch=[&](unsigned i,const batch::Bytes& b){++writes;if(i==bad&&fail&&mode){fail=false;if(mode==2)memory[i]=b;if(mode==3)memory[i][1]=0xfe;return false;}memory[i]=b;return true;};
  auto result=visits::coupled(before,after,read,patch);
  ck(!result.ok,"four-source partial transaction refused");ck(result.uncertain==(mode==3),"foreign partial bytes remain UNKNOWN");
  ck(mode==0?writes==0:mode==3?memory[bad][1]==0xfe:memory==before,"rollback touches only exact owned bytes");
 }
 auto memory=original;auto read=[&](unsigned i,batch::Bytes& b){b=memory[i];return true;};auto patch=[&](unsigned i,const batch::Bytes& b){memory[i]=b;return true;};
 ck(visits::coupled(original,installed,read,patch).ok,"capture producer and three visits install together");
 ck(visits::coupled(installed,original,read,patch).ok&&memory==original,"all seven capture bytes restored exactly");
 std::cout<<"Reference capture checks="<<checks<<" failed="<<failed<<'\n';return failed?1:0;
}
