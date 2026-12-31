#pragma once
#include <windows.h>
namespace app::theme {
inline constexpr COLORREF Background=RGB(7,15,23),Surface=RGB(13,25,35),Field=RGB(5,9,14);
inline constexpr COLORREF Text=RGB(232,243,252),Muted=RGB(165,193,211),Border=RGB(35,61,80);
inline constexpr COLORREF Accent=RGB(34,194,255),AccentDark=RGB(8,50,70),Disabled=RGB(109,126,144);
inline constexpr COLORREF Success=RGB(0,221,195),Danger=RGB(255,57,92),Ready=RGB(8,103,178);
inline int px(int value,unsigned dpi){return MulDiv(value,static_cast<int>(dpi),96);}
}
