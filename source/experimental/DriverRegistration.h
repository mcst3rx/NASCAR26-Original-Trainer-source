#pragma once
#include "Career.h"
#include <array>
namespace driving {
// Exact mapped prefixes saved in RACE_PROVIDER_DIRECT_CONTEXT and RACE_MANAGER_REVISION.
// Guards only: none of these instructions is patched or invoked.
inline const std::vector<std::pair<std::uint64_t,batch::Bytes>> RegistrationSources={
    {0x4436e90,{0x48,0x89,0x5c,0x24,0x08,0x48,0x89,0x74,0x24,0x10,0x57,0x48,0x83,0xec,0x20,0x83,0xba,0x30,0x01,0x00,0x00,0x01,0x49,0x8b,0xf0,0x48,0x8b,0xda,0x48,0x8b,0xf9,0x75}},
    {0x4429890,{0xff,0x81,0x2c,0x0c,0x00,0x00,0x33,0xc0,0xc1,0xe2,0x09,0x89,0x91,0x28,0x0c,0x00,0x00}},
    {0x4425470,{0x48,0x89,0x5c,0x24,0x10,0x48,0x89,0x6c,0x24,0x18,0x56,0x48,0x83,0xec,0x20,0xff,0x81,0x00,0x08,0x00,0x00,0x33,0xdb,0xff,0x81,0x2c,0x0c,0x00,0x00,0x48,0x8b,0xea}}
};
inline bool registrationSourcesMatch(batch::Memory& memory){for(const auto& s:RegistrationSources)if(!memory.sourceMatches(s.first,s.second))return false;return true;}
// Read-only facts, not a write authorization. In particular, registration alone
// does not establish Online local-device ownership or same-address lifetime reuse.
struct Registration {
    std::uint64_t owner=0,provider=0,context=0,registry=0,controls=0,driver=0,vehicleManager=0;
    std::uint64_t primaryDriver=0,secondaryDriver=0;
    std::uint32_t index=0,timeSetRevision=0,resetField=0;
    bool primaryActive=false;
    bool operator==(const Registration& x)const{return owner==x.owner&&provider==x.provider&&context==x.context&&registry==x.registry&&controls==x.controls&&driver==x.driver&&vehicleManager==x.vehicleManager&&primaryDriver==x.primaryDriver&&secondaryDriver==x.secondaryDriver&&index==x.index&&timeSetRevision==x.timeSetRevision&&resetField==x.resetField&&primaryActive==x.primaryActive;}
};
inline bool readRegistration(batch::Memory& m,std::uint64_t owner,Registration& result,std::string* reason=nullptr){
    auto reject=[&](const char* why){if(reason)*reason=why;return false;};
    using career::q;using career::d;using batch::Bytes;Bytes o,p,c,r,controls,driver,link,managerType,revision,reset,after;
    for(auto type:{0x87c8450ull,0x87cb888ull,0x87cbac0ull,0x87cae30ull,0x87c6df0ull,0x87cb940ull,0x87c60b8ull})if(!m.address(type))return reject("type_resolver");
    if(!m.alive()||!m.inspect(owner,o,0x140)||q(o,0)!=m.address(0x87c8450)||d(o,0x130)!=1||!m.inspect(owner+0x2468,link,8))return reject("owner_type_discriminator_or_provider_link");
    auto provider=q(link,0);
    if(!m.inspect(provider,p,0x50)||q(p,0)!=m.address(0x87cb888)||q(p,0x30)!=owner)return reject("provider_type_or_owner");
    auto index=d(p,0x28);if(index>3||index!=(d(o,0x134)&3))return reject("provider_index");
    auto context=q(p,8);if(!m.inspect(context,c,0x108))return reject("context_or_registry_link");auto registry=q(c,0x18);
    if(!m.inspect(registry,r,0x80)||q(r,0)!=m.address(0x87cbac0)||q(r,0x60+index*8)!=provider||q(o,0x98)!=q(c,0))return reject("registry_membership_or_manager_link");
    auto manager=q(c,0);
    if(!m.inspect(manager,managerType,8)||q(managerType,0)!=m.address(0x87cae30)||!m.inspect(manager+0xc2c,revision,4)||!m.inspect(manager+0x800,reset,4))return reject("manager_type_or_revision_read");
    auto input=q(p,0x10),active=q(p,0x48),primary=q(p,0x40),secondary=q(p,0x38);
    if(!m.inspect(input,controls,0x20)||q(controls,0)!=m.address(0x87c6df0)||q(controls,0x18)!=owner)return reject("controls_type_or_owner");
    if(!m.inspect(primary,driver,0x80)||q(driver,0)!=m.address(0x87cb940)||q(driver,8)!=context||q(driver,0x10)!=provider||q(driver,0x70)!=owner||q(driver,0x78)!=input)return reject("primary_driver_graph");
    // Race can select its provider-owned secondary driver before manual control.
    // That observation must not classify the local car as an AI opponent.
    if(active!=primary){if(!secondary||active!=secondary||!m.inspect(secondary,driver,8)||q(driver,0)!=m.address(0x87c60b8))return reject("active_driver_handoff");}
    if(!m.inspect(manager+0xc2c,after,4)||after!=revision||!m.inspect(manager+0x800,after,4)||after!=reset)return reject("revision_changed_during_read");
    if(!m.inspect(provider,after,0x50)||after!=p||!m.inspect(registry+0x60+index*8,after,8)||q(after,0)!=provider)return reject("provider_changed_during_read");
    result={owner,provider,context,registry,input,active,manager,primary,secondary,index,d(revision,0),d(reset,0),active==primary};return true;
}
}
