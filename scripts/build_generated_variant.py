"""Build Standard or EZ4 from an already generated private MPQ project."""
import argparse
import re
from pathlib import Path
import shutil
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]
p = argparse.ArgumentParser(description=__doc__)
p.add_argument('--project', type=Path, required=True)
p.add_argument('--variant', choices=('standard', 'ez4'), required=True)
p.add_argument('--zig', type=Path, required=True)
p.add_argument('--output', type=Path, required=True)
a = p.parse_args()
output = a.output.resolve()
project = a.project.resolve()
if output.exists():
    p.error('Use a new output directory')
if output == ROOT or ROOT in output.parents or output == project or project in output.parents:
    p.error('Output must be outside the public source tree and generated project')
if not (project / 'generated/packed_assets.h').is_file():
    p.error('Missing generated project; complete MPQ regeneration first')
staging = output / 'variant-source'
staging.mkdir(parents=True)
for name in ('src', 'generated'):
    shutil.copytree(project / name, staging / name)
shutil.copy2(project / 'link.ld', staging / 'link.ld')
shutil.copy2(ROOT / 'variants' / ('flash-' + a.variant + '.c'), staging / 'src/flash.c')
f = staging / 'src/frontend_ui.inc'
# Keep the generated project's version and change only the cartridge label.
label = r'\1 EZ4"' if a.variant == 'ez4' else r'\1"'
s, count = re.subn(r'("V [0-9]+(?:\.[0-9]+)+)(?: EZ4)?"', label, f.read_text())
if count != 1:
    p.error('Expected exactly one frontend version label')
f.write_text(s)

# EZ4 bank switching must execute in IWRAM. Move only the small indexed
# lookup wrapper to ROM in this staging copy, keeping lz_decode in IWRAM.
header = staging / 'src/lz.h'
declaration = 'unsigned lz_block('
rom_attribute = '__attribute__((section(".text.ui"))) '
text = header.read_text().replace(rom_attribute + declaration, declaration)
if text.count(declaration) != 1:
    p.error('Expected one indexed LZ lookup declaration')
if a.variant == 'ez4':
    text = text.replace(declaration, rom_attribute + declaration)
header.write_text(text)
subprocess.run([sys.executable, str(ROOT / 'game-source/build.py'), '--zig', str(a.zig.resolve()),
                '--variant', a.variant, '--source-root', str(staging), '--output', str(output)], check=True)
