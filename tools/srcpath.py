#!/usr/bin/env python3
"""Compile a unit with the original path (config/unit_paths.txt).

gcc 2.95 puts the command-line argument as is into `__FILE__`, and the
literals of the `assert`s (and of ERR_put_error in SSL-C) end up in .rodata:
with a different path the unit's data block changes length and shifts
(docs/gate.md).

To reproduce it the unit is compiled from the right cwd with the original path:
  ./src/func.c                          cwd = ref/sqlite-2.7.2
  ./crypto/asn1/../../crypto/asn1/x.c   cwd = ref/sslc-2.1.0
  ../libtiff/tif_fax3.c, objSimpleTextEdit.cpp, ./digest/hmac/../../digest/hmac/hmac.c
                                        virtual tree in build/vpath/<k>: real directories for
                                        every component, relative links to the file and its
                                        siblings (works in the container too)
The rest of the command line (toolchain, -I, -B, -isystem, output) becomes absolute.

Names in the debug information (a module's unit_paths.txt). An unstripped module
(player.so) keeps the `.mdebug`, where gas writes one file descriptor per file name cc1
gave it (`.file`: the source and every header or `#line` file with code in the unit) and
cc1 writes, for the units built with -g, the working directory and the file names into
the stabs (N_SO, N_SOL). Those names come from the line markers of the preprocessor's
output, so for the units of config/modules/<name>/unit_paths.txt the unit is compiled in
two steps: `-E` to out.i (out.ii for C++), the file names of its line markers rewritten
to the original ones, then `-S` on that file; the working directory of the second step
is the original one through tools/fixtime.py --cwd. The `.s` is otherwise the same as
in one step (cc1 reads the preprocessor's output in both cases). Rows:
  unit | original path | original cwd (only for units with stabs) | ours=original ...
the last field renames other files (headers, included sources) or directories, by their
path from the root; a row with unit `*` gives renames for every unit of the table. A
header in the directory of the source takes the directory of the original path.

As a module: command(src, cc_cmd_without_source) -> shell line to run; for the
units not in the tables it changes nothing.
    python3 tools/srcpath.py SRC "compiler line"     the shell line (tools/match.sh)
    python3 tools/srcpath.py --rewrite SRC ARG FILE  rewrite the line markers of FILE
"""
import os
import re

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
TABLE = os.path.join(ROOT, 'config', 'unit_paths.txt')
_MAP = None


def table():
    # the table is built locally and published whole: tools/check.py compiles in
    # parallel, and a thread seeing `_MAP` already assigned but half filled would
    # compile without the remapping
    global _MAP
    if _MAP is None:
        m = {}
        for line in open(TABLE):
            line = line.split('#', 1)[0].strip()
            if '|' in line:
                u, p = (x.strip() for x in line.split('|', 1))
                m[u] = p
        _MAP = m
    return _MAP


def _abs(cmd):
    """-I/-B/-o/-isystem and the first token (the compiler) relative -> absolute against ROOT."""
    out = []
    for i, t in enumerate(cmd.split()):
        m = re.match(r'^(-I|-B|-include)(.+)$', t)
        if m and not m.group(2).startswith('/'):
            t = m.group(1) + os.path.normpath(os.path.join(ROOT, m.group(2))) + ('/' if m.group(2).endswith('/') else '')
        elif i == 0 and not t.startswith('/') and '/' in t:
            t = os.path.join(ROOT, t)
        elif out and out[-1] in ('-o', '-isystem') and not t.startswith('/'):
            t = os.path.join(ROOT, t)
        out.append(t)
    return ' '.join(out)


def prepare(src):
    """-> (absolute cwd, source argument, extra -I) or None if the unit is not in the table."""
    p = table().get(src)
    if p is None:
        return None
    norm = os.path.normpath(p)
    srcdir = os.path.dirname(os.path.join(ROOT, src))
    if not norm.startswith('..') and src.endswith('/' + norm):
        # the original path is a suffix of ours: cwd = the root before it
        return os.path.join(ROOT, src[:-len(norm)]), p, ''
    # Otherwise a virtual tree in build/vpath/<key>: real directories for every
    # component of the original path and a link to the file only (the kernel resolves
    # `..` physically: a link to a directory would break `./digest/hmac/../../digest/...`).
    key = re.sub(r'[^A-Za-z0-9_]', '_', src)
    vroot = os.path.join(ROOT, 'build', 'vpath', key)
    parts = [x for x in p.split('/') if x not in ('', '.')]
    depth, lo = 0, 0
    for x in parts[:-1]:
        depth += -1 if x == '..' else 1
        lo = min(lo, depth)
    cwd = os.path.join(vroot, *(['w'] * -lo)) if lo else vroot
    os.makedirs(cwd, exist_ok=True)
    cur = cwd
    for x in parts[:-1]:
        cur = os.path.normpath(os.path.join(cur, x))
        os.makedirs(cur, exist_ok=True)
    # in the virtual folder: the file with the original name and all the files of the
    # real folder, so quoted includes find the same sibling headers with the same
    # precedence (an extra -I would change the order: incflat's hmac.h instead of the
    # one next to the source)
    links = {parts[-1]: os.path.join(ROOT, src)}
    for f in os.listdir(srcdir):
        if f not in links and os.path.isfile(os.path.join(srcdir, f)):
            links[f] = os.path.join(srcdir, f)
    for name, target in links.items():
        link = os.path.join(cur, name)
        rel = os.path.relpath(target, cur)
        if not os.path.islink(link) or os.readlink(link) != rel:
            if os.path.lexists(link):
                os.unlink(link)
            os.symlink(rel, link)
    return cwd, p, ''


