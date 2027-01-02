<p align="center">
  <img src="assets/branding/firestaff-logo.png" alt="Firestaff logo" width="320">
</p>

<h1 align="center">Firestaff</h1>

<p align="center">
  A new engine for the classic Dungeon Master games.<br>
  Play them as they looked in 1987, or in high-resolution 3D.
</p>

<p align="center">
  <a href="https://github.com/yeager/firestaff/actions/workflows/verify.yml"><img src="https://github.com/yeager/firestaff/actions/workflows/verify.yml/badge.svg" alt="CI"></a>
  <a href="https://github.com/yeager/firestaff/releases/latest"><img src="https://img.shields.io/github/v/release/yeager/firestaff" alt="Latest release"></a>
  <a href="LICENSE"><img src="https://img.shields.io/badge/license-MIT-blue.svg" alt="License: MIT"></a>
</p>

![Dungeon Master II: a bat in front of a boulder and a pit in a cave, Original on the left and Modern on the right](docs/images/readme/dm2-boulder.jpg)

Firestaff runs five games from the original files you own:

- **Dungeon Master** (DM1)
- **Chaos Strikes Back** (CSB)
- **Dungeon Master II: The Legend of Skullkeep** (DM2)
- **Dungeon Master Nexus**
- **Theron's Quest**

It is open source, written in C11 with SDL3, and runs on Linux, Windows, macOS,
Steam Deck, Android and iOS. It needs no emulator and no BIOS. No game data is
included.

