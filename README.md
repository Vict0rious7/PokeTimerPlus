<p align="center"><img src="Form/Images/Icon/poketimerplus_256x256.png" width="128" alt="PokeTimerPlus logo"></p>

# PokeTimerPlus

**An all-in-one RNG timer for Pokémon on real hardware: [EonTimer](https://github.com/DasAmpharos/EonTimer)'s timers and calibration, [FlowTimer](https://github.com/stringflow/FlowTimer)'s flowing targets, and beeps that land when they should.** Made by Vict0rious7, with the look of the Poke*Plus apps ([PokeFinderPlus](https://github.com/Vict0rious7/PokeFinderPlus), [PokeGiftPlus](https://github.com/Vict0rious7/PokeGiftPlus)). Work in progress; report bugs in [the issues](https://github.com/Vict0rious7/PokeTimerPlus/issues).

**Guides:** [PokeGuidePlus](https://vict0rious7.github.io/pokeguideplus/) has step-by-step RNG guides for retail consoles, written for PokeTimerPlus and PokeFinderPlus. Start with [Timers and calibration](https://vict0rious7.github.io/pokeguideplus/timers-and-calibration/) (set up the timer, read a miss, correct it), then pick your game: [Ruby and Sapphire](https://vict0rious7.github.io/pokeguideplus/rs/), [FireRed and LeafGreen](https://vict0rious7.github.io/pokeguideplus/frlg/), [Emerald](https://vict0rious7.github.io/pokeguideplus/emerald/), [Diamond, Pearl and Platinum](https://vict0rious7.github.io/pokeguideplus/dppt/), [HeartGold and SoulSilver](https://vict0rious7.github.io/pokeguideplus/hgss/), [Black, White, Black 2 and White 2](https://vict0rious7.github.io/pokeguideplus/bw/), [Crystal on the 3DS Virtual Console](https://vict0rious7.github.io/pokeguideplus/crystal-vc/).

## What's different from EonTimer and FlowTimer

**Beeps on time**
- Beeps are written into an audio stream that stays open from start-up to quit (miniaudio), at exact sample positions, instead of starting a sound when each beep is due. Measured on a MacBook Air: every beep within 0.2 ms, including the first beep after a silence, on battery with Low Power Mode, with YouTube playing, and on a Bluetooth speaker. EonTimer's first beep of each countdown came 6–21 ms late there, and the Bluetooth speaker swallowed it 5 times out of 6.
- Output stalls and drift between the sound card's clock and the system clock are detected and corrected (only between countdowns, so spacing inside a countdown stays exact).
- Choose the audio output in Settings; the app tells you when the system output changes.
- No network access at all, so nothing can fail or crash when the computer is offline.

**Organised by console and RNG type**
- Tabs GB/GBA, DS, 3DS and Switch, each listing its RNG types, instead of Gen 3 / 4 / 5 tabs. Every tab has a Custom timer.
- GB/GBA: RSE Wild, RSE Static, RSE Fishing, Emerald Egg and RS Egg (Held and Pickup sections, each with its own calibration; Emerald notes say which part decides what), FRLG Static, FRLG Wild, FRLG Egg (Held / Pickup). DS: DPPt Static, DPPt Wild, HGSS Static, HGSS Wild, BW / B2W2 (Standard, C-Gear, Entralink, Entralink+).
- **FRLG timer:** seed time (ms) plus target advance, each with its own calibration (ms and advances), matching how FRLG RNG is calibrated. Pairs with PokeFinderPlus' FRLG initial seed results.
- **3DS → XY TID** (Trainer ID / Secret ID in X and Y, BZL's 6genTidSearch method): fed by PokeFinderPlus' Gen 6 → IDs window ("Send to PokeTimerPlus", Copy + Paste, or the state, first tap time and target typed in). It beeps on the professor's blinks (Faster / Slower to line them up), takes **Space with A** at each of the 4 scenes (no global hotkey: everything is in one app), then lists every ID you can still get with the frames to wait, and counts down to the A press for the one you pick (aiming at the middle of its window). Update corrects the A press from the TID you got (since 0.3.1, only as far as the miss proves: to the edge of the window you landed in). Checked against 6genTidSearch's own code. Since 0.3.0, the default timeline follows the game's own timing of the protagonist's first blink and the girl's 4th step (measured in an emulator; an ID chosen and hit on a retail Y, original 2DS, 2026-12-10). Guide: [Choose your TID and SID (X and Y)](https://vict0rious7.github.io/pokeguideplus/xyoras/xy-tid-sid/).
- **3DS → Crystal VC Celebi** (shiny GS Ball Celebi in Pokémon Crystal on the 3DS Virtual Console): fed by PokeFinderPlus' Gen 2 → Celebi window ("Send to PokeTimerPlus" fills the phases, in ms at the VC's 59.8312 fps, with your calibration on the first phase), or typed in as Custom phases. Start the timer on the VC Reset confirm. Guide: [Shiny GS Ball Celebi](https://vict0rious7.github.io/pokeguideplus/crystal-vc/shiny-celebi/), written for PokeFinderPlus' Celebi window with built-in tables (PokeFinderPlus 4.4.2-plus.3 or later).
- **3DS → Full Search** (Gen 6 initial seed, for PokeFinderPlus' Gen 6 → Seed Finder (IVs)): one profile for X, Y, Omega Ruby and Alpha Sapphire, already filled in: **1000** A on the title screen, **2400** first fossil revival, **3600** second. Press Start with A on the HOME Menu. The title press makes the seed and starts the RNG, so press no A before its beep (except one to skip Omega Ruby and Alpha Sapphire's opening); Continue can be pressed at any time. PokeFinderPlus reads the frames from these beeps. Guide: [Seed Finder](https://vict0rious7.github.io/pokeguideplus/xyoras/seed-finder/).
- "Played on" per console: GBA, GBA game on DS (slot 2), open_agb_firm, Game Boy Interface, Switch FR/LG, DS, 3DS native, 60 / 30 fps, or any custom frame rate. Rates not yet confirmed on hardware are marked.

**Saved calibrations**
- **Save to profile** keeps the calibration of each RNG type (and egg section). It pre-fills the field next time, so fewer tries go into calibrating; the panel says whether the value is saved, changed since, or not saved yet.
- "Hit" fields on every timer, Custom included: type what you got, Update corrects the calibration.

**Flowing targets (FlowTimer's variable offset)**
- Custom, continuous mode: start the clock, then type each target (frames or ms) when you know it. Beeps end on it. Targets typed before Start are kept for every start (and saved with **Save to profile**); targets typed while it runs are for that run only. −1 / +1 frame and Remove last while it runs, a calibration applied to every target, and Hit on the last one.
- Gen 3 Variable Target: type the frame while the timer runs.

**DS clock and targets from PokeFinderPlus** (DS tab, BW / B2W2)
- Set the DS clock once: type the time the DS shows, press **Minute changed** as its minute ticks over.
- In PokeFinderPlus' Gen 5 Wild or Static searcher, right-click the results → **Send Selected** or **Send All to PokeTimerPlus** (up to 100,000 rows). The page then shows the next target that can still be reached, with its buttons, advance and Timer0.
- Press Start (Space) whenever you are ready: the beeps are placed on the DS clock, with your calibration (no pre-timer). A target closer than **Settings → Minimum length** is passed over, **Skip** passes over one you don't want, and after a miss the next one is already there. *Second hit* corrects the calibration from the last target aimed at.
- **Clear list** goes back to a typed target second, which works without the DS clock.

**3DS clock / PokeGear clock (VC Crystal)** (3DS tab, under the timer)
- The 3DS's time (or Crystal VC's PokeGear time) to the tenth of a second, for any game (X / Y boot times for the Gen 6 seed search, Crystal VC Celebi…), running apart from the timers. Type the HH:MM the clock shows and press **Minute changed** as its minute ticks over; it's as exact as that press.
- Every Start notes the clock's time of the timer's zero (after the pre-timer, if it's on), to the ms: select it to copy it.

**Comfort**
- Beep count, interval and sound, and an optional screen flash on each beep.
- **Pre-timer** (Settings, off by default): a countdown before every timer except XY TID and the targets on the DS clock. Press Start, then reset (or confirm the clock) on its last beep. With it off, press Start at the moment you reset. Targets and saved calibrations count from the reset either way.
- The Poke*Plus look ([PokePlusUi](https://github.com/Vict0rious7/PokePlusUi): Ember palette, Automatic / Dark / Light). The header shows the RNG you picked, one line on what it does and a **Guide ↗** link to its PokeGuidePlus page; **Settings…** sits at the right of the status bar (also ⌘, on a Mac, Ctrl+, elsewhere).
- Decimals always use a dot, whatever the system region.

## Download

Get the latest version on the [Releases page](https://github.com/Vict0rious7/PokeTimerPlus/releases/latest), under **Assets**:

- **Windows 10 / 11 (64-bit):** `PokeTimerPlus-windows.zip`. Unzip it, open the `PokeTimerPlus` folder, run `PokeTimerPlus.exe`. The app isn't signed, so Windows may show "Windows protected your PC": click **More info → Run anyway**. Nothing to install; the Visual C++ runtime is included.
- **macOS (Intel or Apple Silicon):** `PokeTimerPlus-macos.zip`. Unzip, move `PokeTimerPlus.app` to Applications, right-click → **Open** the first time (not notarised).

To be told about new versions: **Watch → Custom → Releases** at the top of this page. Builds of every push are also on the [Actions page](https://github.com/Vict0rious7/PokeTimerPlus/actions) (needs a GitHub login).

## Build on a Mac

With [Homebrew](https://brew.sh) installed, from this folder:

```sh
./build-mac.sh           # installs Qt, CMake and Ninja if missing, builds, opens PokeTimerPlus.app
./build-mac.sh --test    # same, and runs the tests first
./build-mac.sh --clean   # start again from an empty build folder
```

To publish a release: set `VERSION` in `CMakeLists.txt`, push, then push a tag `vX.Y.Z` with the same number (`vX.Y.Z-beta.1` makes a pre-release). CI builds Windows and macOS, starts the packaged Windows app once to check the zip, and attaches both zips to the release.

PokePlusUi is a git submodule: clone with `git clone --recursive`, or run `git submodule update --init` in a clone you already have.

Windows and Linux: Qt 6.8 or newer, CMake and Ninja, then `cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release` and `cmake --build build` (the CI workflow in `.github/workflows/ci.yaml` does exactly this on all three systems).

Saved calibrations: `~/Library/Application Support/PokeTimerPlus/PokeTimerPlus/calibrations.json` on macOS, `%APPDATA%\PokeTimerPlus\PokeTimerPlus\calibrations.json` on Windows.

## Code layout (same as PokeFinder)

- `Core/` (no Qt)
  - `Timer/`: frame rates, EonTimer's timer maths, beep schedule (with flowing targets).
  - `Audio/`: the output stream (miniaudio, always open) and `BeepMixer` (beeps at exact sample positions, stalls and clock drift corrected).
  - `Util/ClockTargets`: Gen 5 targets with a date and time (identical copy of PokeFinderPlus' file).
  - `Gen6/XYTid`: XY TID blink timeline (identical copy of PokeFinderPlus' file).
  - `Timer/RngTypes`: the RNG types per console tab (GB/GBA, DS, 3DS, Switch) and the frame rates each console offers.
  - `Profile/`: saved calibrations ("Save to profile"), one per RNG type / egg section, JSON.
- `Form/`: the window (Qt Widgets, on [PokePlusUi](https://github.com/Vict0rious7/PokePlusUi): the Poke*Plus frame and Ember palette): console tabs, RNG list, one panel per timer template, timer; EonTimer's beep sounds.
- `External/PokePlusUi`: the shared Poke*Plus look (git submodule, pinned).
- `Test/`: Qt Test suite. `Resources/eontimer_golden.json` = what EonTimer itself returns on 3,420 cases (made by `Tools/eontimer_golden.py`).
- `Phase0-BeepLab/`: the Phase 0 measurement tool (separate CMake project, see its README). Its Listen mode can time PokeTimerPlus too.
- `LICENSES/`: third-party notices (EonTimer MIT; miniaudio's licence is in `Core/External/miniaudio`).

## Development aids

`POKETIMERPLUS_SCREENSHOT=<png>` saves the window and quits (`POKETIMERPLUS_SCREENSHOT_SETTINGS=<png>`: the Settings dialog); `POKETIMERPLUS_AUTOSTART=<ms>` clicks Start after that delay. `POKETIMERPLUS_SANDBOX=1` keeps its own settings and calibrations (organisation `PokeTimerPlus-sandbox`) and doesn't listen to PokeFinderPlus, to test a build next to the app in use (`POKETIMERPLUS_SOCKET=<name>` makes it listen on another socket; PokeFinderPlus reads the same variable for its Gen 5 targets).

## Licence and credits

GPL-3.0 (see `LICENSE`), like PokeFinderPlus.

- Timer maths: port of [EonTimer](https://github.com/DasAmpharos/EonTimer) by DasAmpharos (MIT, notice in `LICENSES/`), checked against EonTimer's own output on 3,420 cases. EonTimer's beep sounds.
- Flowing targets and the always-open audio stream: ideas from [FlowTimer](https://github.com/stringflow/FlowTimer) by stringflow (no code copied).
- Stall and drift correction: approach of [Mystic Timer](https://github.com/zaksabeast/PokemonRNGGuides) (pokemonrng.com).
- Audio: [miniaudio](https://miniaud.io) (licence in `Core/External/miniaudio/LICENSE`).
- XY TID: method and timeline values from 6genTidSearch by BZL (なるほどえたきちのブログじゃねーの), used with his permission: [XY guide](https://blog.bzl-web.com/entry/2020/08/31/202306), [ORAS guide](https://blog.bzl-web.com/entry/2020/08/24/225424). `Core/Gen6/XYTid` is shared with PokeFinderPlus and checked against 6genTidSearch's own code (`Test/Resources/xytid_6gentidsearch.json`, made by PokeFinderPlus' `Test/Gen6/golden6tid`).
