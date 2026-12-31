"""Build only. Never starts the application or runs tests."""
from pathlib import Path
import os,subprocess,json
r=Path(__file__).resolve().parent
vs=Path('C:/Program Files/Microsoft Visual Studio/18/Community')
vc=vs/'VC/Tools/MSVC/14.51.36231';sdk=Path('C:/Program Files (x86)/Windows Kits/10');version='10.0.26100.0'
cmake=vs/'Common7/IDE/CommonExtensions/Microsoft/CMake/CMake/bin/cmake.exe'
ninja=vs/'Common7/IDE/CommonExtensions/Microsoft/CMake/Ninja/ninja.exe'
env={k.upper():v for k,v in os.environ.items()}
env['PATH']=';'.join(map(str,[vc/'bin/Hostx64/x64',sdk/'bin'/version/'x64']))+';'+env['PATH']
env['INCLUDE']=';'.join(map(str,[vc/'include',sdk/'Include'/version/'ucrt',sdk/'Include'/version/'shared',sdk/'Include'/version/'um']))
env['LIB']=';'.join(map(str,[vc/'lib/x64',sdk/'Lib'/version/'ucrt/x64',sdk/'Lib'/version/'um/x64']))
b=r/'build';b.mkdir(exist_ok=True);logs=r/'logs';logs.mkdir(exist_ok=True)
commands=[('configure',[cmake,'--fresh','-S',r/'source','-B',b,'-G','Ninja','-DCMAKE_BUILD_TYPE=Release','-DCMAKE_CXX_COMPILER='+(vc/'bin/Hostx64/x64/cl.exe').as_posix(),'-DCMAKE_RC_COMPILER='+(sdk/'bin'/version/'x64/rc.exe').as_posix(),'-DCMAKE_MAKE_PROGRAM='+str(ninja)]),('build',[cmake,'--build',b,'--parallel','4'])]
for name,cmd in commands:
 result=subprocess.run(list(map(str,cmd)),env=env,capture_output=True)
 (logs/(name+'.log')).write_bytes(result.stdout+result.stderr)
 print(name,result.returncode,flush=True)
 if result.returncode:print((result.stdout+result.stderr).decode(errors='replace')[-12000:]);raise SystemExit(result.returncode)
(logs/'build_environment.json').write_text(json.dumps({'compiler':str(vc),'sdk':version,'cmake':str(cmake),'runtime':'static MSVC /MT','tests_run':False},indent=2))


