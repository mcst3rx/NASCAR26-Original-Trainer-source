"""Build the presentation cleanup separately; preserve the prior themed package."""
from pathlib import Path
app=Path(__file__).resolve().parent
recipe=app/'build_theme.py'
s=recipe.read_text(encoding='utf-8-sig').replace("exec(compile(s,", "s=s.replace('build/native-theme','build/native-theme-cleanup')\nexec(compile(s,")
exec(compile(s,str(recipe),'exec'),{'__file__':str(recipe),'__name__':'__main__'})
