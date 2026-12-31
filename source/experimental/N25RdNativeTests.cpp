#include "../projects/HistoricalTrainer/HistoricalTrainer.h"
#include <windows.h>
#include <array>
#include <cstring>
#include <iostream>
using historical::Bytes;
int main(){unsigned checks=0,failed=0;auto ck=[&](bool x,const char* n){++checks;if(!x){++failed;std::cerr<<n<<'\n';}};
 auto code=static_cast<unsigned char*>(VirtualAlloc(nullptr,4096,MEM_COMMIT|MEM_RESERVE,PAGE_EXECUTE_READWRITE));if(!code)return 2;
 auto body=historical::hookFor(11).instructions;std::memcpy(code,body.data(),body.size());code[50]=0xe9;std::int32_t delta=0x100-55;std::memcpy(code+51,&delta,4);
 const unsigned char tail[]={0x49,0x89,0x00,0xc3};std::memcpy(code+0x100,tail,4);
 using Fn=void(*)(void*,void*,std::uint64_t*);auto fn=reinterpret_cast<Fn>(code);
 for(unsigned mode=0;mode<5;++mode)for(std::uint32_t value:{0u,1u,9999u,999999999u}){
    std::array<unsigned char,0x140> owner{};std::array<unsigned char,0x80> wallet{};std::uint64_t result=0;
    auto p=reinterpret_cast<std::uint64_t>(wallet.data()),o=reinterpret_cast<std::uint64_t>(owner.data());
    std::memcpy(owner.data()+0xc0,&p,8);std::memcpy(wallet.data()+0x20,&o,8);
    std::uint64_t balance=0x123456780000270full;std::memcpy(wallet.data()+0x50,&balance,8);auto before=wallet;
    unsigned flag=mode==1?0:1;std::memcpy(code+55,&flag,4);std::memcpy(code+59,&value,4);
    if(mode==2)std::memset(owner.data()+0xc0,0,8);
    if(mode==3)std::memset(wallet.data()+0x20,0,8);
    if(mode==4)std::memset(owner.data()+0xb8,0xff,8);
    FlushInstructionCache(GetCurrentProcess(),code,4096);fn(owner.data(),nullptr,&result);
    const bool applies=mode==0||mode==4;std::uint32_t actual=0,upper=0;std::memcpy(&actual,wallet.data()+0x50,4);std::memcpy(&upper,wallet.data()+0x54,4);
    ck(actual==(applies?value:9999),"RD flag/null/backlink guards");ck(upper==0x12345678,"RD width exactly four bytes");
    if(applies)std::memcpy(before.data()+0x50,&value,4);if(mode==3)std::memset(before.data()+0x20,0,8);
    ck(wallet==before,"No other wallet field changed");ck(result==(mode==2?0:p),"original getter result preserved");
 }
 VirtualFree(code,0,MEM_RELEASE);std::cout<<"N25 RD native checks="<<checks<<" failed="<<failed<<'\n';return failed?1:0;
}
