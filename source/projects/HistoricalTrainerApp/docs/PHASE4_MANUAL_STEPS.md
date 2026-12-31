# Phase 4 manual checks

**STOP — 2026-09-10 neutral execution failed with a user-confirmed game crash during the Work Points group. Keep the game closed; no further live testing pending diagnosis.** Fresh Stage 1 passed on restarted PID 16004. First two neutral groups restored; failed-group restoration is unverified. See [current failure report](../../../analysis/PHASE4_RUNTIME_LOG.md). Instructions below are reference material only.

Computer-use access is not required. These observations complete the checks
that the automated/mock runs cannot establish. No game effect is confirmed yet.

Current status: the user completed the Phase 5 application's startup checks
successfully. The original Stage 1 Toolhelp attempt failed with Windows error 5.
The corrected read-only PSAPI probe subsequently passed module discovery,
all 14 unique live signatures and all 14 expected-source-byte comparisons.
No hooks or game-memory writes were performed by these Stage 1 runs. See
[the recorded result](../../../analysis/PHASE4_RUNTIME_LOG.md).

Subsequently authorized Stage 2/3 install/readback/restore testing passed for
three shared sites and eleven individual feature hooks. All fourteen final
source-byte comparisons matched. Target threads were paused during those
transactions; no hook execution, player capture or option behavior is verified.
The user subsequently authorized neutral execution and conditional option testing. The neutral gate failed, so the condition for functional tests was not satisfied. No option was activated.

Do not repeat startup validation for the already validated build. The steps
below remain a reference for a future changed build or permitted test context.
The user authorized normal Windows API diagnosis. The corrected Stage 1
observer uses PSAPI on its read/query handle. No elevation, token changes or
protection changes were needed. The normal Phase 5 application is unchanged.

## A. Normal application startup — no attachment

1. Keep NASCAR 25 in your permitted offline/local session; leave multiplayer,
   ranked and networked gameplay inactive.
2. Launch this newly built application yourself:
   `C:\Tools\Game Tools\Paid Trainers\NASCAR-25-v12.09.2025-18-Options\Recovered_Source\build\phase5\HistoricalTrainerApp.exe`
3. Do **not** click Connect or activate an option. The application starts
   disconnected. Confirm its title is “NASCAR 25 — Recovered Trainer Integration”.
4. Confirm 18 numbered option buttons and six numeric inputs are visible.
   Buttons being disabled while disconnected is expected. Check the original
   captions/hotkey labels against `projects/HistoricalTrainerApp/TRACEABILITY.md`.
5. Record the displayed status and any hotkey conflict/error. There should be
   a `runtime-memory-<PID>.jsonl` file beside the application, containing a
   `session_start` record, 18 successful `hotkey_registration` records and
   `UI_ready`. Do not focus a numeric input during this registration check:
   focus intentionally suspends hotkeys until you leave the field.
6. Click **Disconnect / restore** while still disconnected, then close the
   application normally. Confirm it closes without an error. This verifies
   disconnected shutdown only; it does not verify restoration of installed hooks.
7. Report the results using the template below and retain the JSONL file.

The following PowerShell reads only the new application's log files:

```powershell
$phase4Build = 'C:\Tools\Game Tools\Paid Trainers\NASCAR-25-v12.09.2025-18-Options\Recovered_Source\build\phase5'
Get-ChildItem -LiteralPath $phase4Build -Filter 'runtime-memory-*.jsonl' |
    ForEach-Object { Get-Content -LiteralPath $_.FullName }
```

## B. Optional manual Stage 1 read-only probe

After A passes, with the app closed and the game still in the authorized
offline/local session, you can run this diagnostic. It will open the target
for read/query access, scan signatures and close its handle. It does not patch,
allocate, change protections, request debug privileges or initialize features.
If opening/reading is denied, retain the report and stop for Windows/API
diagnosis; an access error alone does not establish process protection.

```powershell
$phase4Build = 'C:\Tools\Game Tools\Paid Trainers\NASCAR-25-v12.09.2025-18-Options\Recovered_Source\build\phase4-stage1-psapi'
$phase4Attempt = 'PHASE4_STAGE1_' + [DateTime]::UtcNow.ToString('yyyyMMddTHHmmssfffZ') + '_' + [Guid]::NewGuid().ToString('N')
$phase4Log = Join-Path 'C:\Tools\Game Tools\Paid Trainers\NASCAR-25-v12.09.2025-18-Options\Recovered_Source\analysis' ($phase4Attempt + '.jsonl')
& (Join-Path $phase4Build 'Stage1Probe.exe') --live-read-only $phase4Log
$phase4Exit = $LASTEXITCODE
Write-Output "Stage 1 exit code: $phase4Exit"
```

Exit 0 means unique signatures and matching source bytes, with the process
alive at completion. Exit 3 means at least one signature classification failed
or the process exited at the end. Exit 4 means discovery/open/module/read/log
processing stopped on an error. Exit 2 means invalid arguments or output could
not be opened. None of these exit codes demonstrate successful hook execution.

Record the target file identity using the `target_file.path` emitted by that
probe (no guessed executable path):

```powershell
$phase4Records = Get-Content -LiteralPath $phase4Log | ForEach-Object { $_ | ConvertFrom-Json }
$phase4Target = ($phase4Records | Where-Object event -eq 'target_file' | Select-Object -First 1).path
if ($phase4Target) {
    $phase4File = Get-Item -LiteralPath $phase4Target
    [pscustomobject]@{
        Path = $phase4File.FullName
        FileVersion = $phase4File.VersionInfo.FileVersion
        ProductVersion = $phase4File.VersionInfo.ProductVersion
        SHA256 = (Get-FileHash -LiteralPath $phase4Target -Algorithm SHA256).Hash
    } | ConvertTo-Json | Set-Content -LiteralPath ([IO.Path]::ChangeExtension($phase4Log, '.identity.json')) -Encoding UTF8
}
```

Retain the uniquely named attempt log and its identity JSON for review. This
keeps the existing failed attempt and target-identity evidence intact instead
of overwriting them. Do not rerun the preparation-only report generator to
replace live results with an untested report.
Do not proceed to hooks or option testing from this Stage 1-only instruction.
Shared prerequisite semantics remain unverified, and later stages require
explicit authorization and allocation/rel32/original-byte/restore gates.

## Report template

```text
Normal application startup: PASS / issue and exact error
18 option controls visible: YES / issue
6 numeric inputs visible: YES / issue
Initial status:
Default hotkey registrations: __/18 succeeded (from JSONL)
Normal session JSONL path:
Disconnected shutdown and normal close: PASS / issue
Offline/local game session still active: YES / NO
Read-only live Stage 1 probe performed: YES / NO
If performed, exit code and live JSONL path:
Target identity JSON path, if captured:
No option activated and no hook installed: YES / explain
```

## Automated checks already completed

Release x64 build passed with zero warnings/errors. All 93 console/mock/UI
tests passed. The frozen 22-file core and original executable/archive hashes
are unchanged. The four Stage 1 mock scenarios are separate synthetic evidence;
their addresses and classifications are not live game results. The corrected
PSAPI probe separately passed a Release x64 build and four mock scenarios
before its successful live Stage 1 run. That live run is recorded separately.
