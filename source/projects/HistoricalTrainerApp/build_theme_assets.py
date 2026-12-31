"""Generate native presentation resources without running the trainer."""
from pathlib import Path
import os,subprocess,shutil
app=Path(__file__).resolve().parent
node=os.environ.get('MCST3RX_NODE') or shutil.which('node') or str(Path.home()/'.cache/codex-runtimes/codex-primary-runtime/dependencies/node/bin/node.exe')
subprocess.run([node,str(app/'build_theme_assets.js')],check=True)
