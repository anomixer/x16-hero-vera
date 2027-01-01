# Mine Rescue (H.E.R.O.) — Apple II VERA Port

**Software version: v1.04**

v1.04 fixes menu input on AppleWin by ignoring the unconnected PB2 input and
retains the optional YM2151 FM support introduced in v1.03. It detects the
YM2151 FM chip in Slot 2 or Slot 4 and displays
the veratest-style `STATUS: YM2151 (OPM) FM CHIP FOUND` or
`STATUS: NO YM2151 (OPM) FM CHIP FOUND` during BASIC startup, before loading MAIN.
The title screen keeps the original clean layout. Without FM,
the existing PSG conversion plays. With FM, original PSG and YM register events
are played from compressed VZM streams using a 2 KB RAM history buffer.

FM music loads from ASSETS at phase transitions: TITLE (23,086 bytes), gameplay
jingles together (3,820 bytes), and HIGHSCORE (22,923 bytes). Each group replaces
the music area below VRAM $19000; maps remain resident. Gameplay jingles are
preloaded when starting a game, so deaths and ordinary level completions do not
read the disk. A failed FM asset read disables FM and attempts to reload PSG.
TITLE/HIGHSCORE use the original ZSM loop points; their intros play only once.
Slot 2/4 compilation and compression round trips are checked. FM playback has
been confirmed by user testing, and the user accepted the build after gameplay testing.

