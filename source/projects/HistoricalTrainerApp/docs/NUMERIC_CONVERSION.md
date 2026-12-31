# M1 — Numeric conversion

`NumericInputAdapter.h/.cpp` is a compatibility wrapper outside the frozen core. It supplies all six editor paths. **Count unit: complete editor paths — 0 EXACT, 6 APPROXIMATED, 0 unimplemented/UNRESOLVED.** Exact widths/offsets/defaults within those paths do not make all CLR culture/error behavior exact.

Evidence was read from retained `pseudocode/trainer/14000fb00_WriteMemory.cpp.txt`, `140036b60_MoveNext.cpp.txt`, initializer bodies and `evidence/trainer/configuration.json`; binary recovery was not repeated.

## Native boundary

- The int branch calls signed `TryParseBinaryIntegerStyle` with style 7 and current number information, throws a format or Int32 overflow exception, and calls the four-byte `GetBytes` path. Null int input maps to zero. No float-to-int conversion/truncation is shown.
- The float branch rejects a null argument, parses binary32 with style 0xE7 using a cached provider or current information, formats using current information, reparses, then calls the four-byte single `GetBytes` path. Exact effective provider/culture and all CLR edge outcomes are not established by these callers alone.
- Grip strips `%`, parses to single, divides by the recovered single 100.0 constant, formats, then passes through the float writer. Temperature strips `°C` before the writer. The core still makes the original positive-T and flag==1 checks; int editors skip empty strings in the update loop.
- All six paths write **four bytes to trainer allocation**, not necessarily four bytes to game data. Money/work/REP/laps injections copy eight bytes. The adapter does not sign-extend or overwrite the remaining four bytes.

## Editor matrix

| Editor / option | Native expected type | Recovered default | Initializer destination | Live destination | Integration conversion | Exact vs inferred / known divergence |
|---|---|---|---|---|---|---|
| Money / 1 | int32 signed; 4 bytes | 9999999 | T[0]+0x2A | T[0]+0x2A | parse signed decimal; four-byte two’s complement | Mechanics confirmed; full conversion APPROXIMATED. No grouping, hex, exponent, fractions or truncation. Only ASCII whitespace/signs; original current-culture sign/whitespace details not fully reproduced. |
| Work Points / 2 | int32 signed; 4 bytes | 9999 | T[1]+0x2A | T[1]+0x2A | parse signed decimal; four-byte two’s complement | Mechanics confirmed; full conversion APPROXIMATED. Same integer compatibility limits. REP initialization can overwrite this allocation with 999999; retained. |
| REP Points / 3 | int32 signed; 4 bytes | 999999 | T[1]+0x2A (historical cross-slot write) | T[2]+0x2A | parse signed decimal; four-byte two’s complement | Mechanics confirmed; full conversion APPROXIMATED. Same integer compatibility limits. Initialization and live-editor destinations intentionally remain different. |
| Tire Temperature / 10 | IEEE-754 binary32; 4 bytes | 90°C | T[6]+0x57 (text 90) | T[6]+0x57 | strip °C in frozen core; parse single → format → parse single → four bytes | Mechanics confirmed; full conversion APPROXIMATED. Invariant dot-decimal, no grouping, finite values only. Original provider/current-culture formatting and overflow/nonfinite outcomes not claimed identical; replacement is not the old slider. |
| Grip Rate / 11 | IEEE-754 binary32; 4 bytes | 125% (1.25) | T[7]+0x2B (text 1.25) | T[7]+0x2B | strip %; parse single; single / 100.0f; format; writer parse → format → parse; four bytes | Mechanics confirmed; full conversion APPROXIMATED. Scaling is after binary32 conversion, not decimal/double division first. CLR provider selection and formatting differ; finite invariant input is explicit. |
| Laps / 18 | int32 signed; 4 bytes | 99 | T[14]+0x2B | T[14]+0x2C | parse signed decimal; four-byte two’s complement | Mechanics confirmed; full conversion APPROXIMATED. Same integer compatibility limits. Initializer overlap and eight-byte injection consumption remain untouched. |

## Deliberate compatibility rules

The UI explicitly uses `.` for decimals and disallows thousands separators. Signed integer range is −2147483648 through 2147483647; invalid syntax and overflow are rejected, never clamped, wrapped or silently changed to zero. Surrounding ASCII whitespace and one leading sign are accepted. Leading `+-` or `++` is rejected. Integers do not accept exponent notation or fractions.

Floating input uses MSVC `from_chars` to binary32; optional decimal/exponent notation is accepted. `to_chars` with `max_digits10` performs the compatibility round-trip. NaN, infinity, overflow and reported underflow are rejected as SAFE_INTEGRATION behavior; no identical CLR result is claimed. Null float input is rejected, matching the recovered float-writer null gate. Null int → zero remains available at the adapter boundary, although Win32 edit controls normally return strings. Exact CLR exception classes/messages are replaced by `Failure(InvalidNumber)` and a UI message.

Invalid live numeric input leaves the previous allocation value unchanged. The integration reports it and retries the update loop after the recovered attached/detached delay; the native async exception/recovery behavior is not claimed identical. Some earlier editors in the same update pass may already have written before a later editor fails; this is not an atomic multi-editor transaction. Empty int editor text is skipped by the historical core. Float editor emptiness is reported as invalid.

The old slider limits and formatting UI have not been recreated as sliders. Inputs accept the documented signed-int/finite-single range, not an invented original game-domain range. No game meaning, units, safe ranges or current-version compatibility is inferred from successful parsing.

Mock evidence includes each default, all six custom live values, negative integers, signed boundaries, rejected syntax/range/culture inputs, null behavior, binary32 rounding, percent scaling order and exact output byte widths. See `analysis/PHASE3_INTEGRATION_TESTS.json`.
