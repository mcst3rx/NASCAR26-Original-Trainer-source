"""Explicit test stage. Build first. Tests use synthetic memory, never a game."""
from pathlib import Path
import subprocess
r=Path(__file__).resolve().parent
ctest=Path('C:/Program Files/Microsoft Visual Studio/18/Community/Common7/IDE/CommonExtensions/Microsoft/CMake/CMake/bin/ctest.exe')
result=subprocess.run([str(ctest),'--test-dir',str(r/'build'),'--output-on-failure','--timeout','60','-j','4'],capture_output=True)
(r/'logs').mkdir(exist_ok=True)
(r/'logs/ctest.log').write_bytes(result.stdout+result.stderr)
print(result.stdout.decode(errors='replace'));print(result.stderr.decode(errors='replace'))
raise SystemExit(result.returncode)
