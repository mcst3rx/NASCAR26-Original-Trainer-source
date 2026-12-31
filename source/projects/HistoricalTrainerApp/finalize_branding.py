"""Complete branding release checks. Mock/static only; no live process access."""
from pathlib import Path
import json,hashlib,sys,re,shutil,datetime
APP=Path(__file__).resolve().parent;ROOT=APP.parents[1];A=ROOT/'analysis';B=ROOT/'build/branding';D=ROOT/'MCST3RX_Race_Control_Release'
load=lambda p:json.loads(p.read_text(encoding='utf-8-sig'))
sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
baseline=load(A/'BRANDING_BASELINE/manifest.json')
allowed={'projects/HistoricalTrainerApp/'+p for p in ['ui/MainWindow.cpp','ui/MainWindow.h','ExternalLinks.h','CMakeLists.txt','build_ui_audio.py','tests/ExternalLinksTests.cpp']}
changed=[]
for p,h in baseline['files'].items():
    if sha(ROOT/p)!=h:
        assert p in allowed,('Protected baseline changed',p)
        changed.append(p)
assert sha(Path(baseline['executable']))==baseline['executable_sha256']
recipe=APP/'finalize_release.py'
s=recipe.read_text(encoding='utf-8-sig').split('D.mkdir(exist_ok=True);')[0]
s=s.replace('build/final-release-x64','build/branding').replace("BUILD_PLACEHOLDER","unused")
s=s.replace("B/'HistoricalTrainerApp.exe'", "B/'MCST3RX-Race-Control.exe'")
s=s.replace("links['passed']==7", "links['passed']==8")
s=s.replace("'tests/MockProcessMemory.h']", "'tests/MockProcessMemory.h','ui/SoundFeedback.h','ui/SoundFeedback.cpp','ui/Theme.h','ui/CommunityIcons.h','ui/branding/CommunityPixels.h']")
s=s.replace("['audit_phase5.py','finalize_release.py']", "['audit_phase5.py','finalize_release.py','finalize_ui_audio.py','finalize_branding.py']")
context={'__file__':str(recipe),'__name__':'__main__'}
exec(compile(s,str(recipe),'exec'),context)
ui=load(B/'ui-smoke.json');sound=load(B/'sound-tests.json');links=load(B/'link-tests.json');build=load(B/'build-result.json')
assert ui['passed'] and all(ui['branding_checks'].values()) and ui['ui_audio_checks']==dict(actual_click_hotkey_parity=18,default_mute=True,remute=True,dpi_layouts=3,offscreen_previews=True)
assert sound['passed']==26 and sound['failed']==0 and not sound['audio_played']
assert links['passed']==8 and links['exact_urls']==4 and not links['browser_opened']
before=(A/'BRANDING_BASELINE/projects/HistoricalTrainerApp/ui/MainWindow.cpp').read_text(encoding='utf-8-sig');after=(APP/'ui/MainWindow.cpp').read_text(encoding='utf-8-sig')
# No edits whatsoever to command dispatch, focus/hotkey handling, scheduler
# pumping, state refresh, restoration, window-close lifecycle, or sound routing.
for first,last in [('void MainWindow::command(', 'LRESULT CALLBACK'),('void MainWindow::refresh(', 'void MainWindow::command('),('LRESULT CALLBACK','bool MainWindow::saveMockPreview(')]:
    assert before.split(first,1)[1].split(last,1)[0]==after.split(first,1)[1].split(last,1)[0],first
for line in before.splitlines():
    if any(x in line for x in ['view.beep=','view.option=','sounds=','controller=','scheduler=','view.editor=','view.hotkey=']):assert line in after,line
