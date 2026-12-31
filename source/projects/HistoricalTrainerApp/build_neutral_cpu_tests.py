"""Compile and run synthetic self-process CPU tests. No game APIs or live probe."""
from pathlib import Path
import os,json,subprocess,hashlib,datetime
ROOT=Path(__file__).resolve().parents[2];APP=ROOT/'projects/HistoricalTrainerApp';B=ROOT/'build/phase4-neutral-cpu';B.mkdir(exist_ok=True)
load=lambda p:json.loads(p.read_text(encoding='utf-8-sig'))
sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
baseline=load(APP/'FROZEN_CORE.sha256.json')['files']
def check():assert baseline=={p.relative_to(ROOT).as_posix():sha(p) for p in (ROOT/'projects/HistoricalTrainer').rglob('*') if p.is_file()}
check();prior=load(ROOT/'build/phase4/build-result.json');cl=Path(prior['compiler']);vc=cl.parents[3];kits=Path('C:/Program Files (x86)/Windows Kits/10');sdk=prior['windows_sdk']
env={k.upper():v for k,v in os.environ.items()};env['INCLUDE']=';'.join(str(x) for x in [vc/'include',kits/'Include'/sdk/'ucrt',kits/'Include'/sdk/'shared',kits/'Include'/sdk/'um']);env['LIB']=';'.join(str(x) for x in [vc/'lib/x64',kits/'Lib'/sdk/'ucrt/x64',kits/'Lib'/sdk/'um/x64']);env['PATH']=str(cl.parent)+';'+env['PATH']
steps=[]
def run(name,args):
    p=subprocess.run([str(a) for a in args],env=env,cwd=B,capture_output=True,timeout=60)
    (B/(name+'.log')).write_bytes(p.stdout+p.stderr);steps.append(dict(name=name,exit_code=p.returncode))
    if p.returncode:raise RuntimeError((p.stdout+p.stderr).decode(errors='replace'))
    print(name+' PASS',flush=True)
run('assemble',[cl.with_name('ml64.exe'),'/nologo','/c','/Fo'+str(B/'wrapper.obj'),APP/'tests/NeutralWorkPointsCall.asm'])
run('compile',[cl,'/nologo','/std:c++17','/O2','/DNDEBUG','/EHsc','/W4','/WX','/utf-8','/MD','/DUNICODE','/D_UNICODE','/DWIN32_LEAN_AND_MEAN','/DNOMINMAX','/c',APP/'tests/NeutralWorkPointsCpuTests.cpp','/Fo'+str(B/'test.obj')])
exe=B/'NeutralWorkPointsCpuTests.exe';lib=ROOT/'build/phase4/HistoricalTrainer.lib'
run('link',[cl.with_name('link.exe'),'/nologo','/SUBSYSTEM:CONSOLE','/OUT:'+str(exe),B/'test.obj',B/'wrapper.obj',lib,'kernel32.lib'])
report=ROOT/'analysis/PHASE4_WORK_POINTS_CPU_TESTS.json'
run('synthetic-cpu',[exe,report]);data=load(report);assert data['passed']==192 and data['failed']==0 and not data['game_process_accessed']
check()
(B/'build-result.json').write_text(json.dumps(dict(result='PASS',timestamp_utc=datetime.datetime.now(datetime.timezone.utc).isoformat(),compiler=str(cl),configuration='Release x64 /O2 /MD /W4 /WX C++17 + MASM',steps=steps,exe_sha256=sha(exe),historical_library_sha256=sha(lib),core_unchanged=True,game_process_accessed=False,test_report=report.relative_to(ROOT).as_posix()),indent=2)+'\n')
print('192 self-process comparisons PASS. Frozen core unchanged; no game access.')
