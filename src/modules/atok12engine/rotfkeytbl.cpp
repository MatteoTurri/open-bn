/*
 * For each kind of input (ROTMODE_*, from 1 on), the function of the keys that goes to it. The key that goes to the
 * next kind skips those whose function the client has switched off.
 */

#include "consthin.h"
#include "funcno.h"
#include "mgrdata.h"

unsigned char InvRotFkeyTbl[4] = { FNO_TO_KANJI, FNO_TO_HAN, FNO_TO_KIGOU, FNO_TO_CODE };
