#pragma once
#include "ResolverCatalog.h"
#include "CaptureSource.h"
#include <windows.h>
#include <map>
#include <functional>
#include <mutex>
#include <memory>
namespace resolve26 {
struct Region {std::uint64_t rva;DWORD flags;Bytes bytes;};
struct Image {std::uint64_t base=0,born=0;DWORD pid=0,size=0;std::vector<Region> regions;};
class Resolver {
    HANDLE process=nullptr;std::shared_ptr<Image> image;std::map<std::uint64_t,std::uint64_t> resolved;
    std::function<void(const std::string&)> log;
    bool read(std::uint64_t a,Bytes& b,std::size_t n){b.resize(n);SIZE_T got=0;return ReadProcessMemory(process,reinterpret_cast<void*>(a),b.data(),n,&got)&&got==n;}
    bool readonly(std::uint64_t a,std::size_t n)const{if(!image)return false;for(auto& s:image->regions)if(!(s.flags&IMAGE_SCN_MEM_EXECUTE)&&a>=image->base+s.rva&&a+n<=image->base+s.rva+s.bytes.size())return true;return false;}
    bool mapped(std::uint64_t a,std::size_t n,bool code){
        if(!image||!n||a+n<a)return false;auto end=a+n;
        while(a<end){
            MEMORY_BASIC_INFORMATION m{};if(!VirtualQueryEx(process,reinterpret_cast<void*>(a),&m,sizeof m))return false;
            auto next=reinterpret_cast<std::uint64_t>(m.BaseAddress)+m.RegionSize;
            if(next<=a||m.State!=MEM_COMMIT||m.Type!=MEM_IMAGE||reinterpret_cast<std::uint64_t>(m.AllocationBase)!=image->base||(m.Protect&(PAGE_GUARD|PAGE_NOACCESS)))return false;
            auto p=m.Protect&255;bool allowed=code?(p==PAGE_EXECUTE||p==PAGE_EXECUTE_READ||p==PAGE_EXECUTE_READWRITE||p==PAGE_EXECUTE_WRITECOPY):(p==PAGE_READONLY||p==PAGE_EXECUTE_READ);
            if(!allowed)return false;a=(std::min)(end,next);
        }return true;
    }
public:
    void clear(){process=nullptr;image.reset();resolved.clear();}
    bool open(HANDLE h,DWORD pid,std::uint64_t born,std::uint64_t base,DWORD size,std::function<void(const std::string&)> logger){
        clear();process=h;log=std::move(logger);
        static std::mutex lock;static std::weak_ptr<Image> cache;std::lock_guard<std::mutex> guard(lock);
        image=cache.lock();if(image&&image->pid==pid&&image->born==born&&image->base==base&&image->size==size)return true;
        image=std::make_shared<Image>();image->pid=pid;image->born=born;image->base=base;image->size=size;
        Bytes header;if(!read(base,header,4096))return false;IMAGE_DOS_HEADER dos{};std::memcpy(&dos,header.data(),sizeof dos);
        if(dos.e_magic!=IMAGE_DOS_SIGNATURE||dos.e_lfanew<0||static_cast<std::size_t>(dos.e_lfanew)+sizeof(IMAGE_NT_HEADERS64)>header.size())return false;
        IMAGE_NT_HEADERS64 nt{};std::memcpy(&nt,header.data()+dos.e_lfanew,sizeof nt);
        if(nt.Signature!=IMAGE_NT_SIGNATURE||nt.FileHeader.Machine!=IMAGE_FILE_MACHINE_AMD64||nt.OptionalHeader.Magic!=IMAGE_NT_OPTIONAL_HDR64_MAGIC||nt.OptionalHeader.SizeOfImage!=size||nt.FileHeader.NumberOfSections>32)return false;
        auto offset=static_cast<std::size_t>(dos.e_lfanew)+24+nt.FileHeader.SizeOfOptionalHeader;
        if(offset+nt.FileHeader.NumberOfSections*sizeof(IMAGE_SECTION_HEADER)>header.size())return false;
        std::uint64_t total=0;
        for(unsigned i=0;i<nt.FileHeader.NumberOfSections;++i){IMAGE_SECTION_HEADER s{};std::memcpy(&s,header.data()+offset+i*sizeof s,sizeof s);
            if(!(s.Characteristics&IMAGE_SCN_MEM_READ)||(s.Characteristics&IMAGE_SCN_MEM_WRITE)||!s.Misc.VirtualSize)continue;
            if(s.VirtualAddress>size||s.Misc.VirtualSize>size-s.VirtualAddress||total+s.Misc.VirtualSize>256ull*1024*1024)return false;
            Region region{s.VirtualAddress,s.Characteristics,{}};region.bytes.reserve(s.Misc.VirtualSize);
            for(std::size_t n=0;n<s.Misc.VirtualSize;){auto count=(std::min)(std::size_t(1024*1024),std::size_t(s.Misc.VirtualSize)-n);Bytes b;if(!read(base+s.VirtualAddress+n,b,count))return false;region.bytes.insert(region.bytes.end(),b.begin(),b.end());n+=count;}
            total+=s.Misc.VirtualSize;image->regions.push_back(std::move(region));
        }
        log("resolver_image timestamp="+std::to_string(nt.FileHeader.TimeDateStamp)+" size="+std::to_string(size)+" read_only_scan_bytes="+std::to_string(total));cache=image;return true;
    }
    bool executable(std::uint64_t a,std::size_t n)const{if(!image)return false;for(auto& s:image->regions)if((s.flags&IMAGE_SCN_MEM_EXECUTE)&&a>=image->base+s.rva&&a+n<=image->base+s.rva+s.bytes.size())return true;return false;}
    const Recipe* recipe(std::uint64_t key)const{for(const auto& r:Catalog)if(r.key==key)return &r;return nullptr;}
    std::uint64_t address(std::uint64_t key){
        if(!image)return 0;auto it=resolved.find(key);if(it!=resolved.end())return it->second;
        const auto* r=recipe(key);if(!r){log("resolver_missing key="+std::to_string(key)+" no_old_RVA_fallback=1");resolved[key]=0;return 0;}
        std::vector<std::uint64_t> hits;for(auto& s:image->regions)if(s.flags&IMAGE_SCN_MEM_EXECUTE)for(auto at:find(s.bytes,*r))hits.push_back(image->base+s.rva+at);
        std::uint64_t result=0;
        if(hits.size()==1){Bytes actual;if(mapped(hits[0],r->bytes.size(),true)&&read(hits[0],actual,r->bytes.size())&&matches(actual,*r)&&executable(hits[0],actual.size())){
            if(r->kind==0)result=hits[0]+r->offset;
            else if(r->kind==1&&r->offset+r->disp+4<=actual.size()){std::int32_t d=0;std::memcpy(&d,actual.data()+r->offset+r->disp,4);auto a=hits[0]+r->offset+r->length+d;if(readonly(a,8))result=a;}
            else if(r->kind==2){std::vector<std::uint64_t> tables;for(auto& s:image->regions)if(!(s.flags&IMAGE_SCN_MEM_EXECUTE))for(std::size_t i=0;i+8<=s.bytes.size();i+=8){std::uint64_t p=0;std::memcpy(&p,s.bytes.data()+i,8);if(p==hits[0]&&i>=r->slot)tables.push_back(image->base+s.rva+i-r->slot);}if(tables.size()==1)result=tables[0];}
        }}
        if(result&&r->kind){Bytes slot;if(!mapped(result,8+(r->kind==2?r->slot:0),false)||!read(result+(r->kind==2?r->slot:0),slot,8))result=0;else{std::uint64_t p=0;std::memcpy(&p,slot.data(),8);if(!executable(p,1)||!mapped(p,1,true))result=0;}}
        resolved[key]=result;log("resolver="+std::string(r->name)+" candidate=primary matches="+std::to_string(hits.size())+" resolved="+std::to_string(result)+" validated="+std::to_string(result!=0));return result;
    }
    bool captureSite(std::uint64_t& site){
        site=0;if(!image)return false;
        const auto& guard=capture26::Guard;
        unsigned matches=0;for(const auto& r:image->regions)if(r.flags&IMAGE_SCN_MEM_EXECUTE)
            for(auto offset:capture26::matches(r.bytes)){site=image->base+r.rva+offset;++matches;}
        Bytes current;bool ok=matches==1&&mapped(site,guard.size(),true)&&read(site,current,guard.size())&&capture26::source(current);
        log("capture_source matches="+std::to_string(matches)+" validated="+std::to_string(ok)+" no_RVA_fallback=1");if(!ok)site=0;return ok;
    }
    bool visitSites(std::vector<std::uint64_t>& sites,std::uint64_t& callee){
        sites.clear();callee=0;if(!image)return false;
        const Bytes entry={0x40,0x53,0x48,0x81,0xec,0x80,0x00,0x00,0x00,0x0f,0x29,0x74,0x24,0x70,0x48,0x8b,0xd9,0x44,0x0f,0x29,0x4c,0x24,0x40,0x44,0x0f,0x28,0xc9};
        for(const auto& region:image->regions)if(region.flags&IMAGE_SCN_MEM_EXECUTE)
            for(std::size_t i=0;i+entry.size()<=region.bytes.size();++i)
                if(std::equal(entry.begin(),entry.end(),region.bytes.begin()+i)){if(callee)return false;callee=image->base+region.rva+i;}
        Bytes current;if(!callee||!read(callee,current,entry.size())||current!=entry||!mapped(callee,entry.size(),true))return false;
        struct Context {Bytes pattern,mask;std::size_t offset;};
        const std::vector<Context> contexts={{{0x48,0x8b,0xc8,0x48,0x8b,0x05,0x75,0x67,0x9c,0x05,0x48,0x81,0xc1,0x88,0x04,0x00,0x00,0xf3,0x0f,0x10,0x08,0xe8,0xa5,0x31,0x04,0x00,0x48,0x8b,0xcb,0xe8,0xdd,0x09,0x00,0x00},{0xff,0xff,0xff,0xff,0xff,0xff,0x00,0x00,0x00,0x00,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0x00,0x00,0x00,0x00,0xff,0xff,0xff,0xff,0x00,0x00,0x00,0x00},21},{{0xf3,0x0f,0x10,0x4f,0x1c,0x48,0x63,0xc3,0x48,0x69,0xc8,0x38,0x01,0x00,0x00,0x48,0x03,0x4f,0x08,0xe8,0x9e,0x57,0x03,0x00,0x8b,0x0f,0xff,0xc3},{0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0x00,0x00,0x00,0x00,0xff,0xff,0xff,0xff},19},{{0x48,0x63,0xc7,0x0f,0x28,0xce,0x48,0x69,0xc8,0x38,0x01,0x00,0x00,0x49,0x03,0xcf,0xe8,0x55,0xb2,0x01,0x00,0xff,0xc7,0x48,0xff,0xc3},{0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0xff,0x00,0x00,0x00,0x00,0xff,0xff,0xff,0xff,0xff},16}};
        for(const auto& context:contexts){
            std::vector<std::uint64_t> matches;
            for(const auto& region:image->regions)if(region.flags&IMAGE_SCN_MEM_EXECUTE)
                for(std::size_t i=0;i+context.pattern.size()<=region.bytes.size();++i){
                    bool same=true;for(std::size_t j=0;j<context.pattern.size();++j)if(context.mask[j]&&region.bytes[i+j]!=context.pattern[j]){same=false;break;}
                    if(!same)continue;std::int32_t delta=0;std::memcpy(&delta,region.bytes.data()+i+context.offset+1,4);
                    auto at=image->base+region.rva+i;if(at+context.offset+5+delta!=callee)continue;
                    if(!read(at,current,context.pattern.size())||!mapped(at,current.size(),true))return false;
                    for(std::size_t j=0;j<current.size();++j)if(context.mask[j]&&current[j]!=context.pattern[j])return false;
                    std::memcpy(&delta,current.data()+context.offset+1,4);if(at+context.offset+5+delta!=callee)return false;
                    matches.push_back(at+context.offset);
                }
            if(matches.size()!=1)return false;sites.push_back(matches[0]);
        }
        return sites.size()==3&&sites[0]!=sites[1]&&sites[1]!=sites[2]&&sites[0]!=sites[2];
    }
    bool validate(std::uint64_t key){auto a=address(key);const auto* r=recipe(key);if(!a||!r||r->kind)return false;Bytes b;return mapped(a-r->offset,r->bytes.size(),true)&&read(a-r->offset,b,r->bytes.size())&&matches(b,*r);}
};
}
