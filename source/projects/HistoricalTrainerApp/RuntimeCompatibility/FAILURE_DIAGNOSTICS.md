# Post-crash diagnostics — offline only

Observed failure: the PID 16004 neutral test stopped on a read failure during the Work Points group; the user confirmed an unintentional game crash. The preserved probe omitted the failed read's Win32 error and byte count, target exit state and cleanup exception details. Its historical templates were not changed.

Changes isolated to the diagnostic integration layer:

- `Stage23Memory.h` logs address, requested/transferred size, API result and immediately captured backend error for failed/incomplete reads. It returns the same read outcome and does not retry or synthesize data.
- `Stage23Probe.cpp` records process state using its existing handle before cleanup. No new handle, privilege or process attachment is requested. Mock execution reports simulated liveness and explicitly has no OS exit code.
- Cleanup exceptions are logged rather than discarded; cleanup decisions and restored instructions are unchanged.
- `NeutralRun.h` adds a mock-only failing-read scenario after the liveness check, matching the observed category of failure without claiming the same underlying cause.
- `build_stage23.py --offline-diagnostics` produces a separate executable with `PROBE_OFFLINE_ONLY`; non-mock entry is rejected before log creation or process APIs. It does not overwrite the preserved live probe or Phase 5 UI candidate.

Release x64 build passed. Eleven probe scenarios and 67 existing integration tests passed (78 total). The new scenario proves error 5, zero transferred bytes, requested size 2, mock liveness and a nonempty cleanup exception are recorded. Error 5 is deliberately supplied by the mock; the missing error from the real crash is still unknown.

This is an instrumentation improvement, not a trainer behavior fix or diagnosis of the game crash. It cannot reconstruct a missing exception address, target exit code or CPU context retroactively. The normal-handle exit-state API branch has compiled but has not been exercised on a game by this revision. No live testing followed the crash.

The separate `NeutralWorkPointsCpuTests` executes unchanged frozen instruction bytes against synthetic read-only objects in its own process. See `analysis/PHASE4_WORK_POINTS_CPU_TESTS.md` for scope. The real failed run and its exact source/executable remain under `analysis/PHASE4_NEUTRAL_FAILURE_16004_PRESERVED`.
