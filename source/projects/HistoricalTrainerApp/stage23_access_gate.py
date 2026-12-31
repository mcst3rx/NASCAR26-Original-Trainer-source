"""Stage 2/3 handle and saved-target gate. Never allocates, protects or writes."""
import ctypes as c
from ctypes import wintypes as w
from pathlib import Path
import json,datetime
ROOT=Path(__file__).resolve().parents[2]
r=json.loads((ROOT/'analysis/PHASE4_RUNTIME_RESULTS.json').read_text())
assert r['stage1']['result']=='PASS'
k=c.WinDLL('kernel32',use_last_error=True)
def api(name,args,restype):
    f=getattr(k,name);f.argtypes=args;f.restype=restype;return f
openp=api('OpenProcess',[w.DWORD,w.BOOL,w.DWORD],w.HANDLE)
close=api('CloseHandle',[w.HANDLE],w.BOOL)
wait=api('WaitForSingleObject',[w.HANDLE,w.DWORD],w.DWORD)
image=api('QueryFullProcessImageNameW',[w.HANDLE,w.DWORD,w.LPWSTR,c.POINTER(w.DWORD)],w.BOOL)
times=api('GetProcessTimes',[w.HANDLE,*([c.POINTER(w.FILETIME)]*4)],w.BOOL)
enum=api('K32EnumProcessModulesEx',[w.HANDLE,c.POINTER(w.HMODULE),w.DWORD,c.POINTER(w.DWORD),w.DWORD],w.BOOL)
class Info(c.Structure):_fields_=[('base',c.c_void_p),('size',w.DWORD),('entry',c.c_void_p)]
info=api('K32GetModuleInformation',[w.HANDLE,w.HMODULE,c.POINTER(Info),w.DWORD],w.BOOL)
def checked(ok,label):
    if not ok:raise RuntimeError(f'{label}: Win32 {c.get_last_error()}')
stamp=datetime.datetime.now(datetime.timezone.utc)
out=dict(timestamp_utc=stamp.isoformat(),pid=r['target']['pid'],stage1_log=r['stage1']['evidence'][0],writes=0,allocations=0,protection_changes=0,privilege_changes=0,signature_rescan=False)
h=None;hw=None
try:
    h=openp(0x101410,False,out['pid']);checked(h,'Read/query OpenProcess')
    assert wait(h,0)==258,'Process not alive'
    name=c.create_unicode_buffer(32768);n=w.DWORD(len(name));checked(image(h,0,name,c.byref(n)),'QueryFullProcessImageNameW')
    f=[w.FILETIME() for _ in range(4)];checked(times(h,*[c.byref(v) for v in f]),'GetProcessTimes')
    creation=(f[0].dwHighDateTime<<32)|f[0].dwLowDateTime
    mods=(w.HMODULE*4096)();needed=w.DWORD();checked(enum(h,mods,c.sizeof(mods),c.byref(needed),3),'K32EnumProcessModulesEx')
    assert 0<needed.value<=c.sizeof(mods),'Module list size invalid'
    m=Info();checked(info(h,mods[0],c.byref(m),c.sizeof(m)),'K32GetModuleInformation')
    out.update(path=name.value,creation_filetime=creation,module_base=hex(m.base),module_size=m.size)
    assert name.value.casefold()==r['target']['path'].casefold(),'Target path changed'
    assert creation==r['target']['creation_filetime'],'PID reused / process restarted'
    assert hex(m.base)==r['target']['module_base'] and m.size==r['target']['module_size'],'Module state changed'
    out['saved_target_gate']='PASS'
    # Add only the VM_WRITE / VM_OPERATION rights required by authorized tests.
    # No all-access request, token modification, remote call or patch performed.
    rights=0x101438;c.set_last_error(0);hw=openp(rights,False,out['pid']);error=0 if hw else c.get_last_error()
    out['intrusive_handle_gate']={'access':hex(rights),'success':bool(hw),'error':error,'error_text':c.FormatError(error).strip() if error else ''}
    out['result']='PASS' if hw else 'STOPPED_BEFORE_INSTALL'
    out['next_action']='Prepare/mock the gated harness before any writes' if hw else 'Stop; normal Windows access denied for required handle. No writes/protection/allocation attempted.'
except Exception as e:out.update(result='STOPPED_BEFORE_INSTALL',reason=str(e))
finally:
    if hw:close(hw)
    if h:close(h)
p=ROOT/'analysis'/('PHASE4_STAGE23_ACCESS_'+stamp.strftime('%Y%m%dT%H%M%S%fZ')+'.json')
p.write_text(json.dumps(out,indent=2)+'\n');print(json.dumps(out,indent=2));print('Saved:',p)
