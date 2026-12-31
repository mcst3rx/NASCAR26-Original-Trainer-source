"""Current branded Release x64 entry point; reuses the complete UI/audio build.
Legacy phase scripts remain intact for their archived workflows.
"""
from pathlib import Path
recipe=Path(__file__).with_name('build_ui_audio.py')
s=recipe.read_text(encoding='utf-8-sig').replace("'build/ui-audio'", "'build/release-polish'")
old="source=source.replace('Phase 3 build complete.', 'UI/audio build complete.')"
assert old in s
s=s.replace(old,"source=source.replace('HistoricalTrainerApp.exe','MCST3RX-Race-Control.exe')\nsource=source.replace(\"'dwmapi.lib']\",\"'dwmapi.lib','msimg32.lib']\")\nsource=source.replace('Phase 3 build complete.', 'MCST3RX Race Control build complete.')")
s=s.replace("exec(compile(s,str(recipe)", "s=s.replace(\"exec(compile(source,\", \"source=source.replace(\\\"    run('link-app',\\\", \\\"    resource=BUILD/'Application.res'\\\\n    run('compile-resources',[kits/'bin'/sdk/'x64/rc.exe','/nologo','/c65001','/I'+str(APP/'resources'),'/fo'+str(resource),APP/'resources/Application.rc'])\\\\n    platform.append(resource)\\\\n    run('link-app',\\\")\\nexec(compile(source,\")\nexec(compile(s,str(recipe)")
exec(compile(s,str(recipe),'exec'),{'__file__':str(recipe),'__name__':'__main__'})
