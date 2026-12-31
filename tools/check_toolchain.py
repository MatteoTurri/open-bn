#!/usr/bin/env python3
"""Guard for the toolchain patches: gcc and ld carry only the allowed ones.

A mismatch is always source or flags, never the compiler, with two
exceptions: the MIPS `exception_receiver` pattern, which the Sony SRPM lacks,
and the upstream fix that initializes `nonnull` in cp/rtti.c build_x_typeid.
The linker has one, inferred from the binaries of PSBBN: ld reserves a stub for
every undefined weak function.
Rationale and requirements: docs/compiler.md.

This makes the rule executable: the allowed patches are pinned by list and by
hash, so adding a patch, or changing an existing one, fails the check.
A new patch would need the same full justification as these, not just a new
entry here.

It also checks that the Dockerfiles apply the patches and that gcc's builds
cc1/cc1plus with -msse2 -mfpmath=sse, and pins by sha256 the binaries the gate
and the link were verified with (docker/toolchain/, gitignored, built by
`make sony-gcc`, `make sony-gcc-kit` and `make sony-binutils`): a rebuild that
does not produce the same compiler and assembler/linker fails here instead of in
the gate.
docker/toolchain/sony-kit/ is the same gcc without the exception_receiver patch,
for the targets that name it in config/programs.txt.

The same for the Small 2.1.0 compiler of the scripts (docker/small/README.md,
`make small`): one patch, a fix of a write past a buffer, pinned with the
binaries: `sc`, `sc4` (the same with AMX version 4) and `sc18` (Small 1.8.4
with the same patch), the last two for the scripts of the network channels.
The compilers of the PS2 SDK (docker/toolchain/sdk/, `make sdk-gcc`) are
Sony's binaries, unpatched: pinned too.

Usage: python3 tools/check_toolchain.py
"""
import hashlib
import os
import re
import sys

import target

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

