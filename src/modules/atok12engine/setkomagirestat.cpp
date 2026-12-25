/*
 * CAnalysis: the attached words (fuzokugo) that are typed after their phrase was decided (komagire = cut to pieces).
 * The user decides "hon" and goes on with "wo": the phrase goes back before the reading and is analysed with them, but
 * only they come out. If the user then takes them away from it, they are kept in fuzoOut so that it is not made again.
 */

#include "consthin.h"
#include "constnum.h"
#include "constflag.h"
#include "constatok.h"
#include "constlim.h"
#include "canalysis.h"
#include "anltbl.h"
#include "cconvertengine.h"
#include "cmanager.h"
#include "hinsianl.h"
#include "kana.h"
#include "mstrlen.h"

/* Sets whether the last decided phrase can still go back before the reading. */
void CAnalysis::SetKomagireStat(int on)
{
	engine->komagireOn = on;
}

/* The state for a new analysis. What fuzoFirst says is forgotten if there is no reading or no decided phrase. */
void CAnalysis::SepFuzoInit()
{
	yomi = engine->yomi;
	yomiAttr = engine->yomiAttr;
	romajiPos = engine->romajiPos;
	engine->komagireLen = engine->komagireWordLen = 0;
	SetKomagireStat(1);
	if (!engine->decEnable) {
		if (engine->fuzoFirst) {
			/* It cannot be used without the phrases already decided. */
		}
		engine->fuzoFirst = 0;
		engine->fuzoFirstGaku = 0;
	} else if (engine->fuzoFirst && !engine->bunsetuStart) {
		if (!engine->yomiLen) {
			SetKomagireStat(0);
			engine->fuzoFirst = 0;
			engine->fuzoFirstGaku = 0;
		} else if (!engine->bunsetuNum) {
			/* The same reading is converted again: it stays. */
		}
	}
	engine->komagireDecEnable = 0;
}

/* The attached words are not taken: it is to be learnt. */
void CAnalysis::SepFuzoCancel()
{
	if (!engine->bunsetuStart && engine->fuzoFirst) {
		engine->fuzoFirst = 0;
		engine->fuzoFirstGaku = 1;
	}
}

/* Whether the last decided phrase can be analysed again with the reading. */
int CAnalysis::SepIsKomagireMode(short paraMode)
{
	unsigned char c;
	short i;
	int isKakko = 0;
	int isRireki = 0;

	if (!engine->komagireOn)
		return 0;
	if (paraMode != PARAMODE_STEP && paraMode != PARAMODE_ALL)
		return 0;
	if (engine->henkanMode == HENKANMODE_FUKUGO)
		return 0;
	if (engine->startA > 0 || engine->bunsetuNum > 0)
		return 0;
	if (engine->bunsetuStart > 0)
		return 0;
	if (yomiEnd <= 0)
		return 0;
	if (engine->yomiCut > 0)
		return 0;
	if (!engine->komagireLen) {
		if (!engine->decEnable || !engine->decBunsetuNum || !engine->decBunsetuNum /* redundant as written */)
			return 0;
		isRireki = (engine->decBunsetu[engine->decBunsetuNum - 1].hyokiNo & HYOKINO_RIREKI) != 0;
		/* It has already taken some: it is longer than when the user decided it. */
		if (!isRireki && engine->komagireMode != KOMAGIRE_FORCE && engine->decideNum > 0
		    && engine->decideYomiPos[engine->decideNum] - engine->decideYomiPos[engine->decideNum - 1]
		        < engine->decYomiPos[engine->decBunsetuNum] - engine->decYomiPos[engine->decBunsetuNum - 1])
			return 0;
		if (!isRireki && engine->decBunsetu[engine->decBunsetuNum - 1].hyokiNo & HYOKINO_NOT_KOMAGIRE)
			return 0;
		/* A phrase without a word is good only if it is a close bracket. */
		if (!isRireki && engine->decBunsetu[engine->decBunsetuNum - 1].hyokiNo & HYOKINO_NO_TANGO) {
			if (engine->decYomiPos[engine->decBunsetuNum] - engine->decYomiPos[engine->decBunsetuNum - 1]
			        == 1
			    && !engine->decBunsetu[engine->decBunsetuNum - 1].fuzoLen) {
				c = engine->decYomi[engine->decYomiPos[engine->decBunsetuNum - 1]];
				for (i = 0; i < sizeof(MigiTbl); i++) {
					if (c == MigiTbl[i]) {
						isKakko = 1;
						break;
					}
				}
				if (!isKakko)
					return 0;
			} else {
				return 0;
			}
		}
		/* Not after a comma, a full stop or a space, nor if the reading does not begin with a kana. */
		c = engine->decYomi[engine->decYomiLen - 1];
		if (c == KANA_KUTEN || c == KANA_TOUTEN || c == '.' || c == ',' || c == ' ')
			return 0;
		c = engine->yomiBuf[0];
		if (!(c == KANA_WO || c == KANA_SMALL_TU || (c >= KANA_A && c <= KANA_N)))
			return 0;
		if (engine->yomiAttrBuf[0] & YOMI_FIXED)
			return 0;
		if (SepIsKomagireException())
			return 0;
		if (!isRireki && engine->komagireMode == KOMAGIRE_AUTO && !isKakko && !SepIsKomagirePromote())
			return 0;
	}
	return 1;
}

