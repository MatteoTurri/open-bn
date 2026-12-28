# The modules of bn

`bn` loads part of its features at run time from shared objects in `/opt0/bn/modules/`:
it `dlopen`s `<name>.so`, calls its `Init` and registers its `FuncTable`, a table of
Small (Pawn) natives that the XML pages of the interface call. Its input method also
`dlopen`s the two libraries of the ATOK engine (`src/ime/atok.c`). `libocm.so`, the OpenMG
library the music player takes its encrypted code from, is treated as a module too,
although `bn` links it. Each module is a decompilation target of its own, built with the
same toolchain as `bn` (g++ 2.95.2 Sony, MIPS r5900, `-mabicalls`: the ELF flags are
`0x20920003` for `bn` and for every module).

## Where the originals come from

The modules are in the full archive of the PSBBN Definitive Patch v4.1.0 (archive.org, item
`psbbn-definitive-patch-v4.1`), the same archive `make link` downloads for the shared
libraries, except `player.so`: the language packs of the same item carry it, each translated
(the English one differs in 85 bytes of text), and the Japanese one, the same in every version
of the Japanese pack, is the original; it comes from the pack `orig/bn-jpn.elf` comes from.
`make modules` (`tools/fetch_modules.py`) extracts them into `orig/modules/<name>.so` and
checks each sha1 against `config/modules.txt`, the registry of the modules. They are the
files as shipped: Sony's, and JustSystems' for the ATOK engine. `libocm.so` is in the same
archive, as `openmg/libocm.so.1.3`.

| module | size | notes |
|---|---:|---|
| `top` | 66,892 | the Top Menu: Small natives (`topIsp*` read `/opt0/bn/sysconf/ispch`) |
| `photo` | 23,380 | the photo list, dates of the database and Shift-JIS/UTF-8 conversions for the pages |
| `moviedata` | 58,736 | |
| `netconf` | 83,396 | |
| `download` | 150,696 | |
| `ispconf` | 153,884 | the installation of the ISP settings; no encrypted code; `.data` holds 65,864 B of DNAS authentication data |
| `edclient` | 160,408 | encrypted DNAS2 regions (`__sce_dnas2_symbol7*`, `sceDNAS2KakinEncrypt`/`Decrypt`), used to encrypt the saved ID |
| `movie` | 246,712 | |
| `dbconvert` | 550,024 | the conversion of the photo, music and movie databases from PostgreSQL to SQLite |
| `mailer` | 771,440 | the mail program: folders, messages, address book, POP3 and SMTP, on a fork of the Sylpheed mail client |
| `player` | 2,423,304 | the music player: one variadic native, `playerExecCommand`; not stripped |
| `atokcodeconv` | 216,744 | ATOK engine (JustSystems): conversion between UCS-2 and EUC-JP or Shift JIS; no `FuncTable` |
| `atok12engine` | 2,514,788 | ATOK engine (JustSystems): the conversion engine; no `FuncTable` |
| `libocm` | 378,901 | the encrypted OpenMG modules that `player` runs; not stripped |

### Builds with symbols: BB Navigator 0.10

The modules above are stripped, except `player` and `libocm`. The prerelease *PlayStation BB Navigator
Version 0.10 (Japan)* ships four modules that are not: their `.symtab` names the static functions, and
those statics are C++ functions, so their mangled names also give their parameter types.
They are a different build from the Definitive Patch modules (other addresses, other code),
so they give names, signatures and types, never bytes to compare.

