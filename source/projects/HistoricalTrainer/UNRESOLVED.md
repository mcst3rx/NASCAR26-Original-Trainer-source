# Unresolved items and fidelity limits

Counts distinguish **0 unresolved per-option instruction/handler/restore mappings** from **18 game-semantic mappings below confirmed confidence** and **4 cross-cutting source/runtime adaptation gaps**. A known instruction is not proof of its game meaning. These categories must not be collapsed into a claim of full recovery.

## Every option

All 18 have unknown concrete live addresses, actual scan-match correctness/uniqueness on a running game, current-build compatibility and end-to-end success. The 17 inferred semantic mappings use captions to interpret operations; Easy AI remains unknown. No independently validated register/object root, class declaration or game pointer chain is supplied.

| Option | Caption | Game-semantic confidence | Specific unresolved details / historical consequences |
|---|---|---|---|
| 1 | `EDIT MONEY - ` | inferred | Pointer root and declared game field type unknown. UI writes only low 4 of the 8 bytes copied by the hook. Zero upper bytes follow fresh zero-filled allocation; negative UI values are not explicitly sign-extended by this write. |
| 2 | `EDIT WORK POINTS -` | inferred | No static root for RCX. REP initialization can overwrite this option's T+0x2A with 999999; see option 3. Upper-half/sign-extension caveat as option 1. |
| 3 | `EDIT REP POINTS -` | inferred | Confirmed discrepancy: native 0x140030ACB loads cache array+0x18 (slot 1), 0x140030ACF adds 0x2A, 0x140030B13 calls WriteMemory with 999999. If T[1]==0, generic writer rejects address 0x2A. Runtime timing of later correction is unverified. |
| 4 | `UNLIMITED FUEL` | inferred | Source field being fuel capacity and destination being remaining fuel are inferred from caption/context. No static RBX root or units recovered. |
| 5 | `MAX AERO CONDITION` | inferred | The write of zero is confirmed. Interpreting the four fields as aero damage counters rather than condition percentages is inferred; individual component names and pointer root unknown. |
| 6 | `MAX ENGINE CONDITION` | inferred | Engine/damage interpretation inferred from caption and handler binding. No static RBX root or original game values recovered. |
| 7 | `MAX RADIATOR CONDITION` | inferred | Radiator damage/condition meaning inferred. No static RBX root; previously damaged values are not saved. |
| 8 | `MAX TIRE CONDITION` | inferred | RDI object identity, wheel selection/count and static pointer root unknown. Do not invent four tire pointer chains. |
| 9 | `OPTIMAL OIL \ WATER TEMP` | inferred | Which offset is oil versus water and whether units are K/F/C remain unknown. The caption alone does not prove 292 degrees C. |
| 10 | `EDIT TIRE TEMPERATURE` | inferred | Preserve the literal conversion: x / 1.791666030883789 + 254.0, with float32 rounding. Do not silently replace it with a conventional temperature conversion. Meaning of three subfields and game units unknown. |
| 11 | `EDIT GRIP RATE` | inferred | No static RDI root. Later use of modified XMM0 and relationship to current-game grip are outside supplied binary evidence. |
| 12 | `INCREASE LAP TIME (10 SEC)` | inferred | 300000 representing ten seconds is inferred from caption; exact tick unit and relation between RCX timer field and XMM0 are unknown. No undo of elapsed-time change. |
| 13 | `DECREASE LAP TIME (10 SEC)` | inferred | Confirmed second request at 0x14003379C, same string object 0x14143B6C0 as first call 0x140033629. Depending on hook timing, one press can cause two consumed requests; occurrence is not runtime verified. Game timer units/pointer roots unknown. |
| 14 | `EASY AI` | unknown | AI-only discrimination is inferred: template compares captured pointer to RCX but modifies fields based on RBX. Their relationship at the game hook is unknown. Do not silently change comparison to RBX. Units and axes unknown. |
| 15 | `SUPER ACCELERATION` | inferred | Player identity is inferred from ChPlayerPtr name and equality check; captured runtime object/root and velocity units not validated. No original velocity snapshot. |
| 16 | `SUPER BRAKES` | inferred | Player/object identity and units are inferred. Zeroing velocity does not establish any write to a brake input or brake-force field. |
| 17 | `SUPER JUMP` | inferred | That +0xF0 is the vertical component is inferred from caption. Coordinate convention, units and pointer root unknown. |
| 18 | `EDIT LAPS - ` | inferred | Confirmed 0x14002ECD7 adds 0x2B before write. Initial 99 yields flag bits 0x63000000 on zero-filled allocation and leaves consumed value zero. A subsequent flag write clears the overlap. Whether the 1-second update loop supplies Editor4 during the 250-ms active window is timing-dependent and unverified; do not claim reliable 99-lap behavior. |

