#!/usr/bin/env python3
"""Local web app for editing Ocarina of Time room actor lists.

The OoT decomp stores each room's spawns in generated files such as

    extracted/ntsc-1.0/assets/scenes/overworld/spot04/spot04_room_1_03000088_ActorEntryList.inc.c

with the array length kept in the matching room header:

    #define LENGTH_spot04_room_1_03000088_ActorEntryList 9

This server reads/writes those files and mirrors every save into a JSON store
under tools/actor_editor/edits/ so edits survive re-extraction (`make setup`
regenerates `extracted/` from the baserom).

Usage:
    python3 tools/actor_editor/server.py            # start the web UI
    python3 tools/actor_editor/server.py --apply    # reapply stored edits only
"""

from __future__ import annotations

import argparse
import json
import os
import re
import subprocess
import sys
import threading
import traceback
import webbrowser
from datetime import datetime
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
from urllib.parse import parse_qs, urlparse

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
VERSION = os.environ.get("OOT_VERSION", "ntsc-1.0")
REGION = os.environ.get("OOT_REGION", "US")
EXTRACTED = ROOT / "extracted" / VERSION
SCENES_DIR = EXTRACTED / "assets" / "scenes"
EDITS_DIR = HERE / "edits"
WEB_DIR = HERE / "web"
ROM_PATH = ROOT / "build" / VERSION / f"oot-{VERSION}.z64"
SCENE_TABLE = ROOT / "include" / "tables" / "scene_table.h"
ACTOR_TABLE = ROOT / "include" / "tables" / "actor_table.h"

DEFAULT_PORT = 8777
MAX_BODY = 8 * 1024 * 1024

# ---------------------------------------------------------------------------
# Errors / small helpers
# ---------------------------------------------------------------------------


class ApiError(Exception):
    def __init__(self, message: str, status: int = 400):
        super().__init__(message)
        self.status = status


def now_iso() -> str:
    return datetime.now().astimezone().isoformat(timespec="seconds")


def rel(path: Path) -> str:
    try:
        return path.relative_to(ROOT).as_posix()
    except ValueError:
        return path.as_posix()


def atomic_write(path: Path, text: str) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    tmp = path.with_name(path.name + ".tmp-actor-editor")
    tmp.write_text(text, encoding="utf-8")
    os.replace(tmp, path)


def parse_int(value: str) -> int:
    """Parse a C integer literal as emitted by the asset extractor."""
    s = str(value).strip()
    sign = 1
    if s.startswith("-"):
        sign = -1
        s = s[1:].strip()
    elif s.startswith("+"):
        s = s[1:].strip()
    if s.lower().startswith("0x"):
        return sign * int(s, 16)
    return sign * int(s, 10)


# ---------------------------------------------------------------------------
# Actor list parsing / serialising
# ---------------------------------------------------------------------------

ACTOR_ID_RE = re.compile(r"^(ACTOR_[A-Z0-9_]+)\s*,")
VEC_RE = re.compile(
    r"^\{\s*([^,]+?)\s*,\s*([^,]+?)\s*,\s*([^,]+?)\s*\}\s*,\s*//\s*(pos|rot)\b"
)
PARAMS_RE = re.compile(r"^(.*?)\s*,\s*//\s*params\b")
HEX_COMMENT_RE = re.compile(r"/\*\s*0x([0-9A-Fa-f]+)\s*\*/")


def parse_params(text: str):
    """Return (u16 value or None, raw expression)."""
    expr = text.strip()
    base = HEX_COMMENT_RE.sub("", expr).strip()
    comment = HEX_COMMENT_RE.search(expr)
    try:
        return parse_int(base) & 0xFFFF, expr
    except (TypeError, ValueError):
        if comment:
            return int(comment.group(1), 16), expr
        return None, expr


def parse_block(block: list[str]) -> dict | None:
    actor = None
    pos = None
    rot = None
    params = None
    params_raw = None
    for line in block[1:-1]:
        stripped = line.strip()
        if not stripped:
            continue
        match = ACTOR_ID_RE.match(stripped)
        if match and actor is None:
            actor = match.group(1)
            continue
        match = VEC_RE.match(stripped)
        if match:
            values = [parse_int(match.group(i)) for i in (1, 2, 3)]
            if match.group(4) == "pos":
                pos = values
            else:
                rot = values
            continue
        if "// params" in stripped:
            match = PARAMS_RE.match(stripped)
            if match:
                params, params_raw = parse_params(match.group(1))
    if actor is None or pos is None or rot is None:
        return None
    return {
        "actor": actor,
        "pos": pos,
        "rot": rot,
        "params": params,
        "paramsRaw": params_raw,
    }


def parse_text(text: str) -> tuple[list[dict], str]:
    """Return (entries, trailing text).

    Every generated actor list ends with a blank line, and a list may also carry
    other text after the last entry, so callers keep the remainder verbatim.
    """
    lines = text.splitlines(keepends=True)
    entries: list[dict] = []
    index = 0
    tail_start = len(lines)
    while index < len(lines):
        if lines[index].strip() != "{":
            index += 1
            continue
        start = index
        end = index + 1
        while end < len(lines) and not lines[end].lstrip().startswith("}"):
            end += 1
        if end >= len(lines):
            break
        block = lines[start : end + 1]
        entry = parse_block(block)
        if entry is not None:
            entry["raw"] = "".join(block)
            entries.append(entry)
            tail_start = end + 1
        index = end + 1
    return entries, "".join(lines[tail_start:])