| module | size | sha1 | debug data |
|---|---:|---|---|
| `netconf` | 93,131 | `9166ea4bac8cbadf5f4b05427272e867a210df2f` | `.symtab`: 208 functions, 74 of them static |
| `ispconf` | 175,655 | `9f43666780d55abb36584e633c635d6fd8b9705e` | `.symtab`: 217 functions, 77 of them static |
| `browser` | 196,763 | `f171104ff3a89e00b76467365933046bcaefaaff` | `.symtab` and `.mdebug` (its stabs are mostly libgcc's); not among the Definitive Patch modules |
| `player` | 1,687,696 | `0b66b1eaa34bdaf99e254e37b77d7911067dc6ef` | `.symtab` (1,869 functions) and `.mdebug` with full stabs: types, structs, enums, about thirty source files (`player.cpp`, `PlayControl.cpp`, `cdp_*.c`, `hdp_*.c`, `tc_*.c`, ...) |

`config/modules/netconf/bbnav010_symbols.txt` and `config/modules/ispconf/bbnav010_symbols.txt`
list every function and object of the 0.10 `.symtab` (address, size, type, bind, name); no
tool reads them. What they show against the Definitive Patch:

- `netconf`: the 135 exported functions of the Definitive Patch module are all in 0.10. The
  statics are the natives (`_netConfOpen__FP5__amxPi` and the others; `Open`, `Close`,
  `Default`, `Backup`, `Restore`, `Detect` and `Test` have an `_async` twin),
  `_netconf_read_dev`/`_netconf_read_ifc` (on a `NET_CONFIG`), the `_file_*` helpers,
  `_call_netcfg`, `_call_cpnc`, `_parse_main`, `_parse_bnupdate`, `_read_bnupdate`,
  `_connect_test` (a `sockaddr_in`), `_send_command`, `_thread_main`.
- `ispconf`: 133 of the 142 exported functions are in 0.10. The 9 missing are instances of
  `map<string,string>` and `vector<string>` (the `_Rb_tree` `insert_unique`, `lower_bound`,
  `_M_erase`, `_M_insert`, `vector::_M_insert_aux`, `string::compare`, the `pair` destructor,
  `__uninitialized_copy_aux`): the Definitive Patch module uses a map and a vector of strings
  that 0.10 does not. The statics are the natives (`_ispConfInit`, `_ispConfInstall` with its
  `_async` twin, ...), the parsers of the downloaded files with one `_func_*` per key
  (`_parse_isp` with `_func_isp_*`, `_parse_config` with `_func_config_*`, `_parse_dnas` with
  `_func_dnas_*`), the downloads (`_download_file`, `_download_channel`, `_download_config`,
  `_download_dnas`, `_download_isp`), `_decode_base64`, the channel database (`_db_init`,
  `_db_exit` on a `thDBAccess`, `_check_channel`, `_insert_channel`, `_insert_script_key`) and
  the DNAS slots (`_read_dnas_slot`, `_remove_dnas_slot`).

The disc is in the archive.org item `sony_playstation2_p` (Redump), which can be downloaded
only with an archive.org account: `PlayStation BB Navigator - Version 0.10 (Prerelease)
(Japan) (Disc 1).zip`, 690,129,786 bytes, md5 `800c138ab41540844a0d622aa999bf72` (Disc 2 is
not needed). The modules are four layers down; the installer `HDDINST.ELF` on the disc has
its symbols, and the format below comes from it (`UDUsePackFile`, `UDReadPackFile`,
`KUL_Decrypt`, `KUL_Rand_PDES`, `pseudoDES`):

1. The zip holds one `MODE2/2352` track: each 2352-byte sector carries 2048 bytes of data at
   offset 24, which gives an ISO 9660 image.
2. On the ISO, `FILESB/INSTALL.PAK` is an `fpkr` archive. Header (16 bytes): magic `fpkr`,
   big-endian 16-bit version at 4; from version 2 the bytes 6-7, 8-11 and 12-15 are encrypted
   in that order with one key stream seeded `0x8098967f`. Little-endian words: 8 is the
   sector size (0x800), 12 the number of entries. The entries (288 bytes each) follow,
   encrypted as one stream seeded `count | 0x80000000`. Entry: word 0 flags (bit 31: the data
   is encrypted), word 4 first sector, word 8 size, the type at 12 (`fpkr`), a CRC at 20, the
   name at 32 as a length byte followed by the characters. The data of an entry is at
   `sector * 0x800`, encrypted with a stream seeded `size | 0x80000000`.
3. The cipher is an XOR with `ran4` of *Numerical Recipes in C* (2nd ed., §7.5) returning the
   integer: a negative seed `s` starts the state at (counter 1, `-s`), each call runs `psdes`
   (4 rounds, the book's constants) on (`-s`, counter) and increments the counter. Each call
   gives four key bytes, the low bytes of `r >> 3`, `r >> 2`, `r >> 1`, `r`.
4. The entry `linux_p4.daz` (266 MB) is a zlib stream; inflated, it is the 512 MB image of
   the APA partition `__linux.4`, and the file system inside it is ReiserFS 3 (4096-byte
   blocks) starting at offset `0x3FF000`, its superblock at `0x40F000`. Recent Linux kernels
   no longer have ReiserFS; reading it means walking its tree from the root block of the
   superblock. The modules are in `/bn/modules/`.

## Layout: one `modules/<name>` folder per root

The tools take their paths from `tools/target.py`; the target is chosen with
`BN_TARGET` (unset or `bn`: the main executable, with the paths it always had):

| | bn | module `<name>` |
|---|---|---|
| original | `orig/bn-jpn.elf` | `orig/modules/<name>.so` |
| symbols, statics, units | `config/*.txt` | `config/modules/<name>/*.txt` |
| sources | `src/`, `ref/` | `src/modules/<name>/`, `src/modules/libgcc/`, `ref/` |
| reference asm | `expected/asm/` | `expected/modules/<name>/asm/` |
| build output | `build/` | `build/modules/<name>/` |

A new module needs its line in `config/modules.txt` and nothing else. The other executables of
PSBBN are targets with the same layout under `programs/<name>` ([`programs.md`](programs.md)).

## Setting up a module

```sh
make modules                        # orig/modules/*.so and orig/programs/*, sha1-checked
BN_TARGET=top make symtab           # config/modules/top/symbol_addrs.txt + static_funcs.txt
BN_TARGET=top make split            # expected/modules/top/asm/, one file per function
python3 tools/target.py --list      # the targets and whether their original is present
```

`tools/symtab.py` writes `symbol_addrs.txt` from `.dynsym`, but with the size the code
gives (the function ends where the next symbol, `.cpload` prologue or linker stub starts,
minus the padding), because some `.dynsym` sizes are wrong. Run on `bn`
(`python3 tools/symtab.py bn --check`) it gives back the committed
`config/symbol_addrs.txt` row for row, including the 9 sizes that were fixed by hand.
The unnamed functions come from `tools/statics.py` as for `bn`; its check, treating the
named functions as if they were unnamed, finds them all again (`top`: 135/135 starts and
135/135 sizes).

## Working on a module

```sh
BN_TARGET=top make check                                   # functions, data, exception tables
BN_TARGET=top make link && BN_TARGET=top make link-cmp     # build/modules/top/top.so, SHA1
BN_TARGET=top tools/match static_5FFE4440 ref/gcc-2.95.2/crtstuff.c
```

The gate is `tools/check.py` with the module's paths: units in
`config/modules/top/units.txt`, objects in `build/modules/top/check/`, results in
`build/modules/top/check.json`. Functions that have no unit yet are counted as work left
and do not fail the gate (for bn, whose universe is complete, they do). The identity
checks (GOT symbols, local GOT data, LO16 targets) run as for bn, with the module's own
`$gp` (`.got` + 0x7ff0, 0x600370F0 for `top`) and debt files in `config/modules/<name>/`.
A module's bytes that no compiler produced are in `config/modules/<name>/assets.txt`
(`docs/original-bytes.md`; `player`, `ispconf`, `edclient`, `mailer`, `atokcodeconv`, `atok12engine` and `libocm`
have some).
One thing of bn is off for modules: the orphan linkonce copies, which depend on bn's linkonce
region after `crtstuff_end`. A module with DNAS regions of its own (`edclient`) has their list in
`config/modules/<name>/dnas2_regions.txt`: its functions are compared with the decrypted image, as for bn
(`docs/dnas.md`).

The data and exception-table gates (`tools/datacheck.py`, `tools/ehcheck.py`) run on the
module's paths too (`build/modules/<name>/datacheck.json`, `ehcheck.json`);
`config/data_regions.txt` is bn's only. A shared object differs from bn in one point: a word
of `.data` with a dynamic `R_MIPS_REL32` against a symbol of the global GOT holds only the
addend in the file (the loader adds the symbol), so it is compared as the `.dynsym` value plus
the addend, or by symbol name and addend when the symbol is undefined (`pthread_create` in
`gthr-posix`). Each block is checked at its own address: the order of the `.gnu.linkonce.d`
copies of one unit is seen only by the link.

The link (`tools/relink/link_module.sh`) is the `g++ -shared` line with ld 2.9EE: the kit's
`crti.o`, `crtbegin.o`, the gate's objects in `units.txt` order, `crtend.o`, `crtn.o`, and
`-soname <name>.so`. As for bn, the two crtstuff units are replaced by the kit's
`crtbegin.o`/`crtend.o` (our `crtstuff.c` also holds `call_gmon_start`, the `.text` of
`crti.o`). No library is linked: the modules have no `DT_NEEDED`. ld's default script for
`-shared` gives the base `0x5ffe0000` and the whole layout. After the strip, the `relvaddr`
fields and the `cpt.offset` of `.compact_rel` are copied from the original with
`tools/relink/compact_rel.py`, for the same reason as for bn (`docs/original-bytes.md`).
A module linked differently has `config/modules/<name>/link.txt` (`soname`, `version-script`,
`crt no`, `strip no`, `blob`: the keys are described in `tools/relink/link_module.sh`); `player`, `edclient`,
`atokcodeconv`, `atok12engine` and `libocm` have one.
In a module with DNAS regions the link encrypts them after the strip (`tools/relink/dnas_protect.py`).

## State

`top`, `photo`, `moviedata`, `netconf`, `ispconf`, `edclient`, `download`, `player`, `movie`, `dbconvert`,
`mailer`, `atokcodeconv`, `atok12engine` and `libocm`, all the modules, are decompiled. The scripts already name the
natives of each library after its module (`src/bnx/include/<library>.inc`, `docs/scripts.md`).

| module | named | unnamed | universe | matched | skipped | anomalies |
|---|---:|---:|---:|---:|---:|---|
| `top` | 135 | 42 (12,816 B) | 177 functions, 36,244 B | 177 (36,244 B) | 0 | 496 B of linker lazy-binding stubs at the end of `.text` |
| `photo` | 15 | 17 (7,696 B) | 32 functions, 15,240 B | 32 (15,240 B) | 0 | 400 B of linker lazy-binding stubs between the last unit (`crtstuff_end`) and the linkonce copies |
| `moviedata` | 134 | 36 (13,332 B) | 170 functions, 31,788 B | 170 (31,788 B) | 0 | 688 B of linker lazy-binding stubs between the last unit (`crtstuff_end`) and the linkonce copies |
| `netconf` | 135 | 95 (27,172 B) | 230 functions, 50,784 B | 230 (50,784 B) | 0 | 1,264 B of linker lazy-binding stubs between the last unit (`crtstuff_end`) and the linkonce copies |
| `ispconf` | 142 | 69 (28,740 B) | 211 functions, 52,788 B | 211 (52,788 B) | 0 | 1,040 B of linker lazy-binding stubs between the last unit (`crtstuff_end`) and the linkonce copies |
| `edclient` | 102 | 335 (65,608 B) | 437 functions, 101,984 B | 437 (101,984 B) | 0 | 1,184 B of linker lazy-binding stubs between the last unit (`crtstuff_end`) and the linkonce copies; the 448 B of `__sce_dnas2_symbol70039`, the exclusion table of the DNAS regions |
| `download` | 158 | 57 (85,376 B) | 215 functions, 115,288 B | 215 (115,288 B) | 0 | 1,184 B of linker lazy-binding stubs between the last unit (`crtstuff_end`) and the linkonce copies |
| `player` | 2 | 2,468 (972,468 B) | 2,470 functions, 972,888 B | 2,470 (972,888 B) | 0 | 2,160 B of linker lazy-binding stubs between the last unit (`crtstuff_end`) and the linkonce copies |
| `movie` | 459 | 120 (63,120 B) | 579 functions, 188,888 B | 579 (188,888 B) | 0 | 1,520 B of linker lazy-binding stubs between the last unit and the linkonce copies |
| `dbconvert` | 588 | 263 (116,832 B) | 851 functions, 371,912 B | 851 (371,912 B) | 0 | 1,520 B of linker lazy-binding stubs between the last unit (`crtstuff_end`) and the linkonce copies |
| `mailer` | 1,001 | 262 (113,736 B) | 1,263 functions, 374,836 B | 1,263 (374,836 B) | 0 | 1,952 B of linker lazy-binding stubs between the last unit (`crtstuff_end`) and the linkonce copies |
| `atokcodeconv` | 13 | 0 | 13 functions, 7,080 B | 13 (7,080 B) | 0 | |
| `atok12engine` | 3,568 | 60 (22,732 B) | 3,628 functions, 1,612,428 B | 3,628 (1,612,428 B) | 0 | 688 B of linker lazy-binding stubs between the last unit (`crtstuff_end`) and the linkonce copies |
| `libocm` | 1 | 0 | 1 function, 184 B | 1 (184 B) | 0 | |

`top`: data 41 blocks equal (`.rodata` 836, `.data` 560, `.ctors` 12, `.dtors` 12 B) plus the
`.bss`/`.sbss` sizes, `.eh_frame` 6 and `.gcc_except_table` 2 blocks equal, and the linked
`top.so` has the original SHA1 `f3ffc51f320652ea666ecc34e5b45285401c2fff`.

`top.so` has 37,056 B of `.text`, 836 B of `.rodata`, 560 B of `.data`, `.eh_frame` and
`.gcc_except_table`, base address `0x5ffe0000`. It has no `NEEDED` entry: of its 37
undefined symbols, 11 come from `bn` itself (the BB `*CPP` file functions, `amx_GetAddr`,
`amx_GetString`, `amx_SetString`, `NaviMenu::Enable`) and 26 from the libraries `bn` has
already loaded (libc, libpthread, libstdc++).

The units of `top` (`config/modules/top/units.txt`), in the order of the module's `.text`:

| unit | what | functions |
|---|---|---:|
| `ref/gcc-2.95.2/crtstuff.c` | crtbegin, shared with bn | 5 |
| `src/modules/top/top.cpp` | the Sony code: `Init`, `Exit`, the natives `topInit`, `topIspGetCount`, `topIspSync`, `topIspOpen`, `topIspClose`, `topIspGetValue` (`n_<name>` in the source) (they read the ISP settings in `/opt0/bn/sysconf/ispch` into a `vector<string>` and a `map<string,string>`) and the STL instances of those containers | 14 + 17 |
| `src/modules/libgcc/rt_opdel.cc` | libgcc `opdel.o` (`cp/new2.cc`, `-DL_op_delete`) | 1 |
| `src/modules/libgcc/libgcc_eh.c` | libgcc `_eh.o` (`libgcc2.c`, `-DL_eh`) | 27 |
| `ref/gcc-2.95.2/cp/exception.cc` | libgcc `exception.o` | 25 |
| `ref/gcc-2.95.2/frame.c` | libgcc `frame.o` | 18 |
| `ref/gcc-2.95.2/cp/tinfo.cc`, `tinfo2.cc` | libgcc `tinfo.o`, `tinfo2.o` | 27 + 41 |
| `ref/gcc-2.95.2/crtstuff_end.c` | crtend, shared with bn | 2 |

The gcc runtime is upstream gcc 2.95.2 source, unchanged, with the flags of the libgcc
build (`gcc/Makefile.in` LIBGCC2_CFLAGS, `gcc/cp/Make-lang.in`): `-O2 -g -G 0 -DIN_LIBGCC2
-D__GCC_FLOAT_NOT_NEEDED`, `-fexceptions` for `_eh` and `exception`. Two findings:
- the libgcc of `top.so` was built with POSIX threads (`--enable-threads=posix`:
  `-DHAVE_GTHR_DEFAULT`, `gthr-posix.h`, weak `pthread_*`), and with the gcc patch that
  reloads `$gp` at exception landing pads; the kit's `libgcc.a` has neither, so it is not
  the library the module was linked with and only some members can serve as an oracle;
- the assembler flags matter: `-g -g1` for the C members (what the driver passes to gas for
  `-g ... -g1`), `-g2` for the C++ ones.

The Sony unit uses the flags of bn's natives units (`-fno-exceptions -DNDEBUG`, each one
measured). It includes `app/stringutil.h`, as bn's natives units include `app/strutil.h`
(which includes it), although it does not use `StringUtil`: the header is visible only in the
order of the STL static data members in `.data`. g++ 2.95 emits them in the order their
instantiation is requested; the inline constructors of `StringUtil` request `nilRep` and
`Rep::clone` before the first function of the file requests the allocator's `_S_free_list`
and `_S_node_allocator_lock` (through `vector<string>::clear`). Without the header the
order is the one of bn (`_S_free_list` first), with it the one of `top.so` (`nilRep` first,
the lock last). `app/strutil.h` itself gives the same order but also emits its unused
`static inline` helpers.

### `what__C9exception` and the compiler

`what__C9exception` (104 B, `exception.cc`) keeps, in the original, the null check of
`typeid (*this)` (a call to `__throw_bad_typeid`). gcc 2.95.2 decides that check by reading an
uninitialized local (`nonnull` in `cp/rtti.c`, `build_x_typeid`): the Sony `cc1plus` reads 0 and
keeps it, ours read a pointer and dropped it. The kit's `libgcc.a`, built by the real compiler, has
the same function as `top.so` (25/25 rows). The toolchain carries the upstream fix that initializes
`nonnull` to 0 (`docker/patches/cp-rtti-nonnull.patch`, `docs/compiler.md`), and with it the
function matches the original.

### `photo`

`photo.so` has 15,688 B of `.text`, 292 B of `.rodata`, 200 B of `.data`, base address
`0x5ffe0000`, SHA1 `cde8eecff46d8d9a133e7bdf47a91a12402ff80b` when linked. Its units
(`config/modules/photo/units.txt`) are `crtstuff.c`, `src/modules/photo/photo.cpp` and
`crtstuff_end.c`: no libgcc members, and no `.gcc_except_table` (the unit is built with
`-fno-exceptions`, `.eh_frame` holds only the terminator). `photo.cpp` holds `Init`/`Exit` (they
switch the USB keyboard key table and set `BB_USB_MEDIACHECK`), the seven natives of
`src/bnx/include/photo.inc` (a `vector<string>` of photo paths, `photoDateGetFromDB`, the
Shift-JIS/UTF-8 conversions through `sceCcc*`), and the STL copies they instantiate.

The order of the linkonce copies in `.text` and `.data` is decided by the headers alone. Like
`top.cpp`, `photo.cpp` includes `app/stringutil.h` without using it: the inline constructors of
`StringUtil` request `Rep::clone` and `replace` first, and the allocator copies, requested from
inside `clone`, come out just before it, as in the original. The same order fixed the form of
the inline three-argument `Variables::GetVariable` of `src/app/variables.h`, which no caller
uses and which bn proves only indirectly (all 13 original units that name `9Variables` carry the
`"out of memory"` literal of `_S_oom_malloc`). Any inline there that inserts into a
`list<string>` expands the allocator at the include: in `.text` it puts `_S_oom_malloc`,
`_S_chunk_alloc` and `_S_refill` after `clone` and `replace`, in `.data` `_S_free_list` and
`_S_node_allocator_lock` before `__malloc_alloc_oom_handler`. The form that returns the first
value or the default only copies strings, keeps bn identical and gives the order of `photo.so`.

### `moviedata`

`moviedata.so` has 32,792 B of `.text`, 1,124 B of `.rodata`, 552 B of `.data`, base address
`0x5ffe0000`, SHA1 `9159c5f12c22b9dc55b6437a9a345366af0059f2` when linked. Its units
(`config/modules/moviedata/units.txt`) are the libgcc members of `top` plus two more, `L_op_new`
of `cp/new1.cc` (`__builtin_new`, `src/modules/libgcc/rt_opnew.cc`) and `cp/new.cc`
(`set_new_handler`, `bad_alloc`, the placement `operator new`), and the Sony unit
`src/modules/moviedata/moviedata.cpp`. It holds `Init`/`Exit` (empty) and the two natives of the
module: `moviedataReadStart` starts a bn `thJob` that reads one user data entry of a movie file,
kept as a string or made into a texture (a TIM2 image) when the job is done (the scripts read
entry 0, the title, and entry 3, the thumbnail); `moviedataReadSync` returns the result. The
per-script state, `MoviedataData`, is user data `"_MVD"` of the script,
as `ImgData` of `src/natives/natives_img.cpp` is in bn.

The order of the linkonce copies is decided by the first inline that requests them, as for
`photo`, but here without `app/stringutil.h`: the inline constructor of `MoviedataData`, declared
right after `<string>` and before the headers of bn, default-constructs its `string` member and
requests `nilRep`, then `Rep::clone` with the allocator copies; `lexicographical_compare` comes
only after, from the `<vector>` that `thread/thjob.h` includes. That gives the original order in
`.text` (`_S_oom_malloc`, `_S_chunk_alloc`, `_S_refill`, `clone`, `lexicographical_compare`) and
in `.data` (`nilRep` before the allocator data).

### `netconf`

`netconf.so` has 52,512 B of `.text`, 3,780 B of `.rodata`, 784 B of `.data`, base address
`0x5ffe0000`, SHA1 `70e158bf3bc5ec0d701d82b3d917332f2741eb98` when linked. Its libgcc members are
those of `top`. The Sony code is two units, told apart by the 16-byte alignment of the second
(functions inside a unit are 8-aligned), in the same order as the 0.10 build, whose names and
signatures they keep:

- `src/modules/netconf/netconf_file.cpp` (with `netconf_file.h`): the reader and writer of Sony's netcnf
  settings files (a `[device]` and a `[network]` section) into a `NET_CONFIG`.
- `src/modules/netconf/netconf.cpp`: `Init`/`Exit`, which start and stop the thread of the module,
  the 19 natives of `src/bnx/include/netconf.inc` with the `_async` workers they queue on that
  thread, and the helpers they use: `ps2netcfg` and `ps2cpnc` run with `fork`/`execv`, the copies to
  and from the memory card, the test connection to the server of the system update.

Both units are built without `-DNDEBUG`: the `.rodata` of each holds the assert strings of
`<std/bastring.cc>` from its own copies of the `string` members, even where the linker keeps the copy
of the other unit. `NET_CONFIG` is a typedef of an unnamed struct: its implicit constructor and
destructor, used by the global `netconf`, are local symbols (`__4$_36` in 0.10). `netconf.cpp`
includes `http/httpfile.h` for the URL parser of the update server; its inline `File` members put the
empty string first in the unit's `.rodata`. `<netinet/in.h>` compiles only with the kit's headers seen
as system headers (`docs/compiler.md`, Headers).

### `ispconf`

`ispconf.so` installs the settings of an ISP: through DNAS it downloads the pass phrase and the authentication
data of the ISP's file, then that file, and over HTTP the configuration file it names; it writes the settings
under `/opt0/bn/sysconf/`. The Sony code is one unit, `src/modules/ispconf/ispconf.cpp`, built with the flags
of `netconf.cpp`, with the libgcc members of `moviedata`. The statics keep the 0.10 names and signatures,
except `_clear_isp`, `_write_isp` and `_write_list`, which replace its channel database. `<vector>` and
`<map>` come after the project headers, so that the inline `File` members of `http/httpfile.h` put the empty
string first in `.rodata`. The 65,864 B of DNAS data in the unit's `.data` are assets. All 211 functions match
and the linked `ispconf.so` has the original SHA1 `c820529de3858916b15df4ff2615e92e7e3144a5`.

### `edclient`

`edclient.so` is the client of the account and billing server. The Sony code is in four parts:

- `src/modules/edclient/edclient.cpp`: `Init`/`Exit` and the natives of `src/bnx/include/edclient.inc`. A thread
  sends the requests, and saves, loads or deletes the ID of the member on the hard disk or on a memory card.
- `src/modules/edclient/edsystem/`: the EDSystem library, which sends a request with `sceHTTP` and parses the XML
  answer with the tag tables of `tags/`, one unit per request.
- `src/cfd/`: the four units of bn that make the key of the ID from the memory of the IOP.
- `src/modules/edclient/dnas/`: module 70 (kakin) of DNAS2, which encrypts and decrypts the ID. The two functions of
  `kakin.c` are the only protected code of the module, with 7 self-modifying regions (`docs/dnas.md`).

The libgcc members are the double precision ones of `player` plus `fpbit_dptoul.c`. The tables of `sceedsystem.c`
are declared next to the functions that use them: the order of the GOT depends on it. All 437 functions match and
the linked `edclient.so` has the original SHA1 `120ae9a4f0703d23c3fc3402715ad42319c2aa93`.

### `download`

`download.so` downloads a URL with `HttpFile`, or copies a local file, and installs it as a movie or a photo
in the content partition and its database. The Sony code is two units: `src/modules/download/download.cpp`
(`Init`/`Exit` and the `download*` natives) and `download_local.cpp` (the local side). The libgcc members are
those of `moviedata` plus `libgcc_pure.c` (`__pure_virtual`), built without `-fexceptions`: with it, its
`.eh_frame` entry has no counterpart in the original. All 215 functions match and the
linked `download.so` has the original SHA1 `bc732d747b3a9789e81814cfeb5de8ef020767db`.

What the match depends on:

- The order of the includes of both units, with `ExtCmp` and the unused `ExtNone` defined before
  `app/strutil.h`, fixes the order of the linkonce copies and data and of the typeinfo names
  (`docs/compiler.md`, non-inline template members): do not reorder them. `download.cpp` includes
  `thread/commandinfo.h` without using it: its inline string destructor puts `nilRep` after the allocator
  statics.
- `download_local.cpp` compares `m_resultStatus` with the constants of `enum thDBResult`
  (`src/fs/thdbaccess.h`): with plain integers g++ folds the two tests into one range check.
- `precheck_movie_db` and `precheck_photo_db` keep a `static char sql[1024]` and `static char date[64]` they
  never use: without them `.bss` is smaller than the original's. `sBuf` is `aligned(64)`: the original's
  `.bss` is 64-aligned.

### `movie`

`movie.so` plays the movies. `src/modules/movie/movie.cpp` is the module; below it are the C libraries it is
linked with: `libmovie/` (the player), `libmpeg/` (the MPEG decoder) and `libipu/` (the IPU device). Each
unit sees the headers of the libraries below it by name (`-I` in `config/modules/movie/units.txt`). The
`movie_*.c` names of `libmovie/` come from the source file names in the `movie.so` of BB Navigator 0.20;
`movie_callbacks.c`, `movie_globals.c`, `movie_tim2.c` and `movie_debug.c` are ours (merging the first two into
another file changes the binary). All 579 functions match and the linked `movie.so` has the original
SHA1 `14166dd499a3986515a00341a9ba1830e007a3f1`.

### `dbconvert`

`dbconvert.so` moves the photo, music and movie tables of the PostgreSQL database `bndb` to three SQLite files
on a thread, for `src/bnx/utility/dbconvert.sma`. Sony's part, in `src/modules/dbconvert/`:

- `dbconvert.cpp`: `Init`/`Exit`, the natives, the definitions of the tables and the conversion;
- `db_op.cpp`: the base class of a database, with `pgsql_op.cpp` and `sqlite_op.cpp` for the two databases;
- `db_files.cpp`: the rows of a table in memory, as strings.

The rest is linked from static libraries: `libpq` (`ref/postgresql-7.1.3`), SQLite 2.7.2 with the flags of `bn`
(`ref/sqlite-2.7.2`) and libgcc. The linker scans an archive again until nothing new is needed, so the members
of `libsqlite.a` and `libpq.a` came in two passes: `units.txt` keeps that order.

The names of the static functions of `dbconvert.cpp` are ours; the exported ones are Sony's, spelling included
(`BeginTransctionDB`). All 851 functions match and the linked `dbconvert.so` has the original SHA1
`ff9afe5e10a9c60e42bdf5c155ea9247540337b5`.

### `mailer`

`mailer.so` is the mail program behind the pages of `src/bnx/mailer/`; `src/bnx/include/mailer.inc` describes its
natives. Sony's C++ part, in `src/modules/mailer/`:

- `mailer.cpp`: `Init`/`Exit`, `FuncTable` and the natives, with `amxmngr.cpp` for their arguments;
- `config.cpp`: the settings and the encrypted passwords; `datafolder.cpp`: the folders and their messages, with
  `data.cpp` for the one object of each; `addrbook.cpp`: the address book;
- `threadbase.cpp`, `threadfolder.cpp`, `threadrecv.cpp`, `threadsend.cpp`, `thread.cpp`: the threads that work on
  the folders, receive and send, so that the pages do not wait;
- `syncobj.cpp`, `syncstatus.cpp`, `syncwait.cpp`: mutexes, conditions and read-write locks (not implemented: every
  operation fails), and lists of them that are locked together;
- `pfs.cpp`: the partition of the mail data.

Below it is `libscemail` (`ref/libscemail-0.8.24`), Sony's fork of the mail client Sylpheed without the user
interface. It has the IMAP code too, but the pages offer only POP3. The rest is libgcc.

The functions of the natives have the names of `FuncTable` with `n_` in front. All 1,263 functions match and the
linked `mailer.so` has the original SHA1 `fa1eca45af09808124b56be16c9c56b9cab55b04`.

### `atokcodeconv`

`atokcodeconv.so` has 7,136 B of `.text` and 207,024 B of `.data`, almost all of them tables, base address
`0x5ffe0000`, SHA1 `f981097b6fe911cf15ff585e4bcab5c75ec1df0f` when linked. It is C by JustSystems: `src/ime/atok.c` looks
up `sjis2ucs`, `ucs2sjis`, `euc2ucs` and `ucs2euc` and gives the first two to the engine; nothing uses the EUC-JP ones.

- It is compiled without optimization (`-O0`) and linked with `ld -shared` alone: no crt objects, no `DT_SONAME`, no
  libgcc, and not a single undefined symbol (`config/modules/atokcodeconv/link.txt`).
- Four units in `src/modules/atokcodeconv/`, one for each conversion. The calls inside each group of functions go
  through the local GOT, so a group is not split. The end of the `sjis2ucs` tables proves a border: they are aligned to
  4 bytes and the next one starts at 16. The other two borders fit the alignment but are not proven. The `.mdebug` of
  the original, which `cpt.offset` gives (3,516 B), supports four files: ours has 132 B more, 100 of them for the
  longer paths of the sources, and the rest depends on the names of the tables.
- The names of the functions are JustSystems' (`.dynsym`), those of the tables ours. The 25 tables are assets
  (`config/modules/atokcodeconv/assets.txt`), except the short list of pairs of `ucs2sjis.c`.
- Two defects of the converters have no effect in PSBBN. When a positive length cuts a character, `sjis2ucs` converts it
  with the byte after the text, but the engine only gives it whole characters: a string up to its end, what `ucs2sjis`
  has just written, or the two bytes of one character (`codeInTrans()`, `KgBufSet()`). Three characters of Shift JIS
  have no way back in `ucs2sjis`, 0x301C, 0x2016 and 0x2212: `SJIStoUCS2()`
  (`src/modules/atok12engine/atfindresource.cpp`) changes them into 0xFF5E, 0x2225 and 0xFF0D, which it has.

### `atok12engine`

`atok12engine.so` has 1,620,704 B of `.text`, 209,296 B of `.rodata`, 70,000 B of `.data` and 152,016 B of exception
tables, base address `0x5ffe0000`, SHA1 `6085b16efd5bc5fe3815b76faf616688fb552141` when linked. It is ATOK 12, the input
method of JustSystems, in C++: it turns what the user types into kana, finds the words in the dictionaries, divides the
reading into phrases and chooses how each one is written, and learns from what the user accepts. `src/ime/atok.c` is its
only client, and includes the headers that the two share: `atokopenparm.h`, `atokcepacket.h`, `clientconst.h`,
`customdata.h` and `autoappend.h`.

- It is compiled without optimization (`-O0`) and linked without a `DT_SONAME`
  (`config/modules/atok12engine/link.txt`).
- 201 units in `src/modules/atok12engine/`, and 12 of libgcc. Each object has a CIE of its own in `.eh_frame`, which
  proves where every unit begins and ends. The names of the functions and of the classes are JustSystems' (`.dynsym`),
  those of the files, the fields and the constants ours. `tango.cpp` and `cnvconst.cpp` have no code: their places are
  known, their names are guesses, the first one from the alphabetical order of the files around it.
- 30 tables, 130,425 B, are assets (`config/modules/atok12engine/assets.txt`): the words that the dictionary handles
  apart, the attached words of the standard and of the colloquial language, the kanji of each radical, the tables of
  the keys and of the romaji, and what a new dictionary begins with.
- `/* NOTE: bug: ... */` marks the defects of the original that have an effect.

Where to begin:

| file | what it explains |
|---|---|
| `atokengineattach.cpp` | the functions that a client calls, and in which order |
| `atokcepacket.h`, `clientconst.h` | the packet of a call: its arguments and its results, and their values |
| `atokopenparm.h` | the settings of a session |
| `cmanager.h`, above `class CManager` | a session: which file has what, from a key to the screen |
| `kanmtransproc.cpp`, `kantransmain.cpp` | the way of a key, and the function that it has in each state |
| `sepamain.cpp`, above `CAnalysis::sepamain()` | the analysis: how a reading is divided into phrases |
| `siji.cpp`, above `CSiji::Entry()` | how a word is chosen by what a pointing word ("this", "that") stands for |
| `kakuteiall.cpp`, above `ZenkakuteiProc()` | what happens when the user decides a text |
| `gakumain.cpp`, `cdecisionhistory.cpp` | what is learnt, and the history of the decided texts |
| `dicset.cpp`, `dicmanager.cpp`, `dicfile.cpp` | the dictionaries: a set of them, the manager, a file |

### `libocm`

The OCMs are the encrypted code modules of the OpenMG DRM. `player` gets them with `get_ocm_info`, the only function
of the library, and runs them in its SAL. `bn` links `libocm.so` without using it, so that `player.so`, which has no
`DT_NEEDED`, finds the symbol. The original was not stripped, so the names are Sony's. A seventh OCM, `LG_init.ocm`,
is loaded from a file.

| OCM | use in `player` |
|---|---|
| `drm` | content keys and usage status |
| `drm_reg` | none |
| `pdlcm` | check-out and check-in to portable devices |
| `renderer` | decrypting and decoding a track |
| `ripper` | encoding and encrypting a track |
| `drm_icv` | integrity check values |

### `player`

`player.so` was not stripped: it keeps `.symtab` (every static named) and `.mdebug`,
whose file descriptors give the source file, and so the unit, of every address range. Its `.text`: the Sony
player (`player.cpp`, `PlayControl.cpp`, the CD player `cdp_*.c`, the HDD player `hdp_*.c`, ripping, portable
devices), the OpenMG core (`tcore/`, `prod_tcore_1.3.1_020816`) with its `mqt` container library, Net MD and
the memory card (`nwwm/`, `vmc/`), the DRM wrappers (`tsalwrap/`), SAL, the snacc ASN.1 runtime and DES,
SQLite 2.7.2 (the units of bn, same flags), and the libgcc members of `top` plus the soft-float ones
(`src/modules/libgcc/fpbit_*.c`) and `__udivdi3`.

Its link differs from the other modules' (`config/modules/player/link.txt`): `DT_SONAME` `player.so.0`, the
version script `player.ver`, which exports only `Init`, `Exit` and `FuncTable` (the other globals keep a GOT
slot without a name in `.dynsym`; `tools/got_callees.py` names them from `.symtab`), and no strip. Since the
file keeps `.mdebug`, `.symtab` and `.strtab`, the original SHA1 also needs the original file names, working
directories, bindings and symbol order: `config/modules/player/unit_paths.txt` gives the names, and
`tools/srcpath.py` compiles those units in two steps, rewriting the line markers of the preprocessor's output
(`tools/fixtime.py --cwd` for the working directory). `tools/mdebug.py` compares two `.mdebug` file descriptor
by file descriptor. `hdp_playfunc.c` is compiled against the headers of the 2.2.19 kernel of PSBBN
(`ref/linux-2.2.19`).

All 2,470 functions match, every section is identical, and the linked `player.so` has the original SHA1
`10287cc8a7bc6b08b4312461c5418fd2c72e4b4d`. What is still open is in `docs/open-questions.md`.
