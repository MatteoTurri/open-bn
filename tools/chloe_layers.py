"""The layers around the programs of stage 2 of the Chloe library, in both directions (docs/dnas.md, "Chloe").

Imported by tools/chloe_stage2.py. The encoders make the bytes of the original from ours. The decoders are for the two
pieces of the original that no compiler made and the repository cannot hold: the key schedule of the DES and the
filler of the module that mbrstart.c starts.
"""
import struct

MASK32 = 0xffffffff


# The cipher of ChloeMaple, over a whole stage: the key adds each encrypted byte rotated left by 3.

CHLOE_KEY = 35


def chloe_cipher(data, decrypt=False):
    key, out = CHLOE_KEY, bytearray()
    for c in data:
        out.append(c ^ key)
        e = c if decrypt else c ^ key
        key = (key + ((e << 3 & 0xf8) | e >> 5)) & 0xff
    return bytes(out)


# DES on 8-byte blocks, each on its own. The tables are those of src/chloe/stage2/unpack/libdes.s, as des_block has
# them: for each bit of the half block the bits of the expansion, for each output bit of the S-boxes the permuted
# one, and the S-boxes. The original encrypted with the round keys in the other order.

def bit_table(entries):
    """For each byte of a value and each of its 256 values, the entries of the bits set or'ed together."""
    out = []
    for at in range(0, len(entries), 8):
        row = [0] * 256
        for v in range(1, 256):
            low = v & -v
            row[v] = row[v ^ low] | entries[at + low.bit_length() - 1]
        out.append(row)
    return out


class Des:
    def __init__(self, expand, perm, sbox, round_keys):
        self.expand, self.perm = bit_table(expand), bit_table(perm)
        self.sbox, self.round_keys = sbox, round_keys
        # the initial permutation: input bit (0 the lowest) for each output bit, from the highest
        order = [64 - first + 8 * col for first in (58, 60, 62, 64, 57, 59, 61, 63) for col in range(8)]
        ip, fp = [0] * 64, [0] * 64
        for k, bit in enumerate(order):
            ip[bit], fp[63 - k] = 1 << (63 - k), 1 << bit
        self.ip, self.fp = bit_table(ip), bit_table(fp)

    def block(self, x, keys):
        ip, fp, expand, perm, sbox = self.ip, self.fp, self.expand, self.perm, self.sbox
        x = sum(ip[i][x >> 8 * i & 0xff] for i in range(8))
        left, right = x >> 32, x & MASK32
        for key in keys:
            t = expand[0][right & 0xff] | expand[1][right >> 8 & 0xff] | expand[2][right >> 16 & 0xff]
            t = ((t | expand[3][right >> 24]) ^ key) >> 16
            s = sum(sbox[k * 64 + (t >> 6 * k & 0x3f)] << 4 * k for k in range(8))
            left, right = right, left ^ sum(perm[i][s >> 8 * i & 0xff] for i in range(4))
        x = right << 32 | left
        return sum(fp[i][x >> 8 * i & 0xff] for i in range(8))

    def crypt(self, data, decrypt=False):
        keys = self.round_keys if decrypt else self.round_keys[::-1]
        done, out = {}, []
        for (x,) in struct.iter_unpack('<Q', data):
            if x not in done:
                done[x] = self.block(x, keys)
            out.append(done[x])
        return struct.pack(f'<{len(out)}Q', *out)


# The scrambling with the GS: unpack.c writes 16 KB as an image of 64x64 32-bit pixels and reads them back as one of
# 128x128 8-bit pixels. In the memory of the GS a page of 8 KB has 32 blocks, a block 4 columns of 64 bytes.

GS_HALF = 16384
# the place of a block in its page, by row and column of blocks (the same for the two formats)
GS_BLOCKS = [0, 1, 4, 5, 16, 17, 20, 21, 2, 3, 6, 7, 18, 19, 22, 23,
             8, 9, 12, 13, 24, 25, 28, 29, 10, 11, 14, 15, 26, 27, 30, 31]
