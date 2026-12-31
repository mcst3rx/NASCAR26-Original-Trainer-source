"""Validate/package the final application. No live process access or URL opening."""
from pathlib import Path
import json,hashlib,subprocess,re,sys,shutil,datetime
APP=Path(__file__).resolve().parent;ROOT=APP.parents[1];B=ROOT/'build/final-release-x64';A=ROOT/'analysis';D=ROOT/'Final_Release'
load=lambda p:json.loads(p.read_text(encoding='utf-8-sig'))
sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
build=load(B/'build-result.json');assert build['result']=='PASS'
steps=[]
def run(name,command,expected=0):
    p=subprocess.run([str(x) for x in command],cwd=ROOT,capture_output=True,timeout=120)
    (B/'logs'/(name+'.log')).write_bytes(p.stdout+p.stderr)
    assert p.returncode==expected,(name,(p.stdout+p.stderr).decode(errors='replace'))
    steps.append(dict(name=name,result='PASS',exit_code=p.returncode));print(name+' PASS',flush=True)
# Existing static evidence regressions: read original bytes only; no recovery
# restart, recompilation of historical variants, or payload execution.
run('verify-option-documentation',[sys.executable,'-B',ROOT/'tools/verify_options.py'])
run('validate-frozen-source-evidence',[sys.executable,'-B',ROOT/'tools/validate_historical_source.py'])
run('evidence-preservation-regressions',[sys.executable,'-B',ROOT/'tools/test_phase4_evidence_guard.py'])
# Existing corrected Stage 1 observer in mock modes only.
stage1=[]
for mode,wanted in [('--mock','PASS'),('--mock-ambiguous','AMBIGUOUS'),('--mock-missing','MISSING'),('--mock-mismatch','MISMATCHED')]:
    path=B/('stage1-'+mode[2:]+'.jsonl')
    run('stage1-'+mode[2:],[ROOT/'build/phase4-stage1-psapi/Stage1Probe.exe',mode,path],0 if wanted=='PASS' else 3)
    records=[json.loads(x) for x in path.read_text().splitlines()];signatures=[r for r in records if r['event']=='signature']
    assert records[0]['mock'] and records[-1]['windows_backend_instances']==0
    assert len(signatures)==14 and next(s for s in signatures if s['slot']==0)['classification']==wanted
    assert all(records[-1][k]==0 for k in ['writes','allocations','protection_changes','privilege_changes'])
    stage1.append(dict(mode=mode,passed=True))
core=load(APP/'FROZEN_CORE.sha256.json')['files']
assert core=={p.relative_to(ROOT).as_posix():sha(p) for p in (ROOT/'projects/HistoricalTrainer').rglob('*') if p.is_file()}
for p,h in load(A/'PHASE3_PRESERVATION.json')['original_inputs_sha256'].items():assert sha(Path(p))==h
preserved=A/'PHASE4_NEUTRAL_FAILURE_16004_PRESERVED'
for p,h in load(preserved/'SHA256.json').items():assert sha(preserved/p)==h
tests=load(B/'mock-tests.json');ui=load(B/'ui-smoke.json');links=load(B/'link-tests.json')
assert tests['passed']==67 and tests['failed']==0
assert ui['passed'] and ui['captions']==18 and ui['hotkeys_mock_registered']==18 and ui['numeric_editors']==6 and ui['button_actions_routed']==18 and ui['windows_backend_instances']==0
assert all(ui['phase5_ui_checks'].values()) and ui['clean_mock_shutdown']
assert links['passed']==7 and links['failed']==0 and not links['browser_opened']
assert '21 audit tests passed' in (B/'logs/audit-tests.log').read_text()
assert load(A/'PHASE4_EVIDENCE_GUARD_TESTS.json')['passed']==4
phase2=load(A/'PHASE2_STATIC_VALIDATION.json');assert phase2['feature_hooks']==11 and phase2['feature_restore_sites']==11 and phase2['shared_restore_sites']==3
for p in (B/'logs').glob('*.log'):
    assert not re.search(r'\b(?:warning|error) (?:C|LNK)\d+',p.read_text(errors='replace')),p
terms=['patreon','oauth','membership','subscription','fearlessrevolution','fearless revolution','37516']
urls=['https://www.youtube.com/@mcst3rx','https://ko-fi.com/mcst3rx','https://discord.gg/TyVaFfSsnT']
def matches(p):
    raw=p.read_bytes();narrow=raw.lower();wide=raw.decode('utf-16-le','ignore').lower();odd=raw[1:].decode('utf-16-le','ignore').lower()
    return [t for t in terms if t.encode() in narrow or t in wide or t in odd]
