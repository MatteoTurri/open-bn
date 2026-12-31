#!/usr/bin/env python3
"""Build the encrypted programs of the Chloe library from source and compare them with the original.

Usage: python3 tools/chloe.py   (repository root, in the open-bn-env container; `make check` runs it)

The programs are data of bn, encrypted between two labels (docs/dnas.md, "Chloe"), and their sources are not units of
config/units.txt. Stage 1 is a C file: it is compiled like a unit, its .text is taken from the object as it is,
without a link, and encrypted. Stage 2 is a chain of programs of the PS2, built by tools/chloe_stage2.py with the
compilers of the PS2 SDK (`make sdk-gcc`); 192 of its bytes are copied from the user's ELF, because no compiler made
them: the round keys of the DES and a filler (docs/original-bytes.md). The result goes to build/chloe/<stage>.bin;
tools/relink/make_blobs.py calls stage_bytes() and links those bytes instead of a copy of the original's.

Exits 1 if a stage does not build or differs from the original.
"""
import os
import re
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, 'tools'))
import chloe_layers  # noqa: E402
from check import AS, INC_C, TOOL  # noqa: E402

ELF = 'orig/bn-jpn.elf'
SYMS = 'config/symbol_addrs.txt'
OUT = 'build/chloe'
STAGE1, STAGE2 = 'src/chloe/stage1.c', 'src/chloe/stage2/'
# source, first and last label of the encrypted code in .data
STAGES = [(STAGE1, 'ChloeDoushite', 'ChloeUsotsuki'), (STAGE2, 'ChloeKnife', 'ChloeFork')]


def text_of(obj):
    """The .text of the object. Nothing relocates it, so the only relocations allowed are those of _gp_disp."""
    from elftools.elf.elffile import ELFFile
    with open(obj, 'rb') as f:
        elf = ELFFile(f)
        rel = elf.get_section_by_name('.rel.text')
        if rel is not None:
            tab = elf.get_section(rel['sh_link'])
            bad = sorted({tab.get_symbol(r['r_info_sym']).name or 'a section' for r in rel.iter_relocations()}
                         - {'_gp_disp'})
            if bad:
                sys.exit(f'chloe      error: {obj}: the code of a stage cannot refer to {", ".join(bad)}')
        return elf.get_section_by_name('.text').data()


def build_stage1(src):
    """Compile stage 1 and return its encrypted code."""
    os.makedirs(OUT, exist_ok=True)
    stem = f'{OUT}/{os.path.splitext(os.path.basename(src))[0]}'
    for cmd in (f'{TOOL}/gcc -B{TOOL}/ -S -O2 {INC_C} -o {stem}.s {src}', f'{AS} -mips2 -m5900 -o {stem}.o {stem}.s'):
        r = subprocess.run(cmd, shell=True, capture_output=True, text=True)
        if r.returncode:
            sys.exit(f'chloe      error: {src}: build failed\n{r.stderr.rstrip()}')
    return chloe_layers.chloe_cipher(text_of(f'{stem}.o'))


def build(src, orig):
    """The encrypted code of a stage; orig is that of the original."""
    if src == STAGE1:
        data = build_stage1(src)
    else:
        import chloe_stage2
        try:
            data = chloe_stage2.build(orig)
        except (chloe_stage2.BuildError, chloe_stage2.irx.LinkError) as e:
            sys.exit(f'chloe      error: {src}: build failed\n{e}')
    with open(f'{OUT}/{os.path.splitext(os.path.basename(src.rstrip("/")))[0]}.bin', 'wb') as f:
        f.write(data)
    return data


def original(first, last):
    from datacheck import Elf
    from extract_assets import bytes_at
    start = label(first)
    return bytes_at(Elf(ELF), start, label(last) - start)


def label(name):
    m = re.search(rf'^{name} = (0x[0-9A-Fa-f]+);', open(SYMS).read(), re.M)
    if not m:
        sys.exit(f'chloe      error: {name} not in {SYMS}')
    return int(m[1], 16)


def stage_bytes(start):
    """The encrypted code of the stage that starts at this address, or None if none does."""
    for src, first, last in STAGES:
        if label(first) == start:
            return build(src, original(first, last))
    return None


def main():
    bad = 0
    for src, first, last in STAGES:
        orig = original(first, last)
        ours = build(src, orig)
        if ours == orig:
            copied = '' if src == STAGE1 else f' ({chloe_layers.COPIED} B of them copied from the original)'
            print(f'chloe      {src}: {len(ours)}/{len(orig)} B match, encrypted{copied}')
            continue
        bad += 1
        at = next((i for i, (a, b) in enumerate(zip(ours, orig)) if a != b), min(len(ours), len(orig)))
        print(f'chloe      error: {src}: differs from the original at 0x{at:x} ({len(ours)} B, original {len(orig)} B)')
    sys.exit(1 if bad else 0)


if __name__ == '__main__':
    main()
