# The scripts of bn

The pages of the interface are XML documents driven by scripts in the Small language
(`src/script/` is the host that runs them, `src/natives/` the functions they call). The
scripts ship compiled: `/opt0/bn/script/<path>.bnx`, each an AMX module (the bytecode of the
Small abstract machine) inside DNAS2 encryption. `src/bnx/<path>.sma` is the source of
each one, and the Small compiler turns it back into the original module byte for byte.

## Where the originals come from

The 227 `.bnx` are in the full archive of the PSBBN Definitive Patch v4.1.0
(`./__linux.4/bn/script/`), the archive `make link` and `make modules` already download; no
language pack carries them. `config/scripts.txt` lists them, one row per script: the path
under `/opt0/bn/script/`, the sha1 of the `.bnx`, and the sha1 and size of the module it
carries (what bn's own verifier gives back from it). The gate needs only these two values, not
the originals: the repository has no decryption of its own for the scripts, and none of their
bytes.

## The compiler

Small 2.1.0 of ITB CompuPhase (2002), rebuilt from source by `make small` into
`docker/toolchain/small/sc` (`docker/small/README.md`: where the sources come from, the build,
the one patch, without which six of the scripts do not rebuild). Every script of `/opt0/bn`
carries AMX version 6, which 2.1.0 writes and 2.2.0 does not reproduce (it sets the nochecks
flag); 2.4 writes another file format.

The options are the same for every script: `sc -d0 -t0 -\ -C+ -P+ -;+`. `-d0`: the scripts
have no `line` opcodes, which 2.1.0 already emits at `-d1`. `-C+`: compact encoding. `-P+`:
strings packed by default. `-;+`: semicolons required. `-\`: `\` as the escape character. The
stack size is in each source (`#pragma dynamic`), because `-S` takes no less than 65 cells.
`-i` names the include files the scripts share (below).

## The gate

`tools/scriptcheck.py` compiles every row of `config/scripts.txt` into
`build/scripts/<path>.amx` and compares it with the sha1 and size of the original module. It
fails on a module that differs, a source that does not compile, a row without its source and a
source without its row. It is a step of `make check` (full runs, not `UNITS=`); `make scripts`
runs it alone (`ARGS=game/game` for one script, `ARGS=-v` for one line each). It checks the
scripts of the network channels too (below).

## The sources

They were recovered from the modules, so only what a module keeps has its original name: the
public functions and variables, the natives and the operators of `float.inc`. Every other name
(functions, globals, parameters, locals, labels, constants, the parameters of the natives and
the include files of the helpers) was chosen after reading the code, following section 8 of
`docs/code-conventions.md`; renaming one leaves the module unchanged, since `-d0` keeps no
symbol that is not public.

`TAG` keeps the name the scripts of a Hudson channel give to the same function.

Each source starts with the path of its module and the options; the `-iinclude` there is
relative to `src/bnx/` (the gate passes the full path). The scripts share include files, in
`src/bnx/include/`:

- `core.inc` and `float.inc`: the include files of the Small toolkit of 2003 (version 2.2.0),
  unchanged; `core.inc` is by ITB CompuPhase, `float.inc` by Artran Inc. and Greg Garner
  (`smallkit-license.txt`: the license of the toolkit). The stock operators of `float.inc` are
  compiled where a script includes it, after its first helper functions.
- `bn.inc`: the natives of bn, one prototype for all the scripts. Where bn's own
  implementation of a native is known (`src/natives/`), the parameters that are floats and the
  ones that take an address come from it; elsewhere from the calls of the scripts. `printf`,
  `sprintf`, `SystemCommand`, `SetOptionI` and `SetOptionF` are variadic, as their calls show.
  It also declares the constants of their arguments (pad bits, animation curves, system
  parameters, disc types, blend modes, resource textures, ...).
- `<library>.inc` (`mailer.inc`, `edclient.inc`, `movie.inc`, `photo.inc`, ...): the natives of
  a library, under its `#pragma library`, in the order of the FuncTable of
  `/opt0/bn/modules/<library>.so` (`player.so` comes with the language pack,
  `docs/modules.md`). The mailer's natives are all variadic; `mailer.inc` also has the
  constants its scripts share (folders, message states, the screens and modes the pages pass to
  each other), `player.inc` the numbers of the player commands.
- `stdmenu.inc`, `infomenu.inc`, `genmenu.inc`, `scroll.inc`, `devimage.inc`, `moviedb.inc`,
  `musicdb.inc`, `gamedb.inc`, `photodb.inc`, `topmenu.inc`, `edpage.inc`, `browser.inc`: only
  constants, the interface between the scripts that include them (the results of the option and
  information menus, the modes of `parts/general_menu`, the scroll modes of the items on a curve
  and the messages they follow, the images of `device_image`, the movie database, the albums of
  the music pages, the game database, the album modes and the photo database, the scripts of the
  top menu, the pages of the edclient and the fields and requests they send to its server, the
  file browser). A declaration compiles to no code, so these files can go anywhere before the
  first use.
- `wait.inc`, `tag.inc`, `imgsync.inc`, `button.inc`, `text.inc`, `wndvar.inc`, `sound.inc`,
  `dialog.inc`, `xmlsync.inc`, `imgdec.inc`, `sysconf.inc`, `misc.inc`, `dom.inc`,
  `string.inc`, `disc.inc`, `focus.inc`, `pfs.inc`, `layout.inc`, `background.inc`,
  `bgmode.inc`, `fileop.inc`, `validate.inc`, `card.inc`, `date.inc`, `title.inc`: helper
  functions the scripts share (the wait by frames, `TAG`, image and XML loaders, DOM lookups,
  focus and message helpers, ...). A script compiles the ones it calls,
  as one block per file where it includes it; a function the scripts compile with different
  code, or only after their own functions, is a copy of the script.
- `mailsync.inc`, `mailline.inc`, `playerctl.inc`, `topisp.inc`, `edsreq.inc`, `edsid.inc`,
  `edsid2.inc`, `photodate.inc`, `photousb.inc`: helpers that call the natives of a library.

A global that two include files use, or that a script uses before the file that has it, is
declared under `#if !defined` wherever it is needed first. The scripts include `<core>`, `<bn>`
and `<float>` in the same order, and the files whose functions they only need declared (not
compiled) at their end.

The library files are what the tables of the modules ask for. A module keeps, for each library,
how many calls the compiler read to its natives, also in the functions it then leaves out: the
helpers of a library file a script includes and does not use. Every script that loads the mailer
library, for instance, includes `mailsync.inc` (six helpers that wait for the mailer, twelve
calls) and misses exactly the calls of the helpers it does not compile. A script whose last
`#pragma library` stays open (`utility/dbconvert`, `system/download`, `photo/photo_grid` and
three of `movie/`) declares that library itself (`download`, `moviedata` and `dbconvert` have no
file of their own in `include/` for this reason) and counts under it every native call of its
source, read again in the second pass: these include whole helper files they do not use (at
their end) until the count is reached. That grouping of the helpers into files is the one
reconstruction the bytes do not settle alone.

Eight scripts (the focus and browser parts, `utility/menu/clock`) declare their natives
themselves and include none of the shared files but the constants of `browser.inc`: with the
shared prototypes their calls would not compile to the same code. Three more
(`edclient/agreement`, `photo/photo`, `photo/usb_process`) include the natives but keep their
own copies of the helpers, which the shared files give with other code.

The strings keep the bytes of the original; the Japanese text is UTF-8. The floats are written
as decimals that the compiler turns back into the same bits.

An `assert` (four scripts) has no code: without run-time checks (`-d0`) the compiler drops it,
but a native called there still takes its place in the table of natives
(`assert IsValidObject(obj)`), and a user-defined operator used there is still compiled.

## The network channels

The channels of the menu are pages and scripts that `bn` loads from the server of each company, so
they are not on the disc. Their scripts run on the same host with the same natives, and
`src/channels/<channel>/<path>.sma` is the source of `<path>.bnx` of the server.
`config/channels.txt` lists them, with the address of each channel, in the columns of
`config/scripts.txt` plus one with the version of the library and, for some, `-d1`;
`make scripts ARGS=channels/<channel>` checks the ones of a channel. Where the servers have the same
file twice, or one of `bn`, only one row has the source and the other says which
(`= capcom/amx/info`, `= bn/utility/browser_infomenu`). When more than one version of a channel is
left, each has a folder with its date, which is not in the path of the server. As for the scripts of
`bn`, the repository has only the sources: no page, image, sound or `.bnx`.

- `ea`: EA Channel, 17 scripts, one for each kind of page: the opening, the menu, the pages of the
  games, the slides, the catalog, the interviews and the notices, and `bg`, the window behind them,
  which plays the music. `ea/include/image.inc` has the functions that load an image; most scripts
  have a copy of their own, which is a little older.
- `capcom`: CAPCOM, 8 scripts, one of them twice on the server. `top` and `pickup` are menus, `info`
  a notice in a window, `pagemgr` a document that loads each page with a script of its own (`pages`),
  and `bg` and `bgnew` the window behind them. The pages are elements with a number (`image_0`,
  `text_0`, `menu_0`), which `capcom/include/` reads.
- `biglobe`: the BIGLOBE portal, 10 scripts, one of them the same file as CAPCOM's `info`. `index` is
  a text and a button; the parts are scripts of their own in `gui/` (the page does not use `gwindow`
  and `logodsp`) and answer to messages of four letters (`FRST`, `FADE`, `FOCS`, `PUSH`).
- `sonet`: So-net, 9 scripts, one of them (`B04_01`) the same module as another. `A00_01` is the
  first page and that of three sections, a ring with the items of the page; `B01_01` is all the
  others, a menu with the details of the item, in panels that slide in. The ring is a list
  (`parts/menu`, `include/listsys.inc`), with functions that `src/bnx/parts/general_menu.sma` has
  too and whose names are from there, and its items (`parts/menu_item`, `include/listitem.inc`).
- `konami`: KONAMI, 15 scripts, in two versions of the same pages: `2003-04/`, whose page has its
  last update on 28 April 2003, and `2003-09/`, with pages of 24 September 2003 and 9 January 2004.
  `konami` is the first page: it plays the music and starts `front` (the logo and the frame of the
  texts), `dispbg` (five bands that turn, behind them) and `menu` (all the menus and the questions);
  `thumb` is a picture in the frame. In `2003-09/` `konami` and `menu` are files of their own, and
  the others include those of `2003-04/`, with a few lines that `KIT` chooses. No page has
  `dialog/dialog_yesno`, a question made of the objects that the page describes, with its library in
  `include/dialog/`. `mascot/mascot` should be the mascot of the page of September, but both
  versions have there a page of the file browser of `bn`.
- `bandai`: Bandai, 15 scripts, in two versions that the server has in folders of its own. `main` only
  opens the window behind the page, whose script does everything. `bg/bg` is the window of 2002, rings
  of triangles in front of a sky with the color of the hour; the parts of its texts are in `common/`,
  where the `_dec2002` ones are older and no page uses them. `ground/bgv2` is the window of 2003, menus
  made of cubes, which opens `text_page1` (a text) and `text_page2` (a game, with its screenshots).
- `bbguide`: PlayStation BB Guide, 14 scripts of Sony's: the guide on the disc (`src/bnx/guide/`) as
  a channel, in a version of its own. `main` is the first page; `menu`, `qa` and `text_nofocus` are
  the three kinds of page (a list of links, questions and answers, text with images), `dialogbox` is
  a box over them and `ground/bg` the window behind, with a ring of planes for each item of the
  first page. The functions that each page of the disc has a copy of are in `include/`, most of them
  in `textarea.inc`, the text that scrolls. Four scripts are files of `bn`; no page that is left
  uses them.
- `psnow`: PlayStation Now, 17 scripts of Sony's. `main` is the first page, with the opening
  (`include/opening_logo.inc`). It and the other menus (`information`, `accessory`, `software`,
  `nowhot`, `comsoon`, `genre`) are a ring of items that turns, `include/ring_menu.inc`: a script of
  its own that takes orders from the page. `hot` is the page of a title, a crystal with three
  buttons, and `link_00` to `link_02` are what they open; `acs` is the list of the accessories, and
  `whatsnew`, `aboutpsn` and `support` are pages of text. `bg` is the window behind them all, which
  takes the orders of `include/background.inc`.
- `scej`: SCEJ ch., 12 scripts of Sony's, two of them the same files as others, in the versions of its
  two servers. Of the first one, in `2003-07/`, the first page (`amx/top`) and its question are left;
  the window behind it and its focus are lost. `moved/` is what that server had in the end, a notice
  that the channel has moved. The second server is `2004-07/`: `scej` is the first page, channels with
  their items that move as `main.xml` says. `include/menu.inc` keeps the tree of the items and, for
  each one, the places of all the others when it is the current one, in a heap that is an array
  (`include/exheap.inc`), and `include/image_queue.inc` loads the images one at a time.
  `schedule/schedule` is the list of the titles, `psxinfo` a page of text, `top/topbg_normal` the dots
  behind the first page, and `mingol/` the pages of the golf games with their window (`bg3f`), which
  are still those of 2003. `mingol/xml/amx/abst_text` is missing: a third of the file of the server is
  lost.
- `namco`: Namco, 53 scripts, five of them the same files as others, as the channel was in January
  2005. `namco` is the first page: its menus are rings of images on cubes, one inside the other, with a
  character next to them (`set_chara`) and an opening (`namco_ch_opening`). `top_extra/` has another
  opening and something that flies for the days of each season, and `gallery/` a theater to see them
  again. The games have pages of their own: `motogp/`, `yumeria/`, `venus/` (Venus & Braves: menus, a
  fortune teller and the downloads, for which `include/venus_server.inc` asks the server for a place)
  and `nina/` (Death by Degrees: buttons that turn and grow until they are the page). `common/` has the
  window of the questions and the focus, from the same samples as Bandai's. `ikuneko/` is a game with a
  server of its own: `attract` is its first page (logo, title and a story), `portal` the pages of the
  players, which are windows, lists and texts that the page describes, and `bg` the window behind them,
  which has the images, the music, the voices and the stories: scenes written in the page, with a time
  for each element. Their parts are in `include/ikuneko*.inc`. Not here yet: `xeno/xeno_menu`,
  `tales/toe/toe_geo` and `toe_chara_dtl`, `top_extra/fall/fall_fly`, and `namco` and `set_chara` as
  they were in November 2003. The files of `top_extra`, `R/R_menu`, `venus/networkmode/list`,
  `tales/toe/toe_prod` and the three scripts of `taiko/` are damaged.

### The library

The companies wrote their scripts with a library of Sony's, `src/channels/include/`: a script includes
`bn.inc`, which includes the other files (natives, constants and the helpers that every channel shares,
`wait_xml_load`, `get_tag_attr`, `copy_string`, ...) and gives the script its stack of 1280 cells.
`common/`, which EA and KONAMI use, is from the samples of Sony: the window behind the page and the help
of the buttons. `bbml/download.inc` starts a download and `escape.inc` writes a string as a part of a
URL. A channel has its own include files in `src/channels/<channel>/include/`, looked up before the
library and `src/bnx/include/` (`core.inc`, `float.inc`).

The modules compiled with `-d1` hold the number of the file and the line of every statement, and they
agree across the companies: that gives the number of files, their order and the place of each helper. The
names of the files are the original ones, which a script of another channel has in its symbols, but for
`bn.inc` (theirs is `all.inc`), `float_old.inc` (`float.inc`), `model.inc`, `msgbox.inc` and
`wnd_var.inc`. What the files without a helper hold (`console.inc`, `list.inc`, `math.inc`, `window.inc`,
`his.inc`, ...) is ours, by their names.

There are several versions of the library, told apart by those lines and by the parameters of some
natives. `KIT` is the number of ours; `config/channels.txt` gives it for each script and
`tools/scriptcheck.py` passes it to the compiler as a constant. The scripts here use 1 to 9.
`WITH_WND_VAR`, which eight scripts of Namco define, puts `wnd_var.inc`, the variables that the scripts
of a window share, in the place of `old_0.inc`. Version 6a and the helpers that none of these scripts
calls are for channels that are not here yet: `make check` does not cover them.

| KIT | line of `TAG` | natives (main differences) | AMX version | compiler |
|---|---|---|---|---|
| 1 | 224 | as 5; the TM2 images with functions of their own | 4, file format 5 | `sc18` |
| 2 | 225 | as 5 | 4, file format 5 | `sc18` |
| 3 | 230 | as 5 | 4, file format 5 | `sc18` |
| 4 | 226 | as 5 | 4, file format 5 | `sc18` |
| 5 | 233 | as 7; no lists of tags (`{Float,_}`), which the compiler does not have; `GetColor` with an optional alpha | 4, file format 5 | `sc18` |
| 6a | 232 | as 5 | 4, file format 5 | `sc18` |
| 6 | 222 | as 5 | 4, file format 5 | `sc18` |
| 7 | 222 | `PadState` with 4 parameters, `SetTexture` and `SetOptionP` with 3 | 6 | `sc` |
| 8 | 551 | one parameter more in each; `GetColor` with an optional alpha again | 4 | `sc4` (`docker/small/README.md`) |
| 9 | 551 | one parameter more in each; `date` and `time` with the UTC one too | 6 | `sc` |

6a is an earlier 6, with the constant `KIT6A` next to `KIT=6`. `float_old.inc` is the `float.inc` of the
toolkit before the one in `src/bnx/include/`, with fewer comments and a mark of ours; versions 1 to 5, 6a
and 9 have it.

### The lines

Our sources have other comments than the originals, so in a `-d1` module they would fall on other lines. A
mark above a function gives the line of its first statement (`/* @line 24 */`), and `tools/scriptlines.py`
lays the files out on those lines before the compiler reads them, without the parts of the other versions.
Its header describes the marks. Inside a function every line is where the module has it.
