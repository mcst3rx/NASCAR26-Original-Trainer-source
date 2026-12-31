"""Build only the corrected read-only observer; preserve app/library candidates."""
from pathlib import Path
import os,json,subprocess,hashlib
ROOT=Path(__file__).resolve().parents[2];APP=ROOT/'projects/HistoricalTrainerApp';OLD=ROOT/'build/phase4';BUILD=ROOT/'build/phase4-stage1-psapi'
BUILD.mkdir(exist_ok=True);(BUILD/'logs').mkdir(exist_ok=True)
prior=json.loads((OLD/'build-result.json').read_text());cl=Path(prior['compiler']);vc=cl.parents[3];kits=Path('C:/Program Files (x86)/Windows Kits/10');sdk=prior['windows_sdk']
env={k.upper():v for k,v in os.environ.items()};env['INCLUDE']=';'.join(str(x) for x in [vc/'include',kits/'Include'/sdk/'ucrt',kits/'Include'/sdk/'shared',kits/'Include'/sdk/'um']);env['LIB']=';'.join(str(x) for x in [vc/'lib/x64',kits/'Lib'/sdk/'ucrt/x64',kits/'Lib'/sdk/'um/x64']);env['PATH']=str(cl.parent)+';'+env['PATH']
steps=[]
def run(label,command):
    p=subprocess.run([str(x) for x in command],env=env,cwd=BUILD,capture_output=True,timeout=120);(BUILD/'logs'/(label+'.log')).write_bytes(p.stdout+p.stderr)
    steps.append({'step':label,'exit_code':p.returncode,'command':[str(x) for x in command]})
    if p.returncode:raise RuntimeError((p.stdout+p.stderr).decode(errors='replace'))
    print(label+' PASS',flush=True)
objects=[]
for name,source in [('Stage1Probe',APP/'Stage1Probe.cpp'),('Stage1Psapi',APP/'RuntimeCompatibility/Stage1Psapi.cpp')]:
    obj=BUILD/(name+'.obj');run('compile-'+name,[cl,'/nologo','/std:c++17','/O2','/DNDEBUG','/EHsc','/W4','/WX','/utf-8','/MD','/DUNICODE','/D_UNICODE','/DWIN32_LEAN_AND_MEAN','/DNOMINMAX','/D_WIN32_WINNT=0x0A00','/c',source,'/Fo'+str(obj)]);objects.append(obj)
run('link',[cl.with_name('link.exe'),'/nologo','/SUBSYSTEM:CONSOLE','/OUT:'+str(BUILD/'Stage1Probe.exe'),*objects,OLD/'ProcessMemory.obj',OLD/'ModuleScanner.obj',OLD/'MockProcessMemory.obj',OLD/'HistoricalTrainerIntegration.lib',OLD/'HistoricalTrainer.lib','user32.lib','advapi32.lib'])
results=[]
for mode,wanted in [('--mock','PASS'),('--mock-ambiguous','AMBIGUOUS'),('--mock-missing','MISSING'),('--mock-mismatch','MISMATCHED')]:
    path=BUILD/(mode[2:]+'.jsonl');p=subprocess.run([str(BUILD/'Stage1Probe.exe'),mode,str(path)],capture_output=True,timeout=30)
    rows=[json.loads(s) for s in path.read_text().splitlines()];sigs=[r for r in rows if r['event']=='signature']
    assert p.returncode==(0 if wanted=='PASS' else 3) and len(sigs)==14 and next(r for r in sigs if r['slot']==0)['classification']==wanted
    assert rows[0]['mock'] and rows[-1]['windows_backend_instances']==0
    results.append({'mode':mode,'passed':True,'live_windows_backends':0})
baseline=json.loads((APP/'FROZEN_CORE.sha256.json').read_text())['files'];sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
assert baseline=={p.relative_to(ROOT).as_posix():sha(p) for p in (ROOT/'projects/HistoricalTrainer').rglob('*') if p.is_file()}
(BUILD/'build-result.json').write_text(json.dumps({'result':'PASS','compiler':str(cl),'steps':steps,'mock_tests':results,'game_accessed_by_build':False,'core_unchanged':True,'probe_sha256':sha(BUILD/'Stage1Probe.exe'),'linked_original_library_sha256':sha(OLD/'HistoricalTrainer.lib')},indent=2)+'\n')
print('Four mock scenarios PASS; frozen core unchanged; no live execution in build script.')
