# NBA 2K20 Mobile on Windows (unofficial)

A loader that runs the Android version of **NBA 2K20 Mobile** (v98.0.2) on Windows, using **your own copy** of the game. It is not an emulator for all of Android: it loads the game's ARM64 libraries itself, translates their code to x86-64 with [dynarmic](https://github.com/azahar-emu/dynarmic), and answers the Android and Linux calls the game makes with Windows ones.

**No game files are in this repository.** You need the APK and the two OBB data files from a copy you own (for example exported from your own phone). Nothing here unlocks paid content or skips a purchase check.

Not affiliated with or endorsed by 2K, Take-Two Interactive or the NBA.

![Launcher](docs/launcher.png)

## What works

- Menus, matches, careers and saves, with sound
- 540p to 4K, window or fullscreen (F11 / Alt+Enter; a window starts maximized and is filled without stretching), optional FPS cap (30/60/90)
- Mouse in menus (a click is a touch); keyboard, Xbox-style or PlayStation (DualShock 4 / DualSense, USB or Bluetooth) controller in matches; the phone's on-screen buttons stay hidden
- R3 (or V) starts Takeover when the meter is full
- A launcher to pick the APK, OBBs and graphics settings; it checks GitHub for a newer version and can update `nba2k20.exe` in place (game files, saves and settings stay)
- Smoother on low-end CPUs without FMA (Intel Apollo Lake and similar), without lowering graphics settings
- A short speed test at the first start; on slow processors with 4 or more threads the graphics commands get a thread of their own, and the first matches check whether that really helps
- Modded APKs that bring their own add-on libraries and menu videos (tested with one mod), including the 12 SB MENU mod's own floating menu (F1 shows or hides it)

## Controls in a match

Every keyboard key can be changed on the launcher's **CONTROLS** page: click a key, then press the new one.

| Keyboard (default) | Controller | With the ball | On defense |
|---|---|---|---|
| W A S D | Left stick | Move | Move |
| Shift | RT | Sprint | Sprint |
| / | X | Shoot (hold) | Steal |
| . | A | Pass; twice: alley-oop | Switch player |
| , | Y | Post up (hold) | Block or rebound |
| / and , together | X + Y (Square + Triangle) | Self alley-oop, near the hoop | |
| Arrow keys | Right stick | Dribble moves | Raise hands |
| Ctrl | LT | | Tight defense, box out |
| Q | LB | | Defensive assist |
| E | R3 | Takeover, when the meter is full | |
| L | B | | |
| C | L3 | | |
| Enter | Start | Pause and continue | |
| Tab | Back | | |
| Esc | | Back | |

RB has no key by default. Keys 1-4 are the D-pad. Esc, F11 and F1 keep their own jobs.

## Using it

1. Download `nba2k20-pc-port-v0.2.5.zip` from [Releases](https://github.com/BlueCode10/nba2k20-pc-port/releases) and unzip it into a folder of its own. It already has ANGLE (`libEGL.dll`, `libGLESv2.dll`) in its `angle` folder; ANGLE turns the game's OpenGL ES into Direct3D.
2. If you build `nba2k20.exe` yourself (below), put it next to that `angle` folder.
3. Start `nba2k20.exe`. The launcher asks for the APK, the main OBB and the patch OBB (it only reads them), then press **PLAY**.

Saves and settings are kept in the `game` folder next to the exe. `last-run.txt` holds the log of the last game, `last-run-2.txt` to `last-run-5.txt` the ones before it.

`game/drawing.txt` holds what the speed test and the matches decided about the graphics thread. Delete it to measure again, or add a line `force=on` or `force=off` to decide yourself.

## Building

Needs [llvm-mingw](https://github.com/mstorsjo/llvm-mingw) (x86_64), CMake, Ninja, Git and the Boost headers. In Git Bash:

```bash
LLVM=/c/tools/llvm-mingw BOOST=/c/tools/boost ./deps.sh   # gets dynarmic, applies patches/dynarmic.patch, builds it
LLVM=/c/tools/llvm-mingw ./build.sh                        # makes out/nba2k20.exe
```

`patches/dynarmic.patch` makes dynarmic's W^X mode work on Windows and fixes a flags bug (`ANDS`/`TST` folded away by constant propagation).

## Source map

| File | What it does |
|---|---|
| `src/nba.cpp` | start-up, window, main loop, the game's Java side (JNI answers) |
| `src/core.h` | ELF loading and linking, dynarmic set-up, threads |
| `src/libc.h` | the C library and Android NDK functions the game calls |
| `src/linux.h` | direct Linux calls, `/proc`, `dlopen` (for add-on libraries of modded APKs) |
| `src/audio.h`, `src/wasapi.h` | FMOD's Android audio output into Windows' own audio buffer (WASAPI), with waveOut as fallback |
| `src/portrait.h`, `src/png.h` | loads the mod's scorer pictures in the background (checked by `tests/pngtest.cpp`) |
| `src/media.h` | Android media decoding through Media Foundation (menu videos) |
| `src/screen.h` | resolution, fullscreen, FPS cap |
| `src/pad.h`, `src/takeover.h`, `src/selfoop.h` | controller and keyboard, Takeover on R3, self alley-oop on X + Y |
| `src/menufix.h` | stops a closed menu page from being read again (crash when Freestyle loaded after a match) |
| `src/reshape.h` | the picture takes the window's shape without stretching, also after F11 |
| `src/background.h` | tests only: keeps the game's windows behind the others |
| `src/replayfix.h` | ignores a button press during the wipe that ends an instant replay (the picture stayed black) |
| `src/cloth.h`, `src/warm.h`, `src/hitch.h`, `src/prof.h` | speed: cloth on helper threads, code translated ahead, frame-time logging |
| `src/clothfast.h` | the heavy loops of the cloth step as PC code (checked by `tests/clothfasttest.cpp`) |
| `src/soundfast.h` | the heavy loops of the sound library as PC code (checked by `tests/soundfasttest.cpp`) |
| `src/drawsplit.h`, `src/splitpick.h` | graphics commands on a thread of their own, and the automatic choice when to use it |
| `src/logs.h` | keeps the last five logs |
| `src/cost.h` | writes to `last-run.txt` what each picture costs: processor, graphics chip, waiting |
| `src/files.h`, `src/launcher.h` | finding and checking game files, the launcher |
| `src/update.h` | the launcher's update check and download from GitHub Releases |
| `src/modmenu.h`, `src/menuvm.h`, `src/dvm.h`, `src/dex.h`, `src/droid*.h` | runs the 12 SB MENU mod's floating menu (its own code from the APK), shared with the mod author's permission |
| `tests/` | small checks used while developing |

## Known issues

- Only APK v98.0.2 is tested.
- A rare crash while a match loads has been seen with a modded APK (about 1 in 10 loads); cause not found yet.
- No online features: the game's network access is refused on purpose. Only the launcher goes online, to check GitHub for updates.

## Licence

MIT, see [LICENSE](LICENSE). It covers this repository's code only: it grants no rights to NBA 2K20 or any other game files, which belong to their owners and are not included. `patches/dynarmic.patch` changes dynarmic, which keeps its own licence. Parts of `src/soundfast.h` follow libvorbis and libogg (Xiph.org Foundation, BSD licence); the licence text is in that file.
