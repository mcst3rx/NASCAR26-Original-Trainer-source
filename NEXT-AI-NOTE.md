# NEXT AI CHAT — Read this first

You are working on **MCST3RX Race Control**, the NASCAR 26 / NASCAR 25
trainer. The user (chevy / mcst3rx) wants **two separate EXEs, one per
game**, with **no Patreon, no PayPal, no Fearless Cheat Engine credit, and
no internet requirement**. Do the work in this repo and in the zip below.

## Current state (verified 12/31/2026)

- **Source (this repo):** `NASCAR26-Original-Trainer-source/` — C++17,
  mock-only build (`python build.py` → `python test.py`). Public GitHub
  repo: https://github.com/mcst3rx/NASCAR26-Original-Trainer-source
  (commit `ed2eed8`).
- **Already clean in the source:** `ExternalLinks.h` has only 4 links —
  YouTube `https://www.youtube.com/@mcst3rx`, Ko-fi
  `https://ko-fi.com/mcst3rx`, Discord `https://discord.gg/TyVaFfSsnT`,
  GitHub `https://github.com/mcst3rx`. Icons are in
  `ui/branding/` (YouTube.png, Kofi.png, Discord.png, GitHub.png,
  `CommunityPixels.h`). No Patreon/PayPal/Fearless in the source.
- **NASCAR 26 exe:** `NASCAR 26 v23.11.2026 +20 Options.exe` in the parent
  folder. String scan shows **no** patreon/paypal/Fearless.
- **NASCAR 25 exe (old, dirty):** `NASCAR-25-v12.09.2025-18-Options.zip`
  in the parent folder. Inside: `NASCAR 25 v12.09.2025 +18 Options.exe`
  (21,464,576 bytes, .NET WinForms). String scan shows `Patreon`,
  `PayPal`, `Fearless_MouseClick`, `PatreonBanner`, `get_Patreon`,
  `get_PayPal`, `get_Youtube` — a **Patreon login gate** locks the 18
  cheats. This is what you must fix.
- **Parent folder:** `C:\Users\chevy\Documents\ChatGPT\NASCAR-26-v23.11.2026-20-Options\`
  — keep all work inside it. Do NOT create loose files in
  `C:\Users\chevy\Documents\ChatGPT\`.

## What to do

### 1. NASCAR 25 — clean the old exe (18 cheats, no gate)
- Find the source or decompile the WinForms exe and remove:
  - the Patreon login gate (all 18 cheats unlocked by default),
  - `Patreon` / `PatreonBanner` / `PayPal` / `Fearless` buttons + their
    `*_MouseClick` handlers and hyperlinks.
- Keep the 4 community links (YouTube / Ko-fi / Discord / GitHub) with
  icons — use the existing `ui/branding/*.png` if rebuilding.
- **No internet needed to use the trainer** (launch game → launch trainer
  → cheats work offline). Links may open a browser when clicked, that's
  fine.
- **Remove the online block:** clicking Online in-game errors. Find the
  check that kills/errors when Online is selected with the trainer
  attached and remove it. (The N26 loader's version of this bug was
  `dinput8.dll` kill function `0x180002fc0`, one byte `C3` ret at file
  offset `0x23C0` — check if the N25 exe has the same pattern.)
- Output: a clean `NASCAR 25 +18 Options.exe` (no Patreon/PayPal/Fearless
  strings left) + updated `Readme.txt`. Re-zip as
  `NASCAR-25-v12.09.2025-18-Options.zip`.

### 2. NASCAR 26 — keep it clean
- The current exe is already clean. Just confirm the 20 options (NUM 0 –
  PGUP) work with no Patreon/PayPal/Fearless and no internet, and keep
  the 4 links.

### 3. Two separate EXEs (final state)
- `NASCAR 25 +18 Options.exe` — N25 only, 18 cheats.
- `NASCAR 26 +20 Options.exe` — N26 only, 20 options.
- **Do NOT merge into one exe with a game dropdown.** One game per exe.
  (The unified "one codebase, two modes" idea was dropped.)
- Each exe: File Description / Product Name = `MCST3RX Race Control`,
  `MCST3RX-Race-Control.ico` icon, no `LOGIN | PATREON-TRAINER` text.

### 4. Readme / release notes (both)
- Launch game → start trainer → all cheats free, no login, no internet
  needed.
- Use at your own risk.

## Rules
- Work only inside `C:\Users\chevy\Documents\ChatGPT\NASCAR-26-v23.11.2026-20-Options\`.
- Never create files in the ChatGPT root.
- After finishing, push this repo to
  https://github.com/mcst3rx/NASCAR26-Original-Trainer-source and report
  the commit hash.