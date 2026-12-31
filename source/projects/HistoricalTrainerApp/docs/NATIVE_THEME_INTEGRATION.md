# Native theme integration — MCST3RX Race Control

Release x64 **PASS**. Full automated suite **131 passed / 0 failed**. Static audits **PASS**. Presentation-only implementation; no game attachment, game-memory access, browser launch or in-game test was performed.

Final executable: [Themed_Release/MCST3RX-Race-Control.exe](<C:/Tools/Game Tools/Paid Trainers/NASCAR-25-v12.09.2025-18-Options/Recovered_Source/Themed_Release/MCST3RX-Race-Control.exe>)

SHA-256: `a4258e66e99ed98001e87d01c8bca97115042fdb4bf2b0d7a32855a63b3210ce`

The previous `Final_Polished_Release` and its entire recorded rollback manifest remain unchanged. The user's known-good runtime baseline is preserved as the baseline; these mock tests add no new in-game verification.

## References and assets

Authoritative visual reference: [MCST3RX-Race-Control-UI-Kit/reference/race-control-theme-final-game-neutral.png](<C:/Tools/Game Tools/Paid Trainers/NASCAR-25-v12.09.2025-18-Options/Recovered_Source/build/Design References/MCST3RX-Race-Control-UI-Kit/reference/race-control-theme-final-game-neutral.png>).

Also consulted: `CODEX_HANDOFF.md`, `DESIGN_SPEC.md`, and `renderer/index.html` in that kit. The original NASCAR-specific reference was not used as output artwork.

**Supplied asset conflict:** `renderer/assets/artwork/racing-header.webp` contains prominent NASCAR 25 text. It was inspected and excluded. The game-neutral racing image actually embedded is a build-time crop of the authoritative final PNG, rectangle `(606,42,761,151)`, with coordinates expressed as x/y/width/height. The user-facing header contains no NASCAR 25 or year-specific game branding. No replacement artwork was downloaded or generated.

| Resource | ID | Source / conversion | Stored pixels |
|---|---:|---|---:|
| RacingHeader.bgra | 9101 | Approved PNG crop above, alpha-faded horizontal edges | 1140 × 224 |
| HeaderLogo.bgra | 9102 | Approved PNG crop (43,60,551,91) | 780 × 129 |
| FooterLogo.bgra | 9103 | Approved PNG crop (30,905,204,40) | 260 × 51 |
| Section0.bgra | 9104 | Renderer SVG symbol i-trophy; Career | 48 × 48 |
| Section1.bgra | 9105 | Renderer SVG symbol i-wrench; Vehicle Condition | 48 × 48 |
| Section2.bgra | 9106 | Renderer SVG symbol i-wheel; Handling | 48 × 48 |
| Section3.bgra | 9107 | Renderer SVG symbol i-timer; Race Timing | 48 × 48 |
| Section4.bgra | 9108 | Renderer SVG symbol i-users; Opponents | 48 × 48 |

`build_theme_assets.py` invokes build-time Node/Sharp conversion via `build_theme_assets.js`. Lanczos3 resize produces premultiplied BGRA with an eight-byte width/height header. `resources/generated/ASSETS.json` records exact source/output hashes and crops. `ThemeAssets.rc` embeds RCDATA; `ThemeAssets.h` loads and caches DIB sections and uses existing native AlphaBlend support. Only build tooling needs Node/Sharp; no runtime SVG, web, image-engine or new UI-framework dependency was added. Build tooling supports `MCST3RX_NODE` and `MCST3RX_SHARP` overrides for different installations.

Existing community pixels in `ui/branding/CommunityPixels.h` remain byte-identical. Their supplied source assets remain connect-youtube.png, connect-kofi.svg, connect-discord.svg and connect-github.svg. The main executable icon is separate and unchanged.

## Native presentation changes

