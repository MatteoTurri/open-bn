/*
 * CAnalysis: a free place for a candidate, and the syllables (onsetu) of a reading.
 */

#include "consthin.h"
#include "constnum.h"
#include "constflag.h"
#include "constatok.h"
#include "constlim.h"
#include "anltbl.h"
#include "canalysis.h"
#include "cconvertengine.h"
#include "kana.h"

/*
 * Returns the number of an empty candidate of the phrase. If there is none the shortest one is cleared for it, but
 * never `keep`.
 */
short CAnalysis::GetFreeKoho(short keep)
{
	short i;
	short shortest;
	short no;
	unsigned char len;

	shortest = i = kohoTop;
	len = koho[i].len;
	for (;;) {
		if (i >= kohoEnd) {
			if (shortest == keep)
				shortest++;
			koho[shortest].Clear();
			no = shortest;
			break;
		} else if (koho[i].state == 0) {
			koho[i].Clear();
			no = i;
			break;
		} else {
			if (koho[i].len < len && i != keep) {
				shortest = i;
				len = koho[i].len;
			}
			i++;
		}
	}
	return no;
}

/* Counts the syllables in a part of the reading. Its end counts as one more, unless the user is still typing. */
short CAnalysis::Onsetu(short pos, short len)
{
	short i;
	short num;
	short state;

	num = 0;
	for (i = 0; i < len; i++) {
		state = knspchk(pos + i);
		if (state == 0) {
			if (engine->paraMode != PARAMODE_STEP)
				num++;
		} else if (state == 1) {
			num++;
		}
	}
	return num;
}

/*
 * Whether a character begins a syllable: 1, or -1 for a small kana or a mark after another character; 0 = the end of
 * the reading. Also a small kana after a sign begins one, and the small "yu" after "si", "zi", "ki" and "ti".
 */
short CAnalysis::knspchk(short pos)
{
	short i;
	short state;
	unsigned char c;
	unsigned char prev;
	unsigned char prev2;

	state = 0;
	if (pos < yomiEnd) {
		prev = prev2 = 0;
		if (pos > 0)
			prev = yomi[pos - 1];
		if (pos > 1)
			prev2 = yomi[pos - 2];
		c = yomi[pos];
		for (i = 0; i < KSPTBL_MOJI_KOSU; i++) {
			if (c <= KspTbl_Moji[i])
				break;
		}
		if (i < KSPTBL_MOJI_KOSU && c == KspTbl_Moji[i]) {
			if (pos > 0) {
				if ((prev >= '!' && prev <= '/') || (prev >= ':' && prev <= '@')
				    || (prev >= '[' && prev <= '_') || (prev >= '{' && prev <= '~')
				    || (prev >= KANA_KUTEN && prev <= KANA_NAKATEN)) {
					state = 1;
				} else if (c == KANA_SMALL_YU) {
					if ((prev2 == KANA_SI && prev == KANA_DAKUTEN) || prev == KANA_SI
					    || prev == KANA_KI || prev == KANA_TI)
						state = 1;
					else
						state = -1;
				} else {
					state = -1;
				}
			} else {
				state = 1;
			}
		} else {
			for (i = 0; i < KSPTBL_KIGOU_KOSU; i++) {
				if (c <= KspTbl_Kigou[i])
					break;
			}
			if (i < KSPTBL_KIGOU_KOSU && c == KspTbl_Kigou[i] && pos > 0)
				state = -1;
			else
				state = 1;
		}
	}
	return state;
}
