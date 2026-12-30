"""Create private 8x8 tile coverage tables for the final packed actor streams."""
import ctypes
from pathlib import Path
import sys
import numpy as np
from compact_warrior_pool import host_library


def generate(source, output):
    generated = source / 'generated'
    lib = host_library(source / 'src', output / 'actor-occupancy.so')
    main = (generated / 'hero_frame_pool.lz').read_bytes()
    extra = (generated / 'lightning_frame_pool.lz').read_bytes()
    pixels = ctypes.create_string_buffer(2048)
    scratch = ctypes.create_string_buffer(2048)
    weights = np.uint64(1) << np.arange(64, dtype=np.uint64)
    clips, masks, indices = {}, {}, []
    # Mirror asset_bundle.emit_assets. Non-audio streams stay in filename
    # order and identical streams share their first address in the bundle.
    for path in sorted(generated.glob('*.lz')):
        clip = path.read_bytes()
        if clip[:4] not in (b'SPR1', b'SPR3') or clip in clips:
            continue
        pool = main if clip[:4] == b'SPR1' else extra
        count = int.from_bytes(clip[4:8], 'little')
        clips[clip] = ('asset_' + path.stem, len(indices), count)
        for frame in range(count):
            size = lib.actor_frame_external(clip, frame, pixels, 2048, scratch, pool, main)
            if size != 2048:
                raise ValueError(f'Invalid frame {frame} in {path.name}')
            tiles = np.frombuffer(pixels, dtype=np.uint8).reshape(64, 32)
            mask = int(tiles.any(axis=1) @ weights)
            indices.append(masks.setdefault(mask, len(masks)))
    if not clips or max(len(indices), len(masks)) >= 65536:
        raise ValueError('Missing actor clips or tile coverage index overflow')
    with (output / 'p2_occupancy.inc').open('w') as fp:
        def emit(line):
            print(line, file=fp)
        for name, _, _ in clips.values():
            emit(f'extern const uint8_t {name}[];')
        emit('static const struct { const uint8_t *clip;uint16_t first,count; } p2_clips[]={')
        for name, start, count in clips.values():
            emit('{%s,%d,%d},' % (name, start, count))
        emit('};\nstatic const uint16_t p2_index[]={')
        for start in range(0, len(indices), 24):
            emit(','.join(map(str, indices[start:start+24])) + ',')
        emit('};\nstatic const uint32_t p2_mask[][2]={')
        for mask in masks:
            emit('{0x%08xu,0x%08xu},' % (mask & 0xffffffff, mask >> 32))
        emit('};')
    print(f'Actor coverage: {len(clips)} clips, {len(indices)} frames, {len(masks)} masks')


if __name__ == '__main__':
    generate(Path(sys.argv[1]), Path(sys.argv[2]))
