"""Reproduce the R3 player and NPC coverage repair in a private output tree."""
import argparse
import ctypes as ct
import os
from pathlib import Path
import shutil
import struct
import subprocess
import sys
import tempfile

from lz77 import decompress, indexed_chunks

TOOLS = Path(__file__).resolve().parent

# The verified R3 build uses these LZ10 streams. Other .lz files can contain
# unrelated formats including audio and sparse actor records.
INDEXED = ('ending_common', 'hero_choices', 'inventory_icons', 'inventory_panels',
           'native_durability', 'town_tiles', 'ui127_panels')
SINGLE = ('bg_palette', 'loading_cut2', 'loading_cut3', 'loading_cut4',
          'loading_cutl1d', 'loading_cuttt', 'loading_tristram', 'town_map')


def repack_lz(directory, work):
    library = work / 'optimal.so'
    subprocess.run([os.environ.get('CC', 'cc'), '-O3', '-shared', '-fPIC',
                    TOOLS / 'lz10_optimal.c', '-o', library], check=True)
    encode = ct.CDLL(str(library)).lz10_optimal
    encode.argtypes = [ct.c_void_p, ct.c_size_t, ct.c_void_p]
    encode.restype = ct.c_size_t

    def optimal(stream):
        raw = decompress(stream)
        buffer = ct.create_string_buffer(len(raw) * 2 + 16)
        size = encode(raw, len(raw), buffer)
        packed = buffer.raw[:size]
        if decompress(packed) != raw:
            raise ValueError('LZ10 round-trip failed')
        return packed

    saved = 0
    for name in INDEXED + SINGLE:
        path = directory / (name + '.lz')
        original = path.read_bytes()
        if name in INDEXED:
            count, = struct.unpack_from('<I', original)
            offsets = struct.unpack_from(f'<{count}I', original, 4)
            view = memoryview(original)
            blocks = {off: optimal(view[off:]) for off in set(offsets)}
            packed = indexed_chunks([blocks[off] for off in offsets])
        else:
            packed = optimal(original)
        if len(packed) < len(original):
            saved += len(original) - len(packed)
            path.write_bytes(packed)
    return saved


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--root', type=Path, default=TOOLS.parent)
    parser.add_argument('--mpq', type=Path, required=True)
    parser.add_argument('--baseline-build', type=Path, required=True)
    parser.add_argument('--output', type=Path, required=True)
    args = parser.parse_args()
    root, dest = args.root.resolve(), args.output.resolve()
    if dest.exists() or root in dest.parents or dest in root.parents:
        parser.error('Use a new output directory outside the source tree')
    dest.parent.mkdir(exist_ok=True, parents=True)
    base = ['--baseline-build', args.baseline_build, '--all-players']
    with tempfile.TemporaryDirectory(dir=dest.parent) as tmp:
        work = Path(tmp)
        current = work / 'players'
        subprocess.run([sys.executable, TOOLS / 'restore_warrior_skin.py',
                        '--root', root, '--mpq', args.mpq, '--palette-mode', 'keep',
                        *base, '--output', current], check=True)
        # A second pass can find shorter parents after earlier depth changes.
        # Keep the order used for the published 32 MiB build.
        passes = [(), (), ('--across-actions',), ('--across-directions',),
                  ('--across-actions',), ('--across-actions', '--direction-groups', '4'),
                  ('--lightning-only', '--across-directions')]
        for i, flags in enumerate(passes):
            target = work / f'pass-{i}'
            subprocess.run([sys.executable, TOOLS / 'compact_warrior_pool.py',
                            *base, '--source', current, '--output', target, *flags], check=True)
            shutil.rmtree(current)
            current = target
        result = work / 'result'
        subprocess.run([sys.executable, TOOLS / 'restore_npc_coverage.py',
                        '--mpq', args.mpq, '--source', current, '--output', result], check=True)
        saved = repack_lz(result / 'generated', work)
        print(f'Saved {saved} bytes across independent LZ10 streams')
        result.rename(dest)


if __name__ == '__main__':
    main()
