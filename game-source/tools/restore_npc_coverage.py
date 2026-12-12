"""Restore explicitly painted CEL zero pixels using an existing opaque NPC color."""
import argparse
import json
from pathlib import Path
import shutil
import struct
import tempfile
import numpy as np
from PIL import Image
import mpyq
from extract_assets import read_mpq
from lz77 import decompress, indexed
from warrior_coverage import sample, restore_coverage
from compact_warrior_pool import host_library, decoder


def cel_frames(raw, width):
    count = struct.unpack_from('<I', raw)[0]
    offsets = struct.unpack_from(f'<{count+1}I', raw, 4)
    for start, end in zip(offsets, offsets[1:]):
        frame = raw[start:end]
        cursor = struct.unpack_from('<H', frame)[0]
        pixels, coverage = bytearray(), bytearray()
        while cursor < len(frame):
            run = frame[cursor]
            cursor += 1
            if run >= 128:
                pixels.extend(bytes(256-run))
                coverage.extend(bytes(256-run))
            else:
                if cursor+run > len(frame):
                    raise ValueError('Truncated CEL literal')
                pixels.extend(frame[cursor:cursor+run])
                coverage.extend(b'\1'*run)
                cursor += run
        if len(pixels) % width:
            raise ValueError('Invalid CEL width')
        yield tuple(Image.frombytes('P', (width, len(pixels)//width), bytes(data))
                    .transpose(Image.Transpose.FLIP_TOP_BOTTOM) for data in (pixels, coverage))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--mpq', type=Path, required=True)
    parser.add_argument('--source', type=Path, required=True)
    parser.add_argument('--output', type=Path, required=True)
    args = parser.parse_args()
    root, out = args.source.resolve(), args.output.resolve()
    if out.exists() or root in out.parents or out in root.parents:
        parser.error('Use a new separate output tree')
    src = root/'generated'
    mpq = mpyq.MPQArchive(str(args.mpq), listfile=False)
    report = json.loads((src/'npc-report.json').read_text())
    palette = decompress((src/'npc_palette.lz').read_bytes())
    files, results = {}, []
    with tempfile.TemporaryDirectory() as tmp:
        lib = host_library(root/'src', Path(tmp)/'codec.so')
        read = decoder(lib, (src/'hero_frame_pool.lz').read_bytes(),
                       (src/'lightning_frame_pool.lz').read_bytes())
        for i, path in enumerate(report['sources']):
            name = f'npc_{i}.lz'
            before = (src/name).read_bytes()
            colors = struct.unpack_from('<16H', palette, i*32)
            black = min(range(1,16), key=lambda j: sum(((colors[j]>>s)&31)**2 for s in (0,5,10)))
            frames, masks, changed = [], [], 0
            for n, (im, mask) in enumerate(cel_frames(read_mpq(mpq, path), 96)):
                coverage = sample(mask)>0
                restored, added = restore_coverage(read(before,n), sample(im), coverage, black)
                frames.append(restored)
                masks.append(coverage)
                changed += added
            packed = indexed(b''.join(frames), 2048)
            for n, expected in enumerate(frames):
                actual = read(packed,n)
                assert actual == expected
                values = np.frombuffer(actual,np.uint8)
                values = np.stack((values&15,values>>4),1).reshape(-1)
                assert np.array_equal(values>0,masks[n])
            files[name] = packed
            results.append(dict(name=report['names'][i], frames=len(frames), restored_pixels=changed, black_slot=black))
    shutil.copytree(root,out)
    for name, data in files.items():
        (out/'generated'/name).write_bytes(data)
    (out/'generated/npc-coverage-report.json').write_text(json.dumps(results,indent=2))
    print(json.dumps(results,indent=2))


if __name__ == '__main__':
    main()
