#pragma once
#include <array>
#include <cstdint>
#include <string>
#include <stdexcept>
namespace ro {
constexpr const char* ExpectedHash="aa0952e649126e5b4c78efd764a3773d261db23c01f33d4d8a87c3e91eae9b79";
struct Reader {virtual ~Reader()=default;virtual bool read(uint64_t,void*,size_t)=0;virtual bool alive()=0;uint64_t base=0;};
struct Binding {std::array<uint64_t,17> data{};bool operator==(const Binding& x)const{return data==x.data;}bool operator!=(const Binding& x)const{return !(*this==x);}uint64_t owner()const{return data[0];}};
inline bool validAddress(uint64_t p,size_t n){return p>=0x10000 && p<0x7fffffffffff && n>0 && n<=4096 && p<=0x7fffffffffff-n;}
template<class T>T get(Reader& r,uint64_t p){T x{};if(!validAddress(p,sizeof x)||!r.read(p,&x,sizeof x))throw std::runtime_error("POINTER_OR_READ_BOUNDS");return x;}
inline Binding probe(Reader& r,uint64_t owner){
 auto q=[&](uint64_t p){return get<uint64_t>(r,p);};auto d=[&](uint64_t p){return get<uint32_t>(r,p);};
 auto need=[](bool b,const char* why){if(!b)throw std::runtime_error(why);};
 need(r.alive(),"PROCESS_EXITED");need(owner%4==0,"OWNER_ALIGNMENT");need(q(owner)==r.base+0x87c97e0,"VEHICLE_TYPE");need(d(owner+0x130)==1,"PLAYER_ROLE");
 auto provider=q(owner+0x2468);need(q(provider)==r.base+0x87ccc08&&q(provider+0x30)==owner,"PROVIDER_BACKREF");
 auto index=d(provider+0x28);need(index<=3&&index==(d(owner+0x134)&3),"PLAYER_INDEX");auto context=q(provider+8);auto registry=q(context+0x18);
 need(q(registry)==r.base+0x87cce40&&q(registry+0x60+index*8)==provider,"REGISTRY_MEMBERSHIP");auto manager=q(context);
 need(q(owner+0x98)==manager&&q(manager)==r.base+0x87cc1b0,"MANAGER_RELATION");auto revision=d(manager+0xc2c),reset=d(manager+0x800);
 auto input=q(provider+0x10);need(q(input)==r.base+0x87c8130&&q(input+0x18)==owner,"CONTROLS_BACKREF");
 auto primary=q(provider+0x40),secondary=q(provider+0x38),active=q(provider+0x48);
 need(q(primary)==r.base+0x87cccc0&&q(primary+8)==context&&q(primary+0x10)==provider&&q(primary+0x70)==owner&&q(primary+0x78)==input,"MANUAL_DRIVER_GRAPH");
 need(active==primary,"MANUAL_CONTROL_UNAVAILABLE");Binding b;b.data={owner,provider,context,registry,manager,input,primary,secondary,index,revision,reset,active,0,0,0,0,0};
 for(uint64_t i=0;i<4;++i){auto t=owner+0x168+i*0x478;need(d(t+0x1e0)==i&&d(t+0x260)==i,"TIRE_ORDINAL");need(q(t+0x230)==t+0x418&&q(t+0x238)==0x70737553&&q(t+0x268)==owner,"TIRE_SELF_OR_OWNER");b.data[12+i]=t;}
 need(d(manager+0xc2c)==revision&&d(manager+0x800)==reset&&q(provider+0x48)==active&&q(owner+0x2468)==provider&&q(registry+0x60+index*8)==provider,"GENERATION_CHANGED_DURING_READ");need(r.alive(),"PROCESS_EXITED");return b;
}
inline bool supportedManifest(const std::string& s){auto p=s.find("\"buildid\"");if(p==std::string::npos)return false;p=s.find('"',p+9);if(p==std::string::npos)return false;auto end=s.find('"',p+1);return end!=std::string::npos&&s.substr(p+1,end-p-1)=="25836882";}
inline bool permitsGameplay(unsigned){return false;} // Phase2D: all entry routes deny mutation.
}
