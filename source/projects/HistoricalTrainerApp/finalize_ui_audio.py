"""Finalize the presentation release using the existing complete release audits.
No game access, normal application startup, browser opening or audio playback.
"""
from pathlib import Path
import json,hashlib,re,shutil,datetime
APP=Path(__file__).resolve().parent;ROOT=APP.parents[1]
B=ROOT/'build/ui-audio';A=ROOT/'analysis';D=ROOT/'UI_Audio_Release'
load=lambda p:json.loads(p.read_text(encoding='utf-8-sig'))
sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
baseline=load(A/'UI_AUDIO_BASELINE/manifest.json')
allowed={'projects/HistoricalTrainerApp/'+p for p in ['ui/MainWindow.cpp','ui/MainWindow.h','main.cpp','CMakeLists.txt']}
changed=[]
for p,h in baseline['files'].items():
    if sha(ROOT/p)!=h:
        assert p in allowed,('Nonpresentation baseline changed',p)
        changed.append(p)
assert sha(ROOT/'Final_Release/HistoricalTrainerApp.exe')==baseline['application_sha256']
# Keep original audit scripts intact. Redirect the complete final-release audit
# to this new build and extend its active-source/artifact inventory.
recipe=APP/'finalize_release.py'
s=recipe.read_text().split('D.mkdir(exist_ok=True);')[0]
s=s.replace("build/final-release-x64", "build/ui-audio")
s=s.replace("'tests/MockProcessMemory.h']", "'tests/MockProcessMemory.h','ui/SoundFeedback.h','ui/SoundFeedback.cpp','ui/Theme.h']")
s=s.replace("['audit_phase5.py','finalize_release.py']", "['audit_phase5.py','finalize_release.py','finalize_ui_audio.py']")
context={'__file__':str(recipe),'__name__':'__main__'}
exec(compile(s,str(recipe),'exec'),context)
# The prior tests and preservation/import/string checks above remain mandatory.
sound=load(B/'sound-tests.json');ui=load(B/'ui-smoke.json');build=load(B/'build-result.json')
assert sound['passed']==26 and sound['failed']==0 and not sound['audio_played']
assert ui['ui_audio_checks']==dict(actual_click_hotkey_parity=18,default_mute=True,remute=True,dpi_layouts=3,offscreen_previews=True)
imports=(B/'logs/inspect-sound-test-imports.log').read_text()
assert not any(x in imports for x in ['PlaySound','WriteProcessMemory','ReadProcessMemory','OpenProcess','VirtualAllocEx','RegisterHotKey'])
imports=(B/'logs/inspect-app-imports.log').read_text()
assert 'PlaySoundW' in imports and 'MessageBeep' not in imports
sound_source=(APP/'ui/SoundFeedback.cpp').read_text()
assert 'SND_MEMORY|SND_ASYNC|SND_NODEFAULT' in sound_source and '1040.0' in sound_source and '620.0' in sound_source
assert 'count=2160' in sound_source and 'rate=24000' in sound_source
# Compare existing route and hotkey focus implementation exactly (apart from
# the unrelated paint/layout/procedure additions).
before=(A/'UI_AUDIO_BASELINE/projects/HistoricalTrainerApp/ui/MainWindow.cpp').read_text()
after=(APP/'ui/MainWindow.cpp').read_text()
def function(s,name,next_name):return s.split(name,1)[1].split(next_name,1)[0]
assert function(before,'void MainWindow::command(', 'LRESULT CALLBACK')==function(after,'void MainWindow::command(', 'LRESULT CALLBACK')
for line in ['case WM_COMMAND:self->command(wparam);return 0;', 'case WM_HOTKEY:if(self->controller){self->controller->hotkeyMessage(static_cast<std::int64_t>(wparam));self->refresh();}return 0;']:
    assert line in before and line in after
