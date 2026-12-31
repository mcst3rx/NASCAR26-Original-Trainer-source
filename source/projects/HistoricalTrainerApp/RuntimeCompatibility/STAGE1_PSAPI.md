# Stage 1 module-discovery compatibility change

The old observer successfully opened a read/query handle but then called
Toolhelp by PID twice for module discovery. Toolhelp failed with Win32 error 5
for the target. The same handle works with PSAPI. Caller and game are native
x64, non-elevated Medium integrity; the caller has a restricted token. The
later comparison outside the restricted command sandbox succeeded with both
Toolhelp snapshot flags under a normal non-elevated Medium token, for the same
PID/lifetime/module. The execution-context restriction is now demonstrated;
only the exact internal denied syscall/ACE remains untraced. No anti-cheat
explanation is asserted. See the normal-token comparison in
`analysis/PHASE4_WINDOWS_ACCESS_20260910T064202570300Z.json`.

`Stage1Psapi.h/.cpp` reuse the observer's read/query handle with
K32EnumProcessModulesEx, K32GetModuleInformation and K32GetModuleFileNameExW.
The result must match QueryFullProcessImageNameW and a live AMD64 PE header,
including SizeOfImage, before any signature search starts. Bounds, module
list sizing and Win32 failures are checked. The observer requests 0x101410:
QUERY_INFORMATION, QUERY_LIMITED_INFORMATION, VM_READ and SYNCHRONIZE.
It never requests VM_WRITE, VM_OPERATION, CREATE_THREAD or debug privilege.

The old mask 0x101010 also succeeded with PSAPI experimentally, so adding
QUERY_INFORMATION is documentation-aligned access, not a proven explanation
of the prior Toolhelp failure. Internal Windows implementation disassembly is
diagnostic evidence only; no private API or kernel patch is used by the probe.

Changed observer/build files: `Stage1Probe.cpp`, `CMakeLists.txt`,
`build_stage1_psapi.py` and this directory. Additional diagnostic scripts:
`stage1_windows_access.py`, `inspect_local_toolhelp.py`. Reporting/manual
guidance is updated outside the historical core.

Build: `python projects/HistoricalTrainerApp/build_stage1_psapi.py` from
Recovered_Source. Requires the preserved Phase 4 objects/libraries and the
configured local MSVC/SDK. Output: `build/phase4-stage1-psapi/Stage1Probe.exe`.
The build script runs four synthetic scenarios without creating a Windows
process-memory backend. Recorded build: PASS, four scenarios PASS, followed
by a separate live read-only run with 14/14 AOB and source-byte checks PASS.

Scope is the Stage 1 observer only. The normal application's ModuleScanner
and manually validated Phase 5 executable were not changed. The frozen
22-file historical core remains byte-identical to its manifest. No recovered
signatures, instructions, timings, restore order or known quirks changed.

See [current report](../../../analysis/PHASE4_RUNTIME_LOG.md) and
[raw live evidence](../../../analysis/PHASE4_STAGE1_PSAPI_LIVE_20260910.jsonl).
The scan validates current source locations, not any option's runtime effect.
