#!/usr/bin/env python3
"""Dump and compare the `.mdebug` (MIPS ECOFF symbolic debug) of two ELF files.

The `.mdebug` of a linked image is ld's merge of the `.mdebug` of its objects: one file
descriptor (FDR) per source file gas saw (`.file`), each with its procedures (PDR), local
symbols (the stabs of the `-g` units, `stStatic`/`stProc`/... of the others), auxiliary
entries and local strings, plus the external symbols (EXTR) with the FDR each comes from.
The dump prints each FDR as text, with string offsets resolved and indices made relative
to the FDR, so the dump of an FDR depends only on its object, and the diff attributes
every difference to a source file.

    python3 tools/mdebug.py dump ELF [--fd N|NAME] [--ext]   text dump (all FDRs or one)
    python3 tools/mdebug.py fds ELF                          FDR table: index, counts, name
    python3 tools/mdebug.py diff ORIG OURS [-v] [--fd NAME]  FDRs aligned by name, per-FDR
                                                             summary of the differences
                                                             (-v: the differing lines)
    python3 tools/mdebug.py ext ORIG OURS                    external symbols whose FDR or
                                                             attributes differ

Without arguments `diff` compares the current target's original (BN_TARGET) with its
unstripped link (build/modules/<name>/link/<name>.unstripped.so). Runs on the host (no
binutils needed).
"""
import difflib
import os
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)

HDR_FIELDS = ('magic vstamp ilineMax cbLine cbLineOffset idnMax cbDnOffset ipdMax cbPdOffset '
              'isymMax cbSymOffset ioptMax cbOptOffset iauxMax cbAuxOffset issMax cbSsOffset '
              'issExtMax cbSsExtOffset ifdMax cbFdOffset crfd cbRfdOffset iextMax cbExtOffset').split()
ST = {0: 'Nil', 1: 'Global', 2: 'Static', 3: 'Param', 4: 'Local', 5: 'Label', 6: 'Proc', 7: 'Block',
      8: 'End', 9: 'Member', 10: 'Typedef', 11: 'File', 14: 'StaticProc', 15: 'Constant', 26: 'Struct',
      27: 'Union', 28: 'Enum', 34: 'Indirect'}
SC = {0: 'Nil', 1: 'Text', 2: 'Data', 3: 'Bss', 4: 'Register', 5: 'Abs', 6: 'Undefined', 7: 'CdbLocal',
      8: 'Bits', 9: 'DbxRegister', 10: 'RegImage', 11: 'Info', 12: 'UserStruct', 13: 'SData', 14: 'SBss',
      15: 'RData', 16: 'Var', 17: 'Common', 18: 'SCommon', 19: 'VarRegister', 20: 'Variant',
      21: 'SUndefined', 22: 'Init', 23: 'BasedVar', 24: 'XData', 25: 'PData', 26: 'Fini', 27: 'RConst'}
STAB = {0x20: 'GSYM', 0x22: 'FNAME', 0x24: 'FUN', 0x26: 'STSYM', 0x28: 'LCSYM', 0x2c: 'ROSYM',
        0x3c: 'OPT', 0x40: 'RSYM', 0x44: 'SLINE', 0x64: 'SO', 0x80: 'LSYM', 0x82: 'BINCL',
        0x84: 'SOL', 0xa0: 'PSYM', 0xa2: 'EINCL', 0xc0: 'LBRAC', 0xc2: 'EXCL', 0xe0: 'RBRAC'}
STAB_MARK = 0x8F300


