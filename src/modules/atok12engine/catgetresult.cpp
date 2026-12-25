/*
 * CAnalysis: what is made of two words that go together, and the small readers of the comparison of the categories: of
 * the phrases B and C, and of the data that the dictionary gives for a word.
 */

#include "constatok.h"
#include "consthin.h"
#include "constnum.h"
#include "constflag.h"
#include "constlim.h"
#include "canalysis.h"
#include "cconvertengine.h"
#include "kana.h"
#include "mstrlen.h"

/*
 * The first two bytes of the categories of a word: which of the parts of CAT_LOC follow, in this order. CATHEAD2_* are
 * of the second byte.
 */
#define CATHEAD_MEISI_NO 0x80
#define CATHEAD_MEISI_LIST 0x40
#define CATHEAD_MEISI_NO2 0x20
#define CATHEAD_MEISI_LIST2 0x10
#define CATHEAD_ST_NO 0x08
#define CATHEAD_ST_LIST 0x04
#define CATHEAD_SP_NO 0x02
#define CATHEAD_SP_LIST 0x01
#define CATHEAD2_YOGEN_NO 0x80
#define CATHEAD2_YOGEN_LIST 0x40
#define CATHEAD2_MEISI_ZOK 0x20
#define CATHEAD2_YOGEN_ZOK 0x10
#define CATHEAD2_JOUIGO 0x08
#define CATHEAD2_UNIT 0x04

/*
 * The words kyoNoA and kyoNoB go together; fit says how well (CAT_KH). Unless the pair is not to be taken, the second
 * one is put in catB and the first one, if it can change, in catA, or in catNewB. Returns CATRES_*.
 */
int CAnalysis::CatGetResult(short fit)
{
	short enable;
	register short lenA;
	register short lenB;
	unsigned short *hyokiA;
	unsigned short *hyokiB;
	unsigned short strA[DIC_HYOKI_SIZE];
	unsigned short strB[DIC_HYOKI_SIZE];

	if (catMode == CATMODE_AGN_KKR)
		return AgnChgKkrMain();
	if (engine->henkanMode == HENKANMODE_FUKUGO && catRankCur != CATRANK_LEARN && CatGetChkFukugoHenkan() != 1)
		return CATRES_NONE;
	lenA = kyoTbl[kyoNoA].hyokiLen;
	lenB = kyoTbl[kyoNoB].hyokiLen;
	hyokiA = (unsigned short *)&kyoBuf[kyoTbl[kyoNoA].hyokiPos];
	hyokiB = (unsigned short *)&kyoBuf[kyoTbl[kyoNoB].hyokiPos];
	if (catRankCur == CATRANK_LEARN) {
		/* It is worth less if the user has refused this pair, in any order. */
		enable = 1;
		copynum_w(lenA, hyokiA, strA);
		copynum_w(lenB, hyokiB, strB);
		strA[lenA] = 0;
		strB[lenB] = 0;
		if (GetCatCancel(strA, strB, CATSET_KYOKI))
			enable = 0;
		if (GetCatCancel(strA, strB, CATSET_KYOKI_TMP))
			enable = 0;
		if (GetCatCancel(strB, strA, CATSET_KYOKI))
			enable = 0;
		if (GetCatCancel(strB, strA, CATSET_KYOKI_TMP))
			enable = 0;
		if (enable == 1)
			catRank = CATRANK_LEARN;
		else if (catRank == CATRANK_NONE)
			catRank = CATRANK_HYOKI;
		else
			return CATRES_NONE;
	} else if (catRankCur == CATRANK_HYOKI) {
		catRank = CATRANK_HYOKI;
	} else if (catRankCur == CATRANK_ZOKUSEI) {
		catRank = CATRANK_ZOKUSEI;
	}

	switch (catMode) {
	case CATMODE_BC:
	case CATMODE_AB:
		catA->fitNext = fit;
		catB->fitPrev = fit;
		break;
	case CATMODE_AC:
		catA->fitNext2 = fit;
		catB->fitPrev2 = fit;
		break;
	case CATMODE_PC:
		if (catStep == CATSTEP_AC_APRE)
			catB->fitPrev = fit;
		else if (catStep == CATSTEP_AC_APRE_BNOT_ABNG_BCNG)
			catB->fitPrev2 = fit;
		break;
	case CATMODE_PB:
		catB->fitPrev = fit;
		break;
	}
	catB->state = CATKH_FIX;
	catB->kohoNo = kohoNoB;
	CatGetKyoTbl2CatKh(catB, &kyoTbl[kyoNoB], &kyoTbl[kyoNoA]);
	/* Another word than the one that goes with the phrase before is only proposed. */
	if (catFix != CATFIX_FIRST) {
		if (catFix == CATFIX_TMP
		    && !(catA->tango.hyokiNo == kyoTbl[kyoNoA].hyokiNo && lenA == mstrlen_w(catA->tango.hyoki)
		        && CatChkMemCmp((unsigned char *)catA->tango.hyoki, (unsigned char *)hyokiA, lenA * 2) == 0)) {
			catA->state = CATKH_TMP;
			catNewB.kohoNo = kohoNoA;
			CatGetKyoTbl2CatNew(&catNewB, &kyoTbl[kyoNoA], &kyoTbl[kyoNoB]);
			return CATRES_CHANGE;
		} else {
			catA->state = CATKH_FIX;
			catA->kohoNo = kohoNoA;
			CatGetKyoTbl2CatKh(catA, &kyoTbl[kyoNoA], &kyoTbl[kyoNoB]);
			return CATRES_FOUND;
		}
	}
	return CATRES_FOUND;
}

