/*
 * tag_ROMAKANA: the work area where the letters of the reading are turned into kana again
 * (CConvertEngine::RomaKanaEx()).
 */

#ifndef ATOK12ENGINE_ROMAKANA_H
#define ATOK12ENGINE_ROMAKANA_H

#include "cconvertengine.h"

struct tag_ROMAKANA {
	unsigned char romajiAttr[ROMAJI_MAX + 1]; /* YOMI_* of each letter */
	unsigned char romajiState[ROMAJI_MAX + 1]; /* YOMISTATE_* of each letter */
	/* Where the letters of each character of the reading begin, or ROMAKANAPOS_NONE. */
	unsigned char yomiRomajiPos[READING_MAX + 1];
	unsigned char yomi[READING_MAX + 1];
	unsigned char yomiAttr[READING_MAX + 1];
	unsigned char yomiState[READING_MAX + 1];
};

#endif
