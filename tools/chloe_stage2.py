"""Builds stage 2 of the Chloe library from src/chloe/stage2/ (docs/dnas.md, "Chloe").

Imported by tools/chloe.py; runs in the open-bn-env container. Stage 2 is a chain of programs of the PS2, each inside
the one that starts it, from the inside out:

    eeload/         the EELOAD for ROM 1.00 and for 1.01, each in a ROMDIR image
    mbrserv/        mbrserv.irx, encrypted in the data of mbrstart.irx (IOP)
    kpatch/         kpatch, with the two images and mbrstart.irx in its data
    romboot/        loader, with kpatch compressed in its data; romboot, with loader in its data
    unpack/         unpack, with romboot scrambled in two VIF1 packets; decrypt, with unpack encrypted after it

The compilers are those of the PS2 SDK (tools/fetch_sdk_gcc.py), the linker is the one of bn.
"""
import os
import shutil
import struct
import subprocess
from concurrent.futures import ThreadPoolExecutor

import chloe_layers as layers
import irx

SRC = 'src/chloe/stage2'
OUT = 'build/chloe/stage2'
SDK = 'docker/toolchain/sdk'
BINUTILS = 'docker/toolchain/sonybinutils/mipsEEel-linux-'
IOP_LIB = f'{SDK}/iop-2.8.1/lib/gcc-lib/mipsel-scei-elfl/2.8.1'

# The assemblers of the SDK relax the load of a symbol with a memcpy() between overlapping blocks. At some alignments,
# which vary with the length of the file names, the SSSE3 memcpy() of glibc garbles it; the plain one does not.
ENV = {**os.environ, 'GLIBC_TUNABLES': 'glibc.cpu.hwcaps=-SSSE3,-Fast_Unaligned_Load'}

# A tool chain: the compiler and the assembler, which in the SDK did not always come from the same release.
KERNEL = ('ee-2.9-990721/lib/gcc-lib/ee/2.9-ee-990721', 'ee-2.9-991111-01')
LIBKERNL = ('ee-2.9-991111/lib/gcc-lib/ee/2.9-ee-991111', 'ee-2.96-001003')
JUNE_2001 = ('ee-2.96-001003/lib/gcc-lib/ee/2.96-ee-001003-1', 'ee-2.96-001003')
JUNE_2001_OLD_AS = (JUNE_2001[0], 'ee-2.9-991111')

