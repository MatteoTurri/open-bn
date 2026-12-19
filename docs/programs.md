# The programs of PSBBN

Besides `bn` and its modules, PSBBN runs executables of its own from `/opt0/bn/`, dynamically linked PS2 Linux
programs built with the same toolchain. Each one is a target as a module is: `config/programs.txt` registers
it and its files sit under `programs/<name>` in each root (`tools/target.py`). The commands are those of a
module with `BN_TARGET=<name>` ([`modules.md`](modules.md)). `tools/relink/link_program.sh` links the objects
with the kit's crt files and `libgcc.a`, strips the result and copies `.compact_rel` as for `bn`
([`original-bytes.md`](original-bytes.md)); `config/programs/<name>/link.txt` lists the shared libraries
(`lib <file> after <unit>` places one right after a unit, which fixes the order of `.dynsym`).

`pfsd` is the only target so far: all 309 functions match and the linked file has the original SHA1
`c11544a4f83346814e2e47d670cd957ff21133a2`.

## `pfsd`

The PFS daemon (`__linux.4/bn/pfsd/pfsd` in the PSBBN Definitive Patch) runs at every boot and gives `bn`
access to the APA partitions and PFS file systems of the hard disk. The folders split the sources by the
headers they see: the root (`daemon.c`, the socket server, and `disk.c`, sector access) uses the Linux headers;
`iop/` is the IOP environment the drivers expect, implemented on Linux; `hdd/` and `pfs/` are the drivers.
`protocol.h` is the wire format, included by the daemon and by [the client in `bn`](../src/lib/scepfsd.c).

The verification never runs the daemon. The daemon opens `/dev/hda` and `/dev/hdb` for writing and can replay
journals at startup: keep it away from disks with real data.
