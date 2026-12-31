#pragma once
#include <vector>
#include "ReadOnlyBinding.h"
#include <cstring>
#include <utility>
#include <cstdint>
namespace ro {
inline const std::vector<std::pair<uint64_t,const char*>> Guards={{0x43d3aea,"837928ff488d0503393f044889018bfa488d05cf393f04488bd948894108"},{0x440176a,"488d056f803c04488bd94889018bfa488d05e0803c04488981a0000000488b8968240000488b01ff5030488b8b682400"},{0x44018f0,"488b8968240000488b0148ff6078"},{0x4436a61,"488d05a0613904488901488bd948897110"},{0x4436aa2,"488b4b08e86597feff48634b28488974c860"},{0x43f5b07,"488d0522263d0444894108488901488bf9488bca498bd9e8eda5020048894710488bc848895f18c6"},{0x4436b1e,"488d059b613904488901488bd9f6c201740aba588d0a00e8166b7700488bc34883c4205bc3cccccccccccccccccccccc"},{0x4424bd0,"488d05d9753a04488bf94889014c"},{0x4420210,"488b4118c3"},{0x44255b2,"83ba300100000175118b823401000083e00344898486e8030000"},{0x4429a40,"ff812c0c000033c0c1e2098991280c0000c781300c0000ffffffffc78158c30000ffffffff488981503202008981b4a2"},{0x4425620,"48895c241048896c2418564883ec20ff810008000033dbff812c0c0000488b"},{0x4436fa0,"4963c0488b4cc160488b4140"},{0x44061bc,"f30f108be8220000f30f5ec80f28c1"}};
inline const std::vector<std::pair<uint64_t,uint64_t>> Vtables={{0x87c73f8,0x43d3ae0},{0x87c8130,0x43f6110},{0x87c97e0,0x4401760},{0x87cc1b0,0x4425150},{0x87ccc08,0x4436a50},{0x87cccc0,0x4436b10},{0x87cce40,0x4436b50},{0x87cce78,0x4436fa0}};
struct Signature{uint64_t lo,hi,rva;const char* bytes;};
inline const std::vector<Signature> Signatures={{0x4436710,0x4437710,0x4436c11,"488d05286239044889030f57c948894b18488d05ff61390448894b200f57c04889432833"},{0x4434710,0x443a710,0x4437230,"48895c24084889742410574883ec2083ba3001000001498bf0488bda488bf975"}};
inline std::vector<unsigned char> guardBytes(const char* s){std::vector<unsigned char>b;for(size_t i=0;s[i];i+=2)b.push_back(static_cast<unsigned char>(std::stoul(std::string(s+i,2),nullptr,16)));return b;}
inline void verifyGuards(Reader& r){for(const auto& g:Guards){auto b=guardBytes(g.second),actual=b;if(!r.read(r.base+g.first,actual.data(),actual.size())||b!=actual)throw std::runtime_error("LOADED_CODE_GUARD_MISMATCH");}for(const auto& g:Vtables)if(get<uint64_t>(r,r.base+g.first)!=r.base+g.second)throw std::runtime_error("VTABLE_GUARD_MISMATCH");
 for(const auto& g:Signatures){auto pattern=guardBytes(g.bytes);std::vector<unsigned char> b(static_cast<size_t>(g.hi-g.lo));if(!r.read(r.base+g.lo,b.data(),b.size()))throw std::runtime_error("SIGNATURE_RANGE_UNREADABLE");size_t count=0;uint64_t found=0;for(size_t i=0;i+pattern.size()<=b.size();++i)if(std::memcmp(b.data()+i,pattern.data(),pattern.size())==0){++count;found=g.lo+i;}if(count!=1||found!=g.rva)throw std::runtime_error("REGISTRATION_SIGNATURE_NOT_UNIQUE");}
}
}
