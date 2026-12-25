# Open questions

What is not known, or was decided without proof from the binary. The code rebuilds the original byte
for byte (`make check`, `make link-cmp`); the points below are about the source behind those bytes. To-do
items for the code go here, not in comments (`docs/code-conventions.md`).

## Constructs accepted without a proof of their exact form

The rule for the source is that someone at Sony could plausibly have written it, for a reason. Twenty-one
functions reach their bytes only with a construct whose effect is visible in the binary but whose exact
form the binary cannot prove. Each one has a plausible reason, and each is open to a better form:

| function | file | construct | reason |
|---|---|---|---|
| `ExtJacket` | `src/install/tryinstaller.cpp` | `JACKET_CHECK(e)`, a `goto out` on a negative result | the only call whose negative error is propagated as is |
| `GetUntil` | `src/xml/xml_utf8stream.cpp` | `XML_TRACE` of the marker, empty in the release build | a debug trace |
| `dnas2_archive_profile_load` | `src/dnas/archive/profile.c` | `DNAS2_TRACE` of the record length, and a second read of `h->len` (the second read is in the binary) | a debug trace |
| `amxFormatSpec` (`static_00517270`) | `src/natives/natives_str.cpp` | `BN_TRACE`/`BN_TRACE_FMT` of `src/natives/bntrace.h` | debug traces of the Small natives |
| `n_domGetData` (`static_004F24E8`) | `src/natives/natives_dom.cpp` | `BN_TRACE` | as above |
| `getproperty` | `src/fs/thfileoperation.cpp` | `THFO_ASSERT`, a release assert that only type-checks its expression | checks on names read from memory cards |
| `fo_svfolder_copy` | `src/fs/thfileoperation.cpp` | `THFO_ASSERT` | as above |
| `TocRead` (`static_5FFF23A0`) | `src/modules/player/cdp_tocread.c` | an empty `CDP_DPRINTF` under a test of the volatile `stats.toc_count` | a debug trace |
| `hdpBasicCommandDivision` (`static_5FFF94C8`) | `src/modules/player/hdp_playfunc.c` | `FILE *fp[2]` with only `fp[0]` used | an array left from an older version |
| `netmd_co_init` (`static_600232E0`) | `src/modules/player/tcore/netmd_co.c` | a dead `if` that assigns `result` and `total` | a leftover check |
| `getMsaEKB` (`static_6006DCC8`) | `src/modules/player/tcore/qt/utils/ekb.c` | `end = sig->sig_size;` overwritten at once | a first assignment left when the sum was added |
| `mqt_conv_enc_at3_to_mqt` (`static_60008ED8`) | `src/modules/player/tcore/tc_import_mqt.c` | `size = 4;` restated before a reuse | the size of the 32-bit writes restated |
| `hdpFileRead` (`static_5FFFCBE0`) | `src/modules/player/hdp_playthread.c` | the favorites color restated at the end of the function | a leftover after a removed change |
| `StatusControl` (`static_5FFF0E48`) | `src/modules/player/cdp_playthread.c` | a toc byte read for an empty `CDP_DPRINTF` before `GetTimeFlag = 0;` | a debug trace |
| `i_conv_cert` | `src/modules/player/tcore/ri_mqt_params.c` | a dead store `n_cert = I_ALIGN4(sz);` (seen only in the line labels) | a leftover |
| `ScanPD` (`static_5FFFFD90`) | `src/modules/player/libusbpd.c` | `int err = 0;` never set, tested in the scan loop | a check left after its setter was removed |
| `mqtFGetMediaData` (`static_60054310`) | `src/modules/player/tcore/qt/mqt_parse.c` | `int retry = 0;` never set, and a dead `size = 0;` | a retry left after its setter was removed |
| `install_movie` (`static_5FFEF7E8`) | `src/modules/download/download_local.cpp` | `DL_TRACE(dst)` in the free-name loop, and `db` created at its first use | a debug trace of each name tried |
| `install_photo` (`static_5FFF3B38`) | `src/modules/download/download_local.cpp` | a `DL_ASSERT` on a time stamp at the start of `if (created)` | a release-build check that the stamp fits |
| `data_load` | `src/fs/thloadicon.cpp` | `thScopeGuard` (`src/thread/thscopeguard.h`), a local guard object | a scope guard |
| `decode` | `src/image/thimagedecoder.cpp` | `thScopeGuard` | as above |

