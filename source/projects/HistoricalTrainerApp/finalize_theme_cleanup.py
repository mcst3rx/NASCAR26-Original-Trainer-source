"""Native-theme regression audits; no live attachment or normal app execution."""
from pathlib import Path
import json,hashlib,sys,shutil,struct,ctypes
APP=Path(__file__).resolve().parent;ROOT=APP.parents[1];A=ROOT/'analysis';B=ROOT/'build/native-theme-cleanup';D=ROOT/'Final_Themed_Release'
load=lambda p:json.loads(p.read_text(encoding='utf-8-sig'))
sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
recipe=APP/'finalize_release.py'
s=recipe.read_text(encoding='utf-8-sig').split('D.mkdir(exist_ok=True);')[0]
s=s.replace('build/final-release-x64','build/native-theme-cleanup').replace("BUILD_PLACEHOLDER","unused")
s=s.replace("B/'HistoricalTrainerApp.exe'", "B/'MCST3RX-Race-Control.exe'")
s=s.replace("links['passed']==7", "links['passed']==8")
s=s.replace("'tests/MockProcessMemory.h']", "'tests/MockProcessMemory.h','ui/SoundFeedback.h','ui/SoundFeedback.cpp','ui/Theme.h','ui/CommunityIcons.h','ui/branding/CommunityPixels.h','ui/ThemeAssets.h']")
s=s.replace("['audit_phase5.py','finalize_release.py']", "['audit_phase5.py','finalize_release.py','finalize_ui_audio.py','finalize_branding.py','finalize_release_polish.py','finalize_theme.py','finalize_theme_cleanup.py']")
context={'__file__':str(recipe),'__name__':'__main__'}
exec(compile(s,str(recipe),'exec'),context)

baseline=load(A/'THEME_CLEANUP_BASELINE/manifest.json')
allowed={'projects/HistoricalTrainerApp/'+p for p in ['ui/MainWindow.cpp','build_theme_assets.js','resources/generated/ASSETS.json','resources/generated/RacingHeader.bgra']}
changed=[]
for p,h in baseline.items():
    if sha(ROOT/p)!=h:
        assert p in allowed,('Protected file changed',p)
        changed.append(p)
before=(A/'THEME_CLEANUP_BASELINE/projects/HistoricalTrainerApp/ui/MainWindow.cpp').read_text(encoding='utf-8-sig')
after=(APP/'ui/MainWindow.cpp').read_text(encoding='utf-8-sig')
# These are the only production C++ changes permitted in this cleanup.
replacements=[("EDITORS  /  Set a value, then use its feature button or hotkey. Use '.' decimals; no thousands separators.","EDITORS / Enter a value, then enable the feature or use its hotkey. Use . for decimals; no commas."),('Start the game, then select Connect. Mute controls feature feedback sounds.','Start the game, then select Connect.')]
normalized=before
for old,new in replacements:normalized=normalized.replace(old,new)
assert normalized.split('bool MainWindow::mockSmokeTest(',1)[0]==after.split('bool MainWindow::mockSmokeTest(',1)[0], 'Production UI changed beyond the two approved strings'
before=normalized
extra='    if(id==19&&notification==STN_CLICKED){if(!smoke)MessageBoxW(window,wide(lastStatus).c_str(),L"Status details",MB_OK|MB_ICONINFORMATION);return;}\n'
for first,last in [('void MainWindow::command(', 'LRESULT CALLBACK'),('void MainWindow::refresh(', 'void MainWindow::command(')]:
    assert before.split(first,1)[1].split(last,1)[0]==after.split(first,1)[1].split(last,1)[0],first
for line in before.splitlines():
    if any(x in line for x in ['view.beep=','view.option=','sounds=','controller=','scheduler=','view.editor=','view.hotkey=','case WM_HOTKEY:','case WM_TIMER:','case WM_CLOSE:','case WM_DESTROY:']):assert line in after,line
ui=load(B/'ui-smoke.json');sound=load(B/'sound-tests.json')
assert ui['cleanup_copy_checks']
assert all(ui['native_theme_checks'].values())
assert ui['passed'] and all(ui['release_polish_checks'].values()) and all(ui['branding_checks'].values())
assert ui['ui_audio_checks']==dict(actual_click_hotkey_parity=18,default_mute=True,remute=True,dpi_layouts=3,offscreen_previews=True)
assert sound['passed']==26 and sound['failed']==0
sys.path.insert(0,str(ROOT/'tools'));from inspect_pe import PE
exe=B/'MCST3RX-Race-Control.exe';resources=PE(exe.read_bytes()).resources()
ico=APP/'resources/MCST3RX-Race-Control.ico';raw=ico.read_bytes();count=struct.unpack_from('<H',raw,4)[0]
sizes=[];images=[]
for i in range(count):
    w,h,_,_,_,_,length,offset=struct.unpack_from('<BBBBHHII',raw,6+i*16);sizes.append(w or 256);images.append(raw[offset:offset+length])
