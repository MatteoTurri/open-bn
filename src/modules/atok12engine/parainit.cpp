/*
 * CAnalysis: the start of the parallel analysis (para), and the length of a word that no dictionary has (mitoroku =
 * not registered).
 */

#include "consthin.h"
#include "constnum.h"
#include "constflag.h"
#include "constatok.h"
#include "constlim.h"
#include "canalysis.h"
#include "anltbl.h"
#include "kana.h"
#include "mstrlen.h"

#define MITOROKU_YOMI_MAX 60 /* characters of the reading that are examined */
#define MITOROKU_LEN_MAX 32

/* OnsetuCheck() */
#define ONSETU_NEXT 2 /* a syllable begins here */
#define ONSETU_END 3  /* and the word can end before it */

/* keepKoho: 0 = the candidates of all the phrases are cleared too. */
void CAnalysis::ParaInit(short keepKoho)
{
	short i;

	if (keepKoho == 0) {
		for (i = 0; i < 3; i++) {
			kohoNo[i] = -1;
			m0string(hinsiC[i], sizeof(hinsiC[i]));
			godanC[i] = 0;
			tangoC[i].hyoki[0] = 0;
			tangoC[i].imi.size = 0;
			tangoC[i].bunya.size = 0;
		}
		pickKohoNo = -1;
		pickKkrHin = -1;
		for (i = 0; i < 3 * KOHO_GROUP; i++)
			koho[i].Clear();
	}
	affix = 0;
	affixed = 0;
	dicEnd = 0;
	readCount = 0;
	readLenMax = 0;
	readLen = 0;
	kohoCur = 0;
	ParseFuzoInit();
	plainLen = 0;
	suusiLen = 0;
	suusiResult = -2;
	unk_8394 = -2;
}

/* After a phrase decided by the user, that is only a word: the reading can begin with words attached to it. */
void CAnalysis::ParaInitFuzo()
{
	if (start == 0 && readStart == 0 && answerP.len == answerP.partLen[KOHOPART_GOBI]) {
		answers[2].kakari = KAKARI_NONE;
		answers[2].route = KOHOROUTE_TAIGEN;
		koho[2 * KOHO_GROUP].state = KOHOSTATE_FUZO;
		koho[2 * KOHO_GROUP].route = KOHOROUTE_TAIGEN;
		koho[2 * KOHO_GROUP].hinsi[HINPOS_MEISHI] = ANLHIN_MEISHI;
	}
}

/*
 * Returns the length of the unknown word: up to where the next phrase seems to begin. -1 = that is not found, and the
 * user is still typing.
 */
short CAnalysis::ParaMitoroku()
{
	short len;
	short state;
	short pos;
	short prevLen;
	short stopped;
	register short i;
	register short k;

	if (readStart < engine->komagireLen)
		return engine->komagireLen - readStart;

	readLen = 0;
	stopped = 0;
	prevLen = 0;
	if (engine->paraMode < PARAMODE_NEXT) {
		len = yomiEnd - readStart > MITOROKU_YOMI_MAX ? MITOROKU_YOMI_MAX : yomiEnd - readStart;
		while (1) {
			pos = readStart + readLen;
			k = len - readLen + 1;
			/* One syllable more, until the word can end there. */
			for (i = 1; i <= k; i++) {
				state = OnsetuCheck(pos, i);
				if (state == ONSETU_NEXT || state == ONSETU_END) {
					if (readLen + i - 1 < MITOROKU_LEN_MAX)
						readLen += i - 1;
					break;
				}
			}
			if ((state == ONSETU_END || len == readLen) && romajiPos[readStart + readLen] != -1) {
				break;
			} else if (prevLen == readLen) {
				stopped = 1;
				break;
			} else {
				prevLen = readLen;
				stopped = 0; /* redundant as written */
			}
		}
	} else {
		len = readLen = yomiEnd; /* len is redundant as written */
	}
	if (engine->paraMode == PARAMODE_STEP && stopped) {
		readLen = 0;
		return -1;
	}

	len = stopped ? readLen + k - 1 : readLen;
	len = len > MITOROKU_LEN_MAX ? MITOROKU_LEN_MAX : len;
	if (len == MITOROKU_LEN_MAX) {
		while (romajiPos[readStart + len] == -1)
			len--;
	}
	if (engine->paraMode == PARAMODE_KUGIRI || len == 0)
		return len;

	/*
	 * It ends where the attribute changes, if the characters before are not fixed, and without a sign at the end.
	 */
	for (i = 1, pos = readStart + 1; i < len; i++, pos++) {
		if (yomiAttr[pos] != yomiAttr[pos - 1] && !(yomiAttr[pos - 1] & YOMI_FIXED))
			break;
	}
	if (i > 1 && yomi[i + readStart - 1] < KANA_WO) {
		for (k = 0; k < MITTABL1_KOSU; k++) {
			if (yomi[i + readStart - 1] <= MitTabl1[k])
				break;
		}
		if (k < MITTABL1_KOSU && yomi[i + readStart - 1] == MitTabl1[k])
			i--;
	}
	return i;
}

