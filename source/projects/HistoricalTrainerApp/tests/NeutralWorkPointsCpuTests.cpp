// Execute the frozen neutral hook on synthetic memory in this test process.
// No target discovery, OpenProcess, remote APIs, UI or option dispatch.
#include <windows.h>
#include "../../HistoricalTrainer/HistoricalTrainer.h"
#include <cstdint>
#include <cstring>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <vector>
struct State { std::uint64_t beforeRsp,beforeFlags,rax,rcx,rsi,afterRsp,afterFlags; };
extern "C" void NeutralWorkPointsCall(void*,void*,std::uint64_t,State*);
static void require(bool value,const char* message){if(!value)throw std::runtime_error(message);}
struct Page {
    std::uint8_t* p=static_cast<std::uint8_t*>(VirtualAlloc(nullptr,4096,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE));
    Page(){require(p!=nullptr,"Synthetic allocation failed");}
    ~Page(){if(p)VirtualFree(p,0,MEM_RELEASE);}
    void protect(DWORD value){DWORD previous=0;require(VirtualProtect(p,4096,value,&previous)!=0,"Synthetic protection failed");}
};
int wmain(int argc,wchar_t** argv){
    if(argc!=2)return 2;
    try{
        const auto& hook=historical::hookFor(1);
        require(hook.instructions.size()==33&&hook.restore.size()==7,"Unexpected frozen Work Points template");
        Page code,object;
        std::memcpy(code.p,hook.instructions.data(),hook.instructions.size());
        code.p[33]=0xe9;std::int32_t returnDelta=0x300-38;
        std::memcpy(code.p+34,&returnDelta,4);code.p[0x300]=0xc3;
        std::memcpy(code.p+0x200,hook.restore.data(),hook.restore.size());code.p[0x207]=0xc3;
        require(*reinterpret_cast<std::uint32_t*>(code.p+0x26)==0,"Command not neutral");
        code.protect(PAGE_EXECUTE_READ);
        require(FlushInstructionCache(GetCurrentProcess(),code.p,4096)!=0,"Synthetic cache flush failed");
        const std::uint64_t flagBits[]={1,4,16,64,128,2048};
        const std::uint64_t values[]={0,1,0x123456789abcdef0ULL};
        std::vector<State> originals,neutral;unsigned flagDifferences=0;
        for(auto value:values){
            object.protect(PAGE_READWRITE);std::memcpy(object.p+0xb8,&value,8);object.protect(PAGE_READONLY);
            for(unsigned mask=0;mask<64;++mask){
                std::uint64_t flags=0;for(unsigned b=0;b<6;++b)if(mask&(1U<<b))flags|=flagBits[b];
                State a{},b{};NeutralWorkPointsCall(code.p+0x200,object.p,flags,&a);NeutralWorkPointsCall(code.p,object.p,flags,&b);
                require((a.beforeFlags&0x8d5)==flags&&(b.beforeFlags&0x8d5)==flags,"Input flags not represented");
                require(a.rax==value&&b.rax==value,"Loaded RAX differs");
                require(a.rcx==reinterpret_cast<std::uint64_t>(object.p)&&a.rcx==b.rcx,"RCX changed");
                require(a.rsi==0x1122334455667788ULL&&a.rsi==b.rsi,"RSI changed");
                require(a.beforeRsp==a.afterRsp&&b.beforeRsp==b.afterRsp,"Stack imbalance");
                require((a.afterFlags&0x8d5)==flags,"Original MOV changed arithmetic flags");
                require((b.afterFlags&0x8d5)==0x44,"Neutral CMP flags unexpected");
                require((a.beforeFlags&~0x8d5ULL)==(a.afterFlags&~0x8d5ULL)&&(b.beforeFlags&~0x8d5ULL)==(b.afterFlags&~0x8d5ULL),"Non-arithmetic flags changed");
                if((a.afterFlags&0x8d5)!=(b.afterFlags&0x8d5))++flagDifferences;
                originals.push_back(a);neutral.push_back(b);
            }
        }
        require(flagDifferences==189,"Unexpected flag difference count");
        require(std::memcmp(code.p,hook.instructions.data(),33)==0,"Historical code changed");
        std::ofstream out(argv[1]);require(bool(out),"Report open failed");
        out<<"{\n  \"scope\":\"SELF_PROCESS_SYNTHETIC_CPU_TEST_ONLY\",\n  \"game_process_accessed\":false,\n  \"historical_template_modified\":false,\n  \"return_adaptation\":\"Local appended rel32 jump to synthetic RET; original source continuation is not executed\",\n  \"passed\":192,\n  \"failed\":0,\n  \"arithmetic_flag_difference_cases\":"<<flagDifferences<<",\n  \"read_only_object_write_faults\":0,\n  \"cases\":[\n";
        for(std::size_t i=0;i<neutral.size();++i){const auto& a=originals[i];const auto& b=neutral[i];
            if(i)out<<",\n";out<<"    {\"case\":"<<i<<",\"rax\":"<<a.rax<<",\"input_arithmetic_flags\":"<<(a.beforeFlags&0x8d5)<<",\"original_output_flags\":"<<(a.afterFlags&0x8d5)<<",\"neutral_output_flags\":"<<(b.afterFlags&0x8d5)<<",\"rcx_rsi_stack_preserved\":true}";}
        out<<"\n  ],\n  \"crash_cause\":\"UNRESOLVED: synthetic success does not reproduce game objects, callers, shared patches, exceptions or thread timing\"\n}\n";
        require(bool(out),"Report write failed");std::cout<<"192 synthetic neutral CPU comparisons PASS; 189 arithmetic-flag differences; no game access.\n";return 0;
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 3;}
}
