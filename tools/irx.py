"""Links IOP modules (IRX) from relocatable objects, for tools/chloe_stage2.py.

A module is loaded at any address, so it keeps its relocations: they are written again against address 0, without a
symbol, in the order of the objects. The sections follow one another from 0 (.text, .rodata, .data, .bss), and the part
of each object starts and ends on a 16-byte boundary. The .iopmod section tells the loader where the entry point
`start` is, the sizes, and the name and the version of the module; those of Chloe have no ModuleInfo, so no name.
Common symbols and $gp-relative data are not handled: the modules are compiled with -G0 and have none.
"""
import io
import struct

from elftools.elf.elffile import ELFFile

SECTIONS = ('.text', '.rodata', '.data', '.bss')
EHDR_SIZE, PHDR_SIZE, SHDR_SIZE = 0x34, 0x20, 0x28
ET_SCE_IOPRELEXEC, EM_MIPS, EF_MIPS_NOREORDER = 0xff80, 8, 1
PT_LOAD, PT_IOPMOD, SHT_IOPMOD = 1, 0x70000080, 0x70000080
SHT_PROGBITS, SHT_SYMTAB, SHT_STRTAB, SHT_NOBITS, SHT_REL = 1, 2, 3, 8, 9
SHF_WRITE, SHF_ALLOC, SHF_EXECINSTR = 1, 2, 4
PF_R, PF_RWX = 4, 7
R_MIPS_32, R_MIPS_26, R_MIPS_HI16, R_MIPS_LO16 = 2, 4, 5, 6
GP_OFFSET = 0x7ff0                      # $gp is this far past the end of .data
NO_MODULE_INFO = 0xffffffff


def align(n, a=16):
    return (n + a - 1) & -a


def sections_of(path):
    """{name: bytes} of the sections of an object."""
    with open(path, 'rb') as f:
        return {s.name: s.data() for s in ELFFile(f).iter_sections()}


def data_of(module):
    """The .data of a module, given its bytes; there may be others after it."""
    return ELFFile(io.BytesIO(module)).get_section_by_name('.data').data()


class LinkError(Exception):
    pass


class Object:
    def __init__(self, path):
        with open(path, 'rb') as f:
            elf = ELFFile(io.BytesIO(f.read()))
        self.path = path
        self.sections = {i: s for i, s in enumerate(elf.iter_sections()) if s.name in SECTIONS}
        for s in elf.iter_sections():
            if s['sh_flags'] & SHF_ALLOC and s['sh_size'] and s['sh_type'] in ('SHT_PROGBITS', 'SHT_NOBITS') \
                    and s.name not in SECTIONS:
                raise LinkError(f'{path}: section {s.name} cannot go into a module')
        self.symbols = list(elf.get_section_by_name('.symtab').iter_symbols())
        self.relocations = {}
        for name in SECTIONS:
            rel = elf.get_section_by_name('.rel' + name)
            self.relocations[name] = [(r['r_offset'], r['r_info_type'], r['r_info_sym'])
                                      for r in rel.iter_relocations()] if rel else []
        self.base = {}                  # section index: its address in the module


def layout(objects):
    """The contents, the start and the size of each section; sets the base of each object's."""
    image, start, size, address = {}, {}, {}, 0
    for name in SECTIONS:
        start[name], image[name] = address, bytearray()
        for ob in objects:
            for i, s in ob.sections.items():
                if s.name == name:
                    ob.base[i] = address
                    image[name] += s.data() if s['sh_type'] != 'SHT_NOBITS' else bytes(s['sh_size'])
                    image[name] += bytes(align(len(image[name])) - len(image[name]))
                    address = start[name] + len(image[name])
        size[name] = address - start[name]
    return image, start, size


def relocate(objects, image, start, defs):
    """Applies the relocations to the image; returns them, packed, for each section."""
    out = {name: b'' for name in SECTIONS}
    for ob in objects:
        for i, s in ob.sections.items():
            contents, high = image[s.name], []
            for offset, kind, index in ob.relocations[s.name]:
                sym = ob.symbols[index]
                if sym['st_shndx'] == 'SHN_UNDEF':
                    if sym.name not in defs:
                        raise LinkError(f'{ob.path}: undefined symbol {sym.name}')
                    value = defs[sym.name]
                else:
                    value = ob.base[sym['st_shndx']] + sym['st_value']
                at = ob.base[i] - start[s.name] + offset
                word, = struct.unpack_from('<I', contents, at)
                if kind == R_MIPS_32:
                    word = word + value & 0xffffffff
                elif kind == R_MIPS_26:
                    word = word & 0xfc000000 | ((word & 0x3ffffff) * 4 + value) >> 2 & 0x3ffffff
                elif kind == R_MIPS_HI16:
                    high.append((at, value))        # done with the R_MIPS_LO16 that follows
                elif kind == R_MIPS_LO16:
                    low = (word & 0xffff ^ 0x8000) - 0x8000
                    for h, v in high:
                        hi, = struct.unpack_from('<I', contents, h)
                        v += (hi << 16) + low
                        struct.pack_into('<I', contents, h, hi & 0xffff0000 | v + 0x8000 >> 16 & 0xffff)
                    high = []
                    word = word & 0xffff0000 | low + value & 0xffff
                else:
                    raise LinkError(f'{ob.path}: relocation of type {kind}')
                struct.pack_into('<I', contents, at, word)
                out[s.name] += struct.pack('<2I', ob.base[i] + offset, kind)
            if high:
                raise LinkError(f'{ob.path}: R_MIPS_HI16 without R_MIPS_LO16')
    return out


