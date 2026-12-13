"""Repack player SPR1 or SPR3 chains without changing any decoded pixels.

Run on the private source tree produced by restore_warrior_skin.py.
Use the same baseline objects as the restoration pass. The original tree
is kept intact. For byte-for-byte reproduction use NumPy 2.3.5 on x86-64.
"""
import argparse
from collections import defaultdict
import ctypes as ct
import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import struct
import subprocess
import sys
import tempfile
import numpy as np
from asset_bundle import referenced_assets
from refine_hero_pool import encode_nibbles

POOL = 'hero_frame_pool.lz'
LIGHTNING = 'lightning_frame_pool.lz'


def host_library(src, output):
    helper = Path(__file__).with_name('warrior_nibble_cost.c')
    subprocess.run([os.environ.get('CC', 'cc'), '-O3', '-fno-strict-aliasing',
                    '-shared', '-fPIC', '-I', src, src / 'actor_frames.c',
                    src / 'lz.c', helper, '-o', output], check=True)
    lib = ct.CDLL(str(output))
    ptr = ct.c_void_p
    lib.init_patterns.restype = None
    lib.init_patterns()
    lib.cost_matrix.argtypes = [ct.c_uint, ptr, ptr]
    lib.cost_matrix.restype = None
    lib.nibble_cost.argtypes = [ptr, ptr]
    lib.nibble_cost.restype = ct.c_uint
    lib.actor_frame_external.argtypes = [ptr, ct.c_uint, ptr, ct.c_uint, ptr, ptr, ptr]
    lib.actor_frame_external.restype = ct.c_uint
    return lib


def decoder(lib, main_pool, extra_pool):
    dst = ct.create_string_buffer(2048)
    scratch = ct.create_string_buffer(2048)

    def read(clip, index):
        pool = extra_pool if clip[:4] == b'SPR3' else main_pool
        size = lib.actor_frame_external(clip, index, dst, 2048, scratch, pool, main_pool)
        if size != 2048:
            raise ValueError(f'Invalid frame {index} in {clip[:8]!r}')
        return dst.raw
    return read


def choose_parents(lib, pool, pixels, offsets):
    # A vertex can use any reference with a strictly smaller depth bound.
    # Tightening these bounds keeps the graph acyclic and prevents any
    # frame from using more runtime patches than it used originally.
    n = len(offsets)
    costs = np.zeros((n, n), np.uint16)
    lib.cost_matrix(n, pixels, costs.ctypes.data)
    edge = costs.astype(np.int32) + 4  # 32-bit parent offset
    np.fill_diagonal(edge, 65535)
    records = np.array([struct.unpack_from('<BBH', pool, pos) for pos in offsets])
    limits, previous = records[:, 1].copy(), records[:, 2]
    price = previous.copy()
    parent = np.full(n, -2)  # -2 keeps the original record, -1 creates a key
    keys = np.array([lib.nibble_cost(pixels[i:i+2048], bytes(2048))
                     for i in range(0, len(pixels), 2048)], np.int32)
    ids = np.arange(n)

    def improve():
        candidates = np.where(limits[None, :] < limits[:, None], edge, 65535)
        best = candidates.argmin(1)
        better = candidates[ids, best] < price
        parent[better] = best[better]
        price[better] = candidates[ids[better], best[better]]

    improve()
    # A slightly larger record may be worthwhile if enough related frames
    # can now borrow its pixels. Re-evaluate each proposal before accepting.
    for level in (2, 1, 0, 1, 2):
        benefit = np.maximum(0, price[None, :] - edge)
        benefit[:, limits <= level] = 0
        cost = keys if not level else np.where(limits[None, :] < level, edge, 65535).min(1)
        saving = benefit.sum(1) + price - cost
        for j in saving.argsort()[::-1]:
            if saving[j] <= 0:
                break
            if limits[j] <= level:
                continue
            children = (price > edge[j]) & (limits > level)
            if level:
                options = np.where(limits < level, edge[j], 65535)
                best = int(options.argmin())
                new_price = options[best]
            else:
                best, new_price = -1, keys[j]
            if price[j] - new_price + (price[children] - edge[j, children]).sum() <= 0:
                continue
            parent[j], limits[j], price[j] = best, level, new_price
            parent[children], price[children] = j, edge[j, children]
        improve()
    return {offsets[i]: (None if ref < 0 else offsets[ref], int(price[i]))
            for i, ref in enumerate(parent) if ref != -2}