/* Copies the word kyo, and the written form of the one that it goes with. */
void CAnalysis::CatGetKyoTbl2CatKh(CAT_KH *cat, const KYO_TBL *kyo, const KYO_TBL *pair)
{
	unsigned short len;

	cat->tango.hyokiNo = kyo->hyokiNo;
	cat->tango.imi.size = kyo->imiSize;
	copynum(cat->tango.imi.size, &kyoBuf[kyo->imiPos + 1], cat->tango.imi.imi);
	cat->tango.bunya.size = kyo->bunyaSize;
	copynum(cat->tango.bunya.size, &kyoBuf[kyo->bunyaPos], cat->tango.bunya.bunya);
	copynum(sizeof(cat->hinsi), kyo->hinsi, cat->hinsi);
	len = kyo->hyokiLen;
	copynum_w(len, (unsigned short *)&kyoBuf[kyo->hyokiPos], cat->tango.hyoki);
	cat->tango.hyoki[len] = 0;
	len = pair->hyokiLen;
	copynum_w(len, (unsigned short *)&kyoBuf[pair->hyokiPos], cat->pairHyoki);
	cat->pairHyoki[len] = 0;
}

/* The same for catNewB. */
void CAnalysis::CatGetKyoTbl2CatNew(CAT_NEW *cat, const KYO_TBL *kyo, const KYO_TBL *pair)
{
	unsigned short len;

	cat->tango.hyokiNo = kyo->hyokiNo;
	cat->tango.imi.size = kyo->imiSize;
	copynum(cat->tango.imi.size, &kyoBuf[kyo->imiPos + 1], cat->tango.imi.imi);
	cat->tango.bunya.size = kyo->bunyaSize;
	copynum(cat->tango.bunya.size, &kyoBuf[kyo->bunyaPos], cat->tango.bunya.bunya);
	copynum(sizeof(cat->hinsi), kyo->hinsi, cat->hinsi);
	len = kyo->hyokiLen;
	copynum_w(len, (unsigned short *)&kyoBuf[kyo->hyokiPos], cat->tango.hyoki);
	cat->tango.hyoki[len] = 0;
	len = pair->hyokiLen;
	copynum_w(len, (unsigned short *)&kyoBuf[pair->hyokiPos], cat->pairHyoki);
	cat->pairHyoki[len] = 0;
}

/* A proper noun of one of these kinds. */
#define IS_KOYU_KIND(hinsi, kinds) ((hinsi)[HINPOS_MEISHI] & ANLHIN_MEISHI && (hinsi)[HINPOS_KOYU] & (kinds))
#define KOYU_NAME (ANLHIN_KOYU_SEI | ANLHIN_KOYU_MEI | ANLHIN_KOYU_HOKA)

/*
 * In the conversion of compound words (fukugo): returns 0 if the pair would put in the place of a name a word that is
 * not one, or in the place of a noun alone a word with something attached to it.
 */
