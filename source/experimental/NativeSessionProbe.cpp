#include "Vehicle.h"
#include <iostream>
#include <fstream>
#include <iomanip>
using batch::Bytes;
static std::string hex(const Bytes& b){std::ostringstream out;for(auto v:b)out<<std::hex<<std::setw(2)<<std::setfill('0')<<static_cast<unsigned>(v);return out.str();}
int main(int argc,char** argv){
    if(argc!=2)return 2;std::ofstream out(argv[1]);if(!out)return 3;
    auto m=batch::windowsMemory();std::string status;if(!m->connect(status)){std::cerr<<status;return 4;}
    std::atomic_bool cancel{false};std::vector<std::uint64_t> records;auto base=m->moduleBase();
    std::cout<<"READ ONLY: verified build; scanning vehicle identities."<<std::endl;
    if(!m->dataScan64(base+0x87c8450,records,cancel,status)){std::cerr<<status;m->close();return 5;}
    std::ofstream rejects(std::string(argv[1])+".candidates.jsonl");
    out<<"{\"module_base\":\"0x"<<std::hex<<base<<"\",\"writes\":0,\"records\":[";bool first=true;
    for(auto at:records){Bytes o,a,p;
        Bytes head,tail;bool ownerOk=m->inspect(at,head,0x168)&&m->inspect(at+0x2240,tail,0x240);o=Bytes(0x2480,0);
        if(ownerOk){std::copy(head.begin(),head.end(),o.begin());std::copy(tail.begin(),tail.end(),o.begin()+0x2240);for(unsigned i=0;i<4;++i){Bytes wheel;bool ok=m->inspect(at+0x168+i*0x478,wheel,0x420);ownerOk=ownerOk&&ok;if(ok)std::copy(wheel.begin(),wheel.end(),o.begin()+0x168+i*0x478);}}
        auto adapter=career::q(o,0x10);bool adapterOk=ownerOk&&m->inspect(adapter,a,0x78);auto physics=career::q(a,0x20);bool physicsOk=adapterOk&&m->inspect(physics,p,0x130);
        rejects<<"{\"owner\":\"0x"<<std::hex<<at<<"\",\"owner_read\":"<<ownerOk<<",\"owner_header\":\""<<hex(Bytes(o.begin(),o.begin()+(std::min)(o.size(),std::size_t(0x20))))<<"\",\"adapter_read\":"<<adapterOk<<",\"adapter_hex\":\""<<hex(a)<<"\",\"physics_read\":"<<physicsOk<<",\"physics_hex\":\""<<hex(p)<<"\"}\n";
        if(!ownerOk||career::q(o,0)!=base+0x87c8450||!adapterOk||career::q(a,0)!=base+0x880e848||career::q(a,0x10)!=at+0xa0||!physicsOk||career::q(p,0)!=adapter)continue;
        if(!first)out<<',';first=false;
        out<<"{\"owner\":\"0x"<<at<<"\",\"adapter\":\"0x"<<adapter<<"\",\"physics\":\"0x"<<physics<<"\",\"header_hex\":\""<<hex(Bytes(o.begin(),o.begin()+0x168))<<"\",\"tail_hex\":\""<<hex(Bytes(o.begin()+0x2240,o.end()))<<"\",\"adapter_hex\":\""<<hex(a)<<"\",\"physics_hex\":\""<<hex(p)<<"\",\"tires\":[";
        for(unsigned i=0;i<4;++i){if(i)out<<',';auto t=Bytes(o.begin()+0x168+i*0x478,o.begin()+0x168+i*0x478+0x420);out<<'"'<<hex(t)<<'"';}
        out<<"],\"owner_tail_objects\":[";bool f=true;
        for(unsigned off:{0x128u,0x2468u}){auto pointer=career::q(o,off);Bytes b,vt;if(!m->inspect(pointer,b,0x180))continue;auto table=career::q(b,0);if(table<base||table>=base+202682368||!m->inspect(table,vt,0x80))continue;
            if(!f)out<<',';f=false;out<<"{\"offset\":\"0x"<<off<<"\",\"pointer\":\"0x"<<pointer<<"\",\"vtable_rva\":\"0x"<<table-base<<"\",\"hex\":\""<<hex(b)<<"\",\"slots\":[";bool vf=true;
            for(unsigned slot=0;slot<0x80;slot+=8){auto fn=career::q(vt,slot);Bytes code;if(fn<base||fn>=base+202682368||!m->inspect(fn,code,64))continue;if(!vf)out<<',';vf=false;out<<"{\"slot\":\"0x"<<slot<<"\",\"rva\":\"0x"<<fn-base<<"\",\"hex\":\""<<hex(code)<<"\"}";}out<<"]}";
        }out<<"]}";
    }out<<"]}";m->close();out.close();std::cout<<"Snapshot saved; no writes, hooks, debugger or input."<<std::endl;return 0;
}
