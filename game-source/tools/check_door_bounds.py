#!/usr/bin/env python3
"""Verify the terrain and depth bounds for in-place, two-state door toggles.

Run after packing art. Initial frames, moved/replaced props and unnormalized
L2 pieces 540/541 are outside this check and need the full invalidation path.
"""
import argparse
from pathlib import Path
import re


def require(ok, message):
    if not ok:
        raise ValueError(message)


def define(text, name):
    match = re.search(r"^#define\s+" + name + r"\s+(\d+)u?\s*$", text, re.M)
    require(match, f"missing decimal definition for {name}")
    return int(match[1])


def array(text, name, size):
    # Only accept the packers' explicit decimal initializers. In particular,
    # virtual frame numbers in the prop atlas comments are not tile IDs.
    match = re.search(r"\b" + name + r"\s*\[[^;=]*=\s*\{([^;]*)\};", text)
    require(match, f"missing array {name}")
    data = re.sub(r"/\*.*?\*/", "", match[1], flags=re.S)
    require(re.fullmatch(r"[\d,{}\s]+", data), f"unexpected initializer for {name}")
    values = list(map(int, re.findall(r"\d+", data)))
    require(len(values) == size, f"{name}: expected {size} entries, got {len(values)}")
    return values


def cathedral(text, right):
    """Cover all occupied tiles, even where only the fixed wall mask changes."""
    match = re.search(r"\bDART_COUNT\s*=\s*(\d+)", text)
    require(match, "missing DART_COUNT")
    count = int(match[1])
    door = array(text, "dart_door", count)
    left_map = array(text, "dart_door_seam_0", count)
    right_map = array(text, "dart_door_seam_1", count)
    flags = array(text, "dart_tile_flags", count * 40)
    anchors = {define(text, "DART_P395")} if right else {
        define(text, "DART_P393"), define(text, "DART_P408")}
    seams = set()
    for v in range(count):
        if not door[v] and left_map[v] == v:
            continue  # Same early exit as dungeon_door_variant.
        # The shared seam is resolved left then right, including when the
        # other door was already open. Cover every possible closed anchor.
        left, other, both = left_map[v], right_map[v], right_map[left_map[v]]
        anchors.update((v, left, other, both))
        pairs = ((v, other), (left, both)) if right else ((v, left), (other, both))
        for before, after in pairs:
            if before != after:
                seams.update((before, after))
    # The neighbor is at (x, y-1) for L and (x-1, y) for R in map space.
    for variants, dx, dy in ((anchors, 0, 0), (seams, -16 if right else 16, -8)):
        for variant in variants:
            for i in range(40):
                if flags[variant * 40 + i]:
                    yield dx + (i % 4) * 8 - 16, dy + (i // 4) * 8 - 80


def regional(text, level, right):
    # world_doors.inc uses these pieces after the initial overlay.
    closed, opened = {2: ((537, 12), (539, 16)), 3: ((530, 537), (533, 540))}[level][right]
    prefix = f"l{level}_"
    art = re.search(prefix + r"art\s*=\s*\{([^}]+)\}", text)
    require(art, f"missing L{level} WorldArt")
    count, height, rows = map(int, art[1].split(",")[-3:])
    require(height == 80 and rows == 0, f"L{level} needs 80px non-remapped pieces")
    tiles = array(text, prefix + "tiles", count * 40)
    z = array(text, prefix + "occludes", count)
    for i in range(40):
        a, b = tiles[closed * 40 + i], tiles[opened * 40 + i]
        # Packed IDs include opacity. Even equal IDs can change depth or
        # stippling in the bottom 32px due to fixed_world_wall_cell bit 0x20.
        if (a or b) and (a != b or z[closed] != z[opened] or i >= 24):
            yield (i % 4) * 8 - 16, (i // 4) * 8 - 80


def check(root):
    atlas = (root / "prop_atlas.h").read_text()
    frames = define(atlas, "PROP_ATLAS_FRAMES")
    ids = array(atlas, "prop_atlas_tiles", frames * 64)
    for level in (1, 2, 3):
        header = "butcher_assets.h" if level == 1 else "door_frames.h"
        base = define((root / header).read_text(), f"PROP_L{level}DOORS_BASE")
        require(base + 3 < frames, f"L{level} frames missing from prop atlas")
        art = (root / ("dungeon_art.h" if level == 1 else f"world_l{level}.inc")).read_text()
        for right in (0, 1):
            closed = base + right
            label = f"L{level}-{'LR'[right]} frames {closed}<->{closed + 2}"
            changed = set(cathedral(art, right) if level == 1 else regional(art, level, right))
            # Include both leaves, even for a simultaneous highlight change.
            for frame in (closed, closed + 2):
                for i in range(64):
                    if ids[frame * 64 + i]:
                        changed.add(((i % 8) * 8 - 32, (i // 8) * 8 - 64))

            # Pixel bounds relative to door center and foot, exclusive at right/bottom.
            left = -32 if level == 1 and right else -16
            width, height = {1: (48, 72), 2: (32, 48), 3: (32, 56)}[level]
            outside = sorted((x, y) for x, y in changed
                             if not (left <= x <= left + width - 8 and -height <= y <= -8))
            require(not outside, f"{label}: tiles outside {width}x{height} bounds: {outside}")
            print(f"PASS {label}: {len(changed)} tiles covered by {width}x{height}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--generated", type=Path, default=Path(__file__).resolve().parents[1] / "generated")
    try:
        check(parser.parse_args().generated)
    except (OSError, ValueError, IndexError) as error:
        parser.exit(1, f"FAIL {error}\n")