units=['main.cpp','ui/MainWindow.cpp','ui/MainWindow.h','AppController.cpp','AppController.h','Scheduler.cpp','Scheduler.h','NumericInputAdapter.cpp','NumericInputAdapter.h','ErrorHandling.cpp','ErrorHandling.h','HotkeyManager.cpp','HotkeyManager.h','ProcessMemory.cpp','ProcessMemory.h','ModuleScanner.cpp','ModuleScanner.h','RuntimeAudit.cpp','RuntimeAudit.h','ExternalLinks.h','tests/MockProcessMemory.cpp','tests/MockProcessMemory.h']
active_matches=[dict(path=p,terms=matches(APP/p)) for p in units if matches(APP/p)]
assert not active_matches,active_matches
artifacts=[p for p in B.iterdir() if p.suffix.lower() in ['.exe','.lib','.obj']]
artifact_matches=[dict(path=p.name,terms=matches(p)) for p in artifacts if matches(p)]
assert not artifact_matches,artifact_matches
all_project_matches=[]
for p in APP.rglob('*'):
    if not p.is_file() or '__pycache__' in p.parts:continue
    found=matches(p)
    if found:
        allowed=p.suffix=='.md' or p.name in ['audit_phase5.py','finalize_release.py']
        assert allowed,('Unclassified project reference',p,found)
        all_project_matches.append(dict(path=p.relative_to(ROOT).as_posix(),terms=found,classification='AUDIT_OR_REMOVAL_DOCUMENTATION'))
exe=B/'HistoricalTrainerApp.exe';raw=exe.read_bytes();assert all(u.encode('utf-16-le') in raw for u in urls)
imports=(B/'logs/inspect-app-imports.log').read_text();dlls=re.findall(r'^    (\S+\.dll)\s*$',imports,re.M|re.I)
assert not any(re.search(r'winhttp|wininet|urlmon|ws2_32|mswsock|curl|libssl|webview',x,re.I) for x in dlls)
assert 'ShellExecuteW' in imports
for api in ['DebugActiveProcess','WaitForDebugEvent','SuspendThread','GetThreadContext']:
    assert api not in imports,('Diagnostic API unexpectedly linked into final app',api)
