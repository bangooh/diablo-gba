"""Pack complete IS_SARC, IS_BARREL and IS_CHEST cues for the FIFO B mixer.

Run with DIABDAT.MPQ [--output DIR] [--check]. Only the three PCM assets,
their header and a verification manifest are written. No WAV files are cached.
"""
import argparse
import hashlib
import io
import json
from pathlib import Path
import subprocess
import wave

import mpyq
from audio_pcm import guarded_pcm
from extract_mpq134 import read_mpq

RATE = 6144
NAMES = ("Sarc", "Barrel", "Chest")
OUTPUT = Path(__file__).resolve().parents[1] / "generated"


def build(archive):
    files = {}
    header = ["#pragma once", "#include <stdint.h>",
              f"#define CONTAINER_AUDIO_RATE {RATE}",
              f"#define CONTAINER_AUDIO_COUNT {len(NAMES)}"]
    entries = []
    report = {"rate": RATE, "cues": []}
    for index, name in enumerate(NAMES):
        source = rf"Sfx\Items\{name}.wav"
        wav = read_mpq(archive, source)
        with wave.open(io.BytesIO(wav), "rb") as stream:
            frames, hz = stream.getnframes(), stream.getframerate()
        pcm = subprocess.run(
            ["ffmpeg", "-v", "error", "-i", "pipe:0", "-ac", "1", "-ar", str(RATE),
             "-af", "volume=0.85", "-f", "s8", "pipe:1"],
            input=wav, stdout=subprocess.PIPE, check=True,
        ).stdout
        if not any(pcm) or abs(len(pcm) - frames * RATE / hz) > 1:
            raise ValueError(f"Silent or incomplete container cue: {source}")
        payload = guarded_pcm(pcm)
        symbol = "audio_container_" + name.lower()
        files[symbol + ".lz"] = payload
        header.append(f"extern const uint8_t asset_{symbol}[];")
        header.append(f"#define CONTAINER_AUDIO_{name.upper()} {index}")
        entries.append(f"{{asset_{symbol},{len(pcm)}}}")
        report["cues"].append({
            "source": source, "source_sha256": hashlib.sha256(wav).hexdigest(),
            "samples": len(pcm), "bytes": len(payload),
            "asset_sha256": hashlib.sha256(payload).hexdigest(),
        })
    header.append("#define CONTAINER_AUDIO_SAMPLES " + ",".join(entries))
    files["container_audio.h"] = ("\n".join(header) + "\n").encode()
    files["container_audio.json"] = (json.dumps(report, indent=2) + "\n").encode()
    return files


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("mpq", type=Path)
    parser.add_argument("--output", type=Path, default=OUTPUT)
    parser.add_argument("--check", action="store_true", help="Compare without writing")
    args = parser.parse_args()
    archive = mpyq.MPQArchive(str(args.mpq), listfile=False)
    try:
        files = build(archive)
    finally:
        archive.file.close()
    if not args.check:
        args.output.mkdir(parents=True, exist_ok=True)
    for name, payload in files.items():
        path = args.output / name
        if args.check:
            if not path.is_file() or path.read_bytes() != payload:
                parser.error(f"Missing or stale container audio file: {path}")
        else:
            path.write_bytes(payload)
    size = sum(len(payload) for name, payload in files.items() if name.endswith(".lz"))
    print(f"Container audio: {len(NAMES)} cues, {size} bytes including DMA guards")


if __name__ == "__main__":
    main()
