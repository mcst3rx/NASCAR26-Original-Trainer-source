# UI redesign and feature sound feedback

The current pre-redesign Release x64 executable is the user-confirmed working baseline, including the completed private-lobby task. This phase changes presentation only. No live attachment, game-memory writes, functional option tests or diagnostic retry was performed.

## Inspection and implementation

The existing framework is native Win32. `main.cpp` creates `ui/MainWindow`; standard buttons, edits, labels and checkboxes previously formed one long list with the default Windows font/colors. Existing status text displayed the controller state and latest error. Mute and global-hotkey checkboxes were already present, both initially checked. UI option IDs 100–117 call `AppController::dispatch(number)`. WM_HOTKEY calls `AppController::hotkeyMessage(id)`, which reaches that same historical dispatcher. Six edit IDs 200–205 retain their form-field mapping and focus behavior. These routes remain unchanged.

The plan was presented before implementation: retain Win32 and all IDs/routes; add two dark columns, five groups, DPI-scaled Segoe UI, explicit state badges and a clearer status area; replace the existing MessageBeep presentation callback with asynchronous high/low tones. No logo, icon or application-name change was introduced.

Groups are Career (1–3), Vehicle Condition (4–9), Handling (10, 11, 15–17), Race Timing (12, 13, 18), and Opponents (14). All original captions and hotkey labels come directly from the unchanged evidence tables. Numeric fields sit alongside their associated features. Toggle states say ON/OFF; momentary commands say SENT/READY. The latter represents the existing controller's command status, not a new claim that the game consumed or reset the command. Status/error details remain visible. Initial window sizing uses the primary monitor work area; a minimum 1040×650 logical client area keeps controls accessible. Displays with less usable space than that minimum may require a lower scaling setting or larger display. The original YouTube, Ko-fi and Discord links are retained.

## Exact source changes and functions

| File under projects/HistoricalTrainerApp | Functions/components changed | Purpose |
|---|---|---|
| `main.cpp` | `wWinMain` | Request per-monitor DPI awareness before creating the existing window. No startup/attachment logic change. |
| `ui/MainWindow.h` | presentation resources and helper declarations | Fonts, brushes, group panels, sound sink and mock-only preview/test state. |
| `ui/MainWindow.cpp` | destructor, `create`, `build`, `fonts`, `layout`, `paint`, `drawControl`, `refresh`, `procedure` | Native dark presentation, typography, grouped controls, explicit state badges, connection label, DPI handling; replace the existing beep sink. WM_COMMAND/WM_HOTKEY paths and the full command/hotkey-focus handlers are preserved verbatim. |
| `ui/MainWindow.cpp` | `mockSmokeTest`, `saveMockPreview` | Expand existing mock UI test with actual click/hotkey parity, mute checks, three DPI layouts and rendering the application's own offscreen mock controls. Never captures the desktop or opens a real process. |
| `ui/Theme.h` (new) | palette, `px` | Shared colors and logical-pixel scaling. |
| `ui/SoundFeedback.h` (new) | constructor, `confirmed` | One noexcept cosmetic sink; suppresses playback failures/exceptions. No second mute state. |
| `ui/SoundFeedback.cpp` (new) | `tone`, `playFeedbackTone`, `stopFeedbackTone` | Two small persistent PCM buffers, asynchronous Windows playback, shutdown cleanup. |
| `tests/SoundFeedbackTests.cpp` (new) | fixture, 26 tests | All 18 route/command sequences plus mute/failure/edge cases, entirely mocked. |
| `CMakeLists.txt` | app sources/libraries and new test target | Compile audio presentation, link Winmm/UxTheme/Dwmapi, register SoundFeedbackTests. |
| `build_ui_audio.py` (new) | build recipe adapter | Reuse the existing Release x64 recipe in a separate output folder, extend it with presentation code and tests. |
| `finalize_ui_audio.py` (new) | preservation/audit/package script | Run existing release audits against the new output, add baseline/hash/route/audio checks, package separately. |
| `docs/UI_AUDIO.md` (new) | this document | Scope, implementation, validation and limitations. |

Generated outputs are under `build/ui-audio`, `analysis/UI_AUDIO_REPORT.{md,json}` and `UI_Audio_Release`. The original baseline snapshot is `analysis/UI_AUDIO_BASELINE`; its executable and source copies are not overwritten. The exact changed-file list is also recorded in the report JSON.

## Sound and Mute

The unchanged historical dispatcher emits `playOptionBeep` after its successful flag/command write and visual update. The unchanged SafeIntegration memory adapter verifies the write/readback and throws on failure before that callback. The existing core Mute flag suppresses the callback. The new UI sink only consumes this already-gated event.