D.mkdir(exist_ok=True);(D/'lib').mkdir(exist_ok=True)
shutil.copyfile(exe,D/exe.name)
for name in ['HistoricalTrainer.lib','HistoricalTrainerIntegration.lib']:shutil.copyfile(B/name,D/'lib'/name)
assert sha(D/exe.name)==sha(exe)
status=dict(timestamp_utc=datetime.datetime.now(datetime.timezone.utc).isoformat(),result='PASS_FINALIZATION',configuration=build['configuration'],compiler=build['compiler'],windows_sdk=build['windows_sdk'],final_executable=dict(path=str(D/exe.name),sha256=sha(exe)),build='PASS',warnings=0,errors=0,tests=dict(passed=104,failed=0,core_integration=67,mock_ui=1,memory_audit=21,external_links=7,stage1_readonly_mock=4,evidence_guard=4),static_audits=dict(option_documentation='PASS',historical_evidence='PASS',final_source_artifact_imports='PASS'),frozen_core_unchanged=True,frozen_core_files=22,original_inputs_unchanged=True,preserved_runtime_evidence_unchanged=True,preserved=dict(controls=18,hotkeys=18,editors=6,option_paths=18,feature_hooks=11,feature_restores=11,shared_restores=3),active_auth_references=0,active_old_site_references=0,project_audit_documentation_matches=all_project_matches,generated_artifact_matches=[],official_links=urls,network=dict(required_application_networking=0,external_link_opening_only='SHELL32.dll!ShellExecuteW',unused_auth_dependencies=0,direct_imports=dlls),startup=dict(final_mock='PASS',prior_phase5_manual='PASS on its recorded build',final_normal_session='NOT RUN; no new manual validation required for finalization'),game_process_accessed=False,live_diagnostic_retry_performed=False,game_runtime_caveats=['User reports original historical trainer works in-game; this is not independent verification of the reconstructed application.', 'Earlier neutral diagnostic pass on PID 16004 crashed during the Work Points group. Exact cause unresolved; failed-group restoration could not be verified after exit.', 'That failure belongs to a separate diagnostic harness, not a normal final-application session. No change fixes or disproves it.', '0/18 reconstructed option behaviors verified end-to-end. Numeric/CLR, scheduling and safety integration differences remain documented.', 'User explicitly cancelled further runtime diagnosis/testing and accepted this known caveat for finalization.'],steps=steps,libraries={p.name:dict(path=str(p),sha256=sha(p)) for p in (D/'lib').glob('*.lib')},scope='Final runnable application build, full application mock/static/integration regression suite and packaging. Earlier diagnostic-only CPU/probe investigations were not resumed.')
(A/'FINAL_RELEASE_REPORT.json').write_text(json.dumps(status,indent=2)+'\n')
lines=['# Final Release x64 report','', '**Build: PASS. Tests: 104 passed / 0 failed. Static audits: PASS.**','',f"Executable: `{D/exe.name}`",'',f"SHA-256: `{sha(exe)}`",'',f"Compiler: `{build['compiler']}`. Configuration: {build['configuration']}. Windows SDK: {build['windows_sdk']}. Warnings: 0; errors: 0.",'', '| Requirement | Result |','|---|---|','| Frozen historical core unchanged | YES — all 22 file hashes match |','| Controls | 18/18 preserved |','| Default hotkeys | 18/18 wired; mocked registration/routing passed |','| Numeric editors | 6/6 preserved |','| Historical option paths | 18/18 preserved |','| Feature hooks / restore paths | 11/11 preserved |','| Shared restore sites | 3/3 preserved |','| Patreon/authentication in runnable app | ABSENT |','| Fearless Revolution references in runnable app | ABSENT |','| YouTube, Ko-fi, Discord links | PRESENT; exact URLs and mocked launch routing verified |','', '## Official links','']+[f'- {u}' for u in urls]+['','No startup authentication or application networking is required. External links open through Windows only when clicked. Direct networking libraries were not imported. Remaining old-service/site terms are audit/removal documentation or retained historical evidence; none were found in linked application sources or generated code artifacts.','', '## Tests','', '| Suite | Passed | Failed |','|---|---:|---:|','| Core / integration | 67 | 0 |','| Mock UI (all controls/editors/routes/links) | 1 | 0 |','| Runtime memory audit mocks | 21 | 0 |','| External link mocks | 7 | 0 |','| Read-only Stage 1 mocks | 4 | 0 |','| Evidence preservation regressions | 4 | 0 |','| Total | 104 | 0 |','', 'Static option-documentation and frozen-source evidence comparisons passed: 18 options, 12 exact templates (11 feature plus capture), 14 restore sites. Final source, executable/library/object string scans and imports audit passed. No game access, original trainer execution, URL launch or further runtime diagnosis occurred during finalization.','', '## Historical behavior preserved','', 'REP cross-slot initialization; Laps +0x2B initializer versus +0x2C consumption; Decrease Lap Time command 2, nominal 500 ms delay, command 2 again; Easy AI RCX/RBX behavior; initialization and restoration order. No compatibility repair to cheat behavior was introduced.','', '## Known runtime caveats','']+['- '+x for x in status['game_runtime_caveats']]+['', 'The final executable starts disconnected. Final mock UI startup passed. The earlier Phase 5 build has user-reported normal startup PASS; this rebuild was not given a separate normal-game session and does not gain runtime verification by building successfully.','', 'The unresolved diagnostic issue does not block this requested final build. The diagnostic capture retry was cancelled before any live debug attachment or hook installation.','', '## Rebuild','', 'From Recovered_Source:','', '```powershell','python projects/HistoricalTrainerApp/build_final_release.py --test --ui-smoke','python projects/HistoricalTrainerApp/finalize_release.py','```','', 'Compilation and test outputs: `build/final-release-x64`. Deliverable: `Final_Release/HistoricalTrainerApp.exe`. Frozen and integration static libraries: `Final_Release/lib`. No diagnostic probe or original historical executable is included in this release folder.','']
(A/'FINAL_RELEASE_REPORT.md').write_text('\n'.join(lines));(D/'FINAL_REPORT.md').write_text('\n'.join(lines))
(D/'README.md').write_text('# HistoricalTrainerApp — Release x64\n\nRun `HistoricalTrainerApp.exe` on Windows x64. It opens disconnected and requires no account or authentication service. This build uses the Microsoft Visual C++ x64 runtime (/MD).\n\nAll 18 options, 18 default hotkeys and six numeric editors are preserved. External community/support links open only when clicked.\n\nSee `FINAL_REPORT.md` for build/test results and known runtime caveats, including the unresolved Work Points crash in an earlier separate diagnostic harness. Build/mock success is not full in-game verification.\n')
(D/'SHA256SUMS.txt').write_text(''.join(f'{sha(p)}  {p.relative_to(D).as_posix()}\n' for p in sorted(D.rglob('*')) if p.is_file() and p.name!='SHA256SUMS.txt'))
print('Final Release packaged: 104 tests PASS; static/import/string audit PASS; frozen core unchanged.')
