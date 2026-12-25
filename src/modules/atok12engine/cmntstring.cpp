/*
 * CCmntString: the text of the comments that the dictionaries have on some words: a note of the user, the warning that
 * a word is a trademark, the words to use instead. One of these can also replace the word by itself.
 */

#include "consthin.h"
#include "constnum.h"
#include "constflag.h"
#include "constatok.h"
#include "constlim.h"
#include "canalysis.h"
#include "cmntstring.h"
#include "cmanager.h"
#include "dicget.h"
#include "hinsianl.h"
#include "isvalidcmnt.h"
#include "kouseidata.h"
#include "mstrlen.h"

/* "replace: " */
unsigned short pwzCmntSubst[] = { 0x7F6E, 0x63DB, 0xFF1A, 0 };
/* "there are words to replace it" */
unsigned short pwzCmntSubstOnly[] = { 0x7F6E, 0x63DB, 0x5019, 0x88DC, 0x6709, 0x308A, 0 };
/* an arrow */
unsigned short pwzCmntSubstMark[] = { 0x2192, 0 };
/* a comma */
unsigned short pwzCmntSubstDelimiter[] = { 0xFF0C, 0 };

CCmntString::CCmntString(CConvertEngine *engine, CAnalysis *analysis, CAtokDic *dic)
{
	this->engine = engine;
	this->analysis = analysis;
	this->dic = dic;
}

CCmntString::~CCmntString()
{}

void CCmntString::initCmnt(short no)
{
	short i;

	single = 0;
	withSubst = 0;
	if (no == 0) {
		m0string(strBuf, sizeof(strBuf));
		m0string(stopTbl, sizeof(stopTbl));
		m0string(kouseiLen, sizeof(kouseiLen));
	} else if (no < BUNSETU_MAX) {
		m0string(&strBuf[stopTbl[no]], (CMNT_BUF_LEN - stopTbl[no]) * sizeof(strBuf[0]));
		for (i = no + 1; i < BUNSETU_MAX + 1; i++)
			stopTbl[i] = stopTbl[no];
		m0string(&kouseiLen[no], (BUNSETU_MAX - no) * sizeof(kouseiLen[0]));
	}
}

int CCmntString::updateAllCmnt()
{
	int found;
	short i;

	found = 0;
	if (!engine->userCmntOn && !engine->systemCmntOn)
		return 0;
	single = 0;
	if (engine->manager->cmntGuideOn == 1)
		withSubst = 1;
	else
		withSubst = 0;
	for (i = engine->bunsetuStart; i < engine->bunsetuStart + engine->bunsetuNum; i++) {
		if (engine->bunsetu[i].hyokiNo & HYOKINO_SUBST)
			found |= 1;
		else
			found |= SearchAllCmntAt(i, 0);
	}
	return found;
}

int CCmntString::updateCmnt(short no)
{
	if (!engine->userCmntOn && !engine->systemCmntOn)
		return 0;
	clearWordCmntStr(no);
	if (engine->manager->cmntGuideOn == 1)
		withSubst = 1;
	else
		withSubst = 0;
	single = 1;
	if (engine->bunsetu[no].hyokiNo & HYOKINO_SUBST)
		return 0;
	if (!(engine->bunsetu[no].hyokiNo & HYOKINO_CMNT))
		return 0;
	return SearchAllCmntAt(no, 1);
}

const unsigned short *CCmntString::getCmntStr(short no) const
{
	if (stopTbl[no] < 0)
		return 0;
	return &strBuf[stopTbl[no]];
}

const unsigned short *CCmntString::getWordCmntStr(short no) const
{
	if (stopTbl[no] < 0)
		return 0;
	return &strBuf[stopTbl[no] + kouseiLen[no]];
}

const unsigned short *CCmntString::getKouseiCmntStr(short no) const
{
	if (stopTbl[no] < 0)
		return 0;
	return &strBuf[stopTbl[no]];
}