def parse_entries_from_text(text: str) -> list[dict]:
    return parse_text(text)[0]


def parse_list_file(path: Path) -> list[dict]:
    return parse_entries_from_text(path.read_text(encoding="utf-8"))


def fmt_hex_s(value: int, nibbles: int = 4) -> str:
    """Mirror the extractor's signed hex formatting (' 0x0000' / '-0x2000')."""
    text = f"{value:0{nibbles}X}"
    if value < 0:
        return "-0x" + text.removeprefix("-")
    return " 0x" + text


def fmt_params(u16: int) -> str:
    if u16 >= 0x8000:
        signed = u16 - 0x10000
        return f"-0x{abs(signed):04X} /* 0x{u16:04X} */"
    return f" 0x{u16:04X}"


def format_entry(entry: dict, index: int) -> str:
    pos = [int(v) for v in entry["pos"]]
    rot = [int(v) for v in entry["rot"]]
    out = [
        "    {\n",
        f"        {entry['actor']},\n",
        "        { " + ", ".join(f"{value:6}" for value in pos) + " }, // pos\n",
        "        { " + ", ".join(fmt_hex_s(value) for value in rot) + " }, // rot\n",
    ]

    params = entry.get("params")
    raw_expr = (entry.get("paramsRaw") or "").strip()
    if params is None:
        out.append(f"        {raw_expr or '0x0000'}, // params\n")
    else:
        u16 = int(params) & 0xFFFF
        reuse = False
        if raw_expr:
            base = HEX_COMMENT_RE.sub("", raw_expr).strip()
            try:
                is_plain_number = True
                parse_int(base)
            except (TypeError, ValueError):
                is_plain_number = False
            if not is_plain_number:
                comment = HEX_COMMENT_RE.search(raw_expr)
                reuse = comment is not None and int(comment.group(1), 16) == u16
        out.append(f"        {raw_expr if reuse else fmt_params(u16)}, // params\n")

    out.append(f"    }}, // {index}\n")
    return "".join(out)


def reindex_raw(raw: str, index: int) -> str:
    """Reuse an untouched entry verbatim, refreshing its trailing index comment."""
    brace = raw.rfind("}")
    if brace < 0:
        return raw
    head, tail = raw[: brace + 1], raw[brace + 1 :]
    match = re.search(r"(\s*,\s*//\s*)\d+", tail)
    if match:
        tail = tail[: match.start()] + match.group(1) + str(index) + tail[match.end() :]
    elif tail.strip() in ("", ","):
        tail = f", // {index}\n"
    return head + tail


def semantic(entry: dict) -> tuple:
    return (
        entry["actor"],
        tuple(int(v) for v in entry["pos"]),
        tuple(int(v) for v in entry["rot"]),
        None if entry.get("params") is None else int(entry["params"]) & 0xFFFF,
    )


def serialise_entries(
    entries: list[dict], existing: list[dict], tail: str = ""
) -> str:
    """Serialise entries, keeping original formatting for unchanged entries."""
    pool = list(existing)
    chunks: list[str] = []
    for index, entry in enumerate(entries):
        wanted = semantic(entry)
        match_index = next(
            (i for i, candidate in enumerate(pool) if semantic(candidate) == wanted),
            None,
        )
        if match_index is not None:
            candidate = pool.pop(match_index)
            chunks.append(reindex_raw(candidate["raw"], index))
        else:
            chunks.append(format_entry(entry, index))
    return "".join(chunks) + tail


def entries_for_json(parsed: list[dict]) -> list[dict]:
    return [
        {
            "actor": entry["actor"],
            "pos": list(entry["pos"]),
            "rot": list(entry["rot"]),
            "params": entry["params"],
            "paramsRaw": entry["paramsRaw"],
        }
        for entry in parsed
    ]


# ---------------------------------------------------------------------------
# Actor / scene tables
# ---------------------------------------------------------------------------

_ACTORS: list[dict] | None = None
_ACTOR_NAMES: set[str] | None = None


def load_actors() -> list[dict]:
    global _ACTORS, _ACTOR_NAMES
    if _ACTORS is not None:
        return _ACTORS

    actors: list[dict] = []
    pattern = re.compile(
        r"/\*\s*0x([0-9A-Fa-f]+)\s*\*/\s*"
        r"(DEFINE_ACTOR_INTERNAL|DEFINE_ACTOR_UNSET|DEFINE_ACTOR)\(([^)]*)\)"
    )
    if ACTOR_TABLE.exists():
        text = ACTOR_TABLE.read_text(encoding="utf-8")
        for match in pattern.finditer(text):
            value = int(match.group(1), 16)
            kind = match.group(2)
            args = [arg.strip() for arg in match.group(3).split(",")]
            if kind == "DEFINE_ACTOR_UNSET":
                enum = args[0]
                actors.append(
                    {
                        "enum": enum,
                        "value": value,
                        "kind": "unset",
                        "overlay": "",
                        "description": "(unused actor id)",
                    }
                )
                continue
            enum = args[1]
            overlay = args[0]
            description = args[3].strip().strip('"') if len(args) > 3 else overlay
            actors.append(
                {
                    "enum": enum,
                    "value": value,
                    "kind": "internal" if kind == "DEFINE_ACTOR_INTERNAL" else "normal",
                    "overlay": overlay,
                    "description": description,
                }
            )
        actors.sort(key=lambda actor: actor["value"])

    _ACTORS = actors
    _ACTOR_NAMES = {actor["enum"] for actor in actors}
    return actors