**Contents:** [Original and Modern](#original-and-modern) ·
[Status](#status) · [Editions](#supported-editions) ·
[Getting started](#getting-started) · [Controls](#controls) ·
[Building](#building-from-source) · [How it is verified](#how-it-is-verified) ·
[Documentation](#documentation) · [Legal](#legal)

## Original and Modern

**Original** draws the game's own graphics as the first releases did. **Modern**
draws the same dungeon in 3D: carved stone in torchlight, sculpted creatures with
their own movements, and real models for doors, stairs, furniture and items. The
rules and the maps are the same in both, and you can switch whenever you like.

In every picture below, Original is on the left and Modern on the right, from
the same square in the same game. They are captures from Firestaff, not mock-ups.
A capture tool placed the party on the square.

### Dungeon Master

![Dungeon Master, Original on the left and Modern on the right. A Couatl.](docs/images/readme/dm1-couatl.jpg)

*A Couatl.*

![Dungeon Master, Original on the left and Modern on the right. The Red Dragon.](docs/images/readme/dm1-dragon.jpg)

*The Red Dragon.*

### Chaos Strikes Back

![Chaos Strikes Back, Original on the left and Modern on the right. Four Mummies. Modern builds the stairs in 3D, on the right.](docs/images/readme/csb-mummies.jpg)

*Four Mummies. Modern builds the stairs in 3D, on the right.*

![Chaos Strikes Back, Original on the left and Modern on the right. A Magenta Worm between a portcullis and a blue teleporter.](docs/images/readme/csb-worm.jpg)

*A Magenta Worm between a portcullis and a blue teleporter.*

![Chaos Strikes Back, Original on the left and Modern on the right. A Red Dragon beside a fountain.](docs/images/readme/csb-dragon.jpg)

*A Red Dragon beside a fountain.*

### Dungeon Master II

![Dungeon Master II, Original on the left and Modern on the right. A signpost in a hedge and a rock on the floor, both enlarged.](docs/images/readme/dm2-signpost-and-rock.jpg)

*A signpost in a hedge and a rock on the floor, both enlarged.*

![Dungeon Master II, Original on the left and Modern on the right. A fountain in the rain.](docs/images/readme/dm2-fountain.jpg)

*A fountain in the rain.*

![Dungeon Master II, Original on the left and Modern on the right. A bowl of fire.](docs/images/readme/dm2-fire-bowl.jpg)

*A bowl of fire.*

![Dungeon Master II, Original on the left and Modern on the right. A boiler.](docs/images/readme/dm2-boiler.jpg)

*A boiler.*

| | Dungeon Master | Chaos Strikes Back | Dungeon Master II | Nexus | Theron's Quest |
|---|---|---|---|---|---|
| Original graphics | Yes | Yes | Yes | Yes, its own 3D | Yes |
| Modern 3D | PC, Atari ST, Amiga | FM Towns, Atari ST, Amiga | PC, Mac, Amiga, FM Towns | No | No, enlarged original |
| 4K and ultrawide (21:9, 32:9) | Yes | Yes | Yes | No | Enlarged, in original proportions |

Modern 3D needs OpenGL 3.3. Without it, the game shows the original picture
enlarged. Two modes in between keep the original art and only filter (V2.0) or
upscale it (V2.1).

## Status

*As of 1 January 2027, on the `main` branch. The latest release, 3.0.603, is from
26 December 2026 and lacks much of this.*

Firestaff is in active development. All five games start, can be played and have
working endings. **No person has yet played any of them from start to finish in
Firestaff.** What we know comes from scripted players, which use the same input
as keys and mouse but often get help, such as refilled health. Expect rough
edges, and please [report them](https://github.com/yeager/firestaff/issues).

| Game | What works | What is not proven or missing |
|---|---|---|
| **Dungeon Master** | A script has played PC 3.4 from New Game to THE END, and Atari ST 1.2, Amiga 2.0 and Amiga 3.6 until Lord Chaos is fused, with health, stamina and mana topped up. Saves from the original PC game load and go on as in the original. | Without help, the script gets to level 12 of 14. FM Towns and Apple IIGS lack some screens, and their Modern mode shows the original picture. |
| **Chaos Strikes Back** | A script has played Atari ST 2.1, Amiga 3.1 and FM Towns (English and Japanese) from New Game through the prison to the victory page, with health, mana, food and water refilled. On the Atari ST, most tried places match the original program tick by tick. | Played only in sections, each from the save of the one before. Without help, the script starves early in the main dungeon. |
| **Dungeon Master II** | PC DOS has been played by script from New Game to the closing movie. New Game to the castle gate needed no help. The castle has been walked without help only in 57 separate stretches. | The castle in one sitting without help. Mac, Amiga and FM Towns have been played by ordinary means only through the village. |
| **Dungeon Master Nexus** | The Saturn program is ported to C, with all levels, combat, spells, sound, music, films and saved games. An automatic party has played every level to the ending under the normal rules, with help when a fight was lost too often. | The same without help: most fights that needed it are from level 7 on. Only level 1 has been played side by side with the original. Saving is untested on Windows and macOS. |
| **Theron's Quest** | The American and Japanese campaigns run on the Dungeon Master engine. A script has played all seven dungeons, the ending and the credits using only the game's own input. | The shapes of the Japanese letters differ from the console's. Modern mode has no 3D. |

**Modern mode.** The views of all levels in DM1, CSB and DM2 have been compared
by eye with Original. Still to do: testing on more graphics cards, and looking
at the 3D view on a real Mac and Windows computer. The stone shader is heavy, so
integrated graphics struggle at 4K.

The open work for each game is in [DM1](TODO-dm1.md), [CSB](TODO-csb.md),
[DM2](TODO-dm2.md), [Nexus](TODO-nexus.md) and [Theron](TODO-theron.md).
Finished work and its evidence is in the matching `DONE` files:
[DM1](DONE-dm1.md), [CSB](DONE-csb.md), [DM2](DONE-dm2.md),
[Nexus](DONE-nexus.md) and [Theron](DONE-theron.md). Coming changes are in the
[release notes](RELEASE_NOTES.md).

## Supported editions

| Game | Editions |
|---|---|
| Dungeon Master | PC 3.4 (English and multilingual), Atari ST, Amiga 2.x and 3.6; partly FM Towns and Apple IIGS |
| Chaos Strikes Back | Atari ST 2.0 and 2.1, Amiga 3.1, 3.3 and 3.5, FM Towns (English and Japanese) |
| Dungeon Master II | PC DOS (English, French, German), Macintosh, Amiga, FM Towns |
| Dungeon Master Nexus | Saturn, Japanese disc and the English translation |
| Theron's Quest | PC Engine CD, American and Japanese |

Firestaff recognises an edition by the content of its files, not by their names,
and never mixes files from two editions. PC-9801 and X68000 versions are not
supported. See the [platform matrix](docs/PLATFORM_MATRIX.md) for every known
version and the [edition notes](docs/EDITION_NOTES.md) for special cases.

## Getting started

1. Download a package from the
   [latest release](https://github.com/yeager/firestaff/releases/latest), or
   [build from source](#building-from-source) to get the state described above.
   There are guides for [Linux](docs/wiki/Platform-Linux.md),
   [Windows](docs/wiki/Platform-Windows.md),
   [macOS](docs/wiki/Platform-macOS.md),
   [Android](docs/wiki/Platform-Android.md) and
   [iOS](docs/wiki/Platform-iOS.md).
2. Put your original game files in `~/.firestaff/data/`, for example in one
   folder per game:

   ```text
   ~/.firestaff/data/
     dm1/
     csb/
     dm2/
     nexus/
     theron/
   ```

   Loose files, ZIP archives and disc images work. Nothing is unpacked to disk.
3. Check what was found, then open the launcher:

   ```bash
   firestaff --scan-data
   firestaff --menu
   ```

Choose a game in the launcher, and Original or Modern in its settings. F10 opens
the settings while you play.

If a game is not found, see [game data setup](docs/DATA_SETUP.md). For the older
games, `GRAPHICS.DAT` and `DUNGEON.DAT` must come from the same edition. Archives
that need an outside program, such as 7-Zip, are skipped unless you add
`--enable-external-archive-tools`.

### Starting a game directly

```bash
firestaff --game dm1
firestaff --game csb --platform amiga
firestaff --game dm2 --presentation-mode v22
firestaff --game nexus
firestaff --game theron --theron-native us
```

| Option | What it does |
|---|---|
| `--data-dir <path>` | Look for game files in another folder |
| `--platform <name>` | Choose an edition: `pc`, `amiga`, `atari-st`, `fm-towns`, `mac`, `pce` or `saturn` |
| `--presentation-mode <v1\|v20\|v21\|v22>` | `v1` is Original, `v22` is Modern |
| `--save <path>` | Continue from a saved game |
| `--width <px> --height <px>`, `--fullscreen` | Window size or full screen |
| `--lang <code>` | Interface language, such as `en`, `sv` or `ja` |
| `--no-music` | Play without music |

`firestaff --help` lists the rest. The interface is available in 20 languages,
see [translation status](po/README.md).

## Controls

Dungeon Master, Chaos Strikes Back and Dungeon Master II are played with the
mouse, as the originals were, and with the keyboard:

| Key | What it does |
|---|---|
| Arrow keys, or W A S D with Q and E | Walk, step sideways and turn |
| F1 to F4, or 1 to 4 | Open a champion's page. Which of them depends on the edition |
| Ctrl+S | Save menu |
| Esc | Pause in most editions, or close a page |
| F10 | Firestaff's settings |
| F11 | Full screen |
| F12 | Save a screenshot |

A gamepad works too, in Dungeon Master, Chaos Strikes Back and Theron's Quest:

| Gamepad | What it does |
|---|---|
| D-pad | Walk and turn |
| Left stick, shoulder buttons | Walk and step sideways |
| Right stick | Turn |
| Left trigger held, with the right stick | Steer the pointer. On a champion's page the right stick always does |
| Left trigger held, with the D-pad | Jump to the next thing that can be clicked |
| Right trigger | Click with the pointer |
| Left trigger held, with X, Y, B or A | Use the weapon of the first, second, third or fourth champion. Press again for the first, second or third way to strike; A passes |
| A | Choose in menus, and enter the dungeon |
| B | Close a champion's page, otherwise ask to leave the game |

Nexus was made for a gamepad and has its own controls:

| Key | Gamepad | What it does |
|---|---|---|
| Arrow keys, or W and S | D-pad or left stick | Walk and turn |
| A and D | X held, with left or right | Step sideways |
| Q and E | Right stick | Quarter turn |
| Space or Enter | A | Attack, or choose in a menu |
| M | Y | Spell letters: choose with the arrow keys and Space, cast with the left one |
| V or left click | Left shoulder | Pointer for doors, switches and items. C, the right shoulder or a left click uses it, V puts it away |
| Right click | B | Go back in a menu. In the dungeon a right click attacks |
| I or Backspace | B | Inventory, or go back |
| 1 and 2 | Triggers | Change the leader |
| P or Esc | Start | Pause |

On a touch screen, a tap is a left click and a tap with two fingers a right
click. Draw a finger up, down or to a side and hold it there to walk and turn.
Three fingers pause. Hold one finger still to open the inventory, two fingers
for the spell letters, and tap the letters. Tap a champion's name or bars to make
that champion the leader, and tap CHANGE in the inventory to turn the page. These
taps work as mouse clicks too.

## Building from source

You need CMake 3.20 or later, a C11 compiler, SDL3 and SDL3_ttf.

```bash
git clone --depth 1 https://github.com/yeager/firestaff.git
cd firestaff
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=OFF
cmake --build build --target firestaff
./build/firestaff --menu
```

On macOS, `brew install cmake sdl3 sdl3_ttf` installs what you need. On Linux,
have the OpenGL and EGL development files in place before you build SDL3, or
Modern 3D will not work. See
[building and installing](docs/wiki/Building-and-Installing.md) for each system
and [Linux packaging](docs/linux/packaging.md) for packages.

For the tests, configure a separate folder with `-DBUILD_TESTING=ON`, build the
test you need and run it with `ctest`. Tests that need original game files are
skipped when those are missing.

## How it is verified

Game rules are written from reference sources and checked against the original
programs:

- **Source.** DM1 and CSB follow
  [ReDMCSB](http://dmweb.free.fr/Stuff/ReDMCSB_WIP20210206.7z), DM2 follows
  SKProject, and Nexus and Theron's Quest are checked against the original
  machine code.
- **Side by side.** DM1, CSB and DM2 have been run tick by tick next to the
  originals in emulators, comparing champions, creatures and random numbers.
  See the [method and results](docs/parity/ORIGINAL_EMULATOR_COMPARISON.md).
- **Pictures.** Thousands of Original views have been compared with the original
  programs pixel by pixel in DM2 and Theron's Quest.

Emulators are development tools only. Firestaff never starts one.

## Documentation

- [Documentation index](docs/DOCUMENTATION_INDEX.md) and
  [project guide](docs/PROJECT_GUIDE.md)
- [Edition notes](docs/EDITION_NOTES.md), such as how to leave the prison in CSB
- Modern mode: [DM1 stone and light](docs/dm1/modern_carved_stone.md),
  [CSB platforms](docs/csb/MODERN_3D_PLATFORMS.md),
  [DM2 view](docs/dm2/dm2_modern_view.md) and
  [display settings](docs/dm1/modern_display_scaling.md)
- [Contributing](CONTRIBUTING.md) and [security](SECURITY.md)

## Legal

You need game files from copies you legally own. The repository holds no game
files. The comparison pictures above show original artwork, which belongs to its
owners, only to illustrate what Firestaff does.

Dungeon Master, Chaos Strikes Back and Dungeon Master II are trademarks of FTL
Games. DM Nexus is a trademark of Victor Interactive Software. Theron's Quest
is a trademark of Working Designs and Victor Interactive Software.

Firestaff is released under the [MIT license](LICENSE). The origin of the 3D
models is in the [Modern assets notice](docs/MODERN_ASSETS_NOTICE.md).