int CAnalysis::CatGetChkFukugoHenkan()
{
	if (CatChkRinsetu() == 1 && defaultKohoA->hinsi[HINPOS_MEISHI] & ANLHIN_MEISHI_ALL
	    && defaultKohoA->len - defaultKohoA->partLen[KOHOPART_WORD] == 0
	    && kohoA->len - kohoA->partLen[KOHOPART_WORD] > 0)
		return 0;

	if (engine->fukugoKind == FUKUGO_JINMEI) {
		if (IS_KOYU_KIND(defaultKohoA->hinsi, ANLHIN_KOYU_SEI)
		    && IS_KOYU_KIND(defaultKohoB->hinsi, ANLHIN_KOYU_MEI)
		    && defaultKohoA->len - defaultKohoA->partLen[KOHOPART_WORD] == 0
		    && !(IS_KOYU_KIND(kyoTbl[kyoNoA].hinsi, ANLHIN_KOYU_SEI)
		        && IS_KOYU_KIND(kyoTbl[kyoNoB].hinsi, ANLHIN_KOYU_MEI)))
			return 0;
		if ((IS_KOYU_KIND(defaultKohoA->hinsi, KOYU_NAME) && !IS_KOYU_KIND(kyoTbl[kyoNoA].hinsi, KOYU_NAME))
		    || (IS_KOYU_KIND(defaultKohoB->hinsi, KOYU_NAME) && !IS_KOYU_KIND(kyoTbl[kyoNoB].hinsi, KOYU_NAME)))
			return 0;
	}
	if (engine->fukugoKind == FUKUGO_CHIMEI) {
		if ((IS_KOYU_KIND(defaultKohoA->hinsi, ANLHIN_KOYU_CHIMEI)
		        || IS_KOYU_KIND(defaultKohoB->hinsi, ANLHIN_KOYU_CHIMEI))
		    && !IS_KOYU_KIND(kyoTbl[kyoNoA].hinsi, ANLHIN_KOYU_CHIMEI)
		    && !IS_KOYU_KIND(kyoTbl[kyoNoB].hinsi, ANLHIN_KOYU_CHIMEI))
			return 0;
	}
	if (engine->fukugoKind == FUKUGO_ALL) {
		if (IS_KOYU_KIND(defaultKohoA->hinsi, ANLHIN_KOYU_SEI)
		    && IS_KOYU_KIND(defaultKohoB->hinsi, ANLHIN_KOYU_MEI)
		    && defaultKohoA->len - defaultKohoA->partLen[KOHOPART_WORD] == 0
		    && !(IS_KOYU_KIND(kyoTbl[kyoNoA].hinsi, ANLHIN_KOYU_SEI)
		        && IS_KOYU_KIND(kyoTbl[kyoNoB].hinsi, ANLHIN_KOYU_MEI))) {
			/* "si" after a family name is a suffix, not a given name. */
			if (!(kohoB->partLen[KOHOPART_WORD] - kohoB->partLen[KOHOPART_SETTOGO] == 1
			        && kyoTbl[kyoNoB].hinsi[HINPOS_MEISHI] & ANLHIN_SETSUBIGO
			        && *(yomi + startC) == KANA_SI))
				return 0;
		}
		if ((IS_KOYU_KIND(defaultKohoA->hinsi, ANLHIN_KOYU_MASK)
		        || IS_KOYU_KIND(defaultKohoB->hinsi, ANLHIN_KOYU_MASK))
		    && !IS_KOYU_KIND(kyoTbl[kyoNoA].hinsi, ANLHIN_KOYU_MASK)
		    && !IS_KOYU_KIND(kyoTbl[kyoNoB].hinsi, ANLHIN_KOYU_MASK))
			return 0;
	}
	return 1;
}

/* The written form that the phrase B has now, as that of the first word (CATSIDE_A) or of the second one. */
void CAnalysis::CatGetDefaultHyokiB(short no, short side)
{
	unsigned short *hyoki;

	if (side == CATSIDE_A)
		hyoki = defaultHyokiA;
	else
		hyoki = defaultHyokiB;
	mstrcpy_w(hyoki, tangoB[no].hyoki);
}

void CAnalysis::CatGetDefaultHyokiC(short no)
{
	mstrcpy_w(defaultHyokiB, tangoC[no].hyoki);
}

/* The candidate for the phrase C, -1 if there is none. */
int CAnalysis::CatGetAnsKoho(short no)
{
	return kohoNo[no];
}

/* The length of the reading of the phrase B and of the C after it. */
short CAnalysis::CatGetTngLen(short no)
{
	return kohoNo[no] == -1 ? answers[no].len : answers[no].len + koho[kohoNo[no]].len;
}

/* Puts the word that the phrase B has taken before the others in the group A. */
void CAnalysis::CatGetTmpTngNum()
{
	register short i;
	KYO_TBL tmp;
	unsigned short str[DIC_HYOKI_SIZE];
	short len;

	for (i = 0;; i++) {
		if (kyoTbl[i].kind == KYOKIND_END)
			break;
		if (catBufB.tango.hyokiNo == kyoTbl[i].hyokiNo) {
			len = kyoTbl[i].hyokiLen;
			copynum_w(len, (unsigned short *)&kyoBuf[kyoTbl[i].hyokiPos], str);
			str[len] = 0;
			if (yystrcmp_w(catBufB.tango.hyoki, str) == 0)
				break;
		}
	}
	if (i > 0 && kyoTbl[i].kind != KYOKIND_END) {
		tmp = kyoTbl[i];
		copynum(i * sizeof(KYO_TBL), &kyoTbl[0], &kyoTbl[1]);
		kyoTbl[0] = tmp;
	}
}

