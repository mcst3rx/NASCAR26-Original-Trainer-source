#include "NumericInputAdapter.h"
#include "ErrorHandling.h"
#include <charconv>
#include <cmath>
#include <cstring>
#include <limits>
namespace app {
static std::string trim(std::string s) {
    const auto first=s.find_first_not_of(" \t\r\n\v\f");
    if(first==std::string::npos) return "";
    return s.substr(first,s.find_last_not_of(" \t\r\n\v\f")-first+1);
}
static std::string normalize(const std::optional<std::string>& text) {
    auto s=trim(text.value_or("0"));
    if(s.empty()) throw Failure(ErrorCode::InvalidNumber,"Enter a number; empty input is not converted to zero.");
    if(s[0]=='+') {
        s.erase(0,1);
        if(!s.empty()&&(s[0]=='+'||s[0]=='-'))throw Failure(ErrorCode::InvalidNumber,"Only one leading sign is allowed.");
    }
    if(s.empty() || s.find_first_of(",_%")!=std::string::npos)
        throw Failure(ErrorCode::InvalidNumber,"Use '.' for decimals and no thousands separators.");
    return s;
}
std::int32_t NumericInputAdapter::integer(const std::optional<std::string>& text) {
    auto s=normalize(text);std::int32_t value=0;
    auto result=std::from_chars(s.data(),s.data()+s.size(),value,10);
    if(result.ec!=std::errc{} || result.ptr!=s.data()+s.size())
        throw Failure(ErrorCode::InvalidNumber,"Expected a signed whole number from -2147483648 to 2147483647.");
    return value;
}
float NumericInputAdapter::single(const std::optional<std::string>& text) {
    if(!text)throw Failure(ErrorCode::InvalidNumber,"Floating-point input cannot be null (native float writer rejects null).");
    auto s=normalize(text);float value=0;
    auto result=std::from_chars(s.data(),s.data()+s.size(),value,std::chars_format::general);
    if(result.ec!=std::errc{} || result.ptr!=s.data()+s.size() || !std::isfinite(value))
        throw Failure(ErrorCode::InvalidNumber,"Expected a finite 32-bit decimal number ('.' separator); value is invalid or out of range.");
    return value;
}
std::string NumericInputAdapter::format(float value) {
    if(!std::isfinite(value)) throw Failure(ErrorCode::InvalidNumber,"Non-finite values are rejected by the integration layer.");
    char buffer[64];auto result=std::to_chars(buffer,buffer+sizeof buffer,value,std::chars_format::general,std::numeric_limits<float>::max_digits10);
    if(result.ec!=std::errc{}) throw Failure(ErrorCode::InvalidNumber,"Number could not be formatted.");
    return std::string(buffer,result.ptr);
}
historical::Bytes NumericInputAdapter::bytes(const char* kind,const std::optional<std::string>& text) {
    if(std::strcmp(kind,"int")==0) return historical::little32(static_cast<std::uint32_t>(integer(text)));
    if(std::strcmp(kind,"float")!=0) throw Failure(ErrorCode::InvalidNumber,"Unsupported numeric memory format.");
    // Keep parse -> format -> parse order; formatter/culture is compatibility-defined.
    float value=single(format(single(text)));std::uint32_t bits=0;
    static_assert(sizeof value==4); std::memcpy(&bits,&value,4);
    return historical::little32(bits);
}
std::string NumericInputAdapter::scaled(const std::optional<std::string>& text,float divisor) {
    float input=single(text);float output=input/divisor; // binary32 BEFORE formatting
    return format(output);
}
historical::Bytes NumericInputAdapter::validateEditor(const historical::Editor& editor,const std::string& input) {
    if(editor.slot==11){auto v=integer(input);if(v<0||v>999999999)throw Failure(ErrorCode::InvalidNumber,"RD application range: 0..999999999");}
    std::string s=input,strip=editor.strip;
    if(!strip.empty()) for(std::size_t pos=0;(pos=s.find(strip,pos))!=std::string::npos;)s.erase(pos,strip.size());
    if(editor.divisor!=1.0f)s=scaled(s,editor.divisor);
    return bytes(editor.format,s);
}
}