_SMALL_WORDS = {"of", "the", "and", "in", "to", "at", "on"}
_APOSTROPHES = {
    "Ganons": "Ganon's",
    "Gerudos": "Gerudo's",
    "Zoras": "Zora's",
    "Dekus": "Deku's",
    "Fairys": "Fairy's",
    "Familys": "Family's",
    "Bombchu": "Bombchu",
}


def pretty_scene_name(enum: str) -> str:
    words = enum.removeprefix("SCENE_").replace("_", " ").title().split()
    rendered = []
    for word in words:
        lowered = word.lower()
        if lowered in _SMALL_WORDS and rendered:
            rendered.append(lowered)
        else:
            rendered.append(_APOSTROPHES.get(word, word))
    return " ".join(rendered)


_SCENE_NAMES: dict[str, dict] | None = None


def load_scene_names() -> dict[str, dict]:
    global _SCENE_NAMES
    if _SCENE_NAMES is not None:
        return _SCENE_NAMES

    mapping: dict[str, dict] = {}
    if SCENE_TABLE.exists():
        pattern = re.compile(
            r"/\*\s*0x([0-9A-Fa-f]+)\s*\*/\s*DEFINE_SCENE\(\s*([A-Za-z0-9_]+)\s*,\s*"
            r"[^,]+,\s*(SCENE_[A-Z0-9_]+)"
        )
        for match in pattern.finditer(SCENE_TABLE.read_text(encoding="utf-8")):
            scene_index = int(match.group(1), 16)
            segment = match.group(2)
            enum = match.group(3)
            mapping[segment] = {
                "name": pretty_scene_name(enum),
                "enum": enum,
                "index": scene_index,
            }
    _SCENE_NAMES = mapping
    return mapping


def scene_segment(scene_dir: Path) -> str:
    direct = scene_dir / f"{scene_dir.name}_scene.c"
    if direct.exists():
        return direct.stem
    others = sorted(scene_dir.glob("*_scene.c"))
    if others:
        return others[0].stem
    return f"{scene_dir.name}_scene"


def room_index(room: str) -> int:
    match = re.search(r"_room_(\d+)$", room)
    return int(match.group(1)) if match else 0


def parse_length_defines(header_path: Path) -> dict[str, int]:
    lengths: dict[str, int] = {}
    if not header_path.exists():
        return lengths
    pattern = re.compile(r"#define\s+LENGTH_([A-Za-z0-9_]+)\s+(\d+)")
    for match in pattern.finditer(header_path.read_text(encoding="utf-8")):
        lengths[match.group(1)] = int(match.group(2))
    return lengths


ACTOR_LIST_CMD_RE = re.compile(
    r"SCENE_CMD_ACTOR_LIST\(\s*[^,]+,\s*([A-Za-z0-9_]+)\s*\)"
)


def header_labels(scene_dir: Path, room: str) -> dict[str, list[int]]:
    """Map actor-list symbol -> list of room header indices that use it."""
    references: dict[str, set[int]] = {}

    def collect(path: Path, header: int | None) -> None:
        if header is None or not path.exists():
            return
        text = path.read_text(encoding="utf-8", errors="replace")
        for match in ACTOR_LIST_CMD_RE.finditer(text):
            if match.group(1) != "NULL":
                references.setdefault(match.group(1), set()).add(header)

    collect(scene_dir / f"{room}.inc.c", 0)

    alt_table: dict[str, int] = {}
    for path in scene_dir.glob(f"{room}_*_AltHeaders.inc.c"):
        for line in path.read_text(encoding="utf-8", errors="replace").splitlines():
            match = re.match(r"\s*([A-Za-z0-9_]+)\s*,\s*//\s*(\d+)", line)
            if match and match.group(1) != "NULL":
                alt_table[match.group(1)] = int(match.group(2))

    for path in scene_dir.glob(f"{room}_*_AltHeaders_*_Cmds.inc.c"):
        symbol = path.name[: -len(".inc.c")]
        collect(path, alt_table.get(symbol))

    return {symbol: sorted(headers) for symbol, headers in references.items()}


def header_label(headers: list[int]) -> str:
    if not headers:
        return "unreferenced"
    if headers == [0]:
        return "default header"
    if headers[0] == 0:
        rest = ", ".join(str(value) for value in headers[1:])
        noun = "header" if len(headers) == 2 else "headers"
        return f"default + {noun} {rest}"
    if len(headers) == 1:
        return f"header {headers[0]}"
    return "headers " + ", ".join(str(value) for value in headers)


