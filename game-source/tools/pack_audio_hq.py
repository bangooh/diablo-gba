"""Prepare short PCM cues from the original WAVs. Nothing runs in the game IRQ."""
import argparse
from hashlib import sha256
import json
import math
from pathlib import Path
import re
import struct
import subprocess
from audio_pcm import guarded_pcm

ROOT = Path(__file__).resolve().parents[1]
# The existing 6144 Hz frame counts are part of the item/attack queue contract.
# Match spell levels, tame the original bow transients and keep the metallic tails.
CUES = {
    'bow': (r'Sfx\Misc\BFire.wav', 0.88),
    'spell_cast2': (r'Sfx\Misc\Cast2.wav', 0.85),
    'spell_cast4': (r'Sfx\Misc\Cast4.wav', 0.955),
    'spell_cast6': (r'Sfx\Misc\Cast6.wav', 0.955),
    'spell_cast8': (r'Sfx\Misc\Cast8.wav', 0.85),
    'item_flipswor': (r'Sfx\Items\Flipswor.wav', 0.85),
    'item_invsword': (r'Sfx\Items\Invsword.wav', 0.85),
    'item_invshiel': (r'Sfx\Items\Invshiel.wav', 0.85),
}
FAST = ('item_flipswor', 'item_invsword', 'item_invshiel')


def quantize(samples):
    """Return signed PCM8. Feed a fraction of the residual forward once per sample."""
    error = 0.0
    data = bytearray()
    for value in samples:
        if not value:
            error = 0.0
        x = value + error * 0.625
        rounded = math.floor(x + 0.5)
        if not -128 <= rounded <= 127:
            raise ValueError('Cue exceeds PCM headroom. Check the source and gain.')
        error = x - rounded
        data.append(rounded & 255)
    return bytes(data)


def render(wav, rate, gain, count):
    pcm = subprocess.run([
        'ffmpeg', '-v', 'error', '-i', 'pipe:0', '-vn', '-ac', '1',
        '-af', f'aresample={rate}:filter_size=64:cutoff=0.965:osf=flt',
        '-f', 'f32le', 'pipe:1'], input=wav, stdout=subprocess.PIPE, check=True).stdout
    samples = [v[0] * (128.0 * gain) for v in struct.iter_unpack('<f', pcm)]
    if abs(len(samples) - count) > 2:
        raise ValueError(f'Unexpected duration at {rate} Hz: {len(samples)} vs {count}')
    return quantize((samples + [0.0, 0.0])[:count])


def generate(mpq, out):
    import mpyq
    from extract_mpq134 import read_mpq
    archive = mpyq.MPQArchive(str(mpq), listfile=False)
    ordered = re.findall(r'\{asset_audio_(\w+),(\d+)\}', (out/'audio_6k.h').read_text())
    counts = {name: int(n) for name, n in ordered}
    files = {}
    rows = {}
    for cue, (path, gain) in CUES.items():
        wav = read_mpq(archive, path)
        for rate in ((6144, 8000) if cue in FAST else (6144,)):
            # Keep the tick count, including any final silent fraction of a tick.
            n = counts[cue] if rate == 6144 else counts[cue] * 125 // 96
            pcm = render(wav, rate, gain, n)
            name = 'audio_' + cue + ('_8k' if rate == 8000 else '')
            blob = guarded_pcm(pcm)
            files[name+'.lz'] = blob
            rows[name] = dict(rate=rate, samples=n, gain=gain, bytes=len(blob),
                              sha256=sha256(blob).hexdigest())
    for i, name in zip((28, 35, 40), FAST):
        if ordered[i][0] != name:
            raise ValueError('Item audio table changed. Review DMA cue IDs.')
    for name, data in files.items():
        # Replace only this build's entry, even with hard-linked input caches.
        temp = out / (name + '.tmp')
        temp.write_bytes(data)
        temp.replace(out / name)
    (out/'audio-hq-report.json').write_text(json.dumps(rows, indent=2)+'\n')
    print(f"Prepared {len(rows)} sound effects from original WAVs")


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('mpq', type=Path)
    p.add_argument('--output', type=Path, default=ROOT/'generated')
    args = p.parse_args()
    generate(args.mpq, args.output)


if __name__ == '__main__':
    main()
