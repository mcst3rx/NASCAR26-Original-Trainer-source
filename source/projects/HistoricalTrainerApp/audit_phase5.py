"""Offline source/artifact/import audit. Does not start the app or open URLs."""
from pathlib import Path
import hashlib,json,re,subprocess
APP=Path(__file__).resolve().parent;ROOT=APP.parents[1];BUILD=ROOT/'build/phase5'
sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
load=lambda p:json.loads(p.read_text(encoding='utf-8-sig'))
TERMS=['patreon','oauth','membership','subscription','fearlessrevolution','fearless revolution','37516']
URLS=['https://www.youtube.com/@mcst3rx','https://ko-fi.com/mcst3rx','https://discord.gg/TyVaFfSsnT']

def matches(path):
    raw=path.read_bytes();lower=raw.lower();wide=raw.decode('utf-16-le','ignore').lower()
    # UTF-16 may start at either byte parity in COFF/archive members.
    odd=raw[1:].decode('utf-16-le','ignore').lower()
    return [t for t in TERMS if t.encode() in lower or t in wide or t in odd]

baseline=load(APP/'FROZEN_CORE.sha256.json')['files']
assert baseline=={p.relative_to(ROOT).as_posix():sha(p) for p in (ROOT/'projects/HistoricalTrainer').rglob('*') if p.is_file()}
before=load(ROOT/'analysis/PHASE5_BEFORE.json')
assert all(sha(ROOT/p)==h for p,h in before['prior_executables'].items())
phase3=load(ROOT/'analysis/PHASE3_PRESERVATION.json')
assert all(sha(Path(p))==h for p,h in phase3['original_inputs_sha256'].items())
protected_modules=['AppController.h','AppController.cpp','ProcessMemory.h','ProcessMemory.cpp','ModuleScanner.h','ModuleScanner.cpp','Scheduler.h','Scheduler.cpp','NumericInputAdapter.h','NumericInputAdapter.cpp','HotkeyManager.h','HotkeyManager.cpp','ErrorHandling.h','ErrorHandling.cpp','RuntimeAudit.h','RuntimeAudit.cpp','main.cpp']
assert all(sha(APP/p)==before['application_files']['projects/HistoricalTrainerApp/'+p] for p in protected_modules)
source_matches=[]
for p in APP.rglob('*'):
    if not p.is_file() or '__pycache__' in p.parts:continue
    found=matches(p)
    if found:
        allowed=p.name in ['audit_phase5.py','PHASE5_CLEANUP.md']
        source_matches.append(dict(path=p.relative_to(ROOT).as_posix(),terms=found,classification='AUDIT_CHANGE_LOG' if allowed else 'ACTIVE_UNEXPECTED'))
assert not any(m['classification']=='ACTIVE_UNEXPECTED' for m in source_matches),source_matches
artifact_matches=[];artifacts=[p for p in BUILD.rglob('*') if p.is_file()]
for p in artifacts:
    found=matches(p)
    if found:artifact_matches.append(dict(path=p.relative_to(ROOT).as_posix(),terms=found))
