#!/usr/bin/env python3
"""Lower each instrument track in an assembled sequence by one octave.

This runs on the C-preprocessed sequence assembly, i.e. after pitch macros such
as PITCH_C4 have been expanded to their numeric values.

A "track" is a `.channel` block together with everything it can reach through
`ldlayer`, `rldlayer` and `call` instructions. If any note in a track is
already in the lowest octave (pitch 0-11), that whole track is left alone;
otherwise every note in the track is transposed down 12 semitones.

Blocks can be shared between tracks, most commonly `call` subroutines. Such a
block is only transposed when every track that reaches it is being
transposed, so a shared block never changes the pitch of a track that has to
stay in its original octave.

The SFX/ambience/logic sequences are intentionally not transposed.
"""

import os
import re
import sys

NOTE_RE = re.compile(r"^(\s*)(notedv|notevg|notedvg|noteldv|shortdv|shortvg|shortdvg)(\s+)([0-9]+)(?=[,\s])")
CHANNEL_RE = re.compile(r"^\.channel\s+(\w+)")
LAYER_RE = re.compile(r"^\.layer\s+(\w+)")
DIRECTIVE_RE = re.compile(r"^\.(?!channel|layer)\w+")
REFERENCE_RE = re.compile(r"^\s*(?:call|ldlayer|rldlayer)\s+(?:(\d+)\s*,\s*)?(\w+)")
STARTSEQ_RE = re.compile(r"^\.startseq\s+Sequence_(\d+)")

LOWEST_OCTAVE = 12
OCTAVE = 12
SKIP_SEQUENCES = {0, 1, 2, 109}


def main(path):
    with open(path, encoding="utf-8", errors="surrogateescape", newline="") as f:
        lines = f.readlines()

    seq_id = None
    for line in lines:
        m = STARTSEQ_RE.match(line)
        if m:
            seq_id = int(m.group(1))
            break

    if seq_id is None or seq_id in SKIP_SEQUENCES:
        return

    # Split the file into .channel and .layer blocks. Each block records its
    # notes and the labels it references (layers it loads or subroutines it
    # calls).
    blocks = {}  # (kind, name) -> {"notes": [(line_idx, pitch, start, end)], "refs": [names]}
    block_order = []
    current = None

    for idx, line in enumerate(lines):
        m = CHANNEL_RE.match(line)
        if m:
            current = ("channel", m.group(1))
            blocks[current] = {"notes": [], "refs": []}
            block_order.append(current)
            continue

        m = LAYER_RE.match(line)
        if m:
            current = ("layer", m.group(1))
            blocks[current] = {"notes": [], "refs": []}
            block_order.append(current)
            continue

        if DIRECTIVE_RE.match(line):
            current = None
            continue

        if current is None:
            continue

        m = NOTE_RE.match(line)
        if m:
            # m.start(4)/m.end(4) is the pitch field within the line.
            blocks[current]["notes"].append((idx, int(m.group(4)), m.start(4), m.end(4)))
            continue

        m = REFERENCE_RE.match(line)
        if m:
            blocks[current]["refs"].append(m.group(2))

    # Resolve referenced labels to blocks. Labels shared by more than one
    # block are ambiguous and are left alone.
    by_name = {}
    for key in block_order:
        by_name.setdefault(key[1], []).append(key)

    def resolve(name):
        keys = by_name.get(name)
        return keys[0] if keys and len(keys) == 1 else None

    graph = {}
    for key, block in blocks.items():
        graph[key] = [target for target in (resolve(name) for name in block["refs"]) if target is not None]

    # Walk every channel's track and decide whether it can be transposed.
    channels = [key for key in block_order if key[0] == "channel"]
    reachable = {}
    lower_track = {}
    for channel in channels:
        seen = set()
        stack = [channel]
        while stack:
            key = stack.pop()
            if key in seen:
                continue
            seen.add(key)
            stack.extend(graph[key])
        reachable[channel] = seen
        pitches = [pitch for key in seen for (_, pitch, _, _) in blocks[key]["notes"]]
        lower_track[channel] = bool(pitches) and min(pitches) >= LOWEST_OCTAVE

    # A block is transposed only if every track that reaches it is transposed.
    owners = {}
    for channel in channels:
        for key in reachable[channel]:
            owners.setdefault(key, set()).add(channel)

    note_indices = {}  # line index -> (pitch, start, end)
    for key in block_order:
        block_owners = owners.get(key)
        if not block_owners:
            continue
        if all(lower_track[channel] for channel in block_owners):
            for idx, pitch, start, end in blocks[key]["notes"]:
                note_indices[idx] = (pitch, start, end)

    if not note_indices:
        return

    for idx, (pitch, start, end) in note_indices.items():
        new_pitch = pitch - OCTAVE
        line = lines[idx]
        lines[idx] = line[:start] + str(new_pitch) + line[end:]

    tmp = path + ".tmp"
    with open(tmp, "w", encoding="utf-8", errors="surrogateescape", newline="") as f:
        f.writelines(lines)
    os.replace(tmp, path)


if __name__ == "__main__":
    if len(sys.argv) != 2:
        print("usage: transpose_sequence.py <sequence.s>", file=sys.stderr)
        sys.exit(1)
    main(sys.argv[1])
