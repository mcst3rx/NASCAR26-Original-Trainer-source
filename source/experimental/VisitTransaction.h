#pragma once
#include "Batch.h"
namespace visits {
// Caller must establish its platform's patch quiescence first. This helper
// proves byte ownership/rollback only; it does not suspend or pin game objects.
template<class Read,class Patch>
batch::Result coupled(const std::vector<batch::Bytes>& before,const std::vector<batch::Bytes>& after,Read read,Patch patch){
 if(before.empty()||before.size()!=after.size())return {false,false,"Invalid coupled patch plan"};
 for(unsigned i=0;i<before.size();++i){batch::Bytes actual;if(before[i].empty()||before[i].size()!=after[i].size()||!read(i,actual)||actual!=before[i])return {false,false,"Coupled source conflict: no write"};}
 for(unsigned i=0;i<before.size();++i){batch::Bytes actual;
    if(patch(i,after[i])&&read(i,actual)&&actual==after[i])continue;
    bool unknown=false;
    for(unsigned j=i+1;j>0;){--j;batch::Bytes current;
        if(!read(j,current)){unknown=true;continue;}
        if(current==before[j])continue;
        if(current!=after[j]){unknown=true;continue;}
        if(!patch(j,before[j])||!read(j,current)||current!=before[j])unknown=true;
    }
    return {false,unknown,unknown?"Coupled rollback UNKNOWN; foreign/partial bytes preserved":"Coupled failure rolled back exact owned bytes"};
 }
 return {true,false,"Coupled sources verified"};
}
}