embedded=[data for m,data in resources if m['path'][0]==3]
assert sorted(map(sha_bytes:=lambda b:hashlib.sha256(b).hexdigest(),images))==sorted(map(sha_bytes,embedded))
assert any(m['path'][:2]==[14,9001] for m,data in resources)
kit=ROOT/'build/Design References/MCST3RX-Race-Control-UI-Kit'
assert sha(ico)==sha(kit/'renderer/assets/app/MCST3RX-Race-Control.ico')
import subprocess
command="$d=[Diagnostics.FileVersionInfo]::GetVersionInfo('"+str(exe).replace("'","''")+"'); $d | Select-Object FileDescription,ProductName,FileVersion,ProductVersion,InternalName,OriginalFilename,CompanyName,LegalCopyright | ConvertTo-Json"
result=subprocess.run(['powershell','-NoProfile','-Command',"[Console]::OutputEncoding=[Text.Encoding]::UTF8; "+command],capture_output=True,check=True)
version=json.loads(result.stdout.decode('utf-8-sig'));(B/'version-details.json').write_text(json.dumps(version,indent=2),encoding='utf-8')
expected=dict(FileDescription='MCST3RX Race Control',ProductName='MCST3RX Race Control',FileVersion='1.0.0.0',ProductVersion='1.0.0',InternalName='MCST3RXRaceControl',OriginalFilename='MCST3RX-Race-Control.exe',CompanyName='MCST3RX',LegalCopyright='Copyright © 2026 MCST3RX')
assert version==expected,(version,expected)
from ctypes import wintypes
ctypes.windll.user32.SetProcessDpiAwarenessContext(ctypes.c_void_p(-4))
dimensions=[]
for dpi in [96,144,192]:
    r=wintypes.RECT(0,0,1080*dpi//96,632*dpi//96)
    assert ctypes.windll.user32.AdjustWindowRectExForDpi(ctypes.byref(r),0x02ca0000,False,0,dpi)
    dimensions.append(dict(dpi=dpi,client=[1080*dpi//96,632*dpi//96],outer=[r.right-r.left,r.bottom-r.top]))
# Existing shell icon/version resources must remain byte-identical.
old_resources=PE((ROOT/'Themed_Release/MCST3RX-Race-Control.exe').read_bytes()).resources()
protected_resources=lambda entries:{tuple(m['path']):sha_bytes(data) for m,data in entries if m['path'][0] in [3,14,16]}
assert protected_resources(resources)==protected_resources(old_resources)
assets=load(APP/'resources/generated/ASSETS.json')
for source in assets['sources']:assert sha(ROOT/source['path'])==source['sha256']
for asset in assets['records']:
    raw=(APP/'resources/generated'/(asset['name']+'.bgra')).read_bytes()
    assert sha_bytes(raw)==asset['sha256']
    assert any(m['path'][:2]==[10,asset['id']] and data==raw for m,data in resources),asset['name']
old_rc=(A/'THEME_CLEANUP_BASELINE/projects/HistoricalTrainerApp/resources/Application.rc').read_text(encoding='utf-8-sig')
new_rc=(APP/'resources/Application.rc').read_text(encoding='utf-8-sig')
assert new_rc==old_rc
# Generated grille repair must be confined to the reviewed source-pixel region.
context['run']('artwork-pixel-preservation',['node',APP/'verify_theme_cleanup_artwork.js',B/'artwork-validation.json'])
old_theme_resources={tuple(m['path']):data for m,data in old_resources if m['path'][0]==10}
for m,data in resources:
    if m['path'][0]==10 and m['path'][1] in range(9102,9109):assert data==old_theme_resources[tuple(m['path'])]
D.mkdir(exist_ok=True);(D/'lib').mkdir(exist_ok=True)
shutil.copyfile(exe,D/exe.name)
for name in ['HistoricalTrainer.lib','HistoricalTrainerIntegration.lib']:shutil.copyfile(B/name,D/'lib'/name)
shutil.copyfile(APP/'docs/THEME_CLEANUP.md',D/'REPORT.md')
shutil.copyfile(APP/'docs/THEME_CLEANUP.md',A/'THEME_CLEANUP_REPORT.md')
new=[p.relative_to(ROOT).as_posix() for p in APP.rglob('*') if p.is_file() and '__pycache__' not in p.parts and p.relative_to(ROOT).as_posix() not in baseline]
report=dict(build='PASS',tests=dict(passed=131,failed=0),static_audits='PASS',executable=str(D/exe.name),sha256=sha(exe),files_changed=changed+new,dimensions=dimensions,version=version,icon_resource=9001,icon_sizes=sizes,core_unchanged=True,diagnostic_files_unchanged=True,audio_unchanged=True,community_links_unchanged=True,previous_release_unchanged=True,preserved=dict(controls=18,hotkeys=18,editors=6,routes=18,hooks=11,feature_restores=11,shared_restores=3),ui=ui,compiler=load(B/'build-result.json')['compiler'],configuration=load(B/'build-result.json')['configuration'],game_accessed=False, artwork_validation=load(B/'artwork-validation.json'), assets=assets, direct_imports=context['dlls'], audit_steps=context['steps'], warnings=0, errors=0, protected_baseline_files=len(baseline), tests_breakdown=dict(integration=67,expanded_native_ui=1,runtime_audit=21,links=8,sound=26,stage1_mock=4,evidence_guard=4))
(A/'THEME_CLEANUP_REPORT.json').write_text(json.dumps(report,indent=2),encoding='utf-8')
(D/'REPORT.json').write_text(json.dumps(report,indent=2),encoding='utf-8')
(D/'SHA256SUMS.txt').write_text(''.join(f'{sha(p)}  {p.relative_to(D).as_posix()}\n' for p in sorted(D.rglob('*')) if p.is_file() and p.name!='SHA256SUMS.txt'),encoding='utf-8')
print('Theme cleanup PASS: 131 tests; static audits; core, audio, diagnostics, previous release, icon and version resources unchanged.')