SIF = '-ffunction-sections'
EELOAD = [
    ('eeload/crt0.s', KERNEL, ''),
    ('eeload/main.c', KERNEL, '-mno-split-addresses'),
    ('osdpatch_image', None, ''),
    ('eeload/libkernl/eeloadfile.c', KERNEL, ''),
    ('eeload/libkernl/klib.s', KERNEL, ''),
    ('eeload/libkernl/sifcmd.c', KERNEL, SIF),
    ('eeload/libkernl/writebackdcache.s', KERNEL, ''),
    ('eeload/libkernl/sifrpc.c', KERNEL, SIF),
    ('eeload/libkernl/iopreset.c', KERNEL, SIF),
    ('eeload/libkernl/intr.c', KERNEL, SIF),
    ('eeload/libgcc/__main.c', KERNEL, ''),
    ('eeload/libc/strncpy.S', KERNEL, ''),
]
KPATCH = [
    ('crt/crtbegin.s', JUNE_2001, ''),
    ('kpatch/crt0.s', JUNE_2001, ''),
    ('kpatch/stubs.c', JUNE_2001, ''),
    ('kpatch/main.c', JUNE_2001, ''),
    ('kpatch/loadfile.c', JUNE_2001, ''),
    ('lbbyee_stub', None, ''),
    ('kpatch/eeload.c', KERNEL, ''),
    ('iopmod', None, ''),
    ('eeload100', None, ''),
    ('eeload101', None, ''),
    ('kpatch/libkernl/klib.s', LIBKERNL, ''),
    ('kpatch/libkernl/cache.c', LIBKERNL, ''),
    ('kpatch/libkernl/sifrpc.c', LIBKERNL, ''),
    ('kpatch/libkernl/iopheap.c', LIBKERNL, ''),
    ('kpatch/libkernl/iopreset.c', LIBKERNL, ''),
    ('tlb_srcfile', None, ''),
    ('kpatch/libkernl/tlbfunc.c', LIBKERNL, ''),
    ('kpatch/libkernl/exception.s', LIBKERNL, ''),
    ('kpatch/libkernl/diei.c', LIBKERNL, ''),
    ('kpatch/libkernl/initsys.c', LIBKERNL, ''),
    ('execps2_srcfile', None, ''),
    ('kpatch/libkernl/execps2.c', LIBKERNL, ''),
    ('kpatch/libkernl/exit.c', LIBKERNL, ''),
    ('kpatch/libkernl/query.c', LIBKERNL, ''),
    ('alarm_srcfile', None, ''),
    ('kpatch/libkernl/intr.c', LIBKERNL, ''),
    ('kpatch/libkernl/thread.c', LIBKERNL, ''),
    ('kpatch/libkernl/sifcmd.c', LIBKERNL, ''),
    ('kpatch/libkernl/writebackdcache.s', LIBKERNL, ''),
    ('libc/memcpy.S', LIBKERNL, ''),
    ('libc/strcmp.S', LIBKERNL, ''),
    ('libc/strncpy.S', LIBKERNL, ''),
    ('crt/crtend.s', JUNE_2001, ''),
]
# the pieces that libkernl copies into the kernel, each linked at its address there
KERNEL_PIECES = {
    'tlb_srcfile': (0x80075000, ['kpatch/libkernl/tlb/tlb.c']),
    'execps2_srcfile': (0x80074000, ['kpatch/libkernl/execps2/execps2.c']),
    'alarm_srcfile': (0x80076000, ['kpatch/libkernl/alarm/alarm.c', 'kpatch/libkernl/alarm/handler.s']),
}
LOADER = [('crt/crtbegin.s', JUNE_2001, ''), ('romboot/loader.s', JUNE_2001, ''), ('program_lz', None, ''),
          ('crt/crtend.s', JUNE_2001, '')]
ROMBOOT = [
    ('crt/crtbegin.s', JUNE_2001, ''),
    ('romboot/start.s', JUNE_2001, ''),
    ('romboot/romboot.c', JUNE_2001_OLD_AS, ''),
    ('libc/memcpy.S', LIBKERNL, ''),
    ('libc/memset.S', JUNE_2001, ''),
    ('loader', None, ''),
    ('crt/crtend.s', JUNE_2001, ''),
]
UNPACK = [
    ('crt/crtbegin.s', JUNE_2001, ''),
    ('unpack/unpack.c', JUNE_2001_OLD_AS, ''),
    ('unpack/gs.c', JUNE_2001_OLD_AS, ''),
    ('packet0', None, ''),
    ('packet1', None, ''),
    ('crt/crtend.s', JUNE_2001, ''),
]
DECRYPT = [('crt/crtbegin.s', JUNE_2001, ''), ('unpack/decrypt.s', JUNE_2001, ''), ('des_round_keys', None, ''),
           ('unpack/libdes.s', JUNE_2001, ''), ('crt/crtend.s', JUNE_2001, '')]
MBRSERV = ['mbrserv/mbrserv.c', 'mbrserv/mbrserv_imports.s']
MBRSTART = ['mbrserv/mbrstart.c', 'mbrserv/mbrstart_imports.s']

# the places of the image of the stage and of the scrambled program
UNPACK_AT = 0xc00
PACKETS_AT = (0x2000, 0x63c0)           # and the end of the second is the end of the stage
PROGRAM_LZ_AT = 0xe00 + 0x280           # in romboot: in the data of the loader
ROUND_KEYS_AT = 0x600


class BuildError(Exception):
    pass


def run(cmd):
    r = subprocess.run(cmd, shell=True, capture_output=True, text=True, env=ENV)
    if r.returncode:
        raise BuildError(f'{cmd}\n{r.stderr.rstrip()}')


def pad(name, data, size):
    if len(data) > size:
        raise BuildError(f'{name}: {len(data)} B, but the place it goes to has {size}')
    return data + bytes(size - len(data))


def stem_of(src, tag=''):
    return f'{OUT}/{tag}{src.replace("/", "_")}'