`PlaySoundW` uses `SND_MEMORY | SND_ASYNC | SND_NODEFAULT`: a 90 ms 1040 Hz enable/action tone or 620 Hz disable tone, mono 24 kHz PCM16 with a smooth amplitude envelope. Buffers are generated once on first use and retained for asynchronous playback. Audio adds no polling loop, owned worker thread, external engine, file download or networking. Windows may use its own audio implementation threads. The existing 15 ms UI scheduler timer is unchanged.

Mute remains checked by default and continues using `AppController::setMute`; unchecking enables feedback, checking suppresses future cues. There is no second persisted mute preference. A tone already started can finish within its 90 ms duration. Playback failure, missing audio devices, a false API return or an exception does not prevent feature operations. Rapid actions can replace an earlier still-playing tone; sounds are not queued and never delay routing.

Toggle options issue one high cue on successful enable and one low cue on successful disable, whether clicked or invoked by hotkey. Pulse options keep their existing single successful-action cue. No extra completion/disable cue is invented: notably Decrease Lap Time still writes 2, waits nominally 500 ms, then writes 2. Resetting UI state during shutdown does not manufacture a successful option-disable sound. Invalid live numeric edits use the existing error handling and do not create audio events; a numeric update and a successful flag toggle remain separate operations.

## Preservation and validation

All 22 frozen core files must match `FROZEN_CORE.sha256.json`. Every pre-existing file outside the four presentation/build files allowed above must match the task snapshot. This includes controller, memory, scanner, scheduler, numeric conversion, errors, hotkeys, compatibility code, evidence and previous tests. The old known-good executable remains byte-identical in `Final_Release`.

The complete existing 104-case application suite remains mandatory, including core/integration, runtime-audit mocks, links, Stage 1 mocks and evidence guards. Twenty-six sound/route tests extend that to 130. The Win32 mock test now additionally checks all 18 actual WM_COMMAND/WM_HOTKEY routes and states, six editor values/bounds, mute/unmute and 96/144/192 DPI layouts. Preview rendering operates only on the application's own mock window, positioned offscreen without activation; it is not desktop automation. The test sink records sound requests rather than playing audio.

Existing static option-documentation and frozen-source audits run unchanged. The final-release source/artifact/import audit is redirected to this output and extended to include the new presentation units; its original source file remains unchanged. Earlier phase-specific scripts with obsolete build paths/baselines are not treated as the current release entry point. Original inputs and preserved evidence remain hash-checked. No active auth or old community-site strings are allowed in linked source or generated code artifacts. The new imports are Windows audio/theme/window-decoration libraries; external link opening remains the only application-related networking interaction.

Required preserved totals: 18 controls, 18 default hotkeys, six editors, 18 historical routes, 11 feature hooks/restores and three shared restores. Original initialization/shutdown order, historical quirks and existing private-lobby behavior are unchanged. See `analysis/UI_AUDIO_REPORT.json` for actual results, compiler, hashes, counts and exact files changed.

## Rebuild and package

From Recovered_Source:

```powershell
python -B projects/HistoricalTrainerApp/build_ui_audio.py --test --ui-smoke
python -B projects/HistoricalTrainerApp/finalize_ui_audio.py
```

The script uses installed MSVC x64 with Release `/O2 /MD /W4 /WX`, C++17 and the installed Windows SDK. App: `UI_Audio_Release/HistoricalTrainerApp.exe`. Static libraries: `UI_Audio_Release/lib`. CMake also includes the app and SoundFeedbackTests target. This phase verifies the direct MSVC build recipe; a separate CMake-generator build is not claimed.

## Manual presentation checks and limitations

The redesigned build has not been tested in-game. The user's successful prior in-game baseline is accepted; this phase does not reopen the cancelled diagnostic investigation.

1. Launch the new UI_Audio_Release executable. Confirm the original identity, 18 feature controls, six inputs and five groups are readable at your normal Windows scaling.
2. Check ON/OFF and SENT/READY text, unchanged hotkey labels, status/error area and exact community links. Mute and global hotkeys should initially be checked.
3. In your normal authorized test session, uncheck Mute and toggle a reversible feature once on/off. Confirm a short higher/lower tone respectively; repeat with its existing hotkey.
4. Check Mute and repeat: no new feedback cues. Uncheck to restore feedback. Confirm your audio device and volume suit the short tones.
5. Disconnect/restore and close using the existing workflow.

These are optional user validation steps, not actions performed by the agent. Audio audibility and personal pitch/volume preference require listening. Classic checkbox/edit/scrollbar chrome can still follow Windows system styling. Standard native controls retain keyboard focus and dialog navigation. No animation or continuous audio processing is added. Full game verification is not inferred from build or mock success.
