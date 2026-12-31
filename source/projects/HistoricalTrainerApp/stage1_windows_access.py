"""Read-only Windows/API diagnosis. No privilege, token, DACL or memory changes."""
import ctypes as c
from ctypes import wintypes as w
from pathlib import Path
import json,datetime,os,struct
ROOT=Path(__file__).resolve().parents[2]
k=c.WinDLL('kernel32',use_last_error=True);a=c.WinDLL('advapi32',use_last_error=True)
def api(dll,name,args,result):
    fn=getattr(dll,name);fn.argtypes=args;fn.restype=result;return fn
openproc=api(k,'OpenProcess',[w.DWORD,w.BOOL,w.DWORD],w.HANDLE)
close=api(k,'CloseHandle',[w.HANDLE],w.BOOL)
snapshot=api(k,'CreateToolhelp32Snapshot',[w.DWORD,w.DWORD],w.HANDLE)
image=api(k,'QueryFullProcessImageNameW',[w.HANDLE,w.DWORD,w.LPWSTR,c.POINTER(w.DWORD)],w.BOOL)
arch=api(k,'IsWow64Process2',[w.HANDLE,c.POINTER(w.WORD),c.POINTER(w.WORD)],w.BOOL)
wait=api(k,'WaitForSingleObject',[w.HANDLE,w.DWORD],w.DWORD)
times=api(k,'GetProcessTimes',[w.HANDLE,*([c.POINTER(w.FILETIME)]*4)],w.BOOL)
class ProcessEntry(c.Structure):
    _fields_=[('dwSize',w.DWORD),('cntUsage',w.DWORD),('th32ProcessID',w.DWORD),('th32DefaultHeapID',c.c_size_t),('th32ModuleID',w.DWORD),('cntThreads',w.DWORD),('th32ParentProcessID',w.DWORD),('pcPriClassBase',w.LONG),('dwFlags',w.DWORD),('szExeFile',w.WCHAR*260)]
first=api(k,'Process32FirstW',[w.HANDLE,c.POINTER(ProcessEntry)],w.BOOL);nxt=api(k,'Process32NextW',[w.HANDLE,c.POINTER(ProcessEntry)],w.BOOL)
opentoken=api(a,'OpenProcessToken',[w.HANDLE,w.DWORD,c.POINTER(w.HANDLE)],w.BOOL)
getinfo=api(a,'GetTokenInformation',[w.HANDLE,c.c_int,c.c_void_p,w.DWORD,c.POINTER(w.DWORD)],w.BOOL)
restricted=api(a,'IsTokenRestricted',[w.HANDLE],w.BOOL)
sidcount=api(a,'GetSidSubAuthorityCount',[c.c_void_p],c.POINTER(w.BYTE));sidpart=api(a,'GetSidSubAuthority',[c.c_void_p,w.DWORD],c.POINTER(w.DWORD))
enum=api(k,'K32EnumProcessModulesEx',[w.HANDLE,c.POINTER(w.HMODULE),w.DWORD,c.POINTER(w.DWORD),w.DWORD],w.BOOL)
class ModInfo(c.Structure):_fields_=[('base',c.c_void_p),('size',w.DWORD),('entry',c.c_void_p)]
moduleinfo=api(k,'K32GetModuleInformation',[w.HANDLE,w.HMODULE,c.POINTER(ModInfo),w.DWORD],w.BOOL)
modulename=api(k,'K32GetModuleFileNameExW',[w.HANDLE,w.HMODULE,w.LPWSTR,w.DWORD],w.DWORD)
class Region(c.Structure):
    _fields_=[('base',c.c_void_p),('allocation',c.c_void_p),('allocationProtect',w.DWORD),('partition',w.WORD),('size',c.c_size_t),('state',w.DWORD),('protect',w.DWORD),('type',w.DWORD)]
query=api(k,'VirtualQueryEx',[w.HANDLE,c.c_void_p,c.POINTER(Region),c.c_size_t],c.c_size_t)
def call(fn,*args):
    c.set_last_error(0);value=fn(*args);err=c.get_last_error();return value,err
def token(h):
    t=w.HANDLE();ok,error=call(opentoken,h,8,c.byref(t));out={'query_success':bool(ok),'error':error}
    if not ok:return out
    try:
        out['restricted']=bool(restricted(t))
        for label,kind in [('elevation_type',18),('elevated',20),('integrity',25),('app_container',29)]:
            size=w.DWORD();getinfo(t,kind,None,0,c.byref(size));b=c.create_string_buffer(size.value)
            ok,err=call(getinfo,t,kind,b,size.value,c.byref(size))
            if not ok:out[label]={'error':err};continue
            if kind==25:
                sid=c.cast(b,c.POINTER(c.c_void_p))[0];rid=sidpart(sid,sidcount(sid)[0]-1)[0]
                out['integrity_rid']=rid;out['integrity_name']={4096:'Low',8192:'Medium',8448:'MediumPlus',12288:'High',16384:'System'}.get(rid,'Other')
            else:out[label]=c.cast(b,c.POINTER(w.DWORD))[0]
        return out
    finally:close(t)