## A position that only the result decides

`src/app/bnexec.cpp` includes `thread/thposixthread.h` near the end of the file, right before the
native table. With the include at the top, the inline constructor of `thPosixThread` is compiled before
`n_err10030`, and that function swaps `s7` and `s8`. Nothing in the original says where the include was,
and the dependence of `n_err10030` on what was compiled before it is not explained. Hypothesis: gcc's
cse hashes depend on pointer values, so the allocation could even depend on the host that runs the
compiler. A change to the headers that `bnexec.cpp` includes can break this function.

## Layout choices the binary does not decide

- Objects that are never referenced but occupy their place: `s_cdName[16]` of
  `src/app/bncdsearch.cpp` (16 bytes of `.bss` that the code never touches) and `g_appTabLock` of
  `src/app/bnapp.cpp`. Name and type are guesses.
- The objects merged with `ld -r` before the link (`config/relink_partial_r.txt`): the original's
  `.fini` proves that some group was, not which one (the Chloe files are used).
- The debug print of `src/app/biff.cpp` behind `if (BIFF_DEBUG)`: the binary has the instance of
  `operator<<` it needs, but no caller of it; the form of the switch is a guess.
- Single-file flags that were not checked against the physical-evidence rule of `docs/compiler.md`
  (section 3): `-fno-strength-reduce` of `src/gfx/bt2ipu.cpp`, `-fno-builtin` of `src/ime/textimsub.c`,
  `src/lib/scepfsd.c` and `src/natives/natives_img.cpp`, `-mmemcpy` of `src/ime/skbmain.c`.

## Names

- Many locals, parameters, globals and fields still have names from the decompilation. Every name should
  say what the thing is or does; the names of functions we chose (statics without a name in the binary,
  helpers) need checking against their body, callers and tables. Names that come from the binary
  (`.dynsym`, the native tables, mangled names) stay.
- 41 distinct `unk_XX` fields remain in the folders of bn and 157 in `src/modules/`, 86 of them in
  `atok12engine`: their meaning is not known.
- DNAS2 data whose role is not known: `dnas2_dec_a_keys` and `dnas2_dec_b_keys` (`auth/slots.c`,
  `content/slots.c`: keys of the two slot decoders, with no other visible difference between them),
  `dnas2_blk_marker` (`content/blocks.c`: 32 bytes compared with the block at `+0xFC80`) and
  `dnas2_keyslots` (`content/keyload.c`).

## The player module

- The ioctl requests of the PS2 CD/DVD, GS, remote, USB storage and sound drivers that the kit does not define
  are named after their use (`src/lib/ps2dev_ext.h`, `cdp_common.h`, ...): their real names are not known.
- `SeekTrack` (`cdp_daread.c`) reports a seek error when the stream ioctl returns 0, its success value.
- `HDP_COMMON.playMode` holds a repeat mode (0 to 2) but `PLAYER_SET_PREFS` writes 4 for shuffle.
- `HDP_CMD_CHECKOUT_TEST` (`hdp_playfunc.c`) reads database row `command.param - 1` on every turn instead of
  row `i`; probably a defect, not verified enough for a `NOTE: bug:` marker.
- The `unk_XX` fields of the players and of the OpenMG check-out, some Net MD AV/C codes (`AVC.c`) and parts
  of the Falcon protocol (`nwwm.c`) keep numbers whose meaning neither the code nor the standards give.

