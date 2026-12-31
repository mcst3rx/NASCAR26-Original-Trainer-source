"""Build the isolated Stage 2/3 probe and run mocks only. Never auto-run live."""
from pathlib import Path
import os,json,subprocess,hashlib,datetime,sys
ROOT=Path(__file__).resolve().parents[2];APP=ROOT/'projects/HistoricalTrainerApp';OLD=ROOT/'build/phase4';BUILD=ROOT/'build/phase4-stage23'
offline_diagnostics='--offline-diagnostics' in sys.argv
neutral='--neutral' in sys.argv or offline_diagnostics
if neutral:BUILD=ROOT/'build/phase4-neutral'
if offline_diagnostics:BUILD=ROOT/'build/phase4-neutral-diagnostics'
BUILD.mkdir(exist_ok=True);(BUILD/'logs').mkdir(exist_ok=True)
load=lambda p:json.loads(p.read_text(encoding='utf-8-sig'))
sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
baseline=load(APP/'FROZEN_CORE.sha256.json')['files']
assert baseline=={p.relative_to(ROOT).as_posix():sha(p) for p in (ROOT/'projects/HistoricalTrainer').rglob('*') if p.is_file()}
saved=load(ROOT/'analysis/PHASE4_RUNTIME_RESULTS.json');assert saved['stage1']['result']=='PASS'
header=['#pragma once','#include <map>',f"inline constexpr int SavedPid={saved['target']['pid']};",f"inline constexpr historical::Address SavedCreation={saved['target']['creation_filetime']}ULL;",f"inline constexpr historical::Address SavedBase={saved['target']['module_base']}ULL;",f"inline constexpr int SavedSize={saved['target']['module_size']};",'inline const std::wstring SavedPath=LR"('+saved['target']['path']+')";','inline const char* SavedStage1Hash="'+sha(ROOT/saved['stage1']['evidence'][0])+'";','inline const std::map<int,historical::Address> SavedSources={']
for s in saved['signature_results']:
    assert s['status']=='PASS' and s['live_match_count']==1
    header.append('{'+str(s['slot'])+','+s['live_matches'][0]['site_address']+'ULL},')
header.append('};');(BUILD/'Stage23Target.generated.h').write_text('\n'.join(header)+'\n')
prior=load(OLD/'build-result.json');cl=Path(prior['compiler']);vc=cl.parents[3];kits=Path('C:/Program Files (x86)/Windows Kits/10');sdk=prior['windows_sdk']
env={k.upper():v for k,v in os.environ.items()};env['INCLUDE']=';'.join(str(x) for x in [BUILD,vc/'include',kits/'Include'/sdk/'ucrt',kits/'Include'/sdk/'shared',kits/'Include'/sdk/'um']);env['LIB']=';'.join(str(x) for x in [vc/'lib/x64',kits/'Lib'/sdk/'ucrt/x64',kits/'Lib'/sdk/'um/x64']);env['PATH']=str(cl.parent)+';'+env['PATH']
steps=[]
def run(label,command,expected=0):
    p=subprocess.run([str(x) for x in command],env=env,cwd=BUILD,capture_output=True,timeout=120)
    (BUILD/'logs'/(label+'.log')).write_bytes(p.stdout+p.stderr);steps.append(dict(step=label,exit_code=p.returncode))
    if p.returncode!=expected:raise RuntimeError((p.stdout+p.stderr).decode(errors='replace'))
    print(label+' PASS',flush=True)
obj=BUILD/'Stage23Probe.obj'
run('compile',[cl,'/nologo','/std:c++17','/O2','/DNDEBUG','/EHsc','/W4','/WX','/utf-8','/MD','/DUNICODE','/D_UNICODE','/DWIN32_LEAN_AND_MEAN','/DNOMINMAX','/D_WIN32_WINNT=0x0A00',*(['/DNEUTRAL_EXECUTION'] if neutral else []),*(['/DPROBE_OFFLINE_ONLY'] if offline_diagnostics else []),'/c',APP/'Stage23Probe.cpp','/Fo'+str(obj)])
exe=BUILD/'Stage23Probe.exe'
run('link',[cl.with_name('link.exe'),'/nologo','/SUBSYSTEM:CONSOLE','/OUT:'+str(exe),obj,ROOT/'build/phase4-stage1-psapi/Stage1Psapi.obj',OLD/'ProcessMemory.obj',OLD/'ModuleScanner.obj',OLD/'MockProcessMemory.obj',OLD/'HistoricalTrainerIntegration.lib',OLD/'HistoricalTrainer.lib','user32.lib','advapi32.lib'])
tests=[];stamp=datetime.datetime.now(datetime.timezone.utc).strftime('%Y%m%dT%H%M%S%fZ')
for mode in ['--mock','--mock-original-mismatch','--mock-protection-failure','--mock-partial-write','--mock-allocation-failure','--mock-rel32','--mock-restore-failure']+(['--mock-process-exit','--mock-runtime-mismatch','--mock-flag-nonneutral','--mock-read-failure'] if neutral else []):
    path=BUILD/(stamp+mode+'.jsonl');run(mode,[exe,mode,path],0 if mode=='--mock' else 3)
    events=[json.loads(s) for s in path.read_text().splitlines()];final=events[-1]
    assert events[0]['mock'] and final['windows_backends']==0
    installs=[e for e in events if e['event']=='install_verified'];restores=[e for e in events if e['event']=='restore_verified']
    if mode=='--mock':
        assert final['groups_passed']==12 and len(installs)==(47 if neutral else 14) and len(restores)==len(installs)
        assert len([e for e in events if e['event']=='neutral_flag'])==18
        assert all(e['match'] for e in restores)
        for p in BUILD.glob(path.name+'.group*.writes.jsonl'):
            writes=[json.loads(s) for s in p.read_text().splitlines() if s]
            assert all(e['equals_expected_at_observation'] for e in writes if e['event']=='write_result')
    else:
        assert final['groups_passed']==(1 if mode=='--mock-flag-nonneutral' else 0)
        assert not any(e.get('slot') in range(1,9) for e in installs)
    if mode=='--mock-read-failure':
        failure=next(e for e in events if e['event']=='read_failure')
        assert failure['requested']==2 and failure['transferred']==0 and failure['error']==5 and not failure['api_success']
        assert any(e['event']=='failure_process_state' and e['mock'] and e['alive'] for e in events)
        assert any(e['event']=='cleanup_exception' and e['reason'] for e in events)
    tests.append(dict(mode=mode,passed=True,log=path.name))
run('phase3-core-integration',[ROOT/'build/phase5/HistoricalTrainerMockTests.exe',BUILD/(stamp+'-phase3.json')])
integration=load(BUILD/(stamp+'-phase3.json'))
assert baseline=={p.relative_to(ROOT).as_posix():sha(p) for p in (ROOT/'projects/HistoricalTrainer').rglob('*') if p.is_file()}
data=dict(result='PASS',mode='offline-diagnostics' if offline_diagnostics else 'neutral-running' if neutral else 'paused-mechanics',live_mode_disabled=offline_diagnostics,compiler=str(cl),configuration='Release x64 /O2 /MD /W4 /WX C++17',steps=steps,mock_scenarios=tests,integration_test_report=integration,probe_sha256=sha(exe),historical_library_sha256=sha(OLD/'HistoricalTrainer.lib'),target_header_sha256=sha(BUILD/'Stage23Target.generated.h'),core_unchanged=True,live_executed=False)
(BUILD/'build-result.json').write_text(json.dumps(data,indent=2)+'\n')
print(f'Build and {len(tests)} mock scenarios PASS. No live execution. Core unchanged.')
