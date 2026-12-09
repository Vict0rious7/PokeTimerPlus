# PokeTimerPlus — notes for Claude

Victor's RNG timer (EonTimer + FlowTimer in one app, C++ / Qt 6, miniaudio). Build, test and code layout: `README.md`
(`./build-mac.sh --test`). Read this before changing anything.

## Code

- Core logic in `Core/` (no Qt), window in `Form/`, tests in `Test/` (Qt Test). `clang-format -i` with the repo's
  `.clang-format` on every file you touch.
- `Core/Gen6/XYTid.hpp/.cpp` is shared, identical, with PokeFinderPlus: change both repos in the same session and
  check `diff` is empty.
- Saved settings and calibrations (per output device) are players' data: never rename a key without reading the old one.

## Links to other tools

PokeFinderPlus sends Gen 6 IDs and Crystal VC Celebi phases over the local socket `PokeTimerPlus-XYTID`; the PokeGuidePlus
guides quote this app's labels, settings and defaults (the Pre-timer setting is the example of what breaks). Before
merging: `Pokemon/Docs/MAP.md`, "If you change… check…". After merging: the guide entry (root `Pokemon/CLAUDE.md`).

## UI and releases

- UI: the suite notes in `Pokemon/CLAUDE.md` ("Visual design").
- Release: `README.md` (set `VERSION`, push, tag `vX.Y.Z`; CI publishes). Tag and push only on Victor's word.
  Release together with PokeFinderPlus when the message between them changed.