def process_details(pid):
    h,error=call(openproc,0x101000,False,pid);d={'pid':pid,'query_open_success':bool(h),'error':error}
    if not h:return d
    try:
        path=c.create_unicode_buffer(32768);length=w.DWORD(len(path));ok,e=call(image,h,0,path,c.byref(length));d['path']=path.value if ok else None;d['image_error']=e
        pm=w.WORD();nm=w.WORD();ok,e=call(arch,h,c.byref(pm),c.byref(nm));d['architecture']={'success':bool(ok),'process_machine':hex(pm.value),'native_machine':hex(nm.value),'error':e}
        f=[w.FILETIME() for _ in range(4)];ok,e=call(times,h,*[c.byref(x) for x in f]);d['creation_filetime']=(f[0].dwHighDateTime<<32)|f[0].dwLowDateTime if ok else None
        d['wait_result']=wait(h,0);d['token']=token(h);return d
    finally:close(h)
snap,error=call(snapshot,2,0)
if snap in (None,c.c_void_p(-1).value):raise RuntimeError(f'Process inventory failed: {error}')
entries=[]
try:
    pe=ProcessEntry();pe.dwSize=c.sizeof(pe);ok=first(snap,c.byref(pe))
    while ok:
        if pe.szExeFile.casefold() in ['nascar25_steam-win64-shipping.exe','historicaltrainerapp.exe','stage1probe.exe']:
            entries.append({'pid':pe.th32ProcessID,'parent_pid':pe.th32ParentProcessID,'name':pe.szExeFile})
        ok=nxt(snap,c.byref(pe))
finally:close(snap)
targets=[e for e in entries if e['name'].casefold()=='nascar25_steam-win64-shipping.exe']
result={'timestamp_utc':datetime.datetime.now(datetime.timezone.utc).isoformat(),'caller':process_details(os.getpid()),'python_pointer_bits':c.sizeof(c.c_void_p)*8,'matching_processes':entries,'application_process_details':[process_details(e['pid']) for e in entries if e not in targets],'writes':0,'privilege_changes':0,'protection_changes':0}
result['access_tests']=[];result['snapshot_tests']=[]
if len(targets)==1:
    pid=targets[0]['pid'];result['target']=process_details(pid)
    for rights in [0x1000,0x10,0x400,0x410,0x101010,0x101410]:
        h,err=call(openproc,rights,False,pid);test={'rights':hex(rights),'open_success':bool(h),'open_error':err}
        if h:
            try:
                region=Region();count,e=call(query,h,0x10000,c.byref(region),c.sizeof(region));test['virtual_query']={'success':bool(count),'error':e}
                mods=(w.HMODULE*4096)();needed=w.DWORD();ok,e=call(enum,h,mods,c.sizeof(mods),c.byref(needed),3)
                test['psapi']={'success':bool(ok),'error':e,'bytes_needed':needed.value}
                if ok and 0<needed.value<=c.sizeof(mods):
                    info=ModInfo();ok,e=call(moduleinfo,h,mods[0],c.byref(info),c.sizeof(info));name=c.create_unicode_buffer(32768);got,ne=call(modulename,h,mods[0],name,len(name))
                    test['psapi']['first_module']={'info_success':bool(ok),'info_error':e,'base':hex(info.base or 0),'size':info.size,'path':name.value if got else None,'path_error':ne}
            finally:close(h)
        result['access_tests'].append(test)
    for testpid,label in [(os.getpid(),'self'),(pid,'target')]:
        for flags in [8,0x18]:
            h,e=call(snapshot,flags,testpid);valid=h not in (None,c.c_void_p(-1).value)
            result['snapshot_tests'].append({'process':label,'pid':testpid,'flags':hex(flags),'success':valid,'error':e,'message':c.FormatError(e).strip() if e else ''})
            if valid:close(h)
for name in ['build/phase4/Stage1Probe.exe','build/phase5/HistoricalTrainerApp.exe']:
    p=ROOT/name;b=p.read_bytes();off=struct.unpack_from('<I',b,0x3c)[0];result.setdefault('pe_machine',{})[name]=hex(struct.unpack_from('<H',b,off+4)[0])
path=ROOT/'analysis'/('PHASE4_WINDOWS_ACCESS_'+datetime.datetime.now(datetime.timezone.utc).strftime('%Y%m%dT%H%M%S%fZ')+'.json')
path.write_text(json.dumps(result,indent=2)+'\n',encoding='utf-8');print(json.dumps(result,indent=2));print('Saved:',path)
