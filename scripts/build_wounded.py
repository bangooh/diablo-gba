"""Link both 0.9.7.11 variants after actor repair and lossless pool packing."""
import argparse
import hashlib
import json
from pathlib import Path
import struct
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]
GAME = ROOT / 'game-source'
TOOLS = GAME / 'tools'


def run(script, *args):
    subprocess.run([sys.executable, script, *args], check=True)


def verify(directory, generated):
    base = directory / 'diablo-gba-assets'
    run(TOOLS / 'stage42_audio_rom_guard.py', base,
        '--stage66', generated / 'audio-stage66-report.json',
        '--output', directory / 'effect-guards.json')
    rom = base.with_suffix('.gba').read_bytes()
    catalog = json.loads((generated / 'greeting-audio-report.json').read_text())
    clip, = [item for item in catalog['clips'] if item['speech'] == 'TEXT_BUTCH9']
    payload = (generated / 'audio_greeting_wounded.lz').read_bytes()
    offset = rom.find(payload)
    if (clip['voice_index'] != 55 or clip['output_samples'] != 123819
            or clip.get('encoded_rate', catalog.get('encoded_rate')) != 6144
            or catalog.get('output_rate') != 6144 or len(payload) != 61910
            or hashlib.sha256(payload).hexdigest() != clip['encoded_sha256']
            or offset < 0 or struct.pack('<III', 0x08000000 + offset, 123819, 55) not in rom):
        raise ValueError('Missing or inconsistent Wound01 stream or voice table entry')
    return hashlib.sha256(rom).hexdigest()


def finish(repaired, objects, out, zig, mpq, catalog):
    packed = out / 'packed'
    run(TOOLS / 'compact_warrior_pool.py', '--source', repaired,
        '--baseline-build', objects, '--leaves', '--output', packed)
    gen = packed / 'generated'
    frames = json.loads((gen / 'warrior-pool-report.json').read_text())['verified_frames']
    if frames != 60432:
        raise ValueError(f'Unexpected actor frame count: {frames}')
    return link_variants(packed, mpq, catalog, out, zig)


def link_variants(packed, mpq, catalog, out, zig):
    gen = packed / 'generated'
    run(TOOLS / 'restore_living.py', '--mpq', mpq, '--catalog', catalog,
        '--work', packed, '--output', out / 'living-monsters.json')
    run(GAME / 'build.py', '--source-root', packed, '--zig', zig, '--output', out / 'rom')
    run(ROOT / 'scripts/build_generated_variant.py', '--project', packed,
        '--variant', 'ez4', '--zig', zig, '--output', out / 'ez4')
    hashes = {name: verify(out / folder, gen)
              for name, folder in [('standard', 'rom'), ('ez4', 'ez4')]}
    (out / 'rom-sha256.json').write_text(json.dumps(hashes, indent=2) + '\n')
    return hashes


def build(project, mpq, out, zig):
    if out == ROOT or ROOT in out.parents or project == out or project in out.parents:
        raise ValueError('Use a fresh private output outside the source and project trees')
    out.mkdir(parents=True, exist_ok=False)
    objects = out / 'objects'
    repaired = out / 'repaired'
    run(GAME / 'build.py', '--source-root', project, '--zig', zig,
        '--output', objects, '--objects-only')
    run(TOOLS / 'restore_actor_coverage.py', '--root', project, '--mpq', mpq,
        '--baseline-build', objects, '--output', repaired)
    return finish(repaired, objects, out, zig, mpq, project / 'source_assets/monster_stage71/catalog.json')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    for option in ('project', 'mpq', 'output', 'zig'):
        parser.add_argument('--' + option, type=Path, required=True)
    args = parser.parse_args()
    print(build(args.project.resolve(), args.mpq.resolve(), args.output.resolve(), args.zig.resolve()))
