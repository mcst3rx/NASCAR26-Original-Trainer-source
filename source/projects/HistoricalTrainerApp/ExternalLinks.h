#pragma once
#include <array>
#include <functional>
#include <cstdint>
namespace app {
struct OfficialLink { unsigned controlId;const wchar_t* caption;const wchar_t* url; };
inline constexpr std::array<OfficialLink,4> OfficialLinks={{
    {21,L"YouTube",L"https://www.youtube.com/@mcst3rx"},
    {22,L"Ko-fi",L"https://ko-fi.com/mcst3rx"},
    {23,L"Discord",L"https://discord.gg/TyVaFfSsnT"},
    {8001,L"GitHub",L"https://github.com/mcst3rx"}
}};
// The caller supplies ShellExecute or a mock. Construction and lookup do not
// launch anything. Only these fixed HTTPS destinations can be requested.
class ExternalLinks {
    std::function<std::intptr_t(const wchar_t*)> launch;
public:
    explicit ExternalLinks(std::function<std::intptr_t(const wchar_t*)> fn):launch(std::move(fn)){}
    static const OfficialLink* find(unsigned id){for(const auto& link:OfficialLinks)if(link.controlId==id)return &link;return nullptr;}
    bool open(unsigned id)const{auto link=find(id);return link&&launch&&launch(link->url)>32;}
};
}