def leaf_changes(lib, pool, read):
    """Trade at most one extra decode step for space on terminal frames."""
    records = {}
    parents = set()
    pos = 8
    while pos < len(pool):
        mode, depth, size = struct.unpack_from('<BBH', pool, pos)
        if mode not in (0, 3, 4) or depth > 3 or pos + 4 + size > len(pool):
            raise ValueError(f'Unexpected main record at {pos}')
        if depth:
            parents.add(struct.unpack_from('<I', pool, pos + 4)[0])
        records[pos] = depth, size
        pos += 4 + size

    refs = list(records)
    pixels = [read(struct.pack('<4sII', b'SPR1', 1, ref), 0) for ref in refs]
    offers = []
    for i, ref in enumerate(refs):
        depth, size = records[ref]
        if ref in parents or depth == 3:
            continue
        # A bounded neighbourhood keeps the search linear in the pool size.
        cost, j = min(((4 + lib.nibble_cost(pixels[i], pixels[j]), j)
                       for j in range(max(0, i - 220), min(i + 221, len(refs)))
                       if i != j and records[refs[j]][0] <= depth), default=(size, i))
        if cost < size:
            offers.append((size - cost, ref, refs[j], cost))

    changes = {}
    saved = 0
    for gain, ref, parent, cost in sorted(offers, reverse=True):
        # Freeze both endpoints. Never create cycles or deepen a subtree.
        if parent in changes or ref in parents:
            continue
        changes[ref] = parent, cost
        parents.add(parent)
        saved += gain
        if saved > 76000:
            break
    print(f'Repacked {len(changes)} terminal records, saved {saved} bytes')
    return changes


def compact(lib, clips, main, extra, read, all_players=False, across_actions=False, across_directions=False, direction_groups=8, lightning_only=False, leaves=False):
    original_main = main
    if lightning_only:
        main = extra
    magic = b'SPR3' if lightning_only else b'SPR1'
    if leaves:
        changes = leaf_changes(lib, main, read)
    else:
        changes = group_changes(lib, clips, main, read, magic, all_players,
                                across_actions, across_directions, direction_groups)

    result = bytearray(main[:8])
    positions, depths = {}, {}

    def pixels_at(ref):
        return read(struct.pack('<4sII', magic, 1, ref), 0)

    def emit(ref):
        if ref in positions:
            return positions[ref]
        mode, depth, size = struct.unpack_from('<BBH', main, ref)
        body = main[ref+4:ref+4+size]
        new_depth = 0
        if ref in changes:
            parent, expected = changes[ref]
            frame = pixels_at(ref)
            if parent is None:
                mode, body = 4, encode_nibbles(frame)
            else:
                mode, pos = 3, emit(parent)
                new_depth = depths[parent] + 1
                delta = bytes(a ^ b for a, b in zip(frame, pixels_at(parent)))
                body = struct.pack('<I', pos) + encode_nibbles(delta)
            if len(body) != expected:
                raise ValueError(f'Incorrect encoded cost at {ref}')
        elif depth:
            parent = struct.unpack_from('<I', body)[0]
            body = struct.pack('<I', emit(parent)) + body[4:]
            new_depth = depths[parent] + 1
        if new_depth > (3 if leaves else depth):
            raise ValueError(f'Chain too deep at {ref}')
        positions[ref], depths[ref] = len(result), new_depth
        result.extend(struct.pack('<BBH', mode, new_depth, len(body)) + body)
        return positions[ref]

    pos = 8
    while pos < len(main):
        emit(pos)
        pos += 4 + struct.unpack_from('<H', main, pos+2)[0]
    if pos != len(main) or len(result) >= len(main):
        raise ValueError('Invalid or unprofitable main pool')
    struct.pack_into('<I', result, 0, len(result))

    if lightning_only:
        return original_main, bytes(result), positions

    # SPR3 uses local parents and mode 5 links into the original main pool.
    # Its payload sizes are unchanged, so only those external links move.
    extra = bytearray(extra)
    pos = 8
    while pos < len(extra):
        mode, _, size = struct.unpack_from('<BBH', extra, pos)
        if mode == 5:
            ref = struct.unpack_from('<I', extra, pos+4)[0]
            struct.pack_into('<I', extra, pos+4, positions[ref])
        pos += 4 + size
    if pos != len(extra):
        raise ValueError('Invalid lightning pool')
    return bytes(result), bytes(extra), positions


