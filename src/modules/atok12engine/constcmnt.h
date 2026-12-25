/*
 * Constants of the comments shown by the analysis, and the kinds of comments (tagCMNTGET::id).
 */

#ifndef ATOK12ENGINE_CONSTCMNT_H
#define ATOK12ENGINE_CONSTCMNT_H

#include "cmntget.h"

const short CMNT_NONE = 0;
/* The comments of the dictionaries, from the first kind to the last. */
const short CMNT_SYSTEM_FIRST = 1;
const short CMNT_SYSTEM_LAST = 5;
const short CMNT_WRONG_KANA = 1;
const short CMNT_KYOYOU_KANA = 2; /* not the first choice of the official rules (kyoyou = allowed) */
const short CMNT_REKISI_KANA = 3; /* the historical spelling (rekisi) */
const short CMNT_SYOUHYOU = 4;    /* a trademark */
const short CMNT_GOYOU = 5;       /* a wrong word */
/* The comments that the user writes. */
const short CMNT_USER = 0xFF;

inline int bIsUserCmnt(unsigned short id)
{
	return id == CMNT_USER;
}

inline int bIsSystemCmnt(unsigned short id)
{
	return id >= CMNT_SYSTEM_FIRST && id <= CMNT_SYSTEM_LAST;
}

inline int bChkCmntID(unsigned short id)
{
	return bIsUserCmnt(id) || bIsSystemCmnt(id);
}

#endif
