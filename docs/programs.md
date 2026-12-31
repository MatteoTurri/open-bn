# The programs of PSBBN

Besides `bn` and its modules, PSBBN runs executables of its own from `/opt0/bn/`, dynamically linked PS2 Linux
programs built with the same toolchain, except that `bn_asap` had another build of gcc ([`compiler.md`](compiler.md)).
Each one is a target as a module is: `config/programs.txt` registers it and its files sit under `programs/<name>` in
each root (`tools/target.py`). The commands are those of a module with `BN_TARGET=<name>` ([`modules.md`](modules.md)).
`tools/relink/link_program.sh` links the objects with the kit's crt files and `libgcc.a`, strips the result and copies
`.compact_rel` as for `bn` ([`original-bytes.md`](original-bytes.md)); `config/programs/<name>/link.txt` lists the
shared libraries (`lib <file> after <unit>` places one right after a unit, which fixes the order of `.dynsym`) and has
two more options, `gp_disp` and `merge`, that only `bn_asap` needs ([`linking.md`](linking.md)).

All the functions of the programs match and the linked files have the original SHA1:

| program | functions | SHA1 |
|---|---:|---|
| `pfsd` | 309 | `c11544a4f83346814e2e47d670cd957ff21133a2` |
| `ps2cpnc` | 185 | `2eea5aa49d49aabda838313ec8c65db212d7e736` |
| `ps2netcfg` | 101 | `a06bafd4bbd6d7ff501a38004a22b71e43d8b2ad` |
| `pop3check` | 64 | `4456c3396d72f881944143462714e51e83d9d223` |
| `bn_asap` | 1,306 | `53717cccba417769a8e539553e206e89a00991b1` |

In the tables of the options an empty cell means that no program is known to run it.

## `pfsd`

The PFS daemon (`__linux.4/bn/pfsd/pfsd` in the PSBBN Definitive Patch) runs at every boot and gives `bn`
access to the APA partitions and PFS file systems of the hard disk. The folders split the sources by the
headers they see: the root (`daemon.c`, the socket server, and `disk.c`, sector access) uses the Linux headers;
`iop/` is the IOP environment the drivers expect, implemented on Linux; `hdd/` and `pfs/` are the drivers.
`protocol.h` is the wire format, included by the daemon and by [the client in `bn`](../src/lib/scepfsd.c).

The verification never runs the daemon. The daemon opens `/dev/hda` and `/dev/hdb` for writing and can replay
journals at startup: keep it away from disks with real data.

## `ps2cpnc`

Keeps the network settings of the console, `__linux.4/bn/netconf/ps2cpnc` in the PSBBN Definitive Patch. The
settings are in the PFS partition `__sysconf` (`/etc/bnnetwork`); `ps2netcfg` uses them from a directory of Linux,
`/var/ps2/network/hdd`. The files of PFS whose name has `.dat` are encrypted with a key of the console.

| option | what it does | who runs it |
|---|---|---|
| `-l` | copies the settings from PFS to Linux | `netconf`, `ps2netcfg` |
| `-s` | copies the settings from Linux to PFS | |
| `-w <name>` | copies one file to PFS | `netconf` |
| `-e <name>` | removes one file from PFS | |
| `-E <from> <to>`, `-D <from> <to>` | encodes, decodes a file of Linux | `netconf` (the copy of the settings on a memory card), `bn` (`authlist`: the user and the password saved for a page, `src/script/thxmlloader.cpp`) |
| `-p <name>` | gives the password of a file to the program that made the shared memory for it | `ps2netcfg` |
| `-m <name>` | whether this console can read a file | `ps2netcfg` |
| `-S <name>`, `-c <name>` | keeps the date of a file of PFS in `/etc`; whether it has changed since | `ps2netcfg` |

| source | what |
|---|---|
| [`main.c`](../src/programs/ps2cpnc/main.c), [`ps2cpnc.h`](../src/programs/ps2cpnc/ps2cpnc.h) | the options; the functions the files share and the error codes |
| [`from_pfs.c`](../src/programs/ps2cpnc/from_pfs.c), [`to_pfs.c`](../src/programs/ps2cpnc/to_pfs.c) | the copies in the two directions |
| [`pfs_crypt.h`](../src/programs/ps2cpnc/pfs_crypt.h) | the encrypted files of PFS |
| [`crypt.c`](../src/programs/ps2cpnc/crypt.c), [`iop.c`](../src/programs/ps2cpnc/iop.c) | the same code for files of Linux; the IOP calls that both use |
| [`password.c`](../src/programs/ps2cpnc/password.c) | `-p` and `-m` |
| [`config.c`](../src/programs/ps2cpnc/config.c), [`config.h`](../src/programs/ps2cpnc/config.h) | settings files, the same code as in `ps2netcfg`; only two of its functions are called |
| [`protocol.h`](../src/programs/ps2cpnc/protocol.h) | the directory and the shared memory that `ps2netcfg` uses too |
| [`errcode.c`](../src/programs/ps2cpnc/errcode.c) | the last error |

The client of `pfsd` (`src/lib/scepfsd.c`) and the cipher that makes the key (`src/cfd/`) are those of `bn`, with the
same flags; five libgcc members come after them. The key is computed from the console when it is needed and is not in
the program; the constants of the computation are assets extracted from the original `bn`.

