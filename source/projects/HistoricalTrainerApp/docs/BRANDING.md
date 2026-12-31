# MCST3RX Race Control branding

The user-verified UI/audio release is the functional and presentation baseline. This phase updates identity and community/support presentation only. It does not execute or attach to the game.

## Changes

- `ui/MainWindow.cpp`: `create` and `build` replace both old recovery-oriented visible titles with **MCST3RX Race Control**, and set the exact subtitle **18 OPTIONS / NUMPAD HOTKEYS / LIVE VALUE EDITORS**. `build` creates four community controls from the link table and caches the supplied artwork. `layout` keeps the current groups, spacing and height; only the footer becomes four 132-pixel buttons. `drawControl` adds a 20-logical-pixel icon with 12-pixel left padding and an 8-pixel text gap. `mockSmokeTest` additionally checks branding, four exact links, footer bounds and rendered icons.
- `ui/MainWindow.h`: expands community HWND storage to four and adds UI-only icon storage/render observations. No trainer state is added.
- `ExternalLinks.h`: short labels YouTube, Ko-fi, Discord; adds GitHub at https://github.com/mcst3rx using isolated ID 8001. Existing URLs and the complete launcher implementation remain unchanged.
- `ui/CommunityIcons.h`: small UI-only cached Win32 DIBs and AlphaBlend; drawing failure is cosmetic. No resource IDs overlap functional controls. This uses pixel data, not RT_ICON/RT_GROUP_ICON resources.
- `ui/branding/CommunityPixels.h`, `ASSETS.json`, `YouTube.png`, `Kofi.png`, `Discord.png`, `GitHub.png`: generated 64×64 derivatives/provenance from the four supplied assets. The originals under assets/branding are unchanged.
- `prepare_branding_assets.cjs`: reproducible build-preparation conversion using Sharp. Preserves artwork, aspect ratio and alpha; contains each mark inside a transparent 64×64 canvas, then generates premultiplied BGRA. Supplied YouTube artwork has more inherent padding than the SVG marks. No download, tracing, recoloring or logo recreation occurs.
- `CMakeLists.txt`: keeps internal target names but sets OUTPUT_NAME to MCST3RX-Race-Control; adds native msimg32 link dependency and updates the visible unsupported-platform message.
- `build_ui_audio.py`: adds msimg32 so the existing UI/audio compilation workflow still links the updated presentation.
- `build_branding.py`: current Release entry point; reuses the existing full build/test recipe, emits MCST3RX-Race-Control.exe automatically in build/branding. Archived phase entry points retain their old output locations/names; the current deliverable and CMake Release output use the new name.
- `tests/ExternalLinksTests.cpp`: retains the seven previous checks and adds the exact GitHub destination check.
- `finalize_branding.py`: runs the existing full release audits against this build, verifies all protected baseline hashes, unchanged command/lifecycle/audio paths, exact URLs and unchanged PE icon/version resources, then packages the release and reports.
- `docs/BRANDING.md`: this implementation record.

Internal classes, namespaces, source directories, historical symbols and test identities are intentionally retained. The registered Win32 class name is internal and unchanged. Earlier reports and baseline executables retain their original names for provenance. No About/version UI existed to rename, and none was introduced. Useful technical/error messages are preserved.

## Assets and links

| Button | Supplied source | Destination |
|---|---|---|
| YouTube | assets/branding/connect-youtube.png | https://www.youtube.com/@mcst3rx |
| Ko-fi | assets/branding/connect-kofi.svg | https://ko-fi.com/mcst3rx |
| Discord | assets/branding/connect-discord.svg | https://discord.gg/TyVaFfSsnT |
| GitHub | assets/branding/connect-github.svg | https://github.com/mcst3rx |

No missing asset or URL remains. The new GitHub URL comes directly from the user. Construction/painting/startup never opens links; the existing ShellExecute callback is invoked only by the corresponding button action. UI tests use the existing mocked launcher and open no browser.

The runtime adds only MSIMG32.dll's native AlphaBlend capability. SVG conversion happens before compilation; no SVG renderer, image engine, browser, network dependency or background thread is shipped. Checked-in generated pixels make ordinary Release builds independent of Node/Sharp.

## Build and validate

From Recovered_Source:

```powershell
python -B projects/HistoricalTrainerApp/build_branding.py --test --ui-smoke
python -B projects/HistoricalTrainerApp/finalize_branding.py
```

MSVC Release x64 uses the established /O2 /MD /W4 /WX C++17 recipe. Output: MCST3RX_Race_Control_Release/MCST3RX-Race-Control.exe. Libraries are in that folder's lib directory. CMake's existing HistoricalTrainerApp target now emits MCST3RX-Race-Control.exe; target-based tests continue resolving the correct binary. No separate CMake-generator build is claimed.

If replacing supplied artwork in a future task, regenerate with Node and Sharp via `prepare_branding_assets.cjs`. Its default uses this workspace's bundled Sharp; `BRANDING_SHARP` can specify another local module path. Ordinary builds do not regenerate or modify originals.

The complete suite retains the existing 130-case coverage and adds the GitHub check, for 131 cases. Mock Win32 rendering covers 96, 144 and 192 DPI using the established offscreen test mode. The full report records actual results. Static audits compare frozen evidence, original inputs, protected source hashes, exact branding/link strings, generated artifacts, imports and original icon/version resource bytes. Full existing command/hotkey/focus/lifecycle procedures and audio callbacks are compared against the branding snapshot. Source preservation includes all core code, memory access, prerequisite13/prerequisite12, ChOfflineOnly/ChAcBoardOff, hotkeys, editor conversion, error handling, sound and Mute.

## Scope and limits

Main EXE icon and VERSIONINFO are NOT modified or implemented. RT_ICON (3), RT_GROUP_ICON (14) and RT_VERSION (16) payloads are compared against the known-good executable. Community images are ordinary read-only pixel arrays, not executable icon resources. The user can apply the requested final icon/version details later with Resource Hacker; those manual edits will change the packaged checksum.

The current dark layout/groups, status area, controls, ON/OFF/READY presentation, all 18 option routes, 18 hotkeys, six editors, 11 feature hooks/restores, three shared restores, audio and private-lobby behavior remain unchanged. The prior known-good UI/audio executable is preserved byte-for-byte for rollback.

This branded build has not been tested in-game. Verification consists of compilation, complete mocks/static audits and visual inspection of the application's own rendered mock UI. The displayed stale-pointer message in a mock preview is an existing mock-test warning, not a live-game finding. No normal game/trainer session or further diagnostic investigation was performed.