def link(paths):
    """The bytes of the module."""
    objects = [Object(path) for path in paths]
    image, start, size = layout(objects)
    defs = {sym.name: ob.base[sym['st_shndx']] + sym['st_value'] for ob in objects for sym in ob.symbols
            if sym['st_info']['bind'] == 'STB_GLOBAL' and sym['st_shndx'] in ob.base}
    relocations = relocate(objects, image, start, defs)

    loaded = [name for name in SECTIONS[:-1] if name != '.rodata' or size[name]]
    data_end = start['.data'] + size['.data']
    iopmod = struct.pack('<6IH', NO_MODULE_INFO, defs['start'], data_end + GP_OFFSET, size['.text'],
                         data_end - size['.text'], size['.bss'], 0) + b'\0'
    headers = ['', '.iopmod']
    for name in loaded:
        headers += [name] + ['.rel' + name] * bool(relocations[name])
    headers += ['.bss', '.shstrtab', '.symtab', '.strtab']
    names = b'\0'.join(name.encode() for name in headers) + b'\0'

    f = bytearray(EHDR_SIZE + 2 * PHDR_SIZE)
    iopmod_at = len(f)
    f += iopmod
    base = align(len(f))
    offset = {}
    for name in loaded:
        offset[name] = base + start[name]
        f += bytes(offset[name] - len(f)) + image[name]
    offset['.bss'] = offset['.shstrtab'] = len(f)
    f += names
    headers_at = align(len(f), 4)
    f += bytes(headers_at + SHDR_SIZE * len(headers) - len(f))
    for name in loaded:
        offset['.rel' + name] = len(f)
        f += relocations[name]
    # no symbols but the null one
    offset['.symtab'] = len(f)
    f += bytes(16)
    offset['.strtab'] = len(f)
    f += b'\0'

    # type, flags, address, offset, size, link, info, alignment, entry size
    index = headers.index
    rows = {
        '.iopmod': (SHT_IOPMOD, 0, 0, iopmod_at, len(iopmod), 0, 0, 4, 0),
        '.bss': (SHT_NOBITS, SHF_ALLOC | SHF_WRITE, start['.bss'], offset['.bss'], size['.bss'], 0, 0, 16, 0),
        '.shstrtab': (SHT_STRTAB, 0, 0, offset['.shstrtab'], len(names), 0, 0, 1, 0),
        '.symtab': (SHT_SYMTAB, 0, 0, offset['.symtab'], 16, index('.strtab'), 1, 4, 16),
        '.strtab': (SHT_STRTAB, 0, 0, offset['.strtab'], 1, 0, 0, 1, 0),
    }
    flags = {'.text': SHF_ALLOC | SHF_EXECINSTR, '.rodata': SHF_ALLOC, '.data': SHF_ALLOC | SHF_WRITE}
    for name in loaded:
        rows[name] = (SHT_PROGBITS, flags[name], start[name], offset[name], size[name], 0, 0, 16, 0)
        rows['.rel' + name] = (SHT_REL, 0, 0, offset['.rel' + name], len(relocations[name]), index('.symtab'),
                               index(name), 4, 8)
    for i, name in enumerate(headers[1:], 1):
        struct.pack_into('<10I', f, headers_at + SHDR_SIZE * i, names.index(b'\0' + name.encode() + b'\0') + 1,
                         *rows[name])
    struct.pack_into('<16s2H5I6H', f, 0, b'\x7fELF\x01\x01\x01', ET_SCE_IOPRELEXEC, EM_MIPS, 1, defs['start'],
                     EHDR_SIZE, headers_at, EF_MIPS_NOREORDER, EHDR_SIZE, PHDR_SIZE, 2, SHDR_SIZE, len(headers),
                     index('.shstrtab'))
    struct.pack_into('<8I', f, EHDR_SIZE, PT_IOPMOD, iopmod_at, 0, 0, align(len(iopmod), 4), 0, PF_R, 4)
    struct.pack_into('<8I', f, EHDR_SIZE + PHDR_SIZE, PT_LOAD, base, 0, 0, data_end, start['.bss'] + size['.bss'],
                     PF_RWX, 16)
    return bytes(f)
