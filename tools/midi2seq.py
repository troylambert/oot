#!/usr/bin/env python3
"""
midi2seq.py - convert a Standard MIDI File into Zelda64 ASEQ (.seq) source.

This targets the Zelda64 Music Macro Language assembler used by the OoT
decompilation (see include/audio/aseq.h). It reads a .mid file and writes a
.seq text file that the repo's build can preprocess and assemble.

Basic usage:

    python3 tools/midi2seq.py song.mid \
        --output assets/audio/sequences/seq_30.seq \
        --name Sequence_30

Then rebuild:

    make VERSION=ntsc-1.0

What it does:
  * Parses SMF format 0 and 1, PPQ timing only (no SMPTE).
  * Converts MIDI ticks to the audio engine's 48 ticks/beat.
  * Emits tempo changes, channels, and monophonic layers.
  * Splits polyphonic tracks into up to 4 layers per channel, spilling into
    extra sequence channels if needed (up to 16 total).
  * Handles the 6-bit pitch limit with per-layer `transpose`.
  * Maps note numbers to PITCH_* names.
  * Optionally loops the whole song.

What it does not do:
  * It does not invent an arrangement. It is a mechanical converter: what you
    put in the MIDI is what you get.
  * It cannot map General MIDI programs to the game's instruments
    automatically. Use --instrument / --program-map / --channel-instrument.
  * It does not support pitch bend, modulation, aftertouch, SysEx, or SMPTE.
  * MIDI channel 10 (index 9, drums) is skipped by default because the title
    screen soundfont (6) has no drum instruments.

The output is a normal source file you can hand-edit afterwards.

Glossary
--------
Acronyms used in this file:

  ASEQ    Audio SEQuence. The Zelda64 audio sequence format and macro
          language (see include/audio/aseq.h).
  BPM     Beats Per Minute. Unit used by the `tempo` macro.
  CC      Continuous Controller. MIDI controller messages; this script reads
          volume (CC 7) and pan (CC 10).
  GM      General MIDI. The standard MIDI instrument/drum layout.
          GM_DRUM_CHANNEL is MIDI channel 10 (zero-based index 9).
  MIDI    Musical Instrument Digital Interface.
  MThd    MIDI header chunk identifier at the start of a Standard MIDI File.
  MTrk    MIDI track chunk identifier; each SMF track is stored in one.
  NTSC    National Television System Committee. Refers to the NTSC release
          versions, e.g. `make VERSION=ntsc-1.0`.
  OoT     The Legend of Zelda: Ocarina of Time.
  PPQ     Pulses Per Quarter note. The MIDI timing resolution this script
          accepts; it is converted to the engine's 48 ticks per beat.
  SEQ     SEQuence. Used in SEQ_MAIN, SEQTICKS_PER_BEAT, and .seq filenames.
  SMF     Standard MIDI File.
  SMPTE   Society of Motion Picture and Television Engineers. Refers to
          SMPTE time-code division, which this script does not support.
  SysEx   System Exclusive MIDI messages (skipped during parsing).
  VLQ     Variable-Length Quantity. MIDI's base-128, 7-bits-per-byte
          encoding for delta times and meta-event lengths.

Abbreviations used in generated macro names:

  CHAN    Channel. Suffix of sequence channel symbols such as CHAN_3.
  ldchan  load channel
  ldelay  load delay
  ldlayer load layer
  notedvg note, duration, velocity, gate
"""

from __future__ import annotations

import argparse
import struct
import sys
from collections import defaultdict
from dataclasses import dataclass, field
from pathlib import Path
from typing import Dict, List, Optional, Sequence, Tuple

SEQTICKS_PER_BEAT = 48
MAX_DELAY = 0x7FFF  # largest value the _var macro accepts
GM_DRUM_CHANNEL = 9


class MidiError(Exception):
    pass


# ---------------------------------------------------------------------------
# MIDI parsing
# ---------------------------------------------------------------------------


def read_vlq(data: bytes, pos: int) -> Tuple[int, int]:
    value = 0
    for _ in range(4):
        if pos >= len(data):
            raise MidiError("unexpected end of data in variable-length quantity")
        byte = data[pos]
        pos += 1
        value = (value << 7) | (byte & 0x7F)
        if not (byte & 0x80):
            return value, pos
    raise MidiError("variable-length quantity is longer than 4 bytes")


@dataclass
class Track:
    index: int
    events: List[tuple] = field(default_factory=list)


