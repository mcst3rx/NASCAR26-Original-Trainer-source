"""Presentation-only Release x64 build. Tests never open a game or play audio."""
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2]
recipe=ROOT/'projects/HistoricalTrainerApp/build_phase5.py'
s=recipe.read_text()
s=s.replace("source=source.replace('Phase 3 build complete.', 'Phase 5 build complete.')", """
source=source.replace('build/phase5','build/ui-audio')
source=source.replace("compile(APP/'main.cpp','main')", "compile(APP/'ui/SoundFeedback.cpp','SoundFeedback'),compile(APP/'main.cpp','main')")
source=source.replace("'advapi32.lib']", "'advapi32.lib','winmm.lib','uxtheme.lib','dwmapi.lib','msimg32.lib']")
source=source.replace("    frozen()\\n    result=", \"\"\"    sound=compile(APP/'tests/SoundFeedbackTests.cpp','SoundFeedbackTests')
    run('link-sound-tests',[compiler.with_name('link.exe'),'/nologo','/SUBSYSTEM:CONSOLE','/OUT:'+str(BUILD/'SoundFeedbackTests.exe'),sound,mock,BUILD/'HistoricalTrainerIntegration.lib',BUILD/'HistoricalTrainer.lib'])
    if args.test:run('sound-tests',[BUILD/'SoundFeedbackTests.exe',BUILD/'sound-tests.json'])
    run('inspect-sound-test-imports',[compiler.with_name('dumpbin.exe'),'/imports',BUILD/'SoundFeedbackTests.exe'])
    frozen()
    result=\"\"\")
source=source.replace('Phase 3 build complete.', 'UI/audio build complete.')
""")
exec(compile(s,str(recipe),'exec'),{'__file__':str(recipe),'__name__':'__main__'})