A faithful port of the Commander X16 game [x16-hero](https://github.com/joolin1/x16-hero) (a sequel/tribute to Activision's classic *H.E.R.O.*) to the **Apple II with VERA FPGA card** platform.

Developed in C compiled with [llvm-mos](https://github.com/llvm-mos/llvm-mos) (`mos-apple2e-clang`), using the proven [TimePilot-IIvera](https://github.com/anomixer/Time-Pilot) hardware scaffolding.

---

## Features

- **10 Full Cave Levels + Demo Room**: Traverse subterranean mine shafts, rescue trapped miners, avoid deadly lava, and navigate tight caverns.
- **Flight & Jetpack Physics**: Faithful helicopter backpack flight, walking, falling, and dynamite placement.
- **Laser & Explosives**: Blast through destructible cave walls and exterminate subterranean critters with your helmet laser or placed bombs. Laser range and collision follow the CX16 behavior, including tile-by-tile wall blocking, ground-plant alignment, and tight ground-level bat alignment.
- **Dynamic Lighting & Darkness Mechanics**:
  - Dark levels feature flashlight spotlighting around the hero.
  - Smashing wall lamps dynamically dims the entire cave environment via VERA hardware palette darkening.
  - Proximity illumination: unreached creatures and miners linger in cave shadows until approached.
- **Frame-Accurate Creature Hitboxes**: Plants, spiders, and claws expand and contract rhythmically—sneak over retracted snake heads and under raised spiders safely.
- **Animated Lava**: Deadly lava tiles shimmer with a cycling orange-yellow palette animation (every 6 frames), faithfully ported from the original `UpdateTileColors` in view.asm.
- **PSG / PSG+FM Soundtrack & Sound Effects**: 5 music tracks with original loop points, optional YM2151 music, and PSG sound effects in both modes.
- **Resident Gameplay Assets**: All maps (11 cave scenes), sprites and tiles remain in VRAM. PSG-only music is preloaded at boot; FM music loads at phase transitions. Gameplay jingles preload when starting a game, so ordinary deaths, restarts and level transitions require no asset disk reads. High scores use disk I/O when loaded or saved.
- **Portable ProDOS files**: `MAIN.BIN` identifies its directory using the `MINE.RESCUE` marker, then loads `ASSETS` and `HISCORE.BIN` through ProDOS file calls. FM phase changes reopen `ASSETS` in that directory. The HDV builder uses ProDOS tree indexing for the asset file, which now exceeds 128 KB, and verifies the indexed data against the source blob.
- The generated HDV volume is named `MINE.RESCUE`.
- Files created by the HDV builder carry ProDOS creation and modification timestamps from the local build time.
- **Rich User Interface**:
  - Full titles, animated menu hand selector, start level selector (1..10), pause menu.
  - High score leaderboard with in-game signature entry.
  - Persistent high scores automatically saved to and loaded from `HISCORE.BIN` on the ProDOS volume.
  - Authentic HUD displaying Level, Elapsed Time, and Remaining Lives.
  - Respawn protection: the hero remains temporarily invulnerable after death while staying continuously visible instead of flashing.

---

## Hardware Requirements & Compatibility

- **Apple IIe / IIgs** equipped with a **VERA FPGA Expansion Card** (Slot 2 default `$C200`, or Slot 4 `$C400`).
- **AppleWin** emulator with VERA card support:
  ```batch
  AppleWin.exe -s2 vera -s7 hdc -h1 x16-hero-vera.hdv
  ```

---

## Memory Architecture & VRAM Layout

Graphics and maps stay resident in VRAM. The music area holds either all PSG
tracks or one FM phase group. Sizes below describe the v1.04 build; linked
RAM addresses can change with subsequent builds.

### 1. Apple II 6502 RAM (64 KB)
- **`$0000 - $003F`**: Monitor/Applesoft reserved and LLVM-MOS virtual registers (`$02-$21`).
- **`$0040 - $004F`**: **ProDOS MLI Scratchpad** (strictly isolated to prevent OS clobbering).
- **`$0050 - $00BF`**: C Language Zero Page variables (112 bytes).
- **`$0100 - $0FFF`**: Hardware stack, input buffer, Text Page 1, ProDOS driver buffers.
- **`$1000 - $13FF`**: ProDOS QUIT and BASIC.SYSTEM preserved regions.
- **`$1400 - $74E6`**: **`MAIN.BIN` loaded code/data** (24,807 bytes).
- **`$74E7 - $892D`**: BSS and alignment space; includes ProDOS buffers and the FM decoder history.
- **`$80A7 - $88A6`**: **FM LZ history buffer** (2,048 bytes, included in BSS above; allocated in both modes).
- **`$892E - $BDFF`**: Headroom below the downward-growing soft stack (13,522 bytes, shared with stack use).
- **`$BE00`**: LLVM-MOS C soft stack base (grows downward).
- **`$BF00 - $BFFF`**: ProDOS MLI entry vector and system global page.

### 2. VERA 128 KB VRAM
- **Bank 0 (`$0:0000 - $0:FFFF`) — Active Rendering Space**:
  - `$0:0000 - $0:0FFF` (4.0 KB): **Layer 1 Text Map** (`L1_MAP_ADDR`, HUD and menus).
  - `$0:2000 - $0:4D7F` (11.6 KB): **Layer 0 Background Tiles** (`TILES_ADDR`, 16x16 tiles).
  - `$0:6000 - $0:6CFF` (3.3 KB): **Player Sprites** (`PLAYER_SPRITES_ADDR`).
  - `$0:7400 - $0:94FF` (8.4 KB): **Creature & Item Sprites** (`CREATURE_SPRITES_ADDR`).
  - `$0:9800 - $0:9EDF` (1,760 bytes): **Layer 1 Font Charset** (`NEW_CHAR_ADDR`).
  - `$0:A000 - $0:AFFF` (2~4 KB): **Active Level Map** (`L0_MAP_ADDR`, copied via `vram_copy`).
- **Bank 1 (`$1:0000 - $1:FFFF`) — Music, Preloaded Maps & Hardware Registers**:
  - `$1:0000 - $1:8FFF` (36,864 bytes): **Shared music capacity**, used by one mode/phase at a time (see table below).
  - `$1:9000 - $1:EFFF` (24.0 KB): **Master Maps Preload Buffer** (`VRAM_MAPS_MASTER_ADDR`):
    - `$1:9000 - $1:9FFF`: `MAP0` Menu Cave (4 KB).
    - `$1:A000 - $1:EFFF`: `MAP1`–`MAP10` Gameplay Caves (10 × 2 KB = 20 KB).
  - `$1:F9C0 - $1:F9FF` (64 B): **VERA Hardware 16-Channel PSG Registers**.
  - `$1:FA00 - $1:FBFF` (512 B): **VERA Hardware Palettes** (16 palettes × 16 colors).
  - `$1:FC00 - $1:FDFF` (512 B): **Sprite Attribute Table** (64 hardware sprites).

Audio detection runs before resource loading. PSG-only machines preload all PSG
tracks; FM machines skip that 36,743-byte read and load the current compressed
phase group into the same music area. Maps at `$1:9000` remain
untouched. FM decoding uses the 2 KB RAM history above, so the full decompressed
VZM never needs to fit in RAM or VRAM.

| Music mode / phase | Occupied VRAM range | Stored bytes | When loaded |
| :--- | :--- | ---: | :--- |
| PSG-only: all five tracks | `$1:0000-$1:8F86` | 36,743 | Boot |
| FM: TITLE | `$1:0000-$1:5A2D` | 23,086 | Main menu |
| FM: GAMEOVER + KILLED + LEVELCOMPLETE | `$1:0000-$1:0EEB` | 3,820 | Game start |
| FM: HIGHSCORE | `$1:0000-$1:598A` | 22,923 | Completion / high-score music |

FM streams use lossless LZ records with backward distances up to 2,048 bytes and
matches up to 130 bytes. Intro and loop segments are compressed independently,
allowing direct jumps to the original ZSM loop points. All five compressed FM
tracks occupy 49,829 bytes in ASSETS, but only one phase group is resident.
YM2151 I/O uses Slot 2 `$C0A0/$C0A1` or Slot 4 `$C0C0/$C0C1`; it does not occupy VRAM.

---

## Controls

| Action | Keyboard | Joystick |
| :--- | :--- | :--- |
| **Move Left / Right** | `Left` / `Right` Arrow (or `A` / `D`) | Joystick Left / Right |
| **Hover / Fly Up** | `Up` Arrow (or `W`) | Joystick Up |
| **Drop Dynamite / Bomb** | `J` / `Z` | Joystick Down |
| **Fire Helmet Laser** | `Space` / `X` | Button 0 / Fire 1 |
| **Start Game / Pause** | `1` / `Return` (`Enter`) | Button 1 / Start |

---

## Project Structure

```
x16-hero-vera/
├── assets/          # Game assets, MINE.RESCUE marker, and ProDOS system files
│   └── prodos-system/ # PRODOS, BASIC.SYSTEM, CLOCK.SYSTEM source files for HDV builds
├── src/
│   ├── main.c           # Main game logic, state machine, entity management & rendering
│   ├── apple2e.h        # Slot-agnostic Apple II VERA registers & hardware definitions
│   ├── audio.c, .h      # PSG sound driver and music playback engine
│   ├── disk.c, .h       # ProDOS MLI asset streaming interface
│   ├── input.c, .h      # Keyboard and joystick polling
│   ├── text.c, .h       # Layer 1 8x8 text renderer (menus, HUD, leaderboards)
│   ├── mli.s            # ProDOS MLI low-level assembly wrapper
│   └── startup.bas      # Applesoft BASIC bootloader (slot probe & binary launcher)
├── tools/
│   ├── build_hdv.mjs    # Builds an 800K HDV with Cadius and the bundled system files
│   ├── cadius.exe       # Bundled Cadius 1.4.5 volume/file utility
│   ├── gen_assets.mjs   # Packs tilemaps, sprites, fonts, and palettes into assets.blob
│   ├── gen_music.mjs    # Converts ZSM music files into PSG register event streams
│   └── applebasic.mjs   # Standalone Applesoft BASIC tokenizer & compiler
├── music/               # Converted standalone .psg files for PC preview (psgplay.exe)
├── build.bat            # One-click build script (music -> assets -> compile -> HDV)
├── AGENTS.md            # Detailed technical porting and architecture logs
└── README.md            # This documentation
```

---

## Building from Source

### Prerequisites
1. **llvm-mos SDK** (`mos-apple2e-clang`) installed and added to your `PATH`.
2. **Node.js** (v18+ recommended) for running asset and disk generation tools.
3. `tools/cadius.exe` is included; no separate Cadius installation or PATH entry is needed.

### Build Command
Simply execute the build batch file:
```batch
build.bat
```

This will automatically:
1. Convert `.zsm` tracks into PSG streams and compressed PSG+FM VZM streams; verify LZ round trips, including independent loop segments.
2. Pack graphics, maps and both music versions into `assets.blob` (136,844 bytes in v1.04).
3. Compile both Slot 2 (`MAIN.BIN`) and Slot 4 (`MAIN4.BIN`) binaries.
4. Use the bundled Cadius to create a fresh 800K ProDOS volume, add `PRODOS`,
   `BASIC.SYSTEM`, and `CLOCK.SYSTEM` from `assets/prodos-system/`, then construct the
   bootable image `x16-hero-vera.hdv`.

The build does not require a prebuilt seed HDV. `assets/MINE.RESCUE` is the four-byte
`HERO` game-directory marker; it is installed at the root of the generated image. Generated
ProDOS directory entries receive local build date/time stamps using the ProDOS Y2K year
encoding. System files retain their source timestamps.

For file-level installation, copy `MAIN.BIN`, `MINE.RESCUE`, and `ASSETS` into the same ProDOS directory. `MINE.RESCUE` must contain the four bytes `HERO`; the game checks the current prefix first, then mounted volume roots. Launching from a subdirectory works when the ProDOS prefix points to that directory. The containing directory is used for high-score I/O. `HISCORE.BIN` is optional and will be created when scores are saved.

### Current CX16-parity details

- Completing a level awards one extra life when below the maximum of 5. Death restarts do
  not award a life.
- Laser collision follows the original corridor limits and wall occlusion. Vertical and
  horizontal bats use separate alignment rules, so a retracting vertical bat is not hit by
  a standing player's laser while a horizontal bat remains reliably hittable.
- TITLE PSG conversion preserves the original YM channel timing: YM ch5/ch6/ch7 map to
  VERA PSG7/8/9 without synthetic retriggers or an extra PSG layer.
- The official `x16-hero-vera.hdv` is initialized with the CX16 factory high-score table.
  To build another image with factory scores, use:

  ```batch
  node tools\build_hdv.mjs --clean-hiscore --output=x16-hero-vera-clear-score.hdv
  ```

  Existing high scores are preserved by normal builds; `--clean-hiscore` restores the CX16
  factory leaderboard.

---

## Credits

- **Original Game**: [x16-hero](https://github.com/joolin1/x16-hero) by **Johan Kårlin** (Clergy Games) for the Commander X16.
- **Apple II VERA Port**: Ported by **anomixer**.
- Built on the infrastructure and PSG sound engine of [TimePilot-IIvera](https://github.com/anomixer/Time-Pilot).
