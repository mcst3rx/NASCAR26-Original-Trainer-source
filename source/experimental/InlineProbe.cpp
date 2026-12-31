#include "Batch.h"
#include <windows.h>
#include <iostream>
#include <fstream>
#include <cstring>
#include <chrono>
#include <set>
#include <functional>
int main(){
 auto m=batch::windowsMemory();std::string status;if(!m->connect(status)){std::cout<<status<<std::endl;return 2;}
 constexpr std::uint64_t site=0x444eec7;batch::Bytes original{0x66,0x0f,0x1f,0x84,0,0,0,0,0},actual;
 if(!m->inspect(m->moduleBase()+site,actual,9)||actual!=original){std::cout<<"SITE MISMATCH"<<std::endl;return 3;}
 auto data=m->dataPage(site);if(!data){std::cout<<"DATA HANDLE/ALLOCATION REFUSED: no patch"<<std::endl;return 4;}
 if(!m->dataWrite(data,batch::Bytes(8,0)))return 5;
 // Replace a documented executed NOP with MOV [RIP+private-data],RDI.
 // No branch, register/flags changes, function call, or gameplay object write.
 batch::Bytes patch{0x48,0x89,0x3d};auto delta=static_cast<std::int32_t>(data-(m->moduleBase()+site+7));auto d=reinterpret_cast<unsigned char*>(&delta);patch.insert(patch.end(),d,d+4);patch.resize(9,0x90);
 auto r=m->inlineChange(site,original,patch);std::cout<<"install="<<r.ok<<" "<<r.message<<std::endl;
 if(!r.ok){if(r.uncertain)std::cout<<"RESTORE UNCERTAIN"<<std::endl;return 6;}
 bool cleanAttempted=false;
 struct Cleanup{std::function<void()> action;~Cleanup(){action();}} cleanup{[&]{if(!cleanAttempted&&m->alive()){auto clean=m->inlineChange(site,patch,original);std::cout<<"exception_cleanup="<<clean.ok<<std::endl;}}};
 auto end=GetTickCount64()+30000;std::set<std::uint64_t> seen;unsigned records=0;
 while(m->alive()&&GetTickCount64()<end&&records<16){
  batch::Bytes b;if(m->inspect(data,b,8)){std::uint64_t v=0;std::memcpy(&v,b.data(),8);
   if(v&&seen.insert(v).second){++records;std::cout<<"receiver="<<std::hex<<v<<std::dec<<std::endl;
    for(unsigned off:{0u,0x358u,0x370u,0x388u,0x3a0u,0x40cu}){batch::Bytes field;bool ok=m->inspect(v+off,field,off?4:8);std::cout<<"field="<<std::hex<<off<<" readable="<<ok<<" bytes=";for(auto x:field)std::cout<<unsigned(x)<<' ';std::cout<<std::dec<<std::endl;}
   }
  }Sleep(50);
 }
 if(m->alive()){auto clean=m->inlineChange(site,patch,original);cleanAttempted=true;std::cout<<"restored="<<clean.ok<<" "<<clean.message<<std::endl;if(!clean.ok)return 7;}else std::cout<<"TARGET EXITED; no live restoration proof"<<std::endl;
 std::cout<<"records="<<records<<" process_alive="<<m->alive()<<std::endl;m->close();return 0;
}