short CCmntString::getCmntStrLen(short no) const
{
	if (no < 0 || engine->bunsetuStart + engine->bunsetuNum <= no)
		return 0;
	if (stopTbl[no] < 0)
		return 0;

	const short len = stopTbl[no + 1] - stopTbl[no];

	if (len < 0 || stopTbl[no] > CMNT_BUF_LEN || stopTbl[no + 1] > CMNT_BUF_LEN)
		return 0;
	return len;
}

short CCmntString::getWordCmntStrLen(short no) const
{
	if (stopTbl[no] < 0)
		return 0;

	const short len = getCmntStrLen(no) - getKouseiCmntStrLen(no);

	if (len < 0)
		return 0;
	return len;
}

short CCmntString::getKouseiCmntStrLen(short no) const
{
	if (stopTbl[no] < 0)
		return 0;
	if (no < 0 || engine->bunsetuStart + engine->bunsetuNum <= no)
		return 0;
	return kouseiLen[no];
}

void CCmntString::moveCmntLeft(short n)
{
	if (engine->bunsetuStart + engine->bunsetuNum <= n) {
		initCmnt(0);
	} else if (n > 0) {
		const short total = engine->bunsetuStart + engine->bunsetuNum;
		const short start = stopTbl[n];
		short i;

		if (start > 0)
			copynum((stopTbl[total] - start + 1) * sizeof(strBuf[0]), &strBuf[start], strBuf);
		copynum((total - n) * sizeof(stopTbl[0]), &stopTbl[n + 1], &stopTbl[1]);
		for (i = 1; i <= total - n; i++)
			stopTbl[i] -= start;
		copynum((total - n) * sizeof(kouseiLen[0]), &kouseiLen[n], kouseiLen);
		initCmnt(total - n);
	}
}

int CCmntString::setWordCmntStr(short no, const unsigned short *str)
{
	clearWordCmntStr(no);
	return addWordCmntStr(no, str);
}

int CCmntString::setKouseiCmntStr(short no, const unsigned short *str)
{
	clearKouseiCmntStr(no);
	return addKouseiCmntStr(no, str);
}

int CCmntString::addWordCmntStr(short no, const unsigned short *str)
{
	short len;
	short pos;

	len = mstrlen_w(str);
	if (!len)
		return 1;
	if (!getCmntStrLen(no)) {
		pos = stopTbl[no];
		len = insertCmntBuf(no, pos, len);
		if (!len)
			return 0;
		copynum_w(len, str, &strBuf[pos]);
	} else {
		if (IsSameCommentExist(str, len, getWordCmntStr(no), getWordCmntStrLen(no)))
			return 1;
		pos = stopTbl[no + 1];
		if (getCmntStrLen(no) == kouseiLen[no])
			kouseiLen[no]++; /* it counts its separator too, if a comment of the word follows */
		len = insertCmntBuf(no, pos, len + 1);
		if (!len)
			return 0;
		len--;
		strBuf[pos++] = CMNT_SEPARATOR;
		copynum_w(len, str, &strBuf[pos]);
	}
	return 1;
}

int CCmntString::addKouseiCmntStr(short no, const unsigned short *str)
{
	short len;
	short pos;

	len = mstrlen_w(str);
	if (!getCmntStrLen(no)) {
		pos = stopTbl[no];
		len = insertCmntBuf(no, pos, len);
		if (!len)
			return 0;
		copynum_w(len, str, &strBuf[pos]);
		kouseiLen[no] = len;
	} else {
		if (IsSameCommentExist(str, len, getKouseiCmntStr(no), getKouseiCmntStrLen(no)))
			return 1;
		pos = stopTbl[no];
		len = insertCmntBuf(no, pos, len + 1);
		if (!len)
			return 0;
		len--;
		copynum_w(len, str, &strBuf[pos]);
		strBuf[pos + len] = CMNT_SEPARATOR;
		kouseiLen[no] += len + 1;
	}
	return 1;
}

void CCmntString::clearWordCmntStr(short no)
{
	if (!getCmntStrLen(no) || getCmntStrLen(no) == kouseiLen[no])
		return;

	const short len = getCmntStrLen(no) - kouseiLen[no];

	if (kouseiLen[no] == 0) {
		deleteCmntBuf(no, stopTbl[no], len);
	} else {
		/* with the separator */
		deleteCmntBuf(no, stopTbl[no] + kouseiLen[no] - 1, len + 1);
		kouseiLen[no]--;
	}
}