/*
 * As Onsetu(), but ONSETU_END if the word can end after the first of two syllables: it is a sign, there is a sign after
 * it, or it is a particle, or the end of an inflected form, and what follows it is not a comma, a full stop, "wo",
 * "no", "ya" or "ru".
 */
short CAnalysis::OnsetuCheck(short pos, short len)
{
	short num;
	unsigned char c;
	unsigned char next;
	unsigned char prev;
	register short i;

	num = Onsetu(pos, len);
	if (num == ONSETU_NEXT) {
		prev = pos > 0 ? yomi[pos - 1] : 0;
		c = yomi[pos];
		next = yomiEnd > pos + 1 ? yomi[pos + 1] : 0;
		for (i = 0; i < MITTABL1_KOSU; i++) {
			if (c <= MitTabl1[i])
				break;
		}
		if (i < MITTABL1_KOSU && c == MitTabl1[i]) {
			num = ONSETU_END;
			c = 0;
		} else {
			for (i = 0; i < MITTABL2_KOSU; i++) {
				if (c <= MitTabl2_Kuten[i])
					break;
			}
			if (i < MITTABL2_KOSU && c == MitTabl2_Kuten[i]) {
				num = ONSETU_END;
				c = 0;
			}
		}

		if (next == KANA_SMALL_TU) {
			c = 0;
		} else if (c == KANA_WO || c == KANA_NO || c == KANA_NI || c == KANA_RU || c == KANA_YA
		    || (c == KANA_HA && next != KANA_DAKUTEN && next != KANA_HANDAKUTEN)
		    || (c == KANA_TO && next != KANA_DAKUTEN)) {
			c = next;
		} else if (c == KANA_MO || (prev == KANA_KA && c == KANA_RA) || (prev == KANA_YO && c == KANA_RI)
		    || (c == KANA_HE && next != KANA_DAKUTEN && next != KANA_HANDAKUTEN)) {
			c = next;
		} else if (next == KANA_DAKUTEN && (c == KANA_KA || c == KANA_TE)) {
			c = yomiEnd > pos + 2 ? yomi[pos + 2] : 0;
		} else {
			for (i = 0; i < MITTABL1_KOSU; i++) {
				if (next <= MitTabl1[i])
					break;
			}
			if (i < MITTABL1_KOSU && next == MitTabl1[i])
				num = ONSETU_END;
			c = 0;
		}

		if (c != 0) {
			for (i = 0; i < MITTABL2_KOSU; i++) {
				if (c <= MitTabl2_Kuten[i])
					break;
			}
			if ((i < MITTABL2_KOSU && c != MitTabl2_Kuten[i]) || i >= MITTABL2_KOSU) {
				for (i = 0; i < MITTABL2_KOSU; i++) {
					if (c <= MitTabl2_Moji[i])
						break;
				}
				if ((i < MITTABL2_KOSU && c != MitTabl2_Moji[i]) || i >= MITTABL2_KOSU)
					num = ONSETU_END;
			}
		}
	}
	return num;
}