class Mdebug:
    def __init__(self, path):
        import target
        self.path = path
        d = self.data = open(path, 'rb').read()
        secs = target.elf_sections(path)
        if '.mdebug' not in secs:
            sys.exit(f'error: {path} has no .mdebug')
        _a, off, self.size, _t = secs['.mdebug']
        self.hdr = dict(zip(HDR_FIELDS, struct.unpack_from('<hh23i', d, off)))
        h = self.hdr
        self.ss = d[h['cbSsOffset']:h['cbSsOffset'] + h['issMax']]
        self.ssext = d[h['cbSsExtOffset']:h['cbSsExtOffset'] + h['issExtMax']]
        self.aux = list(struct.unpack_from(f"<{h['iauxMax']}I", d, h['cbAuxOffset']))
        self.rfd = list(struct.unpack_from(f"<{h['crfd']}I", d, h['cbRfdOffset']))
        self.syms = [self._sym(h['cbSymOffset'] + 12 * i) for i in range(h['isymMax'])]
        self.pdrs = []
        for i in range(h['ipdMax']):
            v = struct.unpack_from('<9i2h3i', d, h['cbPdOffset'] + 52 * i)
            self.pdrs.append(dict(zip(('adr isym iline regmask regoffset iopt fregmask fregoffset '
                                       'frameoffset framereg pcreg lnLow lnHigh cbLineOffset').split(), v)))
        self.fds = []
        for i in range(h['ifdMax']):
            v = struct.unpack_from('<10I2H7I', d, h['cbFdOffset'] + 72 * i)
            f = dict(zip(('adr rss issBase cbSs isymBase csym ilineBase cline ioptBase copt ipdFirst cpd '
                          'iauxBase caux rfdBase crfd bits cbLineOffset cbLine').split(), v))
            b = f['bits']
            f['lang'] = b & 0x1f
            f['fMerge'] = (b >> 5) & 1
            f['fReadin'] = (b >> 6) & 1
            f['fBigendian'] = (b >> 7) & 1
            f['glevel'] = (b >> 8) & 3
            f['name'] = self.lstr(f, f['rss']) if f['rss'] != 0xffffffff else ''
            f['index'] = i
            self.fds.append(f)
        self.exts = []
        for i in range(h['iextMax']):
            o = h['cbExtOffset'] + 16 * i
            b1, _b2, ifd = struct.unpack_from('<BBh', d, o)
            s = self._sym(o + 4)
            s.update(ifd=ifd, weakext=(b1 >> 2) & 1, jmptbl=b1 & 1, cobol_main=(b1 >> 1) & 1,
                     name=self._cstr(self.ssext, s['iss']))
            self.exts.append(s)

    def _sym(self, o):
        iss, value, bits = struct.unpack_from('<iiI', self.data, o)
        return {'iss': iss, 'value': value, 'st': bits & 0x3f, 'sc': (bits >> 6) & 0x1f,
                'reserved': (bits >> 11) & 1, 'index': bits >> 12}

    @staticmethod
    def _cstr(buf, i):
        if i < 0 or i >= len(buf):
            return f'<iss {i}>'
        e = buf.find(b'\0', i)
        return buf[i:e].decode('latin-1')

    def lstr(self, f, iss):
        return self._cstr(self.ss, f['issBase'] + iss) if iss >= 0 else ''

    def fd_lines(self, f, with_pdr_adr=True):
        """The text of one FDR: header, procedures, local symbols, aux, rfd."""
        out = [f"FD {f['name']}  lang={f['lang']} glevel={f['glevel']} fMerge={f['fMerge']} "
               f"fBigendian={f['fBigendian']} csym={f['csym']} cpd={f['cpd']} caux={f['caux']} "
               f"crfd={f['crfd']} copt={f['copt']} cline={f['cline']}"]
        base = f['isymBase']
        for k in range(f['cpd']):
            p = self.pdrs[f['ipdFirst'] + k]
            sym = self.syms[base + p['isym']] if 0 <= p['isym'] < f['csym'] else None
            nm = self.lstr(f, sym['iss']) if sym else f"<isym {p['isym']}>"
            out.append(f"  PD {nm} isym={p['isym']} regmask={p['regmask']:#x} regoffset={p['regoffset']} "
                       f"fregmask={p['fregmask']:#x} fregoffset={p['fregoffset']} frame={p['frameoffset']} "
                       f"framereg={p['framereg']} pcreg={p['pcreg']} ln={p['lnLow']}..{p['lnHigh']}"
                       + (f" adr={p['adr']:#x}" if with_pdr_adr else ''))
        for k in range(f['csym']):
            s = self.syms[base + k]
            out.append('  ' + self.sym_text(f, s, k))
        if f['caux']:
            a = self.aux[f['iauxBase']:f['iauxBase'] + f['caux']]
            for k in range(0, len(a), 8):
                out.append(f'  AUX {k:4d}: ' + ' '.join(f'{x:08x}' for x in a[k:k + 8]))
        if f['crfd']:
            out.append('  RFD ' + ' '.join(fd_key(self.fds[x]['name']) if x < len(self.fds) else str(x)
                                           for x in self.rfd[f['rfdBase']:f['rfdBase'] + f['crfd']]))
        return out

    def sym_text(self, f, s, k):
        name = self.lstr(f, s['iss'])
        if s['index'] & 0xFFF00 == STAB_MARK:
            code = s['index'] - STAB_MARK
            return f"{k:5d} stab {STAB.get(code, hex(code)):5s} value={s['value']:#x} {name!r}"
        st = ST.get(s['st'], s['st'])
        sc = SC.get(s['sc'], s['sc'])
        return f"{k:5d} {st}/{sc} value={s['value']:#x} index={s['index']:#x} {name!r}"

    def ext_text(self, e):
        fd = self.fds[e['ifd']]['name'] if 0 <= e['ifd'] < len(self.fds) else str(e['ifd'])
        return (f"{e['name']} {ST.get(e['st'], e['st'])}/{SC.get(e['sc'], e['sc'])} value={e['value']:#x} "
                f"index={e['index']:#x} weak={e['weakext']} fd={fd}")


