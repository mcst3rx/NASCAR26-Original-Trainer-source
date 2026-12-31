"""Measure the unchanged footer font/text with native GDI; no desktop/game access."""
import ctypes,json,sys
from ctypes import wintypes as w
u=ctypes.WinDLL('user32',use_last_error=True);g=ctypes.WinDLL('gdi32',use_last_error=True)
g.CreateCompatibleDC.argtypes=[w.HDC];g.CreateCompatibleDC.restype=w.HDC
g.CreateFontW.argtypes=[ctypes.c_int]*5+[w.DWORD]*8+[w.LPCWSTR];g.CreateFontW.restype=w.HANDLE
g.SelectObject.argtypes=[w.HDC,w.HANDLE];g.SelectObject.restype=w.HANDLE
g.DeleteObject.argtypes=[w.HANDLE];g.DeleteDC.argtypes=[w.HDC]
u.DrawTextW.argtypes=[w.HDC,w.LPCWSTR,ctypes.c_int,ctypes.POINTER(w.RECT),w.UINT];u.DrawTextW.restype=ctypes.c_int
px=lambda value,dpi:(value*dpi+48)//96
result=[]
for dpi in [96,144,192]:
 dc=g.CreateCompatibleDC(None);font=g.CreateFontW(-(9*dpi//72),0,0,0,400,0,0,0,1,0,0,5,0,'Segoe UI');assert dc and font
 old=g.SelectObject(dc,font)
 rect=w.RECT(0,0,px(137,dpi),px(35,dpi))
 height=u.DrawTextW(dc,'RACE CONTROL\n1.0.0 / MCST3RX',-1,ctypes.byref(rect),0x400|0x800|1)
 assert height>0 and height<=px(35,dpi)
 bottom_padding=px(632,dpi)-(px(632,dpi)-px(40,dpi)+height)
 assert bottom_padding>=px(6,dpi)
 result.append(dict(dpi=dpi,measured_text_height=height,available_rectangle_height=px(35,dpi),actual_bottom_padding=bottom_padding,result='PASS'))
 g.SelectObject(dc,old);g.DeleteObject(font);g.DeleteDC(dc)
if len(sys.argv)>1:
 from pathlib import Path
 Path(sys.argv[1]).write_text(json.dumps(result,indent=2),encoding='utf-8')
print(json.dumps(result,indent=2))