def parse_track(data: bytes, index: int) -> Track:
    track = Track(index=index)
    pos = 0
    tick = 0
    running_status: Optional[int] = None

    while pos < len(data):
        delta, pos = read_vlq(data, pos)
        tick += delta

        if pos >= len(data):
            break

        status = data[pos]
        if status & 0x80:
            pos += 1
            running_status = status
        else:
            if running_status is None:
                raise MidiError(f"track {index}: running status used without a status byte")
            status = running_status

        if status == 0xFF:  # meta event
            if pos >= len(data):
                break
            meta_type = data[pos]
            pos += 1
            length, pos = read_vlq(data, pos)
            payload = data[pos : pos + length]
            pos += length
            track.events.append(("meta", tick, meta_type, payload))
            if meta_type == 0x2F:  # end of track
                break
        elif status in (0xF0, 0xF7):  # SysEx
            length, pos = read_vlq(data, pos)
            pos += length
        else:
            command = status & 0xF0
            channel = status & 0x0F
            if command in (0xC0, 0xD0):  # program change, channel pressure
                if pos >= len(data):
                    break
                d1 = data[pos]
                pos += 1
                track.events.append(("event", tick, status, d1, None))
            else:
                if pos + 1 >= len(data):
                    break
                d1 = data[pos]
                d2 = data[pos + 1]
                pos += 2
                track.events.append(("event", tick, status, d1, d2))

    return track


def parse_midi(path: Path) -> Tuple[int, int, List[Track]]:
    data = path.read_bytes()
    if len(data) < 14 or data[:4] != b"MThd":
        raise MidiError("not a Standard MIDI File (missing MThd header)")

    header_length = int.from_bytes(data[4:8], "big")
    if header_length < 6:
        raise MidiError("invalid MIDI header length")

    format_, num_tracks, division = struct.unpack(">HHH", data[8:14])
    if division & 0x8000:
        raise MidiError("SMPTE time division is not supported; use PPQ timing")

    ppq = division
    if ppq <= 0:
        raise MidiError("invalid PPQ value")

    pos = 8 + header_length
    tracks: List[Track] = []
    for i in range(num_tracks):
        if data[pos : pos + 4] != b"MTrk":
            raise MidiError(f"expected MTrk chunk for track {i}")
        length = int.from_bytes(data[pos + 4 : pos + 8], "big")
        chunk = data[pos + 8 : pos + 8 + length]
        pos += 8 + length
        tracks.append(parse_track(chunk, i))

    return format_, ppq, tracks


# ---------------------------------------------------------------------------
# Note/pitch helpers
# ---------------------------------------------------------------------------

# Game pitch index 0 is A0. The order cycles A, A#, B, C, C#, D, D#, E, F, F#, G, G#.
# The game names sharps with "F" (DF = D sharp).
NOTE_NAMES = ["C", "DF", "D", "EF", "E", "F", "GF", "G", "AF", "A", "BF", "B"]


def pitch_name(pitch: int) -> str:
    """Return the PITCH_* macro name for a game pitch index in 0..63."""
    if not 0 <= pitch <= 63:
        return str(pitch)
    if pitch < 3:
        return f"PITCH_{['A', 'BF', 'B'][pitch]}0"
    offset = pitch - 3
    octave = 1 + offset // 12
    note = NOTE_NAMES[offset % 12]
    return f"PITCH_{note}{octave}"


@dataclass
class Note:
    start: int       # game ticks
    duration: int    # game ticks, >= 1
    pitch: int       # game pitch index (MIDI note - 21 + global transpose)
    velocity: int
    midi_channel: int


@dataclass
class Voice:
    midi_channel: int
    instrument: int
    volume: int
    pan: int
    layers: List[List[Note]]
    game_channel: int = -1


# ---------------------------------------------------------------------------
# Conversion
# ---------------------------------------------------------------------------


def assign_layers(notes: Sequence[Note], max_layers: int) -> Tuple[List[List[Note]], List[Note]]:
    """Greedily pack notes into <= max_layers monophonic layers.

    Returns (layers, notes_that_did_not_fit).
    """
    layers: List[List[Note]] = []
    layer_ends: List[int] = []
    leftovers: List[Note] = []

    for note in sorted(notes, key=lambda n: (n.start, -n.duration)):
        placed = False
        for i, end in enumerate(layer_ends):
            if end <= note.start:
                layers[i].append(note)
                layer_ends[i] = note.start + note.duration
                placed = True
                break
        if not placed and len(layers) < max_layers:
            layers.append([note])
            layer_ends.append(note.start + note.duration)
            placed = True
        if not placed:
            leftovers.append(note)

    return layers, leftovers