## The DNAS client

- The status codes of `sceDNAS2GetStatus` (`SCE_DNAS2_STATUS_*` in `src/dnas/scednas2.h`) are named after the code
  that sets them; nothing sets 0 or 1.
- `SCE_DNAS1_PURPOSE_NET_START` and `SCE_DNAS1_PURPOSE_RECORD` are checked by `dnas1core.c` and set by nothing in
  bn: the first is named after the packets of the network games, the second after the message it sends.
- Of the verdicts of an authentication (`auth_result`, `reg_result`, `inst_result`) only the values that the core
  thread sets itself are known.
- `DNAS2DownloadReq.last_date` is named after its accessors; its only caller clears it.

## The ispconf module

- `__get_error`: what the server's error pages -80 and -82 mean is not known, and the `case -83` of the source
  is a guess (any value below -82 compiles the same).
- `_channel_path` is never read: a leftover of the 0.10 build, which downloaded the channels there.

## The edclient module

- The forms of some macros and loops in `src/modules/edclient/dnas/` (`randomize` and `MAKE_BODY_KEY` in `kakin.c`,
  the block macros of `sha1.c`, the repeated output loop of `des.c`) are the ones that match: the binary does not
  prove them.
- `NUMBER_OF` (`edclient.cpp`) multiplies the two sizes in place of dividing them. The binary has only the bound it
  gives (48 for three paths); the macro is an inference.
- `_tag_cmd` (`edsystem/edfields.c`) gives the services of a list 9 fields, but their table has 8: the ninth
  is the first entry of the next table. Whether a field was removed is not known.

## The dbconvert module

- `InsertRecords` (`src/modules/dbconvert/dbconvert.cpp`) matches only with `progress.record++` in the header of
  the `for` and one `j` for the two loops over the columns.
- `conv_option` has one flag, always 0 here, named after its effect. The `unk_04` of `conv_option` and of
  `conv_progress` are only ever set to 0; code that reads them would name them.

## The mailer module

- `PfsConvUri` (`src/modules/mailer/pfs.cpp`) needs the same `DeviceFormatter` as `mountMovie` of the movie module.
  With a plain `char device[64]` only the stack slots of the two `file:` temporaries move, and `PfsSync` and
  `PfsGetFreeByte`, in the same file, match only with the plain buffer: the original probably had it everywhere.
- `l_TrimRe` and `l_TrimFw` (`src/modules/mailer/mailer.cpp`) use `p` without setting it when the subject has no
  prefix. It works because the register of `p` still holds the text; a build that allocates registers in another
  way needs `p = text`.
- The natives that give the addresses or the date of a message and those that write one repeat their bodies
  through macros; as inline functions they do not match.

## The download module

- The include order and `ExtNone` give the original linkonce order, but other forms would give it too.
- `type_list_movie` has a third type, `MOVIE_CONTENT_REAL`, that the search never reaches: its extension
  seems dropped from `ext_list_movie`.
- The unused `static` buffers of the `precheck_*` functions: the `.bss` proves their size, not their owners.
- The `DL_ERR_*` codes (`src/modules/download/download.h`) skip -51001, -51004, -51015 and -51016.

## Chloe

`docs/dnas.md` describes both stages and the reboot path. Open:

- The two encrypted blobs are copied from the original. Decompiling them and having the build encrypt them
  would need the encoders of all four layers of stage 2.
- The `kpatch` program inside the loader and its IRX module are not decompiled.

## VU microcode

The two VU1 programs that `gm_graph::Init` loads (`gm_vu1_prog0`/`1`, 31,648 B) are assets included from
`assets/`. They were produced by the VU assembler (`dvp-as`), not by gcc. Open: whether to write them as
VU source and assemble them in the build, which needs a VU assembler in the toolchain, or keep them as
assets. Likewise the ATOK IME tables (hex-digit strings in `.data`) are treated as an asset; that choice
can be revisited.