assert not artifact_matches,artifact_matches
exe=BUILD/'HistoricalTrainerApp.exe';raw=exe.read_bytes()
assert all(u.encode('utf-16-le') in raw for u in URLS)
imports=(BUILD/'logs/inspect-app-imports.log').read_text()
dlls=re.findall(r'^    (\S+\.dll)\s*$',imports,re.M|re.I)
network_modules=[d for d in dlls if re.search(r'winhttp|wininet|urlmon|ws2_32|mswsock|curl|libssl|webview',d,re.I)]
assert not network_modules,network_modules
assert 'ShellExecuteW' in imports and 'CommandLineToArgvW' in imports
mockimports=(BUILD/'logs/inspect-link-test-imports.log').read_text()
assert 'ShellExecute' not in mockimports and not re.search(r'winhttp|wininet|ws2_32',mockimports,re.I)
build=load(BUILD/'build-result.json');tests=load(BUILD/'mock-tests.json');ui=load(BUILD/'ui-smoke.json');links=load(BUILD/'link-tests.json')
assert tests['passed']==67 and tests['failed']==0 and ui['passed'] and all(ui['phase5_ui_checks'].values())
assert ui['captions']==18 and ui['hotkeys_mock_registered']==18 and ui['numeric_editors']==6 and ui['button_actions_routed']==18 and ui['windows_backend_instances']==0
assert links['passed']==7 and links['failed']==0
assert '21 audit tests passed' in (BUILD/'logs/audit-tests.log').read_text()
assert not any(re.search(r'\b(?:warning|error) (?:C|LNK)\d+',p.read_text(errors='replace')) for p in (BUILD/'logs').glob('*.log'))
changed=[p.relative_to(ROOT).as_posix() for p in APP.rglob('*') if p.is_file() and '__pycache__' not in p.parts and before['application_files'].get(p.relative_to(ROOT).as_posix())!=sha(p)]
# Inventory retained provenance by file path only; never rewrite evidence or
# echo possible historical credential/token values into a new report.
pattern='|'.join(TERMS)
scan=subprocess.run(['rg','-l','-i',pattern,str(ROOT),'--glob','!build/**','--glob','!__pycache__/**','--glob','!*.zip','--glob','!*.sha256'],capture_output=True,text=True)
assert scan.returncode in (0,1)
provenance=[]
for filename in scan.stdout.splitlines():
    p=Path(filename);rel=p.relative_to(ROOT).as_posix()
    if rel.startswith('build/') or '__pycache__' in p.parts:continue
    classification='AUDIT_CHANGE_LOG' if p.is_relative_to(APP) else 'HISTORICAL_EVIDENCE_ONLY'
    if rel=='tools/finish_reports.py':classification='UNRELATED_DICTIONARY_MEMBERSHIP_TERM'
    provenance.append(dict(path=rel,classification=classification))
data=dict(result='PASS',scope='HistoricalTrainerApp runnable target; preserved recovery/evidence projects excluded from active distribution',
    frozen_core_unchanged=True,frozen_core_files=22,protected_integration_modules_unchanged=protected_modules,
    original_inputs_unchanged=True,prior_phase_executables_unchanged=True,files_changed=sorted(changed),
    active_auth_components_before=0,active_auth_components_after=0,active_old_site_references=0,
    components_removed=[],reason_no_auth_deletions='Runnable application already had no service authentication or old-site integration.',
    official_links=URLS,source_matches=source_matches,generated_artifact_matches=artifact_matches,generated_artifacts_scanned=len(artifacts),
    preserved_provenance_matches=provenance,network=dict(REQUIRED_APPLICATION_NETWORKING=0,EXTERNAL_LINK_OPENING_ONLY=['SHELL32.dll!ShellExecuteW'],UNUSED_DEPENDENCY=[],HISTORICAL_EVIDENCE_ONLY='Original/distribution/auth recovery and inert preview projects are not linked or copied into the runnable target.',direct_imports=dlls),
    build=dict(result=build['result'],compiler=build['compiler'],configuration=build['configuration'],warnings=0,errors=0,
               outputs={p.name:dict(path=str(p),sha256=sha(p)) for p in BUILD.glob('*') if p.suffix in ['.exe','.lib']}),
    tests=dict(passed=96,failed=0,phase3_core_mock=67,ui_mock=1,audit_mock=21,link_mock=7),
    preserved=dict(controls=18,hotkeys=18,editors=6,option_paths=18,feature_hooks=11,feature_restores=11,shared_restores=3),
    standalone_startup=dict(source_and_mock='PASS; no authentication path',normal_desktop='MANUAL USER VALIDATION REQUIRED'),
    browser_opened=False,game_attached=False,game_runtime='NOT TESTED DURING PHASE 5')
manual_path=ROOT/'analysis/PHASE5_MANUAL_VALIDATION.json'
if manual_path.exists():
    manual=load(manual_path)
    assert manual['application_sha256']==sha(exe),'Manual startup result belongs to a different build'
    data['standalone_startup']['normal_desktop']=manual['result']
    data['standalone_startup']['manual_evidence']=manual
    data['browser_opened_by_automated_tests']=data.pop('browser_opened')
(ROOT/'analysis/PHASE5_AUDIT.json').write_text(json.dumps(data,indent=2)+'\n',encoding='utf-8')
manifest=ROOT/'ARTIFACTS.sha256'
paths=sorted(p for p in ROOT.rglob('*') if p.is_file() and p!=manifest and not {'build','node_modules','__pycache__'}&set(p.relative_to(ROOT).parts))
manifest.write_text(''.join(f'{sha(p)}  {p.relative_to(ROOT).as_posix()}\n' for p in paths),encoding='utf-8')
print(json.dumps({k:data[k] for k in ['result','tests','active_auth_components_after','active_old_site_references','generated_artifact_matches','generated_artifacts_scanned']}))
