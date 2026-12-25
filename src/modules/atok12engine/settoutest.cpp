/*
 * CAnalysis: the prefix (settogo) before a word. When no word begins where the phrase does, the reading of a prefix is
 * looked for there, and the word after it.
 */

#include "consthin.h"
#include "constnum.h"
#include "constflag.h"
#include "constatok.h"
#include "constlim.h"
#include "anltbl.h"
#include "canalysis.h"
#include "mstrlen.h"

/* Looks for a prefix. Returns 1 if there is one: the words are to be searched again, after it. */
int CAnalysis::SettouTest()
{
	register short len;

	if (!affixed && answers[answerNum - 1].kakari != KAKARI_SUUSI) {
		/*
		 * NOTE: bug: affix stays set if the prefix does not reach beyond the first division: JosusiTest() then
		 * refuses the numerals alone.
		 */
		if ((affix = Settou()) > 0) {
			len = ToYomiLn[affix - 1];
			if (len < readLenMax /* redundant as written */
			    && (answerNum == 1 || answers[0].len < (unsigned char)(answers[answerNum - 1].len + len))) {
				readLen = len;
				dicEnd = 0;
				readCount = 0;
				affixed++;
				return 1;
			}
		} else {
			affix = 0;
		}
	}
	return 0;
}

/* Returns the prefix at the beginning of the phrase, SETTOGO_*, or -1 if there is none. */
short CAnalysis::Settou()
{
	register short no;

	dicYomiStart = dicYomiEnd = answerPos + start;
	no = 1; /* redundant as written */
	for (;; dicYomiEnd++) {
		if (dicYomiEnd + 1 >= yomiEnd) {
			no = -1;
			break;
		}
		if ((no = SettouCheck()) != 0)
			break;
	}
	return no;
}

/* The same for the reading from dicYomiStart to dicYomiEnd; 0 = it is only the beginning of a prefix. */
short CAnalysis::SettouCheck()
{
	unsigned char str[DIC_YOMI_SIZE];
	register short i;
	register int result;

	i = dicYomiEnd + 1 - dicYomiStart;
	copynum(i, yomi + dicYomiStart, str);
	str[i] = 0;
	for (i = 0; i < SETTOGO_KOSU; i++) {
		result = ystrcmp(str, ToTable[i]);
		if (result > 0)
			return i + 1;
		else if (result == 0)
			return 0;
	}
	return -1;
}

/* Which characters from dicYomiStart to dicYomiEnd have an attribute (YOMI_*): ATRCHK_*. */
short CAnalysis::AtrCheck(unsigned char attr)
{
	register short result;
	register short i;

	result = 0;
	for (i = dicYomiStart; i < dicYomiEnd + 1; i++) {
		if (yomiAttr[i] & attr) {
			if (result == ATRCHK_NONE || result == ATRCHK_HEAD) {
				result = ATRCHK_MIXED;
				break;
			} else {
				result = ATRCHK_ALL;
			}
		} else {
			if (result == ATRCHK_ALL || result == ATRCHK_HEAD)
				result = ATRCHK_HEAD;
			else
				result = ATRCHK_NONE;
		}
	}
	return result;
}

/* Nothing calls it. */
void CAnalysis::TanbunHen(KHTBL *kh)
{}

/* Whether the phrase of the candidate, with the word of findHyoki, is not too long: 1 or -1. */
int CAnalysis::MaxTest(short no)
{
	if ((short)(koho[no].len - koho[no].partLen[KOHOPART_WORD]) + findHyokiLen > HYOKI_LEN_MAX)
		return -1;
	else
		return 1;
}