- Main header: owner-drawn logo asset over a header-only racing crop, live subtitle and right-hand racing tagline. Racing artwork never appears behind feature panels.
- Panels: native GDI navy fills, thin blue outlines, rounded corners and short cyan heading accents. Five decorative icons appear beside live section headings.
- Feature rows: all original option numbers, captions and hotkeys retained; uniform 28-logical-pixel rows in the same five groups. State indicators are 52 × 22 logical pixels; OFF uses dark pills, ON uses teal, and READY/SENT keeps the existing real state text with blue action treatment.
- Connect: cyan/teal primary fill when enabled, native disabled treatment when unavailable. Disconnect / restore remains a dark secondary button. Existing native focus and press feedback retained.
- Editors: all six native EDIT controls retained, with dark fill, parent-drawn blue outline and brighter native-focus outline. No spinner or numeric-conversion behavior was added. Existing command IDs, validation and EN_CHANGE/EN_SETFOCUS/EN_KILLFOCUS paths are unchanged.
- Mute / Global hotkeys: native BS_AUTOCHECKBOX controls retained; only painting is subclassed. All input and check-state messages forward to the original Windows procedure. Central audio/mute handling is unchanged.
- Status: existing controller state drives live text and the colored indicator. Ready uses cyan/green; disconnected uses red/pink. No new simulated state logic exists in the application.
- Footer: existing four platform icons/buttons with compact pill treatment, MCST3RX wordmark at left, Community / support text and compact version/brand text at right.
- Compact single-line status and editor instructions remain. Full status details and internal runtime audit logging are preserved; no multiline debug box was added.

`command()`, `configureHotkeys()`, `refresh()`, controller construction and all option/editor/hotkey/audio callbacks are compared against the prior baseline. All trainer and integration implementation files outside the presentation/build-resource allowlist remain hash-identical. No prerequisite12(), prerequisite13(), ChAcBoardOff or ChOfflineOnly code changed.

## Visual comparison

| Area | Classification | Result / difference |
|---|---|---|
| Header | ADAPTED FOR WIN32 | Same approved car artwork, cropped into the fixed native header; no game-specific lettering. Shorter header and flatter fade preserve client size. |
| Logo | MATCHED CLOSELY | Exact approved metallic/cyan wordmark crops; live window/header accessible text remains. Raster source bounds may be faintly visible. |
| Colors | MATCHED CLOSELY | Kit tokens: background #070f17, panels #0d1923, fields #05090e, text #e8f3fc, secondary #a5c1d3, border #233d50, cyan #22c2ff, success #00ddc3, red #ff395c and READY #0867b2. |
| Panel treatment | ADAPTED FOR WIN32 | Grouping, thin outlines, rounded corners and heading accents match the language; flat GDI fills replace reference glows/gradients. |
| Section icons | ADAPTED FOR WIN32 | Five relevant kit SVG-derived icons embedded as crisp raster resources; outline treatment differs from the larger shaded reference glyphs. |
| Buttons | ADAPTED FOR WIN32 | Pills, blue action states, cyan Connect, dark secondary controls and focus/press feedback. Native static state badges remain indicators; existing feature-caption buttons remain the activation targets. No routing change. |
| Editors | ADAPTED FOR WIN32 | Native dark EDIT fields and accent focus borders; no decorative spinner arrows or prototype validation logic. |
| Status / checkboxes | MATCHED CLOSELY | Colored indicator/text and cyan checked boxes; real controller/native checkbox state only. |
| Spacing | ADAPTED FOR WIN32 | Same hierarchy and group order compressed into the retained 1080 × 632 logical client with the existing instruction/status lines. |
| Footer | MATCHED CLOSELY | Left wordmark, compact community label and four original platform links, right compact branding. Native fonts/widths differ slightly. |
| Overall hierarchy | ADAPTED FOR WIN32 | Branded racing header, status/action bar, two-column groups and footer retained. No pixel-perfect equivalence claimed. |

Intentionally omitted: browser/demo labels, simulated counts/state, Reset demo, runtime renderer, animation/glow engine, decorative numeric spinners, and reference-only Connect/restore glyphs. Existing native action targets and established trainer behavior take precedence over decorative screenshot controls.

## DPI / window validation

| Scale | Client pixels | Expected outer pixels on this Windows system | Result |
|---|---:|---:|---|
| 100% / 96 DPI | 1080 × 632 | 1096 × 671 | PASS — native connected/disconnected renders inspected |
| 150% / 144 DPI | 1620 × 948 | 1642 × 1004 | PASS — native connected/disconnected renders inspected |
| 200% / 192 DPI | 2160 × 1264 | 2186 × 1335 | PASS — native connected/disconnected renders inspected |

The logical client remains **1080 × 632**. Existing WS_CAPTION, WS_SYSMENU, WS_MINIMIZEBOX and WS_CLIPCHILDREN remain. WS_THICKFRAME and WS_MAXIMIZEBOX remain absent. Mock native-window checks pass for fixed tracking bounds, blocked maximize/double-click maximize, minimize/restore, movement and close. No resizing or maximize support was reintroduced.

All option controls are contained in exactly one group; editor fields and footer links remain aligned and visible. Visual inspection found no clipped functional labels, overlapping controls or missing footer elements at the three scales. Section/platform icons remain readable. The finite-resolution header crops are somewhat softer at 200% than vector/native text; they are not advertised as resolution-independent.

