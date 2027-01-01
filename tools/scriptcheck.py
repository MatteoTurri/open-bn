#!/usr/bin/env python3
"""Gate of the scripts: every src/bnx/<path>.sma and src/channels/<path>.sma rebuilds its original module byte for byte.

Usage: python3 tools/scriptcheck.py [-v] [PATH ...]

The scripts of bn are Small (Pawn) programs, /opt0/bn/script/<path>.bnx, each an encrypted AMX
module (docs/scripts.md); those of the network channels come from the server of each channel.
config/scripts.txt and config/channels.txt list them with the sha1 and size of the module
their .bnx carries. This tool compiles every row with its Small compiler (docker/toolchain/small,
`make small`) and checks the module it writes against those two values; the originals are not
needed. The include files the scripts of bn share are in src/bnx/include. A channel looks first
next to the script, then in src/channels/<channel>/include, then in src/channels/include, the
library of the channels; its row gives the version of that library (KIT=n), which also decides
the compiler. The sources of a module with line records (-d1) are laid out on its lines first
(tools/scriptlines.py). A row that says "= PATH" is a file that the servers have twice, or one of bn
(bn/<path>): PATH has its source. It fails on a module that differs, a source that does not compile,
a row without its source and a source without its row.

    python3 tools/scriptcheck.py                   every script (in the container: `make check`)
    python3 tools/scriptcheck.py game/game         only the named ones (src/bnx/game/game.sma too)
    python3 tools/scriptcheck.py channels/capcom   every script of a folder
    python3 tools/scriptcheck.py -v                one line per script

The modules stay in build/scripts/, with the sources laid out (.lines) next to them.
"""
import hashlib
import os
import re
import shutil
import subprocess
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor

import scriptlines

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CHANNELS = 'channels'
# registry, folder of its sources, what comes before the paths of its rows
TREES = [('config/scripts.txt', 'src/bnx', ''), ('config/channels.txt', 'src/channels', CHANNELS + '/')]
INCLUDE = 'src/bnx/include'
LIBRARY = 'src/channels/include'
OUT = 'build/scripts'
SMALL = 'docker/toolchain/small/'
SC = SMALL + 'sc'
SC4 = SMALL + 'sc4'             # the one that writes AMX version 4 (docker/small/README.md)
SC18 = SMALL + 'sc18'           # Small 1.8.4, which writes file format 5
# by version of the library, none for the scripts of bn
COMPILERS = {'': SC, **dict.fromkeys(['1', '2', '3', '4', '5', '6a', '6'], SC18), '7': SC, '8': SC4, '9': SC}
FLAGS = ['-t0', '-\\', '-C+', '-P+', '-;+']
# The compiler reads a field that it has not set (docker/small/README.md): glibc fills new memory with
# the complement of this byte, 0
MALLOC_PERTURB = '255'
TIMEOUT = 60


def registry():
    """path -> (source, sha1 of the module, size of the module, -d0 or -d1, version of the library or ''),
    and path -> path of the row with the same file."""
    rows = {}
    same = {}
    for name, sources, prefix in TREES:
        with open(name) as f:
            for n, line in enumerate(f, 1):
                line = line.split('#', 1)[0].strip()
                if not line:
                    continue
                parts = [p.strip() for p in line.split('|')]
                if prefix and len(parts) == 2 and parts[1].startswith('= '):
                    if prefix + parts[0] in same:
                        sys.exit(f'error: {name}:{n}: repeated row')
                    other = parts[1][2:].strip()
                    same[prefix + parts[0]] = other[3:] if other.startswith('bn/') else prefix + other
                    continue
                options = re.fullmatch(r'(?:KIT=(\w+))?\s*(-d1)?', parts.pop() if len(parts) == 5 else '')
                if (len(parts) != 4 or prefix + parts[0] in rows or not parts[3].isdigit()
                        or not options or bool(prefix) != bool(options[1]) or (options[1] or '') not in COMPILERS):
                    sys.exit(f'error: {name}:{n}: malformed or repeated row')
                rows[prefix + parts[0]] = (f'{sources}/{parts[0]}.sma', parts[2], int(parts[3]),
                                           options[2] or '-d0', options[1] or '')
    for path, other in same.items():
        if path in rows or other not in rows:
            sys.exit(f'error: {path}: the same as {other}, which has no row, or repeated')
    return rows, same


def sources():
    """source -> path of its row."""
    out = {}
    for _, top, prefix in TREES:
        for dp, _, fs in os.walk(top):
            for f in fs:
                if f.endswith('.sma'):
                    src = os.path.join(dp, f)
                    out[src] = prefix + os.path.relpath(src, top)[:-4]
    return out


def rows_of(arg, rows, same):
    """The rows an argument names: a row, its source, or a folder of them; for a copy, the row with its source."""
    p = os.path.normpath(arg)
    for _, top, prefix in TREES:
        if p.startswith(top + os.sep):
            p = prefix + p[len(top) + 1:]
        elif prefix and p == top:
            p = CHANNELS
    p = p[:-4] if p.endswith('.sma') else p
    named = [r for r in (*rows, *same) if r == p or r.startswith(p + '/')]
    return sorted({same.get(r, r) for r in named})


