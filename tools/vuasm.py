#!/usr/bin/env python3
"""Assemble the programs of the vector units (.dsm) into C initializers, which the sources that load them include.

Usage: python3 tools/vuasm.py   (repository root, in the open-bn-env container; `make check` and tools/match run it)

A .dsm is the VIF packet that loads and starts a program: the MPG codes with the instructions, then the codes that set
up the double buffer. dvp-as and dvp-ld (docker/Dockerfile.sonybinutils) build it, and the bytes of its .vutext go to
build/vu/<name>.inc, the initializer of the array that gm_graph::Init gives to CreateVertexShader(). The data gate
compares that array with the original like any other data.

Exits 1 if a program does not build.
"""
import os
import subprocess
import sys
import tempfile

from elftools.elf.elffile import ELFFile

DVP = 'docker/toolchain/sonybinutils/dvp-'
OUT = 'build/vu'
# output name, source, symbols to define
PROGRAMS = [
    ('gm_vu1_prog0', 'src/gfx/gm_vu1_prog.dsm', {'PROG': 0}),
    ('gm_vu1_prog1', 'src/gfx/gm_vu1_prog.dsm', {'PROG': 1}),
    ('bn_asap_vu1_prog', 'src/programs/bn_asap/gfx/gm_vu1_prog.dsm', {}),
]


def run(source, command):
    r = subprocess.run(command, capture_output=True, text=True)
    # a warning too: a label out of range is only that (a constant is cut without one, and the data gate sees it)
    if r.returncode or r.stderr:
        sys.exit(f'vuasm      error: {source}\n{(r.stdout + r.stderr).rstrip()}')


def build(name, source, symbols):
    """The bytes of the .vutext of the program."""
    with tempfile.TemporaryDirectory() as tmp:
        obj, elf = f'{tmp}/{name}.o', f'{tmp}/{name}.elf'
        run(source, [f'{DVP}as', *(f'--defsym={k}={v}' for k, v in symbols.items()), '-o', obj, source])
        run(source, [f'{DVP}ld', '-e', '0', '-o', elf, obj])
        with open(elf, 'rb') as f:
            return ELFFile(f).get_section_by_name('.vutext').data()


def main():
    os.makedirs(OUT, exist_ok=True)
    for name, source, symbols in PROGRAMS:
        data = build(name, source, symbols)
        rows = [', '.join(f'0x{b:02x}' for b in data[at:at + 16]) + ',\n' for at in range(0, len(data), 16)]
        text = f'/* {source}, assembled by tools/vuasm.py */\n' + ''.join(rows)
        path = f'{OUT}/{name}.inc'
        # written only when it changes: match and the gate may run together
        if not os.path.exists(path) or open(path).read() != text:
            tmp = f'{path}.{os.urandom(4).hex()}.tmp'    # not the pid: it is 1 in every container
            with open(tmp, 'w') as f:
                f.write(text)
            os.replace(tmp, path)
    print(f'vuasm      {len(PROGRAMS)} programs of the VU1 assembled')


if __name__ == '__main__':
    main()