void CCmntString::clearKouseiCmntStr(short no)
{
	if (!getCmntStrLen(no) || !kouseiLen[no])
		return;

	const short wordLen = getCmntStrLen(no) - kouseiLen[no];

	if (!wordLen) {
		deleteCmntBuf(no, stopTbl[no], getCmntStrLen(no));
		kouseiLen[no] = 0;
	} else {
		deleteCmntBuf(no, stopTbl[no], kouseiLen[no]);
		kouseiLen[no] = 0;
	}
}

short CCmntString::insertCmntBuf(short no, short pos, short n)
{
	const short total = engine->bunsetuStart + engine->bunsetuNum;
	short i;

	if (!n)
		return 0;
	if (n > 0 && stopTbl[total] + n + 1 > CMNT_BUF_LEN) {
		n = CMNT_BUF_LEN - 1 - stopTbl[total];
		if (n <= 1)
			return 0;
	} else if (n < 0 && pos + n < 0) {
		return 0;
	}
	if (n > 0) {
		if (getCmntStrLen(no) + n > CMNT_TEXT_MAX) {
			n = (int)CMNT_TEXT_MAX - getCmntStrLen(no);
			if (n <= 1)
				return 0;
		}
	} else if (getCmntStrLen(no) + n < 0) {
		return 0;
	}
	copynum((stopTbl[total] - pos + 1) * sizeof(strBuf[0]), &strBuf[pos], &strBuf[pos + n]);
	for (i = no + 1; i < BUNSETU_MAX + 1; i++)
		stopTbl[i] += n;
	return n;
}

short CCmntString::deleteCmntBuf(short no, short pos, short n)
{
	return insertCmntBuf(no, pos + n, -n);
}

/*
 * Looks among the words of the reading for the one of the phrase, and takes its comments. A word can be replaced
 * (substWord) only when all the phrases are looked at, and if no comment was found for it before.
 */
int CCmntString::SearchAllCmntAt(short no, int anyHinsi)
{
	int found = 0;
	int any = anyHinsi;
	int substWord;
	tagCMNTGET cmnt;
	tagDICGET get;
	unsigned char hinsi[16];

	if (!anyHinsi && !(engine->bunsetu[no].hyokiNo & HYOKINO_CMNT))
		substWord = 1;
	else
		substWord = 0;
	clearWordCmntStr(no);
	if ((engine->bunsetu[no].hyokiNo & HYOKINO_NO_DIC_CMNT)
	    && (!(engine->bunsetu[no].hyokiNo & HYOKINO_SOTO) || !(engine->bunsetu[no].hyokiNo & HYOKINO_CMNT)))
		return 0;
	if ((engine->bunsetu[no].hinsi[HINANL_POS_APPINFO] & ANLHIN_NO_SYSTEM_CMNT)
	    && (engine->bunsetu[no].hinsi[HINANL_POS_APPINFO] & ANLHIN_NO_USER_CMNT))
		return 0;
	analysis->SetDicgetForCmnt(no, &get, any);
	copynum(HINSI_ANL_SIZE, get.kakari, hinsi);
	for (get.okuri = 0;; get.okuri++) {
		get.okuri &= HYOKINO_MASK;
		copynum(HINSI_ANL_SIZE, hinsi, get.kakari);
		if (!(get.okuri == 0 ? analysis->GetFirst(&get, 0) : analysis->GetNext(&get, 0)))
			return 0;
		if (!get.found)
			break;
		if ((get.hinsi[HINANL_POS_APPINFO] & ANLHIN_NO_SYSTEM_CMNT)
		    && (get.hinsi[HINANL_POS_APPINFO] & ANLHIN_NO_USER_CMNT))
			return 0;
		if (analysis->CmntTangoMatch(no, get, anyHinsi)) {
			copynum(HINSI_ANL_SIZE, get.hinsi, get.kakari);
			if (!analysis->GetCmntFirst(&get, &cmnt, 0))
				return 0;
			if (get.found) {
				do {
					if (bIsValidCmnt(cmnt, engine, no)) {
						if (!SetCmntInfo(no, &cmnt, substWord, &found))
							return found;
					}
					if (!analysis->GetCmntNext(&get, &cmnt))
						return 0;
				} while (get.found);
			}
		}
	}
	return found;
}