def parse_int_map(value: str) -> Dict[int, int]:
    """Parse 'a=b,c=d' into {a: b, c: d}."""
    result: Dict[int, int] = {}
    if not value:
        return result
    for item in value.split(","):
        item = item.strip()
        if not item:
            continue
        if "=" not in item:
            raise ValueError(f"expected key=value, got {item!r}")
        key, val = item.split("=", 1)
        result[int(key, 0)] = int(val, 0)
    return result


def split_delay(total: int) -> List[int]:
    """Split a delay into chunks that fit the assembler's 15-bit limit."""
    if total <= 0:
        return []
    chunks = []
    while total > MAX_DELAY:
        chunks.append(MAX_DELAY)
        total -= MAX_DELAY
    chunks.append(total)
    return chunks


def main(argv: Optional[Sequence[str]] = None) -> int:
    parser = argparse.ArgumentParser(
        description="Convert a Standard MIDI File to Zelda64 ASEQ (.seq) source.",
        formatter_class=argparse.ArgumentDefaultsHelpFormatter,
    )
    parser.add_argument("midi", type=Path, help="input .mid file")
    parser.add_argument(
        "--output",
        type=Path,
        default=None,
        help="output .seq path (default: write to stdout)",
    )
    parser.add_argument(
        "--name",
        default="Sequence_30",
        help="sequence symbol name, as used by .startseq/.endseq",
    )
    parser.add_argument(
        "--soundfont",
        default="6",
        help="soundfont number to include",
    )
    parser.add_argument(
        "--instrument",
        type=int,
        default=1,
        help="default game instrument number",
    )
    parser.add_argument(
        "--program-map",
        default="",
        help="MIDI program -> game instrument map, e.g. '0=1,24=10'",
    )
    parser.add_argument(
        "--channel-instrument",
        default="",
        help="MIDI channel -> game instrument override, e.g. '0=10'",
    )
    parser.add_argument("--volume", type=int, default=100, help="default channel volume (0..127)")
    parser.add_argument("--pan", type=int, default=64, help="default channel pan (0..127)")
    parser.add_argument("--reverb", type=int, default=40, help="default channel reverb (0..255)")
    parser.add_argument(
        "--transpose",
        type=int,
        default=0,
        help="global transposition in semitones",
    )
    parser.add_argument(
        "--velocity-scale",
        type=float,
        default=1.0,
        help="multiply MIDI velocities by this factor",
    )
    parser.add_argument(
        "--min-velocity",
        type=int,
        default=1,
        help="minimum emitted velocity",
    )
    parser.add_argument(
        "--max-layers",
        type=int,
        default=4,
        help="maximum layers per channel",
    )
    parser.add_argument(
        "--max-channels",
        type=int,
        default=16,
        help="maximum sequence channels to use",
    )
    parser.add_argument("--loop", action="store_true", help="loop the whole song")
    parser.add_argument(
        "--include-drums",
        action="store_true",
        help="do not skip MIDI channel 10 (index 9)",
    )
    parser.add_argument("--verbose", action="store_true", help="print diagnostics to stderr")
    parser.add_argument("--force", action="store_true", help="overwrite existing output file")

    args = parser.parse_args(argv)

    if args.output and args.output.exists() and not args.force:
        parser.error(f"{args.output} already exists; pass --force to overwrite")

    try:
        program_map = parse_int_map(args.program_map)
        channel_instrument = parse_int_map(args.channel_instrument)
    except ValueError as exc:
        parser.error(str(exc))

    try:
        format_, ppq, tracks = parse_midi(args.midi)
    except (OSError, MidiError) as exc:
        print(f"error: {exc}", file=sys.stderr)
        return 1

    def to_ticks(midi_tick: int) -> int:
        return (midi_tick * SEQTICKS_PER_BEAT + ppq // 2) // ppq

    # --- collect tempo, notes, controllers, programs -----------------------
    tempos: List[Tuple[int, int]] = [(0, 120)]
    pending: Dict[Tuple[int, int], List[Tuple[int, int]]] = defaultdict(list)
    notes: List[Note] = []
    volume_cc: Dict[int, int] = {}
    pan_cc: Dict[int, int] = {}
    programs: Dict[int, int] = {}
    end_tick = 0
    dropped_drums = 0
    dropped_range = 0

    def close_note(channel: int, pitch: int, tick: int) -> None:
        stack = pending.get((channel, pitch))
        if not stack:
            return
        start, velocity = stack.pop(0)
        if not stack:
            del pending[(channel, pitch)]

        start_g = to_ticks(start)
        end_g = to_ticks(tick)
        duration = max(1, end_g - start_g)
        game_pitch = pitch - 21 + args.transpose

        if channel == GM_DRUM_CHANNEL and not args.include_drums:
            return
        if not 0 <= game_pitch <= 127:
            dropped_range += 1
            return

        velocity = int(round(velocity * args.velocity_scale))
        velocity = max(args.min_velocity, min(127, velocity))
        notes.append(
            Note(
                start=start_g,
                duration=duration,
                pitch=game_pitch,
                velocity=velocity,
                midi_channel=channel,
            )
        )

    for track in tracks:
        for event in track.events:
            kind = event[0]
            tick = event[1]
            end_tick = max(end_tick, tick)

            if kind == "meta":
                meta_type = event[2]
                payload = event[3]
                if meta_type == 0x51 and len(payload) == 3:
                    us_per_quarter = int.from_bytes(payload, "big")
                    if us_per_quarter > 0:
                        bpm = int(round(60_000_000 / us_per_quarter))
                        bpm = max(1, min(255, bpm))
                        tempos.append((to_ticks(tick), bpm))
                continue

            status = event[2]
            d1 = event[3]
            d2 = event[4]
            command = status & 0xF0
            channel = status & 0x0F

            if command == 0x90:
                if d2 is not None and d2 > 0:
                    pending[(channel, d1)].append((tick, d2))
                else:
                    close_note(channel, d1, tick)
            elif command == 0x80:
                close_note(channel, d1, tick)
            elif command == 0xB0 and d2 is not None:
                if d1 == 7:
                    volume_cc.setdefault(channel, d2)
                elif d1 == 10:
                    pan_cc.setdefault(channel, d2)
            elif command == 0xC0:
                programs[channel] = d1

    for (channel, pitch), stack in list(pending.items()):
        while stack:
            close_note(channel, pitch, end_tick)

    if not notes:
        print("error: no playable notes found in the MIDI file", file=sys.stderr)
        return 1

    # --- build voices ------------------------------------------------------
    notes_by_channel: Dict[int, List[Note]] = defaultdict(list)
    for note in notes:
        notes_by_channel[note.midi_channel].append(note)

    voices: List[Voice] = []
    for channel in sorted(notes_by_channel):
        remaining = sorted(notes_by_channel[channel], key=lambda n: (n.start, -n.duration))
        program = programs.get(channel, 0)
        instrument = channel_instrument.get(
            channel, program_map.get(program, args.instrument)
        )
        volume = volume_cc.get(channel, args.volume)
        pan = pan_cc.get(channel, args.pan)

        while remaining:
            layers, leftovers = assign_layers(remaining, max(1, args.max_layers))
            if not layers:
                break
            voices.append(
                Voice(
                    midi_channel=channel,
                    instrument=instrument,
                    volume=max(0, min(127, volume)),
                    pan=max(0, min(127, pan)),
                    layers=layers,
                )
            )
            if len(voices) >= args.max_channels:
                if leftovers:
                    print(
                        f"warning: reached --max-channels {args.max_channels}; "
                        f"dropping {len(leftovers)} notes on MIDI channel {channel}",
                        file=sys.stderr,
                    )
                remaining = []
                break
            remaining = leftovers

    if len(voices) > args.max_channels:
        voices = voices[: args.max_channels]
        print(
            f"warning: more than {args.max_channels} voices; extra voices dropped",
            file=sys.stderr,
        )

    # --- assign game channels ---------------------------------------------
    used_channels = set()
    for voice in voices:
        preferred = voice.midi_channel
        if preferred not in used_channels:
            voice.game_channel = preferred
        else:
            voice.game_channel = next(i for i in range(16) if i not in used_channels)
        used_channels.add(voice.game_channel)

    # --- song length -------------------------------------------------------
    song_end = max(
        [to_ticks(end_tick)]
        + [note.start + note.duration for note in notes]
    )
    song_end = max(1, song_end)

    tempos.sort(key=lambda item: item[0])
    deduped_tempos: List[Tuple[int, int]] = []
    for tick, bpm in tempos:
        if tick > song_end:
            continue
        if deduped_tempos and deduped_tempos[-1][0] == tick:
            deduped_tempos[-1] = (tick, bpm)
        else:
            deduped_tempos.append((tick, bpm))
    if not deduped_tempos or deduped_tempos[0][0] != 0:
        deduped_tempos.insert(0, (0, 120))

    # --- emit --------------------------------------------------------------
    out: List[str] = []
    add = out.append

    add("#include \"aseq.h\"")
    add(f"#include \"Soundfont_{args.soundfont}.h\"")
    add("")
    add("/*")
    add(f" * Generated by tools/midi2seq.py from {args.midi.name}")
    add(f" * PPQ: {ppq}, MIDI format: {format_}, song length: {song_end} ticks")
    add(f" * Voices: {len(voices)}, notes: {len(notes)}")
    add(" * This is mechanical MIDI conversion, not an arrangement.")
    add(" */")
    add("")
    add(f".startseq {args.name}")
    add("")
    add(".sequence SEQ_MAIN")
    if args.loop:
        add("SEQ_LOOP:")
    add(f"vol {max(0, min(127, args.volume))}")

    tempo_tick, tempo_bpm = deduped_tempos[0]
    add(f"tempo {tempo_bpm}")

    for voice in voices:
        add(f"ldchan {voice.game_channel}, CHAN_{voice.game_channel}")
    add("")

    cursor = 0
    for tick, bpm in deduped_tempos[1:]:
        for chunk in split_delay(tick - cursor):
            add(f"delay {chunk}")
        cursor = tick
        add(f"tempo {bpm}")

    for chunk in split_delay(song_end - cursor):
        add(f"delay {chunk}")

    add("jump SEQ_LOOP" if args.loop else "end")
    add("")

    for voice in voices:
        g = voice.game_channel
        add(f".channel CHAN_{g}")
        add("noshort")
        add(f"instr {voice.instrument}")
        add(f"vol {voice.volume}")
        add(f"pan {voice.pan}")
        add(f"reverb {max(0, min(255, args.reverb))}")
        for layer_index in range(len(voice.layers)):
            add(f"ldlayer {layer_index}, LAYER_{g}_{layer_index}")
        for chunk in split_delay(song_end):
            add(f"delay {chunk}")
        add("end")
        add("")

        for layer_index, layer in enumerate(voice.layers):
            add(f".layer LAYER_{g}_{layer_index}")

            pitches = [note.pitch for note in layer]
            min_pitch, max_pitch = min(pitches), max(pitches)
            layer_transpose = 0
            if max_pitch > 63:
                layer_transpose = max_pitch - 63
            if min_pitch - layer_transpose < 0:
                print(
                    f"warning: layer range {min_pitch}..{max_pitch} exceeds the "
                    f"6-bit pitch field; notes outside 0..63 will be clipped",
                    file=sys.stderr,
                )

            if layer_transpose:
                add(f"transpose {layer_transpose}")

            first = layer[0]
            for chunk in split_delay(first.start):
                add(f"ldelay {chunk}")

            for i, note in enumerate(layer):
                if i + 1 < len(layer):
                    next_start = layer[i + 1].start
                else:
                    next_start = note.start + note.duration
                span = max(1, next_start - note.start)
                held = max(1, min(note.duration, span))
                gate = int(round(held / span * 255))
                gate = max(1, min(255, gate))

                emit_pitch = max(0, min(63, note.pitch - layer_transpose))
                name = pitch_name(emit_pitch)

                if span > MAX_DELAY:
                    # Play for as much as fits, then wait out the remainder.
                    play = MAX_DELAY
                    gate = int(round(min(note.duration, play) / play * 255))
                    gate = max(1, min(255, gate))
                    add(f"notedvg {name}, {play}, {note.velocity}, {gate}")
                    for chunk in split_delay(span - play):
                        add(f"ldelay {chunk}")
                else:
                    add(f"notedvg {name}, {span}, {note.velocity}, {gate}")
            add("end")
            add("")

    add(f".endseq {args.name}")
    add("")

    text = "\n".join(out)

    if args.output:
        args.output.parent.mkdir(parents=True, exist_ok=True)
        with args.output.open("w", newline="\n") as f:
            f.write(text)
        if args.verbose:
            print(
                f"wrote {args.output} "
                f"({len(voices)} voices, {len(notes)} notes, {song_end} ticks)",
                file=sys.stderr,
            )
    else:
        sys.stdout.write(text)

    if dropped_range:
        print(
            f"warning: dropped {dropped_range} notes outside the representable pitch range",
            file=sys.stderr,
        )

    return 0


if __name__ == "__main__":
    sys.exit(main())
