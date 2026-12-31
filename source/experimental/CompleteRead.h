#pragma once
#include "Batch.h"
namespace batch {
// An acquisition never consumes a partial buffer. Retry a failed large read at
// page granularity, but require every byte; no unreadable page is skipped.
template<class Read> bool completeRead(std::uint64_t at,std::size_t size,Bytes& out,const std::atomic_bool& cancel,Read read){
    out.clear();if(cancel)return false;Bytes chunk;
    if(read(at,chunk,size)&&chunk.size()==size){out=std::move(chunk);return !cancel;}
    Bytes all;all.reserve(size);
    for(std::size_t done=0;done<size;){
        if(cancel)return false;
        auto count=(std::min)(size-done,static_cast<std::size_t>(4096-((at+done)&4095)));
        if(!read(at+done,chunk,count)||chunk.size()!=count)return false;
        all.insert(all.end(),chunk.begin(),chunk.end());done+=count;
    }
    if(cancel)return false;out=std::move(all);return true;
}
}