def compile_ee(src, chain, flags='', tag=''):
    """Compile or assemble a source for the EE; returns the object."""
    lib, assembler = f'{SDK}/{chain[0]}', chain[1]
    gcc = f'COMPILER_PATH={lib} {SDK}/{chain[0].split("/")[0]}/bin/ee-gcc -B{lib}/'
    stem = stem_of(src, tag)
    how = f'-O2 -G0 {flags} -S' if src.endswith('.c') else f'-x assembler-with-cpp -E -P {flags}'
    run(f'{gcc} -I{SRC}/include/ee -I{SRC}/include {how} -o {stem}.s {SRC}/{src}')
    run(f'{SDK}/{assembler}/ee/bin/as -G0 -o {stem}.o {stem}.s')
    return f'{stem}.o'


def compile_iop(src):
    stem = stem_of(src)
    run(f'COMPILER_PATH={IOP_LIB} {SDK}/iop-2.8.1/bin/iop-gcc -B{IOP_LIB}/ -O2 -G0 -I{SRC}/include/iop '
        f'-Wa,-I{SRC}/include/iop -c -o {stem}.o {SRC}/{src}')
    return f'{stem}.o'


def data_object(name, data, align=4, section='.data', iop=False):
    """An object with the bytes in a section, between <name> and <name>_end."""
    lines = [f'\t.section {section}\n\t.align\t{align}\n\t.globl\t{name}\n\t.globl\t{name}_end\n{name}:']
    for at in range(0, len(data), 16):
        lines.append('\t.byte\t' + ','.join(map(str, data[at:at + 16])))
    lines.append(f'{name}_end:\n')
    stem = f'{OUT}/{name}'
    with open(f'{stem}.s', 'w') as f:
        f.write('\n'.join(lines))
    run(f'{IOP_LIB}/as -G0 -o {stem}.o {stem}.s' if iop else f'{SDK}/ee-2.96-001003/ee/bin/as -G0 -o {stem}.o {stem}.s')
    return f'{stem}.o'


def link(name, script, objects, options=''):
    """Link a program; returns its bytes."""
    stem = f'{OUT}/{name}'
    run(f'{BINUTILS}ld -m elf32lsmip -T {SRC}/{script} {options} -Map {stem}.map -o {stem}.elf {" ".join(objects)}')
    run(f'{BINUTILS}objcopy -O binary {stem}.elf {stem}.bin')
    with open(f'{stem}.bin', 'rb') as f:
        return f.read()


def module_filler(image, des):
    """The filler before mbrserv in the original; image is the stage without the cipher of ChloeMaple."""
    unpack = bytes(UNPACK_AT) + des.crypt(image[UNPACK_AT:], decrypt=True)
    halves = [layers.vif_unpack(unpack[at:end]) for at, end in zip(PACKETS_AT, PACKETS_AT[1:] + (len(unpack),))]
    romboot = b''.join(map(layers.gs_unscramble, halves))
    kpatch = layers.decompress(romboot[PROGRAM_LZ_AT:])
    # iopmod is the first ELF file in it, and the image of the module the .data of that
    iopmod = kpatch[kpatch.index(b'\x7fELF'):]
    return layers.module_cipher(irx.data_of(iopmod)[:layers.MODULE_FILLER])


