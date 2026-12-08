# Perf test saves

Handcrafted SRAM images that drop Link **directly** into the scenes where
framerate dips were reported: Hyrule Field, the Market, the three weather
scenes, all eight boss arenas, and Ganon's Tower.

Each save is a complete 32 KiB N64 SRAM image. Two files are produced per
scene:

| File | Format | Use with |
|------|--------|----------|
| `<name>.srm` | raw big-endian SRAM | mupen64plus, RetroArch (mupen64plus-next), ares, ... |
| `<name>.sra` | same image with every 4-byte word byte-reversed | Project64 3.x |

Project64 3.x stores SRAM as an array of native-endian 32-bit words, so its
`.sra` is the raw image with each 4-byte word byte-swapped. The game's default
SRAM header makes this visible: raw bytes `00 00 00 98 09 10 21 5A ...` appear
on disk as `98 00 00 00 5A 21 10 09 ...`. Use the `.sra` file for Project64
3.x. For emulators that expect a raw `.sra` (such as Project64 1.x/2.x), use
the `.srm` file renamed to `.sra` instead.

## Why a code hook is needed

`Sram_OpenSave` (`src/code/z_sram.c`) does **not** use the entrance index
stored in a save. It replaces it with a fixed spawn derived from
`playerData.savedSceneId`:

* dungeon scene → that dungeon's front door
* boss scene → the parent dungeon's entrance
* any other scene → Temple of Time (adult) / Link's House (child)

That means a plain save can only ever start at a dungeon door, the Temple of
Time, or Link's House. Hyrule Field, the Market, Lake Hylia, Zora's Domain and
the boss rooms are unreachable this way.

To allow exact spawns, `include/perf.h` now has **`PERF_DEV_SAVE_WARP`**
(default `1`). When a save's `playerData.unk_58` (an unused field) begins with
`"OOTW"`, `Sram_OpenSave` keeps the save's own `entranceIndex` instead of
deriving one. Normal saves never contain the marker, so their behaviour is
unchanged, and the check is a single comparison at file-load time, so it has no
effect on measured frame times.

## The save set

All saves are written to **file 1** and use a placeholder name (`TEST`).

| # | File | Scene | Link | Time | Notes |
|---|------|-------|------|------|-------|
| 01 | `01_hyrule_field_day` | Hyrule Field | adult | 10:00 | open-field actor / effect-light stress |
| 02 | `02_hyrule_field_night` | Hyrule Field | child | 22:00 | night lighting + Stalchildren; stones set to select the child-night layer |
| 03 | `03_market_day` | Market | child | 10:00 | densest soft-sprite scene |
| 04 | `04_market_night` | Market (night) | child | 22:00 | soft sprites + night lighting |
| 05 | `05_kakariko_storm` | Kakariko Village | adult | 10:00 | thunderstorm: rain drops, rings, lightning |
| 06 | `06_lake_hylia_rain` | Lake Hylia | adult | 10:00 | rain drops + rings (drained-lake adult layer) |
| 07 | `07_zoras_domain_snow` | Zora's Domain | adult | 10:00 | snowflakes (frozen adult layer) |
| 08 | `08_deku_tree_boss` | Deku Tree boss | child | 10:00 | Gohma |
| 09 | `09_dodongos_cavern_boss` | Dodongo's Cavern boss | child | 10:00 | King Dodongo |
| 10 | `10_jabu_jabu_boss` | Jabu-Jabu boss | child | 10:00 | Barinade |
| 11 | `11_forest_temple_boss` | Forest Temple boss | adult | 10:00 | Phantom Ganon |
| 12 | `12_fire_temple_boss` | Fire Temple boss | adult | 10:00 | Volvagia |
| 13 | `13_water_temple_boss` | Water Temple boss | adult | 10:00 | Morpha |
| 14 | `14_shadow_temple_boss` | Shadow Temple boss | adult | 10:00 | Bongo Bongo |
| 15 | `15_spirit_temple_boss` | Spirit Temple boss | adult | 10:00 | Twinrova |
| 16 | `16_ganons_tower` | Ganon's Tower | adult | 10:00 | large set piece |

The generated data (entrance index, spawn number, scene id) is printed by the
generator. Adult saves carry 20 hearts, double magic, the Master Sword, Hylian
shield, Hover Boots, bow/hookshot/ocarina, and all medallions and songs. Child
saves carry 6 hearts, the Kokiri sword, Deku shield, slingshot, boomerang and
Fairy Ocarina.

Scene-specific state:

* **Kakariko storm** — sets adult temple-warp flags `0x48`/`0x49`/`0x4A` and
  leaves the Shadow medallion unset, which is what keeps the thunderstorm
  weather tag alive. The spawn is inside the tag's radius.
* **Lake Hylia rain** — the rain weather tag only exists in the adult day scene
  layer (the drained lake), so this save is adult with `ENTR_LAKE_HYLIA_1`.
  The Water Temple warp flag `0x4A` is left clear, which keeps the tag alive.
  A child daytime save uses the base scene header, which has no weather tag.
* **Zora's Domain snow** — the snow weather tag only exists in the adult day
  scene layer (the frozen domain), so this save is adult with
  `ENTR_ZORAS_DOMAIN_0`. The Water Temple warp flag `0x4A` is left clear, which
  keeps the tag alive.
* **Spirit Temple boss** — uses spawn 2 (`ENTR_SPIRIT_TEMPLE_BOSS_2`) so Link
  starts in room 3, which contains only `Boss_Tw` (Twinrova). Spawn 0 starts in
  room 1, which is the Nabooru Iron Knuckle fight.
* **Hyrule Field night** — child Hyrule Field picks its scene layer from the
  three Spiritual Stones rather than the clock, so the save includes them.