These are real native WM_PRINTCLIENT/GDI captures from the app's existing **mock-only** mode. DPI content sizing is varied on one monitor, not a claim of physically moving the live app between three monitors. Screenshots contain no desktop/game capture. They may show a captured-pointer warning created by mock action coverage; it is not a new live fault. At high scaling the monitor must have enough usable desktop space for the fixed outer dimensions; the application was not enlarged logically.

- 100%: [Connected native capture](<C:/Tools/Game Tools/Paid Trainers/NASCAR-25-v12.09.2025-18-Options/Recovered_Source/build/native-theme/ui-smoke.96.png>) · [Disconnected native capture](<C:/Tools/Game Tools/Paid Trainers/NASCAR-25-v12.09.2025-18-Options/Recovered_Source/build/native-theme/ui-smoke.disconnected.96.png>).
- 150%: [Connected native capture](<C:/Tools/Game Tools/Paid Trainers/NASCAR-25-v12.09.2025-18-Options/Recovered_Source/build/native-theme/ui-smoke.144.png>) · [Disconnected native capture](<C:/Tools/Game Tools/Paid Trainers/NASCAR-25-v12.09.2025-18-Options/Recovered_Source/build/native-theme/ui-smoke.disconnected.144.png>).
- 200%: [Connected native capture](<C:/Tools/Game Tools/Paid Trainers/NASCAR-25-v12.09.2025-18-Options/Recovered_Source/build/native-theme/ui-smoke.192.png>) · [Disconnected native capture](<C:/Tools/Game Tools/Paid Trainers/NASCAR-25-v12.09.2025-18-Options/Recovered_Source/build/native-theme/ui-smoke.disconnected.192.png>).

## Build and regression validation

Compiler: `C:\Program Files\Microsoft Visual Studio\18\Community\VC\Tools\MSVC\14.51.36231\bin\Hostx64\x64\cl.exe`. Configuration: **Release x64 /O2 /MD /W4 /WX C++17**. Existing MSVC Release recipe, /O2 /MD /W4 /WX /utf-8, Windows x64. **0 compiler/linker warnings, 0 errors**. CMake wiring was updated to generate presentation resources; the tested build was the existing direct MSVC workflow through `build_theme.py`, not a separate CMake configure/build run.

| Suite | Passed | Failed |
|---|---:|---:|
| Core / integration | 67 | 0 |
| Expanded native mock UI | 1 | 0 |
| Runtime audit | 21 | 0 |
| External links | 8 | 0 |
| Audio feedback | 26 | 0 |
| Stage 1 read-only MOCK modes | 4 | 0 |
| Evidence guards | 4 | 0 |
| Total | 131 | 0 |

The UI test covers all 18 click/hotkey action pairs, six initial editor values, focus hotkey suspension, default Mute, unmute/remute, native checkbox BM_CLICK behavior and global-hotkey registration changes, three DPI layouts, all eight theme assets and four platform icons drawn, mock disconnected startup/shutdown, and all four mocked link launches. Audio tests include failed actions, mute/unmute and cosmetic audio failures. No actual sound or external browser was launched by mocks.

Static audits passed: option documentation; frozen-source/template evidence (12 templates including capture, 14 total restore sites); protected runtime evidence; 22-file canonical frozen-core hashes; original input hashes; active application/artifact strings; imports; functional handler/callback comparisons; 162-file pre-theme preservation manifest with five explicitly permitted presentation/build file changes; RCDATA payload/source hashes; unchanged icon and VERSIONINFO PE resources. Compiler/build/test/audit logs are retained in `build/native-theme/logs`.

| Preserved baseline | Count / status |
|---|---|
| Feature controls | 18/18 |
| Default hotkeys | 18/18 |
| Numeric editors | 6/6 |
| Historical option routes | 18/18 |
| Feature hooks / restore paths | 11/11 each |
| Shared restores | 3/3 |
| Frozen core and application memory/controller/scheduler/error logic | UNCHANGED |
| Audio feedback / Mute semantics | UNCHANGED |
| Trainer-vs-CE diagnostic code/evidence | UNCHANGED |
| Multiplayer/session/prerequisite behavior | UNCHANGED |
| Previous Final_Polished_Release | UNCHANGED |

## External links and Windows resources

All four destinations and existing launcher implementation remain byte-identical, and mocked launches match exactly:

