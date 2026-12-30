#!/usr/bin/env python3
"""Compile Diablo GBA 0.9.8.0 with the archived production build recipe.

Never runs asset packers or writes production src/, generated/, or build/.
Unchanged generated inputs are read directly, and assets.s is emitted privately.
For controls, copy src/ into a private source root, symlink generated/, and use
--reuse-objects VERIFIED_BASELINE --recompile gba_mode0.c.
"""
import argparse
import ast
import concurrent.futures
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
from types import SimpleNamespace

PROJECT = Path(__file__).resolve().parent


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--zig', required=True)
    parser.add_argument('--variant', choices=('standard', 'ez4'), default='standard')
    parser.add_argument('--output', type=Path, default=PROJECT/'build')
    parser.add_argument('--source-root', type=Path, default=PROJECT)
    parser.add_argument('--objects-only', action='store_true', help='Compile references for actor packing before linking')
    parser.add_argument('--reuse-objects', type=Path)
    parser.add_argument('--recompile', action='append', default=[])
    parser.add_argument('--expected-sha256')
    parser.add_argument('--jobs', type=int, default=4)
    opts = parser.parse_args()
    output = opts.output.resolve()
    source = opts.source_root.resolve()
    from tools.monster_palette_style import verify_or_apply
    verify_or_apply(source / 'generated')
    for name, expected in json.loads((source / 'generated/native-palette-checks.json').read_text()).items():
        assert hashlib.sha256((source / 'generated' / name).read_bytes()).hexdigest() == expected, name + ': native palette correction missing or changed; review required'
    output.mkdir(parents=True, exist_ok=True)
    recipe = (PROJECT / 'build-recipe.py').read_text()
    module = ast.parse(recipe)
    assignments = {n.targets[0].id: n.value for n in module.body
                   if isinstance(n, ast.Assign) and len(n.targets) == 1
                   and isinstance(n.targets[0], ast.Name)}
    flags = ast.literal_eval(assignments['flags']) + ['-DGRAPHICS_ASSETS']
    # The discovery pass precedes actor-pool packing. It must not depend
    # on the final private tile masks or a stale copy in the source tree.
    if opts.objects_only:
        flags.append('-DPERF_STAGE=1')
    else:
        subprocess.run([sys.executable, str(PROJECT / 'tools/actor_occupancy.py'),
                        str(source), str(output)], check=True)
        flags.extend(['-I', str(output)])
    sources = ast.literal_eval(assignments['sources'].body)
    assert all(name in sources for name in opts.recompile)
    env = os.environ.copy()
    env['ZIG_GLOBAL_CACHE_DIR'] = str(output / 'zig-global-cache')
    env['ZIG_LOCAL_CACHE_DIR'] = str(output / 'zig-local-cache')
    # Both cartridges carry the same FLASH1M size marker. Only Standard uses DRED06.
    dred = opts.variant == 'standard'
    if ('#include "ez4_sram.h"' in (source / 'src/flash.c').read_text()) == dred:
        parser.error('Flash source does not match the requested cartridge variant')
    if dred:
        flags.append('-DDRED06')
    commands = []

    def compile_source(name):
        obj = output / (Path(name).stem + '.o')
        if opts.reuse_objects and name not in opts.recompile:
            shutil.copy2(opts.reuse_objects / obj.name, obj)
            return obj
        if name == 'flash.c' and dred:
            driver = source / 'src/dred06'
            common = ['arm-none-eabi-gcc', '-mthumb', '-mcpu=arm7tdmi', '-ffreestanding',
                      '-fno-builtin', '-fno-strict-aliasing', '-fno-unwind-tables',
                      '-fomit-frame-pointer', '-fstack-usage', '-Os', '-Wall', '-Wextra', '-Werror']
            archive_flags = ['-fno-tree-forwprop', '-fno-inline', '-fno-tree-dominator-opts',
                             '-fno-guess-branch-probability', '-fno-move-loop-invariants',
                             '-fno-tree-loop-optimize']
            for unit in ('ram.S', 'transport.c', 'archive.c'):
                extra = archive_flags if unit == 'archive.c' else []
                command = [*common, *extra, '-c', str(driver / unit),
                           '-o', str(output / ('red-' + Path(unit).stem + '.o'))]
                commands.append(command)
                subprocess.run(command, check=True, env=env)
            command = ['arm-none-eabi-ld', '-r', '-T', str(driver / 'driver.ld'), '-o', str(obj),
                       *(str(output / ('red-' + unit + '.o')) for unit in ('archive', 'transport', 'ram'))]
            commands.append(command)
            subprocess.run(command, check=True, env=env)
            return obj
        source_flags=flags
        thumb=None
        if name in ('flash.c','dungeon_visual.c','world.c','shop.c','dungeon.c','worldgen/l2.c','worldgen/l3.c','worldgen/l4.c'):
            thumb='-Oz'
        # ROM-resident simulation objects: one cartridge-bus access per Thumb
        # opcode instead of two per ARM opcode. See build-recipe.py.
        elif name in ('monster_ai.c','objects.c','spells.c','arrows.c','controller.c','items.c','progress.c','potions.c','exploration.c'):
            thumb='-O2'
        if thumb:
            replace={'arm-freestanding-eabi':'thumb-freestanding-eabi','-marm':'-mthumb','-O2':thumb}
            source_flags=[replace.get(flag,flag) for flag in flags]
        command = [opts.zig, 'cc', *source_flags,
                   *(['-Wno-logical-op-parentheses', '-Wno-switch-bool']
                     if name.startswith('worldgen/') else []),
                   '-c', str(source / 'src' / name), '-o', str(obj)]
        commands.append(command)
        subprocess.run(command, check=True, env=env)
        if thumb:
            code=obj.read_bytes()
            # Zig 0.13 returns from these helpers with POP {pc}: no ARMv4T interworking.
            assert b'__aeabi_uldivmod' not in code and b'__aeabi_ldivmod' not in code, name+': 64-bit division in a Thumb object'
        print('Compiled', name, flush=True)
        return obj

    with concurrent.futures.ThreadPoolExecutor(max_workers=opts.jobs) as pool:
        objects = list(pool.map(compile_source, sources))
    if opts.objects_only:
        return
    from tools.asset_bundle import emit_assets, referenced_assets
    required = referenced_assets(objects)
    asset_report = emit_assets(source / 'generated', output / 'assets.s', required)
    asset_object = output / 'assets.o'
    asset_command = [opts.zig, 'cc', *flags, '-c', str(output / 'assets.s'), '-o', str(asset_object)]
    subprocess.run(asset_command, check=True, env=env)
    commands.append(asset_command)
    objects.append(asset_object)
    # The wireless transport uses the same ARM7TDMI ABI for both cartridges.
    radio = output / 'w5radio.o'
    radio_cmd = ['arm-none-eabi-g++', '-std=c++17', '-Os', '-mthumb',
                 '-mcpu=arm7tdmi', '-fno-exceptions', '-fno-rtti',
                 '-fno-unwind-tables', '-fno-threadsafe-statics', '-ffreestanding',
                 '-c', str(source / 'src/w5radio.cpp'), '-o', str(radio)]
    subprocess.run(radio_cmd, check=True, env=env)
    commands.append(radio_cmd)
    objects.append(radio)
    elf = output / 'diablo-gba-assets.elf'
    link_command = [opts.zig, 'cc', *flags, '-nostdlib', *map(str, objects),
                    '-Wl,-T,' + str(PROJECT / 'link.ld'), '-o', str(elf)]
    subprocess.run(link_command, check=True, env=env)
    commands.append(link_command)

    # Execute the exact archived production ELF extraction and boot-header
    # recipe with only paths redirected to this isolated output directory.
    extraction = recipe[recipe.index('data=elf.read_bytes()'):]
    scope = {'elf': elf, 'build': output, 'ROOT': source,
             'args': SimpleNamespace(graphics=True,spell_lighting="off",demo_input=False),
             'required_assets': required, 'prefix': 'diablo-gba-assets',
             'json': json, 'hashlib': hashlib, 'struct': __import__('struct')}
    exec(compile(extraction, str(PROJECT / 'build.py'), 'exec'), scope)
    report = json.loads((output / 'diablo-gba-assets-build-report.json').read_text())
    provenance = {
        'method': 'Exact archived build.py flags, source/link order and ROM extraction; generated streams read without regeneration.',
        'build_recipe_sha256': hashlib.sha256(recipe.encode()).hexdigest(),
        'source_root': str(source), 'output': str(output),
        'reuse_objects': str(opts.reuse_objects) if opts.reuse_objects else None,
        'recompile': opts.recompile, 'commands': commands,
        'asset_bundle': asset_report, 'build_report': report,
        'source_sha256': {str(p.relative_to(source)): hashlib.sha256(p.read_bytes()).hexdigest()
                          for p in sorted((source / 'src').rglob('*')) if p.is_file()},
        'objects_sha256': {p.name: hashlib.sha256(p.read_bytes()).hexdigest() for p in objects},
    }
    (output / 'private-build-provenance.json').write_text(json.dumps(provenance, indent=2) + '\n')
    if opts.expected_sha256:
        assert report['sha256'] == opts.expected_sha256, report


if __name__ == '__main__':
    main()