The names in `.dynsym` are Sony's; the others (files, static functions, global functions that no other file calls) are
ours, except in `config.c`, which has the names of the same functions in `ps2netcfg`. What proves the borders of the
files: the calls from `main.c` to `from_pfs.c`, from `to_pfs.c` to `iop.c` and from `password.c` to `config.c` go
through global GOT entries, and `to_pfs.c` starts where strings such as `pfs0:` and the static functions of
`pfs_crypt.h` come again. Nothing proves the borders between `iop.c` and `password.c`, `config.c` and `crypt.c`,
`crypt.c` and `errcode.c`: no call crosses them.

## `ps2netcfg`

Sets the network of the console up and down, `__linux.4/bn/netconf/ps2netcfg` in the PSBBN Definitive Patch
(the file of Sony's discs 0.30 and 0.31, byte for byte). It writes the configuration files of Linux from the settings
that `ps2cpnc` copies from the disk, and starts and stops the connection. The module `netconf` runs it, and so do the
scripts that start and stop the system (`/etc/rc.d`).

| option | what it does | who runs it |
|---|---|---|
| `-i` | makes the RAM disk that holds the settings | `netconf` |
| `-t` | removes the RAM disk | `netconf` |
| `-r <name>` | writes the files of Linux for the type of connection of a settings file | `netconf` |
| `-c <device>`, `-c <device> mc` | starts the connection of a device (`eth0`, `pppoe`, `ppp`) or, with `default`, of the settings in use; with `mc`, only if this console can read them | `netconf` and `/sbin/networkup` (`-c default`), `rc.sysinit` at boot (`-c default mc`) |
| `-d <device>` | stops it | `netconf`, `rc.0`, `rc.6`, `S01bn` and `halt` at shutdown (`-d default`) |
| `-C <name>` | checks the fixed address of a settings file | |
| `-f <name>` | removes the RAM disk and the lock; the name is not used | |
| `-u` | whether the program can be used: always yes | |

| source | what |
|---|---|
| [`main.c`](../src/programs/ps2netcfg/main.c), [`ps2netcfg.h`](../src/programs/ps2netcfg/ps2netcfg.h) | the options; the functions the files share |
| [`init.c`](../src/programs/ps2netcfg/init.c), [`copy.c`](../src/programs/ps2netcfg/copy.c) | the RAM disk and the lock; the copies through `ps2cpnc`, which nothing calls |
| [`config.c`](../src/programs/ps2netcfg/config.c), [`config.h`](../src/programs/ps2netcfg/config.h) | settings files: lines of columns |
| [`settings.c`](../src/programs/ps2netcfg/settings.c) | from a settings file to the files of Linux, by type of connection |
| [`eth.c`](../src/programs/ps2netcfg/eth.c), [`pppoe.c`](../src/programs/ps2netcfg/pppoe.c), [`narrow.c`](../src/programs/ps2netcfg/narrow.c) | the files of Linux for Ethernet, PPPoE and modem |
| [`connect.c`](../src/programs/ps2netcfg/connect.c) | runs the programs that start and stop the connection |
| [`keyfile.c`](../src/programs/ps2netcfg/keyfile.c) | files of `KEY=value` lines |

It is the only target that links libc without libpthread, and the one that shows the linker patch
([`compiler.md`](compiler.md)): four empty slots among the stubs.

The names in `.dynsym` are Sony's; the names of the files and of the static functions are ours. What proves the borders
of the files: a call to a global function goes through a global GOT entry only when the function is in another file, and
such calls join every two neighbors except three pairs. Between `copy.c` and `settings.c`, and between `narrow.c` and
`keyfile.c`, the strings have the gap that only the start of a file leaves; `connect.c` and `config.c` both hold the
string `r`, which one file would hold once.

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

## `bn_asap`

The animation shown while PSBBN starts, `__linux.4/bn/bn_asap` in the PSBBN Definitive Patch: a 12-hour clock of
photons, set to the time of Japan. `rc.sysinit` runs it first, from a copy in `/sbin`. It returns when the animation
has started and leaves a child process to draw. The child fades out after 10,800 frames or at a signal: `rc.bn` sends
`SIGALRM` before it starts `bn`. The process id in `/var/run/bn_asap.pid` is that of the thread that waits for the
signals (in LinuxThreads each thread has its own).

When `/opt0/bn/sysconf/transitionxga.dat` appears it also shows a picture under the clock, the
`TransitionMsg.<number>.tm2` of the same folder with the number in that file, in four digits, until START and R2 are
held. Nothing in the Definitive Patch is known to use this. Of the command line options only `-help`, `-debug` and
`-showDefault` have an effect.

| source | what |
|---|---|
| root | the program, its options, the pictures (`readtim2.cpp`) and the frame buffers (`gsbuf.c`) |
| `scene/` | the tree of objects: camera, photons, plane, defocus |
| `gfx/`, `fw/`, `input/`, `lib/` | the 3D library with its VU1 program, the access to the GS, the pad, the allocators |
| `st/` | the ST toolkit: widgets in the way of Xt (`st*`), what they are built with (`stw*`), fonts and cursor (`std*`), GIF, DMA and VIF packets (`stll*`) |

`scene/`, `gfx/`, `fw/` and `input/` are an older version of the code of `bn`; the headers that are the same in both are
included from there. `fw_ev.h`, `fw_gsenv.h` and `mymalloc.h` are almost the same too, but their declarations are in
another order, and the binary depends on it. The program creates no widget: the ST toolkit is linked but not used.

The names in `.dynsym` are Sony's. The others come from `bn` where it has the same function, and are ours elsewhere.

The exception table of `scene.cpp` lacks a row, which the compiler loses depending on where its own allocations end up.
A small change to the file or to its headers can bring the row back, even an enum in place of the `GM_TEXGEN_*` macros
of `gm_graph.h`, and with some changes it comes back only in some runs: compile it many times before trusting the check.
