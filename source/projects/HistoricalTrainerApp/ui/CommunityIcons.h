#pragma once
#include <windows.h>
#include <cstring>
#include "branding/CommunityPixels.h"
namespace app {
// UI-only cached DIBs; no PE icon or VERSIONINFO resources.
class CommunityIcons {
    std::array<HBITMAP,4> bitmaps{};
public:
    CommunityIcons(){
        const std::uint8_t* pixels[]={branding::YouTube.data(),branding::Kofi.data(),branding::Discord.data(),branding::GitHub.data()};
        BITMAPINFO info{};info.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);info.bmiHeader.biWidth=64;info.bmiHeader.biHeight=-64;info.bmiHeader.biPlanes=1;info.bmiHeader.biBitCount=32;info.bmiHeader.biCompression=BI_RGB;
        for(unsigned i=0;i<4;++i){void* data=nullptr;bitmaps[i]=CreateDIBSection(nullptr,&info,DIB_RGB_COLORS,&data,nullptr,0);if(bitmaps[i])std::memcpy(data,pixels[i],16384);}
    }
    ~CommunityIcons(){for(auto bitmap:bitmaps)if(bitmap)DeleteObject(bitmap);}
    CommunityIcons(const CommunityIcons&)=delete;CommunityIcons& operator=(const CommunityIcons&)=delete;
    bool ready()const{for(auto b:bitmaps)if(!b)return false;return true;}
    bool draw(HDC dc,unsigned index,int x,int y,int size)const noexcept{
        if(index>=4||!bitmaps[index])return false;HDC source=CreateCompatibleDC(dc);if(!source)return false;
        auto old=SelectObject(source,bitmaps[index]);BLENDFUNCTION blend{AC_SRC_OVER,0,255,AC_SRC_ALPHA};
        bool ok=AlphaBlend(dc,x,y,size,size,source,0,0,64,64,blend)!=FALSE;SelectObject(source,old);DeleteDC(source);return ok;
    }
};
}