assert 'if(smoke){bool passed=window.mockSmokeTest(output)' in (APP/'main.cpp').read_text()
files=[p.relative_to(ROOT).as_posix() for p in APP.rglob('*') if p.is_file() and '__pycache__' not in p.parts and baseline['files'].get(p.relative_to(ROOT).as_posix())!=sha(p)]
D.mkdir(exist_ok=True);(D/'lib').mkdir(exist_ok=True)
shutil.copyfile(B/'HistoricalTrainerApp.exe',D/'HistoricalTrainerApp.exe')
for name in ['HistoricalTrainer.lib','HistoricalTrainerIntegration.lib']:shutil.copyfile(B/name,D/'lib'/name)
status=dict(timestamp_utc=datetime.datetime.now(datetime.timezone.utc).isoformat(),build='PASS',configuration=build['configuration'],compiler=build['compiler'],windows_sdk=build['windows_sdk'],warnings=0,errors=0,executable=str(D/'HistoricalTrainerApp.exe'),sha256=sha(D/'HistoricalTrainerApp.exe'),tests=dict(passed=130,failed=0,baseline=104,sound_and_route_additions=26),static_audits=dict(existing_option_documentation='PASS',existing_source_evidence='PASS',existing_source_artifact_import_audits='PASS',presentation_preservation='PASS',mock_isolation='PASS'),core_unchanged=True,nonpresentation_baseline_unchanged=True,prior_executable_unchanged=True,preserved=dict(controls=18,hotkeys=18,editors=6,routes=18,feature_hooks=11,feature_restores=11,shared_restores=3),auth_absent=True,old_site_references_absent=True,official_links=context['urls'],files_changed=sorted(files),ui_checks=ui['ui_audio_checks'],game_process_accessed=False,audio_played=False,baseline_runtime_status='User reports current pre-redesign application fully working in-game, including private-lobby task',redesign_runtime_status='Not tested in-game; mocked Win32 UI and rendered previews only',network='External link opening only; no application networking added',presentation_dependencies=['winmm: asynchronous Windows audio','uxtheme: checkbox theme rendering','dwmapi: dark title-bar hint'],limitations=['Native sound audibility/pitch preference requires manual listening; mock tests do not play sound.','Rapid successful actions may interrupt the preceding 90 ms tone; no sound queue or feature delay is introduced.','Pulse actions keep the existing successful-action cue; completion does not invent a disable cue or change historical repeated commands.','Classic Win32 checkbox borders and edit/scrollbar chrome may follow Windows system styling.','No in-game testing of the redesigned executable was performed.'],evidence=context['steps'])
(A/'UI_AUDIO_REPORT.json').write_text(json.dumps(status,indent=2)+'\n',encoding='utf-8')
lines=['# UI and sound release','', '**Release x64: PASS. Automated tests: 130 passed / 0 failed. Static audits: PASS.**','',f"Executable: `{status['executable']}`",'',f"SHA-256: `{status['sha256']}`",'',f"Compiler: `{status['compiler']}`. SDK: {status['windows_sdk']}. {status['configuration']}. Zero warnings/errors.",'','## Preservation','', 'Frozen core: unchanged (22 file hashes). Every pre-existing nonpresentation project file remains identical to the known-good snapshot. The old Final_Release executable is retained unchanged. Command routing, hotkey handling/focus behavior, numeric conversion, attachment, memory operations, scheduling, private-lobby behavior and historical quirks are unchanged.','', '18/18 controls, 18/18 hotkeys, 6/6 editors, 18/18 routes, 11/11 hooks and feature restores, 3/3 shared restores preserved.','', 'No active authentication or old community-site references. YouTube, Ko-fi and Discord URLs remain exact; no network access added.','', '## Validation','', '| Suite | Passed | Failed |','|---|---:|---:|','| Existing core/integration | 67 | 0 |','| Win32 mock UI (expanded) | 1 | 0 |','| Runtime audit mocks | 21 | 0 |','| External link mocks | 7 | 0 |','| Existing Stage 1 mock cases | 4 | 0 |','| Evidence guards | 4 | 0 |','| New sound/route tests | 26 | 0 |','| Total | 130 | 0 |','', 'The expanded Win32 mock test sends actual WM_COMMAND and WM_HOTKEY messages for all 18 options, checks resulting state/command parity, mute/unmute, six editor values, and layout bounds at 96/144/192 DPI. Offscreen previews render this application’s own offscreen mock controls; no desktop or game was captured.','', 'Existing static option/evidence audits and source/artifact/import scans passed. New preservation audit checks the command/focus handlers against the snapshot and requires all nonpresentation files to remain identical. This phase redirects the existing final-release audit to the new output folder without editing old audit scripts or their evidence.','', 'New audio tests cover all option write sequences, repeated pulse commands, mute/remute, failed enable/disable, invalid live editor updates, no-op/disconnected actions, audio failures/exceptions, and restoration independent of audio.','', '## Exact files changed','']+['- `'+f+'`' for f in sorted(files)]+['','See `projects/HistoricalTrainerApp/docs/UI_AUDIO.md` for function-level changes, sound semantics, build commands and manual checks.','', '## Baseline and limitations','', 'The user’s successful in-game test of the pre-redesign application is accepted as the current functional baseline. Earlier separate diagnostic-harness history is retained as provenance and was not investigated in this phase. The new UI/audio build has not been tested in-game.','']+['- '+x for x in status['limitations']]+['']
(A/'UI_AUDIO_REPORT.md').write_text('\n'.join(lines),encoding='utf-8');(D/'REPORT.md').write_text('\n'.join(lines),encoding='utf-8')
(D/'README.md').write_text('# HistoricalTrainerApp — UI/audio release\n\nRun `HistoricalTrainerApp.exe` on Windows x64 with the Microsoft Visual C++ x64 runtime. It starts disconnected. Mute remains checked by default; uncheck it to hear feature feedback.\n\nUse existing feature buttons or their unchanged displayed hotkeys. ON/OFF describes toggles; SENT/READY describes momentary commands. Numeric fields keep their existing live-update behavior. No new account, network service, branding or icon is introduced.\n\nSee REPORT.md for validation and limitations. The user-verified pre-redesign executable remains in ../Final_Release for rollback.\n',encoding='utf-8')
(D/'SHA256SUMS.txt').write_text(''.join(f'{sha(p)}  {p.relative_to(D).as_posix()}\n' for p in sorted(D.rglob('*')) if p.is_file() and p.name!='SHA256SUMS.txt'),encoding='utf-8')
print('UI/audio release packaged: 130 passed / 0 failed; static audits PASS; nonpresentation baseline unchanged.')
