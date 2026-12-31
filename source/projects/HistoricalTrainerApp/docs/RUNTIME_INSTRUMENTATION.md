# Phase 4 runtime instrumentation

This is an additive observer in `RuntimeAudit.h/.cpp`, outside the frozen
`projects/HistoricalTrainer` core. It does not change instruction templates,
T/S slots, commands, conversion order, delays, initialization or restoration
order. No game-specific compatibility fix was made.

Build with `python Recovered_Source/tools/build_phase4.py --test --ui-smoke`
from the workspace. Outputs are under `Recovered_Source/build/phase4`, keeping
the Phase 3 binaries intact. The wrapper reuses the Phase 3 build recipe and
checks the frozen core manifest before and after compilation. The normal app
automatically opens `runtime-memory-<PID>.jsonl` beside its executable. Startup
is refused if the log cannot be opened. Mock UI mode remains mock-only.

## Memory records

Each write has a session-local sequence ID, UTC timestamp with millisecond
resolution, option/update/shutdown context, shared hook slot, source/cave/T
location, target address and width. The intent includes an exact-span read
before the write, expected raw hexadecimal bytes and four-byte numeric
interpretations. It is flushed before the actual backend write. The result
contains API success, transferred bytes, the captured write error, a separate
read-back, and equality at the time of that observation. Before/expected/after
four-byte payloads include int32, uint32 and finite float32 interpretations;
these are alternative bit interpretations, not assertions that every command
is a float. Raw bytes are authoritative. The option/editor tables determine
the intended type. No unrelated game memory is saved.

The observer calls the backend write once with the original bytes. It never
clears or retries a command based on observed consumption. In particular,
Decrease Lap Time remains 2 → nominal 500 ms → 2. REP cross-slot initialization,
Laps +0x2B versus +0x2C and Easy AI register use remain unchanged.

`session_start`, real hotkey registration results and `UI_ready` are also
recorded. A successful registration is not proof of game-side hotkey behavior.

## Explicit instrumentation differences and limitations

- Added reads and synchronous log flushes introduce timing overhead. The
  original nominal scheduler delays are retained; exact real-time interleaving
  is not claimed.
- If the before-read or intent flush fails, the write is declined. This is an
  integration safety gate, not recovered historical error handling.
- If result logging fails after a write, the write count is preserved and
  failure is returned so the existing adapter can restore page protection and
  attempt cleanup. A persistently unusable log can also prevent audited restore
  writes; do not proceed with live testing if storage becomes unreliable.
- A complete result read-back can differ because another thread consumed or
  changed the value. It is evidence of that observation only. The existing
  Phase 3 adapter separately applies its own write-verification behavior.
- This logs trainer-originated writes, not writes executed by injected game
  instructions. It does not capture RCX/RBX, establish object identity, trace
  every command consumption, or verify game semantics.
- `flush()` reaches the C++ stream/OS boundary; this is not a promise of
  power-loss durability. Timestamps are wall-clock observations, not CPU trace
  timestamps. Sequence IDs disambiguate writes within a session.

## Read-only Stage 1 probe

`Stage1Probe.exe --live-read-only <output.jsonl>` is a separate diagnostic target. It uses the
same frozen `scanExecutable`, signatures and restore bytes, through the
integration memory backend. It requests only read, limited-query and
synchronize rights (`0x101010`), requires one exact-named process and validates
the first module name/base/size. It does not call Connect, update, dispatcher,
hook initialization, privilege adjustment, allocation, protection changes or
memory writes. It reports all 14 signatures, every match, expected/live source
bytes and classification, then closes its handle. Historical concrete game
RVAs were not recovered; original game RVA and relocation delta are null.

The `--mock`, `--mock-ambiguous`, `--mock-missing` and `--mock-mismatch` modes
exercise all 14 signature paths without constructing a Windows memory backend.
`python Recovered_Source/tools/test_phase4_stage1.py` runs only those mock modes
and inspects build imports. Live mode requires its explicit command-line flag.

Run live mode only after normal UI/startup, logging, hotkey and offline-session preflight
gates pass. A passing scan alone does not authorize installing ambiguous-purpose
shared prerequisite patches or bypassing protection systems.