def build(original):
    """The encrypted bytes of the stage; original, those of bn, is only for the key schedule and the filler."""
    if not os.path.isdir(SDK):
        raise BuildError(f'{SDK}/ is missing: make sdk-gcc')
    # nothing of an earlier build may pass for the output of a tool that wrote none
    shutil.rmtree(OUT, ignore_errors=True)
    os.makedirs(OUT)
    original = layers.chloe_cipher(original, decrypt=True)
    round_keys = original[ROUND_KEYS_AT:ROUND_KEYS_AT + 16 * 8]

    # every source first, in parallel
    jobs, chains = {}, {}
    with ThreadPoolExecutor() as pool:
        for src, chain, flags in KPATCH + LOADER + ROMBOOT + UNPACK + DECRYPT:
            if chain and chains.setdefault(src, (chain, flags)) != (chain, flags):
                raise BuildError(f'{src}: two tool chains')
            if chain and (src, '') not in jobs:
                jobs[src, ''] = pool.submit(compile_ee, src, chain, flags)
        for _, sources in KERNEL_PIECES.values():
            for src in sources:
                jobs[src, ''] = pool.submit(compile_ee, src, LIBKERNL)
        jobs['kpatch/lbbyee.s', ''] = pool.submit(compile_iop, 'kpatch/lbbyee.s')
        for src in MBRSERV + MBRSTART:
            jobs[src, ''] = pool.submit(compile_iop, src)
        for rom in (100, 101):
            tag = f'rom{rom}_'
            for src, chain, flags in EELOAD + [('eeload/osdpatch.c', KERNEL, '')]:
                if chain:
                    jobs[src, tag] = pool.submit(compile_ee, src, chain, f'-DROMVER={rom} {flags}', tag)
    objects = {key: job.result() for key, job in jobs.items()}

    def program(parts, data, tag=''):
        """The objects of a list of parts, those without a source from data."""
        return [objects[src, tag] if chain else data[src] for src, chain, _ in parts]

    kpatch_data = {}
    for rom in (100, 101):
        tag = f'rom{rom}_'
        osdpatch = link(f'{tag}osdpatch', 'eeload/osdpatch.ld', [objects['eeload/osdpatch.c', tag]])
        data = {'osdpatch_image': data_object('osdpatch_image', osdpatch)}
        eeload = link(f'{tag}eeload', 'eeload/eeload.ld', program(EELOAD, data, tag))
        kpatch_data[f'eeload{rom}'] = data_object(f'eeload{rom}', layers.romdir_image(eeload, rom))

    des = layers.Des(*des_tables(objects['unpack/libdes.s', '']), struct.unpack('<16Q', round_keys))
    mbrserv = irx.link([objects[src, ''] for src in MBRSERV])
    image = layers.module_image(mbrserv, module_filler(original, des))
    mbr_image = data_object('mbr_image', image, iop=True)
    mbrstart = irx.link([objects[src, ''] for src in MBRSTART] + [mbr_image])
    kpatch_data['iopmod'] = data_object('iopmod', mbrstart)

    for name, (address, sources) in KERNEL_PIECES.items():
        piece = link(name, 'kpatch/libkernl/srcfile.ld', [objects[src, ''] for src in sources],
                     f'-Ttext 0x{address:x}')
        kpatch_data[name] = data_object(name, piece, align=3)
    stub = irx.sections_of(objects['kpatch/lbbyee.s', ''])
    kpatch_data['lbbyee_stub'] = data_object('lbbyee_stub', stub['.text'] + stub['.data'], align=3)
    kpatch = link('kpatch', 'kpatch/kpatch.ld', program(KPATCH, kpatch_data))

    program_lz = data_object('program_lz', layers.compress(kpatch))
    loader = link('loader', 'romboot/loader.ld', program(LOADER, {'program_lz': program_lz}))
    loader = data_object('loader', loader, 7, '.rodata')
    romboot = link('romboot', 'romboot/romboot.ld', program(ROMBOOT, {'loader': loader}))
    romboot = pad('romboot', romboot, 2 * layers.GS_HALF)
    packets = {}
    for k in range(2):
        half = romboot[k * layers.GS_HALF:(k + 1) * layers.GS_HALF]
        packets[f'packet{k}'] = data_object(f'packet{k}', layers.vif_pack(layers.gs_scramble(half)), 6, '.packets,"a"')
    unpack = link('unpack', 'unpack/unpack.ld', program(UNPACK, packets))
    keys = data_object('des_round_keys', round_keys, 6, '.rodata')
    decrypt = link('decrypt', 'unpack/decrypt.ld', program(DECRYPT, {'des_round_keys': keys}))
    decrypt = pad('decrypt', decrypt, UNPACK_AT)
    return layers.chloe_cipher(decrypt + des.crypt(unpack))


def des_tables(obj):
    """The expansion, the permutation and the S-boxes in the object of libdes.s."""
    rodata = irx.sections_of(obj)['.rodata']
    return struct.unpack_from('<32Q', rodata), struct.unpack_from('<32I', rodata, 0x100), rodata[0x180:0x380]