# the place of a pixel in its column: two rows of 8 words, and four rows of 16 bytes
GS_COLUMN32 = [0, 1, 4, 5, 8, 9, 12, 13, 2, 3, 6, 7, 10, 11, 14, 15]
GS_COLUMN8 = [0, 4, 16, 20, 32, 36, 48, 52, 2, 6, 18, 22, 34, 38, 50, 54,
              8, 12, 24, 28, 40, 44, 56, 60, 10, 14, 26, 30, 42, 46, 58, 62,
              33, 37, 49, 53, 1, 5, 17, 21, 35, 39, 51, 55, 3, 7, 19, 23,
              41, 45, 57, 61, 9, 13, 25, 29, 43, 47, 59, 63, 11, 15, 27, 31]


def gs_order():
    """For each byte of the image as it is read, its place in the image as it is written."""
    written = {}
    for y in range(64):
        for x in range(64):
            at = y // 32 * 8192 + GS_BLOCKS[y % 32 // 8 * 8 + x // 8] * 256 + y % 8 // 2 * 64
            at += GS_COLUMN32[y % 2 * 8 + x % 8] * 4
            for k in range(4):
                written[at + k] = (y * 64 + x) * 4 + k
    order = []
    for y in range(128):
        for x in range(128):
            column = y % 16 // 4
            at = y // 64 * 8192 + GS_BLOCKS[y % 64 // 16 * 8 + x // 16] * 256 + column * 64
            # the two halves of a row change places in the odd columns
            order.append(written[at + GS_COLUMN8[y % 4 * 16 + (x % 16 ^ (4 if column % 2 else 0))]])
    return order


GS_ORDER = gs_order()


def gs_unscramble(half):
    return bytes(half[at] for at in GS_ORDER)


def gs_scramble(half):
    out = bytearray(GS_HALF)
    for byte, at in zip(half, GS_ORDER):
        out[at] = byte
    return bytes(out)


# The VIF1 packets with the two halves: UNPACKs of V4-32 of 16 to 28 quadwords, some of them with a row register to add
# (STMOD 1) or as differences from the quadword before (STMOD 2). What they do and the numbers in them, those without
# effect too (STMASK, STCYCL), come from rand() with the seed a program starts with.

STCYCL, STMOD, STMASK, STROW, UNPACK = 0x01, 0x05, 0x20, 0x30, 0x6c
MODE_PLAIN, MODE_OFFSET, MODE_DIFFERENCE = 0, 1, 2


def glibc_rand():
    """The numbers of rand() in glibc without srand(), or after srand(1)."""
    state = [1]
    for _ in range(30):
        state.append(16807 * state[-1] % 0x7fffffff)
    state += state[:3]
    for i in range(34, 344):
        state.append((state[i - 31] + state[i - 3]) & MASK32)
    while True:
        state = state[-31:]
        state.append((state[0] + state[28]) & MASK32)
        yield state[-1] >> 1


def vif_pack(data):
    """The VIF1 packet that unpacks data at address 0 of the data memory of VU1."""
    draws = glibc_rand()
    rand = lambda: next(draws)                                                     # noqa: E731
    quads = list(struct.iter_unpack('<4I', data))
    out, row, mode, at, num = [], (0, 0, 0, 0), None, 0, 20

    def command(cmd, num, imm):
        out.append(cmd << 24 | num << 16 | imm)

    while at < len(quads):
        cycle_max, num = num - 1, min(num, len(quads) - at)
        r = rand() & 0x7f
        new_mode = MODE_PLAIN if r < 16 else MODE_OFFSET if r < 48 else MODE_DIFFERENCE
        if new_mode != mode:
            mode = new_mode
            command(STMOD, 0, mode)
        if mode != MODE_PLAIN and (rand() & 0x1000 or at == 0):
            row = (rand() ^ 0xdcbb, rand() + 0x1403 & MASK32, rand() + 0x40e & MASK32, rand() - 0x122 & MASK32)
            command(STROW, 0, 0)
            out += row
        if rand() & 1:
            command(STMASK, 0, 0)
            out.append(rand() & 0x55555555)
        if rand() & 1:
            cycle = min(rand() % cycle_max + 1, num)
            command(STCYCL, 0, cycle << 8 | cycle)
        command(UNPACK, num, at)
        for quad in quads[at:at + num]:
            if mode == MODE_PLAIN:
                out += quad
                continue
            out += [x - y & MASK32 for x, y in zip(quad, row)]
            if mode == MODE_DIFFERENCE:
                row = quad
        at += num
        num = (rand() & 12) + 16
    out += [0] * (-len(out) % 4)                        # NOPs, up to a quadword
    return struct.pack(f'<{len(out)}I', *out)


