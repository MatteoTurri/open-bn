/*
 * CAnalysis: the conversion of the numerals (suusi). The reading has the digits, or their names in kana
 * ("nisenyonhyaku"), that are made into digits; the written forms are made from them, one at each call.
 */

#include "consthin.h"
#include "constnum.h"
#include "constflag.h"
#include "constatok.h"
#include "constlim.h"
#include "canalysis.h"
#include "cconvertengine.h"
#include "hinsianl.h"
#include "mstrlen.h"
#include "suusi.h"

/* CompareYomi() */
#define COMPARE_PART 0 /* the first reading ends before the other one */
#define COMPARE_SAME 1 /* they are equal in the characters that are compared */
#define COMPARE_DIFFERENT -1

static int CompareYomi(const unsigned char *a, int lenA, const unsigned char *b, int lenB);

/*
 * The next form of the numeral that is in the reading: first the one that was chosen last, then all of them in their
 * order. From SUUSIFORM_KANJI_KETA on, the zeros at the beginning are left out. Returns 1, or -1 if there are no more
 * or it is not a numeral. For DICCALL_HINSI only whether there is one: 0 if the reading can be the beginning of it.
 */
short CAnalysis::SuusiHenkan()
{
	short hyokiSize;
	short result;
	short kana = 0; /* the reading is in kana */
	unsigned char buf[64];
	unsigned char *str;
	register short i;
	register short len;

	str = findYomi;
	len = mstrlen(str);
	for (i = dicYomiStart; i <= dicYomiEnd; i++) {
		if (!(yomiAttr[i] & YOMI_DIGIT))
			break;
	}
	if (i <= dicYomiEnd) {
		result = 1;
		if (dicGetCall == DICCALL_HINSI || suusiCount == 0)
			result = SuusiYomi(suuji, findYomi);
		if (dicGetCall == DICCALL_HINSI || result == -1)
			return result;
		else if (suuji[0] == 0)
			return -1;
		str = suuji;
		len = mstrlen(str);
		i = len;
		kana = 1;
	}
	if (dicGetCall == DICCALL_HINSI) {
		dicHinsi[HINPOS_MEISHI] |= ANLHIN_SUSHI;
		goto end;
	} else if (i - dicYomiStart >= SUUJI_KETA_MAX + 1) {
		/* Too many digits: only as they are. */
		if (findHyokiNo)
			return -1;
		hyokiSize = SuusiHyokiMake(findHyokiNo, len, str);
		SuusiOut(hyokiSize, kana);
	} else {
again:
		suusiCount++;
		for (len = 0, i = 0; str[i]; i++) {
			if (len == 0 && str[i] == '0'
			    && (suusiCount >= 5
			        || (suusiCount == 1
			            && ((kana == 0 && engine->suusiFormDigit >= SUUSIFORM_KANJI_KETA)
			                || (kana == 1 && engine->suusiForm >= SUUSIFORM_KANJI_KETA)))))
				continue;
			buf[len++] = str[i];
		}
		buf[len] = 0;
		if (len == 0) {
			if (suusiCount == 1
			    && ((kana == 0 && engine->suusiFormDigit >= SUUSIFORM_KANJI_KETA)
			        || (kana == 1 && engine->suusiForm >= SUUSIFORM_KANJI_KETA))) {
				findHyokiNo = SUUSIFORM_ZEN;
				goto again;
			} else {
				return -1;
			}
		}
		if (suusiCount == 1) {
			if (kana) {
				hyokiSize = SuusiHyokiMake(engine->suusiForm, len, buf);
				findHyokiNo = engine->suusiForm;
			} else {
				hyokiSize = SuusiHyokiMake(engine->suusiFormDigit, len, buf);
				findHyokiNo = engine->suusiFormDigit;
			}
		} else {
			if ((kana == 0 && engine->suusiFormDigit + 1 == findHyokiNo)
			    || (kana == 1 && engine->suusiForm + 1 == findHyokiNo)) {
				if (suusiCount == 2)
					findHyokiNo = SUUSIFORM_ZEN;
			}
			/* The single characters are only for a number that is typed in digits. */
			if (kana && findHyokiNo >= SUUSIFORM_MARU) {
				suusiCount = 0;
				return -1;
			} else if (findHyokiNo >= SUUSIFORM_KOSU) {
				suusiCount = 0;
				return -1;
			}
			hyokiSize = SuusiHyokiMake(findHyokiNo, len, buf);
		}
		SuusiOut(hyokiSize, kana);
	}
end:
	return 1;
}

