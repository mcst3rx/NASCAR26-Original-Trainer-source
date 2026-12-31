#include "RuntimeAudit.h"
#include <chrono>
#include <ctime>
#include <iomanip>
#include <sstream>
#include <cstring>
#include <cmath>
namespace app {
using namespace historical;
std::string auditTimestamp(){
    const auto now=std::chrono::system_clock::now();auto t=std::chrono::system_clock::to_time_t(now);std::tm utc{};gmtime_s(&utc,&t);
    auto ms=std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()).count()%1000;
    std::ostringstream s;s<<std::put_time(&utc,"%Y-%m-%dT%H:%M:%S")<<'.'<<std::setw(3)<<std::setfill('0')<<ms<<'Z';return s.str();
}
std::string auditQuote(const std::string& value){
    std::ostringstream s;s<<'"';for(unsigned char c:value){if(c=='"'||c=='\\')s<<'\\'<<c;else if(c<32)s<<"\\u"<<std::hex<<std::setw(4)<<std::setfill('0')<<unsigned(c);else s<<c;}s<<'"';return s.str();
}
std::string auditHex(const Bytes& data){std::ostringstream s;for(auto b:data)s<<std::hex<<std::setw(2)<<std::setfill('0')<<unsigned(b);return s.str();}
static std::string interpretations(const Bytes& bytes){
    if(bytes.size()!=4)return "null";std::int32_t i=0;std::uint32_t u=0;float f=0;std::memcpy(&i,bytes.data(),4);std::memcpy(&u,bytes.data(),4);std::memcpy(&f,bytes.data(),4);
    std::ostringstream s;s<<"{\"int32\":"<<i<<",\"uint32\":"<<u<<",\"float32\":";
    if(std::isfinite(f))s<<std::setprecision(9)<<f;else s<<"null";s<<"}";return s.str();
}
void RuntimeAudit::record(const std::string& fields){log<<"{\"timestamp_utc\":"<<auditQuote(auditTimestamp())<<','<<fields<<"}\n";log.flush();if(!log)throw std::runtime_error("Runtime audit log could not be flushed; stop testing.");}
RuntimeAudit::RuntimeAudit(std::unique_ptr<ProcessMemory> value,const std::filesystem::path& path):backend(std::move(value)),log(path,std::ios::app){
    if(!log)throw std::runtime_error("Runtime audit log cannot be opened; application initialization declined.");
    record("\"event\":\"session_start\",\"mock\":"+std::string(mock()?"true":"false"));
}
bool RuntimeAudit::write(Address h,Address at,const Bytes& expected,std::size_t& count){
    std::lock_guard<std::mutex> guard(lock);const auto id=++sequence;count=0;
    Bytes before(expected.size());std::size_t beforeCount=0;
    bool beforeOk=backend->read(h,at,before.data(),before.size(),beforeCount)&&beforeCount==before.size();before.resize(beforeCount);
    std::ostringstream common;common<<"\"write_id\":"<<id<<",\"context\":"<<auditQuote(context)<<",\"address\":\"0x"<<std::hex<<at<<"\",\"size\":"<<std::dec<<expected.size();
    const auto base=common.str();
    try{record(base+",\"event\":\"write_intent\",\"before_read_complete\":"+(beforeOk?"true":"false")+",\"before_hex\":"+auditQuote(auditHex(before))+",\"before_interpretations\":"+interpretations(before)+",\"expected_hex\":"+auditQuote(auditHex(expected))+",\"expected_interpretations\":"+interpretations(expected));}
    catch(const std::exception&){writeError=29;writeErrorValid=true;return false;} // Let caller restore page protection.
    // Explicit instrumentation gate: no unauditable write. This is not claimed
    // as recovered historical failure behavior.
    if(!beforeOk){writeError=299;writeErrorValid=true;try{record(base+",\"event\":\"write_blocked\",\"reason\":\"before_read_incomplete\"");}catch(const std::exception&){}return false;}
    bool ok=backend->write(h,at,expected,count);writeError=backend->lastError();writeErrorValid=true;
    Bytes after(expected.size());std::size_t afterCount=0;bool afterOk=backend->read(h,at,after.data(),after.size(),afterCount)&&afterCount==after.size();after.resize(afterCount);
    try{record(base+",\"event\":\"write_result\",\"write_api_success\":"+(ok?"true":"false")+",\"transferred\":"+std::to_string(count)+",\"write_error\":"+std::to_string(writeError)+",\"after_read_complete\":"+(afterOk?"true":"false")+",\"after_hex\":"+auditQuote(auditHex(after))+",\"after_interpretations\":"+interpretations(after)+",\"equals_expected_at_observation\":"+(afterOk&&after==expected?"true":"false"));}
    catch(const std::exception&){writeError=29;return false;} // Actual count remains available; caller performs cleanup.
    return ok; // Observation cannot turn a successful write into a different command.
}
}