/* What the candidates for the phrase C have: CATENABLE_*. */
int CAnalysis::CatGetCatEnableC(short no)
{
	KHTBL *kh;
	unsigned char *list;
	unsigned char enable;
	short i;

	enable = 0;
	list = kohoListC[no];
	for (i = 0; *(list + i) != KOHOLIST_END; i++) {
		kh = &koho[*(list + i)];
		if (kh->hinsi[HINPOS_FUKUSHI] & ANLHIN_TANKANJI)
			continue;
		if (!(kh->hinsi[HINPOS_APPINFO] & ANLHIN_NO_KYOKI))
			enable |= CATENABLE_KYOKI;
		if (!(kh->hinsi[HINPOS_APPINFO] & ANLHIN_NO_IMI)
		    || (kh->hinsi[HINPOS_KOYU] & ANLHIN_KOYU_MASK && kh->hinsi[HINPOS_MEISHI] & ANLHIN_MEISHI))
			enable |= CATENABLE_IMI;
	}
	return enable;
}

/* Finds where each part of the data of the word is; loc must be all 0. */
void CAnalysis::CatGetLoc(CAT_LOC *loc, short no)
{
	unsigned char head;
	unsigned char head2;
	unsigned char learn;
	short i;
	register short pos;

	if (kyoTbl[no].learnPos != kyoTbl[no].catPos) {
		pos = kyoTbl[no].catPos;
		head = kyoBuf[pos++];
		head2 = kyoBuf[pos++];
		if (head & CATHEAD_MEISI_NO) {
			loc->meisiNo = pos;
			pos += 2;
		}
		if (head & CATHEAD_MEISI_LIST) {
			loc->meisiList = pos;
			pos += kyoBuf[pos] * CATREC_MEISI_SIZE;
			pos++;
		}
		if (head & CATHEAD_MEISI_NO2) {
			loc->meisiNo2 = pos;
			pos += 2;
		}
		if (head & CATHEAD_MEISI_LIST2) {
			loc->meisiList2 = pos;
			pos += kyoBuf[pos] * CATREC_MEISI_SIZE;
			pos++;
		}
		if (head & CATHEAD_ST_NO) {
			loc->stNo = pos;
			pos += 2;
		}
		if (head & CATHEAD_ST_LIST) {
			loc->stList = pos;
			pos += kyoBuf[pos] * CATREC_SIZE;
			pos++;
		}
		if (head & CATHEAD_SP_NO) {
			loc->spNo = pos;
			pos += 2;
		}
		if (head & CATHEAD_SP_LIST) {
			loc->spList = pos;
			pos += kyoBuf[pos] * CATREC_SIZE;
			pos++;
		}
		if (head2 & CATHEAD2_YOGEN_NO) {
			loc->yogenNo = pos;
			pos += 2;
		}
		if (head2 & CATHEAD2_YOGEN_LIST) {
			loc->yogenList = pos;
			pos += kyoBuf[pos] * CATREC_YOGEN_SIZE;
			pos++;
		}
		if (head2 & CATHEAD2_MEISI_ZOK) {
			loc->meisiZokList = pos;
			pos += kyoBuf[pos] * CATREC_SIZE;
			pos++;
		}
		if (head2 & CATHEAD2_YOGEN_ZOK) {
			loc->yogenZokList = pos;
			pos += kyoBuf[pos] * CATREC_YOGEN_SIZE;
			pos++;
		}
		if (head2 & CATHEAD2_JOUIGO) {
			loc->jouigoList = pos;
			pos += kyoBuf[pos] * CATREC_JOUIGO_SIZE;
			pos++;
		}
		if (head2 & CATHEAD2_UNIT)
			loc->unitList = pos;
	}
	if (kyoTbl[no].imiPos != kyoTbl[no].learnPos) {
		pos = kyoTbl[no].learnPos;
		learn = kyoBuf[pos++];
		if (learn & CATLEARN_LIST) {
			loc->learnList = pos;
			pos++;
			for (i = 0; i < kyoBuf[loc->learnList]; i++) {
				/* The reading and the written form, each after its size; the rest has a fixed size. */
				pos++;
				pos += kyoBuf[pos];
				pos++;
				pos += kyoBuf[pos];
				pos++;
				pos += 1 + 2 * CATREC_JOSI_SIZE;
			}
		}
		if (learn & CATLEARN_LIST2)
			loc->learnList2 = pos;
	}
	if (kyoTbl[no].hyokiPos != kyoTbl[no].imiPos)
		loc->imi = kyoTbl[no].imiPos;
}
