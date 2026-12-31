#pragma once
#include <array>
#include <cstdint>
namespace n26catalog {
struct Descriptor {unsigned row,id,key;const char* name;const char* keyName;bool toggle;};
inline constexpr std::array<Descriptor,20> Options={{
{1,1,0x60,"EDIT MONEY","NUM 0",true},
{2,2,0x61,"EDIT WORK POINTS","NUM 1",true},
{3,3,0x62,"EDIT REP POINTS","NUM 2",true},
{4,19,0x63,"EDIT RD POINTS","NUM 3",true},
{5,4,0x64,"UNLIMITED FUEL","NUM 4",true},
{6,5,0x65,"MAX AERO CONDITION","NUM 5",true},
{7,6,0x66,"MAX ENGINE CONDITION","NUM 6",true},
{8,7,0x67,"MAX RADIATOR CONDITION","NUM 7",true},
{9,8,0x68,"MAX TIRE CONDITION","NUM 8",true},
{10,9,0x69,"OPTIMAL OIL / WATER TEMP","NUM 9",true},
{11,10,0x6a,"EDIT TIRE TEMPERATURE","NUM *",true},
{12,11,0x6b,"EDIT GRIP RATE","NUM +",true},
{13,20,0x6d,"GHOST MODE","NUM -",true},
{14,12,0x6e,"INCREASE LAP TIME (10 SEC)","NUM .",false},
{15,13,0x6f,"DECREASE LAP TIME (10 SEC)","NUM /",false},
{16,14,0x2e,"EASY AI","DEL",true},
{17,15,0x2d,"SUPER ACCELERATION","INS",false},
{18,16,0x23,"SUPER BRAKES","END",false},
{19,17,0x24,"SUPER JUMP","HOME",false},
{20,18,0x21,"EDIT LAPS","PGUP",false}
}};
inline const Descriptor* byId(unsigned id){for(const auto& d:Options)if(d.id==id)return &d;return nullptr;}
inline bool gated(unsigned){return false;}
inline const char* reason(unsigned id){
    if(id==19)return "RD uses a distinct guarded D8 wallet. Select by CURRENT visible balance before editing; current-save live correlation is deferred.";
    if(id==20)return "Ghost maintains only native state bit 0x20; OFF stops maintenance. Gameplay effect and native clearing require live acceptance.";
    if(id==14)return "VALIDATION REQUIRED: offline AI classification is corroborated; safe per-physics-visit execution and object lifetime remain unproven. No damping.";
    if(id>=15&&id<=17)return "VALIDATION REQUIRED: action delivery needs solver/object lifetime validation. One intent refused; zero mutation attempts.";
    return "Unknown feature: no mutation.";
}
// Reference definitions only: these are not current-build writable targets.
inline constexpr std::uint32_t JumpBits=0x461c4000,EasyAiDivisorBits=0x3f80a3d7;
inline constexpr std::uint32_t RdOwnerOffset=0xd8,RdValueOffset=0x50,RdWidth=8,RdInitialParameter=9999;
inline constexpr std::uint32_t GhostReferenceOffset=0x2318,GhostReferenceValue=0x20;
}
