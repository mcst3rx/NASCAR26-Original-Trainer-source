# NEXT AI CHAT — Read this first

You are working on **MCST3RX Race Control**, the NASCAR 26 / NASCAR 25
trainer. The user (chevy / mcst3rx) wants **two separate EXEs, one per
game**, with **no Patreon, no PayPal, no Fearless Cheat Engine credit, and
no internet requirement**. Do the work inside `MCST3RX-Trainers/` only.

## Layout (renamed 12/31/2026)

```
C:\Users\chevy\Documents\ChatGPT\MCST3RX-Trainers\
├── NASCAR-25\                     old N25 trainer (exe + zip + Readme)
│   └── NASCAR 25 v12.09.2025 +18 Options.exe   (21,464,576 bytes, .NET WinForms)
├── NASCAR-26\                     current N26 trainer (exe + fresh + zip + Readme)
│   └── NASCAR 26 v23.11.2026 +20 Options.exe
├── source\                        C++17 mock-only build (git repo, public)
│   ├── build.py / test.py         configure + build / CTest
│   ├── NEXT-AI-NOTE.md            this file
│   └── source\                    CMakeLists.txt, experimental/, projects/
├── assets\                        MCST3RX-Race-Control.ico, connect-*.svg/png,
│                                  nascar-25-cover.jpg, nascar-26-cover.jpeg
├── NASCAR26_Original_Trainer_source_code\   220k-file RE reference archive
├── patch-scripts\                 stray patch_*.py helpers
└── Race Control.exe               built exe from source
```

Public GitHub repo: https://github.com/mcst3rx/NASCAR26-Original-Trainer-source
(commit `e9bdb61`).

## Current state (verified 12/31/2026)

- **Source is already clean:** `ExternalLinks.h` has only 4 links —
  YouTube `https://www.youtube.com/@mcst3rx`, Ko-fi
  `https://ko-fi.com/mcst3rx`, Discord `https://discord.gg/TyVaFfSsnT`,
  GitHub `https://github.com/mcst3rx`. Icons in
  `source\source\projects\HistoricalTrainerApp\ui\branding\`
  (YouTube.png, Kofi.png, Discord.png, GitHub.png, `CommunityPixels.h`).
  No Patreon/PayPal/Fearless in the source.
- **NASCAR 26 exe is clean:** string scan shows 0 patreon / 0 paypal /
  0 Fearless.
- **NASCAR 25 exe is dirty:** string scan shows `Patreon`,
  `PatreonBanner`, `get_Patreon`, `get_PayPal`, `Fearless_MouseClick` —
  a **Patreon login gate** locks the 18 cheats. This is what you must fix.
- **N26 online block (known bug):** clicking Online in-game errors.
  The Mod Manager's version of this bug was `dinput8.dll` kill function
  `0x180002fc0`, one byte `C3` ret at file offset `0x23C0` — check if
  the trainer exes have the same pattern.

## What to do

### 1. NASCAR 25 — clean the old exe (18 cheats, no gate)
- Find the source or decompile the WinForms exe and remove:
  - the Patreon login gate (all 18 cheats unlocked by default),
  - `Patreon` / `PatreonBanner` / `PayPal` / `Fearless` buttons + their
    `*_MouseClick` handlers and hyperlinks.
- Keep the 4 community links (YouTube / Ko-fi / Discord / GitHub) with
  icons — use `assets\connect-*.svg/png` or the branding PNGs if rebuilding.
- **No internet needed to use the trainer** (launch game → launch trainer
  → cheats work offline). Links may open a browser when clicked, that's fine.
- **Remove the online block:** clicking Online in-game errors. Find the
  check that kills/errors when Online is selected with the trainer
  attached and remove it.
- Output: a clean `NASCAR 25 +18 Options.exe` (no Patreon/PayPal/Fearless
  strings left) + updated `Readme.txt`. Re-zip as
  `NASCAR-25-v12.09.2025-18-Options.zip`.

### 2. NASCAR 26 — keep it clean
- The current exe is already clean. Just confirm the 20 options (NUM 0 –
  PGUP) work with no Patreon/PayPal/Fearless and no internet, and keep
  the 4 links. Remove the online block (see above).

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
- Work only inside `C:\Users\chevy\Documents\ChatGPT\MCST3RX-Trainers\`.
- Never create files in the ChatGPT root.
- After finishing, push this repo to
  https://github.com/mcst3rx/NASCAR26-Original-Trainer-source and report
  the commit hash.