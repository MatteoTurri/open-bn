#!/usr/bin/env python3
"""Extract the original modules and programs (config/modules.txt, config/programs.txt) into orig/.

Modules go to orig/modules/<name>.so, programs (the executables of PSBBN other than bn) to
orig/programs/<name>.

The modules come from the same archive the link already uses, the PSBBN Definitive Patch
v4.1.0 (archive.org, item psbbn-definitive-patch-v4.1, 143 MB, cached in build/relink/dl/ by
tools/relink/fetch.py), or, for a member written `<archive>:<member>` in config/modules.txt,
from another file of the same item (fetch.DP_ARCHIVES: the Japanese language pack carries
player.so). Every file is checked against the sha1 of its registry; a file
already in place with the right sha1 is left alone. Like orig/bn-jpn.elf, the modules are
third-party binaries: orig/ is gitignored and they never enter the repository.

    python3 tools/fetch_modules.py            every module and program
    python3 tools/fetch_modules.py top pfsd   only the named ones (`make modules`)
"""
import hashlib
import os
import sys
import tarfile

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.join(HERE, 'relink'))
import target  # noqa: E402
import fetch   # noqa: E402  (tools/relink/fetch.py: the archive and its sha1)


def sha1(path):
    return hashlib.sha1(open(path, 'rb').read()).hexdigest()


def main():
    os.chdir(target.ROOT)
    mods = {**target.modules(), **target.programs()}
    want = sys.argv[1:] or sorted(mods)
    unknown = [n for n in want if n not in mods]
    if unknown:
        sys.exit(f'error: not in {target.REGISTRY} or {target.PROGRAMS}: {" ".join(unknown)}')
    todo = [n for n in want
            if not (os.path.exists(target.get(n).elf) and sha1(target.get(n).elf) == mods[n][1])]
    by_archive = {}
    for n in todo:
        archive, member = mods[n][0].split(':', 1) if ':' in mods[n][0] else (None, mods[n][0])
        by_archive.setdefault(archive, []).append((n, member))
    for n in todo:
        os.makedirs(os.path.dirname(target.get(n).elf), exist_ok=True)
    for archive, items in sorted(by_archive.items(), key=lambda a: a[0] or ''):
        if archive is None:
            fetch.download_dp_tar()
            path = fetch.DP_TAR
        else:
            path = fetch.download_dp_archive(archive)
        with tarfile.open(path, 'r:gz') as t:
            for n, member in items:
                ti = t.getmember(member)
                if not ti.isfile():
                    sys.exit(f'error: {member} in {path} is not a regular file')
                dst = target.get(n).elf
                with t.extractfile(ti) as src, open(dst + '.part', 'wb') as out:
                    out.write(src.read())
                if sha1(dst + '.part') != mods[n][1]:
                    os.remove(dst + '.part')
                    sys.exit(f'error: unexpected sha1 of {member}')
                os.replace(dst + '.part', dst)
    print(f'modules: {len(want)} in orig/modules/ and orig/programs/ ({len(todo)} extracted, '
          f'{len(want) - len(todo)} already present)')


if __name__ == '__main__':
    main()