# our allowed patches, by the Dockerfile that applies them: path -> sha256.
PATCHES = {
    'docker/Dockerfile.sonygcc': {
        'docker/patches/mips-exception-receiver.patch':
            '260c795988eb6e4065330d2fb54815d5ffa8534b610a234d9ae9c64f65fbc74f',
        'docker/patches/cp-rtti-nonnull.patch':
            '178298da8cf1e9ddba38523cd3c393cf5adfc83f26341a7207b90ac10aaf4ebe',
    },
    'docker/Dockerfile.sonybinutils': {
        'docker/patches/ld-undefweak-func-stub.patch':
            'ca29913ec4e33bea9df2448d059e832f9f9fa9057a86cadbf4d9b65a1a310dfb',
    },
    'docker/Dockerfile.small': {
        'docker/small/small-2.1.0-operatoradjust.patch':
            'a4c4e67eb053e9ed91e0001371e74003639515631bda573f4909164559029577',
    },
}
# the toolchain binaries the gate and the link (SHA1 identical to the original)
# were verified with: path -> sha256. cc1/cc1plus built with -msse2 -mfpmath=sse.
BINARIES = {
    'docker/toolchain/sony/cc1':
        'a7652187363dacae3fb4f62167237fc9ab12b92ebee3f5d893bd12a3c40e6c26',
    'docker/toolchain/sony/cc1plus':
        '2c2c77fb7adce0f1d3f8cb52d93964e06d207be84d3bcf6b4945e91e139deb47',
    'docker/toolchain/sony/cpp':
        '976864341074cd443f84f0b8d74b37e6860feef4a73b1f430d18cac6b2a0b8a5',
    'docker/toolchain/sony/gcc':
        '69175f2b11e9eff897eb3a32589d7069081573d8c008a3fe2f234852599c3172',
    'docker/toolchain/sony/g++':
        '9a85e2d1824ddffee48ebb6da9a55dd7c609aa24eb6907b6b1a8cfb78e1bf014',
    'docker/toolchain/sony-kit/cc1':
        'db14859075deb4ad683689b0f02040af6544f2890e1c89759b1f9a0f42069fa8',
    'docker/toolchain/sony-kit/cc1plus':
        '53d2d8f0d9f20cac2a25d417cd548718fbc4810c591a326a83c1f496637588e3',
    'docker/toolchain/sony-kit/cpp':
        '976864341074cd443f84f0b8d74b37e6860feef4a73b1f430d18cac6b2a0b8a5',
    'docker/toolchain/sony-kit/gcc':
        '69175f2b11e9eff897eb3a32589d7069081573d8c008a3fe2f234852599c3172',
    'docker/toolchain/sony-kit/g++':
        '9a85e2d1824ddffee48ebb6da9a55dd7c609aa24eb6907b6b1a8cfb78e1bf014',
    'docker/toolchain/sonybinutils/mipsEEel-linux-as':
        '03c7cfa969b35e11680a880de6c31eb3ff9cb738d95000ed5875e6532f247bb3',
    'docker/toolchain/sonybinutils/mipsEEel-linux-ld':
        '62a43237fe51eeb1d48d25b95076454bd57b460c7adb7f9b18c6667b6dcfd320',
    'docker/toolchain/sonybinutils/dvp-as':
        'a63f4fcdfc19365a3839dcd527bbc3e0fbd54eb51fd82575768a0588f80f2266',
    'docker/toolchain/sonybinutils/dvp-ld':
        'ebae00fd71e23c23635546c80343bde9af34afe6c2de591e1356ed61ad5601de',
    'docker/toolchain/small/sc':
        '2f1a4b0d47b905c6590f8b84b2f90deca1076dd9077145502ca0d4b6c686e7a4',
    'docker/toolchain/small/sc4':
        'ffd98508359d0d724734e2da25c5a1525816af76a331bb5855d9ba1ee8777b22',
    'docker/toolchain/small/sc18':
        'c41980b0b1da8fba5b9346f70290ef28df55f4d76a46fe79f4759de756f45a69',
}
# the compilers of the PS2 SDK that build stage 2 of Chloe, as tools/fetch_sdk_gcc.py downloads them
BINARIES.update({
    'docker/toolchain/sdk/ee-2.96-001003/bin/ee-gcc':
        'b8c284d16c9c0a0e8788e9522c46881e224ad01fa1c732aed43f821cc32f168b',
    'docker/toolchain/sdk/ee-2.96-001003/ee/bin/as':
        'b8cfdb6ecb6931642914020f92a62e653378f57230eed4895f69afa050d47b5e',
    'docker/toolchain/sdk/ee-2.96-001003/lib/gcc-lib/ee/2.96-ee-001003-1/cc1':
        '8d3c3452c64c06d592c6f988e8575da153c346c1a4e889a063cb9c96db55c6c8',
    'docker/toolchain/sdk/ee-2.96-001003/lib/gcc-lib/ee/2.96-ee-001003-1/cpp0':
        'ceca222329e6ebf32401898d9ed003bcbb060a6f531ab5678fc119bfa3d2ae68',
    'docker/toolchain/sdk/ee-2.9-990721/bin/ee-gcc':
        'b0ab3ba80dfb799248a4eaa0f582ed113e826978a63fddc7648fb678ac7f59fc',
    'docker/toolchain/sdk/ee-2.9-990721/lib/gcc-lib/ee/2.9-ee-990721/cc1':
        'eb286f7b3d4e4baf214555e191d3a1d912e1005c6e84d3f3f8cdddb6907636c4',
    'docker/toolchain/sdk/ee-2.9-990721/lib/gcc-lib/ee/2.9-ee-990721/cpp':
        '6d7fd611a9d5eb1104559f7b5372b2f79b714a729bb8db3b0f433899ec6760de',
    'docker/toolchain/sdk/ee-2.9-991111/bin/ee-gcc':
        '89f4b3d0c81271d627cc6ec402c9ffe265e853c1fec5857c744f0f204cd16995',
    'docker/toolchain/sdk/ee-2.9-991111/ee/bin/as':
        '82e98546816d6d97ede5cda29deff86bb0c93b9fa456dd6a50520475bee39ff3',
    'docker/toolchain/sdk/ee-2.9-991111/lib/gcc-lib/ee/2.9-ee-991111/cc1':
        '548c962776e6d01ea0e83a08dc8ea99b87eb7b77bcfd2350d5bce7dc9395398d',
    'docker/toolchain/sdk/ee-2.9-991111/lib/gcc-lib/ee/2.9-ee-991111/cpp':
        '260a2ae5d55d223539be9f4a09a9890a1bc12bcdccf50e015d95e581089df499',
    # a script of decomp.me's runs as.bin with the ld.so and the libc of the archive
    'docker/toolchain/sdk/ee-2.9-991111-01/ee/bin/as':
        '8690a5090a0c8f2ccb8e6ebe9d60131ed1f2214ab22962758a90fc4abcbeebbf',
    'docker/toolchain/sdk/ee-2.9-991111-01/lib/ld-2.3.6.so':
        'd5a16aee4a04db7fa27a5c071a0bef62002ee679bf5ecce51e383003cf840fd8',
    'docker/toolchain/sdk/ee-2.9-991111-01/lib/libc-2.3.6.so':
        '7b091aee7173e3a7cbddc6630fa6b0d0106944b5618b0b27c2c058ea9c3d92eb',
    'docker/toolchain/sdk/ee-2.9-991111-01/ee/bin/as.bin':
        'cb909465e826106e8ad11f11bb201476a0b64a5012829cd2a440ca3eaf732a03',
    'docker/toolchain/sdk/iop-2.8.1/bin/iop-gcc':
        'dc6d434b0683035cd5b1f8df6ed0746bfba57b59fd44a04dc8044c83112e8686',
    'docker/toolchain/sdk/iop-2.8.1/lib/gcc-lib/mipsel-scei-elfl/2.8.1/as':
        '1886a69827cd1f6aaef4b2514def6ee8e1c7a0725dd076851d519e8028531243',
    'docker/toolchain/sdk/iop-2.8.1/lib/gcc-lib/mipsel-scei-elfl/2.8.1/cc1':
        '0f64ca93e7139af918539eb2d2220c0f37846c90592fa1af2345fdc983dee595',
    'docker/toolchain/sdk/iop-2.8.1/lib/gcc-lib/mipsel-scei-elfl/2.8.1/cpp':
        'cb83c67b058851afe9ad3b15aa41bdbe7e3ce4445783e8277949d822982bbd22',
})
# compatibility patches for modern hosts; they do not touch codegen
NEUTRAL = {'docker/patches/obstack-2.95.2.h.patch'}