def fd_key(name):
    """Name of an FDR for the alignment: the basename (paths differ between the builds)."""
    return os.path.basename(name)


def default_pair():
    import target
    t = target.get()
    # link_program.sh writes <name>.unstripped, link_module.sh <name>.unstripped.so
    ext = '' if t.kind == 'programs' else '.so'
    return t.path(t.elf), t.path(f'{t.build}/link/{t.name}.unstripped{ext}')


def align(a, b):
    """Pairs (i, j) of FDR indices (None on the missing side), aligned on the basenames."""
    ka = [fd_key(f['name']) for f in a.fds]
    kb = [fd_key(f['name']) for f in b.fds]
    out = []
    for tag, i1, i2, j1, j2 in difflib.SequenceMatcher(None, ka, kb, autojunk=False).get_opcodes():
        if tag == 'equal':
            out.extend(zip(range(i1, i2), range(j1, j2)))
        elif tag == 'replace' and i2 - i1 == j2 - j1:
            out.extend(zip(range(i1, i2), range(j1, j2)))
        else:
            out.extend((i, None) for i in range(i1, i2))
            out.extend((None, j) for j in range(j1, j2))
    return out


def cmd_fds(m):
    for f in m.fds:
        print(f"{f['index']:4d} adr={f['adr']:#010x} csym={f['csym']:6d} cpd={f['cpd']:4d} caux={f['caux']:5d} "
              f"glevel={f['glevel']} {f['name']}")


