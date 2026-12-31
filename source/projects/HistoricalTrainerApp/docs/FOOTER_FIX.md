# Footer version-label clipping fix

**Release x64 PASS. Existing automated suite: 131 passed / 0 failed. Static audits PASS.**

Final executable: [MCST3RX-Race-Control.exe](<C:/Tools/Game Tools/Paid Trainers/NASCAR-25-v12.09.2025-18-Options/Recovered_Source/Final_Footer_Fixed_Release/MCST3RX-Race-Control.exe>).

SHA-256: `6a7578f976eaad3a5b5431118535998e6f42e294565c3f137329b9df02b6e595`.

## Exact change

One production UI constant changed in `ui/MainWindow.cpp`, MainWindow::paint(): the footer text rectangle top changed from `r.bottom - theme::px(34,dpi)` to `r.bottom - theme::px(40,dpi)`.

At the unchanged 1080 × 632 logical client size, top **598 → 592**: **6 logical pixels upward**. The left/right edges remain x927/x1064; the lower rectangle edge remains y627 (5 logical pixels above the client bottom). The available text rectangle height increases **29 → 35 logical pixels**, so the existing two lines no longer clip. Text, font, alignment and line spacing are unchanged:

```text
RACE CONTROL
1.0.0 / MCST3RX
```

The source-preservation audit proves the entire MainWindow.cpp differs by exactly that single constant substitution. No footer logo, Community label/button, separator drawing, header, artwork, panel, editor, control or routing code changed. Fixed client size and window styles remain unchanged.

## DPI validation

Native GDI DrawText measurement uses the existing Segoe UI 9-point normal font and exact two-line text. All measurements fit within the new rectangle:

| Scale | Client pixels | Text height | Available height | Bottom padding below measured text | Result |
|---|---:|---:|---:|---:|---|
| 100% | 1080 × 632 | 30 px | 35 px | 10 px | PASS |
| 150% | 1620 × 948 | 50 px | 53 px | 10 px | PASS |
| 200% | 2160 × 1264 | 64 px | 70 px | 16 px | PASS |

The native offscreen mock previews were visually inspected at all three scales: both lines fully visible, no clipping, footer remains aligned, no changes elsewhere. These are native content-DPI renders on one monitor, not live game tests.

- 100% [native preview](<C:/Tools/Game Tools/Paid Trainers/NASCAR-25-v12.09.2025-18-Options/Recovered_Source/build/native-footer-fix/ui-smoke.disconnected.96.png>).
- 150% [native preview](<C:/Tools/Game Tools/Paid Trainers/NASCAR-25-v12.09.2025-18-Options/Recovered_Source/build/native-footer-fix/ui-smoke.disconnected.144.png>).
- 200% [native preview](<C:/Tools/Game Tools/Paid Trainers/NASCAR-25-v12.09.2025-18-Options/Recovered_Source/build/native-footer-fix/ui-smoke.disconnected.192.png>).

## Regression / preservation

The existing suite passed: 67 core/integration, 1 expanded native mock UI, 21 runtime-audit, 8 link, 26 audio, 4 Stage 1 mock and 4 evidence-guard tests, total **131 / 0**. Native footer-font measurement is an additional three-DPI static layout audit.

Existing static audits passed: option documentation, frozen source/templates/restores, original input hashes, protected runtime evidence, active source/artifact/import scans, unchanged command and callback logic, baseline hashes and native window behavior. All eight theme assets, main icon and VERSIONINFO resources match the prior Final_Themed_Release byte-for-byte. The pixel-preservation artwork audit also passes; no artwork was edited for this task.

Preserved: 18/18 controls; 18/18 hotkeys; 6/6 editors; 18/18 routes; 11/11 feature hooks/restores; 3/3 shared restores. Trainer core, memory logic, audio, attachment, diagnostics, Community destinations, main icon and VERSIONINFO remain unchanged. Build warnings/errors: 0/0. No live game attachment, game-memory access or in-game verification occurred.

## Files

Modified existing file:

- projects/HistoricalTrainerApp/ui/MainWindow.cpp — one footer-top constant only.

New build/audit/documentation files:

- projects/HistoricalTrainerApp/build_footer_fix.py — existing build recipe redirected to separate native-footer-fix output.
- projects/HistoricalTrainerApp/finalize_footer_fix.py — existing audits plus exact one-value source comparison; separate packaging.
- projects/HistoricalTrainerApp/verify_footer_layout.py — GDI text measurement at three DPI levels.
- projects/HistoricalTrainerApp/docs/FOOTER_FIX.md — this report.

Task outputs: analysis/FOOTER_FIX_BASELINE pre-edit snapshot; analysis/FOOTER_FIX_REPORT.json and .md; build/native-footer-fix build outputs, logs and previews; Final_Footer_Fixed_Release package, reports, static libraries and checksums. Existing evidence-guard result output was refreshed by its unchanged test; trainer-vs-CE evidence is unchanged.

## Build / rollback

```powershell
python Recovered_Source/projects/HistoricalTrainerApp/build_footer_fix.py --test --ui-smoke
python Recovered_Source/projects/HistoricalTrainerApp/finalize_footer_fix.py
```

Final_Footer_Fixed_Release is separate. The approved Final_Themed_Release and all earlier recorded release packages remain unchanged for rollback. Compiler/toolchain and dependencies are the same as the prior release; no font, rendering framework or application dependency was added.
