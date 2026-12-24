# The programs of PSBBN

Besides `bn` and its modules, PSBBN runs executables of its own from `/opt0/bn/`, dynamically linked PS2 Linux
programs built with the same toolchain. Each one is a target as a module is: `config/programs.txt` registers
it and its files sit under `programs/<name>` in each root (`tools/target.py`). The commands are those of a
module with `BN_TARGET=<name>` ([`modules.md`](modules.md)). `tools/relink/link_program.sh` links the objects
with the kit's crt files and `libgcc.a`, strips the result and copies `.compact_rel` as for `bn`
([`original-bytes.md`](original-bytes.md)); `config/programs/<name>/link.txt` lists the shared libraries
(`lib <file> after <unit>` places one right after a unit, which fixes the order of `.dynsym`).

All the functions of the programs match and the linked files have the original SHA1:

| program | functions | SHA1 |
|---|---:|---|
| `pfsd` | 309 | `c11544a4f83346814e2e47d670cd957ff21133a2` |
| `pop3check` | 64 | `4456c3396d72f881944143462714e51e83d9d223` |

## `pfsd`

The PFS daemon (`__linux.4/bn/pfsd/pfsd` in the PSBBN Definitive Patch) runs at every boot and gives `bn`
access to the APA partitions and PFS file systems of the hard disk. The folders split the sources by the
headers they see: the root (`daemon.c`, the socket server, and `disk.c`, sector access) uses the Linux headers;
`iop/` is the IOP environment the drivers expect, implemented on Linux; `hdd/` and `pfs/` are the drivers.
`protocol.h` is the wire format, included by the daemon and by [the client in `bn`](../src/lib/scepfsd.c).

The verification never runs the daemon. The daemon opens `/dev/hda` and `/dev/hdb` for writing and can replay
journals at startup: keep it away from disks with real data.

## `pop3check`

Looks for new mail on a POP3 server (`__linux.4/bn/tools/pop3check` in the PSBBN Definitive Patch). The mail
indicator of `bn` ([`biff.cpp`](../src/app/biff.cpp)) runs it and reads its exit status:

`pop3check <hostname> <port> <protocol> <user> <password> [<uidl file> <uidl lock file>]`

The protocol is 0 for `USER` and `PASS`, 1 for `APOP`. Without the last two arguments it counts the messages on the
server. With them, as `bn` runs it, it counts those whose unique id is not in the file where the mailer writes the
ones it received, in the partition `__contents`, read through `pfsd`. Each of the two creates the lock file while it
uses the list, the mailer only to write it: if the file exists `pop3check` gives up, the mailer waits up to 20 seconds,
then deletes it and writes anyway.

| exit status | output | meaning |
|---:|---|---|
| 0 | `+<count>` | new mail |
| 1 | `-0` | no new mail; also, once connected, a signal or a server silent for 15 seconds (`-ERR interrupted`) |
| 2 | `-ERR <reason>` | the check failed, or the arguments are wrong (the usage, on the standard error) |
| 3 | `-NLK <reason>` | the lock file exists; `bn` keeps the state it had |

`md5.c` is the public domain code of Colin Plumb, as in `ref/libscemail-0.8.24/` but with `MD5Init` at the end and
`MD5Transform` static. The names of the files and of the functions of `pop3check.c` are ours.
