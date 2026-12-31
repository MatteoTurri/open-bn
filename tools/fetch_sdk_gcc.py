#!/usr/bin/env python3
"""Fetch the compilers of the PS2 SDK that built stage 2 of the Chloe library into docker/toolchain/sdk/.

Usage: python3 tools/fetch_sdk_gcc.py   (repository root; `make sdk-gcc`)

Stage 2 (docs/dnas.md, "Chloe") is not a Linux program: its EE and IOP code comes from Sony's SDK tool chains,
not from the gcc of the PS2 Linux Kit that built bn. They are i386 Linux binaries and run in open-bn-env.
The archives are those of the "compilers" release of github.com/decompme/compilers, the cc1 and cpp0 of June 2001 of
the tool chain disc DTL-S2324 on archive.org: decomp.me has the 2.96 of January 2002, whose code differs. Every download
is checked against its sha256; tools/check_toolchain.py pins the binaries the build runs.
"""
import hashlib
import io
import os
import shutil
import sys
import tarfile
import urllib.request

from check_toolchain import BINARIES

DEST = 'docker/toolchain/sdk'
DECOMPME = 'https://github.com/decompme/compilers/releases/download/compilers/'
DTL_S2324 = ('https://archive.org/download/ps2_sdks/SCE%20Tool-Libs%202.4.2%20-%20DTL-S2324_broken.zip/'
             'SCE%20Tool-Libs%202.4.2%20-%20DTL-S2324%2Ftool_chain%2Ftool_chain-2.96-ee-001003-1%2F'
             'sce%2Fee%2Fgcc%2Flib%2Fgcc-lib%2Fee%2F2.96-ee-001003%2F')
# directory of docker/toolchain/sdk -> archive, sha256
ARCHIVES = {
    'ee-2.96-001003': ('ee-gcc2.96.tar.xz', '0590d2ca9da8f5903889d66761220d14b47a8d14ba987ca53db84a1650a1fd0a'),
    'ee-2.9-990721': ('ee-gcc2.9-990721.tar.xz', 'ad2ea68afff2be25d21a1d51a75e8a0eea8f259018e6580622355cd01b95676b'),
    'ee-2.9-991111': ('ee-gcc2.9-991111.tar.xz', '99cb5db603cd985b50fc6851157020ad69489f2227309ccf825bd43ac7bc19dd'),
    'ee-2.9-991111-01': ('ee-gcc2.9-991111-01-dtls13010.tar.gz',
                         '3ab52a7ea962100f2a7df3e04d3e7a758aad669eb365251682e769b755d9d586'),
    'iop-2.8.1': ('iop-gcc2.8.1.tar.gz', '1f602e146f5be218cb3c84cda615432035bcf4a4f1a5f249164163a456ac929a'),
}
# files that replace those of an archive: path, url, sha256
JUNE = 'ee-2.96-001003/lib/gcc-lib/ee/2.96-ee-001003-1/'
FILES = [
    (JUNE + 'cc1', DTL_S2324 + 'cc1', '8d3c3452c64c06d592c6f988e8575da153c346c1a4e889a063cb9c96db55c6c8'),
    (JUNE + 'cpp0', DTL_S2324 + 'cpp0', 'ceca222329e6ebf32401898d9ed003bcbb060a6f531ab5678fc119bfa3d2ae68'),
]


def fetch(url, digest):
    print(f'sdk-gcc    fetching {url.rsplit("%2F", 1)[-1].rsplit("/", 1)[-1]}', flush=True)
    with urllib.request.urlopen(url, timeout=120) as r:
        data = r.read()
    if hashlib.sha256(data).hexdigest() != digest:
        sys.exit(f'sdk-gcc    error: {url}: sha256 mismatch')
    return data


def complete(dest):
    """Whether the binaries that tools/check_toolchain.py pins in this directory are there."""
    for path, digest in BINARIES.items():
        if path.startswith(dest + '/'):
            if not os.path.exists(path):
                return False
            with open(path, 'rb') as f:
                if hashlib.sha256(f.read()).hexdigest() != digest:
                    return False
    return True


def main():
    done = 0
    for name, (archive, digest) in ARCHIVES.items():
        dest = os.path.join(DEST, name)
        if complete(dest):
            continue
        tmp = dest + '.tmp'
        shutil.rmtree(tmp, ignore_errors=True)
        with tarfile.open(fileobj=io.BytesIO(fetch(DECOMPME + archive, digest))) as tar:
            # an older Python has no filters; the sha256 already says what is in the archive
            tar.extractall(tmp, **({'filter': 'data'} if hasattr(tarfile, 'data_filter') else {}))
        for path, url, digest in FILES:
            if path.startswith(name + '/'):
                target = os.path.join(tmp, path[len(name) + 1:])
                data = fetch(url, digest)
                with open(target + '.new', 'wb') as f:
                    f.write(data)
                os.chmod(target + '.new', 0o755)
                os.replace(target + '.new', target)
        shutil.rmtree(dest, ignore_errors=True)
        os.rename(tmp, dest)
        done += 1
    print(f'sdk-gcc    {len(ARCHIVES)} compilers in {DEST}/ ({done} new)')


if __name__ == '__main__':
    main()