/* The written form that SuusiHyokiMake() has made is the word that was found. */
void CAnalysis::SuusiOut(short hyokiSize, short kana)
{
	findHyokiLen = hyokiSize / 2;
	copynum_w(findHyokiLen, (unsigned short *)engine->suusiHyoki, findHyoki);
	findHyoki[findHyokiLen] = 0;
	findImi.size = 0;
	findBunya.size = 0;
	findHinsi[NUM_04] |= HINSI4_NO_DIC;
	findHinsi[HINPOS_MEISHI] = ANLHIN_SUSHI;
	findHyokiNo |= HYOKINO_SUUSI;
	findTime = 0;
	if (kana)
		findHyokiNo |= HYOKINO_MITOUROKU;
}

/*
 * Makes digits, in dst, from the names of a number in kana: "nisenyonhyaku" gives "2400". Returns 1, -1 if it is not a
 * number; for DICCALL_HINSI, 0 if the reading ends in the middle of a name. While it goes on, dst and suuji have the
 * value of each digit, right-aligned.
 */
short CAnalysis::SuusiYomi(unsigned char *dst, unsigned char *yomi)
{
	int i;
	int no;
	short result;
	short over;
	short len;
	short rest;
	short pos;
	short keta;
	short prev;
	short num;
	short yomiNo[DIC_YOMI_SIZE]; /* SUUJI_* */
	unsigned char suuji[SUUJI_KETA_MAX];

	keta = 0; /* redundant as written */
	prev = 0; /* redundant as written */
	num = 0;
	over = -1;
	result = -1;
	m0string(dst, DIC_YOMI_SIZE);
	m0string(suuji, sizeof(suuji));
	m0string(yomiNo, sizeof(yomiNo));
	for (i = 0; yomi[i]; i++) {
		if (i && result == -1)
			break;
		if (result)
			result = -1;
		rest = 0;
		for (no = 0; no < SUUJI_YOMI_KOSU; no++) {
			if (yomi[i] != SuujiYomi[no][SUUJI_YOMI_TOP])
				continue;
			len = SuujiYomi[no][SUUJI_YOMI_LEN];
			pos = CompareYomi(&yomi[i + 1], len - 1, &SuujiYomi[no][SUUJI_YOMI_TOP + 1], len - 1);
			if (pos == COMPARE_PART) {
				result = pos;
				rest = mstrlen(&yomi[i]);
			} else if (pos == COMPARE_SAME) {
				if (len >= rest)
					break;
			}
		}
		if (no < SUUJI_YOMI_KOSU) {
			if (num)
				prev = yomiNo[num - 1];
			else
				prev = 0;
			if (SusiRenChk(num, prev, no))
				return result;
			result = 1;
			i += len - 1;
			yomiNo[num++] = no;
			/* A digit waits in suuji for its power of ten; a power without a digit before it is one. */
			if (Susi1Chk(no)) {
				m0string(suuji, sizeof(suuji));
				suuji[SUUJI_KETA_MAX - 1] = KetaNo[no];
				/* The tests of num and of `no` are redundant as written. */
			} else if (num && !Susi1Chk(prev) && !Susi1Chk(no) && KetaNo[prev] > KetaNo[no]) {
				m0string(suuji, sizeof(suuji));
				keta = KetaNo[no];
				suuji[SUUJI_KETA_MAX - 1 - keta] = 1;
				PlusEqu(dst, suuji);
			} else {
				keta = KetaNo[no];
				pos = SuujiChk(suuji);
				if (pos == -1) {
					suuji[SUUJI_KETA_MAX - 1 - keta] = 1;
				} else if (pos - keta >= 0) {
					copynum(SUUJI_KETA_MAX - pos, &suuji[pos], &suuji[pos - keta]);
					m0string(&suuji[SUUJI_KETA_MAX - keta], keta);
				}
				if (KansuujiSft(pos, keta, dst) == -1)
					over = 1;
				PlusEqu(dst, suuji);
			}
		}
		if (i == 0 && result == 0)
			break;
	}
	if (dicGetCall == DICCALL_HINSI) {
		if (result == 1)
			dicHinsi[HINPOS_MEISHI] |= ANLHIN_SUSHI;
		return result;
	} else if (result == 1) {
		if (over == 1)
			m0string(dst, SUUJI_KETA_MAX);
		else
			SusibufSet(dst, suuji);
		return 1;
	}
	return -1;
}

/* Where the first digit that is not a zero is, -1 if there is none. */
short CAnalysis::SuujiChk(unsigned char *suuji)
{
	register short i;

	for (i = 0; i < SUUJI_KETA_MAX; i++) {
		if (suuji[i])
			return i;
	}
	return -1;
}