int CCmntString::SetCmntInfo(short no, const tagCMNTGET *cmnt, int substWord, int *found)
{
	unsigned short *const str = new unsigned short[CMNT_TEXT_MAX + 1];

	str[0] = 0;
	if (cmnt->subKosu > CMNT_KOSU_MAX) {
		*found = 0;
		delete str;
		return 0;
	}
	if (substWord && bIsAutoSubstCmnt(*cmnt)) {
		if (SetAutoSubstWord(no, cmnt, str))
			*found = 1;
		delete str;
		return 0;
	} else if (MakeCmntStr(*cmnt, str, 0, withSubst)) {
		if (addWordCmntStr(no, str)) {
			engine->bunsetu[no].hyokiNo |= HYOKINO_CMNT;
			engine->bunsetu[no].cmntSet = 1;
			*found = 1;
		}
	}
	delete str;
	return 1;
}

int CCmntString::MakeCmntStr(const tagCMNTGET &cmnt, unsigned short *dst, int substed, int withSubst)
{
	int made;

	made = 0;
	dst[0] = 0;
	if (bIsUserCmnt(cmnt.id)) {
		if (cmnt.str[0]) {
			mstrcpy_w(dst, cmnt.str);
			made = 1;
			if (withSubst && cmnt.subKosu)
				MakeSubstStr(cmnt, dst);
		} else if (cmnt.str) { /* redundant as written */
			mstrcpy_w(dst, pwzCmntSubstOnly);
			made = 1;
		} else {
			/* nothing to show */
		}
	} else if (bIsSystemCmnt(cmnt.id)) {
		if (!bIsKouseiDataCmnt(cmnt)) {
			mstrcpy_w(dst, getSystemCmntStr(cmnt));
			made = 1;
			if (withSubst && cmnt.subKosu)
				MakeSubstStr(cmnt, dst);
		}
	} else {
		/* unknown */
	}
	if (made && substed) {
		if (dst[0]) {
			const short len = mstrlen_w(dst); /* redundant as written */
			const short headLen = mstrlen_w(pwzCmntSubst);

			copynum_w(mstrlen_w(dst) + 1, dst, dst + headLen);
			copynum_w(headLen, pwzCmntSubst, dst);
		} else { /* redundant as written */
			mstrcpy_w(dst, pwzCmntSubstOnly);
		}
	}
	return made;
}

/* Adds the words that can replace this one: an arrow, then the sub strings with commas. */
void CCmntString::MakeSubstStr(const tagCMNTGET &cmnt, unsigned short *dst)
{
	int i;
	int j;
	short pos[CMNT_KOSU_MAX];
	unsigned short *const sub = new unsigned short[CMNT_STR_LEN + 1];
	short len;
	short subLen;

	if (!sub)
		return;
	mstrcat_w(dst, pwzCmntSubstMark);
	len = mstrlen_w(dst);
	for (i = 0; i < cmnt.subKosu; i++) {
		subLen = mstrcpy_w(sub, cmnt.sub[i]);
		if (engine->unityHyoki)
			analysis->zenHanUnityHyoki(sub, &subLen);
		if (subLen <= 0 || subLen > CMNT_STR_LEN)
			continue;
		if (len + subLen + (i > 0 ? 1 : 0) > CMNT_TEXT_MAX) {
			subLen = CMNT_TEXT_MAX - len - (i > 0);
			if (subLen <= 0) {
				dst[len] = 0;
				break;
			}
		}
		pos[i] = len;
		if (i == 0) {
			copynum(subLen * sizeof(sub[0]), sub, &dst[len]);
			len += subLen;
		} else {
			const int delimiterLen = 1;
			int same;

			/* NOTE: bug: pos has the place of the comma, not of the string: equal ones are shown twice */
			same = 0;
			for (j = 0; j < i; j++) {
				if (subLen + 1 == pos[j + 1] - pos[j] && ystrcmp_w(sub, &dst[pos[j]]) >= 0) {
					same = 1;
					break;
				}
			}
			if (!same) {
				copynum_w(delimiterLen, pwzCmntSubstDelimiter, &dst[len]);
				copynum_w(subLen, sub, &dst[len + delimiterLen]);
				len += subLen + delimiterLen;
			}
		}
		dst[len] = 0;
	}
	delete[] sub;
}

