"""Read-only final restoration check; no scanning or game writes."""
import ctypes as c
from ctypes import wintypes as w
from pathlib import Path
import json,datetime
ROOT=Path(__file__).resolve().parents[2]
r=json.loads((ROOT/'analysis/PHASE4_RUNTIME_RESULTS.json').read_text())
k=c.WinDLL('kernel32',use_last_error=True)
def api(n,a,t):
    f=getattr(k,n);f.argtypes=a;f.restype=t;return f
op=api('OpenProcess',[w.DWORD,w.BOOL,w.DWORD],w.HANDLE)
cl=api('CloseHandle',[w.HANDLE],w.BOOL)
read=api('ReadProcessMemory',[w.HANDLE,c.c_void_p,c.c_void_p,c.c_size_t,c.POINTER(c.c_size_t)],w.BOOL)
tm=api('GetProcessTimes',[w.HANDLE,*([c.POINTER(w.FILETIME)]*4)],w.BOOL)
wait=api('WaitForSingleObject',[w.HANDLE,w.DWORD],w.DWORD)
stamp=datetime.datetime.now(datetime.timezone.utc)
out=dict(timestamp_utc=stamp.isoformat(),pid=r['target']['pid'],writes=0,signature_rescan=False,sites=[])
h=op(0x101410,False,out['pid'])
try:
    assert h,'Read-only open failed: '+str(c.get_last_error())
    ft=[w.FILETIME() for _ in range(4)];assert tm(h,*[c.byref(t) for t in ft])
    creation=(ft[0].dwHighDateTime<<32)|ft[0].dwLowDateTime
    assert creation==r['target']['creation_filetime'],'Process lifetime changed'
    out['creation_filetime']=creation
    for s in r['signature_results']:
        a=int(s['live_matches'][0]['site_address'],16);expected=bytes.fromhex(s['expected_original_hex']);b=c.create_string_buffer(len(expected));n=c.c_size_t()
        ok=read(h,a,b,len(expected),c.byref(n));error=0 if ok else c.get_last_error()
        matches=bool(ok and n.value==len(expected) and b.raw==expected)
        out['sites'].append(dict(slot=s['slot'],address=hex(a),expected_hex=expected.hex(),readback_hex=b.raw[:n.value].hex(),matches=matches,error=error))
        assert matches,'Final restoration mismatch; STOP'
    assert wait(h,0)==258,'Process exited'
    out['result']='PASS';out['process_alive']=True
except Exception as e:out.update(result='FAIL',reason=str(e))
finally:
    if h:cl(h)
p=ROOT/'analysis'/('PHASE4_STAGE23_FINAL_BYTES_'+stamp.strftime('%Y%m%dT%H%M%S%fZ')+'.json')
p.write_text(json.dumps(out,indent=2)+'\n');print(out['result'],str(len(out['sites']))+'/14 sites');print(p)
