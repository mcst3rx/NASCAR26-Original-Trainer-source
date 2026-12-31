#pragma once
#include "Vehicle.h"
#include <map>
namespace vehicle {
class Mock final:public batch::Memory {
public:
    bool requireCapture=false,captureFailure=false,captureUnknown=false;std::uint64_t capturedPhysics=0;unsigned captureAttempts=0,visitRemovals=0;
    bool executionCaptureRequired()const override{return requireCapture;}
    batch::Result beginPlayerCapture()override{++captureAttempts;if(captureFailure)return {false,captureUnknown,"Capture source refused"};return visitInstall();}
    bool playerCapture(std::uint64_t& v)override{v=capturedPhysics;return visitInstalled&&!captureFailure;}
    bool visitInstalled=false,visitFail=false;unsigned visitPublications=0;Bytes visitState;
    batch::Result visitInstall()override{visitInstalled=true;return {true,false,"Mock visit installed"};}
    batch::Result visitPublish(const Bytes& b)override{++visitPublications;if(visitFail)return {false,true,"Mock publication ambiguity"};visitState=b;if(requireCapture)std::memcpy(visitState.data()+16,&capturedPhysics,8);return {true,false,"Mock published"};}
    bool visitRead(Bytes& b)override{b=visitState;if(b.size()==3904&&career::d(b,92)==1){putBytes(0,{});b[92]=3;b[104]=1;visitState=b;}return b.size()==3904;}
    batch::Result visitRemove()override{++visitRemovals;visitInstalled=false;visitState.clear();return {true,false,"Mock neutral/restored"};}
    inline static Mock* latest=nullptr;
    static constexpr std::uint64_t Base=0x140000000,Owner=0x500000,Adapter=0x600000,Physics=0x700000;
    std::map<std::uint64_t,unsigned char> bytes;bool live=false,good=true,complete=true,denied=false;unsigned writes=0,failWrite=0;
    std::uint64_t lifetime=1;
    std::atomic_bool blockScan{false},scanEntered{false};
    std::vector<std::string> audit;
    struct Write {std::uint64_t address;Bytes before,after;};
    std::vector<Write> writeLog;
    void recordAudit(const std::string& s)override{audit.push_back(s);}
    std::uint64_t processLifetime()const override{return lifetime;}
    void put(std::uint64_t a,std::uint64_t v,unsigned n=8){for(unsigned i=0;i<n;++i)bytes[a+i]=static_cast<unsigned char>(v>>(8*i));}
    void putf(std::uint64_t a,float v){auto b=scalar(v);for(unsigned i=0;i<4;++i)bytes[a+i]=b[i];}
    void putBytes(std::uint64_t a,const Bytes& b){for(std::size_t i=0;i<b.size();++i)bytes[a+i]=b[i];}
    static std::uint64_t provider(std::uint64_t owner=Owner){return owner+0x10000000;}
    static std::uint64_t manager(std::uint64_t owner=Owner){return provider(owner)+0x2000;}
    void registration(std::uint64_t owner){
        auto p=provider(owner),context=p+0x200,registry=p+0x400,controls=p+0x600,driver=p+0x800,secondary=p+0xa00;
        for(auto a:{p,context,registry,controls,driver,secondary,manager(owner)})for(unsigned n=0;n<0x140;++n)bytes[a+n]=0;
        put(owner+0x98,manager(owner));put(owner+0x130,1,4);put(owner+0x134,0,4);put(owner+0x2468,p);
        put(p,Base+0x87cb888);put(p+8,context);put(p+0x10,controls);put(p+0x28,0,4);put(p+0x30,owner);put(p+0x38,secondary);put(p+0x40,driver);put(p+0x48,driver);
        put(context,manager(owner));put(context+0x18,registry);put(registry,Base+0x87cbac0);put(registry+0x60,p);
        put(controls,Base+0x87c6df0);put(controls+0x18,owner);put(driver,Base+0x87cb940);put(driver+8,context);put(driver+0x10,p);put(driver+0x70,owner);put(driver+0x78,controls);
        put(secondary,Base+0x87c60b8);put(manager(owner),Base+0x87cae30);put(manager(owner)+0xc2c,1,4);put(manager(owner)+0x800,1,4);
    }
    void populate(std::uint64_t owner=Owner,std::uint64_t adapter=Adapter,std::uint64_t physics=Physics){
        for(unsigned i=0;i<0x2500;++i)bytes[owner+i]=0;
        for(unsigned i=0;i<0x180;++i){bytes[adapter+i]=0;bytes[physics+i]=0;}
        put(owner,Base+0x87c8450);put(owner+0x10,adapter);put(adapter,Base+0x880e848);put(adapter+0x10,owner+0xa0);put(adapter+0x20,physics);put(physics,adapter);
        for(unsigned i=0;i<4;++i){auto t=owner+0x168+0x478*i;put(t+0x1e0,i,4);put(t+0x260,i,4);put(t+0x238,0x70737553);put(t+0x230,t+0x418);put(t+0x268,owner);put(t+0x228,0x800000+i*64);put(t+0x418,owner+0x2488);
            for(auto off:{0x358u,0x370u,0x388u})putf(t+off,310);
            for(auto off:{0x394u,0x398u,0x39cu,0x40cu,0x410u})putf(t+off,.9f);
            putf(t+0x3b0,i%2?1.0f:1.075f);
        }
        for(auto off:{0x1354u,0x1424u})putf(owner+off,320);
        for(auto off:{0x1ce0u,0x1ce4u,0x1ce8u,0x1cecu,0x1cf0u,0x1cf4u})putf(owner+off,.2f);
        putf(physics+0x3c,1000);putf(physics+0x40,200);putf(physics+0x44,30);
        registration(owner);
    }
    Mock(){latest=this;populate();for(const auto& t:batch::Targets)putBytes(Base+t.guardRva,t.guard);
        for(const auto& t:driving::RegistrationSources)putBytes(Base+t.first,t.second);
        putBytes(Base+0x444f146,{0xf3,0x0f,0x10,0x87,0xb0,3,0,0,0xf3,0x0f,0x59,0x87,0xa0,3,0,0});
        putBytes(Base+0x444ee0f,{0xf3,0x0f,0x5d,0x97,0x0c,4,0,0,0xf3,0x0f,0x11,0x97,0x0c,4,0,0});
        putBytes(Base+0x451b50c,{0xf3,0x0f,0x58,0x43,0x6c});putBytes(Base+0x451b5aa,{0x48,0x89,0x43,0x6c,0x48,0x89,0x43,0x74});
    }
    bool connect(std::string& s)override{live=good;s=good?"mock connected":"build mismatch";return live;}
    bool alive()const override{return live;}void close()override{live=false;}
    bool verifyData(std::string&)override{return good&&live;}
    std::uint64_t moduleBase()const override{return Base;}
    batch::Result install(const batch::Target&,std::uint32_t)override{return {false,false,"No code hook"};}
    batch::Result remove()override{return {true,false,"No hook"};}batch::Result arm()override{return {false,false,"No hook"};}bool pending()override{return false;}
    bool inspect(std::uint64_t a,Bytes& b,std::size_t n)override{b.clear();if(!live)return false;for(std::size_t i=0;i<n;++i){auto it=bytes.find(a+i);if(it==bytes.end())return false;b.push_back(it->second);}return true;}
    bool dataScan64(std::uint64_t pattern,std::vector<std::uint64_t>& out,const std::atomic_bool& cancel,std::string&)override{scanEntered=true;while(blockScan&&!cancel)std::this_thread::yield();out.clear();if(!complete||cancel)return false;for(auto it:bytes)if(it.first%8==0){Bytes b;if(inspect(it.first,b,8)&&q(b,0)==pattern)out.push_back(it.first);}return true;}
    batch::DataOutcome detailOutcome=batch::DataOutcome::Unspecified;
    unsigned detailRemaining=0;std::uint64_t detailAddress=0;Bytes detailObserved=scalar(.9999f);bool changeGenerationOnDetail=false;
    batch::DataResult compareDataDetailed(std::uint64_t a,const Bytes& expected,const Bytes& desired)override{
        if(!detailRemaining||(detailAddress&&a!=detailAddress))return {compareData(a,expected,desired),batch::DataOutcome::Unspecified,{}};
        --detailRemaining;
        if(changeGenerationOnDetail)put(manager()+0xc2c,2,4);
        if(detailOutcome==batch::DataOutcome::CompareChanged){putBytes(a,detailObserved);return {{false,false,"Concurrent pre-write change"},detailOutcome,detailObserved};}
        if(detailOutcome==batch::DataOutcome::WriteFailed)return batch::classifyDataWrite(false,0,desired,true,expected);
        auto applied=compareData(a,expected,desired);if(!applied.ok)return {applied,batch::DataOutcome::Unspecified,{}};
        if(detailOutcome==batch::DataOutcome::ReadbackChanged){putBytes(a,detailObserved);return batch::classifyDataWrite(true,desired.size(),desired,true,detailObserved);}
        return batch::classifyDataWrite(true,desired.size(),desired,false,{});
    }
    batch::Result compareData(std::uint64_t a,const Bytes& expected,const Bytes& desired)override{Bytes b;if(denied||!inspect(a,b,expected.size())||b!=expected||desired.size()>12)return {false,false,"Refused"};if(failWrite&&writes+1==failWrite){failWrite=0;return {false,false,"Forced failure"};}writeLog.push_back({a,expected,desired});putBytes(a,desired);++writes;return {true,false,"Written"};}
};
}