/*
 * Replaces the word of the phrase with the first sub string of its comment. Returns 0 if it is empty, too long or has
 * no room.
 */
int CCmntString::SetAutoSubstWord(short no, const tagCMNTGET *cmnt, unsigned short *dst)
{
	int done;
	unsigned short str[CMNT_STR_LEN + 1];
	short len;

	done = 0;
	len = mstrcpy_w(str, cmnt->sub[0]);
	if (engine->unityHyoki)
		analysis->zenHanUnityHyoki(str, &len);
	if (cmnt->subKosu && cmnt->subKosu <= CMNT_KOSU_MAX && len > 0 && len <= CMNT_SUBST_MAX) {
		if (SubstituteGokanString(no, str)) {
			engine->bunsetu[no].hyokiNo |= HYOKINO_CMNT;
			engine->bunsetu[no].hyokiNo |= HYOKINO_SUBST;
			engine->bunsetu[no].cmntSet = 1;
			done = 1;
			if (MakeCmntStr(*cmnt, dst, 1, 0)) {
				if (!setWordCmntStr(no, dst))
					;
			} else {
				/* The word is replaced all the same */
			}
		}
	} else {
		/* Empty, or too long for a word */
	}
	return done;
}

/* Puts str in the place of the word of the phrase `no`; its attached words stay. Returns 0 if there is no room. */
int CCmntString::SubstituteGokanString(short no, const unsigned short *str)
{
	short i;
	const short len = mstrlen_w(str);
	const short oldLen = engine->bunsetu[no].hyokiSize / 2;
	const short size = engine->hyokiPos[no + 1] - engine->hyokiPos[no];

#define HYOKI_AT(no) ((unsigned short *)((unsigned char *)engine->hyoki + engine->hyokiPos[no]))

	if (len <= 0 || len > CMNT_STR_LEN)
		return 0;
	if (size + len - oldLen > (int)CMNT_TEXT_MAX
	    || engine->hyokiStart + engine->hyokiSize + (len - oldLen) * sizeof(*str) > HYOKI_SIZE_MAX)
		return 0;
	copynum_w((engine->hyokiPos[engine->bunsetuStart + engine->bunsetuNum] - engine->hyokiPos[no]) / sizeof(*str)
	        - oldLen,
	    HYOKI_AT(no) + oldLen, HYOKI_AT(no) + len);
	copynum_w(len, str, HYOKI_AT(no));
	engine->bunsetu[no].hyokiSize = len * 2;
	/* hyokiPos counts from the first phrase that is not decided: if `no` is before it, that one moves. */
	if (engine->bunsetuStart <= no) {
		for (i = no + 1; i <= engine->bunsetuStart + engine->bunsetuNum; i++)
			engine->hyokiPos[i] += (len - oldLen) * 2;
		engine->hyokiSize = engine->hyokiPos[engine->bunsetuStart + engine->bunsetuNum];
	} else {
		for (i = no; i >= 0; i--)
			engine->hyokiPos[i] -= (len - oldLen) * 2;
		engine->hyoki += len - oldLen;
		engine->hyokiStart += (len - oldLen) * 2;
	}
	engine->manager->hyokiSize = engine->hyokiStart + engine->hyokiSize;
	return 1;

#undef HYOKI_AT
}

const unsigned short *CCmntString::getSystemCmntStr(const tagCMNTGET &cmnt)
{
	if (!bIsSystemCmnt(cmnt.id))
		return 0;
	switch (cmnt.id) {
	case CMNT_SYOUHYOU:
		return cwzCmntSyouhyou;
	}
	return 0;
}
