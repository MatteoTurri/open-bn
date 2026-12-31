#!/bin/sh
# Link a program (BN_TARGET=<name>) with ld 2.9EE: the executable build/programs/<name>/<name>.
#
# Usage: BN_TARGET=<name> sh tools/relink/link_program.sh   (repository root, in the container;
#        `BN_TARGET=<name> make link` calls it after a full `make check` of the program and fetch.py)
# Inputs: the gate's objects (build/programs/<name>/check/<unit>/out.o) in the order of the program's
#   units.txt, the kit's crt1.o/crti.o/crtn.o and the kit's crtbegin.o/crtend.o (GCC-29_1.RPM,
#   fetch.py), libgcc.a, and the shared libraries of config/programs/<name>/link.txt.
#   Constants come from tools/relink/paths.py and tools/target.py.
# The link line is the one of `gcc` for a dynamic executable: crt1, crti, crtbegin, the objects
#   and the shared libraries, libgcc.a, crtend, crtn. As for bn and the modules, the two crtstuff
#   units are replaced by the kit's crtbegin.o/crtend.o. ld's default script for elf32lsmip gives
#   the base 0x00400000.
# Per-program options: config/programs/<name>/link.txt, one `key value...` per line:
#   lib <file>                    a shared library, linked after the objects
#   lib <file> after <unit>       a shared library ld sees right after that unit: the order in
#                                 which ld meets the libraries fixes the order of .dynsym
#   lib <file> gp_disp <value>    `lib <file>` with another value (hexadecimal) of the library's
#                                 _gp_disp, which ld writes into the GOT from the first library
#                                 that defines it: for an original linked with a build of the
#                                 library that has not been found (docs/original-bytes.md,
#                                 section 4)
#   merge <first unit> <last unit>  the objects of these units and of those between them, merged
#                                 with `ld -r` before the link: it leaves 24 zero bytes in .fini
#                                 (docs/linking.md)
# Outputs (build/programs/<name>/link/), deleted at the start:
#   <name>.unstripped, <name>.map  ld output and map
#   merged.o, merged.txt           the objects of `merge` and their list
#   lib/                           the copies of `gp_disp`
#   <name>.stripped                mipsEEel-linux-strip 2.9EE with no options
#   <name> (in build/programs/<name>/) the stripped file with relvaddr and cpt.offset of
#                                 .compact_rel copied from the original (compact_rel.py)
# Comparison: `BN_TARGET=<name> make link-cmp`.
set -e
[ -z "${VARIANT:-}" ] || { echo "error: VARIANT is for bn, not for a program" >&2; exit 2; }
eval "$(python3 tools/relink/paths.py --sh)"
eval "$(python3 tools/target.py --sh)"
GCCLIB=$(dirname "$LIBGCC")
KIT=docker/kit/rootfs/usr/lib
H=$T_BUILD/link
rm -rf $H/lib
mkdir -p $H/lib
rm -f $H/$T_NAME.unstripped $H/$T_NAME.stripped $H/$T_NAME.map $H/merged.o $H/merged.txt $T_OUTPUT
# the objects in units.txt order, crtstuff units left out (crtbegin/crtend go in their place on the
# link line), the libraries of link.txt inserted where it says
OBJS=$(python3 - <<'PY'
import os, re, struct, sys
sys.path.insert(0, 'tools')
import target
t = target.get()
after, tail, merge = {}, [], None


# a copy of the library where the symbol _gp_disp of .dynsym has the given value
def with_gp_disp(lib, value):
    d = bytearray(open(lib, 'rb').read())
    shoff, = struct.unpack_from('<I', d, 32)
    shnum, = struct.unpack_from('<H', d, 48)
    sec = [struct.unpack_from('<10I', d, shoff + 40 * i) for i in range(shnum)]
    _, _, _, _, off, size, link, *_ = next(s for s in sec if s[1] == 11)  # SHT_DYNSYM
    for sym in range(off, off + size, 16):
        name = sec[link][4] + struct.unpack_from('<I', d, sym)[0]
        if d[name:name + 9] == b'_gp_disp\0':
            struct.pack_into('<I', d, sym + 4, value)
            break
    else:
        sys.exit(f'error: {lib}: no _gp_disp')
    out = f'{t.build}/link/lib/{os.path.basename(lib)}'
    open(out, 'wb').write(d)
    print(f'{os.path.basename(lib)}: _gp_disp 0x{value:x} taken from the original (docs/original-bytes.md)', file=sys.stderr)
    return out


conf = f'{t.config}/link.txt'
if os.path.exists(conf):
    for n, raw in enumerate(open(conf), 1):
        f = raw.split('#', 1)[0].split()
        if not f:
            continue
        if f[0] == 'merge' and len(f) == 3 and merge is None:
            merge = f[1:]
            continue
        if f[0] != 'lib' or len(f) not in (2, 4) or (len(f) == 4 and f[2] not in ('after', 'gp_disp')):
            sys.exit(f'error: {conf}:{n}: expected `lib <file>`, `lib <file> after <unit>`, '
                     '`lib <file> gp_disp <value>` or one `merge <first unit> <last unit>`')
        if not os.path.exists(f[1]):
            sys.exit(f'error: {conf}:{n}: {f[1]} missing (run make link, which runs fetch.py)')
        if len(f) == 4 and f[2] == 'gp_disp':
            try:
                tail.append(with_gp_disp(f[1], int(f[3], 16)))
            except (ValueError, struct.error, StopIteration) as e:
                sys.exit(f'error: {conf}:{n}: {f[1]} with _gp_disp {f[3]}: {e!r}')
        elif len(f) == 4:
            after.setdefault(f[3], []).append(f[1])
        else:
            tail.append(f[1])
out, seen, group = [], set(), []
merging = False
for raw in open(t.units):
    line = raw.split('#', 1)[0].strip()
    if not line:
        continue
    src = line.split('|')[0].strip()
    if src in ('ref/gcc-2.95.2/crtstuff.c', 'ref/gcc-2.95.2/crtstuff_end.c'):
        continue
    o = f"{t.objdir}/{re.sub(r'[^A-Za-z0-9_]', '_', src)}/out.o"
    if not os.path.exists(o):
        sys.exit(f'error: {o} missing: run a full BN_TARGET={t.name} make check first')
    if merge and src == merge[0]:
        merging = True
        out.append(f'{t.build}/link/merged.o')
    if merging:
        group.append(o)
    else:
        out.append(o)
    if merge and src == merge[1]:
        merging = False
    libs = after.get(src, [])
    if merging and libs:
        sys.exit(f'error: {conf}: a library after {src}, inside the merged units')
    out += libs
    seen.add(src)
missing = set(after) - seen
if missing:
    sys.exit(f'error: {conf}: no such unit: {" ".join(sorted(missing))}')
if merge and (merging or not group or merge[1] not in seen):
    sys.exit(f'error: {conf}: no units from {merge[0]} to {merge[1]}')
if group:
    open(f'{t.build}/link/merged.txt', 'w').write(' '.join(group))
print(' '.join(out + tail))
PY
)
[ ! -f $H/merged.txt ] || $LD -m elf32lsmip -r -o $H/merged.o $(cat $H/merged.txt)
$LD -m elf32lsmip -dynamic-linker /lib/ld.so.1 -o $H/$T_NAME.unstripped -Map $H/$T_NAME.map \
    $KIT/crt1.o $KIT/crti.o $GCCLIB/crtbegin.o $OBJS -rpath-link docker/kit/rootfs/lib \
    $LIBGCC $GCCLIB/crtend.o $KIT/crtn.o 2> $H/ld.log || { cat $H/ld.log >&2; exit 1; }
sed 's/^/warning: ld: /' $H/ld.log >&2
$STRIP -o $H/$T_NAME.stripped $H/$T_NAME.unstripped
# relvaddr and cpt.offset of .compact_rel: bytes taken verbatim from the original, as for bn
# (tools/relink/compact_rel.py, docs/original-bytes.md)
python3 tools/relink/compact_rel.py $H/$T_NAME.stripped $T_OUTPUT --orig $T_ELF \
    > $H/compact_rel.log || { cat $H/compact_rel.log >&2; exit 1; }
n=$(sed -n 's/.*, rejected \([0-9]*\) .*/\1/p' $H/compact_rel.log)
[ "${n:-0}" = 0 ] || echo "warning: compact_rel: $n .compact_rel entries rejected, see $H/compact_rel.log" >&2
chmod 755 $T_OUTPUT
echo "linked $T_OUTPUT"