## Shared semantic uncertainties

- **S1 — Object identity and field meaning:** RCX/RBX/RDI/RDX are register-derived addresses, not proven object classes. The captured value is mechanically RCX_after_load−0x138; its player identity and relationship to both RCX and RBX at the velocity site are unproven. Easy AI cannot be confirmed AI-only or declared a proven register bug.
- **S2 — Units and effects:** captions suggest money, points, condition, temperatures, grip, seconds, acceleration/braking/jump and laps. Integer-versus-float operations and byte widths are exact, but declared game types, signedness, units, axes, persistence, downstream effects and intended meaning are not independently established. Money/work/REP/laps copy eight bytes after four-byte UI writes.
- **S3 — Prerequisite meaning:** the actual replacement bytes 31 and 7E 0A, scan displacements and restoration bytes are known. Source-derived names ChAcBoardOff and ChOfflineOnly do not prove the game-side meaning or effectiveness of those patches.
- **S4 — Timing/outcomes:** REP refresh timing, the laps 250-ms command versus nominal 1000-ms editor loop, decrease-timer double consumption/coalescing, concurrent velocity-command priority, failed reads/writes and post-shutdown continuations have no observed runtime outcome. No reliable counts of real game modifications per keypress are claimed.
- **S5 — Restore scope and compatibility:** historical fixed restore bytes are confirmed trainer constants, not independently checked original bytes from a matching game image. Undoing changed game values, current-game compatibility, safe detour reachability and successful resource release are unverified.

## Four cross-cutting source/runtime adaptation gaps

| ID | Status | Explicit limitation / source boundary |
|---|---|---|
| M1 | UNRESOLVED integration | `Ports::numericBytes` and `scaleFloatText` require the original CLR parsing, formatting, provider/current-culture, null and failure semantics. The exact four-byte output widths, destinations, text defaults and divisor 100.0 are recovered; no arbitrary locale-independent parser was substituted. The original provider state and its complete runtime effect have not been reproduced in C++. |
| M2 | UNRESOLVED integration | `runScan`, `parallelScanRegions` and `delay` describe recovered task/Parallel.ForEach/delay boundaries. NativeAOT state-machine allocation, synchronization-context capture, reentrancy, exception delivery, cancelled/faulted tasks, process changes during awaits and exact interleavings are not reimplemented or verified. C++ callbacks are an approximation, not CLR-equivalent machinery. |
| M3 | UNRESOLVED edge/failure fidelity | `readScanBuffer` retains the native cast/full-size read contract but no native unmanaged-buffer adapter is supplied; >2-GB sizes, partial/failing reads, allocation failures, negative scan starts and malformed AOB/unused generic memory-input grammar are not fully reproduced. C++ exceptions are explicit placeholders for CLR failures. Failed OpenProcess invalidates the historical context; the placeholder error must not be mistaken for exact CLR exception behavior or a repaired retry. |
| M4 | UNRESOLVED application integration | `Ports` has no concrete Win32/process-memory, .NET Process, privilege, hotkey, audio or WinForms adapter. UI status dispatch, configuration override/load/save lifecycle, authentication/application startup and form-close hookup are not connected into a runnable application. The old layout/configuration/launcher artifacts remain separate. This is a static library plus readable source, not an operational recovery of the original application. |

The four gaps are shared source-adaptation limits, not four newly unknown cheat signatures. They affect any claim of complete source/application equivalence. No optional corrected variant or invented game addresses were added. Slot 11 is unused in recovered feature/restore paths, not an eighteenth missing implementation.

## Original-source information unavailable

Original C# project structure, local identifiers, comments, exact types, build environment/settings and ordinary managed IL are not recoverable verbatim from this NativeAOT binary. Existing type/method/string/resource evidence is preserved elsewhere in Recovered_Source. The readable C++ organization, interface types and local names are approximate. Runtime verification remains **0/18**.
