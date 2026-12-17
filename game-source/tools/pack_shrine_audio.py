"""Append original shrine effects at the FIFO B rate without changing old IDs."""
from pathlib import Path
import hashlib, io, json, subprocess, sys, wave
import mpyq
from audio_pcm import guarded_pcm
from extract_mpq134 import read_mpq

out = Path(__file__).resolve().parents[1] / 'generated'
archive = mpyq.MPQArchive(sys.argv[1], listfile=False)
header = ['#pragma once']
entries, report = [], []
for path in (r'Sfx\Items\Magic.wav', r'Sfx\Misc\Gshrine.wav', r'Sfx\Misc\Caldron.wav'):
    raw = read_mpq(archive, path)
    with wave.open(io.BytesIO(raw)) as w:
        samples = w.getnframes() * 6144 / w.getframerate()
    pcm = subprocess.run(['ffmpeg','-v','error','-i','pipe:0','-ar','6144','-ac','1',
                          '-af','volume=0.85','-f','s8','pipe:1'],
                         input=raw, stdout=subprocess.PIPE, check=True).stdout
    assert any(pcm) and abs(len(pcm)-samples)<=1
    name = 'audio_shrine_' + path.split(chr(92))[-1][:-4].lower()
    (out/(name+'.lz')).write_bytes(guarded_pcm(pcm))
    header.append(f'extern const uint8_t asset_{name}[];')
    entries.append(f'{{asset_{name},{len(pcm)}}}')
    report.append(dict(source=path,samples=len(pcm),sha256=hashlib.sha256(pcm).hexdigest()))
header.append('#define SHRINE_AUDIO_SAMPLES '+','.join(entries))
(out/'shrine_audio.h').write_text('\n'.join(header)+'\n')
(out/'shrine_audio.json').write_text(json.dumps(report,indent=2)+'\n')
