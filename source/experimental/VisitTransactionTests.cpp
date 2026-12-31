#include "VisitTransaction.h"
#include <iostream>
int main(){unsigned checks=0,failed=0;auto ck=[&](bool b){++checks;if(!b)++failed;};
 const std::vector<batch::Bytes> before={{0xe8,1,2,3,4},{0xe8,2,3,4,5},{0xe8,3,4,5,6}},after={{0xe8,7,8,9,0},{0xe8,8,9,0,1},{0xe8,9,0,1,2}};
 for(unsigned bad=0;bad<3;++bad)for(unsigned mode=0;mode<5;++mode){auto memory=before;unsigned writes=0;bool fail=true;
    if(mode==0)memory[bad][1]=0xff;
    auto read=[&](unsigned i,batch::Bytes& b){b=memory[i];return true;};
    auto patch=[&](unsigned i,const batch::Bytes& b){++writes;if(i==bad&&fail&&mode!=0){fail=false;if(mode==2)memory[i]=b;if(mode==3)memory[i][1]=0xfe;if(mode==4){memory[i]=b;return true;}return false;}memory[i]=b;return true;};
    auto r=visits::coupled(before,after,read,patch);
    ck(r.ok==(mode==4));ck(r.uncertain==(mode==3));
    if(mode==0)ck(writes==0);else if(mode==3)ck(memory[bad][1]==0xfe);else ck(memory==(mode==4?after:before));
 }
 auto memory=before;auto read=[&](unsigned i,batch::Bytes& b){b=memory[i];return true;};auto patch=[&](unsigned i,const batch::Bytes& b){memory[i]=b;return true;};
 ck(visits::coupled(before,after,read,patch).ok);ck(visits::coupled(after,before,read,patch).ok);ck(memory==before);
 std::cout<<"Coupled visit transaction checks="<<checks<<" failed="<<failed<<'\n';return failed?1:0;}