/* Whether the reading must stand alone after the decided phrase. */
int CAnalysis::SepIsKomagireException()
{
	short i;
	const unsigned char c = engine->yomiBuf[0];

	/* "ni" (two) after a prefix, as in "dai-ni". */
	if (c == KANA_NI && !engine->preKaku.fuzoLen) {
		for (i = 0; i < SETTOGO_KOSU; i++) {
			if (engine->preKaku.yomiLen == ToYomiLn[i]) {
				short j;

				for (j = 0; j < ToYomiLn[i]; j++) {
					if (engine->preKaku.yomi[j] != ToTable[i][j])
						break;
				}
				if (j >= ToYomiLn[i] && engine->preKaku.hyokiSize == mstrlen_w(HyoToTb[i]) * 2
				    && ystrcmp_w(HyoToTb[i], engine->preKaku.hyoki) >= 0)
					return 1;
			}
		}
	}
	/* A noun of a verb with "suru" whose division was learnt, if its written form ends in hiragana. */
	if (!engine->decBunsetu[engine->decBunsetuNum - 1].fuzoLen
	    && (engine->decBunsetu[engine->decBunsetuNum - 1].hinsi[HINPOS_AUTO] & ANLHIN_AUTOKIND_MASK)
	        == ANLHIN_AUTO_KUGIRI
	    && engine->decBunsetu[engine->decBunsetuNum - 1].hinsi[HINPOS_MEISHI] == ANLHIN_MEISHI_SAHEN) {
		const unsigned short last = *(unsigned short *)&engine->decHyoki[engine->decHyokiSize - 2];

		if (last >= UCS_HIRA_SMALL_A && last <= UCS_HIRA_N)
			return 1;
	}
	return 0;
}

/* Whether attached words are likely: after a word that was registered in letters or in katakana, or for a "wo". */
int CAnalysis::SepIsKomagirePromote()
{
	if (!engine->decBunsetu[engine->decBunsetuNum - 1].fuzoLen
	    && !engine->decBunsetu[engine->decBunsetuNum - 1].hyokiNo
	    && ((engine->decBunsetu[engine->decBunsetuNum - 1].hinsi[HINPOS_AUTO] & ANLHIN_AUTOKIND_MASK)
	            == ANLHIN_AUTO_EIJI
	        || (engine->decBunsetu[engine->decBunsetuNum - 1].hinsi[HINPOS_AUTO] & ANLHIN_AUTOKIND_MASK)
	            == ANLHIN_AUTO_KATA))
		return 1;
	if (engine->yomiBuf[0] == KANA_WO)
		return 1;
	if (!engine->decBunsetu[engine->decBunsetuNum - 1].fuzoLen
	    && engine->decBunsetu[engine->decBunsetuNum - 1].hyokiNo & HYOKINO_RIREKI) /* redundant as written */
		return 1;
	return 0;
}

/* Puts `size` bytes of src before the len bytes of dst. Nothing calls it. */
void CAnalysis::insertMem(short len, short size, const void *src, void *dst)
{
	copynum(len, dst, (unsigned char *)dst + size);
	copynum(size, src, dst);
}

