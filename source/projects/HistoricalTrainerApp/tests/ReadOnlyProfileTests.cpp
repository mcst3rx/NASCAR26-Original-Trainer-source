#include "../ReadOnlyGuards.h"
#include <fstream>
#include <iostream>
#include <map>
struct Saved:ro::Reader{std::map<uint64_t,std::vector<unsigned char>> ranges;bool alive()override{return true;}bool read(uint64_t p,void* b,size_t n)override{for(auto& x:ranges){auto lo=base+x.first;if(p>=lo&&p-lo<=x.second.size()&&n<=x.second.size()-(p-lo)){std::memcpy(b,x.second.data()+(p-lo),n);return true;}}return false;}};
int main(int argc,char** argv){if(argc!=2)return 2;Saved r;r.base=0x7ff61cdf0000;for(auto x:{std::pair<uint64_t,const char*>{0x43b0000,"loaded_43b0000.bin"},{0x87b0000,"loaded_87b0000.bin"}}){std::ifstream f(std::string(argv[1])+"/"+x.second,std::ios::binary);r.ranges[x.first]={std::istreambuf_iterator<char>(f),{}};if(r.ranges[x.first].empty())return 3;}
 ro::verifyGuards(r);unsigned checks=1;auto original=r;for(auto p:{ro::Guards[0].first,ro::Vtables[0].first,ro::Signatures[0].rva}){r=original;bool changed=false;for(auto& x:r.ranges)if(p>=x.first&&p-x.first<x.second.size()){x.second[static_cast<size_t>(p-x.first)]^=1;changed=true;}if(!changed)return 4;bool refused=false;try{ro::verifyGuards(r);}catch(...){refused=true;}if(!refused)return 5;++checks;}
 if(!ro::supportedManifest("\"buildid\" \"25836882\"")||ro::supportedManifest("\"buildid\" \"25401836\" \"TargetBuildID\" \"25836882\"")||ro::supportedManifest(""))return 6;checks+=3;std::cout<<checks<<" profile checks PASS: preserved loaded bytes, changed code/vtable/signature refusal, exact build ID\n";
}
