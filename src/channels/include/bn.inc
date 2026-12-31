// The library of the channels; KIT is its version, KIT6A an earlier 6 (docs/scripts.md)

#if defined _bn_included
	#endinput
#endif
#define _bn_included

#pragma dynamic 1280 // the stack, in cells; some scripts set another
#include <core>
#pragma rational Float
#include "console.inc"
#include "sys.inc"
#include "3d.inc"
#if KIT < 6 || defined KIT6A || KIT >= 9
#include "float_old.inc"
#else
#include <float>
#endif
#if KIT == 4 || KIT == 5 || defined KIT6A || KIT >= 9
/* @files 1 */ // long.inc, nothing is left of it
#endif
#include "img.inc"
#if KIT >= 8
#include "model.inc"
#endif
#include "list.inc"
#include "math.inc"
#include "message.inc"
#include "snd.inc"
#include "string.inc"
#include "time.inc"
#include "xml.inc"
#if KIT < 6 || KIT >= 9
#include "dom.inc"
#include "cdl.inc"
#else
#include "dom.inc" // again, xml.inc has it
#endif
#include "window.inc"
#include "skb.inc"
#if KIT >= 8 || defined WITH_MSGBOX
#include "msgbox.inc"
#endif
#include "his.inc"
#if defined WITH_WND_VAR // of Namco, it includes strutil.inc
#include "wnd_var.inc"
#else
#include "old_0.inc"
#endif
#if !defined NO_STRUTIL && !defined WITH_WND_VAR && !defined KIT6A // the last files, not in every version
#if KIT < 4
/* @files 1 */
#endif
#include "strutil.inc"
#endif