/* Puts the last decided phrase before the reading, from yomi[-len] on. Returns 0 if it stays out of the analysis. */
int CAnalysis::SepFuzoFirst(short paraMode)
{
	if (engine->yomi != yomi) {
		yomi = engine->yomi;
		yomiAttr = engine->yomiAttr;
		romajiPos = engine->romajiPos;
	}
	if (!SepIsKomagireMode(paraMode)) {
		engine->komagireLen = engine->komagireWordLen = 0;
		SetKomagireStat(0);
		if (!engine->bunsetuStart && (paraMode == PARAMODE_NEXT || paraMode == PARAMODE_KUGIRI))
			SepFuzoCancel();
		return 0;
	}
	engine->komagireDecEnable = 0;
	engine->fuzoFirst = 0;

	const short len = engine->decYomiPos[engine->decBunsetuNum] - engine->decYomiPos[engine->decBunsetuNum - 1];

	/* There is no place for it. */
	if (len >= PREBUNSETU_YOMI_MAX)
		return 0;
	if (yomiEnd + len >= READING_MAX || engine->romajiLen + len >= ROMAJI_MAX)
		return 0;
	engine->komagireLen = len;
	engine->komagireWordLen = len - engine->decBunsetu[engine->decBunsetuNum - 1].fuzoLen;
	copynum(len, &engine->decYomi[engine->decYomiPos[engine->decBunsetuNum - 1]], &engine->yomi[-len]);
	yomi = &engine->yomi[-len];
	copynum(len, &engine->decYomiAttr[engine->decYomiPos[engine->decBunsetuNum - 1]], &engine->yomiAttr[-len]);
	yomiAttr = &engine->yomiAttr[-len];
	m0string(&engine->romajiPos[-len], len * sizeof(short)); /* not -1: none is in the middle of a kana */
	romajiPos = &engine->romajiPos[-len];
	yomiEnd += len;
	SepPreKakuSet();
	return 1;
}

/* Takes the decided phrase away from the head of the reading. */
void CAnalysis::SepFuzoFirstRestore()
{
	const short len = engine->komagireLen;

	if (!engine->komagireLen)
		return;
	yomiEnd -= len;
	yomi = engine->yomi;
	yomiAttr = engine->yomiAttr;
	romajiPos = engine->romajiPos;
	SepPreKakuRestore();
}

/* Keeps what is known of the last decided phrase: the phrase before the reading is now the one before it. */
void CAnalysis::SepPreKakuSet()
{
	if ((engine->komagireDecEnable = engine->decEnable) != 0) {
		copynum(sizeof(engine->preKaku), &engine->preKaku, &engine->komagirePreKaku);
		engine->komagirePreKakari = engine->preKakari;
		engine->komagirePreRoute = engine->preRoute;
	}
	manager->PreKakuSetKAI(engine->decBunsetuNum - 2);
}

void CAnalysis::SepPreKakuRestore()
{
	if ((engine->decEnable = engine->komagireDecEnable) != 0) {
		copynum(sizeof(engine->preKaku), &engine->komagirePreKaku, &engine->preKaku);
		engine->preKakari = engine->komagirePreKakari;
		engine->preRoute = engine->komagirePreRoute;
	}
	engine->komagireDecEnable = 0;
}

/*
 * When A begins with the decided phrase: keeps all of it in fuzoFirst, and leaves only the attached words in what goes
 * out. If they cannot be attached, fuzoFirst is 0 and sepamain() analyses the reading again without that phrase.
 */