TIMES = os.path.join(ROOT, 'config', 'unit_times.txt')
_TIMES = None


def times():
    """unit -> UTC epoch of the original build time (config/unit_times.txt)"""
    global _TIMES
    if _TIMES is None:
        import calendar
        import time as _t
        m = {}
        if os.path.exists(TIMES):
            for line in open(TIMES):
                line = line.split('#', 1)[0].strip()
                if '|' in line:
                    u, d = (x.strip() for x in line.split('|', 1))
                    m[u] = calendar.timegm(_t.strptime(' '.join(d.split()), '%b %d %Y %H:%M:%S'))
        _TIMES = m
    return _TIMES


_NAMES = None


def names():
    """unit -> (original path, original cwd or None, [(ours, original)]) from the current
    target's unit_paths.txt (modules only); the renames of the `*` row are appended to
    every unit's."""
    global _NAMES
    if _NAMES is None:
        import sys
        sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
        import target
        t = target.get()
        m, common = {}, []
        f = os.path.join(ROOT, t.config, 'unit_paths.txt')
        if not t.is_main and os.path.exists(f):
            for n, line in enumerate(open(f), 1):
                line = line.split('#', 1)[0].strip()
                if not line:
                    continue
                cols = [x.strip() for x in line.split('|')] + ['', '', '']
                maps = [tuple(x.split('=', 1)) for x in cols[3].split()]
                if any(len(x) != 2 for x in maps):
                    raise SystemExit(f'error: {f}:{n}: renames are ours=original')
                if cols[0] == '*':
                    common += maps
                else:
                    m[cols[0]] = (cols[1], cols[2] or None, maps)
        _NAMES = {u: (p, c, maps + common) for u, (p, c, maps) in m.items()}
    return _NAMES


def map_name(src, arg, name, ccwd):
    """The original name of the file `name` of a line marker (cpp's spelling; `ccwd` the
    directory cpp ran in, `arg` the source argument it was given)."""
    path, _cwd, maps = names()[src]
    if name == arg:
        return path
    p = os.path.normpath(name if os.path.isabs(name) else os.path.join(ccwd, name))
    if p != ROOT and not p.startswith(ROOT + '/'):
        return name
    rel = os.path.relpath(p, ROOT)
    if rel == src:
        return path
    for ours, orig in maps:
        if rel == ours:
            return orig
        if rel.startswith(ours + '/'):
            return orig + rel[len(ours):]
    d = os.path.dirname(src)
    if rel.startswith(d + '/'):
        return os.path.join(os.path.dirname(path), rel[len(d) + 1:])
    return name


_MARKER = re.compile(r'^(# \d+ ")([^"]*)(".*)$')


def rewrite(src, arg, file):
    """Rewrite in place the file names of the line markers of a preprocessed file."""
    ccwd = os.getcwd()
    out = []
    for line in open(file, encoding='latin-1'):
        m = _MARKER.match(line)
        if m:
            line = m.group(1) + map_name(src, arg, m.group(2), ccwd) + m.group(3) + '\n'
        out.append(line)
    with open(file, 'w', encoding='latin-1') as f:
        f.writelines(out)


def command(src, cc_cmd):
    """cc_cmd = the compiler line without the source at the end, with `-S` and `-o X.s`.
    For the units of config/unit_times.txt the preprocessor runs under tools/fixtime.py
    (original build time for __DATE__/__TIME__); for those of the module's
    unit_paths.txt the compilation goes through the line-marker rewrite (see above)."""
    prep = prepare(src)
    ep = times().get(src)
    if prep is None:
        cwd, arg, extra = None, src, ''
    else:
        cwd, arg, extra = prep
    cmd = _abs(cc_cmd) if cwd else cc_cmd
    fixtime = f'python3 {os.path.join(ROOT, "tools", "fixtime.py")}'
    row = names().get(src)
    if row is not None:
        m = re.search(r' -o (\S+)\.s\b', cmd)
        if ' -S ' not in cmd or not m:
            raise SystemExit(f'error: srcpath: {src}: the compiler line has no -S and -o X.s')
        pre = cmd.replace(' -S ', ' -E ', 1)
        ifile = m.group(1) + ('.ii' if src.endswith(('.cpp', '.cc', '.cxx', '.C')) else '.i')
        pre = pre.replace(m.group(0), f' -o {ifile}')
        if ep is not None:
            pre = f'{fixtime} {ep} -- {pre}'
        cc1 = cmd
        if row[1]:
            cc1 = f'{fixtime} --cwd {row[1]} -- {cc1}'
        line = (f'{pre} {extra} {arg} && python3 {os.path.join(ROOT, "tools", "srcpath.py")} '
                f'--rewrite {src} {arg} {ifile} && {cc1} {ifile}')
        return f'cd {cwd} && {line}' if cwd else line
    if ep is not None:
        cmd = f'{fixtime} {ep} -- {cmd}'
    if cwd:
        return f'cd {cwd} && {cmd} {extra} {arg}'
    return f'{cmd} {arg}'


if __name__ == '__main__':
    import sys
    if sys.argv[1:2] == ['--rewrite']:
        rewrite(*sys.argv[2:5])
    else:
        # tools/match.sh: python3 tools/srcpath.py SRC "compiler line without the source"
        print(command(sys.argv[1], sys.argv[2]))
