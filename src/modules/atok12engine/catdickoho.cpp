/*
 * CAnalysis: the words of the dictionaries with the reading of a candidate (dicKoho), with their categories and their
 * meanings. They are put in kyoTbl, in the part of the group kyoGroup, and their data in kyoBuf.
 */

#include "constatok.h"
#include "consthin.h"
#include "constnum.h"
#include "constflag.h"
#include "constlim.h"
#include "canalysis.h"
#include "catget.h"
#include "dicget.h"
#include "hinsianl.h"
#include "imiget.h"
#include "mstrlen.h"

/* CatDicKyoki(), CatDicGet(): which words are taken */
#define CATDIC_ALL 1
#define CATDIC_HYOKI 2 /* only those of HyokiMatch() */
#define CATDIC_TANGO 3 /* only the word dicHyokiNo */

/* CatDicGet() */
#define CATDIC_FIRST 1
#define CATDIC_NEXT 2

/* Where the group begins in kyoBuf; 0 = there is no category. Three groups are used only by CATMODE_AGN_KAKU. */
#define KYOBUF_TOP 2
#define KYOBUF_GROUP 0x1000
#define KYOBUF_GROUP_KAKU 0x800

/* In the byte HINPOS_GODAN of a proper noun: its other bits are the kinds of name that it is not to be taken for. */
#define KOYU_EXCEPT 0x01

/* All the words that the candidate can be. Returns 1 if there is one. */
int CAnalysis::CatDicKoho()
{
	unsigned char *str;

	if (CatDicSetYomi(&str) != 1)
		return 0;
	if (SetDicHin(DICHIN_ALL, (KHTBL *)dicKoho, 0, str) != 1)
		return 0;
	/* A noun, whether it also makes a verb with "suru" or not. */
	if (findHinsiMask[HINPOS_MEISHI] & ANLHIN_MEISHI_FUTSU)
		findHinsiMask[HINPOS_MEISHI] |= ANLHIN_MEISHI_FUTSU;
	/* The decided phrase that is analysed again keeps its written form. */
	if (CatDicIsNormalCat() && dicYomiStart < engine->komagireLen)
		return CatDicKyoki(CATDIC_HYOKI);
	else
		return CatDicKyoki(CATDIC_ALL);
}

/* Only the word dicHyokiNo. Returns 1 if it is there. */
int CAnalysis::CatDicTango()
{
	unsigned char *str;

	if (CatDicSetYomi(&str) != 1)
		return 0;
	copynum(HINSI_WORD_SIZE, dicKoho->hinsi, findHinsiMask);
	return CatDicKyoki(CATDIC_TANGO);
}

/* Fills the group of kyoTbl, as far as there is room. Whether there is at least a word. */
int CAnalysis::CatDicKyoki(short mode)
{
	register short num;
	register short first;
	KYO_TBL *kyo;
	tagCATGET cat;
	tagIMIGET imi;
	unsigned char imiBuf[32];
	unsigned char bunyaBuf[32];
	short imiSize;
	short order;
	short top;
	short saveAfterMeishiOk;
	unsigned char saveSetubiMask;
	unsigned long size;

	kyoBufUsed = 0;
	num = 0;
	first = kyoGroup * KYOTBL_GROUP;
	if (kyoGroup == KYOGROUP_C)
		top = KYOBUF_GROUP + KYOBUF_GROUP_KAKU + KYOBUF_TOP;
	else
		top = kyoGroup * KYOBUF_GROUP + KYOBUF_TOP;
	saveSetubiMask = setubiMask;
	setubiMask = ANLHIN_SETSUBIGO | ANLHIN_JOSUSHI;
	saveAfterMeishiOk = afterMeishiOk;
	afterMeishiOk = 0;
	imi.imi = imiBuf;
	imi.bunyaSize = BUNYA_SIZE_MAX; /* redundant as written */
	imi.bunya = bunyaBuf;
	/* The categories of the two phrases that depend on the predicate are not copied. */
	if (catMode == CATMODE_AGN_KAKU && kyoGroup != KYOGROUP_A)
		cat.size = 0;
	else
		cat.size = KYOBUF_GROUP;
	cat.buf = &kyoBuf[top];

	order = CATDIC_FIRST;
	for (;;) {
		if (CatDicGet(&imi, &cat, mode, order) == 1) {
			order = CATDIC_NEXT;
			imiSize = CatDicGetImi(&imi);
			if (num >= KYOTBL_GROUP - 1)
				break;
			size = kyoBufUsed + cat.systemSize + cat.userSize + imiSize + imi.bunyaSize + findHyokiLen * 2;
			if (catMode == CATMODE_AGN_KAKU && kyoGroup != KYOGROUP_A) {
				if (size >= KYOBUF_GROUP_KAKU)
					break;
			} else {
				if (size >= KYOBUF_GROUP)
					break;
			}
			kyo = &kyoTbl[first + num];
			kyo->hyokiNo = findHyokiNo;
			kyo->hyokiLen = findHyokiLen;
			kyo->imiSize = imi.imiSize;
			kyo->bunyaSize = imi.bunyaSize;
			kyo->catPos = top + kyoBufUsed;
			kyo->learnPos = kyo->catPos + cat.systemSize;
			kyo->imiPos = kyo->learnPos + cat.userSize;
			kyo->hyokiPos = kyo->imiPos + imiSize;
			kyo->bunyaPos = kyo->hyokiPos + findHyokiLen * 2;
			if (cat.systemSize || cat.userSize || imiSize > 0)
				kyo->kind = KYOKIND_DIC;
			else
				kyo->kind = KYOKIND_NONE;
			if (imiSize > 0)
				copynum(imiSize, imiBuf, &kyoBuf[kyo->imiPos]);
			if (imi.bunyaSize)
				copynum(imi.bunyaSize, bunyaBuf, &kyoBuf[kyo->bunyaPos]);
			copynum_w(findHyokiLen, findHyoki, (unsigned short *)&kyoBuf[kyo->hyokiPos]);
			CatDicGetHin(kyo->hinsi);
			kyoBufUsed += cat.systemSize + cat.userSize + imiSize + imi.bunyaSize + findHyokiLen * 2;
			num++;
			if (catMode == CATMODE_AGN_KAKU && kyoGroup != KYOGROUP_A)
				cat.size = 0;
			else
				cat.size = KYOBUF_GROUP - kyoBufUsed;
			cat.buf = &kyoBuf[top + kyoBufUsed];
			if (mode == CATDIC_TANGO)
				break;
		} else {
			break;
		}
	}
	afterMeishiOk = saveAfterMeishiOk;
	setubiMask = saveSetubiMask;
	kyoTbl[first + num].kind = KYOKIND_END;
	if (num > 0)
		return 1;
	else
		return 0;
}