# ---------------------------------------------------------------------------
# Scene index
# ---------------------------------------------------------------------------

_INDEX: dict | None = None
_INDEX_LOCK = threading.RLock()


def build_index() -> dict:
    names = load_scene_names()
    scenes: list[dict] = []

    if SCENES_DIR.exists():
        for category_dir in sorted(p for p in SCENES_DIR.iterdir() if p.is_dir()):
            for scene_dir in sorted(p for p in category_dir.iterdir() if p.is_dir()):
                rooms: list[dict] = []
                for room_c in sorted(scene_dir.glob("*_room_*.c")):
                    room = room_c.stem
                    list_files = sorted(scene_dir.glob(f"{room}_*_ActorEntryList.inc.c"))
                    plain_list = scene_dir / f"{room}_ActorEntryList.inc.c"
                    if plain_list.exists():
                        list_files.insert(0, plain_list)
                    if not list_files:
                        continue

                    lengths = parse_length_defines(room_c.with_suffix(".h"))
                    references = header_labels(scene_dir, room)
                    lists = []
                    for list_path in list_files:
                        symbol = list_path.name[: -len(".inc.c")]
                        headers = references.get(symbol, [])
                        lists.append(
                            {
                                "symbol": symbol,
                                "length": lengths.get(symbol),
                                "headers": headers,
                                "headerLabel": header_label(headers),
                                "edited": store_path(
                                    category_dir.name, scene_dir.name, room, symbol
                                ).exists(),
                            }
                        )
                    lists.sort(key=lambda item: (item["headers"] or [999], item["symbol"]))
                    rooms.append({"name": room, "index": room_index(room), "lists": lists})

                if not rooms:
                    continue

                info = names.get(scene_segment(scene_dir), {})
                scenes.append(
                    {
                        "key": f"{category_dir.name}/{scene_dir.name}",
                        "category": category_dir.name,
                        "folder": scene_dir.name,
                        "name": info.get("name", scene_dir.name),
                        "enum": info.get("enum", ""),
                        "index": info.get("index", 0xFFFF),
                        "rooms": sorted(rooms, key=lambda room: (room["index"], room["name"])),
                    }
                )

    scenes.sort(key=lambda scene: (scene["index"], scene["name"]))
    return {"scenes": scenes, "extracted": SCENES_DIR.exists()}


def get_index(force: bool = False) -> dict:
    global _INDEX
    with _INDEX_LOCK:
        if _INDEX is None or force:
            _INDEX = build_index()
        return _INDEX


def invalidate_index() -> None:
    global _INDEX
    with _INDEX_LOCK:
        _INDEX = None


# ---------------------------------------------------------------------------
# Editing files
# ---------------------------------------------------------------------------


def store_path(category: str, scene: str, room: str, symbol: str) -> Path:
    return EDITS_DIR / category / scene / room / f"{symbol}.json"


def validate_component(value: str, what: str) -> str:
    if not isinstance(value, str) or not re.fullmatch(r"[A-Za-z0-9_]+", value):
        raise ApiError(f"Invalid {what}: {value!r}")
    return value


def resolve_list(scene_key: str, room: str, symbol: str) -> tuple[str, str, str, Path]:
    if not isinstance(scene_key, str) or not re.fullmatch(r"[A-Za-z0-9_]+/[A-Za-z0-9_]+", scene_key):
        raise ApiError("Invalid scene key.")
    category, scene = scene_key.split("/")
    validate_component(room, "room")
    validate_component(symbol, "actor list")

    if not SCENES_DIR.exists():
        raise ApiError(
            "Room assets are not extracted yet. Run `make setup` (or the Setup button).",
            409,
        )

    list_path = SCENES_DIR / scene_key / f"{symbol}.inc.c"
    if not list_path.exists():
        raise ApiError(f"Actor list file not found: {rel(list_path)}", 404)
    return category, scene, room, list_path


def validate_entries(entries) -> list[dict]:
    if not isinstance(entries, list) or not entries:
        raise ApiError("An actor list cannot be empty.")
    if len(entries) > 1024:
        raise ApiError("Too many actors in one list (max 1024).")

    known = load_actors()
    if not known:
        raise ApiError("Actor table not found (include/tables/actor_table.h).")
    names = _ACTOR_NAMES or set()

    cleaned: list[dict] = []
    for index, entry in enumerate(entries):
        if not isinstance(entry, dict):
            raise ApiError(f"Entry {index}: expected an object.")

        actor = entry.get("actor")
        if actor not in names:
            raise ApiError(f"Entry {index}: unknown actor {actor!r}.")

        pos = entry.get("pos")
        rot = entry.get("rot")
        if not (isinstance(pos, list) and len(pos) == 3):
            raise ApiError(f"Entry {index}: position must be [x, y, z].")
        if not (isinstance(rot, list) and len(rot) == 3):
            raise ApiError(f"Entry {index}: rotation must be [x, y, z].")

        position = []
        for axis, value in zip("xyz", pos):
            try:
                number = int(value)
            except (TypeError, ValueError):
                raise ApiError(f"Entry {index}: position {axis} is not an integer.") from None
            if not -32768 <= number <= 32767:
                raise ApiError(f"Entry {index}: position {axis} is outside the s16 range.")
            position.append(number)

        rotation = []
        for axis, value in zip("xyz", rot):
            try:
                number = int(value)
            except (TypeError, ValueError):
                raise ApiError(f"Entry {index}: rotation {axis} is not an integer.") from None
            if not -32768 <= number <= 32767:
                raise ApiError(f"Entry {index}: rotation {axis} is outside the s16 range.")
            rotation.append(number)

        params = entry.get("params")
        if params is not None:
            try:
                params = int(params)
            except (TypeError, ValueError):
                raise ApiError(f"Entry {index}: params is not an integer.") from None
            if not 0 <= params <= 0xFFFF:
                raise ApiError(f"Entry {index}: params must be between 0x0000 and 0xFFFF.")

        cleaned.append(
            {
                "actor": actor,
                "pos": position,
                "rot": rotation,
                "params": params,
                "paramsRaw": entry.get("paramsRaw"),
            }
        )
    return cleaned


