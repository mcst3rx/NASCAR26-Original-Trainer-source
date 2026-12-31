"""Narrow Stage 1 failure diagnostic. Same read-only rights, no privilege changes.
No process-memory write/allocation/protection API is loaded or invoked.
"""
import ctypes as c
from ctypes import wintypes as w
from pathlib import Path
import json,hashlib,datetime
ROOT=Path(__file__).resolve().parents[2]
events=[json.loads(line) for line in (ROOT/'analysis/PHASE4_STAGE1_LIVE.jsonl').read_text().splitlines()]
pid=next(e['pid'] for e in events if e['event']=='open')
k=c.WinDLL('kernel32',use_last_error=True)
k.OpenProcess.argtypes=[w.DWORD,w.BOOL,w.DWORD];k.OpenProcess.restype=w.HANDLE
k.CloseHandle.argtypes=[w.HANDLE];k.CloseHandle.restype=w.BOOL
k.CreateToolhelp32Snapshot.argtypes=[w.DWORD,w.DWORD];k.CreateToolhelp32Snapshot.restype=w.HANDLE
k.QueryFullProcessImageNameW.argtypes=[w.HANDLE,w.DWORD,w.LPWSTR,c.POINTER(w.DWORD)];k.QueryFullProcessImageNameW.restype=w.BOOL
k.WaitForSingleObject.argtypes=[w.HANDLE,w.DWORD];k.WaitForSingleObject.restype=w.DWORD
result={'timestamp_utc':datetime.datetime.now(datetime.timezone.utc).isoformat(),'pid':pid,'access':'0x101010','writes':0,'privilege_changes':0,'allocations':0,'protection_changes':0}
c.set_last_error(0);handle=k.OpenProcess(0x101010,False,pid)
result['open_success']=bool(handle);result['open_error']=c.get_last_error()
if handle:
    try:
        result['wait_result']=k.WaitForSingleObject(handle,0)
        name=c.create_unicode_buffer(32768);size=w.DWORD(len(name));c.set_last_error(0)
        ok=k.QueryFullProcessImageNameW(handle,0,name,c.byref(size));result['query_image_success']=bool(ok);result['query_image_error']=c.get_last_error()
        if ok:
            result['path']=name.value
            result['target_filename_matches']=Path(name.value).name.casefold()=='nascar25_steam-win64-shipping.exe'.casefold()
            if result['target_filename_matches']:
                p=Path(name.value);result['file_size']=p.stat().st_size;result['sha256']=hashlib.file_digest(p.open('rb'),'sha256').hexdigest()
        c.set_last_error(0);snapshot=k.CreateToolhelp32Snapshot(0x18,pid)
        error=c.get_last_error();valid=snapshot not in (None,c.c_void_p(-1).value)
        result['module_snapshot_success']=valid;result['module_snapshot_error']=error
        result['module_snapshot_error_text']=c.FormatError(error).strip() if error else ''
        if valid:k.CloseHandle(snapshot)
    finally:k.CloseHandle(handle)
(ROOT/'analysis/PHASE4_STAGE1_DIAGNOSTIC.json').write_text(json.dumps(result,indent=2)+'\n',encoding='utf-8')
print(json.dumps(result,indent=2))
