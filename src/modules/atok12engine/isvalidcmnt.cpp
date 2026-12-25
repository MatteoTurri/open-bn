/*
 * The comments that the dictionaries have on a word: which kinds the user wants to see, what each kind is for, and how
 * the word of a phrase is found again in the dictionaries to read its comments.
 */

#include "constatok.h"
#include "consthin.h"
#include "constnum.h"
#include "constflag.h"
#include "constlim.h"
#include "canalysis.h"
#include "isvalidcmnt.h"
#include "cconvertengine.h"
#include "cmntmanager.h"
#include "dicget.h"
#include "hinsianl.h"
#include "kouseidata.h"
#include "mstrlen.h"

int bIsValidCmnt(const tagCMNTGET &cmnt, const CConvertEngine *engine, int no)
{
	if (!bChkCmntID(cmnt.id))
		return 0;
	if (bIsUserCmnt(cmnt.id) && !engine->userCmntOn) {
		return 0;
	} else if (bIsSystemCmnt(cmnt.id)) {
		if (!engine->systemCmntOn) {
			return 0;
		} else {
			switch (cmnt.id) {
			case CMNT_WRONG_KANA:
			case CMNT_KYOYOU_KANA:
			case CMNT_REKISI_KANA:
				if (!engine->kanaCmntOn)
					return 0;
				break;
			case CMNT_SYOUHYOU:
				if (!engine->syouhyouCmntOn)
					return 0;
				break;
			case CMNT_GOYOU:
				if (!engine->goyouCmntOn)
					return 0;
				break;
			}
		}
	}
	if (no >= 0 && no + 1 < engine->bunsetuStart + engine->bunsetuNum && cmnt.id == CMNT_SYOUHYOU && cmnt.subKosu) {
		int i;
		int j;
		const int nextLen = /* redundant as written */
		    (engine->hyokiPos[engine->bunsetuStart + engine->bunsetuNum] - engine->hyokiPos[no + 1])
		    / sizeof(unsigned short);
		/* NOTE: bug: hyokiStart is not added: it is another phrase, if some are decided already */
		const unsigned short *const next = (const unsigned short *)&engine->hyokiBuf[engine->hyokiPos[no + 1]];

		for (i = 0; i < cmnt.subKosu; i++) {
			for (j = 0; apwzSyouhyouException[j]; j += 2) {
				if (!apwzSyouhyouException[j + 1])
					break;
				if (ystrcmp_w(cmnt.sub[i], apwzSyouhyouException[j]) == 1
				    && ystrcmp_w(apwzSyouhyouException[j + 1], next) >= 0)
					return 0;
			}
		}
	}
	return 1;
}

int bIsNormalCmnt(const tagCMNTGET &cmnt)
{
	if (bIsUserCmnt(cmnt.id)) {
		return 1;
	} else if (bIsSystemCmnt(cmnt.id)) {
		if (cmnt.id == CMNT_SYOUHYOU) {
			return 1;
		}
	} else {
		/* unknown */
	}
	return 0;
}

int bIsKouseiDataCmnt(const tagCMNTGET &cmnt)
{
	if (bIsSystemCmnt(cmnt.id)) {
		switch (cmnt.id) {
		case CMNT_WRONG_KANA:
		case CMNT_KYOYOU_KANA:
		case CMNT_REKISI_KANA:
			return 1;
			break; /* redundant as written; the same below */
		case CMNT_SYOUHYOU:
			break;
		case CMNT_GOYOU:
			return 1;
			break;
		}
	}
	return 0;
}

int bIsAutoSubstCmnt(const tagCMNTGET &cmnt)
{
	int subst;

	if (bIsUserCmnt(cmnt.id)) {
		subst = cmnt.autoSubst;
	} else if (bIsSystemCmnt(cmnt.id)) {
		/* Never, with or without sub strings */
		if (!cmnt.subKosu)
			subst = 0;
		else
			subst = 0;
	}
	if (subst && cmnt.subKosu && cmnt.subKosu <= CMNT_KOSU_MAX && cmnt.sub[0]) {
		return 1;
	} else {
		/* only shown */
	}
	return 0;
}

int IsSameCommentExist(const unsigned short *cmnt, short len, const unsigned short *list, short listLen)
{
	short i;
	short n;
	short j;

	if (!listLen)
		return 0;
	for (i = 0; i < listLen; i += n + 1) {
		if (listLen - i < len)
			return 0;
		for (n = 1; list[i + n] != CMNT_SEPARATOR; n++) {
			if (listLen <= i + n)
				break;
		}
		if (len == n) {
			for (j = 0; j < n; j++) {
				if (cmnt[j] != list[i + j])
					break;
			}
			if (j >= n)
				return 1;
		}
	}
	return 0;
}