- YouTube: https://www.youtube.com/@mcst3rx
- Ko-fi: https://ko-fi.com/mcst3rx
- Discord: https://discord.gg/TyVaFfSsnT
- GitHub: https://github.com/mcst3rx

No active authentication or old community-service integration remains. No networking library was added. External link opening still uses ShellExecuteW only on user request.

Application icon: unchanged `resources/MCST3RX-Race-Control.ico`, ID **9001**, sizes **16, 20, 24, 32, 40, 48, 64, 96, 128, 256** pixels. Main icon/group resources and VERSIONINFO are byte-identical to the previous polished EXE; only new presentation RCDATA was added. Native large/small window icon handles load successfully. Explorer/taskbar desktop rendering was not separately inspected during this task.

VERSIONINFO in `resources/Application.rc` remains:

| Windows Details | Value |
|---|---|
| File description | MCST3RX Race Control |
| Product name | MCST3RX Race Control |
| File version | 1.0.0.0 |
| Product version | 1.0.0 |
| Internal name | MCST3RXRaceControl |
| Original filename | MCST3RX-Race-Control.exe |
| Company name | MCST3RX |
| Copyright | Copyright © 2026 MCST3RX |

## Exact source/resource/build files changed or added

The first five paths below are modified existing files; the remaining paths are newly added. Paths are relative to `Recovered_Source`. MainWindow changes are confined to presentation, layout and mock presentation checks; its functional dispatcher, callback and lifecycle portions remain preserved.

- `projects/HistoricalTrainerApp/CMakeLists.txt`
- `projects/HistoricalTrainerApp/resources/Application.rc`
- `projects/HistoricalTrainerApp/ui/MainWindow.cpp`
- `projects/HistoricalTrainerApp/ui/MainWindow.h`
- `projects/HistoricalTrainerApp/ui/Theme.h`
- `projects/HistoricalTrainerApp/build_theme.py`
- `projects/HistoricalTrainerApp/build_theme_assets.js`
- `projects/HistoricalTrainerApp/build_theme_assets.py`
- `projects/HistoricalTrainerApp/finalize_theme.py`
- `projects/HistoricalTrainerApp/resources/generated/ASSETS.json`
- `projects/HistoricalTrainerApp/resources/generated/FooterLogo.bgra`
- `projects/HistoricalTrainerApp/resources/generated/HeaderLogo.bgra`
- `projects/HistoricalTrainerApp/resources/generated/RacingHeader.bgra`
- `projects/HistoricalTrainerApp/resources/generated/Section0.bgra`
- `projects/HistoricalTrainerApp/resources/generated/Section1.bgra`
- `projects/HistoricalTrainerApp/resources/generated/Section2.bgra`
- `projects/HistoricalTrainerApp/resources/generated/Section3.bgra`
- `projects/HistoricalTrainerApp/resources/generated/Section4.bgra`
- `projects/HistoricalTrainerApp/resources/generated/ThemeAssets.rc`
- `projects/HistoricalTrainerApp/ui/ThemeAssets.h`
- `projects/HistoricalTrainerApp/docs/NATIVE_THEME_INTEGRATION.md`

Additional task outputs: `analysis/NATIVE_THEME_BASELINE/` (pre-edit manifest/source snapshots), `analysis/NATIVE_THEME_REPORT.json`, `analysis/NATIVE_THEME_REPORT.md`, `build/native-theme/` (build outputs, mock logs and six DPI captures), and `Themed_Release/` (EXE, two static libraries, reports and SHA256SUMS). Existing evidence-guard validation output was refreshed by its existing test; `analysis/ACTIVATION_VS_CE/` was untouched.

## Build / rollback

From the workspace root:

```powershell
python Recovered_Source/projects/HistoricalTrainerApp/build_theme.py --test --ui-smoke
python Recovered_Source/projects/HistoricalTrainerApp/finalize_theme.py
```

Build assets need Python, Node and Sharp at build time; use the two MCST3RX build environment overrides above when needed. Runtime remains the existing native Windows x64 app with the Visual C++ runtime requirement. No SVG/image/browser runtime is deployed.

Separate package: `C:\Tools\Game Tools\Paid Trainers\NASCAR-25-v12.09.2025-18-Options\Recovered_Source\Themed_Release`. Static libraries are under `Themed_Release/lib`. To roll back, use the untouched prior `Final_Polished_Release` executable. No known-good release was overwritten.

No offline, online, session-splitting or game-semantic behavior was tested or changed by this task. Existing user-reported functionality remains the regression baseline. Native mock/static success establishes presentation and preservation checks, not new in-game verification.
