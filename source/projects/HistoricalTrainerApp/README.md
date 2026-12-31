# HistoricalTrainerApp

Final Release x64 is available at `Recovered_Source/Final_Release/HistoricalTrainerApp.exe`. Finalization passed 104 application/mock/static/integration cases plus static evidence and artifact audits. See [final report](../../analysis/FINAL_RELEASE_REPORT.md). The user stopped further runtime diagnosis and requested release with the Work Points diagnostic crash recorded as a known caveat; no crash fix or full in-game verification is claimed.

A minimal runnable Windows x64 integration application around the **frozen historical trainer core**. It is built and mock-tested, not verified against a game. It has no launcher/downloader/authentication dependency and does not execute an original trainer binary.

The application starts disconnected, with no account, credential or web-service requirement. Normal game access starts only through Connect. Phase 5 automated checks used only hidden mock UI and console tests, with no game attachment. The user subsequently validated normal startup, controls, links and disconnected shutdown: PASS. See [Phase 5 cleanup and startup record](docs/PHASE5_CLEANUP.md).

The **Community / support** area opens these destinations only when clicked:

- [YouTube channel](https://www.youtube.com/@mcst3rx) — creator/channel.
- [Ko-fi](https://ko-fi.com/mcst3rx) — support/donation.
- [Discord](https://discord.gg/TyVaFfSsnT) — community/support.

The app delegates link opening to Windows. It does not fetch pages or contact these services at startup.

## Build

From `Recovered_Source`:

```powershell
python -B projects/HistoricalTrainerApp/build_final_release.py --test --ui-smoke
python -B projects/HistoricalTrainerApp/finalize_release.py
```

This reuses the recorded MSVC/Windows SDK recipe, includes the separate audit integration, and reruns the complete application mock suite, UI smoke test, audit/link tests and static regressions. Build outputs are under `build/final-release-x64`; packaging copies the executable and static libraries to `Final_Release`. Earlier phase binaries remain intact. Frozen-core hashes are checked before and after compilation. Console core tests have no OpenProcess/ReadProcessMemory/WriteProcessMemory/VirtualAllocEx/RegisterHotKey imports.

Alternatively open this folder in Visual Studio/CMake, or use a configured developer environment:

```powershell
cmake -S projects/HistoricalTrainerApp -B build/phase5-cmake -A x64
cmake --build build/phase5-cmake --config Release
ctest --test-dir build/phase5-cmake -C Release --output-on-failure
```

The direct compiler path was used for recorded validation. CMake files are supplied as a Windows build target; a separate CMake build was not run. CTest entries use only mock modes.

## Files and outputs

| Module | Purpose |
|---|---|
| `main.cpp`, `ui/MainWindow.*` | Plain Win32 window, 18 original-caption buttons, keys, six editors, connection/state/error controls |
| `ExternalLinks.h` | Three fixed HTTPS destinations; user-initiated Windows link opening with an injectable mock |
| `AppController.*` | Core Ports implementation, dispatcher routing, session lifecycle, install/restore journal |
| `ProcessMemory.*`, `ModuleScanner.*` | Concrete Windows APIs; kept outside the reference core |
| `HotkeyManager.*` | Default VK registration with 0x4000 no-repeat, conflicts and unregistration |
| `Scheduler.*` | Deadline queue, async scan workers, UI completion and explicit safe cancellation |
| `NumericInputAdapter.*` | Six numeric conversion paths with documented compatibility behavior |
| `ErrorHandling.*` | Failure taxonomy, journal-related status and rel32 range helper |
| `tests/` | Mock memory, fault injection, virtual-clock/core integration tests |
| `TRACEABILITY.md` | All 18 UI/hotkey/core/native evidence mappings |
| `docs/` | Numeric, scheduling, failure and remaining-uncertainty documentation |

Build artifacts: `build/phase5/HistoricalTrainerApp.exe`, `HistoricalTrainer.lib`, `HistoricalTrainerIntegration.lib`, `HistoricalTrainerMockTests.exe`, `RuntimeAuditTests.exe`, and `ExternalLinksTests.exe`. Build/test logs and JSON are alongside them. Current cleanup results are in `docs/PHASE5_CLEANUP.md`; earlier phase reports retain their original scope.

## Integration policy and limits

Production UI uses SAFE_INTEGRATION behavior. Reference-mode tests retain historical failure/timing behavior for comparison. No corrected cheat variant is supplied. REP T[1]/T[2], Laps +2B/+2C, Decrease 2→500 ms→2, Easy AI RCX/RBX, initializer order and restore order remain unchanged.

The UI is a new standard Win32 layout, not invented original styling. It uses ordinary edit controls rather than the old sliders, and a standard optional system beep rather than reconstructed WAV playback. Global keys are unregistered while editing numbers or when disabled; buttons still route through the full historical dispatcher. No custom key persistence, original login/license service, downloader or update service is integrated because the goal is the minimal local application layer.

Numeric input uses dot-decimal notation. Read `docs/NUMERIC_CONVERSION.md`, `docs/SCHEDULING.md`, `docs/FAILURE_BEHAVIOR.md` and `docs/REMAINING_UNRESOLVED.md` before interpreting fidelity. A successful build or mock flag write does not prove a cheat works, object identity is correct, a signature matches the intended game code, or cleanup succeeds in a running game.