def main():
    bad = 0
    allowed = {rel for patches in PATCHES.values() for rel in patches}
    present = {f'{d}/{f}' for d in ('docker/patches', 'docker/small')
               for f in os.listdir(os.path.join(ROOT, d)) if f.endswith('.patch')}
    for rel in sorted(present - allowed - NEUTRAL):
        bad = 1
        print(f'toolchain  error: patch not allowed: {rel}'
              ' (see docs/compiler.md for the allowed ones)')

    # each patch is the pinned one, and the Dockerfile applies it, or the toolchain lacks it
    for dockerfile, patches in PATCHES.items():
        dk = open(os.path.join(ROOT, dockerfile)).read()
        for rel, want in patches.items():
            if rel not in present:
                bad = 1
                print(f'toolchain  error: allowed patch {rel} is missing')
                continue
            got = hashlib.sha256(open(os.path.join(ROOT, rel), 'rb').read()).hexdigest()
            if got != want:
                bad = 1
                print(f'toolchain  error: {rel} modified: sha256 {got}, expected {want}')
            if not re.search(rf'patch -p1 < \S*/{re.escape(os.path.basename(rel))}', dk):
                bad = 1
                print(f'toolchain  error: {rel} is not applied by {dockerfile}')

    # only `make sony-gcc-kit` leaves exception_receiver out
    if 'ARG EXCEPTION_RECEIVER=1\n' not in open(os.path.join(ROOT, 'docker/Dockerfile.sonygcc')).read():
        bad = 1
        print('toolchain  error: docker/Dockerfile.sonygcc does not apply exception_receiver by default')

    # precision of gcc's internal `double`s: IEEE 53 bit like the original.
    # With the 80-bit x87 of -m32, allocno_compare breaks ties the other way
    # (static_006D8938).
    dockerfile = 'docker/Dockerfile.sonygcc'
    for line in open(os.path.join(ROOT, dockerfile)):
        if line.startswith('RUN make -C') and 'CFLAGS=' in line \
                and '-mfpmath=sse' not in line:
            bad = 1
            print(f'toolchain  error: {dockerfile} builds without'
                  f' -msse2 -mfpmath=sse: {line.strip()}')
    # the compiler a target names in its registry is a pinned one
    for name, entry in {**target.modules(), **target.programs()}.items():
        if f'docker/toolchain/{entry[3]}/cc1' not in BINARIES:
            bad = 1
            print(f'toolchain  error: {name}: unknown compiler {entry[3]!r} (config/programs.txt, config/modules.txt)')
    # the built binaries: the ones the gate and the link were verified with
    for rel, want in BINARIES.items():
        p = os.path.join(ROOT, rel)
        if not os.path.exists(p):
            bad = 1
            print(f'toolchain  error: {rel} missing'
                  ' (make sony-gcc / make sony-gcc-kit / make sony-binutils / make small / make sdk-gcc)')
            continue
        got = hashlib.sha256(open(p, 'rb').read()).hexdigest()
        if got != want:
            bad = 1
            print(f'toolchain  error: {rel} differs from the verified build:'
                  f' sha256 {got}, expected {want}')
    if bad:
        return 1
    print(f'toolchain  ok ({len(allowed)} allowed patches, {len(BINARIES)} binaries pinned)')
    return 0


if __name__ == '__main__':
    sys.exit(main())
