# Every remaining unresolved item

Phase 3 supplies concrete implementations for M1–M4, but does not resolve all historical equivalence or game semantics. A runnable application is not a fully recovered or runtime-proven trainer.

## Cross-cutting limits

1. **Original CLR numeric equivalence:** effective culture/provider selection, non-ASCII whitespace/signs, grouping, special floating values, extreme underflow/overflow, exact formatting and exception objects/messages are not reproduced verbatim. Six editor paths are compatibility implementations, not six exact CLR recoveries.
2. **Runtime timing equivalence:** actual timer precision, message-pump latency, CLR scheduling/reentrancy, game-hook consumption and command coalescing/double triggering are unverified. Nominal constants and callback order are retained; physical timing is not proven.
3. **Object lifetime/identity:** a readable captured pointer can still be stale or identify the wrong object. RCX and RBX relationships are unknown. Easy AI-only selection remains unproven; no pointer repair was invented.
4. **Real Windows behavior:** live process discovery/open, privilege changes/restoration, module enumeration, actual global hotkey conflicts/delivery, protection/write/free/flush results and restoration under a running game have not been tested. These paths compile; mocks do not establish OS success.
5. **Game-build compatibility:** concrete live scan results, uniqueness/correctness of the lowest match, source-byte compatibility, rel32 reachability and game version compatibility remain unknown. The adapter rejects some mismatches/range failures but cannot prove target identity.
6. **Partial failure and forced termination:** the journal is mock-tested, but OS refusal during restoration, in-flight game threads executing a detour, externally changed pages, and forced termination can still prevent complete cleanup. Hook installation/restoration is not atomic with respect to game threads. No game memory values are backed up or restored by code restoration.
7. **Explicit adapter limits:** scan regions over 256 MiB and protection spans crossing differently protected/unavailable regions are declined. C++ exception/error recovery, worker limits, restart policy and shutdown cancellation differ from the original CLR. These are documented integration choices, not undiscovered original constants.
8. **UI/application scope:** original custom controls/pixel layout, WAV playback behavior, persisted custom hotkeys, login/license/server logic, launcher/downloader and update lifecycle are not recreated in this minimal app. Standard Win32 controls/default hotkeys/status are implemented. No original styling or service success is claimed.
9. **Original source provenance:** original C# source/project settings, local names/comments and compiler-generated infrastructure are still unavailable verbatim. The historical reference is a static reconstruction whose file hashes are preserved.

## All 18 semantic mappings

Every option still has unknown concrete runtime targets, match correctness, game-field declarations/units and end-to-end behavior. Seventeen are inferred from captions and operations; Easy AI is unknown. The following retains each option’s specific unresolved detail rather than treating integration as proof:

| Option | Caption | Game-semantic confidence | Specific remaining uncertainty / preserved historical issue |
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

Shared prerequisite semantics (ChAcBoardOff/ChOfflineOnly) and player-capture identity also remain unproven. All 14 restore constants are known trainer data; no matching running-game instruction image was validated. Runtime verification remains **0/18**.
