/*
 * CAnalysis: the word for a part of the reading, from the dictionaries or, if they have none, a numeral, a sign or what
 * was typed as it is; and whether its parts of speech are those that are looked for.
 */

#include "consthin.h"
#include "constnum.h"
#include "constflag.h"
#include "constatok.h"
#include "constlim.h"
#include "anltbl.h"
#include "canalysis.h"
#include "cconvertengine.h"
#include "hinsianl.h"
#include "kana.h"
#include "mstrlen.h"

/*
 * Looks for a word that takes the characters from top to end, counted from the start of the analysis or, with
 * relative = 1, from that of the phrase; dicGetCall (DICCALL_*) says what is wanted of it. Returns 1 = there is one,
 * 0 = only longer readings begin so, -1 = there is none.
 */
short CAnalysis::ReadDic(short top, short end, short relative)
{
	register short result;
	register short i;
	short len;
	unsigned char c;

	dicYomiStart = start + top;
	dicYomiEnd = start + end;
	findHyokiNo &= HYOKINO_MASK;
	if (relative == 1) {
		dicYomiStart += answerPos;
		dicYomiEnd += answerPos;
	}
	if ((result = KoteiMake()) != 0)
		goto end;
	for (i = dicYomiStart, len = 0; i < dicYomiEnd + 1; i++, len++)
		findYomi[len] = yomi[i];
	findYomi[len] = 0;
	if (start == 0 && readStart == 0 && readCount == 1 && dicGetCall == DICCALL_HINSI)
		CheckDic();
	if (dicGetCall == DICCALL_HINSI)
		suusiCount = 0;
	if (len > DICYOMI_MAX)
		result = -1;
	else
		result = DicGet();

	/* A numeral. */
	if ((dicGetCall == DICCALL_HINSI && suusiResult != -1 && dicYomiStart >= engine->komagireLen)
	    || (result <= 0
	        && (dicGetCall == DICCALL_TANGO || dicGetCall == DICCALL_BUN_FIRST
	            || dicGetCall == DICCALL_BUN_NEXT))) {
		if ((dicGetCall == DICCALL_TANGO || dicGetCall == DICCALL_BUN_FIRST || dicGetCall == DICCALL_BUN_NEXT)
		    && !(findHinsiMask[HINPOS_MEISHI] & ANLHIN_SUSHI))
			; /* a numeral is not wanted */
		else if ((suusiResult = SuusiHenkan()) == 1)
			result = 1;
		else if (suusiResult == 0 && result < 0)
			result = 0;
	}

	/* One character that no dictionary has: a close bracket or another sign. */
	if (result <= 0
	    && (dicGetCall == DICCALL_HINSI || dicGetCall == DICCALL_TANGO || dicGetCall == DICCALL_HYOKI
	        || dicGetCall == DICCALL_BUN_FIRST)
	    && dicYomiStart == dicYomiEnd) {
		c = yomi[dicYomiStart];
		for (i = 0; i < sizeof(MigiTbl); i++) {
			if (c <= MigiTbl[i])
				break;
		}
		if (i < sizeof(MigiTbl) && c == MigiTbl[i]) {
			if (dicGetCall == DICCALL_HINSI) {
				dicHinsi[HINPOS_MEISHI] = ANLHIN_SETSUBIGO | ANLHIN_JOSUSHI;
				result = 1;
			} else if (dicGetCall == DICCALL_TANGO || dicGetCall == DICCALL_HYOKI
			    || dicGetCall == DICCALL_BUN_FIRST) { /* redundant as written */
				KakkoMake(HINTBL_KAKKO);
				result = dicGetCall != DICCALL_BUN_FIRST ? HinMatch() : 1;
			}
		} else if ((c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z') || (c >= 'a' && c < 'z')
		    || (c >= KANA_WO && c <= KANA_HANDAKUTEN) || c == ' ') { /* NOTE: bug: `z` is taken for a sign */
			; /* it is not a sign */
		} else if (dicGetCall == DICCALL_HINSI) {
			dicHinsi[HINPOS_FUKUSHI] = ANLHIN_TANKANJI;
			result = 1;
		} else if (dicGetCall == DICCALL_TANGO || dicGetCall == DICCALL_HYOKI
		    || dicGetCall == DICCALL_BUN_FIRST) { /* redundant as written */
			KakkoMake(HINTBL_KIGOU);
			result = dicGetCall == DICCALL_TANGO ? HinMatch() : 1;
		}
		if (result > 0 && dicGetCall != DICCALL_HINSI)
			dicHinsi[HINPOS_APPINFO] = 0xFF; /* redundant as written: the word is in findHinsi */
	}
end:
	if (result > 0
	    && (dicGetCall == DICCALL_TANGO || dicGetCall == DICCALL_HYOKI || dicGetCall == DICCALL_BUN_FIRST
	        || dicGetCall == DICCALL_BUN_NEXT)) {
		if (findHinsi[NUM_04] & HINSI4_NO_DIC) {
			findHyokiNo |= HYOKINO_NO_TANGO;
			if (dicYomiStart < engine->komagireLen) { /* redundant as written */
			}
		}
	}
	return result;
}

/* Whether the word found has the parts of speech of findHinsiMask: 1 or -1. */
short CAnalysis::HinMatch()
{
	unsigned char hinsi[16];
	register short i;

	for (i = 0; i < HINSI_ANL_SIZE; i++)
		hinsi[i] = findHinsiMask[i] & findHinsi[i];
	/* They have one part of speech in common; a verb of five steps needs also the same row. */
	if ((hinsi[HINPOS_MEISHI] || hinsi[HINPOS_FUKUSHI] || hinsi[HINPOS_DOSHI])
	    && ((hinsi[HINPOS_DOSHI] & ANLHIN_GODAN && (hinsi[HINPOS_GODAN] || hinsi[HINPOS_GODAN2]))
	        || hinsi[HINPOS_MEISHI] || hinsi[HINPOS_FUKUSHI]
	        || (hinsi[HINPOS_DOSHI] && !(hinsi[HINPOS_DOSHI] & ANLHIN_GODAN)))) {
		/*
		 * From here on a bit of the mask says what is not good, or what the first attached word needs. Where
		 * the same bit has to be set in both, the test of findHinsiMask is redundant as written.
		 */
		if (findHinsiMask[NUM_06] & ANLHIN_WRONG_KANA && hinsi[NUM_06] & ANLHIN_WRONG_KANA)
			return -1;
		if (hinsi[NUM_06] & HINSI6_ALONE_BUNSETU && hinsi[NUM_06] & HINSI6_ALONE
		    && findHinsiMask[NUM_06] & HINSI6_ALONE_BUNSETU && findHinsiMask[NUM_06] & HINSI6_ALONE)
			return -1;
		else if (findHinsiMask[NUM_06] & HINSI6_ALONE_BUNSETU && hinsi[NUM_06] & HINSI6_ALONE_BUNSETU
		    && !(findHinsiMask[NUM_06] & HINSI6_ALONE))
			return -1;
		else if (findHinsiMask[NUM_06] & HINSI6_ALONE && hinsi[NUM_06] & HINSI6_ALONE)
			return -1;
		/* The byte of the rows, if it is not a verb of five steps, says which attached words can follow. */
		if (hinsi[HINPOS_DOSHI] & ANLHIN_KEIYOSHI
		    && findHinsiMask[HINPOS_GODAN] & (GOKAN_KEIYOSHI_U | GOKAN_KEIYOSHI_YUU | GOKAN_KEIYOSHI_GE)
		    && !(hinsi[HINPOS_GODAN] & (GOKAN_KEIYOSHI_U | GOKAN_KEIYOSHI_YUU | GOKAN_KEIYOSHI_GE)))
			return -1;
		if (hinsi[HINPOS_FUKUSHI] & ANLHIN_KEIDO && findHinsiMask[HINPOS_GODAN] & GOKAN_KEIDO_NO
		    && !(hinsi[HINPOS_GODAN] & GOKAN_KEIDO_NO))
			return -1;
		if (hinsi[HINPOS_DOSHI] & (ANLHIN_SAHEN | ANLHIN_ZAHEN)
		    && findHinsiMask[HINPOS_GODAN] & GOKAN_SAHEN_NOT_DEKI && hinsi[HINPOS_GODAN] & GOKAN_SAHEN_NOT_DEKI)
			return -1;
		if ((hinsi[HINPOS_MEISHI] & (ANLHIN_SETTOGO | ANLHIN_KANSUSHI)
		        || hinsi[HINPOS_FUKUSHI]
		            & (ANLHIN_RENTAISHI | ANLHIN_SETSUZOKUSHI | ANLHIN_KANDOSHI | ANLHIN_TANKANJI))
		    && findHinsiMask[HINPOS_DIC_DOSHI] & DIC_DOSHI_FUZO
		    && !(findHinsi[HINPOS_DIC_DOSHI] & DIC_DOSHI_FUZO))
			return -1;
		if (hinsi[HINPOS_FUKUSHI] & ANLHIN_FUKUSHI
		    && findHinsiMask[HINPOS_GODAN] & (GOKAN_FUKUSHI_TO | GOKAN_FUKUSHI_NI)
		    && !(hinsi[HINPOS_GODAN] & (GOKAN_FUKUSHI_TO | GOKAN_FUKUSHI_NI)))
			return -1;
		if (hinsi[HINPOS_DOSHI] & ANLHIN_ICHIDAN && findHinsiMask[HINPOS_DIC_DOSHI] & DIC_DOSHI_KURE
		    && hinsi[HINPOS_DIC_DOSHI] & DIC_DOSHI_KURE)
			return -1;
		if (afterMeishiOk == 0 && findHinsi[HINPOS_DIC_DOSHI] & DIC_DOSHI_AFTER_MEISHI && !hinsi[HINPOS_MEISHI]
		    && !(hinsi[HINPOS_FUKUSHI] & ANLHIN_FUKUSHI) && !(hinsi[HINPOS_FUKUSHI] & ANLHIN_KEIDO_TARI)
		    && !(hinsi[HINPOS_FUKUSHI]
		        & (ANLHIN_RENTAISHI | ANLHIN_SETSUZOKUSHI | ANLHIN_KANDOSHI | ANLHIN_TANKANJI)))
			return -1;

		/* A suffix or a counter must be of the kind that is wanted now, if the word is nothing else. */
		if (hinsi[HINPOS_MEISHI] & (ANLHIN_SETSUBIGO | ANLHIN_JOSUSHI)) {
			if (findHinsi[HINPOS_MEISHI] & setubiMask
			    || (hinsi[HINPOS_MEISHI]
			        && !(hinsi[HINPOS_MEISHI]
			            & (ANLHIN_SETSUBIGO | ANLHIN_JOSUSHI))) /* redundant as written */
			    || hinsi[HINPOS_FUKUSHI] || hinsi[HINPOS_DOSHI]) {
				if (findHinsi[NUM_06] & ANLHIN_WRONG_KANA && checkDicDoshi
				    && (findHinsi[HINPOS_DIC_DOSHI] & DIC_DOSHI_LAST)
				        != (findHinsiMask[HINPOS_DIC_DOSHI] & DIC_DOSHI_LAST))
					return -1;
				else
					return 1;
			}
			return -1;
		}
		if (checkDicDoshi) {
			if (hinsi[HINPOS_FUKUSHI] & ANLHIN_KEIDO_TARI) {
				if (!(findHinsiMask[HINPOS_DIC_DOSHI] & DIC_DOSHI_LAST)
				    && findHinsi[HINPOS_DIC_DOSHI] & DIC_DOSHI_LAST)
					return -1;
				else if (!(findHinsiMask[HINPOS_DIC_DOSHI] & DIC_DOSHI_LAST_TARI)
				    && findHinsi[HINPOS_DIC_DOSHI] & DIC_DOSHI_LAST_TARI)
					return -1;
			} else {
				if ((findHinsiMask[HINPOS_DIC_DOSHI] & DIC_DOSHI_LAST)
				    != (findHinsi[HINPOS_DIC_DOSHI] & DIC_DOSHI_LAST))
					return -1;
			}
		}
		return 1;
	}
	return -1;
}

/*
 * Characters that are not to be converted (kotei = fixed) are a word as they were typed. Returns 0 if none of them is
 * fixed, -1 if only some are or if such a word is not wanted.
 */
short CAnalysis::KoteiMake()
{
	register short result;
	register short attr;

	koteiLen = 0;
	tangokan = 0;
	attr = AtrCheck(YOMI_FIXED);
	if (attr == ATRCHK_ALL) {
		switch (dicGetCall) {
		case DICCALL_HINSI:
			if (AtrCheck(YOMI_DIGIT) == ATRCHK_ALL)
				copynum(HINTBL_SIZE, HinTbl[HINTBL_DIGIT], dicHinsi);
			else
				copynum(HINTBL_SIZE, HinTbl[HINTBL_FIXED], dicHinsi);
			result = 1;
			break;
		case DICCALL_TANGO:
		case DICCALL_BUN_FIRST:
		case DICCALL_HYOKI:
			koteiLen = dicYomiEnd + 1 - dicYomiStart;
			findHyokiLen = engine->InhyMake_w(1, koteiLen, yomi + dicYomiStart, &yomiAttr[dicYomiStart], 0,
			    0, 0, findHyoki);
			m0string(&findHinsi[HINPOS_GODAN], 2);
			if (AtrCheck(YOMI_DIGIT) == ATRCHK_ALL)
				copynum(HINTBL_SIZE, HinTbl[HINTBL_DIGIT], findHinsi);
			else
				copynum(HINTBL_SIZE, HinTbl[HINTBL_FIXED], findHinsi);
			result = dicGetCall == DICCALL_TANGO ? HinMatch() : 1;
			findImi.size = 0;
			findBunya.size = 0;
			findTime = 0;
			break;
		default:
			result = -1;
			break;
		}
		return result;
	} else if (attr == ATRCHK_NONE) {
		return 0;
	} else {
		return -1;
	}
}

/* The word is a bracket (kakko) or another sign: HINTBL_KAKKO, HINTBL_KIGOU. */
void CAnalysis::KakkoMake(short kind)
{
	copynum(HINTBL_SIZE, HinTbl[kind], findHinsi);
	findHyokiLen = Yomi2Hyoki(yomi + dicYomiStart, 1, findHyoki, 2, 1, 0);
	findHyoki[findHyokiLen] = 0;
	findImi.size = 0;
	findBunya.size = 0;
	findTime = 0;
}