/* The first word (CATDIC_FIRST), or the next one. Returns 0 if there is none. */
int CAnalysis::CatDicGet(tagIMIGET *imi, tagCATGET *cat, short mode, short order)
{
	tagDICGET get;
	unsigned char mask[16];
	unsigned char hinsi[16];
	short result;

	copynum(HINSI_WORD_SIZE, findHinsiMask, mask);
	get.yomi = findYomi;
	get.hyoki = findHyoki;
	get.kakari = mask;
	get.hinsi = hinsi;
	imi->imiSize = IMI_SIZE_MAX;
	imi->bunyaSize = BUNYA_SIZE_MAX;
	if (mode == CATDIC_TANGO) {
		get.okuri = dicHyokiNo;
		if (GetCatHyokiNo(&get, imi, cat)) {
			if (!get.found)
				return 0;
			CatDicGetBase(&get);
			return 1;
		}
		return 0;
	}

	switch (order) {
	case CATDIC_FIRST:
		if (GetCatFirst(&get, imi, cat)) {
			if (get.found == 1) {
				result = 1;
				CatDicGetBase(&get);
				while (!(HinMatch() == 1 && CatDicHyokiMatch(mode, &get))) {
					imi->imiSize = IMI_SIZE_MAX;
					imi->bunyaSize = BUNYA_SIZE_MAX;
					if (GetCatNext(&get, imi, cat) != 1) {
						result = 0;
						break;
					}
					if (!get.found) {
						result = 0;
						break;
					}
					CatDicGetBase(&get);
				}
			} else {
				result = 0;
			}
		} else {
			result = 0;
		}
		break;
	case CATDIC_NEXT:
		for (;;) {
			if (GetCatNext(&get, imi, cat)) {
				if (!get.found) {
					result = 0;
					break;
				}
				CatDicGetBase(&get);
				if (HinMatch() == 1 && CatDicHyokiMatch(mode, &get)) {
					result = 1;
					break;
				} else {
					imi->imiSize = IMI_SIZE_MAX;
					imi->bunyaSize = BUNYA_SIZE_MAX;
				}
			} else {
				result = 0;
				break;
			}
		}
		break;
	default:
		result = 0;
		break;
	}
	return result;
}

int CAnalysis::CatDicHyokiMatch(short mode, const tagDICGET *get)
{
	if (mode != CATDIC_HYOKI)
		return 1;
	return HyokiMatch(get);
}

/* Whether the word is in yomi: that of the phrase P and those of the new examination are in dicYomi. */
int CAnalysis::CatDicIsNormalCat()
{
	if (catMode == CATMODE_AGN_KKR || catMode == CATMODE_AGN_KAKU
	    || (kyoGroup == KYOGROUP_A && (catMode == CATMODE_PC || catMode == CATMODE_PB)))
		return 0;
	else
		return 1;
}

/* Sets findYomi; str receives the word in the reading. Returns 0 if a character of it is not to be converted. */
int CAnalysis::CatDicSetYomi(unsigned char **str)
{
	unsigned char *src;
	unsigned char *attr;
	register short pos;
	register short len;

	if (CatDicIsNormalCat()) {
		src = yomi;
		attr = yomiAttr;
	} else {
		src = dicYomi;
		attr = dicYomiAttr;
	}
	*str = src + dicYomiStart;
	for (pos = dicYomiStart, len = 0; pos <= dicYomiEnd; pos++, len++) {
		if (attr[pos] & YOMI_FIXED)
			return 0;
		findYomi[len] = src[pos];
	}
	findYomi[len] = 0;
	return 1;
}