void CAnalysis::SepOutFuzoA()
{
	if (!engine->komagireLen || engine->bunsetuNum > 0)
		return;
	engine->fuzoFirst = 1;
	engine->fuzoFirstLen = answerA.len - engine->komagireLen;
	engine->fuzoFirstYomiLen = answerA.len;
	engine->fuzoFirstHyokiSize = engine->outHyokiSize;
	engine->fuzoFirstGaku = 0;
	engine->fuzoFirstNextLen = answers[0].partLen[KOHOPART_WORD];
	if (yomiEnd <= start
	    || (engine->fuzoFirstNextLen > 0 && IsKigou_sep(yomi[engine->startA + engine->fuzoFirstYomiLen])))
		engine->fuzoFirstNextLen = 0;
	m0string(engine->fuzoFirstYomi, sizeof(engine->fuzoFirstYomi));
	copynum(engine->fuzoFirstYomiLen + engine->fuzoFirstNextLen, &yomi[engine->startA], engine->fuzoFirstYomi);
	copynum(engine->fuzoFirstHyokiSize, engine->outHyoki, engine->fuzoFirstHyoki);
	manager->SetHentbl2(&engine->fuzoFirstBunsetu);
	/* Nothing was attached to it: no phrase goes out, and the reading begins with a new one. */
	if (engine->komagireLen == answerA.len) {
		engine->outHyokiSize = 0;
		if (start < yomiEnd)
			SetKomagireStat(0);
		return;
	}

	/*
	 * If A has no word of the dictionaries, the attached words are good only after a close bracket, a word that the
	 * analysis made, or one that was registered by itself in letters or in kana.
	 */
	int isNoWord = 0;

	if (engine->outHyokiNo & HYOKINO_NO_TANGO) {
		isNoWord = 1;
		if (answerA.len - engine->outFuzoLen == 1) {
			const unsigned char c = engine->fuzoFirstYomi[0];
			short i;

			for (i = 0; i < sizeof(MigiTbl); i++) {
				if (c == MigiTbl[i]) {
					isNoWord = 0;
					break;
				}
			}
		}
		if (isNoWord && engine->komagireDecEnable
		    && (engine->komagirePreKaku.hinsi[NUM_04] & HINSI4_NO_DIC
		        || (!engine->komagirePreKaku.fuzoLen
		            && ((engine->komagirePreKaku.hinsi[HINPOS_AUTO] & ANLHIN_AUTOKIND_MASK) == ANLHIN_AUTO_EIJI
		                || (engine->komagirePreKaku.hinsi[HINPOS_AUTO] & ANLHIN_AUTOKIND_MASK)
		                    == ANLHIN_AUTO_KATA
		                || (engine->komagirePreKaku.hinsi[HINPOS_AUTO] & ANLHIN_AUTOKIND_MASK)
		                    == ANLHIN_AUTO_HIRA))))
			isNoWord = 0;
	}
	if (isNoWord || start < engine->komagireLen
	    || engine->komagireLen < engine->fuzoFirstYomiLen - engine->outFuzoLen) {
		if (engine->outHyokiNo & HYOKINO_NO_TANGO) {
			/* There is no word that they can be attached to. */
		} else {
			/* The word is longer than the decided phrase, or A ends inside it. */
		}
		engine->fuzoFirst = 0;
		return;
	}
	engine->outHyokiNo = HYOKINO_NO_TANGO;
	engine->outHyokiSize = Yomi2Hyoki(&yomi[engine->startA + engine->komagireLen],
	                           answerA.len - engine->komagireLen, engine->outHyoki, HYOKI_LEN_MAX - 1, 1, 0)
	    * 2;
	*(unsigned short *)((unsigned char *)engine->outHyoki + engine->outHyokiSize) = 0;
	engine->outWordSize = engine->outHyokiSize;
	engine->outImiSize = 0;
	m0string(engine->outImi, sizeof(engine->outImi));
	engine->outBunyaSize = 0;
	m0string(engine->outBunya, sizeof(engine->outBunya));
	m0string(engine->outHinsi, sizeof(engine->outHinsi));
	engine->outHinsi[NUM_04] |= HINSI4_NOT_MEISHI;
	engine->outRoute = 0;
	engine->outKatuGobiLen = 0;
	engine->outFuzoLen = 0;
	engine->outRepNo = 0;
	engine->jikohoWordLen = engine->jikohoWordLenMax = 0;
}

void CAnalysis::InitFuzoOut()
{
	m0string(fuzoOut, sizeof(fuzoOut));
}

void CAnalysis::copynum_max(short n, const void *src, void *dst, short max)
{
	const short len = n < max ? n : max;

	copynum(len, src, dst);
}

