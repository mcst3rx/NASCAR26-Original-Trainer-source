#include "Nascar26.h"
#include <iostream>
#include <stdexcept>
struct Mock:n26::Memory{
    bool live=false,valid=true,fail=false,uncertain=false;int writes=0; n26::Bytes b=n26::Original;
    bool connect(std::string& s)override{if(!valid){s="WRONG BUILD";return false;}live=true;return true;}
    bool alive()const override{return live;}
    bool verify(std::string& s)override{if(!valid)s="WRONG BUILD";return valid;}
    bool read(n26::Bytes& x)override{x=b;return live;}
    n26::Result change(const n26::Bytes& old,const n26::Bytes& next)override{if(b!=old||fail)return {false,uncertain,"failure"};b=next;++writes;return {true,false,"ok"};}
    void close()override{live=false;}
};
int main(){int checks=0;auto check=[&](bool x){++checks;if(!x)throw std::runtime_error("failed check "+std::to_string(checks));};
    {Mock m;n26::Integration c(m);check(c.connect());check(c.enable(18,5));check(m.b==n26::replacement(5));check(c.on());check(c.disable());check(m.b==n26::Original);check(c.disconnect());}
    for(unsigned i=1;i<18;++i){Mock m;n26::Integration c(m);c.connect();check(!c.enable(i,5));check(m.writes==0);}
    for(unsigned v:{0u,10001u,65536u,4294967295u}){Mock m;n26::Integration c(m);c.connect();check(!c.enable(18,v));check(m.writes==0);}
    {Mock m;m.valid=false;n26::Integration c(m);check(!c.connect());check(!c.enable(18,5));check(m.writes==0);}
    {Mock m;n26::Integration c(m);c.connect();m.b[0]=0xcc;check(!c.enable(18,5));check(m.writes==0);}
    {Mock m;n26::Integration c(m);c.connect();m.fail=true;check(!c.enable(18,5));check(!c.dirty());check(c.disconnect());}
    {Mock m;n26::Integration c(m);c.connect();c.enable(18,5);m.fail=true;check(!c.disable());check(c.dirty());check(!c.disconnect());m.fail=false;check(c.disable());check(c.disconnect());}
    {Mock m;n26::Integration c(m);c.connect();c.enable(18,5);m.b[2]=0xff;check(!c.disable());check(c.dirty());check(m.writes==1);}
    {Mock m;n26::Integration c(m);c.connect();m.fail=m.uncertain=true;check(!c.enable(18,5));check(c.dirty());check(!c.disconnect());m.live=false;c.poll();check(!c.dirty());check(!c.connected());}
    {Mock m;n26::Integration c(m);c.connect();c.enable(18,5);m.live=false;c.poll();check(!c.connected());check(!c.dirty());check(m.writes==1);}
    {Mock m;n26::Integration c(m);c.connect();c.enable(18,5);check(!c.enable(18,6));check(m.writes==1);check(c.disconnect());}
    for(unsigned v:{1u,250u,10000u}){Mock m;n26::Integration c(m);check(c.connect());check(c.enable(18,v));check(m.b==n26::replacement(v));check(c.disconnect());check(m.b==n26::Original);}
    std::cout<<checks<<" checks PASS; mock only\n";
}
