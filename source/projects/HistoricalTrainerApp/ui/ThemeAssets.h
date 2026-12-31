#pragma once
#include <windows.h>
#include <array>
#include <cstdint>
#include <cstring>
namespace app {
// Decorative native resources only. Loaded once; no runtime image decoder.
class ThemeAssets {
    struct Asset {HBITMAP bitmap=nullptr;int width=0,height=0;};
    std::array<Asset,8> assets{};
public:
    ThemeAssets(){
        for(unsigned i=0;i<assets.size();++i){
            auto module=GetModuleHandleW(nullptr);auto res=FindResourceW(module,MAKEINTRESOURCEW(9101+i),RT_RCDATA);
            if(!res)continue;auto size=SizeofResource(module,res);auto loaded=LoadResource(module,res);
            auto bytes=static_cast<const std::uint8_t*>(LockResource(loaded));if(!bytes||size<8)continue;
            std::uint32_t w=0,h=0;std::memcpy(&w,bytes,4);std::memcpy(&h,bytes+4,4);
            if(!w||!h||w>4096||h>4096||size!=8+static_cast<std::uint64_t>(w)*h*4)continue;
            BITMAPINFO info{};info.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);info.bmiHeader.biWidth=static_cast<LONG>(w);info.bmiHeader.biHeight=-static_cast<LONG>(h);info.bmiHeader.biPlanes=1;info.bmiHeader.biBitCount=32;
            void* data=nullptr;auto bitmap=CreateDIBSection(nullptr,&info,DIB_RGB_COLORS,&data,nullptr,0);
            if(bitmap){std::memcpy(data,bytes+8,size-8);assets[i]={bitmap,static_cast<int>(w),static_cast<int>(h)};}
        }
    }
    ~ThemeAssets(){for(auto& a:assets)if(a.bitmap)DeleteObject(a.bitmap);}
    bool ready()const{for(auto& a:assets)if(!a.bitmap)return false;return true;}
    bool draw(HDC dc,unsigned index,int x,int y,int w,int h)const noexcept{
        if(index>=assets.size()||!assets[index].bitmap)return false;const auto& a=assets[index];
        auto source=CreateCompatibleDC(dc);if(!source)return false;auto old=SelectObject(source,a.bitmap);
        BLENDFUNCTION blend{AC_SRC_OVER,0,255,AC_SRC_ALPHA};bool ok=AlphaBlend(dc,x,y,w,h,source,0,0,a.width,a.height,blend)!=FALSE;
        SelectObject(source,old);DeleteDC(source);return ok;
    }
};
}