def update_length_define(header_path: Path, symbol: str, count: int) -> None:
    if not header_path.exists():
        raise ApiError(f"Room header not found: {rel(header_path)}")
    header_text = header_path.read_text(encoding="utf-8")
    pattern = re.compile(r"(#define\s+LENGTH_" + re.escape(symbol) + r"\s+)\d+")
    new_header, matches = pattern.subn(
        lambda match: match.group(1) + str(count), header_text, count=1
    )
    if matches == 0:
        raise ApiError(f"Could not find `#define LENGTH_{symbol}` in {rel(header_path)}.")
    atomic_write(header_path, new_header)


def apply_list_file(
    list_path: Path, header_path: Path, symbol: str, entries: list[dict]
) -> None:
    existing, tail = parse_text(list_path.read_text(encoding="utf-8"))
    text = serialise_entries(entries, existing, tail)
    update_length_define(header_path, symbol, len(entries))
    atomic_write(list_path, text)


def save_list(scene_key: str, room: str, symbol: str, entries) -> dict:
    category, scene, room, list_path = resolve_list(scene_key, room, symbol)
    cleaned = validate_entries(entries)
    header_path = list_path.parent / f"{room}.h"
    store = store_path(category, scene, room, symbol)

    original = None
    if store.exists():
        try:
            original = json.loads(store.read_text(encoding="utf-8")).get("original")
        except (OSError, ValueError):
            original = None
    if original is None:
        original = list_path.read_text(encoding="utf-8")

    apply_list_file(list_path, header_path, symbol, cleaned)

    payload = {
        "version": 1,
        "scene": scene_key,
        "room": room,
        "symbol": symbol,
        "updated": now_iso(),
        "entries": cleaned,
        "original": original,
    }
    atomic_write(store, json.dumps(payload, indent=1) + "\n")

    update_index_entry(scene_key, room, symbol, len(cleaned), edited=True)

    return {
        "ok": True,
        "length": len(cleaned),
        "edited": True,
        "store": rel(store),
        "file": rel(list_path),
        "updated": payload["updated"],
    }


def update_index_entry(
    scene_key: str, room: str, symbol: str, length: int, edited: bool
) -> None:
    with _INDEX_LOCK:
        if _INDEX is None:
            return
        for scene in _INDEX["scenes"]:
            if scene["key"] != scene_key:
                continue
            for room_entry in scene["rooms"]:
                if room_entry["name"] != room:
                    continue
                for item in room_entry["lists"]:
                    if item["symbol"] == symbol:
                        item["length"] = length
                        item["edited"] = edited


def revert_list(scene_key: str, room: str, symbol: str) -> dict:
    category, scene, room, list_path = resolve_list(scene_key, room, symbol)
    store = store_path(category, scene, room, symbol)
    if not store.exists():
        raise ApiError("There is no saved edit for this actor list.", 404)

    data = json.loads(store.read_text(encoding="utf-8"))
    original = data.get("original")
    if original is None:
        raise ApiError("The stored edit has no original snapshot to restore.")

    entries = parse_entries_from_text(original)
    header_path = list_path.parent / f"{room}.h"
    update_length_define(header_path, symbol, len(entries))
    atomic_write(list_path, original)
    store.unlink()
    update_index_entry(scene_key, room, symbol, len(entries), edited=False)
    return {"ok": True, "length": len(entries), "edited": False, "file": rel(list_path)}


def reapply_all() -> list[dict]:
    results: list[dict] = []
    if not EDITS_DIR.exists():
        return results

    for path in sorted(EDITS_DIR.rglob("*.json")):
        try:
            data = json.loads(path.read_text(encoding="utf-8"))
            scene_key = data["scene"]
            room = data["room"]
            symbol = data["symbol"]
            entries = validate_entries(data["entries"])
            category, scene, room, list_path = resolve_list(scene_key, room, symbol)
            apply_list_file(list_path, list_path.parent / f"{room}.h", symbol, entries)
            results.append(
                {
                    "file": rel(path),
                    "scene": scene_key,
                    "room": room,
                    "symbol": symbol,
                    "ok": True,
                    "count": len(entries),
                }
            )
        except Exception as exc:  # keep going so one bad store cannot block a build
            results.append({"file": rel(path), "ok": False, "error": str(exc)})
    invalidate_index()
    return results


