# Historical trainer source reconstruction

This is a **buildable C++17 reconstruction of the statically recovered trainer control logic**, with exact embedded x64 instruction templates. It is not the original C# project and is not a runnable trainer. The historical application was .NET 9 NativeAOT/Windows Forms; ordinary managed IL was unavailable. Compiler-generated .NET infrastructure and the original OS/UI integration have not been recreated as a functioning application.

Phase 1 passed before these files were created. The specification remains [18_Cheat_Options.md](../../18_Cheat_Options.md) and its CSV. Neither baseline required a further correction during this phase. [Phase 1 audit](../../analysis/PHASE1_AUDIT.md) and [final completion audit](../../analysis/COMPLETION_AUDIT.md) record scope and results.

## Source organization

| File | Responsibility | Evidence |
|---|---|---|
| `HistoricalTrainer.h` | State, 15 S/T slots, 18 controls and explicit external contracts | Native engine/form fields, dispatch chains |
| `HistoricalTrainer.cpp` | Detection, initialization continuations, prerequisites, controls, editors, delayed writes and shutdown | OpenGame 0x140016EE0; 18 MyCh bodies; 12 initializer bodies; update 0x140036B60; TClose 0x140016860 |
| `Scanner.cpp` | Literal/nibble masks, executable-region collection, merge logic, non-overlapping matches and ascending selection | 0x140010DC0, 0x14000F800, 0x14000F980 |
| `Allocation.cpp` | Near-region search, ten allocation attempts, fallback, E9/rel32 patch construction and write ordering | 0x14000F4E0, 0x14000F320, 0x140010450 |
| `EvidenceData.cpp` | One definition per hook, exact bytes, 18 options, six initializers/editors and 14 restore sites | Audited mapping, canonical binary bytes and rehydrated strings |
| `injections/*.asm` | Twelve byte-exact MASM data sources, with each instruction's offset and mnemonic | Canonical template bytes checked against retained assembly |
| `InjectionLogic.cpp.txt` | C-like reading aid for every injection, using explicit register and SSE notation | Same twelve templates; not an independent executable implementation |
| `SOURCE_EVIDENCE.json` | Per-hook and per-option traceability | Trainer VAs, slots, byte hashes, handler VAs |
| `UNRESOLVED.md` | Every option's unresolved detail, shared uncertainties and source-adapter gaps | Confidence fields and retained native evidence |

Names such as `Trainer`, `Ports`, `Hook`, `Region` and local variables are reconstruction names. Register names and source-derived method identities are evidence. T-relative addresses refer to dynamically allocated memory. S is selected by a game-memory scan. `0x140...`/`0x141...` references are trainer code/data VAs, not game addresses.

## Historical behavior retained

All feature initializers scan executable regions within the recovered module bounds, choose the first ascending match, and create a 0x1000-byte code cave. Slots 0–8, 14 and the player capture at 9 require prerequisite 12, which requires 13. Velocity at 10 first initializes player capture at 9; it does not independently move the prerequisite scan ahead of player capture. Slot 11 has no identified feature usage and is left unused.

`CreateCodeCave` retains ten near-allocation attempts, probe increments of 0x10000, a fallback allocation at base zero, low-32-bit relative displacements, and cave-before-source write ordering. No new jump-range check, write-success gate, original-byte verification or instruction-cache flush was added. The generic typed writer retains its address floor and protection changes of **8 bytes for the recovered 64-bit flag, 4 otherwise**, regardless of actual write length. Raw cave writes use the direct writer. Native error and extreme-buffer limitations are explicitly listed rather than claimed exact.

Toggle handlers recognize only flags 0 and 1, including the historical second flag read. Timed handlers use the original command values and delays and reload T after the delay. They do not cancel pending callbacks at shutdown. Native color tokens, mute gating and synchronous toggle/asynchronous pulse beep selection are represented through the UI contract; timed resets do not add an off-beep.

