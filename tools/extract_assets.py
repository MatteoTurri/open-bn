#!/usr/bin/env python3
"""Extract the assets from the user's original ELF (never committed: docs/original-bytes.md).

Reads config/assets.txt (name | address | bytes | sha1 | file), takes the bytes from
orig/bn-jpn.elf, checks their SHA1 (prefix) and writes assets/<file> as the body of
a C initializer (`0x.., 0x.., ...`), which the source includes with
`#include "../assets/<file>"`. assets/ is gitignored: the repo holds only addresses,
sizes and hashes, never the bytes. An optional sixth field, 2 or 4, is the size of an element: the
initializer is then that of an array of halfwords or words (little endian) instead of bytes.
With `names` as the sixth field the region is a series of byte arrays that have a name in the .dynsym of
the original: the file has a definition of each, `ASSET_ARRAY(<name>) = { ... };`, and the source defines
the macro ASSET_ARRAY before it includes the file. Between two arrays there can be only the padding of
their alignment: at most three bytes, all zero.

A module (BN_TARGET, tools/target.py) has its own config/modules/<name>/assets.txt, whose
bytes come from orig/modules/<name>.so and go to assets/modules/<name>/<file>, which the source
includes by a path relative to itself (src/modules/player/tcore/tc_setup_ekb.c:
`#include "../../../../assets/modules/player/tcore/tc_pd_ekb_00010001.inc"`). A program has the same under
programs/ instead of modules/. The assets of bn are always extracted, those of the current module or program as well.

    python3 tools/extract_assets.py           # extract (rewrites only the changed files)
    python3 tools/extract_assets.py --check   # verify only, write nothing

Exits 1 if the ELF is missing, if an address is not inside a section, if a hash differs or if the names
do not cover a `names` region.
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
NAMES = 'names'                 # sixth field: one array for each object of .dynsym in the region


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
        size, width = int(f[2]), f[5] if len(f) == 6 else 1
        if width != NAMES:
            if str(width) not in ('1', '2', '4') or size % int(width):
                sys.exit(f'assets     error: {conf}:{n}: {size} bytes are not elements of size {f[-1]} '
                         f'(1, 2, 4 or {NAMES})')
            width = int(width)
        yield f[0], int(f[1], 16), size, f[3].lower(), f[4], width


def bytes_at(elf, addr, size):
    for s in elf.secs:
        if s['type'] != 8 and s['size'] and s['addr'] <= addr and addr + size <= s['addr'] + s['size']:
            o = s['off'] + addr - s['addr']
            return elf.data[o:o + size]
    return None


def named_arrays(elf, addr, b):
    """[(name, bytes)] of the objects of .dynsym in the region, or an error message if they do not cover it."""
    from datacheck import SHT_DYNSYM, STT_OBJECT
    objs = sorted((value, size, name) for name, value, size, kind, _, _ in elf.symbols(SHT_DYNSYM)
                  if kind == STT_OBJECT and value < addr + len(b) and (value >= addr or value + size > addr))
    out, pos = [], 0
    for value, size, name in objs:
        start = value - addr
        if not size:
            return f'{name} has no size'
        if start < pos or start + size > len(b):
            return f'{name} overlaps another object or an end of the region'
        if start - pos > (3 if out else 0) or any(b[pos:start]):
            return f'bytes without a name before {name}'
        out.append((name, b[start:start + size]))
        pos = start + size
    if not out or pos != len(b):
        return 'bytes without a name at the end of the region'
    return out


def values(b, width):
    vals = [int.from_bytes(b[i:i + width], 'little') for i in range(0, len(b), width)]
    return ['    ' + ', '.join(f'0x{x:0{2 * width}x}' for x in vals[i:i + 12]) + ',' for i in range(0, len(vals), 12)]


def render(name, b, orig, width, arrays=None):
    lines = [f'/* ASSET {name}: extracted from {orig} by tools/extract_assets.py.',
             '   not tracked (assets/ is gitignored), do not edit by hand. */']
    if width == NAMES:
        for symbol, data in arrays:
            lines += [f'ASSET_ARRAY({symbol}) = {{'] + values(data, 1) + ['};']
    else:
        lines += values(b, width)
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
            arrays = named_arrays(elf, addr, b) if width == NAMES else None
            if isinstance(arrays, str):
                errs.append(f'{name}: {arrays}')
                continue
            if check_only:
                continue
            path = os.path.join(out, dest)
            text = render(name, b, os.path.relpath(orig, ROOT), width, arrays)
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