assert 'Recovered Trainer Integration' not in after
assert after.count('L"MCST3RX Race Control"')==2
# Preserve existing destinations and link-launch code; only captions + explicit
# GitHub entry may differ in the table.
old=(A/'BRANDING_BASELINE/projects/HistoricalTrainerApp/ExternalLinks.h').read_text();new=(APP/'ExternalLinks.h').read_text()
assert old.split('class ExternalLinks')[1]==new.split('class ExternalLinks')[1]
urls=re.findall(r'L"(https://[^"\n]+)"',new)
assert urls==['https://www.youtube.com/@mcst3rx','https://ko-fi.com/mcst3rx','https://discord.gg/TyVaFfSsnT','https://github.com/mcst3rx']
assets=load(APP/'ui/branding/ASSETS.json')
for asset in assets['assets']:assert sha(ROOT/asset['source'])==asset['sha256']
# Read PE resources as data; never load the executable to inspect them.
sys.path.insert(0,str(ROOT/'tools'));from inspect_pe import PE
exe=B/'MCST3RX-Race-Control.exe';assert exe.is_file() and not (B/'HistoricalTrainerApp.exe').exists()
def resource_set(p):return {tuple(m['path']):hashlib.sha256(data).hexdigest() for m,data in PE(p.read_bytes()).resources() if m['path'][0] in (3,14,16)}
resources=resource_set(exe);assert resources==resource_set(Path(baseline['executable']))
raw=exe.read_bytes();assert all(u.encode('utf-16-le') in raw for u in urls)
for text in ['Recovered Trainer Integration','NASCAR 25 \u2014 Recovered Trainer Integration']:assert text.encode('utf-16-le') not in raw
assert 'MCST3RX Race Control'.encode('utf-16-le') in raw
imports=(B/'logs/inspect-app-imports.log').read_text();assert 'AlphaBlend' in imports and 'PlaySoundW' in imports
soundimports=(B/'logs/inspect-sound-test-imports.log').read_text();assert all(x not in soundimports for x in ['PlaySound','WriteProcessMemory','OpenProcess','VirtualAllocEx'])
assert 'OUTPUT_NAME "MCST3RX-Race-Control"' in (APP/'CMakeLists.txt').read_text()
files=[p.relative_to(ROOT).as_posix() for p in APP.rglob('*') if p.is_file() and '__pycache__' not in p.parts and baseline['files'].get(p.relative_to(ROOT).as_posix())!=sha(p)]
D.mkdir(exist_ok=True);(D/'lib').mkdir(exist_ok=True)
shutil.copyfile(exe,D/exe.name)
for name in ['HistoricalTrainer.lib','HistoricalTrainerIntegration.lib']:shutil.copyfile(B/name,D/'lib'/name)
report=dict(timestamp_utc=datetime.datetime.now(datetime.timezone.utc).isoformat(),window_title='MCST3RX Race Control',header='MCST3RX Race Control',subtitle='18 OPTIONS / NUMPAD HOTKEYS / LIVE VALUE EDITORS',executable=str(D/exe.name),sha256=sha(exe),build='PASS',configuration=build['configuration'],compiler=build['compiler'],windows_sdk=build['windows_sdk'],warnings=0,errors=0,tests=dict(passed=131,failed=0,core_integration=67,mock_ui=1,audit=21,links=8,stage1_mocks=4,evidence_guards=4,sound_routes=26),static_audits='PASS',ui_checks=ui['branding_checks'],dpi_checks=[96,144,192],preserved=dict(controls=18,hotkeys=18,editors=6,option_routes=18,feature_hooks=11,feature_restore_sites=11,shared_restore_sites=3),core_unchanged=True,audio_unchanged=True,main_exe_icon_modified=False,versioninfo_modified=False,icon_version_resource_hashes={str(k):v for k,v in resources.items()},multiplayer_prerequisites_unchanged=True,baseline_executable_unchanged=True,files_changed=sorted(files),assets=assets,links=dict(zip(['YouTube','Ko-fi','Discord','GitHub'],urls)),missing_assets=[],missing_urls=[],browser_opened=False,game_process_accessed=False,in_game_verification=False,limitations=['Community images are embedded 64x64 premultiplied DIBs drawn in 20 logical pixel boxes; supplied artwork and aspect ratios are preserved.','The existing YouTube artwork has more surrounding padding than the supplied SVG marks.','Branding was checked through real Win32 mock-window renders at 100%, 150% and 200%; no in-game validation was performed.','Main application icon and VERSIONINFO are intentionally left for the user to edit afterward.'])
(A/'BRANDING_REPORT.json').write_text(json.dumps(report,indent=2)+'\n',encoding='utf-8')
lines=['# MCST3RX Race Control branding release','', '**Release x64: PASS. Automated tests: 131 passed / 0 failed. Static audits: PASS.**','',f'Executable: `{D/exe.name}`',f'SHA-256: `{sha(exe)}`','', 'Window title and main header: **MCST3RX Race Control**. Subtitle: **18 OPTIONS / NUMPAD HOTKEYS / LIVE VALUE EDITORS**.','',f"Toolchain: `{build['compiler']}`; SDK {build['windows_sdk']}; {build['configuration']}. Zero compiler/link warnings or errors.",'','## Preservation','', 'All 22 frozen core files match the evidence manifest. All pre-existing files outside the explicit UI/link/build/link-test allowlist match the branding baseline. This includes audio, Mute, all hooks/memory operations, hotkeys, editors, lifecycle, errors and uncertain recovered multiplayer prerequisites (prerequisite13, prerequisite12, ChOfflineOnly and ChAcBoardOff). MainWindow command/hotkey handlers, lifecycle procedure, state refresh and audio callbacks are compared directly against the snapshot.','', '18/18 controls; 18/18 hotkeys; 6/6 editors; 18/18 option routes; 11/11 hooks and feature restore sites; 3/3 shared restores preserved. The existing dark groups/status/editor layout is preserved; only the footer is adjusted to four 132-logical-pixel buttons.','', 'Main EXE icon: NOT MODIFIED. VERSIONINFO: NOT MODIFIED. PE resource types 3, 14 and 16 are compared byte-for-byte with the baseline; no branding icon or version resources were added. Community images are ordinary application pixel data, not executable icon resources.','', '## Community/support','', '| Button | Supplied asset | Exact destination | Status |','|---|---|---|---|']
for caption,file,url in zip(['YouTube','Ko-fi','Discord','GitHub'],['connect-youtube.png','connect-kofi.svg','connect-discord.svg','connect-github.svg'],urls):lines.append(f'| {caption} | {file} | {url} | PASS: rendered and mocked launch |')
lines+=['','No missing asset or URL remains. No logos were downloaded or recreated. Source files in assets/branding are preserved and hashed. Sharp rasterizes supplied SVG/PNG content into transparent 64x64 contained images at build-preparation time; premultiplied BGRA is embedded for native AlphaBlend. There is no runtime image framework or network fetch. GitHub uses UI-only control ID 8001, isolated from existing IDs.','', '## Validation','', 'Complete suite: 67 core/integration + 1 expanded Win32 UI + 21 memory audit + 8 external link + 4 Stage 1 mock + 4 evidence guard + 26 sound/route tests = 131 passed / 0 failed. Existing 130-case coverage retained; GitHub adds one link test.','', 'Static option/evidence audits and source/artifact/import scans use the existing release audit with the current build path and explicit four-link inventory. Additional audits enforce the known-good baseline, exact branding/URLs and unchanged icon/version resources. Legacy evidence and audit scripts remain intact.','', 'The mock UI checks the exact window/header/subtitle, four labels and successful icon drawing, all existing action/sound checks, and non-overlapping footer/layout at 96/144/192 DPI. Previews are rendered from the app’s own offscreen mock window. No desktop automation, game access, native sound playback or browser opening occurs.','', '## Exact files changed','']+['- `'+f+'`' for f in sorted(files)]+['','Generated build outputs: build/branding. Deliverable: MCST3RX_Race_Control_Release. Preservation snapshot: analysis/BRANDING_BASELINE. See projects/HistoricalTrainerApp/docs/BRANDING.md for function-level changes and build instructions.','', '## Limitations','']+['- '+x for x in report['limitations']]+['']
(A/'BRANDING_REPORT.md').write_text('\n'.join(lines),encoding='utf-8');(D/'REPORT.md').write_text('\n'.join(lines),encoding='utf-8')
(D/'README.md').write_text('# MCST3RX Race Control\n\nLaunch MCST3RX-Race-Control.exe on Windows x64 with the Microsoft Visual C++ x64 runtime installed. The app starts disconnected; existing controls, hotkeys, numeric editors, Mute and sound feedback are unchanged. Four community/support buttons open only their displayed platform destinations when clicked.\n\nSee REPORT.md for test results and limitations. The previous user-verified UI/audio executable remains in ../UI_Audio_Release unchanged. Main EXE icon and VERSIONINFO are intentionally reserved for your later Resource Hacker edits.\n',encoding='utf-8')
(D/'SHA256SUMS.txt').write_text(''.join(f'{sha(p)}  {p.relative_to(D).as_posix()}\n' for p in sorted(D.rglob('*')) if p.is_file() and p.name!='SHA256SUMS.txt'),encoding='utf-8')
print('Branding release PASS: 131 tests; static audits; baseline preserved; icon/VERSIONINFO unchanged.')