/* Puts the digits of src in the places of dst that have a zero. */
void CAnalysis::PlusEqu(unsigned char *dst, unsigned char *src)
{
	register short i;

	for (i = 0; i < SUUJI_KETA_MAX; i++) {
		if (dst[i] == 0)
			dst[i] = dst[i] + src[i];
	}
}

/*
 * Multiplies what is in suuji by 10^keta, when the name of a group of four digits comes after it. pos is where the
 * digits before that name begin. Returns -1 if the names are not in a good order or the number is too large.
 */
int CAnalysis::KansuujiSft(short pos, short keta, unsigned char *suuji)
{
	register short i;
	unsigned char buf[SUUJI_KETA_MAX];

	if (pos - keta >= 0 && suuji[pos - keta])
		return -1;
	for (i = pos - keta > 0 ? pos - keta : 0; i < SUUJI_KETA_MAX; i++) {
		if (suuji[i]) {
			if (i < keta)
				return -1;
			if (SUUJI_KETA_MAX - 1 - i >= keta)
				return -1;
			if (keta == 2 || keta == 3)
				return -1;
			if (keta == 8 && i < 9)
				return -1;
			m0string(buf, sizeof(buf));
			copynum(SUUJI_KETA_MAX - i, &suuji[i], &buf[i - keta]);
			m0string(&suuji[i], SUUJI_KETA_MAX - i);
			PlusEqu(suuji, buf);
			break;
		}
	}
	return 0;
}

/* Adds the last digits and makes a string of the number, without the zeros at its beginning. */
void CAnalysis::SusibufSet(unsigned char *dst, unsigned char *src)
{
	register short i;

	for (i = 0; i < SUUJI_KETA_MAX; i++) {
		if (src[i])
			break;
	}
	if (i < SUUJI_KETA_MAX)
		PlusEqu(dst, src);
	for (i = 0; i < SUUJI_KETA_MAX; i++)
		dst[i] = dst[i] + '0';
	for (i = 0; i < SUUJI_KETA_MAX; i++) {
		if (dst[i] > '0')
			break;
	}
	copynum(SUUJI_KETA_MAX - i, &dst[i], dst);
	dst[SUUJI_KETA_MAX - i] = 0;
}

/* Returns 1 if the name `no` cannot come after prev, or be the first one when num is 0. */
int CAnalysis::SusiRenChk(short num, short prev, short no)
{
	short ng = 0;

	if (num) {
		if (Susi1Chk(prev) && Susi1Chk(no))
			ng = 1;
		else if (prev == no && !Susi1Chk(no) /* redundant as written */)
			ng = 1;
		else if ((no == SUUJI_BYAKU || no == SUUJI_ZEN) && prev != SUUJI_SAN) /* "sanbyaku", "sanzen" */
			ng = 1;
		else if (no == SUUJI_PYAKU && prev != SUUJI_ROTU && prev != SUUJI_HATU) /* "roppyaku", "happyaku" */
			ng = 1;
		else if (no < SUUJI_ITU)
			ng = 1;
		else if ((no == SUUJI_SEN || no == SUUJI_ZEN /* redundant as written */) && !Susi1Chk(prev)
		    && prev < SUUJI_SEN)
			ng = 1;
		else if (prev == SUUJI_JYUTU || prev == SUUJI_HYATU)
			ng = 1;
	} else if (no == SUUJI_YO || no == SUUJI_KU || no == SUUJI_SI || no == SUUJI_REI || no == SUUJI_ZERO
	    || no >= SUUJI_ZEN) {
		ng = 1;
	}
	return ng;
}

/* Whether it is a digit from 0 to 9. */
int CAnalysis::Susi1Chk(short no)
{
	if ((no < SUUJI_JYUTU && no != SUUJI_JYUU) || no == SUUJI_SI)
		return 1;
	else
		return 0;
}

static int CompareYomi(const unsigned char *a, int lenA, const unsigned char *b, int lenB)
{
	int i;

	for (i = 0;; i++, lenA--, lenB--) {
		const unsigned char ca = lenA > 0 ? a[i] : 0;
		const unsigned char cb = lenB > 0 ? b[i] : 0;

		if (ca > cb) {
			return COMPARE_DIFFERENT;
		} else if (ca < cb) {
			if (ca == 0)
				return COMPARE_PART;
			else
				return COMPARE_DIFFERENT;
		} else if (cb == 0) {
			return COMPARE_SAME;
		}
	}
}
