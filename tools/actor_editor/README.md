# Room actor editor

A small local web app for editing the actors (spawns) in Ocarina of Time rooms,
then rebuilding the ROM. It works on the generated scene assets in
`extracted/<version>/assets/scenes/...` and understands the room `LENGTH_`
defines, so you do not have to touch C by hand.

Scope: **actors only** — add, remove, move, rotate, re-param. Meshes, collisions,
objects, and scene-level actor lists are not edited here.

## Requirements

- WSL (Ubuntu) with the repository at `~/oot`, or any Linux shell with the repo.
- Python 3.10+ (uses only the standard library).
- Run `make setup` once (or use the **Run make setup** button) so
  `extracted/ntsc-1.0/` exists.
- A working build toolchain (`.venv/` from `make venv`) to build the ROM.

## Running

From the repository root:

```bash
python3 tools/actor_editor/server.py --open
```

or from anywhere:

```bash
~/oot/tools/actor_editor/run.sh --open
```

On Windows, double-click `tools\actor_editor\run.cmd` (edit `REPO=~/oot` inside it
if your checkout lives elsewhere).

The UI is served at <http://localhost:8777/>. Useful flags:

| Flag | Meaning |
| --- | --- |
| `--port N` | listen on another port (default `8777`) |
| `--host ADDR` | bind address (default `127.0.0.1`) |
| `--open` | open a browser window |
| `--apply` | reapply the saved edits to `extracted/`, then exit |
| `--verbose` | log HTTP requests |

## Workflow

1. The left sidebar lists every scene, grouped by Overworld / Dungeons /
   Indoors / …, with all of its rooms expanded underneath. Scroll the tree and
   click a room; the **Filter scenes** box at the top is optional.
2. Choose an actor list. Rooms with alternate headers show each list as
   `header N` (the default header is `default header`). Alt headers are the
   variants used by different entrances/time-of-day setups.
3. Edit on the canvas or in the inspector:
   - drag an actor to move it on the X/Z plane (snap 10 units, hold `Alt` for free
     movement),
   - double-click empty space to add the actor selected under **Add actor**
     (it is placed at the view center),
   - click an actor or a row in the **Actors** list to edit its actor id,
     position, rotation, and params numerically,
   - `↑` / `↓` reorder, **Duplicate** / **Delete** (the last remaining actor
     cannot be deleted),
   - `F` fits the view, `Esc` clears the selection, arrow keys nudge by 10
     (hold `Shift` for 100), `Ctrl+S` saves.
   Actor labels use human-readable descriptions from `include/tables/actor_table.h`
   when available; actor ID numbers remain stable even if their source-level
   `ACTOR_*` names are updated.
4. **Save changes** writes the `.inc.c` and updates
   `#define LENGTH_<symbol>` in the room `.h`. Nothing is written until you save.
5. **Revert** restores the list to its original contents.

Saving also stores the list in `tools/actor_editor/edits/<category>/<scene>/<room>/<symbol>.json`
together with the pre-edit file text. The JSON store is the source of truth for
your changes:

- it is reapplied automatically before every build,
- **Apply edits** (top bar) or `--apply` rewrites `extracted/` from the store,
  which is what you want after a `make setup`,
- deleting a JSON file (or pressing **Revert**) drops that edit. If you commit
  the store, the edits travel with the repo.

## Building the ROM

**Build ROM** runs

```
make VERSION=ntsc-1.0 REGION=US -j<cpus>
```

after reapplying the stored edits. **clean build** adds a `make clean` first.
Progress streams into the log panel; **Cancel** terminates the running make.
The resulting ROM is `build/ntsc-1.0/oot-ntsc-1.0.z64` (US, header country `E`);
its size, IPL3 checksum, and country are shown in the top bar.

## Notes and limits

- Unchanged entries are written back byte-for-byte, including extractor macros
  such as `OBJSWITCH_PARAMS(...)` / `ENDOOR_PARAMS(...)`. New or edited entries
  use the extractor's canonical formatting.
- An actor list cannot be saved empty (zero-length arrays are risky).
- Scene header actor lists (`*_scene_*_ActorEntryList`) are outside the room
  scope and are not listed.
- Build state is in memory: restarting the server clears the log, not the edits.

## Self-test

```bash
python3 tools/actor_editor/selftest.py
```

Checks a byte-identical round trip of every actor list in `extracted/`, a
mutation round trip (negative rotations, `0xFFFF` params, insert/delete), and a
temporary-file write with the `LENGTH_` define update.
