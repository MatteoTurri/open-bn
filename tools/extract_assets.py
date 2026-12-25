#!/usr/bin/env python3
"""Extract the assets from the user's original ELF (never committed: docs/original-bytes.md).

Reads config/assets.txt (name | address | bytes | sha1 | file), takes the bytes from
orig/bn-jpn.elf, checks their SHA1 (prefix) and writes assets/<file> as the body of
a C initializer (`0x.., 0x.., ...`), which the source includes with
`#include "../assets/<file>"`. assets/ is gitignored: the repo holds only addresses,
sizes and hashes, never the bytes. An optional sixth field, 2 or 4, is the size of an element: the
initializer is then that of an array of halfwords or words (little endian) instead of bytes.

A module (BN_TARGET, tools/target.py) has its own config/modules/<name>/assets.txt, whose
bytes come from orig/modules/<name>.so and go to assets/modules/<name>/<file>, which the source
includes by a path relative to itself (src/modules/player/tcore/tc_setup_ekb.c:
`#include "../../../../assets/modules/player/tcore/tc_pd_ekb_00010001.inc"`). A program has the same under
programs/ instead of modules/. The assets of bn are always extracted, those of the current module or program as well.

    python3 tools/extract_assets.py           # extract (rewrites only the changed files)
    python3 tools/extract_assets.py --check   # verify only, write nothing

Exits 1 if the ELF is missing, if an address is not inside a section or if a hash differs.
Runs in `make check` (before the gate) and in tools/match.sh.
"""
import hashlib
import os
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, 'tools'))
CONF = os.path.join(ROOT, 'config', 'assets.txt')
ELF = os.path.join(ROOT, 'orig', 'bn-jpn.elf')
OUT = os.path.join(ROOT, 'assets')


def jobs():
    """(assets.txt, original, output directory) of bn and, if it has assets, of the current module or program."""
    out = [(CONF, ELF, OUT)]
    import target
    t = target.get()
    conf = t.path(f'{t.config}/assets.txt')
    if not t.is_main and os.path.exists(conf):
        out.append((conf, t.path(t.elf), os.path.join(OUT, t.kind, t.name)))
    return out


def entries(conf):
    for n, line in enumerate(open(conf), 1):
        line = line.split('#', 1)[0].strip()
        if not line:
            continue
        f = [x.strip() for x in line.split('|')]
        if len(f) not in (5, 6):
            sys.exit(f'assets     error: {conf}:{n}: expected 5 or 6 fields, found {len(f)}')
        size, width = int(f[2]), int(f[5]) if len(f) == 6 else 1
        if width not in (1, 2, 4) or size % width:
            sys.exit(f'assets     error: {conf}:{n}: {size} bytes are not elements of size {f[-1]} (1, 2 or 4)')
        yield f[0], int(f[1], 16), size, f[3].lower(), f[4], width


def bytes_at(elf, addr, size):
    for s in elf.secs:
        if s['type'] != 8 and s['size'] and s['addr'] <= addr and addr + size <= s['addr'] + s['size']:
            o = s['off'] + addr - s['addr']
            return elf.data[o:o + size]
    return None


def render(name, b, orig, width):
    lines = [f'/* ASSET {name}: extracted from {orig} by tools/extract_assets.py.',
             '   not tracked (assets/ is gitignored), do not edit by hand. */']
    vals = [int.from_bytes(b[i:i + width], 'little') for i in range(0, len(b), width)]
    for i in range(0, len(vals), 12):
        lines.append('    ' + ', '.join(f'0x{x:0{2 * width}x}' for x in vals[i:i + 12]) + ',')
    return '\n'.join(lines) + '\n'


def main():
    check_only = '--check' in sys.argv
    from datacheck import Elf
    errs, wrote, n = [], 0, 0
    for conf, orig, out in jobs():
        if not os.path.exists(orig):
            sys.exit(f'assets     error: {orig} is missing (assets are extracted from the original ELF)')
        elf = Elf(orig)
        for name, addr, size, sha, dest, width in entries(conf):
            n += 1
            b = bytes_at(elf, addr, size)
            if b is None:
                errs.append(f'{name}: 0x{addr:x}+{size} is outside the ELF sections')
                continue
            h = hashlib.sha1(b).hexdigest()
            if not h.startswith(sha):
                errs.append(f'{name}: sha1 {h[:len(sha)]} != {sha} (different ELF?)')
                continue
            if check_only:
                continue
            path = os.path.join(out, dest)
            text = render(name, b, os.path.relpath(orig, ROOT), width)
            if not os.path.exists(path) or open(path).read() != text:
                os.makedirs(os.path.dirname(path), exist_ok=True)
                open(path, 'w').write(text)
                wrote += 1
    for e in errs:
        print('assets     error:', e)
    if errs:
        return 1
    print(f'assets     {n} verified' + (f', {wrote} rewritten in assets/' if wrote else ''))
    return 0


if __name__ == '__main__':
    sys.exit(main())
