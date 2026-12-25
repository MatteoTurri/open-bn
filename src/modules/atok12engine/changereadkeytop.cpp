/*
 * CConvertEngine: the conversions between letters and kana, which are in CManager.
 */

#include "consthin.h"
#include "cconvertengine.h"
#include "cmanager.h"

short CConvertEngine::ChangeReadKeyTop(short mode, short len, short max, unsigned char *yomi, unsigned char *attr,
    unsigned char *state, short *dstLen, unsigned char *dstYomi, unsigned char *dstAttr, unsigned char *dstState)
{
	short dstStart;

	return manager->ChangeKanaReadSource(mode, len, 0, max, yomi, attr, state, dstLen, &dstStart, dstYomi, dstAttr,
	    dstState);
}

void CConvertEngine::RomaKanaEx(unsigned char *src, unsigned char *attr, unsigned char *state, short len,
    unsigned char *dst, unsigned char *dstAttr, unsigned char *dstState, short *dstLen, short *used,
    unsigned char *dstPos, unsigned char prev)
{
	int i;

	manager->RomKanEx(src, attr, state, len, dst, dstAttr, dstState, dstLen, used, dstPos);
	/* Some characters depend on the one before. */
	if (prev && *dstLen)
		dst[0] = manager->CharReplace(prev, dst[0]);
	for (i = 1; i < *dstLen; i++)
		dst[i] = manager->CharReplace(dst[i - 1], dst[i]);
}
