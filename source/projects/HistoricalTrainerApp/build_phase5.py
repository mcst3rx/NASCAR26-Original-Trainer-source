"""Release x64 cleanup build; executes mock tests only. No browser/game access."""
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2]
recipe=ROOT/'tools/build_phase3.py'
source=recipe.read_text()
assert "BUILD=ROOT/'build/phase3'" in source
source=source.replace("BUILD=ROOT/'build/phase3'", "BUILD=ROOT/'build/phase5'")
source=source.replace("'HotkeyManager']", "'HotkeyManager','RuntimeAudit']")
source=source.replace("log='build/phase3/logs/'", "log='build/phase5/logs/'")
source=source.replace("    frozen()\n    result=", """    audit=compile(APP/'tests/RuntimeAuditTests.cpp','RuntimeAuditTests')
    run('link-audit-tests',[compiler.with_name('link.exe'),'/nologo','/SUBSYSTEM:CONSOLE','/OUT:'+str(BUILD/'RuntimeAuditTests.exe'),audit,mock,BUILD/'HistoricalTrainerIntegration.lib',BUILD/'HistoricalTrainer.lib'])
    links=compile(APP/'tests/ExternalLinksTests.cpp','ExternalLinksTests')
    run('link-link-tests',[compiler.with_name('link.exe'),'/nologo','/SUBSYSTEM:CONSOLE','/OUT:'+str(BUILD/'ExternalLinksTests.exe'),links])
    if args.test:
        run('audit-tests',[BUILD/'RuntimeAuditTests.exe',BUILD])
        run('link-tests-execution',[BUILD/'ExternalLinksTests.exe',BUILD/'link-tests.json'])
    run('inspect-app-imports',[compiler.with_name('dumpbin.exe'),'/imports',BUILD/'HistoricalTrainerApp.exe'])
    run('inspect-link-test-imports',[compiler.with_name('dumpbin.exe'),'/imports',BUILD/'ExternalLinksTests.exe'])
    frozen()
    result=""")
source=source.replace('Phase 3 build complete.', 'Phase 5 build complete.')
exec(compile(source,str(recipe),'exec'),{'__file__':str(recipe),'__name__':'__main__'})