/* What was found goes where HinMatch() looks for it. */
void CAnalysis::CatDicGetBase(tagDICGET *get)
{
	findHyokiNo = get->okuri;
	findHyokiLen = get->hyokiLen;
	copynum(HINSI_ANL_SIZE, get->hinsi, findHinsi);
}

/* The parts of speech of the word found that the candidate can have. */
void CAnalysis::CatDicGetHin(unsigned char *hinsi)
{
	m0string(hinsi, 16);
	copynum(HINSI_WORD_SIZE, findHinsi, hinsi);
	hinsi[HINPOS_MEISHI] = hinsi[HINPOS_MEISHI] & findHinsiMask[HINPOS_MEISHI];
	hinsi[HINPOS_FUKUSHI] = hinsi[HINPOS_FUKUSHI] & findHinsiMask[HINPOS_FUKUSHI];
	hinsi[HINPOS_DOSHI] = hinsi[HINPOS_DOSHI] & findHinsiMask[HINPOS_DOSHI];
	hinsi[HINPOS_GODAN] = dicKoho->hinsi[HINPOS_GODAN];
	hinsi[HINPOS_GODAN2] = dicKoho->hinsi[HINPOS_GODAN2];
	/* For a proper noun, the kinds of name that it is not to be taken for. */
	if (hinsi[HINPOS_MEISHI] & ANLHIN_MEISHI && hinsi[HINPOS_KOYU] & ANLHIN_KOYU_MASK)
		hinsi[HINPOS_GODAN2] = findHinsi[HINPOS_GODAN];
	hinsi[HINPOS_KATUYOU] = dicKoho->hinsi[HINPOS_KATUYOU];
}

/*
 * Adds to the meanings of a proper noun those of its kind (pronounImi) and puts the number of all before them. Returns
 * the size in bytes, 0 if there is none.
 */
int CAnalysis::CatDicGetImi(tagIMIGET *imi)
{
	unsigned char koyu;
	register short size;

	size = imi->imiSize;
	if (findHinsi[HINPOS_MEISHI] & ANLHIN_MEISHI) {
		if (findHinsi[HINPOS_GODAN] & KOYU_EXCEPT)
			koyu = findHinsi[HINPOS_KOYU] & ~findHinsi[HINPOS_GODAN];
		else
			koyu = findHinsi[HINPOS_KOYU];
	} else {
		koyu = 0;
	}
	if (koyu & ANLHIN_KOYU_SEI) {
		imi->imi[size++] = pronounImi[0][0];
		imi->imi[size++] = pronounImi[0][1];
	}
	if (koyu & ANLHIN_KOYU_MEI) {
		imi->imi[size++] = pronounImi[1][0];
		imi->imi[size++] = pronounImi[1][1];
	}
	if (koyu & ANLHIN_KOYU_HOKA) {
		imi->imi[size++] = pronounImi[2][0];
		imi->imi[size++] = pronounImi[2][1];
	}
	if (koyu & ANLHIN_KOYU_CHIMEI) {
		imi->imi[size++] = pronounImi[3][0];
		imi->imi[size++] = pronounImi[3][1];
	}
	if (koyu & ANLHIN_KOYU_SOSHIKI) {
		imi->imi[size++] = pronounImi[4][0];
		imi->imi[size++] = pronounImi[4][1];
	}
	if (koyu & ANLHIN_KOYU_SHOHIN) {
		imi->imi[size++] = pronounImi[5][0];
		imi->imi[size++] = pronounImi[5][1];
	}
	if (size > 0) {
		copynum(size, imi->imi, &imi->imi[1]);
		imi->imi[0] = size / 2;
		size++;
	}
	return size;
}

/* The meanings of the proper nouns: a person (family name, given name, other), a place, an organization, a product. */
void CAnalysis::CatDicProNounImi()
{
	pronounImi[0][1] = 1;
	pronounImi[0][0] = IMI_HUMAN;
	pronounImi[1][1] = 2;
	pronounImi[1][0] = IMI_HUMAN;
	pronounImi[2][1] = 3;
	pronounImi[2][0] = IMI_HUMAN;
	pronounImi[3][1] = 1;
	pronounImi[3][0] = IMI_CHIMEI;
	pronounImi[4][1] = 1;
	pronounImi[4][0] = IMI_SOSHIKI;
	pronounImi[5][1] = 1;
	pronounImi[5][0] = IMI_SHOHIN;
	imiHuman[1] = ZOKUSEI_ANY;
	imiHuman[0] = IMI_HUMAN;
}

/* Copies a string of 16-bit characters that has the high byte first; `size` in bytes. */
void CAnalysis::dCopyBtoWMemory(unsigned short *dst, unsigned char *src, unsigned long size)
{
	unsigned short c;
	unsigned long i;

	for (i = 0; i * 2 < size; i++) {
		c = src[i * 2];
		dst[i] = (c << 8 & 0xFF00) + src[i * 2 + 1];
	}
}