def laid_out(folders, src, kit, dst):
    """Writes in dst the files of the folders that have marks, on their lines; the script to compile."""
    module = os.path.basename(src)[:-4]
    with open(src, encoding='latin-1') as f:
        names = scriptlines.DEFINE.findall(f.read())
    shutil.rmtree(dst, ignore_errors=True)
    for top in folders:
        for dp, _, fs in os.walk(top):
            for f in (f for f in fs if f.endswith('.inc')):
                out = os.path.join(dst, os.path.relpath(dp, top), f)
                if not copy_laid_out(os.path.join(dp, f), out, kit, module, names) and os.path.exists(out):
                    os.remove(out)          # that of the folder before: this one hides it
    os.makedirs(dst, exist_ok=True)
    open(os.path.join(dst, scriptlines.EMPTY), 'w').close()
    out = os.path.join(dst, os.path.basename(src))
    return out if copy_laid_out(src, out, kit, module, names) else src


def copy_laid_out(src, dst, kit, module, names):
    """Writes in dst a file on its lines; False, without writing it, when it has no marks."""
    with open(src, encoding='latin-1') as f:
        text = f.read()
    if not scriptlines.MARK.search(text) and not scriptlines.FILES.search(text):
        return False
    os.makedirs(os.path.dirname(dst), exist_ok=True)
    with open(dst, 'w', encoding='latin-1') as f:
        try:
            f.write(scriptlines.lay_out(text, kit, module, names))
        except ValueError as e:
            raise ValueError(f'{src}: {e}')
    return True


def build(path, src, debug, kit):
    """(module bytes or None, compiler output)."""
    dst = os.path.abspath(os.path.join(OUT, path + '.amx'))
    os.makedirs(os.path.dirname(dst), exist_ok=True)
    if os.path.exists(dst):
        os.remove(dst)
    include = [INCLUDE]         # sc looks in the last one first
    constants = []
    if kit:
        channel = path.split('/')[1]
        include += [LIBRARY, f'src/channels/{channel}/include', os.path.dirname(src)]
        constants = [f'KIT={kit[0]}'] + ['KIT6A=1'] * (kit == '6a')
        if debug != '-d0':
            lines = dst[:-4] + '.lines'
            try:
                src = laid_out(include[1:-1], src, kit, lines)
            except ValueError as e:
                return None, str(e)
            include.append(lines)
    # The compiler writes its assembler file in the current directory, with a name that two scripts can share,
    # and rebuilds its own path from PWD: it crashes without it.
    try:
        with tempfile.TemporaryDirectory() as cwd:
            r = subprocess.run([os.path.abspath(COMPILERS[kit]), debug] + FLAGS + constants
                               + ['-i' + os.path.abspath(i) for i in include]
                               + [os.path.abspath(src), '-o' + dst], cwd=cwd,
                               env=dict(os.environ, PWD=cwd, MALLOC_PERTURB_=MALLOC_PERTURB),
                               capture_output=True, text=True, errors='replace', timeout=TIMEOUT)
    except subprocess.TimeoutExpired:
        return None, f'(the compiler ran for more than {TIMEOUT} s)'
    # exit status: 0 done, 1 warnings only, 2 errors
    if r.returncode not in (0, 1) or not os.path.exists(dst):
        return None, r.stdout + r.stderr
    with open(dst, 'rb') as f:
        return f.read(), ''


def main():
    os.chdir(ROOT)
    opts = [a for a in sys.argv[1:] if a.startswith('-')]
    if any(o != '-v' for o in opts):
        sys.exit('Usage: python3 tools/scriptcheck.py [-v] [PATH ...]')
    verbose = bool(opts)
    for sc in (SC, SC4, SC18):
        if not os.path.exists(sc):
            sys.exit(f'error: {sc} missing: build it with make small')
    rows, same = registry()
    have = sources()
    args = []
    for a in (a for a in sys.argv[1:] if not a.startswith('-')):
        named = rows_of(a, rows, same)
        if not named:
            sys.exit(f'error: not in {" or ".join(t[0] for t in TREES)}: {a}')
        args += named
    todo = sorted(set(args)) or sorted(rows)
    problems = [f'no source {rows[p][0]}' for p in todo if rows[p][0] not in have]
    if not args:
        # (a full run also checks that every source has its row)
        problems += [f'no row for {s}' for s, p in sorted(have.items()) if p not in rows]
    todo = [p for p in todo if rows[p][0] in have]
    with ThreadPoolExecutor(min(8, os.cpu_count() or 1)) as pool:
        built = list(pool.map(lambda p: build(p, rows[p][0], *rows[p][3:]), todo))
    ok = 0
    for path, (data, log) in zip(todo, built):
        src, sha1, size = rows[path][:3]
        if data is None:
            problems.append(f'does not compile: {src}')
            print(log.rstrip())
            continue
        if len(data) != size or hashlib.sha1(data).hexdigest() != sha1:
            problems.append(f'differs: {path} ({len(data)} vs {size} bytes)')
            continue
        ok += 1
        if verbose:
            print(f'match      {path}')
    for p in problems:
        print(f'FAIL       {p}')
    print(f'scripts    {ok}/{len(todo)} match')
    sys.exit(1 if problems else 0)


if __name__ == '__main__':
    main()
