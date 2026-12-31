#include "HistoricalTrainer.h"
#include <limits>
#include <stdexcept>

namespace historical {
static Address signExtended32(std::uint32_t bits) { return static_cast<Address>(signed32(bits)); }
static Address absoluteDistance(Address a,Address b) {
    auto difference=signed64(a-b);
    if (difference==std::numeric_limits<std::int64_t>::min())
        throw std::overflow_error("0x140169860 ThrowNegateTwosCompOverflow");
    return static_cast<Address>(difference<0 ? -difference : difference);
}
// FindFreeBlockForRegion 0x14000f4e0. All arithmetic that historically wraps
// uses unsigned bits, then signed comparisons. Retains the 32-bit region-size
// narrowing, strict free-size comparison, and unusual return-zero branch.
Address findFreeBlock(Ports& p,Address process,bool is64,Address near,std::uint32_t size) {
    auto system=p.systemInfo();
    if (near==0) return 0;
    Address lower=signed64(near)>0x70000000 ? near-0x70000000 : 0x10000;
    Address upper=signed64(near)<signed64(near+0x70000000) ? near+0x70000000 : Address(0)-0x10000;
    Address cursor=system.minimum;
    if (is64) {
        if (signed64(lower)>=signed64(system.minimum) && signed64(lower)<=signed64(system.maximum)) cursor=lower;
        if (!(signed64(upper)>=signed64(system.minimum) && signed64(upper)<=signed64(system.maximum))) upper=system.maximum;
    } else upper=system.maximum;
    Address best=0;
    const Address granularity=system.granularity;
    for (;;) {
        Region region{};
        if (!p.query(process,cursor,region)) return best;
        if (signed64(region.base)>signed64(upper)) return 0; // NOT best
        if (region.state==0x10000 && signed64(region.size)>static_cast<std::int64_t>(size)) {
            Address candidate=0;
            const auto remainder=signed64(region.base)%static_cast<std::int64_t>(granularity);
            bool usable=true;
            if (remainder<1) {
                candidate=region.base;
                if (signed64(candidate)<signed64(near)) {
                    candidate+=signExtended32(std::uint32_t(region.size)-size);
                    if (signed64(candidate)>signed64(near)) candidate=near;
                    candidate-=signExtended32(static_cast<std::uint32_t>(signed64(candidate)%static_cast<std::int64_t>(granularity)));
                }
            } else {
                auto padding=std::uint32_t(granularity)-static_cast<std::uint32_t>(remainder);
                if (signed64(region.size-signExtended32(padding))<static_cast<std::int64_t>(size)) usable=false;
                else {
                    candidate=region.base+signExtended32(padding);
                    if (signed64(candidate)<signed64(near)) {
                        candidate+=signExtended32(std::uint32_t(region.size)-padding-size);
                        if (signed64(candidate)>signed64(near)) candidate=near;
                        candidate-=signExtended32(static_cast<std::uint32_t>(signed64(candidate)%static_cast<std::int64_t>(granularity)));
                    }
                }
            }
            if (usable && (best==0 || absoluteDistance(candidate,near)<absoluteDistance(best,near))) best=candidate;
        }
        auto remainder=signed64(region.size)%static_cast<std::int64_t>(granularity);
        if (remainder>0) region.size+=granularity-static_cast<Address>(remainder);
        Address next=region.base+signExtended32(static_cast<std::uint32_t>(region.size));
        if (signed64(next)>=signed64(upper) || signed64(next)<=signed64(cursor)) return best;
        cursor=next;
    }
}
static void put32(Bytes& into,std::size_t at,std::uint32_t bits) {
    for (unsigned i=0;i<4;++i) into.at(at+i)=std::uint8_t(bits>>(8*i));
}
// CreateCodeCave 0x14000f320, WriteBytes 0x140010450.
Address createCodeCave(Ports& p,Address process,bool is64,Address source,const Bytes& instructions,unsigned extraNops) {
    constexpr std::uint32_t allocationSize=0x1000;
    Address allocation=0,probe=source;
    for (int tries=10;tries!=0;--tries) {
        Address candidate=findFreeBlock(p,process,is64,probe,allocationSize);
        allocation=p.allocate(process,candidate,allocationSize,0x3000,0x40);
        if (allocation!=0) break;
        probe+=0x10000;
    }
    if (allocation==0) allocation=p.allocate(process,0,allocationSize,0x3000,0x40);
    // No extra rejection of allocation==0, no rel32-range check, no invented
    // NOP/payload bounds and no write-success checks. Known inputs are bounded
    // by exact recovered templates; this is not a general-purpose API.
    Bytes patch(extraNops+5,0x90); patch.at(0)=0xe9;
    put32(patch,1,std::uint32_t(allocation)-std::uint32_t(source)-5);
    Bytes remote=instructions; remote.resize(instructions.size()+5);
    remote.at(instructions.size())=0xe9;
    put32(remote,instructions.size()+1,std::uint32_t(source)+std::uint32_t(patch.size())-
          (std::uint32_t(instructions.size())+std::uint32_t(allocation))-5);
    (void)p.write(process,allocation,remote,true); // cave first; direct WriteBytes
    (void)p.write(process,source,patch,true);      // then source detour
    return allocation;
}
}
