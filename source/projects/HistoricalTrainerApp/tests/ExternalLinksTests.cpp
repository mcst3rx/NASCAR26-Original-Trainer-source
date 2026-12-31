#include "../ExternalLinks.h"
#include <string>
#include <vector>
#include <fstream>
#include <filesystem>
#include <iostream>
#include <stdexcept>
static void check(bool b){if(!b)throw std::runtime_error("Link routing assertion failed");}
int wmain(int argc,wchar_t** argv){
    if(argc!=2)return 2;unsigned passed=0;
    try{
        std::vector<std::wstring> seen;
        app::ExternalLinks links([&](const wchar_t* url)->std::intptr_t{seen.emplace_back(url);return 33;});
        check(seen.empty());++passed;
        const wchar_t* expected[]={L"https://www.youtube.com/@mcst3rx",L"https://ko-fi.com/mcst3rx",L"https://discord.gg/TyVaFfSsnT"};
        for(unsigned i=0;i<3;++i){check(links.open(21+i));check(seen.size()==i+1&&seen.back()==expected[i]);++passed;}
        check(!links.open(0)&&!links.open(100)&&!links.open(24)&&seen.size()==3);++passed;
        for(std::intptr_t code:{0,2,31,32,33}){unsigned calls=0;app::ExternalLinks boundary([&](const wchar_t*){++calls;return code;});check(boundary.open(21)==(code>32)&&calls==1);}++passed;
        app::ExternalLinks unavailable({});check(!unavailable.open(21));++passed;
        check(links.open(8001)&&seen.size()==4&&seen.back()==L"https://github.com/mcst3rx");++passed;
        std::ofstream out{std::filesystem::path(argv[1])};out<<"{\"passed\":"<<passed<<",\"failed\":0,\"browser_opened\":false,\"startup_launch_calls\":0,\"exact_urls\":4}\n";
        std::cout<<passed<<" link tests passed\n";return out?0:2;
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