def vif_unpack(packet):
    """The data of a packet of vif_pack(), which may have zeros after it."""
    words = struct.unpack(f'<{len(packet) // 4}I', packet)
    out, row, mode, p = [], (0, 0, 0, 0), MODE_PLAIN, 0
    while p < len(words) and words[p]:
        cmd, num, imm = words[p] >> 24, words[p] >> 16 & 0xff, words[p] & 0xffff
        p += 1
        if cmd == STMOD:
            mode = imm
        elif cmd == STROW:
            row = words[p:p + 4]
            p += 4
        elif cmd == STMASK:
            p += 1
        elif cmd == UNPACK:
            for _ in range(num):
                quad = words[p:p + 4]
                p += 4
                if mode != MODE_PLAIN:
                    quad = [x + y & MASK32 for x, y in zip(quad, row)]
                    if mode == MODE_DIFFERENCE:
                        row = quad
                out += quad
        elif cmd != STCYCL:
            raise ValueError(f'unknown VIF command 0x{cmd:02x}')
    return struct.pack(f'<{len(out)}I', *out)


# The compression of the program that the loader starts; the format is in src/chloe/stage2/romboot/loader.s.

MIN_COPY = 4            # the shortest copy
MIN_RUN = 3             # the shortest run, of 0x00 or 0xff MIN_RUN_BIT
MIN_RUN_BIT = 2
MAX_LITERALS = 8        # more in a row make a string


class LzWriter:
    """The three streams, mixed in the order in which the loader reads them."""

    def __init__(self):
        self.out = bytearray(2)
        self.bits_at, self.bits = 0, 0
        self.nibbles_at, self.nibbles = 1, 0

    def bit(self, *values):
        for v in values:
            self.out[self.bits_at] |= v << self.bits
            self.bits += 1
            if self.bits == 8:
                self.bits_at, self.bits = len(self.out), 0
                self.out.append(0)

    def number(self, v):
        if v < 0x10:
            self.bit(0)
            if self.nibbles == 2:
                self.nibbles_at, self.nibbles = len(self.out), 0
                self.out.append(0)
            self.out[self.nibbles_at] |= v << 4 * self.nibbles
            self.nibbles += 1
        elif v < 0x100:
            self.bit(1, 0)
            self.out.append(v)
        else:
            self.bit(1, 1)
            self.out += struct.pack('<H', v)

    def literals(self, data):
        if len(data) > MAX_LITERALS:
            self.bit(0, 1, 0, 1)
            self.number(len(data))
            self.out += data
            return
        for c in data:
            self.bit(1)
            self.out.append(c)

    def run(self, c, length):
        if c in (0x00, 0xff):
            self.bit(0, 0, c & 1)
        else:
            self.bit(0, 1, 0, 0)
            self.out.append(c)
        self.number(length)

    def copy(self, distance, length):
        self.bit(0, 1, 1, 0)
        self.number(distance)
        self.number(length)

    def end(self):
        self.bit(0, 1, 1, 1)
        while self.bits:
            self.bit(1)
        return bytes(self.out)


def compress(data):
    out, places, noted = LzWriter(), {}, 0
    p = start = 0                                       # start: the first literal not written yet
    while p < len(data):
        while noted < p:
            places.setdefault(data[noted:noted + 2], []).append(noted)
            noted += 1
        run = 1
        while data[p + run:p + run + 1] == data[p:p + 1]:
            run += 1
        # the longest match, the nearest of them
        length = distance = 0
        for q in reversed(places.get(data[p:p + 2], ())):
            if length and data[q:q + length + 1] != data[p:p + length + 1]:
                continue
            n = 2
            while p + n < len(data) and data[q + n] == data[p + n]:
                n += 1
            if n > length:
                length, distance = n, p - q
        is_run = run >= (MIN_RUN_BIT if data[p] in (0x00, 0xff) else MIN_RUN) and run >= length
        if not is_run and length < MIN_COPY:
            p += 1
            continue
        out.literals(data[start:p])
        if is_run:
            out.run(data[p], run)
            p += run
        else:
            out.copy(distance, length)
            p += length
        start = p
    out.literals(data[start:])
    return out.end()


