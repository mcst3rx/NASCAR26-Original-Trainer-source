# Phase 5 — standalone application and official links

**Build: PASS. Tests: 96 passed / 0 failed. Historical core: UNCHANGED.**

The runnable `HistoricalTrainerApp` already contained no Patreon login UI,
OAuth/token handling, API client, membership/subscription gate, authentication
configuration, secrets, branding or auth-gated startup. No such component was
deleted, and no service check was bypassed. The result is verified absence,
not a claim that a previously implemented authentication system was removed.
Fearless Revolution and the historical topic URL were also absent from this
application before the change and remain absent.

## Scope and changed files

All application changes are under `projects/HistoricalTrainerApp/`:

| File | Change |
|---|---|
| `ExternalLinks.h` | Fixed allowlist of three HTTPS links and injected launch callback; no startup request |
| `ui/MainWindow.h` | Community button handles and mock link recorder |
| `ui/MainWindow.cpp` | Community/support footer, explicit click routing to Windows, link failure message and expanded mock UI checks |
| `tests/ExternalLinksTests.cpp` | Exact URL, no automatic request, invalid control and launch result tests |
| `CMakeLists.txt` | Add standalone link test executable and mock CTest entry |
| `build_phase5.py` | Separate Release x64 output using the Phase 3 build recipe and the existing audit adapter |
| `audit_phase5.py` | Offline string, dependency, test-result and hash audit; never opens a browser or target process |
| `README.md` | Current build instructions and official link roles |
| `docs/PHASE5_CLEANUP.md` | This change record and manual startup steps |

Audit artifacts are `analysis/PHASE5_BEFORE.json` and
[analysis/PHASE5_AUDIT.json](../../../analysis/PHASE5_AUDIT.json). Build outputs
are in `build/phase5`; the package hash index is updated. Original inputs,
previous phase executables, binary evidence, archives and recovery models are
not modified.

## Removed components and references

| Item | Before | After |
|---|---|---|
| Patreon login UI | Not implemented in this app | Absent |
| Patreon OAuth/token handling and secrets | Not implemented | Absent |
| Patreon API integration | Not implemented | Absent |
| Membership/subscription gate | Not implemented | Absent |
| Authentication-gated startup | Not implemented | Absent; normal local startup retained |
| Patreon configuration, branding and resources | Not included in this target | Absent |
| Fearless Revolution app source/UI/resources/help/metadata links | No matches | Zero active references |
| Auth-specific dependencies removed | None present | Zero active dependencies |

No unrelated replacement was forced into a historical location. The new UI
has a separate **Community / support** footer. Existing game option controls,
captions, IDs and handlers retain their meaning. Window height increases by
40 pixels to accommodate the footer while preserving the original integration
layout's option rows at the default size.

## Official links

| Role | UI button | Control ID | Exact target |
|---|---|---|---|
| Creator/channel | YouTube channel | 21 | https://www.youtube.com/@mcst3rx |
| Support/donation | Support on Ko-fi | 22 | https://ko-fi.com/mcst3rx |
| Community/support | Discord community | 23 | https://discord.gg/TyVaFfSsnT |

`ExternalLinks.h` is the application source of truth. The same links appear
in the README. Only a button click requests `ShellExecuteW` with verb `open`,
the exact fixed URL and no additional command arguments. There is no startup
request, telemetry, embedded web client, browser login, redirect resolver or
page fetch. Unknown control IDs do not launch anything. Windows failures are
reported without retries or fallback destinations.

The three targets were checked in source, UTF-16 executable strings, a console
mock and the UI's actual command routing with a mocked launch callback. Tests
opened no browser. Server availability, redirects, account content and Discord
invite lifetime were not queried or asserted.

## Dependencies and remaining network capability

| Classification | Result |
|---|---|
| REQUIRED_APPLICATION_NETWORKING | 0 network client dependencies; no authentication or game-operation HTTP requests |
| EXTERNAL_LINK_OPENING_ONLY | 1 mechanism: `SHELL32.dll!ShellExecuteW`, called only on explicit link clicks |
| UNUSED_DEPENDENCY | 0 identified auth/network dependencies; none needed removal |
| HISTORICAL_EVIDENCE_ONLY | Separate original/recovery downloader/authentication records and inert layout preview; never linked/copied into this application |

Direct imports are USER32, GDI32, SHELL32, ADVAPI32, KERNEL32, MSVCP140,
VCRUNTIME140/VCRUNTIME140_1 and Windows C-runtime API-set DLLs. No WinHTTP,
WinINet, URLMon, Winsock, curl, OpenSSL or WebView dependency is imported.
`SHELL32` was already used for argument parsing and now also opens requested
links. Windows and the user's browser may have their own transitive network
dependencies; this audit does not claim otherwise or remove operating-system
components.

`OpenProcessToken`, `TOKEN_PRIVILEGES` and `AdjustTokenPrivileges` concern the
existing Windows process-security integration, not a service access token.
The option visual `token` parameter is a recovered UI color/state value. These
are retained unchanged. No authentication secret/configuration file exists in
the application target. The normal app still needs a writable location for its
local audit log and the normal Windows runtime prerequisites; these are not
online authentication requirements.

## Remaining search matches and provenance

The offline audit checks all current application files and every generated
Phase 5 artifact for `patreon`, `oauth`, `membership`, `subscription`,
`fearlessrevolution`, `Fearless Revolution` and `37516`, including ASCII and
both byte alignments of UTF-16LE binary strings. Application matches occur
only in this cleanup record and the audit script's search patterns. No match
remains in active C++/headers, compiled objects/libraries/executables, generated
UI test output or build logs.