def cmd_diff(a, b, verbose, only):
    print(f"orig {a.path}: {a.size} B, {len(a.fds)} FDRs, {len(a.syms)} symbols, {len(a.exts)} externals, "
          f"ss {a.hdr['issMax']}, ssExt {a.hdr['issExtMax']}, aux {a.hdr['iauxMax']}")
    print(f"ours {b.path}: {b.size} B, {len(b.fds)} FDRs, {len(b.syms)} symbols, {len(b.exts)} externals, "
          f"ss {b.hdr['issMax']}, ssExt {b.hdr['issExtMax']}, aux {b.hdr['iauxMax']}")
    nsame = 0
    for i, j in align(a, b):
        fa = a.fds[i] if i is not None else None
        fb = b.fds[j] if j is not None else None
        if only and only not in ((fa or fb)['name']):
            continue
        if fa is None:
            print(f"+ ours only  [{j}] {fb['name']} csym={fb['csym']} cpd={fb['cpd']}")
            continue
        if fb is None:
            print(f"- orig only  [{i}] {fa['name']} csym={fa['csym']} cpd={fa['cpd']} caux={fa['caux']}")
            continue
        la, lb = a.fd_lines(fa, False), b.fd_lines(fb, False)
        la[0], lb[0] = la[0][la[0].index('  '):], lb[0][lb[0].index('  '):]
        name = '' if fa['name'] == fb['name'] else f"  name {fa['name']!r} vs {fb['name']!r}"
        if la == lb:
            if name:
                print(f"~ [{i}/{j}] {fa['name']}{name}")
            else:
                nsame += 1
            continue
        d = [x for x in difflib.unified_diff(la, lb, 'orig', 'ours', n=0, lineterm='')
             if not x.startswith(('---', '+++', '@@'))]
        nm = sum(1 for x in d if x.startswith('-'))
        np_ = sum(1 for x in d if x.startswith('+'))
        print(f"! [{i}/{j}] {fa['name']}{name}: csym {fa['csym']}/{fb['csym']} caux {fa['caux']}/{fb['caux']} "
              f"-{nm} +{np_} lines")
        if verbose:
            for x in d[:verbose]:
                print('    ' + x)
    print(f'{nsame} FDRs identical')


def cmd_ext(a, b):
    ea = {e['name']: e for e in a.exts}
    eb = {e['name']: e for e in b.exts}
    for n in sorted(set(ea) | set(eb)):
        x, y = ea.get(n), eb.get(n)
        if x is None:
            print(f'+ ours only  {b.ext_text(y)}')
        elif y is None:
            print(f'- orig only  {a.ext_text(x)}')
        else:
            tx, ty = a.ext_text(x), b.ext_text(y)
            # the FDR is compared by basename: paths differ between the builds
            fx, fy = fd_key(tx.split(' fd=')[1]), fd_key(ty.split(' fd=')[1])
            if tx.split(' fd=')[0] != ty.split(' fd=')[0] or fx != fy:
                print(f'! {tx}\n      ours {ty}')
    order_a = [e['name'] for e in a.exts if e['name'] in eb]
    order_b = [e['name'] for e in b.exts if e['name'] in ea]
    print(f'order of the common externals: {"same" if order_a == order_b else "different"}')


def main():
    args = sys.argv[1:]
    if not args:
        sys.exit(__doc__)
    cmd, rest = args[0], args[1:]
    opts = {}
    pos = []
    k = 0
    while k < len(rest):
        if rest[k] in ('--fd',):
            opts[rest[k]] = rest[k + 1]
            k += 2
            continue
        if rest[k] == '-v':
            opts['-v'] = 200
        elif rest[k].startswith('-v='):
            opts['-v'] = int(rest[k][3:])
        elif rest[k] == '--ext':
            opts['--ext'] = True
        else:
            pos.append(rest[k])
        k += 1
    if cmd == 'dump':
        m = Mdebug(pos[0])
        print(' '.join(f'{k}={v}' for k, v in m.hdr.items()))
        sel = opts.get('--fd')
        for f in m.fds:
            if sel is None or sel == str(f['index']) or sel in f['name']:
                print(f"[{f['index']}] adr={f['adr']:#x}")
                print('\n'.join(m.fd_lines(f)))
        if '--ext' in opts:
            for e in m.exts:
                print('EXT ' + m.ext_text(e))
    elif cmd == 'fds':
        cmd_fds(Mdebug(pos[0]))
    elif cmd in ('diff', 'ext'):
        pa, pb = pos if len(pos) == 2 else default_pair()
        a, b = Mdebug(pa), Mdebug(pb)
        if cmd == 'diff':
            cmd_diff(a, b, opts.get('-v', 0), opts.get('--fd'))
        else:
            cmd_ext(a, b)
    else:
        sys.exit(__doc__)


if __name__ == '__main__':
    main()