def list_edits() -> list[dict]:
    items: list[dict] = []
    if not EDITS_DIR.exists():
        return items
    for path in sorted(EDITS_DIR.rglob("*.json")):
        try:
            data = json.loads(path.read_text(encoding="utf-8"))
            items.append(
                {
                    "file": rel(path),
                    "scene": data.get("scene"),
                    "room": data.get("room"),
                    "symbol": data.get("symbol"),
                    "count": len(data.get("entries") or []),
                    "updated": data.get("updated"),
                }
            )
        except (OSError, ValueError) as exc:
            items.append({"file": rel(path), "error": str(exc)})
    return items


# ---------------------------------------------------------------------------
# Status / ROM info
# ---------------------------------------------------------------------------


def rom_info() -> dict:
    info: dict = {"path": rel(ROM_PATH), "exists": ROM_PATH.exists()}
    if not ROM_PATH.exists():
        return info
    stat = ROM_PATH.stat()
    info.update(
        {
            "size": stat.st_size,
            "mtime": datetime.fromtimestamp(stat.st_mtime).astimezone().isoformat(
                timespec="seconds"
            ),
        }
    )
    with ROM_PATH.open("rb") as handle:
        header = handle.read(0x40)
    if len(header) >= 0x18:
        info["checksum"] = header[0x10:0x18].hex().upper()
    if len(header) >= 0x3F:
        country = header[0x3E]
        info["country"] = chr(country) if 0x20 <= country <= 0x7E else f"0x{country:02X}"
    return info


def repo_status() -> dict:
    status = {
        "root": ROOT.as_posix(),
        "version": VERSION,
        "region": REGION,
        "extracted": SCENES_DIR.exists(),
        "rom": rom_info(),
        "pendingEdits": 0,
        "actors": len(load_actors()),
        "buildRunning": JOB["running"],
        "buildTarget": JOB["target"],
    }
    if EDITS_DIR.exists():
        status["pendingEdits"] = sum(1 for _ in EDITS_DIR.rglob("*.json"))

    index = get_index()
    status["roomCount"] = sum(len(scene["rooms"]) for scene in index["scenes"])
    status["listCount"] = sum(
        len(room["lists"]) for scene in index["scenes"] for room in scene["rooms"]
    )
    status["sceneCount"] = len(index["scenes"])

    try:
        result = subprocess.run(
            ["git", "status", "--porcelain"],
            cwd=ROOT,
            capture_output=True,
            text=True,
            timeout=5,
        )
        status["gitDirty"] = len([line for line in result.stdout.splitlines() if line.strip()])
    except Exception:
        status["gitDirty"] = None
    return status


# ---------------------------------------------------------------------------
# Build job runner
# ---------------------------------------------------------------------------

JOB = {
    "id": 0,
    "running": False,
    "target": None,
    "lines": [],
    "ok": None,
    "returncode": None,
    "startedAt": None,
    "finishedAt": None,
}
JOB_LOCK = threading.Lock()
JOB_PROC: dict[str, subprocess.Popen | None] = {"proc": None}


def job_append(line: str) -> None:
    with JOB_LOCK:
        JOB["lines"].append(line)


def start_job(target: str, clean: bool = False) -> dict:
    with JOB_LOCK:
        if JOB["running"]:
            raise ApiError("A build is already running.", 409)
        JOB.update(
            {
                "id": JOB["id"] + 1,
                "running": True,
                "target": target,
                "lines": [],
                "ok": None,
                "returncode": None,
                "startedAt": now_iso(),
                "finishedAt": None,
            }
        )
        job_id = JOB["id"]
    threading.Thread(target=run_job, args=(job_id, target, clean), daemon=True).start()
    return {"ok": True, "id": job_id, "target": target}


def run_job(job_id: int, target: str, clean: bool) -> None:
    ok = True
    returncode = 0
    try:
        if target == "setup":
            commands = [["make", "setup", f"VERSION={VERSION}"]]
        else:
            commands = []
            if clean:
                commands.append(["make", "clean", f"VERSION={VERSION}"])
            commands.append(
                [
                    "make",
                    f"VERSION={VERSION}",
                    f"REGION={REGION}",
                    f"-j{max(1, os.cpu_count() or 4)}",
                ]
            )
            job_append("Applying saved actor edits...")
            for result in reapply_all():
                if result["ok"]:
                    job_append(
                        f"[apply] {result['symbol']}: {result['count']} actors "
                        f"({result['file']})"
                    )
                else:
                    job_append(f"[apply] FAILED {result['file']}: {result['error']}")
                    ok = False

        for command in commands:
            if not ok:
                break
            job_append("$ " + " ".join(command))
            process = subprocess.Popen(
                command,
                cwd=ROOT,
                stdout=subprocess.PIPE,
                stderr=subprocess.STDOUT,
                text=True,
                bufsize=1,
                errors="replace",
            )
            JOB_PROC["proc"] = process
            assert process.stdout is not None
            for line in process.stdout:
                job_append(line.rstrip("\r\n"))
            returncode = process.wait()
            job_append(f"[exit {returncode}]")
            if returncode != 0:
                ok = False
    except Exception as exc:
        traceback.print_exc()
        job_append(f"[error] {type(exc).__name__}: {exc}")
        ok = False
        returncode = -1
    finally:
        JOB_PROC["proc"] = None
        if ok and target == "build":
            info = rom_info()
            job_append(
                f"ROM: {info.get('path')} "
                f"checksum={info.get('checksum')} "
                f"country={info.get('country')}"
            )
        job_append("Build finished." if ok else "Build failed.")
        with JOB_LOCK:
            JOB["running"] = False
            JOB["ok"] = ok
            JOB["returncode"] = returncode
            JOB["finishedAt"] = now_iso()
        invalidate_index()


