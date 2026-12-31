# Stage 2/3 mechanical installation and restoration observer

Authorized scope: three prerequisite/player-capture sites, then eleven feature
hooks individually. No option dispatch, hotkey firing, update loop or numeric
initialization occurs. Every action uses the linked frozen instruction data,
createCodeCave implementation and recovered shutdown restore order through
the existing AppController integration. Historical source remains unchanged.

The latest user request requires immediate install/readback/restore checks.
For this pass, PatchThreadGuard pauses enumerated target threads, checks their
instruction pointers against the source spans, repeats the census until it is
stable, and resumes exactly the suspend increment it acquired after cleanup.
It never changes thread contexts. Installation, verification and restoration
occur within the pause. This prevents this observer from intentionally running
new code while testing its bytes. This is an isolated test-transaction measure,
not recovered historical scheduling or normal application behavior.

Consequently, a PASS means **installation/restoration mechanics only**.
Neutral execution and player-pointer capture are NOT TESTED. Crash/hang
reporting is limited to process liveness and normal window responsiveness
before/after each transaction. No gameplay semantics are claimed. The broader
Phase 4 goal's execution and semantic checks remain incomplete.

The Stage 1 PID, creation time, module base/size, image path and saved log hash
are bound into the probe by build_stage23.py. These are checked against the
current process for each transaction. Original bytes are re-read immediately
before each installation. No AOB rescan occurs if identity/bounds are unchanged;
changed state stops the observer and requires fresh Stage 1 evidence.

Stage 2 installs shared slot 13, slot 12, then player capture slot 9, and restores
in recovered order 9, 13, 12. Stage 3 installs one feature hook at a time, with
zero-filled allocation command/flag cells verified against all 18 option
offsets. No numeric defaults are written: this is a template test, not a run
of the original initialization path. The REP/Laps initialization quirks are
preserved in the core and deliberately not exercised in this neutral test.
Velocity alone receives a separate zero data allocation for its pointer cell;
the frozen byte-substitution rule is preserved, and no extra capture hook is
installed during its individual test. All these allocations must be released.

The existing core generates the source detour and return jump. The observer
checks both signed rel32 ranges, decodes both jump destinations, compares the
complete frozen template, verifies source NOP bytes and each zero flag, and
checks original source protection after writing. Existing RuntimeAudit records
timestamped before/expected/after bytes. Stage23Memory adds allocation,
protection, flush and release records. Final source bytes/protections and freed
allocation state are read back. A failure aborts remaining groups; only cleanup
is attempted after failure. Allocation failure stops immediately rather than
allowing historical retries in this diagnostic pass; the core is unmodified.

Build: `python projects/HistoricalTrainerApp/build_stage23.py` from
Recovered_Source. Output: `build/phase4-stage23/Stage23Probe.exe`. The generated
target header and original linked library hashes are recorded in build-result.
The script compiles the probe, runs seven synthetic scenarios and the existing
67 integration checks. It never runs the live probe automatically.

The observed write-handle denial inside the command sandbox was resolved by
normal approved execution outside that sandbox. The caller remained
non-elevated Medium integrity. Toolhelp also succeeded there against the same
PID/lifetime/module. No Windows administrator elevation, debug privilege,
game protection change or anti-cheat bypass was used.

Live invocation requires explicit Stage 2/3 authorization and a fresh output
path: `Stage23Probe.exe --live-install-restore <new-log.jsonl>`. No automatic
retry is permitted after a hard stop. Earlier failure and attempt logs remain
evidence and must not be overwritten.