Retained historical matches are classified by file in `PHASE5_AUDIT.json`:

- `projects/TrainerLayoutPreview/Program.cs` and `Assets/ui-layout.json` describe
  an inert historical presentation, including original service artwork and
  control names. That separate provenance viewer has no working authentication
  and is not a dependency of this runnable app. Its extracted artwork remains
  intact for recovery evidence.
- `evidence/`, `pseudocode/`, original/archive binaries and historical analysis
  may contain original URLs, client behavior, framework terminology and artwork.
  These are retained as evidence, not activated or distributed as app assets.
- `tools/finish_reports.py` uses the ordinary phrase “dictionary membership”
  in a historical hotkey-config description; it is unrelated to subscriptions.
- Audit/change logs may name removed or absent services to explain this work.

No original binary was patched, authenticated against, executed or repackaged.

## Preservation and validation

All 22 files in `projects/HistoricalTrainer/` match
`FROZEN_CORE.sha256.json`. The Phase 5 before-snapshot also proves that
AppController, process/module integration, numeric conversion, scheduler,
hotkey manager, error handling, runtime audit and `main.cpp` are unchanged.
Original launcher/archive hashes and Phase 3/4 executable hashes still match.

| Preserved feature | Evidence/result |
|---|---|
| 18/18 controls and original captions | Hidden Win32 mock UI enumerates text on all option controls |
| 18/18 hotkeys | Existing mapping/dispatcher tests and mock registration pass |
| 6/6 numeric editors | Defaults, conversion and UI integration tests pass |
| 18/18 historical option routes | All control actions use the existing dispatcher; command/flag tests pass |
| 11/11 feature hooks | Existing initialization/template/return-flow tests and frozen-source hashes pass |
| 11/11 feature restore sites | Existing restoration/order/failure tests and frozen bytes unchanged |
| 3/3 shared restore sites | Existing shared prerequisite/capture initialization and cleanup tests pass |
| Initialization/shutdown/timing | Existing control, scheduler and failure tests rerun unchanged |
| Historical quirks | REP cross-slot initialization, Laps +0x2B/+0x2C, Decrease 2 → 500 ms → 2 and Easy AI RCX/RBX preserved |

Complete Phase 3 tests: **67 console + 1 hidden mock UI = 68 passed**.
Additional audit tests: **21 passed**. New link tests: **7 passed**.
Total: **96 passed / 0 failed**. UI checks also establish that link construction
made zero launch requests and clicking all three links while disconnected did
not change trainer state or issue a memory write. Mock UI instantiated zero
Windows memory backends. The link test binary imports no browser-launch API.

Release x64 build: **PASS**, MSVC 14.51.36231, Windows SDK 10.0.26100.0,
`/std:c++17 /O2 /MD /W4 /WX`; **0 warnings / 0 errors**. The direct MSVC recipe
was executed; CMake configuration is supplied but not separately built here.

- [Application](../../../build/phase5/HistoricalTrainerApp.exe)
- [Historical static library](../../../build/phase5/HistoricalTrainer.lib)
- [Integration static library](../../../build/phase5/HistoricalTrainerIntegration.lib)
- [Build record](../../../build/phase5/build-result.json)
- [Phase 3 mock results](../../../build/phase5/mock-tests.json)
- [UI checks](../../../build/phase5/ui-smoke.json)
- [Link checks](../../../build/phase5/link-tests.json)

The executable SHA-256 is
`65e39551275da97e41487d01bb42e1284d3d02d2c7c3c9703f28d9d0d25bda36`.
All output hashes are in the audit JSON. Rebuilding can change PE/library
timestamps; frozen source hashes are the core-preservation reference.

## Standalone startup — PASS (manual user validation)

The user has completed manual validation and reported PASS for launch without
login, 18/18 visible controls, 6/6 visible numeric editors, all three official
links and disconnected shutdown, with no startup or hotkey registration errors.
This is user-reported desktop evidence, separate from the automated mock tests.
The build-bound record is `analysis/PHASE5_MANUAL_VALIDATION.json`. Phase 5 is
complete. These results do not verify game attachment or cheat behavior.

The repeatable startup procedure is retained below for future builds:

1. Close any earlier copy of the reconstructed app to avoid hotkey conflicts.
2. If desired, disconnect your network using your usual controls. No credentials,
   account, token or authentication service should be needed.
3. Launch
   `C:\Tools\Game Tools\Paid Trainers\NASCAR-25-v12.09.2025-18-Options\Recovered_Source\build\phase5\HistoricalTrainerApp.exe`.
4. Confirm the trainer UI appears immediately in **Disconnected** state, with
   18 options, six numeric inputs and the three Community / support buttons.
   Confirm there is no login, membership prompt or external page at startup.
5. Do not click Connect or trigger an option for this cleanup test. Close the
   window normally. A local `runtime-memory-<PID>.jsonl` beside the executable
   records startup and default hotkey registration results.
6. Optional, with internet available: click each community button and compare
   the requested address with the exact targets above. External site availability
   is independent of local trainer startup. Automated tests already verify the
   exact destinations without opening a browser.

Report any startup error verbatim and whether controls, editors, links and
normal close worked. Game runtime behavior is **NOT TESTED DURING PHASE 5**;
successful builds/mocks do not establish live cheat behavior or successful
restoration against a running game.
