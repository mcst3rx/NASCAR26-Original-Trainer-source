# MCST3RX Race Control — NASCAR 26 Original Trainer (source)

Original source for the **MCST3RX Race Control** trainer for **NASCAR 26** (and
NASCAR 25), recovered and rebuilt from the original trainer. The app is a
Windows x64 Win32 trainer that reads/writes game memory through a mock-only
backend — no launcher, downloader, or account is required.

> **Status:** mock-tested, not verified against a live game. The build uses
> synthetic memory only; live Windows implementations are deliberately not
> linked. See `source/projects/HistoricalTrainerApp/README.md` for the
> restoration record.

## Options

- **NASCAR 26:** 20 options (NUM 0 – PGUP), including Edit R&D Points and
  Ghost Mode.
- **NASCAR 25:** 18 options (NUM 0 – END).

One codebase, two modes: the same window and hotkeys for both games; the
game is auto-detected (`NASCAR25_Steam.exe` / `NASCAR26_Steam.exe`) and the
memory mapping switches behind the scenes.

## Layout

```
NASCAR26-Original-Trainer-source/
├── build.py                  Build only (configure + build). Never runs tests.
├── test.py                   Test stage. Run after build.py.
├── source/
│   ├── CMakeLists.txt        Top-level CMake (C++17, MSVC, Ninja)
│   ├── experimental/         Core logic + tests (Batch, Career, Vehicle,
│   │                         Resolver, Ghost, Tire/Fuel, Capture, ...)
│   └── projects/
│       ├── HistoricalTrainer/      Frozen historical trainer core (library)
│       └── HistoricalTrainerApp/   The app: MainWindow, hotkeys, backends,
│                                   frozen resources, integration tests
└── logs/                     build.log, ctest.log (generated, not tracked)
```

Build output goes to `build/` (generated, not tracked).

## Requirements

- Windows 10/11 x64
- Visual Studio 18 Community (MSVC **14.51.36231**)
- Windows SDK **10.0.26100.0**
- CMake and Ninja (bundled with VS, used automatically by `build.py`)
- Python 3 (to run `build.py` / `test.py`)

## Build & test

```powershell
python build.py   # configure + Release build into build/
python test.py    # CTest suite (synthetic memory, never attaches to a game)
```

The built executable is `build/release/MCST3RX-Race-Control-19-20-LIVE-CANDIDATE.exe`
(File Description / Product Name: **MCST3RX Race Control**, version **1.0.0.8**).

## Notes

- Frozen generated resources (`.bgra` artwork) are build inputs; no
  Node/Python asset generation runs at build time.
- The code has no game files, mods, or keys. Game assets and trademarks
  belong to their owners; this is an independent community project.

## License

See [LICENSE](LICENSE) — MCST3RX Software License (2026), proprietary.
Third-party libraries keep their own licenses.