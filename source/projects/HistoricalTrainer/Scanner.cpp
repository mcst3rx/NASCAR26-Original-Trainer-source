#include "HistoricalTrainer.h"
#include <algorithm>
#include <sstream>
#include <stdexcept>

namespace historical {
static bool wildcard(char c) { return c=='*' || c=='?'; }
static unsigned hexNibble(char c) {
    if (c>='0' && c<='9') return unsigned(c-'0');
    if (c>='a' && c<='f') return unsigned(c-'a')+10;
    if (c>='A' && c<='F') return unsigned(c-'A')+10;
    throw std::invalid_argument("native hex conversion failure (CLR exception adapter unresolved)");
}
// AoBScan worker 0x140010dc0. Known 14 patterns use complete bytes and '*'.
// Native parser also recognizes '?', '**', '??' and wildcard nibbles.
// Only valid evidence grammar is claimed; malformed whitespace/error contracts
// are not an exact reimplementation of String.Split/Convert.ToByte.
std::vector<MaskByte> parsePattern(const std::string& text) {
    std::vector<MaskByte> result;
    std::istringstream input(text); std::string token;
    while (input>>token) {
        if (token=="*" || token=="?" || token=="**" || token=="??") result.push_back({0,0});
        else if (token.size()==2) {
            unsigned mask=0,value=0;
            if (!wildcard(token[0])) { mask|=0xf0; value|=hexNibble(token[0])<<4; }
            if (!wildcard(token[1])) { mask|=0x0f; value|=hexNibble(token[1]); }
            result.push_back({std::uint8_t(value),std::uint8_t(mask)});
        } else throw std::invalid_argument("UNRESOLVED non-evidence AOB grammar");
    }
    return result;
}
// FindPattern 0x14000f980; inclusive final candidate. Integer narrowing is
// explicit to avoid a false claim that the original used size_t throughout.
std::int32_t findPattern(const Bytes& memory, const std::vector<MaskByte>& pattern, std::int32_t start) {
    const auto length = signed32(static_cast<std::uint32_t>(memory.size()));
    const auto count = signed32(static_cast<std::uint32_t>(pattern.size()));
    if (length<=0 || count<=0 || count>length || start>length-count) return -1;
    if (start<0) throw std::out_of_range("UNRESOLVED native negative-pointer scan; unreachable for known ordinary buffers");
    for (std::int32_t offset=start; offset<=length-count; ++offset) {
        std::int32_t i=0;
        while (i<count && (memory[static_cast<std::size_t>(offset)+i]&pattern[i].mask)==pattern[i].value) ++i;
        if (i==count) return offset;
    }
    return -1;
}
std::vector<Address> scanExecutable(Ports& p, std::function<Address()> process, Address start, Address end, const std::string& aob) {
    const auto pattern=parsePattern(aob);
    const auto system=p.systemInfo();
    if (signed64(start)<signed64(system.minimum)) start=system.minimum;
    if (signed64(end)>signed64(system.maximum)) end=system.maximum;
    struct ScanRegion { Address scanBase,size,regionBase; };
    std::vector<ScanRegion> regions;
    Address cursor=start;
    for (;;) {
        Region region{};
        // Query precedes the end test in the historical worker.
        if (!p.query(process(),cursor,region) || cursor>=end || cursor+region.size<=cursor) break;
        bool accepted = region.state==0x1000 && region.base<system.maximum &&
            !(region.protect&0x100) && !(region.protect&1) &&
            (region.type==0x20000 || region.type==0x1000000) &&
            (region.protect&(0x10|0x20|0x40|0x80));
        // Actual trainer passes readable=false,writable=false,executable=true.
        // Preserve full region size, even if its end exceeds the requested end.
        if (accepted) {
            if (!regions.empty() && regions.back().regionBase+regions.back().size==region.base)
                regions.back().size+=region.size;
            else regions.push_back({cursor,region.size,region.base});
        }
        cursor=region.base+region.size;
    }
    std::vector<std::function<std::vector<Address>()>> workers;
    for (const auto& region : regions) {
        workers.push_back([&p,process,region,pattern] {
            Bytes bytes=p.readScanBuffer(process(),region.scanBase,region.size);
            std::vector<Address> found;
            const auto count=signed32(static_cast<std::uint32_t>(pattern.size()));
            std::int32_t previous=-count;
            do {
                previous=findPattern(bytes,pattern,signed32(std::uint32_t(previous)+std::uint32_t(count)));
                if (previous>=0) found.push_back(region.scanBase+static_cast<Address>(previous));
            } while (previous!=-1); // Non-overlapping: +pattern length, NOT +1.
            return found;
        });
    }
    auto results=p.parallelScanRegions(std::move(workers)); // Parallel.ForEach + ConcurrentBag
    std::sort(results.begin(),results.end(),[](Address a,Address b){ return signed64(a)<signed64(b); });
    return results; // Ascending OrderBy; caller selects first, no uniqueness test.
}
}