## Installing a save

Always close the emulator before copying — it rewrites SRAM when it exits.

### Project64 3.x

Project64 3.x keeps one folder per ROM under its `Save` directory, named
`THE LEGEND OF ZELDA-<hash>`, with a fixed `THE LEGEND OF ZELDA.sra` inside.
Project64 only ever reads the file with that exact name — a file copied in as
`01_hyrule_field_day.sra` is ignored, and file select stays empty. A
never-saved game has a 16-byte header-only `.sra`; replacing it with a 32 KiB
image makes file 1 appear.

The folder hash cannot be computed reliably from the ROM file, so let
Project64 create/use the folder first:

1. Launch the ROM once, reach file select, then quit normally.
2. Find the folder Project64 used. If you are unsure which one it is, run the
   helper below and pass `-ResetFolder`; it lists candidates.
3. Replace its `THE LEGEND OF ZELDA.sra` with the `<name>.sra` from
   `perf_saves`.
4. Relaunch and choose file 1 (it appears as `TEST`).

If Project64 is installed under `Program Files`, replacing the file may require
an elevated Explorer or PowerShell. On this machine the save root is
`C:\Program Files (x86)\Project64 3.0\Save\`.

An empty Project64 3.x `.sra` starts with `98 00 00 00 5A 21 10 09 41 44 4C 45`
while a raw image starts with `00 00 00 98 09 10 21 5A 45 4C 44 41`; if the
file still has the raw header after copying, it is the wrong format.

#### Automated install (Windows)

`tools/perf_saves/install_pj64_save.ps1` closes Project64, finds the per-game
folder, backs up the current save, copies the requested `.sra`, and verifies
the size, byte order and checksum:

```powershell
powershell -ExecutionPolicy Bypass -File tools\perf_saves\install_pj64_save.ps1 05_kakariko_storm
```

The chosen folder is cached in `%LOCALAPPDATA%\oot-perf\pj64_save_dir.txt`.
If a ROM rebuild makes Project64 switch folders, re-detect with:

```powershell
powershell -ExecutionPolicy Bypass -File tools\perf_saves\install_pj64_save.ps1 05_kakariko_storm -ResetFolder
```

You can also target a folder explicitly:

```powershell
powershell -ExecutionPolicy Bypass -File tools\perf_saves\install_pj64_save.ps1 05_kakariko_storm -SaveDir 'C:\Program Files (x86)\Project64 3.0\Save\THE LEGEND OF ZELDA-<hash>'
```

Run it from a normal PowerShell window; if the copy fails with access denied,
run PowerShell as Administrator.

### Other emulators

Copy the `.srm` file into the emulator's SRAM/save directory and **rename it to
match the ROM file name** (without the `.z64` extension). Examples for a ROM
named `oot-ntsc-1.0.z64`:

| Emulator | Target path |
|----------|-------------|
| mupen64plus | `<save dir>/oot-ntsc-1.0.srm` |
| ares | `saves/oot-ntsc-1.0.srm` |
| RetroArch (mupen64plus-next) | `<save dir>/oot-ntsc-1.0.srm` |

From Windows, the files are at:

```
\\wsl.localhost\Ubuntu\home\troylambert\oot\perf_saves\
```

Back up your existing SRAM first: each of these images replaces file 1.
Use a fresh memory card / save directory if you want to keep your real saves.

## Using the saves

1. Build the ROM you want to measure:

   ```sh
   make -j$(nproc) VERSION=ntsc-1.0              # normal build
   make -j$(nproc) VERSION=ntsc-1.0 PROFILING=1  # build with the speed meter
   ```

2. Install the save for the scene you want, start the ROM, choose **file 1**.
3. Wait a few seconds for the scene to settle (weather takes a moment to ramp
   up; boss intro cutscenes may play first).

Expected ROM checksums with the hook in place:

| Build | Checksum |
|-------|----------|
| `build/ntsc-1.0/oot-ntsc-1.0.z64` | `A3857006 249CFDC1` |
| `build/ntsc-1.0-profiling/oot-ntsc-1.0.z64` | `A3080776 D219B183` |

## Caveats

* These are **snapshots**, not finished playthroughs. Dungeons have no maps,
  keys or completed flags, and killing a boss will not record a medallion.
  That is intentional: it keeps the scene in its normal (un-cleared) state.
* A save only occupies file 1. Copy it to another file name and regenerate the
  SRAM image if you need more than one at a time, or just re-copy between runs.
* Loading a save writes the marker into `playerData.unk_58`. Saving again keeps
  it, so a save made from one of these test files remains warpable.
* The game rewrites `entranceIndex` from `savedSceneId` for non-marked saves.
  Do not use these files to test normal save loading.
* Boss scenes normally expect the parent dungeon to be loaded with specific
  flags. Some bosses may behave oddly (missing intro, immediate aggro) because
  the dungeon was never entered. That does not affect rendering cost.

## Regenerating

```sh
python3 tools/perf_saves/make_perf_saves.py
```

The script reads `include/tables/entrance_table.h` and
`include/tables/scene_table.h`, so entrance/scene indices stay in sync with the
codebase. To add or change a spawn, edit the `SAVES` list at the bottom of the
script. The save layout constants mirror `include/save.h`; the checksum is the
16-bit sum of the `Save` structure as big-endian `u16` values with the checksum
field zeroed. The script writes the raw image as `.srm` and the byte-swapped
Project64 image as `.sra`.

## Disabling the hook

Set

```c
#define PERF_DEV_SAVE_WARP 0
```

in `include/perf.h` and rebuild. Saves then fall back to the vanilla spawn rules
(Temple of Time / Link's House / dungeon entrances), and the extra comparison
disappears from the ROM.
