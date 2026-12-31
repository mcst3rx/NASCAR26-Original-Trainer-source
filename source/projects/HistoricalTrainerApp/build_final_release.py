"""Build the final application separately; run requested mock tests only.
Reuses the established application build recipe. No runtime diagnostic probe
is part of this target and no game/original binary is launched.
"""
from pathlib import Path
APP=Path(__file__).resolve().parent
recipe=APP/'build_phase5.py'
source=recipe.read_text()
assert "build/phase5" in source
source=source.replace('build/phase5','build/final-release-x64')
source=source.replace('Phase 5 build complete.','Final Release x64 build complete.')
exec(compile(source,str(recipe),'exec'),{'__file__':str(recipe),'__name__':'__main__'})