/* Notes the attached words of fuzoFirst, and the word after them or, if there is none, what they were attached to. */
void CAnalysis::SetFuzoOutSub(FUZO_OUT *out)
{
	m0string(out->fuzo, sizeof(out->fuzo));
	m0string(out->word, sizeof(out->word));
	out->fuzoLen = engine->fuzoFirstLen;
	if (IsKutouten(engine->fuzoFirstYomi[engine->fuzoFirstYomiLen - 1]))
		out->fuzoLen--;
	copynum_max(out->fuzoLen, &engine->fuzoFirstYomi[engine->fuzoFirstYomiLen - engine->fuzoFirstLen], out->fuzo,
	    FUZOOUT_FUZO_MAX);
	if (!engine->fuzoFirstNextLen) {
		out->prevLen = engine->fuzoFirstYomiLen - engine->fuzoFirstLen;
		out->nextLen = 0;
		copynum_max(out->prevLen, engine->fuzoFirstYomi, out->word, FUZOOUT_WORD_MAX);
	} else {
		out->prevLen = 0;
		out->nextLen = engine->fuzoFirstNextLen;
		copynum_max(out->nextLen, &engine->fuzoFirstYomi[engine->fuzoFirstYomiLen], out->word,
		    FUZOOUT_WORD_MAX);
	}
}

void CAnalysis::SetFuzoOut()
{
	copynum(sizeof(FUZO_OUT) * (FUZOOUT_MAX - 1), &fuzoOut[0], &fuzoOut[1]);
	SetFuzoOutSub(&fuzoOut[0]);
}

/* Returns 1 if n bytes, or max if they are more, are equal. */
int CAnalysis::memcmp_max(const unsigned char *a, const unsigned char *b, short n, short max)
{
	if (n > max)
		n = max;
	while (--n != -1) {
		if (*a++ != *b++)
			return 0;
	}
	return 1;
}

/*
 * Whether the user took away the last len characters of the phrase kh, or of the phrase ans when kh is the one after
 * it.
 */
int CAnalysis::SearchFuzoOutSub(const FUZO_OUT *out, const unsigned char *str, short len, const ANSTBL *ans,
    const KHTBL *kh)
{
	if (!ans->len) {
		if (IsKutouten(str[kh->len - 1]))
			len--;
		if (len != out->fuzoLen || !memcmp_max(&str[kh->len - len], out->fuzo, len, FUZOOUT_FUZO_MAX))
			return 0;
		if (out->prevLen + len != kh->len || !memcmp_max(str, out->word, out->prevLen, FUZOOUT_WORD_MAX))
			return 0;
	} else {
		if (!kh->len || IsKigou_sep(str[ans->len]))
			return 0;
		if (IsKutouten(str[ans->len - 1]))
			len--;
		if (len != out->fuzoLen || !memcmp_max(&str[ans->len - len], out->fuzo, len, FUZOOUT_FUZO_MAX))
			return 0;
		if (out->nextLen != kh->partLen[KOHOPART_WORD]
		    || !memcmp_max(&str[ans->len], out->word, out->nextLen, FUZOOUT_WORD_MAX))
			return 0;
	}
	return 1;
}

int CAnalysis::SearchFuzoOut(const unsigned char *str, short len, const ANSTBL *ans, const KHTBL *kh)
{
	short i;

	for (i = 0; i < FUZOOUT_MAX; i++) {
		if (SearchFuzoOutSub(&fuzoOut[i], str, len, ans, kh))
			return 1;
	}
	return 0;
}

int CAnalysis::IsKutouten(unsigned char c)
{
	short i;

	for (i = 0; i < MITTABL2_KOSU; i++) {
		if (c == MitTabl2_Kuten[i])
			return 1;
	}
	return 0;
}

/* Whether it is a sign: MitTabl1, MitTabl2_Kuten or MitTabl3. */
int CAnalysis::IsKigou_sep(unsigned char c)
{
	short i;

	for (i = 0; i < MITTABL1_KOSU; i++) {
		if (c == MitTabl1[i])
			return 1;
	}
	for (i = 0; i < MITTABL2_KOSU; i++) {
		if (c == MitTabl2_Kuten[i])
			return 1;
	}
	for (i = 0; i < MITTABL3_KOSU; i++) {
		if (c == MitTabl3[i])
			return 1;
	}
	return 0;
}