def cancel_job() -> dict:
    process = JOB_PROC.get("proc")
    if process is None or process.poll() is not None:
        raise ApiError("No build is running.", 409)
    process.terminate()
    return {"ok": True}


# ---------------------------------------------------------------------------
# HTTP layer
# ---------------------------------------------------------------------------

MIME_TYPES = {
    ".html": "text/html; charset=utf-8",
    ".js": "text/javascript; charset=utf-8",
    ".css": "text/css; charset=utf-8",
    ".json": "application/json; charset=utf-8",
    ".svg": "image/svg+xml",
    ".png": "image/png",
    ".ico": "image/x-icon",
}


def json_bytes(payload) -> bytes:
    return json.dumps(payload, ensure_ascii=False).encode("utf-8")


class Handler(BaseHTTPRequestHandler):
    server_version = "OoTActorEditor/1.0"
    verbose = False

    # -- plumbing ---------------------------------------------------------

    def log_message(self, fmt: str, *args) -> None:  # noqa: A003
        if self.verbose:
            super().log_message(fmt, *args)

    def send_json(self, payload, status: int = 200) -> None:
        body = json_bytes(payload)
        try:
            self.send_response(status)
            self.send_header("Content-Type", "application/json; charset=utf-8")
            self.send_header("Content-Length", str(len(body)))
            self.send_header("Cache-Control", "no-store")
            self.end_headers()
            self.wfile.write(body)
        except (BrokenPipeError, ConnectionResetError):
            # The browser closed the connection (reload, cancelled fetch, ...).
            self.close_connection = True

    def read_json(self) -> dict:
        try:
            length = int(self.headers.get("Content-Length") or "0")
        except ValueError:
            raise ApiError("Invalid Content-Length.") from None
        if length > MAX_BODY:
            raise ApiError("Request body too large.", 413)
        raw = self.rfile.read(length) if length else b"{}"
        try:
            payload = json.loads(raw or b"{}")
        except ValueError as exc:
            raise ApiError(f"Invalid JSON body: {exc}") from None
        if not isinstance(payload, dict):
            raise ApiError("Request body must be a JSON object.")
        return payload

    def serve_static(self, path: str) -> None:
        name = {
            "/": "index.html",
            "/index.html": "index.html",
            "/app.js": "app.js",
            "/style.css": "style.css",
        }.get(path)
        if name is None:
            self.send_error(404, "Not found")
            return
        file_path = WEB_DIR / name
        if not file_path.exists():
            self.send_error(404, f"Missing {name}")
            return
        body = file_path.read_bytes()
        try:
            self.send_response(200)
            self.send_header(
                "Content-Type", MIME_TYPES.get(file_path.suffix, "application/octet-stream")
            )
            self.send_header("Content-Length", str(len(body)))
            self.send_header("Cache-Control", "no-store")
            self.end_headers()
            self.wfile.write(body)
        except (BrokenPipeError, ConnectionResetError):
            self.close_connection = True

    # -- routes -----------------------------------------------------------

    def do_GET(self) -> None:  # noqa: N802
        parsed = urlparse(self.path)
        if not parsed.path.startswith("/api/"):
            self.serve_static(parsed.path)
            return

        route = parsed.path[len("/api/") :]
        query = parse_qs(parsed.query)
        try:
            payload = self.api_get(route, query)
            self.send_json(payload)
        except ApiError as exc:
            self.send_json({"ok": False, "error": str(exc)}, exc.status)
        except Exception as exc:  # pragma: no cover - defensive
            traceback.print_exc()
            self.send_json(
                {"ok": False, "error": f"{type(exc).__name__}: {exc}"}, 500
            )

    def do_POST(self) -> None:  # noqa: N802
        parsed = urlparse(self.path)
        route = parsed.path[len("/api/") :] if parsed.path.startswith("/api/") else ""
        try:
            body = self.read_json()
            payload = self.api_post(route, body)
            self.send_json(payload)
        except ApiError as exc:
            self.send_json({"ok": False, "error": str(exc)}, exc.status)
        except Exception as exc:  # pragma: no cover - defensive
            traceback.print_exc()
            self.send_json(
                {"ok": False, "error": f"{type(exc).__name__}: {exc}"}, 500
            )

    # -- GET handlers -----------------------------------------------------

    def api_get(self, route: str, query: dict) -> dict:
        if route == "status":
            return repo_status()

        if route == "scenes":
            return get_index()

        if route == "actors":
            return {"actors": load_actors()}

        if route == "edits":
            return {"edits": list_edits()}

        if route == "list":
            scene_key = (query.get("scene") or [""])[0]
            room = (query.get("room") or [""])[0]
            symbol = (query.get("symbol") or [""])[0]
            category, scene, room, list_path = resolve_list(scene_key, room, symbol)

            parsed = parse_list_file(list_path)
            store = store_path(category, scene, room, symbol)
            references = header_labels(list_path.parent, room)
            headers = references.get(symbol, [])

            store_updated = None
            if store.exists():
                try:
                    store_updated = json.loads(store.read_text(encoding="utf-8")).get(
                        "updated"
                    )
                except (OSError, ValueError):
                    store_updated = None

            return {
                "ok": True,
                "scene": scene_key,
                "room": room,
                "symbol": symbol,
                "file": rel(list_path),
                "headerFile": rel(list_path.parent / f"{room}.h"),
                "headers": headers,
                "headerLabel": header_label(headers),
                "entries": entries_for_json(parsed),
                "length": len(parsed),
                "edited": store.exists(),
                "updated": store_updated,
            }

        if route == "build":
            since = int((query.get("since") or ["0"])[0] or 0)
            with JOB_LOCK:
                lines = JOB["lines"][since:]
                return {
                    "id": JOB["id"],
                    "running": JOB["running"],
                    "target": JOB["target"],
                    "ok": JOB["ok"],
                    "returncode": JOB["returncode"],
                    "startedAt": JOB["startedAt"],
                    "finishedAt": JOB["finishedAt"],
                    "lines": lines,
                    "next": since + len(lines),
                    "rom": rom_info(),
                }

        raise ApiError(f"Unknown API route: {route}", 404)

    # -- POST handlers ----------------------------------------------------

    def api_post(self, route: str, body: dict) -> dict:
        if route == "list":
            return save_list(
                body.get("scene", ""),
                body.get("room", ""),
                body.get("symbol", ""),
                body.get("entries"),
            )

        if route == "revert":
            return revert_list(
                body.get("scene", ""), body.get("room", ""), body.get("symbol", "")
            )

        if route == "reapply":
            return {"ok": True, "results": reapply_all()}

        if route == "refresh":
            invalidate_index()
            return {"ok": True}

        if route == "build":
            return start_job("build", bool(body.get("clean")))

        if route == "setup":
            return start_job("setup")

        if route == "cancel":
            return cancel_job()

        raise ApiError(f"Unknown API route: {route}", 404)