The six live editor destinations and default initialization destinations are separate definitions. REP tests T[2] but initializes T[1]+0x2A with four-byte 999999. Laps initializes four-byte 99 at T[14]+0x2B while the injection reads an eight-byte value at +0x2C. Decrease Timer writes 2, waits nominally 500 ms, and writes 2 again. Easy AI retains a captured-pointer comparison against RCX and accesses through RBX; AI-only semantics are unknown. No corrected variant was created.

The player-capture template stores `RCX_after_load - 0x138`. Velocity patches only bytes 1–7 of T[9] into its immediate, preserving low byte 0x1C. The resulting address is `(T[9] & ~0xFF) | 0x1C`; interpreting it as T[9]+0x1C depends on allocation alignment. Capturing a pointer does not establish game object identity.

Shutdown writes the exact fourteen hard-coded restore sequences in order **0,1,2,3,4,5,6,7,8,10,14,9,13,12**, then attempts release for every positive T entry. This includes prerequisite sentinels with value 1. Write/free return values are ignored. It restores code, not game values. `TClose` does not clear arrays; `Dealloc` performs subsequent resets. No restoration routine is counted once per UI option when several options share a site.

## Exact versus approximate recovery

**Exact byte/data recovery:** twelve templates (eleven feature groups plus player capture), fourteen signature strings, fourteen fixed restore byte sequences, two prerequisite replacement sequences, native handler and initializer VAs, eighteen captions/default keys, command/flag offsets, six UI defaults, initializer/editor destinations, constants and delays. The primary installed code comes from these exact template arrays. The `.asm` files use `db` so an assembler cannot choose an alternative encoding; their comments expose the actual instructions. The C-like reading aid abbreviates flag/stack detail and must not replace the instruction templates as the byte authority.

**Approximate source reconstruction:** readable C++ structure, callbacks replacing NativeAOT state-machine scaffolding, C++ containers, exceptions and external `Ports` interfaces. These preserve the recovered application paths at the documented boundaries; they are not proof of identical CLR behavior for every error, race, culture or allocation failure. No Windows process-memory adapter, .NET synchronization adapter or integrated GUI/authentication/configuration application is supplied. Those gaps are explicit in [UNRESOLVED.md](UNRESOLVED.md). A compiled static library does not resolve them.

The process detector retains the literal `NASCAR25_Steam-Win64-Shipping`, enumeration-first match, native access mask 0x1F0FFF, inherited handle flag, privilege-call ordering and module-bound refresh gate. General-purpose `.exe`/`.bin` input normalization and unused generic memory-format/pointer-chain grammar are not required by these recovered callers and remain in the retained native pseudocode. No inferred game root is substituted.

## Build and static validation

From `Recovered_Source`, with Python and an installed x64 Visual Studio C++ toolchain:

```powershell
python -B tools/validate_historical_source.py --compile
```

This rechecks the existing audit, compares source bytes/definitions with evidence, compiles four C++ translation units and archives `build/historical-static/HistoricalTrainer.lib`. The local verification passed with `/std:c++17 /W4 /WX /utf-8`; no executable was linked or run. Logs are in the same build directory and machine-readable results are in `analysis/PHASE2_STATIC_VALIDATION.json`.

An alternative in a configured Visual Studio developer environment is:

```powershell
cmake -S projects/HistoricalTrainer -B build/historical-cmake
cmake --build build/historical-cmake --config Release --target HistoricalTrainer
```

The direct compiler path above was verified. The alternative CMake invocation is provided for project use and was not separately run. Build only the indicated target; the older root project also contains prior synthetic tests, whose earlier execution is documented separately. **This phase performed static analysis and compilation only.**

Byte comparisons are not a formal proof of source equivalence or compatibility with any game build. 18/18 source control mappings, 11/11 feature hooks and their restore sites, and 3/3 shared restore sites are represented. All 18 game-semantic mappings remain below confirmed confidence (17 inferred, Easy AI unknown); four cross-cutting source/runtime integration gaps remain. No claim of full original-source recovery or runtime success is made.
