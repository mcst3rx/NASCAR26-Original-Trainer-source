#include "Batch.h"
#include "ResolverCatalog.h"
#include <iostream>
int main(){auto m=batch::windowsMemory();std::string status;if(!m->connect(status)){std::cerr<<status<<'\n';return 1;}
    std::cout<<"{\"base\":"<<m->moduleBase()<<",\"process_creation\":"<<m->processLifetime()<<",\"read_only\":true,\"game_writes\":0,\"resolvers\":[";
    bool first=true;for(const auto& r:resolve26::Catalog){auto a=m->address(r.key);bool valid=a&&(r.kind||m->sourceMatches(r.key,r.bytes));std::cout<<(first?"":",")<<"{\"key\":"<<r.key<<",\"name\":\""<<r.name<<"\",\"address\":"<<a<<",\"valid\":"<<(valid?"true":"false")<<"}";first=false;}
    std::cout<<"],\"missing_type_checks\":[";first=true;
    for(auto key:{0x8a32a78ull,0x8a32d58ull,0x8a32d80ull,0x8a28168ull,0x8a32dc0ull,0x8a32de8ull,0x8a330f0ull,0x8a2b638ull}){std::cout<<(first?"":",")<<"{\"key\":"<<key<<",\"address\":"<<m->address(key)<<"}";first=false;}
    std::cout<<"],\"original_sources\":[";first=true;for(unsigned id:{4u,12u,13u}){const auto* t=batch::target(id);auto at=m->address(t->guardRva);batch::Bytes b;bool match=at&&m->inspect(at+t->site-t->guardRva,b,t->original.size())&&b==t->original;std::cout<<(first?"":",")<<"{\"feature\":"<<id<<",\"matches\":"<<(match?"true":"false")<<"}";first=false;}
    batch::Bytes lap;auto at=m->address(0x443fb50);bool lapMatch=at&&m->inspect(at+0x70,lap,n26::Original.size())&&lap==batch::Bytes(n26::Original.begin(),n26::Original.end());std::cout<<",{\"feature\":18,\"matches\":"<<(lapMatch?"true":"false")<<"}]}\n";m->close();return 0;
}
