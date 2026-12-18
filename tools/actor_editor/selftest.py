#!/usr/bin/env python3
"""Sanity checks for the actor list parser/serialiser.

Run with the repo root as cwd:
    python3 tools/actor_editor/selftest.py
"""

from __future__ import annotations

import sys
import tempfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))

import server  # noqa: E402


def check_round_trip() -> int:
    files = sorted(server.SCENES_DIR.rglob("*_ActorEntryList.inc.c"))
    if not files:
        print("no actor list files found; is extracted/ missing?")
        return 1

    failures = 0
    total_entries = 0
    for path in files:
        text = path.read_text(encoding="utf-8")
        entries, tail = server.parse_text(text)
        total_entries += len(entries)
        rerendered = server.serialise_entries(entries, entries, tail)
        if rerendered != text:
            failures += 1
            print(f"round-trip mismatch: {server.rel(path)}")
            for line_number, (a, b) in enumerate(
                zip(text.splitlines(), rerendered.splitlines()), start=1
            ):
                if a != b:
                    print(f"  line {line_number}:\n    file: {a!r}\n    ours: {b!r}")
                    break
            if len(text.splitlines()) != len(rerendered.splitlines()):
                print(
                    f"  line count differs: {len(text.splitlines())} -> "
                    f"{len(rerendered.splitlines())}"
                )
    print(f"{len(files)} actor lists, {total_entries} entries, {failures} mismatches")
    return 1 if failures else 0


def check_edit_round_trip() -> int:
    sample = server.SCENES_DIR / "overworld" / "spot04" / "spot04_room_1_03000088_ActorEntryList.inc.c"
    if not sample.exists():
        print("sample list missing (spot04); skipping mutation test")
        return 0

    original = sample.read_text(encoding="utf-8")
    entries = server.parse_list_file(sample)
    entries[0]["pos"] = [entries[0]["pos"][0] + 123, entries[0]["pos"][1], entries[0]["pos"][2]]
    entries[1]["rot"] = [0, -0x2000, 0]
    entries[2]["params"] = 0xFFFF
    entries.insert(1, {
        "actor": "ACTOR_EN_DEKUBABA",
        "pos": [1, 2, 3],
        "rot": [0, 0, 0],
        "params": 7,
        "paramsRaw": None,
    })
    del entries[-1]

    rendered = server.serialise_entries(
        entries, server.parse_entries_from_text(original), server.parse_text(original)[1]
    )
    reparsed = server.parse_entries_from_text(rendered)
    assert len(reparsed) == len(entries), (len(reparsed), len(entries))
    for index, (before, after) in enumerate(zip(entries, reparsed)):
        assert before["actor"] == after["actor"], index
        assert before["pos"] == after["pos"], index
        assert before["rot"] == after["rot"], index
        assert before["params"] == after["params"], index
    assert "-0x2000" in rendered
    assert "/* 0xFFFF */" in rendered
    print(f"mutation round-trip ok ({len(entries)} entries, {len(rendered)} bytes)")
    return 0


def check_file_write() -> int:
    sample = server.SCENES_DIR / "overworld" / "spot04" / "spot04_room_1_03000088_ActorEntryList.inc.c"
    header = sample.parent / "spot04_room_1.h"
    if not sample.exists() or not header.exists():
        print("sample list/header missing; skipping write test")
        return 0

    with tempfile.TemporaryDirectory() as tmp:
        tmp_path = Path(tmp)
        list_copy = tmp_path / sample.name
        header_copy = tmp_path / header.name
        list_copy.write_text(sample.read_text(encoding="utf-8"), encoding="utf-8")
        header_copy.write_text(header.read_text(encoding="utf-8"), encoding="utf-8")

        entries = server.parse_list_file(list_copy)
        entries.append(
            {
                "actor": "ACTOR_EN_ITEM00",
                "pos": [10, 20, 30],
                "rot": [0, 0x4000, 0],
                "params": 0x0003,
                "paramsRaw": None,
            }
        )
        server.apply_list_file(
            list_copy, header_copy, sample.name[: -len(".inc.c")], entries
        )

        text = list_copy.read_text(encoding="utf-8")
        assert f"// {len(entries) - 1}\n" in text
        assert "EN_ITEM00" in text
        parsed = server.parse_entries_from_text(text)
        assert len(parsed) == len(entries)

        header_text = header_copy.read_text(encoding="utf-8")
        expected = f"#define LENGTH_{sample.name[:-len('.inc.c')]} {len(entries)}"
        assert expected in header_text, header_text[:400]
        print("file write + LENGTH update ok")
    return 0


def check_actor_descriptions() -> int:
    actors = {actor["enum"]: actor for actor in server.load_actors()}
    actor = actors["ACTOR_ADULT_MALON_RANCH"]
    assert actor["description"] == "Adult Malon (Ranch)", actor
    print("actor table description parsing ok")
    return 0


def main() -> int:
    failures = 0
    failures += check_round_trip()
    failures += check_edit_round_trip()
    failures += check_file_write()
    failures += check_actor_descriptions()
    print("OK" if failures == 0 else f"{failures} failure(s)")
    return 1 if failures else 0


if __name__ == "__main__":
    raise SystemExit(main())