int CAnalysis::ReadCmntData(tagCMNTGET *cmnt, int first)
{
	tagDICGET get;
	unsigned char hinsi[16];

	if (findHyokiNo & HYOKINO_NO_DIC_CMNT)
		return 0;
	get.yomi = findYomi;
	get.kakari = findHinsi;
	get.okuri = findHyokiNo & HYOKINO_MASK;
	get.hyoki = 0;
	get.hinsi = hinsi;
	do {
		if (!(first ? GetCmntFirst(&get, cmnt, 0) : GetCmntNext(&get, cmnt)))
			return 0;
		if (get.found && bIsValidCmnt(*cmnt, engine, -1) && cmnt->subKosu <= CMNT_KOSU_MAX) {
			if (bIsNormalCmnt(*cmnt))
				return 1;
			else if (bIsKouseiDataCmnt(*cmnt))
				cmntManager->setKouseiCmntInJikohoFlagAt(engine->bunsetuStart);
		}
		first = 0;
	} while (get.found);
	return 0;
}

void CAnalysis::SetDicgetForCmnt(short no, tagDICGET *get, int anyHinsi)
{
	int i;
	const unsigned char *const hinsi = engine->bunsetu[no].hinsi;
	const short len = engine->yomiPos[no + 1] - engine->yomiPos[no] - engine->bunsetu[no].fuzoLen;

	copynum(len, engine->yomi + engine->yomiPos[no], findYomi);
	findYomi[len] = 0;
	get->yomi = findYomi;
	get->kakari = findHinsiMask;
	get->hinsi = findHinsi;
	if (anyHinsi) {
		mstring(get->kakari, HINSI_ANL_SIZE, 0xFF);
	} else {
		checkDicDoshi = 0;
		afterMeishiOk = 1;
		setubiMask = ANLHIN_SETSUBIGO | ANLHIN_JOSUSHI;
		m0string(get->kakari, HINSI_ANL_SIZE);
		for (i = HINANL_POS_APPINFO; i < HINSI_ANL_SIZE; i++)
			get->kakari[i] = hinsi[i];
		if (!(get->kakari[HINANL_POS_DOSHI] & ANLHIN_GODAN)) {
			for (i = HINANL_POS_GODAN; i < HINSI_ANL_SIZE; i++)
				get->kakari[i] = 0;
		}
		/* The dictionaries may have as a noun of one kind the word that the phrase has as one of the other. */
		if (get->kakari[HINANL_POS_MEISHI] & ANLHIN_MEISHI_FUTSU)
			get->kakari[HINANL_POS_MEISHI] |= ANLHIN_MEISHI_FUTSU;
		if (engine->bunsetu[no].hyokiNo == HYOKINO_SETTOGO && !get->kakari[HINANL_POS_MEISHI])
			get->kakari[HINANL_POS_MEISHI] |= ANLHIN_KANSUSHI;
		/* A word that the engine has registered by itself is looked for as a suffix and a prefix too. */
		if ((hinsi[HINANL_POS_MEISHI] & ANLHIN_MEISHI_FUTSU)
		    && ((hinsi[HINANL_POS_AUTO] & ANLHIN_AUTOKIND_MASK) == ANLHIN_AUTO_MITOROKU
		        || (hinsi[HINANL_POS_AUTO] & ANLHIN_AUTOKIND_MASK) == ANLHIN_AUTO_EIJI
		        || (hinsi[HINANL_POS_AUTO] & ANLHIN_AUTOKIND_MASK) == ANLHIN_AUTO_KATA
		        || (hinsi[HINANL_POS_AUTO] & ANLHIN_AUTOKIND_MASK) == ANLHIN_AUTO_HIRA))
			get->kakari[HINANL_POS_MEISHI] |=
			    ANLHIN_SETSUBIGO | ANLHIN_JOSUSHI | ANLHIN_SETTOGO | ANLHIN_KANSUSHI;
	}
	get->okuri = engine->bunsetu[no].hyokiNo & HYOKINO_MASK;
	get->hyoki = findHyoki;
}

int CAnalysis::CmntTangoMatch(short no, const tagDICGET &get, int tryKoho)
{
	if (get.hyokiLen * 2 != engine->bunsetu[no].hyokiSize)
		return 0;

	const unsigned short *const hyoki =
	    (const unsigned short *)((unsigned char *)engine->hyoki + engine->hyokiPos[no]);

	for (unsigned short i = 0; i < get.hyokiLen; i++) {
		if (get.hyoki[i] != hyoki[i])
			return 0;
	}
	if (tryKoho) {
		const short len = mstrlen(get.yomi);
		short j;

		for (j = 0; j < kohoNum; j++) {
			kohoCur = kohoOrder[j];
			if (koho[kohoCur].partLen[KOHOPART_WORD] == len
			    && SetDicHin(DICHIN_ALL, &koho[kohoCur], 0, &engine->yomi[engine->yomiPos[no]]) == 1
			    && HinMatch() != -1)
				return 1;
		}
	} else {
		if (HinMatch() != -1)
			return 1;
	}
	return 0;
}
