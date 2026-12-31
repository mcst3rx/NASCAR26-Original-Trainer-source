"""Themed native Release x64 build, using the full existing mock suite."""
from pathlib import Path
import subprocess,sys
app=Path(__file__).resolve().parent
subprocess.run([sys.executable,str(app/'build_theme_assets.py')],check=True)
recipe=app/'build_release_polish.py'
s=recipe.read_text(encoding='utf-8-sig').replace('build/release-polish','build/native-theme')
exec(compile(s,str(recipe),'exec'),{'__file__':str(recipe),'__name__':'__main__'})
