"""Build matched combat scenes using private generated assets and an mGBA runner."""
import argparse
import json
from pathlib import Path
import re
import shutil
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]
BASELINE = "c48399ad8337283c939cf4fa9fb4181a4921f416"
STANDARD_SCENES = (5, 7, 8, 9, 10, 11, 12, 13, 14)
COMBINED_SCENES = (15, 16)
# Include the draw helpers as well as the translation units. Otherwise the
# reference renderer would be built against the new palette/lighting API.
COMBAT_SOURCES = (
    "gba_mode0.c", "spells.c", "monster_ai.c", "monster_path.inc",
    "actor_palette.inc", "crowd_frames.inc", "death_sprites.inc",
    "dormant_monsters.inc", "arrows.c", "door_graph.inc", "spell_effects.inc",
    "spells.h", "quest_npcs.inc", "actor_frames.h", "actor_frames.c",
)


def prepare(args, label):
    src = args.output / (label + "-source")
    shutil.copytree(ROOT / "game-source/src", src / "src")
    shutil.copytree(args.generated, src / "generated")
    if label == "before":
        for name in COMBAT_SOURCES:
            data = subprocess.check_output(
                ["git", "show", args.baseline_ref + ":game-source/src/" + name], cwd=ROOT)
            (src / "src" / name).write_bytes(data)
    fixture = (ROOT / "tests/benchmarks/combat_stress.inc").read_text()
    if args.seed != 0x0978:
        if not 0 < args.seed <= 0xffffffff or fixture.count("0x0978") != 2:
            raise ValueError("Expected a nonzero 32-bit seed and two fixture seed sites")
        fixture = fixture.replace("0x0978", hex(args.seed) + "u")
    if args.combined:
        fixture = "#define COMBAT_STRESS_COMBINED 1\n" + fixture
    path = src / "src/gba_mode0.c"
    code = path.read_text()
    start = "UI_FN int main(void){"
    step = "singleplayer_run_frame(held,pressed,elapsed,&state);"
    for original, replacement in (
        (start, fixture + "\n" + start),
        ("frontend_enter(&state.animation_frame,1);", "perf_setup();"),
        (step, "perf_update();" + step),
    ):
        if code.count(original) != 1:
            raise RuntimeError("Expected one fixture insertion point for " + original)
        code = code.replace(original, replacement, 1)
    if args.check_pixels:
        # Hold the loaded scene for the runner, then advance exactly two
        # video steps per draw. Never use this handshake for timing tests.
        anchor = "perf_update();" + step
        if code.count(anchor) != 1 or code.count("perf_setup();") != 1:
            raise RuntimeError("Cannot insert fixed-step capture")
        code = code.replace("perf_setup();", "perf_setup();while(perf_control[1]==1){}")
        # Drive movement and attack from simulation time, never host time.
        inputs = ""
        if args.check_standard_pixels:
            inputs = ("static const unsigned directions[]={16,128,32,64};"
                      "static unsigned previous_key;"
                      "held=perf_control[0]==7?1:(perf_control[0]==5||perf_control[0]==14)"
                      "?directions[(state.frame/120)%4]:0;"
                      "pressed=held&~previous_key;previous_key=held;")
        else:
            inputs = "held=pressed=0;"
        code = code.replace(anchor, "perf_control[1]=3;while(perf_control[1]==3){}" + inputs +
                            "perf_update();singleplayer_run_frame(held,pressed,2,&state);")
    path.write_text(code)
    return src


def measure(args, label):
    src = prepare(args, label)
    build = args.output / label
    with (args.output / (label + "-build.log")).open("w") as log:
        subprocess.run([sys.executable, ROOT / "game-source/build.py", "--zig", args.zig,
                        "--source-root", src, "--output", build], stdout=log, stderr=log, check=True)
    symbols = subprocess.check_output(
        ["readelf", "-sW", build / "diablo-gba-assets.elf"], text=True)

    def address(name):
        match = re.search(r"\s([0-9a-f]+)\s+\d+\s+OBJECT\s+\w+\s+DEFAULT\s+\d+\s+" + name + r"\b", symbols)
        if not match:
            raise RuntimeError("Missing benchmark symbol " + name)
        return "0x" + match.group(1)

    command = [args.runner.resolve(), build / "diablo-gba-assets.gba",
               address("perf_control"), address("frame_state"), address("frame_profile")]
    if args.check_pixels:
        return command
    results = []
    scenes = COMBINED_SCENES if args.combined else STANDARD_SCENES
    for scene in scenes:
        data = json.loads(subprocess.check_output(command + [str(scene)], text=True))
        if args.combined:
            t = data["telemetry"]
            if not (t["alive_min"] == 24 and t["arrows_peak"] and data["casts"]
                    and (scene == 15 or t["bolts_peak"])):
                raise RuntimeError("Combined scene missing monsters, hostile missiles or player magic")
        data["fps"] = data["commits"] * (16777216 / 280896) / 1800
        results.append(data)
        print(label, scene, data["fps"], flush=True)
        (args.output / (label + ".json")).write_text(json.dumps(results, indent=2) + "\n")


def compare_pixels(commands, scenes):
    frames = 600
    for scene in scenes:
        with tempfile.TemporaryFile() as before, tempfile.TemporaryFile() as after:
            for command, stream in zip(commands, (before, after)):
                subprocess.run(command + [str(scene), str(frames)], stdout=stream, check=True)
                if stream.tell() != frames * 240 * 160 * 4:
                    raise RuntimeError("Expected a complete 32-bit mGBA capture")
                stream.seek(0)
            for index in range(frames):
                if before.read(240 * 160 * 4) != after.read(240 * 160 * 4):
                    raise RuntimeError(f"Pixel mismatch in scene {scene} at frame {index}")
            print(f"Scene {scene} matched all {frames} fixed-step frames", flush=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for key in ("zig", "runner", "output"):
        parser.add_argument("--" + key, required=True, type=Path)
    parser.add_argument("--baseline-ref", default=BASELINE)
    parser.add_argument("--seed", type=lambda value: int(value, 0), default=0x0978)
    parser.add_argument("--generated", type=Path, default=ROOT / "game-source/generated")
    parser.add_argument("--combined", action="store_true", help="Wall combat with hostile volleys and player spells")
    capture = parser.add_mutually_exclusive_group()
    capture.add_argument("--check-pixels", action="store_true",
                         help="Compare fixed-step mixed combat captures instead of measuring FPS")
    capture.add_argument("--check-standard-pixels", action="store_true",
                         help="Compare all nine standard scenes with deterministic replay inputs")
    args = parser.parse_args()
    if args.check_standard_pixels:
        if args.combined:
            parser.error("--check-standard-pixels cannot be used with --combined")
        args.check_pixels = True
    elif args.check_pixels:
        args.combined = True
    args.output = args.output.resolve()
    args.output.mkdir(parents=True, exist_ok=False)
    commands = [measure(args, label) for label in ("before", "after")]
    if args.check_pixels:
        compare_pixels(commands, COMBINED_SCENES if args.combined else STANDARD_SCENES)


if __name__ == "__main__":
    main()