class Server(ThreadingHTTPServer):
    daemon_threads = True

    def __init__(self, address, handler, verbose: bool = False):
        handler.verbose = verbose
        super().__init__(address, handler)


# ---------------------------------------------------------------------------
# CLI
# ---------------------------------------------------------------------------


def open_browser(url: str) -> None:
    for command in (
        ["cmd.exe", "/c", "start", "", url],
        ["wslview", url],
        ["xdg-open", url],
    ):
        try:
            subprocess.Popen(
                command,
                stdout=subprocess.DEVNULL,
                stderr=subprocess.DEVNULL,
                start_new_session=True,
            )
            return
        except OSError:
            continue


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--port", type=int, default=DEFAULT_PORT)
    parser.add_argument("--host", default="127.0.0.1")
    parser.add_argument("--open", action="store_true", help="open a browser window")
    parser.add_argument(
        "--apply",
        action="store_true",
        help="reapply the stored edits to extracted/ and exit",
    )
    parser.add_argument("--verbose", action="store_true")
    args = parser.parse_args(argv)

    if not (ROOT / "Makefile").exists():
        print(f"error: {ROOT} does not look like the oot repository", file=sys.stderr)
        return 2

    if args.apply:
        results = reapply_all()
        if not results:
            print("No stored actor edits.")
            return 0
        failed = 0
        for result in results:
            if result["ok"]:
                print(f"applied {result['symbol']} ({result['count']} actors)")
            else:
                failed += 1
                print(f"FAILED  {result['file']}: {result['error']}", file=sys.stderr)
        return 1 if failed else 0

    load_actors()
    load_scene_names()

    try:
        server = Server((args.host, args.port), Handler, verbose=args.verbose)
    except OSError as exc:
        print(
            f"error: cannot listen on {args.host}:{args.port} ({exc.strerror or exc}).\n"
            f"       A copy of the editor may already be running - open "
            f"http://localhost:{args.port}/ or pass --port {args.port + 1}.",
            file=sys.stderr,
        )
        return 2
    url = f"http://localhost:{args.port}/"
    print(f"OoT room actor editor running at {url}")
    if not SCENES_DIR.exists():
        print(
            "warning: extracted room assets are missing; run `make setup` first",
            file=sys.stderr,
        )
    print("Press Ctrl+C to stop.")
    if args.open:
        open_browser(url)
    try:
        server.serve_forever()
    except KeyboardInterrupt:
        print("\nbye")
    finally:
        server.server_close()
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