def group_changes(lib, clips, main, read, magic, all_players,
                  across_actions, across_directions, direction_groups):
    groups = defaultdict(dict)
    for name, clip in clips.items():
        match = re.fullmatch(r'(?:hero|spell)_([wrs])[lmh][nusdbmhta]_(as|aw|at|ht|st|wl|bl|fm|qm|lm)\.lz', name)
        if not match or (not all_players and match[1]!='w') or clip[:4] != magic:
            continue
        n = struct.unpack_from('<I', clip, 4)[0]
        for k, ref in enumerate(struct.unpack_from(f'<{n}I', clip, 8)):
            groups[match[1], "all" if across_actions else match[2], (0 if across_directions else k * direction_groups // n)][ref] = (clip, k)

    used, changes = set(), {}
    for _, group in sorted(groups.items()):
        offsets = [ref for ref in group if ref not in used]
        if offsets:
            used.update(offsets)
            pixels = b''.join(read(*group[ref]) for ref in offsets)
            changes.update(choose_parents(lib, main, pixels, offsets))
    if not changes:
        raise ValueError('No Warrior references to compact')
    return changes


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--source', type=Path, required=True)
    parser.add_argument('--baseline-build', type=Path, required=True)
    parser.add_argument('--output', type=Path, required=True)
    parser.add_argument('--check', action='store_true', help='Compare with existing output without writing')
    parser.add_argument('--all-players', action='store_true')
    parser.add_argument('--lightning-only', action='store_true')
    parser.add_argument('--across-actions', action='store_true')
    parser.add_argument('--across-directions', action='store_true')
    parser.add_argument('--direction-groups', type=int, choices=(1, 2, 4, 8), default=8)
    parser.add_argument('--leaves', action='store_true', help='Final Wound01 packing pass')
    args = parser.parse_args()
    if args.leaves and (args.lightning_only or args.across_actions or args.across_directions):
        parser.error('--leaves is a separate pass on the main pool')
    root, destination = args.source.resolve(), args.output.resolve()
    if root == destination or root in destination.parents or destination in root.parents:
        parser.error('Use separate source and output trees')
    if not args.check and destination.exists():
        parser.error('Output already exists')
    if sys.byteorder != 'little':
        parser.error('Requires a little-endian host')
    assets = referenced_assets([p for p in args.baseline_build.glob('*.o') if p.name != 'assets.o'])
    src = root / 'generated'
    clips = {}
    for path in sorted(src.glob('*.lz')):
        if 'asset_' + path.stem in assets:
            data = path.read_bytes()
            if data[:4] in (b'SPR1', b'SPR3'):
                clips[path.name] = data
    with tempfile.TemporaryDirectory() as tmp:
        lib = host_library(root / 'src', Path(tmp) / 'codec.so')
        original = (src / POOL).read_bytes()
        lightning = (src / LIGHTNING).read_bytes()
        before = decoder(lib, original, lightning)
        packed, updated, positions = compact(lib, clips, original, lightning, before, args.all_players, args.across_actions, args.across_directions, args.direction_groups, args.lightning_only, args.leaves)
        after = decoder(lib, packed, updated)
        files = {POOL: packed, LIGHTNING: updated}
        count = 0
        for name, clip in clips.items():
            n = struct.unpack_from('<I', clip, 4)[0]
            new_clip = clip
            if clip[:4] == (b'SPR3' if args.lightning_only else b'SPR1'):
                refs = struct.unpack_from(f'<{n}I', clip, 8)
                new_clip = clip[:8] + struct.pack(f'<{n}I', *(positions[ref] for ref in refs))
                files[name] = new_clip
            for k in range(n):
                if before(clip, k) != after(new_clip, k):
                    raise ValueError(f'Frame changed in {name} at {k}')
                count += 1
    if not args.check:
        shutil.copytree(root, destination)
    for name, data in files.items():
        path = destination / 'generated' / name
        if args.check:
            if path.read_bytes() != data:
                raise ValueError(f'Existing output differs in {name}')
        else:
            path.write_bytes(data)
    report = {'pool_bytes_before': len(original) + len(lightning),
              'pool_bytes_after': len(packed) + len(updated),
              'target': 'lightning' if args.lightning_only else 'main',
              'verified_frames': count,
              'generated_sha256': {name: hashlib.sha256(data).hexdigest()
                                   for name, data in files.items()}}
    if not args.check:
        (destination / 'generated' / 'warrior-pool-report.json').write_text(json.dumps(report, indent=2))
    print(f'Verified {count} frames, saved {len(original)+len(lightning)-len(packed)-len(updated)} bytes')


if __name__ == '__main__':
    main()