def decompress(data):
    out, p = bytearray(), 2
    bits, count, nibbles = data[0], 0, data[1]

    def byte():
        nonlocal p
        p += 1
        return data[p - 1]

    def bit():
        nonlocal bits, count
        v = bits & 1
        count = (count + 1) % 8
        bits = bits >> 1 if count else byte()
        return v

    def number():
        nonlocal nibbles
        if bit():
            return byte() | byte() << 8 if bit() else byte()
        if not nibbles:
            nibbles = byte()
        v = nibbles & 0xf
        nibbles >>= 4
        return v

    while True:
        if bit():
            out.append(byte())
        elif not bit():
            c = 0xff * bit()
            out += bytes([c]) * number()
        elif not bit():
            if bit():
                for _ in range(number()):
                    out.append(byte())
            else:
                c = byte()
                out += bytes([c]) * number()
        elif bit():
            return bytes(out)
        else:
            distance = number()
            for _ in range(number()):
                out.append(out[-distance])


# The image of the module that src/chloe/stage2/mbrserv/mbrstart.c decrypts and starts: filler, then the module with the
# size of its file in the place of the ELF magic, padded to 16 bytes. The key rolls on with what it encrypts, so the
# filler, which nothing reads, makes the words after it differ.

MODULE_KEY = 0xcb807420
MODULE_FILLER = 64
COPIED = 16 * 8 + MODULE_FILLER          # what the build takes from the original: the round keys and the filler


def module_cipher(data):
    """Encrypts or decrypts: the key takes in both words, so it is the same."""
    def rol(x, n):
        return (x << n | x >> (32 - n)) & MASK32

    key, out = MODULE_KEY, []
    for (word,) in struct.iter_unpack('<I', data):
        key = rol(key, 5)
        other = word ^ ~key & MASK32
        out.append(other)
        key = rol(key, 7) + word + other & MASK32
    return struct.pack(f'<{len(out)}I', *out)


def module_image(module, filler):
    image = filler + struct.pack('<I', len(module)) + module[4:]
    return module_cipher(image + bytes(-len(image) % 16))


# The images with the files RESET, ROMDIR, EXTINFO and EELOAD that kpatch copies into the kernel, in the format of the
# ROM. RESET is empty: a ROM has its reset code there. ROMDIR is the directory, an entry for each file and an empty one
# to end; the files follow in its order, each on a 16-byte boundary. EXTINFO has the records of each file: value, size
# of the data, type, then the data.

ROMDIR_ENTRY = struct.Struct('<10sHI')          # name, size of its records in EXTINFO, size
EXT_DATE, EXT_VERSION, EXT_COMMENT = 1, 2, 3
EELOAD_DATE = 0x20020109                        # packed BCD
EELOAD_VERSION = 0x0104
EELOAD_COMMENT = '20020109-{time},eeload.conf,eeload.rom,kuma@kuma-linux/ee/src/kernel/patch0{rom}/kpatch'
EELOAD_TIME = {100: '143724', 101: '143734'}


def romdir_image(eeload, rom):
    """The image with the EELOAD for ROM 1.00 or 1.01 (100, 101)."""
    def record(kind, value=0, data=b''):
        data += bytes(-len(data) % 4)
        return struct.pack('<HBB', value, len(data), kind) + data

    date = record(EXT_DATE, data=struct.pack('<I', EELOAD_DATE))
    comment = EELOAD_COMMENT.format(time=EELOAD_TIME[rom], rom=rom).encode() + b'\0'
    records = {'RESET': date, 'ROMDIR': record(EXT_COMMENT, data=comment), 'EXTINFO': b'',
               'EELOAD': date + record(EXT_VERSION, EELOAD_VERSION)}
    extinfo = b''.join(records.values())
    sizes = {'RESET': 0, 'ROMDIR': ROMDIR_ENTRY.size * (len(records) + 1), 'EXTINFO': len(extinfo),
             'EELOAD': len(eeload)}
    romdir = b''.join(ROMDIR_ENTRY.pack(name.encode(), len(records[name]), sizes[name]) for name in records)
    image = romdir + bytes(ROMDIR_ENTRY.size) + extinfo
    return image + bytes(-len(image) % 16) + eeload
