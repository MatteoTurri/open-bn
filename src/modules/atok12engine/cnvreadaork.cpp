/*
 * CManager: the conversion of the reading: what the user changes in it after it was typed (its characters, where the
 * phrase ends, its form), the texts that come back to be converted again, and the list of the candidates (koho) of a
 * phrase, with those that come from the history of the decisions.
 */

#include "consthin.h"
#include "constnum.h"
#include "constflag.h"
#include "constatok.h"
#include "constlim.h"
#include "canalysis.h"
#include "cmanager.h"
#include "cmntmanager.h"
#include "cabbrev.h"
#include "cdecisionbunsetu.h"
#include "kana.h"
#include "mstrlen.h"
#include "system.h"

/* The characters of CConvertEngine::reconvOrg. */
#define RCNV_ORG_MAX 80

/* A longer reading does not become another form as a whole: letters or kana. */
#define ATHEN_LEN_MAX 32

/* SetCatLearnK(): the phrase that was decided last: prevCat* */
#define CATLEARN_PREV 0xFFFF

/* The most phrases that GetDecHisUserComposition() joins. */
#define DECHIS_NUM_MAX 100

/* The candidate is the reading in another form (ato henkan). */
#define IS_ATOHENKAN(koho)                                                    \
	((koho).hyokiNo == HYOKINO_MITOUROKU                                      \
	    && (((koho).hinsi[HINPOS_AUTO] & ANLHIN_AUTOKIND_MASK) == ANLHIN_AUTO_EIJI \
	        || ((koho).hinsi[HINPOS_AUTO] & ANLHIN_AUTOKIND_MASK) == ANLHIN_AUTO_KATA \
	        || ((koho).hinsi[HINPOS_AUTO] & ANLHIN_AUTOKIND_MASK) == ANLHIN_AUTO_HIRA))

#define TEXT_CHAR(p) MAKEWORD((p)[0], (p)[1])
/* The first character of the written form of a candidate, and the last one of its word. */
#define KOHO_HEAD(no) TEXT_CHAR(&engine->jikohoText[Hpcal(no)])
#define KOHO_TAIL(no) TEXT_CHAR(&engine->jikohoText[Hpcal(no) + engine->jikoho[no].hyokiSize - 2])

/*
 * UCSCapitalCvtString(): the characters after which CAPITAL_WORDS begins another word.
 * NOTE: bug: 'A' is not one of them: with it, but without a sign, AtHenProc() gives the same form twice.
 */
#define IS_SIGN(c)                                                                  \
	(((c) >= ' ' && (c) < '0') || ((c) > '9' && (c) <= 'A') || ((c) > 'Z' && (c) <= '`') \
	    || ((c) > 'z' && (c) <= '~') || ((c) >= 0xA0 && (c) <= KANA_NAKATEN) || (c) == KANA_CHOON)

/* The keys were used in the wrong mode: writes what they give in the other one. */
void CManager::CnvReadAorK()
{
	CnvReadAxK(READKEY_SWAP);
}

void CManager::CnvReadAtoK()
{
	CnvReadAxK(READKEY_TO_KANA);
}

void CManager::CnvReadKtoA()
{
	CnvReadAxK(READKEY_TO_ALPHA);
}

void CManager::CnvReadAxK(short mode)
{
	short oldLen;
	short oldCursor;
	short newCursor;
	short max;
	short num;
	unsigned char str[READING_MAX + 1];
	unsigned char attr[READING_MAX + 1];
	unsigned char state[READING_MAX + 1];

	ChangeReadPreProc(&oldLen, &oldCursor);
	max = READING_MAX - (engine->yomiStart + engine->yomiLen); /* what is replaced counts too; the same below */
	if (engine->kanaInput)
		num = ChangeKanaReadSource(mode, oldLen, oldCursor, max, engine->yomi, engine->yomiAttr,
		    engine->yomiState, &inputLen, &newCursor, str, attr, state);
	else
		num = ChangeRomaReadSource(mode, oldLen, oldCursor, max, engine->yomi, engine->yomiAttr,
		    engine->yomiState, engine->romaji, engine->romajiPos, &inputLen, &newCursor, str, attr, state);
	if (!num) {
		inputLen = 0;
		if (inputState == INPUT_READING && cursor == engine->yomiLen)
			IbufBack();
	} else {
		ChangeReadProc(mode, oldLen, oldCursor, inputLen, newCursor, str, attr, state);
		SysDisp();
	}
}

/*
 * Another reading takes the place of the present one. If the text is one that is converted again (reconvOn), the list
 * of its candidates is shown, with the original text first if it is one of them.
 */
void CManager::CnvReadAny(short mode, short len, unsigned char *str)
{
	int i;
	short oldLen;
	short oldCursor;
	short max;
	unsigned char yomi[READING_MAX + 1];
	unsigned char attr[READING_MAX + 1];
	unsigned char state[READING_MAX + 1];
	unsigned short oldGuide = guide;
	unsigned short hyoki[HYOKI_SIZE_MAX / 2 + 1];

	ChangeReadPreProc(&oldLen, &oldCursor);
	max = READING_MAX - (engine->yomiStart + engine->yomiLen);
	if (len > max)
		return;
	SetSorenariKanaInfo(len, str, yomi, attr, state);
	if (mode != CHANGEREAD_KEEP)
		mode = CHANGEREAD_CONVERT;
	ChangeReadProc(mode, oldLen, oldCursor, len, len, yomi, attr, state);
	if (reconvOn && mode != CHANGEREAD_KEEP) {
		dispOff = 1;
		if (reconvOrgSize) {
			engine->reconvOrg = new unsigned short[RCNV_ORG_MAX + 1];
			if (engine->reconvOrg) {
				copynum_w(reconvOrgSize / sizeof(unsigned short), reconvHyoki, engine->reconvOrg);
				engine->reconvOrg[reconvOrgSize / sizeof(unsigned short)] = 0;
			}
		}
		JikohoInit();
		NextHen(1);
		reconvKoho = RECONVKOHO_OTHER;
		if (guide != GUIDE_NONE) {
			if (engine->reconvOrg) {
				for (i = 0; i < kohoNum; i++) {
					GetKohoStringW(1, i, hyoki);
					if (!Compare2StringW(hyoki, engine->reconvOrg)) {
						KohoListShift(i, 0);
						break;
					}
				}
			}
			GetKohoStringW(1, 0, hyoki);
			if (engine->reconvOrg && !Compare2StringW(hyoki, engine->reconvOrg))
				reconvKoho = RECONVKOHO_ORG;
			if (oldGuide == GUIDE_KOHO_ALL)
				guide = GUIDE_KOHO_ALL;
		}
		if (engine->reconvOrg) {
			delete engine->reconvOrg; /* an array, without delete[] */
			engine->reconvOrg = 0;
		}
		kohoCur = 0;
		JikohoDsp();
		dispOff = 0;
	}
	SysDisp();
	/* GUIDE_NONE has the bits of GUIDE_KOHO too; the same below */
	if (oldGuide == guide && guide & GUIDE_KOHO && mode != CHANGEREAD_KEEP)
		kohoListChanged = 1;
}

/* The client is to give the selected text: SetReConvertString(). */
void CManager::ReCnvPreProc()
{
	packKind = PACK_RECONVERT;
}

/* Converts again a text of the document: the parameters are those of CnvFake(). */
void CManager::ReCnvProc(short yomiLen, unsigned char *yomi, short hyokiSize, unsigned short *hyoki, short num,
    short *yomiPos, short *hyokiPos)
{
	dispOff = 1;
	CnvFake(yomiLen, yomi, hyokiSize, hyoki, num, yomiPos, hyokiPos);
	ToJyflg1_2(0);
	CnvProc();
	dispOff = 0;
	SysDisp();
}

/*
 * Converts again a text of the document, and shows the candidates. The text as it is goes first, but not if the
 * categories or the document have chosen the word, unless it is a noun and a name: ANLHIN_KOYU_SEI, _MEI, _HOKA.
 */
void CManager::ReCnvCandProc(short yomiLen, unsigned char *yomi, short hyokiSize, unsigned short *hyoki, short num,
    short *yomiPos, short *hyokiPos)
{
	unsigned short koho[HYOKI_SIZE_MAX / 2 + 1];
	int i;

	dispOff = 1; /* redundant as written */
	ReCnvProc(yomiLen, yomi, hyokiSize, hyoki, num, yomiPos, hyokiPos);
	NextHen(1);
	if (guide != GUIDE_NONE) {
		if ((!IsCatEffectBunsetu(0) && !docFeedOn)
		    || (engine->curBunsetu->hinsi[HINPOS_KOYU] & (ANLHIN_KOYU_SEI | ANLHIN_KOYU_MEI | ANLHIN_KOYU_HOKA)
		        && engine->curBunsetu->hinsi[HINPOS_MEISHI] & ANLHIN_MEISHI)) {
			for (i = 0; i < kohoNum; i++) {
				GetKohoStringW(1, i, koho);
				if (Compare2StringW(koho, hyoki) != -1) {
					KohoListShift(i, 0);
					break;
				}
			}
		}
		reconvOrgSize = 0;
		reconvWordSize = 0;
		GetKohoStringW(1, 0, koho);
		if (Compare2StringW(koho, hyoki) != -1) {
			reconvKoho = RECONVKOHO_ORG;
			reconvOrgSize = mstrlen_w(koho);
			reconvOrgSize *= 2;
			reconvWordSize = engine->jikoho[0].hyokiSize;
			if (reconvOrgSize > reconvHyokiSize) {
				reconvOrgSize = 0;
				reconvWordSize = 0;
			}
		}
	}
	dispOff = 0; /* redundant as written */
	kohoCur = 0;
	JikohoDsp();
}

/* Makes as if this text had been typed and converted: num phrases, that begin at yomiPos and hyokiPos (in bytes). */
void CManager::CnvFake(short yomiLen, unsigned char *yomi, short hyokiSize, unsigned short *hyoki, short num,
    short *yomiPos, short *hyokiPos)
{
	int i;

	ClearEditVals();
	SetFakeRead(yomiLen, yomi, 0);
	status = STATUS_CONVERSION;
	inputState = INPUT_READING;
	for (i = 0; i < num; i++) {
		engine->curBunsetu[i].hyokiSize = hyokiPos[i + 1] - hyokiPos[i];
		engine->curBunsetu[i].fuzoLen = 0;
		engine->curBunsetu[i].hyokiNo = HYOKINO_NO_DIC;
		engine->curBunsetu[i].route = 0;
		engine->curBunsetu[i].katuGobiLen = 0;
		engine->curBunsetu[i].kakari = 0;
		engine->curBunsetu[i].tangokanLen = 0;
		engine->curBunsetu[i].wordLenMax = 0;
		engine->curBunsetu[i].imiSize = 0;
		engine->curBunsetu[i].bunyaSize = 0;
		engine->curBunsetu[i].bunyaSet = 0;
		engine->curBunsetu[i].repNo = 0;
		engine->curBunsetu[i].reverseUndo = 0;
		engine->catSet[i] = 0;
		engine->catPos[i] = 0;
		engine->catTop[i] = 0;
		engine->catTop2[i] = 0;
		engine->catSize[i] = 0;
		engine->catSize2[i] = 0;
		engine->curYomiPos[i + 1] = yomiPos[i + 1];
		engine->curHyokiPos[i + 1] = hyokiPos[i + 1];
	}
	engine->bunsetuNum = num;
	engine->hyokiSize = hyokiSize;
	copynum(hyokiSize, hyoki, engine->hyoki);
	orgYomiLen = engine->curYomiPos[1];
	orgTangokanLen = 0;
	orgWordLenMax = 0;
	analysis->sepainit(SEPAINIT_ALL, 0, 0);
	SetKnblst(engine->curYomiPos[engine->bunsetuNum]);
	SetKnyest(engine->curYomiPos[engine->bunsetuNum]);
	inputState = INPUT_CONVERTED;
	SysDisp();
}

/* Puts these characters in the reading, at pos. */
int CManager::SetFakeRead(short len, unsigned char *str, short pos)
{
	short yomiLen;
	short romajiNum;
	unsigned char yomi[READING_MAX + 1];
	unsigned char attr[READING_MAX + 1];
	unsigned char state[READING_MAX + 1];
	int ret;

	SetSorenariKanaInfo(len, str, yomi, attr, state);
	inputLen = len;
	RomKanEx(yomi, attr, state, inputLen, newYomi, newYomiAttr, newYomiState, &yomiLen, &romajiNum,
	    engine->newRomajiPos);
	cursor = pos;
	ret = KanaStrInsert(yomiLen, romajiNum, newYomi, newYomiAttr, newYomiState, yomi, engine->newRomajiPos);
	inputLen = 0;
	inputCursor = 0;
	YomiPut();
	return ret;
}

/* len characters take the place of the first oldLen of the reading. */
void CManager::ChangeReadProc(short mode, short oldLen, short oldCursor, short len, short newCursor, unsigned char *str,
    unsigned char *attr, unsigned char *state)
{
	int i;
	short yomiLen;
	short diff;
	short newLen;
	short romajiNum;
	short pos;

	inputLen = len;
	yomiLen = engine->yomiLen;
	KanaStrDelete(0, oldLen);
	RomKanEx(str, attr, state, inputLen, newYomi, newYomiAttr, newYomiState, &newLen, &romajiNum,
	    engine->newRomajiPos);
	cursor = 0;
	KanaStrInsert(newLen, romajiNum, newYomi, newYomiAttr, newYomiState, str, engine->newRomajiPos);
	inputLen -= romajiNum;
	inputCursor = inputLen;
	copynum(inputLen, str + romajiNum, inputBuf);
	copynum(inputLen, attr + romajiNum, inputAttr);
	copynum(inputLen, state + romajiNum, inputState2);
	YomiPut();
	diff = engine->yomiLen - yomiLen;
	if (inputState == INPUT_READING) {
		BstSift(0);
		cursor = newCursor;
		if (cursor > engine->yomiLen)
			cursor = engine->yomiLen;
		if (engine->romajiPos[cursor] == -1)
			cursor = OnShort(cursor);
		RevertOverCheck(INPUT_READING);
		if (cursor < engine->yomiLen) {
			pos = cursor;
			cursor = engine->yomiLen;
			YomiAmri();
			cursor = pos;
		} else {
			IbufBack();
		}
		if (engine->kanaInput && (mode == READKEY_TO_KANA || mode == READKEY_SWAP)
		    && !(engine->kanMode & YOMI_ALPHA))
			AutoKanaLock(KANALOCK_ON);
	} else if (inputState == INPUT_KUGIRI) {
		cursor = newCursor;
		kugiriYomiEnd += diff;
		if (cursor > kugiriYomiEnd)
			cursor = kugiriYomiEnd;
		if (engine->romajiPos[cursor] == -1)
			cursor = OnShort(cursor);
		RevertOverCheck(INPUT_KUGIRI);
	} else {
		cursor = engine->yomiLen;
		if (diff) {
			for (i = 0; i < engine->bunsetuNum; i++)
				engine->curYomiPos[i + 1] += diff;
		}
		if (mode == CHANGEREAD_KEEP) {
			engine->curBunsetu->fuzoLen = 0;
			engine->curBunsetu->hyokiNo |= HYOKINO_NO_DIC;
			engine->curBunsetu->route = 0;
			engine->curBunsetu->katuGobiLen = 0;
			engine->curBunsetu->kakari = 0;
			engine->curBunsetu->tangokanLen = 0;
			engine->curBunsetu->wordLenMax = 0;
			engine->curBunsetu->imiSize = 0;
			engine->curBunsetu->bunyaSize = 0;
			engine->curBunsetu->bunyaSet = 0;
			engine->curBunsetu->repNo = 0;
			engine->curBunsetu->reverseUndo = 0;
			/* NOTE: bug: not the current phrase but the first one of the text: bunsetuStart is missing */
			engine->catSet[0] = 0;
			engine->catPos[0] = 0;
			engine->catTop[0] = 0;
			engine->catTop2[0] = 0;
			engine->catSize[0] = 0;
			engine->catSize2[0] = 0;
			orgYomiLen = engine->curYomiPos[1];
			orgTangokanLen = 0;
			orgWordLenMax = 0;
			analysis->sepainit(SEPAINIT_ALL, 0, 0);
			SetKnblst(engine->curYomiPos[engine->bunsetuNum]);
			SetKnyest(engine->curYomiPos[engine->bunsetuNum]);
		} else {
			XhenProc();
		}
	}
}

/* What ChangeReadProc() is to change: all the reading, what is before the cursor in INPUT_KUGIRI, or the phrase. */
void CManager::ChangeReadPreProc(short *len, short *csr)
{
	if (inputState == INPUT_READING) {
		AmriPut();
		*len = engine->yomiLen;
	} else if (inputState == INPUT_KUGIRI) {
		*len = cursor;
	} else {
		YomiPut();
		cursor = engine->yomiLen;
		if (engine->henkanMode == HENKANMODE_AUTO && GetKnblst() < engine->yomiLen)
			NokriHen();
		*len = engine->curYomiPos[1];
	}
	*csr = cursor;
}

/* Completes the reading with a word of the history, that the client is to give: CnvComplement(). */
void CManager::CnvComplPreProc()
{
	if (engine->bunsetuStart)
		return;
	if (inputState == INPUT_READING) {
		resultKind = RESULT_COMPLEMENT;
		packKind = PACK_ASK_HISTORY;
	} else if (inputState == INPUT_CONVERTED || inputState == INPUT_JIKOHO || inputState == INPUT_KOHO) {
		if (resultKind == RESULT_COMPLEMENT && decHisOn)
			NextHen(0);
	}
}

void CManager::CnvComplement(void *history, void *history2)
{
	InitDecHisReplica(history, history2);
	if (!decHisOn) {
		resultKind = RESULT_NONE;
		return;
	}
	if (!GetDecHis1stComposition()) {
		ToJyflg1_2(0);
		DeInitDecHisReplicaCall();
		return;
	}
	dispOff = 1;
	inputState = INPUT_CONVERTED;
	JikohoInit();
	NextHen(1);
	dispOff = 0;
	kohoCur = 0;
	JikohoDsp();
	if (shiftEijiOn) {
		if (koteMode)
			koteixcProc(0);
		shiftEijiOn = 0;
		shiftEijiNum = 0;
	}
}

/* Copies the two histories of the client: the documents, and what the user types elsewhere. */
void CManager::InitDecHisReplica(void *history, void *history2)
{
	int ok = 1;
	int ok2 = 1;

	if (decHistory || decHistory2)
		DeInitDecHisReplica();
	if (history)
		decHistory = new CDecisionHistory((tag_DecData *)history, 0, &ok);
	if (history2)
		decHistory2 = new CDecisionHistory((tag_DecData *)history2, 1, &ok2);
	if (ok && ok2 && (history || history2))
		decHisOn = 1;
	else
		decHisOn = 0;
}

void CManager::DeInitDecHisReplica()
{
	if (decHistory) {
		delete decHistory;
		decHistory = 0;
	}
	if (decHistory2) {
		delete decHistory2;
		decHistory2 = 0;
	}
	if (abbrev) {
		delete abbrev;
		abbrev = 0;
	}
	if (decHisTop) {
		delete decHisTop;
		decHisTop = 0;
	}
	decHisOn = 0;
}

void CManager::DeInitDecHisReplicaCall()
{
	DeInitDecHisReplica();
	resultKind = RESULT_NONE;
	complState = COMPL_NONE;
}

/* The first candidate from the history becomes the text. */
int CManager::GetDecHis1stComposition()
{
	short yomiLen;
	short hyokiSize;
	unsigned char yomi[READING_MAX + 1];
	short yomiPos[BUNSETU_MAX + 1];
	unsigned short hyoki[HYOKI_SIZE_MAX / 2 + 1];
	short hyokiPos[BUNSETU_MAX + 1];
	short endNo;

	if (resultKind == RESULT_COMPLEMENT) {
		YomiPut();
		BstSift(0);
		if (!abbrev) {
			abbrev = new CAbbrev(engine, decHistory, decHistory2);
			if (!abbrev)
				return 0;
		}
		if (engine->decEnable)
			abbrev->SetPreKaku(&engine->preKaku, engine->preKakari);
		else
			abbrev->SetPreKaku(0, 0);
		if (abbrev->GetAbbrevFirst(engine->yomi, engine->yomiLen, engine->romaji, engine->romajiLen, 0, 0, 0)) {
			analysis->sepainit(SEPAINIT_ALL, 0, 0);
			cursor = engine->yomiLen;
			SetKnblst(engine->yomiLen);
			SetKnyest(engine->yomiLen);
			Xxstc();
		} else {
			return 0;
		}
	} else if (resultKind == RESULT_REVERSE_UNDO) {
		if (GetDecHisUserComposition(decHistory, 0, &endNo, yomi, &yomiLen, yomiPos, hyoki, &hyokiSize,
		        hyokiPos, DECHIS_NUM_MAX)) {
			hyokiSize *= 2;
			yomiPos[0] = hyokiPos[0] = 0;
			yomiPos[1] = yomiLen;
			hyokiPos[1] = hyokiSize;
			CnvFake(yomiLen, yomi, hyokiSize, hyoki, 1, yomiPos, hyokiPos);
			CompRound1Bunsetu(HYOKINO_RIREKI, 1);
		} else {
			return 0;
		}
	}
	return 1;
}

/*
 * The text of the phrases of the history from `no` back: num of them, or with DECHIS_NUM_MAX up to where the user
 * began to type. The lengths are in characters.
 */
int CManager::GetDecHisUserComposition(CDecisionHistory *history, short no, short *endNo, unsigned char *yomi,
    short *yomiLen, short *yomiPos, unsigned short *hyoki, short *hyokiLen, short *hyokiPos, short num)
{
	int ret = 0;
	CDecisionBunsetu bunsetu;
	unsigned char kugiri;
	unsigned char bunYomiLen;
	unsigned char yomiTotal;
	unsigned char bunHyokiLen;
	unsigned char hyokiTotal;
	const unsigned char *bunYomi;
	const unsigned short *bunHyoki;
	unsigned char space[2];
	int last;
	unsigned short *buf = 0;
	const int fixed = num < DECHIS_NUM_MAX;
	int i;

	yomiPos[0] = hyokiPos[0] = 0;
	space[0] = ' ';
	space[1] = 0;
	yomiTotal = hyokiTotal = 0;
	for (i = 0; i <= num; i++) {
		last = fixed && i == 0;
		if (i == num) {
			/* The punctuation at the head of the reading: it goes after the phrase decided before. */
			if (fixed && i == num /* redundant as written */ && abbrev->GetSuffixKanaLen() > 0) {
				bunYomiLen = abbrev->GetSuffixKanaLen();
				bunHyokiLen = abbrev->GetSuffixMentionLen();
				bunYomi = abbrev->GetSuffixKanaString();
				bunHyoki = abbrev->GetSuffixMentionString();
			} else {
				break;
			}
		} else if (i < num) { /* redundant as written */
			if (!history->GetDecisionBunsetu(no + i, &bunsetu))
				break;
			bunYomiLen = bunsetu.GetKanaLen(last);
			bunHyokiLen = bunsetu.GetMentionLen(last);
			kugiri = bunsetu.GetKugiriInfo();
			bunYomi = bunsetu.GetKanaString();
			bunHyoki = bunsetu.GetMentionString();
		}
		if (engine->unityOn && engine->unityReading) {
			short len;

			if (!buf) {
				buf = new unsigned short[HYOKI_SIZE_MAX / 2 + 1];
				if (!buf)
					break;
			}
			if (engine->UCSZenOrHanUnityString((unsigned short *)bunHyoki, bunHyokiLen, buf, &len,
			        fixed ? HYOKI_LEN_MAX : HYOKI_SIZE_MAX / 2)
			    < 0)
				break;
			buf[len] = 0;
			bunHyoki = buf;
			bunHyokiLen = len;
		}
		if (!bunYomiLen && bunHyokiLen) {
			bunYomiLen = 1;
			bunYomi = space;
		}
		if (bunYomiLen + yomiTotal > READING_MAX || bunHyokiLen + hyokiTotal > HYOKI_SIZE_MAX / 2)
			break;
		copynum(yomiTotal, yomi, yomi + bunYomiLen);
		copynum(bunYomiLen, bunYomi, yomi);
		copynum_w(hyokiTotal, hyoki, hyoki + bunHyokiLen);
		copynum_w(bunHyokiLen, bunHyoki, hyoki);
		yomiTotal += bunYomiLen;
		hyokiTotal += bunHyokiLen;
		for (int j = i; j >= 0; j--) {
			yomiPos[j + 1] = yomiPos[j] + bunYomiLen;
			hyokiPos[j + 1] = hyokiPos[j] + bunHyokiLen;
		}
		if (fixed || kugiri == DEC_KUGIRI_1 || kugiri == DEC_KUGIRI_JOSI) {
			continue;
		} else {
			i++;
			break;
		}
	}
	if (yomiTotal && hyokiTotal) {
		*yomiLen = yomiTotal;
		*hyokiLen = hyokiTotal;
		*endNo = no + i;
		ret = 1;
	}
	if (buf)
		delete buf; /* an array, without delete[] */
	return ret;
}

/* The reading of a candidate: RESULT_REVERSE_UNDO. */
int CManager::GetDecHisKohoYomi(int no, unsigned char *yomi, short *len)
{
	short hyokiLen;
	short yomiPos[BUNSETU_MAX + 1];
	unsigned short hyoki[HYOKI_SIZE_MAX / 2 + 1];
	short hyokiPos[BUNSETU_MAX + 1];
	short top = decHisTop[no];

	return GetDecHisUserComposition(decHistory, top, &top, yomi, len, yomiPos, hyoki, &hyokiLen, hyokiPos,
	    DECHIS_NUM_MAX);
}

/* The text is a phrase from the history: puts back the phrases that it was made of. */
int CManager::DecHisWordExpand()
{
	int i;
	CDecisionBunsetu bunsetu;
	short yomiLen;
	short hyokiSize;
	unsigned char yomi[READING_MAX + 1];
	short yomiPos[BUNSETU_MAX + 1];
	unsigned short hyoki[HYOKI_SIZE_MAX / 2 + 1];
	short hyokiPos[BUNSETU_MAX + 1];
	short no;
	short endNo;
	short num;

	if (!(engine->curBunsetu->reverseUndo & 1)) {
		no = ABBREV_NO(engine->curBunsetu->hyokiNo);
		num = (engine->curBunsetu->hyokiNo & DEC_HYOKI_NO_MASK) >> ABBREV_NUM_SHIFT;

		CDecisionHistory *const history =
		    engine->curBunsetu->hyokiNo & HYOKINO_LRN_KAKARI ? decHistory2 : decHistory;

		if (GetDecHisUserComposition(history, (short)(no + 1) - num, &endNo, yomi, &yomiLen, yomiPos, hyoki,
		        &hyokiSize, hyokiPos, num)) {
			if (abbrev->GetSuffixKanaLen() > 0)
				num++;
			hyokiSize *= 2;
			for (i = 0; i < num; i++)
				hyokiPos[i + 1] = hyokiPos[i + 1] * 2;
			if (hyokiSize != engine->hyokiSize || yomiLen < engine->yomiLen)
				return 0;
			CnvFake(yomiLen, yomi, hyokiSize, hyoki, num, yomiPos, hyokiPos);

			const int suffix = abbrev->GetSuffixKanaLen() > 0;

			for (i = suffix; i < num; i++) {
				const int last = i == num - 1;
				const unsigned char size = engine->bunsetu[i].hyokiSize;

				if (!history->GetDecisionBunsetu(no - (i - suffix), &bunsetu))
					return 0;
				bunsetu.GetWordInfo(&engine->bunsetu[i], last);
				engine->bunsetu[i].hyokiSize += size;
				engine->bunsetu[i].hyokiSize -= bunsetu.GetMentionLen(last) * 2;
			}
			return 1;
		}
		return 0;
	} else {
		no = decHisTop[kohoCur];
		if (GetDecHisUserComposition(decHistory, no, &endNo, yomi, &yomiLen, yomiPos, hyoki, &hyokiSize,
		        hyokiPos, DECHIS_NUM_MAX)) {
			hyokiSize *= 2;
			if (hyokiSize != engine->hyokiSize)
				return 0;
			if (yomiLen != engine->yomiLen)
				return 0;
			if (endNo <= no)
				return 0;
			num = endNo - no;
			for (i = 0; i < num; i++)
				hyokiPos[i + 1] = hyokiPos[i + 1] * 2;
			CnvFake(yomiLen, yomi, hyokiSize, hyoki, num, yomiPos, hyokiPos);
			no += num;
			for (i = 0; i < num; i++) {
				no--;
				if (!decHistory->GetDecisionBunsetu(no, &bunsetu))
					break;
				bunsetu.GetWordInfo(&engine->bunsetu[i], 0);
			}
			return 1;
		}
		return 0;
	}
}

/* All the text that is typed becomes one phrase. */
void CManager::CompRound1Bunsetu(unsigned long flags, short reverseUndo)
{
	unsigned char off = dispOff;

	dispOff = 0;
	SysDisp();
	engine->curBunsetu->hyokiSize = dispSize;
	engine->curBunsetu->fuzoLen = 0;
	engine->curBunsetu->hyokiNo = flags | HYOKINO_NO_DIC;
	engine->curBunsetu->route = 0;
	engine->curBunsetu->katuGobiLen = 0;
	engine->curBunsetu->kakari = 0;
	engine->curBunsetu->tangokanLen = 0;
	engine->curBunsetu->wordLenMax = 0;
	engine->curBunsetu->imiSize = 0;
	engine->curBunsetu->bunyaSize = 0;
	engine->curBunsetu->bunyaSet = 0;
	engine->curBunsetu->repNo = 0;
	engine->curBunsetu->reverseUndo = reverseUndo;
	engine->catSet[0] = 0;
	engine->catPos[0] = 0;
	engine->catTop[0] = 0;
	engine->catTop2[0] = 0;
	engine->catSize[0] = 0;
	engine->catSize2[0] = 0;
	engine->bunsetuNum = 1;
	engine->curYomiPos[1] = engine->yomiLen;
	engine->curHyokiPos[1] = dispSize;
	engine->hyokiSize = dispSize;
	orgYomiLen = engine->yomiLen;
	orgTangokanLen = 0;
	orgWordLenMax = 0;
	copynum(dispSize, dispText, engine->hyoki);
	analysis->sepainit(SEPAINIT_ALL, 0, 0);
	cursor = engine->yomiLen;
	SetKnblst(engine->yomiLen);
	SetKnyest(engine->yomiLen);
	dispOff = off;
	inputState = INPUT_CONVERTED;
}

/* All the text that is decided becomes one phrase. */
void CManager::ResultRound1Bunsetu(unsigned long flags, short reverseUndo)
{
	engine->decideBunsetu[0].hyokiSize = engine->decideHyokiSize;
	engine->decideBunsetu[0].fuzoLen = 0;
	engine->decideBunsetu[0].hyokiNo = flags | HYOKINO_NO_DIC;
	engine->decideBunsetu[0].route = 0;
	engine->decideBunsetu[0].katuGobiLen = 0;
	engine->decideBunsetu[0].kakari = 0;
	engine->decideBunsetu[0].tangokanLen = 0;
	engine->decideBunsetu[0].wordLenMax = 0;
	engine->decideBunsetu[0].imiSize = 0;
	engine->decideBunsetu[0].bunyaSize = 0;
	engine->decideBunsetu[0].bunyaSet = 0;
	engine->decideBunsetu[0].repNo = 0;
	engine->decideBunsetu[0].reverseUndo = reverseUndo;
	engine->decideCatSet[0] = 0;
	engine->decideCatPos[0] = 0;
	engine->decideCatTop[0] = 0;
	engine->decideCatTop2[0] = 0;
	engine->decideCatSize[0] = 0;
	engine->decideCatSize2[0] = 0;
	engine->decideNum = 1;
	engine->decideYomiPos[1] = engine->decideYomiLen;
	engine->decideHyokiPos[1] = engine->decideHyokiSize;
	decideNum = undoBunsetuNum = engine->decideNum;
	undoAnlStart = undoAnlReadStart = engine->decideYomiLen;
	undoInputState = INPUT_CONVERTED;
	undoBstSiftReq = 1;
	undoHyokiStart = undoYomiStart = undoRomajiStart = undoBunsetuStart = 0;
	undoYomiEnd = engine->decideYomiLen;
	undoHyokiSize = engine->decideHyokiSize;
}

/* The word that the history completes, beside the candidates of the phrase: complWord. */
int CManager::GetCandAbbrevDecoration(unsigned char *yomi, short yomiLen, unsigned char *romaji, short romajiLen)
{
	HTBL2 word;

	if (engine->bunsetuStart > 0 || engine->bunsetuNum != 1)
		return 0;
	if (!abbrev) {
		abbrev = new CAbbrev(engine, decHistory, decHistory2);
		if (!abbrev)
			return 0;
	}
	if (engine->decEnable)
		abbrev->SetPreKaku(&engine->preKaku, engine->preKakari);
	else
		abbrev->SetPreKaku(0, 0);
	abbrev->SetKohoList(engine->jikohoNum, engine->jikoho, JIKOHOTBL_MAX, engine->jikohoText, JIKOHOTEXT_SIZE);
	if (abbrev->GetAbbrevFirst(yomi, yomiLen, romaji, romajiLen, complWord, &word, 1)) {
		complShortLen = abbrev->GetAbbrevDecorationShortLen(complWord, &word);
		return 1;
	} else {
		return 0;
	}
}

/* Shows the next candidate; `first`: the list with the first one. */
void CManager::NextHen(int first)
{
	const int complement = decHisOn && resultKind == RESULT_COMPLEMENT;
	int showList = first;
	int withYomi = 1; /* the reading itself comes after the last candidate: INPUT_KOHO */

	if (!kohoSw2 || guide == GUIDE_KOHO_ALL || (decHisOn && resultKind == RESULT_REVERSE_UNDO))
		withYomi = 0;
	if (!kohoNum) {
		/* The first time: look for the candidates, and see whether they are shown in a list. */
		kohoGuideShown = 0;
		kohoSort = KOHOSORT_NONE;
		if (decHisOn && (resultKind == RESULT_COMPLEMENT || resultKind == RESULT_REVERSE_UNDO)) {
			NextHenDecHis1st();
		} else {
			complState = COMPL_NONE;
			NextHenNormal1st();
			if (engine->abbrevKohoOn && decHisOn
			    && (resultKind == RESULT_CONVERSION || resultKind == RESULT_CONVERSION_PREV
			        || resultKind == RESULT_ALL_KOHO || resultKind == RESULT_CONVERSION_DIC)) {
				if (GetCandAbbrevDecoration(engine->yomi, engine->yomiLen, engine->romaji,
				        engine->romajiLen))
					complState = COMPL_FOUND;
			}
		}
		kohoCur = kohoTop = kohoEnd = 0;
		if (complement || showList) {
			kohoListOn = 1;
			if (complement && !complState && kohoNum < 2) {
				kohoListOn = 0;
				inputState = INPUT_CONVERTED;
				goto end;
			}
		} else {
			if (kohoNum < 2) {
				kohoListOn = 0;
				inputState = !withYomi ? INPUT_CONVERTED : INPUT_KOHO;
				goto end;
			}
			kohoListOn = 1;
			if (kohoNum <= kohoListCount || kohoListCount <= 1)
				kohoListOn = 0;
			if (kohoNum == 2 && kohoListCount == 2 && SetJyflg2menu())
				kohoListOn = 1;
		}
		if (allKohoReq == 1) {
			if (kohoListOn || kohoNum > 2) {
				guide = GUIDE_KOHO_ALL;
				inputState = INPUT_JIKOHO;
				goto end;
			}
		} else if (kohoListOn) {
			guide = GUIDE_NONE;
		}
	}
	if (first || inputState == INPUT_KOHO) {
		kohoCur = 0;
		if (inputState == INPUT_KOHO && complState == COMPL_FOUND) {
			showList = 1;
			kohoListOn = 1;
			if (allKohoReq == 1) {
				guide = GUIDE_KOHO_ALL;
				inputState = INPUT_JIKOHO;
				goto end;
			}
		}
	} else {
		kohoCur++;
	}
	if (kohoListOn && (guide == GUIDE_NONE || guide == GUIDE_KOHO_END) && extMl3 & EXTML3_KOHO_GUIDE) {
		if ((showList || kohoListCount - 1 <= kohoCur) && !kohoGuideShown) {
			guide = GUIDE_KOHO;
			kohoGuideShown = 1;
		} else if (inputState == INPUT_KOHO && kohoGuideShown) {
			guide = GUIDE_KOHO_AGAIN;
		}
	}
	if (kohoNum <= kohoCur || (!showList && kohoNum == 1)) {
		/* After the last one: the reading itself, or the first one again. */
		kohoCur = kohoTop = kohoEnd = 0;
		if (inputState != INPUT_KOHO) {
			if (withYomi)
				inputState = INPUT_KOHO;
		} else {
			inputState = INPUT_CONVERTED;
			if (kohoNum == 1 && kohoListOn && (complement || reconvOn))
				inputState = INPUT_JIKOHO;
		}
		goto end;
	}
	if (kohoListOn) {
		if (!(extMl3 & EXTML3_KOHO_GUIDE) && kohoListCount - 1 <= kohoCur && !kohoGuideShown)
			kohoGuideShown = 1;
		inputState = kohoListCount > kohoCur && !kohoGuideShown ? INPUT_CONVERTED : INPUT_JIKOHO;
		if (engine->henkanMode == HENKANMODE_AUTO && inputState == INPUT_JIKOHO && guide == GUIDE_NONE
		    && extMl3 & EXTML3_KOHO_GUIDE)
			guide = GUIDE_KOHO;
	} else {
		inputState = INPUT_CONVERTED;
	}
end:
	JikohoDsp();
}

/* The first candidate is the present word of the phrase. */
void CManager::SetSepKohoData()
{
	engine->jikohoNum = 1;
	copynum(engine->curHyokiPos[1], engine->hyoki, engine->jikohoText);
	engine->jikoho[0].hyokiSize = engine->curBunsetu->hyokiSize;
	engine->jikoho[0].fuzoLen = engine->curBunsetu->fuzoLen;
	engine->jikoho[0].hyokiNo = engine->curBunsetu->hyokiNo;
	engine->jikoho[0].route = engine->curBunsetu->route;
	engine->jikoho[0].katuGobiLen = engine->curBunsetu->katuGobiLen;
	engine->jikoho[0].kakari = engine->curBunsetu->kakari;
	engine->jikoho[0].longerLen = 0;
	copynum(sizeof(engine->jikoho[0].hinsi), engine->curBunsetu->hinsi, engine->jikoho[0].hinsi);
	engine->jikoho[0].cmntLen = 0;
	engine->jikoho[0].textPos = 0;
	engine->jikoho[0].imiSize = engine->curBunsetu->imiSize;
	engine->jikoho[0].bunyaSize = engine->curBunsetu->bunyaSize;
	if (engine->curBunsetu->imiSize)
		copynum(engine->jikoho[0].imiSize, engine->curBunsetu->imi,
		    &engine->jikohoText[engine->curBunsetu->hyokiSize]);
	if (engine->curBunsetu->bunyaSize)
		copynum(engine->jikoho[0].bunyaSize, engine->curBunsetu->bunya, engine->jikoho[0].bunya);
}

/* Looks for the candidates in the dictionaries. */
void CManager::NextHenNormal1st()
{
	SetSepKohoData();
	KakariReport(engine->bunsetuStart + 1);
	engine->anlYomiEnd = engine->curYomiPos[1];
	SepamainCall(PARAMODE_NEXT, 0);
	if (engine->curYomiPos[1] == orgYomiLen) {
		orgTangokanLen = engine->jikohoWordLen;
		orgWordLenMax = engine->jikohoWordLenMax;
		engine->bunsetu[engine->bunsetuStart].tangokanLen = engine->jikohoWordLen;
		engine->bunsetu[engine->bunsetuStart].wordLenMax = engine->jikohoWordLenMax;
		if (engine->activeDicNo != engine->systemDicNo) {
			orgTangokanLen = orgWordLenMax = 0;
			engine->bunsetu[engine->bunsetuStart].tangokanLen =
			    engine->bunsetu[engine->bunsetuStart].wordLenMax = 0;
		}
	}
	kohoNum = engine->jikohoNum;
	analysis->sepainit(SEPAINIT_ALL, 0, 0);
}

/* Looks for the candidates in the history. */
void CManager::NextHenDecHis1st()
{
	if (resultKind == RESULT_COMPLEMENT) {
		SetSepKohoData();
		abbrev->SetKohoList(engine->jikohoNum, engine->jikoho, JIKOHOTBL_MAX, engine->jikohoText,
		    JIKOHOTEXT_SIZE);
		kohoNum = abbrev->GetAbbrevList(engine->yomi, engine->yomiLen, engine->romaji, engine->romajiLen,
		    &engine->jikohoTextSize);
		orgTangokanLen = orgWordLenMax = 0;
		engine->bunsetu[engine->bunsetuStart].tangokanLen = engine->bunsetu[engine->bunsetuStart].wordLenMax =
		    0;
	} else if (resultKind == RESULT_REVERSE_UNDO) {
		short no = 0;
		short yomiLen;
		short hyokiLen;
		unsigned char yomi[READING_MAX + 1];
		short yomiPos[BUNSETU_MAX + 1];
		unsigned short hyoki[HYOKI_SIZE_MAX / 2 + 1];
		short hyokiPos[BUNSETU_MAX + 1];
		int i;

		engine->jikohoTextSize = kohoNum = 0;
		for (i = 0; i < JIKOHOTBL_MAX; i++) {
			decHisTop[i] = no;
			if (!GetDecHisUserComposition(decHistory, no, &no, yomi, &yomiLen, yomiPos, hyoki, &hyokiLen,
			        hyokiPos, DECHIS_NUM_MAX))
				break;
			if (!KohoListAdd(hyokiLen, hyoki, HYOKINO_RIREKI, i))
				break;
		}
		kohoNum = i; /* redundant as written */
	}
}

/* Shows the candidate before. */
void CManager::PrevHen()
{
	int withYomi = 1;

	if (!kohoSw2 || guide == GUIDE_KOHO_ALL || (decHisOn && resultKind == RESULT_REVERSE_UNDO))
		withYomi = 0;
	if (!kohoNum)
		goto end;
	if (inputState == INPUT_KOHO) {
		kohoCur = kohoNum;
		if (kohoListOn && (guide == GUIDE_NONE || guide == GUIDE_KOHO_END) && extMl3 & EXTML3_KOHO_GUIDE)
			guide = GUIDE_KOHO_AGAIN;
	}
	kohoCur--;
	if (kohoCur < 0) {
		if (!withYomi) {
			kohoCur = kohoNum - 1;
		} else {
			kohoCur = 0;
			inputState = INPUT_KOHO;
		}
	} else {
		SetJy_27();
	}
	JikohoDsp();
end:;
}

/* Shows the next page of the list. */
void CManager::XnextHen()
{
	kohoCur = kohoEnd;
	if (kohoNum <= kohoCur)
		kohoCur = kohoTop = kohoEnd = 0;
	SnppSet();
	JikohoDsp();
}

/* Shows the page of the list before this one. */
void CManager::XprevHen()
{
	kohoCur = kohoTop;
	if (!kohoCur)
		kohoCur = kohoTop = kohoEnd = kohoNum;
	kohoCur--;
	SnppSet();
	kohoCur = kohoTop;
	JikohoDsp();
}

void CManager::SetJy_27()
{
	inputState = !kohoListOn ? INPUT_CONVERTED : INPUT_JIKOHO;
}

/* The candidate kohoCur becomes the word of the phrase, or in INPUT_KOHO its reading. */
void CManager::JikohoDsp()
{
	XferChg(0);
	if (engine->jikoho[kohoCur].hyokiNo & HYOKINO_RIREKI && resultKind == RESULT_REVERSE_UNDO) {
		unsigned char yomi[READING_MAX + 1];
		short len;

		if (GetDecHisKohoYomi(kohoCur, yomi, &len))
			CnvReadAny(CHANGEREAD_KEEP, len, yomi);
		engine->bunsetu[engine->bunsetuStart].reverseUndo = 1;
	}
	if (inputState == INPUT_KOHO) {
		engine->bunsetu[engine->bunsetuStart].hyokiSize =
		    engine->hyokiPos[engine->bunsetuStart + 1] - engine->hyokiPos[engine->bunsetuStart];
		engine->bunsetu[engine->bunsetuStart].fuzoLen = 0;
		SetSotoWordInfoLight(engine->bunsetuStart);
		cmntManager->clearWordCmntStr(engine->bunsetuStart);
	} else {
		SetKoho2WordInfo(kohoCur);
	}
	analysis->SepProofRead(PRF_CHECK_ALL, engine->bunsetuStart, 0);
	analysis->SepProofRead(PRF_ALIGN_KAKKO, engine->bunsetuStart, 0);
	if (engine->henkanMode == HENKANMODE_AUTO)
		sepaNextReq = 1;
	if (inputState == INPUT_JIKOHO)
		SnppSet();
	SysDisp();
}

/* Puts the candidates in another order: KOHOSORT_*. */
void CManager::KohoListSort(int kind)
{
	int i;
	HTBL *copy;
	unsigned short **hyoki;
	unsigned short *len;
	unsigned short *order;
	unsigned short oldGuide = guide;

	if (!kohoNum)
		return;
	if (kind > KOHOSORT_TAIL) /* redundant as written */
		return;
	if (kind == KOHOSORT_NONE) {
		dispOff = 1;
		RecoverOrgKohoList();
		dispOff = 0;
		kohoCur = 0;
		JikohoDsp();
		if (oldGuide & GUIDE_KOHO)
			kohoListChanged = 1;
		kohoSort = KOHOSORT_NONE;
		if (oldGuide == GUIDE_KOHO_ALL)
			CnvZCandProc();
		return;
	}
	copy = new HTBL[JIKOHOTBL_MAX];
	if (!copy)
		goto end;
	hyoki = new unsigned short *[JIKOHOTBL_MAX];
	if (!hyoki)
		goto end;
	len = new unsigned short[JIKOHOTBL_MAX];
	if (!len)
		goto end;
	order = new unsigned short[JIKOHOTBL_MAX];
	if (!order)
		goto end;
	copynum(kohoNum * sizeof(HTBL), engine->jikoho, copy);
	for (i = 0; i < kohoNum; i++) {
		hyoki[i] = (unsigned short *)&engine->jikohoText[engine->jikoho[i].textPos];
		len[i] = engine->jikoho[i].hyokiSize / sizeof(unsigned short);
	}
	if (KohoBakaSort(kind, kohoCur, kohoNum, hyoki, len, order)) {
		for (i = 0; i < kohoNum; i++)
			copynum(sizeof(HTBL), &copy[order[i]], &engine->jikoho[i]);
	}
	if (inputState == INPUT_KOHO) {
		NextHen(0);
	} else {
		kohoCur = 0;
		JikohoDsp();
	}
	if (guide & GUIDE_KOHO)
		kohoListChanged = 1;
	kohoSort = kind;
end:
	/* Those after the one that could not be allocated are not set. */
	if (copy)
		delete[] copy;
	if (hyoki)
		delete[] hyoki;
	if (len)
		delete[] len;
	if (order)
		delete[] order;
}

/*
 * Writes in `order` the candidates by the codes of their first characters. With KOHOSORT_HEAD and KOHOSORT_TAIL, the
 * candidate cur comes first, then those that begin or end with the same character as it, then the others.
 */
int CManager::KohoBakaSort(int kind, int cur, int num, unsigned short **hyoki, unsigned short *len,
    unsigned short *order)
{
	int i;
	int count;
	int pos;
	int no;
	unsigned short code;
	unsigned short *str;
	int curPos = 0;
	int ret = 0;
	unsigned short *used = new unsigned short[num];
	unsigned short *codeOrder = new unsigned short[num];

	if (!used)
		goto end;
	if (!codeOrder)
		goto end;
	mstring_w(used, num, 0);
	for (pos = 0; pos < num;) {
		code = 0xFFFF;
		count = 0;
		for (i = 0; i < num; i++) {
			if (used[i])
				continue;
			str = hyoki[i];
			if (code >= *str) {
				if (code > *str) {
					count = 0;
					code = *str;
				}
				order[pos + count] = i;
				count++;
			}
		}
		for (i = 0; i < count; i++) {
			no = pos + i;
			if (order[no] == cur)
				curPos = no;
			used[order[no]] = 1;
		}
		pos += count;
		if (!count) /* redundant as written */
			goto end;
	}
	ret = 1;
	if (kind == KOHOSORT_CODE)
		goto end;
	mstring_w(used, num, 0);
	copynum_w(num, order, codeOrder);
	count = 0;
	order[count] = cur;
	used[curPos] = 1;
	count++;
	str = hyoki[cur];
	if (kind == KOHOSORT_HEAD)
		code = *str;
	else
		code = str[len[cur] - 1];
	for (i = 0; i < num; i++) {
		if (used[i])
			continue;
		str = hyoki[codeOrder[i]];
		if (kind == KOHOSORT_HEAD)
			pos = 0;
		else
			pos = len[codeOrder[i]] - 1;
		if (str[pos] == code) {
			order[count] = codeOrder[i];
			used[i] = 1;
			count++;
		}
	}
	for (i = 0; i < num; i++) {
		if (used[i])
			continue;
		order[count] = codeOrder[i];
		count++;
	}
end:
	delete[] codeOrder;
	delete[] used;
	return ret;
}

/* Moves a candidate to another place in the list. */
void CManager::KohoListShift(short from, short to)
{
	HTBL koho;
	int i;
	int last;

	if (from == to)
		return;
	if (kohoNum < 2)
		return;
	copynum(sizeof(HTBL), &engine->jikoho[from], &koho);
	last = kohoNum - 1;
	for (i = from; i < last; i++)
		copynum(sizeof(HTBL), &engine->jikoho[i + 1], &engine->jikoho[i]);
	if (to > from) /* redundant as written */
		to--;
	for (i = last; to < i; i--)
		copynum(sizeof(HTBL), &engine->jikoho[i - 1], &engine->jikoho[i]);
	copynum(sizeof(HTBL), &koho, &engine->jikoho[to]);
}

/* Adds a candidate that is not of the dictionaries at the place `no`. Returns 0 if there is no room. */
int CManager::KohoListAdd(short len, unsigned short *hyoki, unsigned long flags, short no)
{
	if (engine->jikohoTextSize + len * sizeof(unsigned short) + sizeof(engine->curBunsetu->imi) < JIKOHOTEXT_SIZE
	    && kohoNum + 1 < JIKOHOTBL_MAX) {
		copynum_w(len, hyoki, (unsigned short *)&engine->jikohoText[engine->jikohoTextSize]);

		int last = kohoNum;

		engine->jikoho[last].hyokiSize = len * sizeof(unsigned short);
		engine->jikoho[last].fuzoLen = 0;
		engine->jikoho[last].hyokiNo = flags | HYOKINO_NO_DIC;
		engine->jikoho[last].route = 0;
		engine->jikoho[last].katuGobiLen = 0;
		engine->jikoho[last].kakari = 0;
		engine->jikoho[last].imiSize = 0;
		engine->jikoho[last].cmntLen = 0;
		engine->jikoho[last].bunyaSize = 0;
		engine->jikoho[last].textPos = engine->jikohoTextSize;
		engine->jikoho[last].time = 0;
		engine->jikohoTextSize += len * sizeof(unsigned short);
		kohoNum++;
		KohoListShift(last, no);
		return 1;
	}
	return 0;
}

/* Makes the list again, in its own order. */
int CManager::RecoverOrgKohoList()
{
	int ret = 1;
	const int complement = decHisOn && resultKind == RESULT_COMPLEMENT;
	const int reverseUndo = decHisOn && resultKind == RESULT_REVERSE_UNDO;

	if (complement || reverseUndo) {
		if (GetDecHis1stComposition()) {
			JikohoInit();
			NextHen(1);
			return 1;
		}
		ret = 0;
	}
	XhenProc();
	if (reconvOn)
		NextHen(1);
	else
		NextHen(0);
	return ret;
}

/* Changes where the phrase ends: one character longer, or shorter. */
void CManager::ToKugiri(short shorter)
{
	KugiPreProc();
	if (!shorter) {
		if (cursor == kugiriYomiEnd) {
			ToKugiriSub(1);
			if (cursor == kugiriYomiEnd)
				cursor = 0;
		}
		cursor = OnLong(cursor);
	} else {
		cursor = OnShort(cursor);
		if (!cursor)
			cursor = kugiriYomiEnd;
	}
	inputState = INPUT_KUGIRI;
	KugiDispProc();
}

void CManager::KugiPreProc()
{
	if (inputState != INPUT_KUGIRI) {
		ClearGakuTbl(0);
		SetCatLearnK(0);
		ClearWordInfoCmntLen(engine->bunsetuStart, engine->bunsetuStart + engine->bunsetuNum);
		YomiPut();
		if (engine->henkanMode == HENKANMODE_AUTO && GetKnblst() < engine->yomiLen)
			NokriHen();
		cursor = engine->curYomiPos[1];
		kugiriYomiEnd = 0;
		if (reconvOn)
			ToKugiriSub(engine->bunsetuNum + 1);
		else
			ToKugiriSub(3);
	}
}

void CManager::KugiDispProc()
{
	RevertOverCheck(INPUT_KUGIRI);
	kohoCur = kohoTop = kohoEnd = kohoNum = 0;
	SysDisp();
}

/* The first num phrases become a reading without phrases. */
void CManager::ToKugiriSub(short num)
{
	register short i;
	short yomiLen;
	short hyokiSize;
	unsigned char top;
	unsigned char nextTop;
	unsigned char end;
	unsigned char size;

	if (engine->bunsetuNum) {
		yomiLen = engine->curYomiPos[num];
		hyokiSize = engine->curHyokiPos[num];
		if (engine->bunsetuNum > num)
			kugiriYomiEnd += yomiLen;
		else
			kugiriYomiEnd = engine->yomiLen;
		if (engine->bunsetuNum <= num) {
			engine->hyokiSize = engine->bunsetuNum = 0;
			engine->catSet[engine->bunsetuStart] = 0;
			return;
		}
		if (num > 0) { /* redundant as written */
			/* The written forms of the categories: those of these phrases go away. */
			top = 0;
			for (i = engine->bunsetuStart; i > 0; i--) {
				if (engine->catSet[i - 1]) {
					top = engine->catTop2[i - 1] + engine->catSize2[i - 1];
					break;
				}
			}
			nextTop = end = top;
			for (i = engine->bunsetuStart + num; i > engine->bunsetuStart; i--) {
				if (engine->catSet[i - 1]) {
					nextTop = engine->catTop2[i - 1] + engine->catSize2[i - 1];
					break;
				}
			}
			for (i = engine->bunsetuStart + engine->bunsetuNum; i > engine->bunsetuStart; i--) {
				if (engine->catSet[i - 1]) {
					end = engine->catTop2[i - 1] + engine->catSize2[i - 1];
					break;
				}
			}
			size = nextTop - top;
			for (i = 0; i <= engine->bunsetuNum - num; i++) {
				engine->catTop[engine->bunsetuStart + i] =
				    engine->catTop[engine->bunsetuStart + num + i] - size;
				engine->catTop2[engine->bunsetuStart + i] =
				    engine->catTop2[engine->bunsetuStart + num + i] - size;
			}
			if (size)
				copynum_w((end - nextTop) / sizeof(unsigned short) + 1,
				    (unsigned short *)&engine->catHyoki[nextTop],
				    (unsigned short *)&engine->catHyoki[top]);
		}
		engine->bunsetuNum -= num;
		copynum(engine->bunsetuNum, &engine->catSet[engine->bunsetuStart + num],
		    &engine->catSet[engine->bunsetuStart]);
		copynum(engine->bunsetuNum, &engine->catPos[engine->bunsetuStart + num],
		    &engine->catPos[engine->bunsetuStart]);
		copynum(engine->bunsetuNum, &engine->catSize[engine->bunsetuStart + num],
		    &engine->catSize[engine->bunsetuStart]);
		copynum(engine->bunsetuNum, &engine->catSize2[engine->bunsetuStart + num],
		    &engine->catSize2[engine->bunsetuStart]);
		copynum(engine->bunsetuNum * sizeof(HTBL2), &engine->curBunsetu[num], engine->curBunsetu);
		engine->hyokiSize -= hyokiSize;
		copynum_w(engine->hyokiSize / sizeof(unsigned short),
		    (unsigned short *)((unsigned char *)engine->hyoki + hyokiSize), engine->hyoki);
		for (i = 1; i <= engine->bunsetuNum; i++) {
			engine->curYomiPos[i] = engine->curYomiPos[i + num] - yomiLen;
			engine->curHyokiPos[i] = engine->curHyokiPos[i + num] - hyokiSize;
		}
	}
}

/* Puts the phrase, or in INPUT_KUGIRI the reading before the cursor, in another form: ATHEN_*. */
void CManager::AtHenProc(short kind)
{
	register short i;
	register short again = 0; /* another form comes just after: nothing is shown */
	unsigned char c;

	if (kind == ATHEN_HAN_ALPHA) {
		again = 1;
		kind = ATHEN_ALPHA;
	}
	if (kind == atHenKind && !again) {
		if (kind == ATHEN_KATAKANA) {
			/* The last character goes back to hiragana, then the one before it... */
			if (engine->unityOn && engine->unityAtoHenkan && engine->unityFlags & UNITY_KANA_HAN)
				return;
			atHenPart = 1;
			atHenCase = 0;
			i = atHenLen;
			atHenLen = OnShort(atHenLen);
			c = engine->yomi[atHenLen];
			if (i == engine->curYomiPos[1]) {
				if (IS_DIGIT(c) || IS_UPPER(c) || IS_LOWER(c))
					atHenLen = engine->curYomiPos[1];
			} else {
				if (c < 0xA0)
					atHenLen = engine->curYomiPos[1];
			}
			if (!atHenLen)
				atHenLen = engine->curYomiPos[1];
		} else {
			atHenPart = 0;
			atHenCase++; /* 0 = the letters as they are, then CAPITAL_* + 1 */
			if (atHenCase == 4)
				atHenCase = 0;
		}
	} else {
		if (kind == ATHEN_HAN)
			prevAtHenKind = atHenKind;
		atHenPart = 0;
	}
	if (AtHenSrtProc(kind)) {
		ToJyflg1_2(0);
	} else {
		switch (atHenCase) {
		case 3:
			/* Without a sign CAPITAL_WORDS is the same as CAPITAL_FIRST. */
			for (i = 0; i < engine->curYomiPos[1]; i++) {
				if (IS_SIGN(engine->yomi[i]))
					goto capital;
			}
			atHenCase = 0;
			break;
		case 1:
		case 2:
capital:
			AtHenUpLow(atHenCase - 1);
			break;
		}
		if (kind != atHenKind || (kind == ATHEN_ALPHA && again))
			atHenLen = engine->curYomiPos[1];
		if (atHenPart && engine->curHyokiPos[1] > atHenSize) {
			engine->curBunsetu->fuzoLen = engine->curYomiPos[1] - atHenLen;
			engine->curBunsetu->hyokiSize = atHenSize;
		}
	}
	atHenKind = kind;
	if (!again) {
		cmntManager->clearWordCmntStr(engine->bunsetuStart);
		analysis->SepProofRead(PRF_CHECK_ALL, engine->bunsetuStart, 0);
		analysis->SepProofRead(PRF_ALIGN_KAKKO, engine->bunsetuStart, 0);
		SysDisp();
	}
}

/* Returns 1 if the text became too long: see XferChg(). Otherwise the phrase is in the form ATHEN_*. */
int CManager::AtHenSrtProc(short kind)
{
	YomiPut();
	if (XferChg(kind))
		return 1;
	engine->bunsetu[engine->bunsetuStart].hyokiSize = engine->curHyokiPos[1];
	engine->bunsetu[engine->bunsetuStart].fuzoLen = 0;
	SetAthenWordInfo(engine->bunsetuStart);
	if (inputState == INPUT_KUGIRI) {
		N_ope();
		if (engine->henkanMode == HENKANMODE_AUTO) {
			SetPreKakuFlg(PREKAKU_NONE);
			engine->preKariEnable = PREKAKU_NONE;
		}
		AthenKakariReport();
		if (engine->yomiLen > kugiriYomiEnd) {
			engine->yomiLen = kugiriYomiEnd;
			engine->romajiLen = engine->romajiPos[engine->yomiLen];
		}
		SetKnblst(engine->curYomiPos[1]);
		SetKnyest(engine->curYomiPos[1]);
		/* NOTE: bug: catPos is not moved as catSet is; if nothing is left to convert, none of them is */
		if (GetKnblst() < engine->yomiLen) {
			unsigned char recOn;
			unsigned char eijiOn;
			unsigned char againOn;

			/* The categories of the phrases that XferChg() has moved. */
			copynum(engine->bunsetuNum, &engine->catSet[engine->bunsetuStart],
			    &engine->catSet[engine->bunsetuStart + 1]);
			copynum(engine->bunsetuNum, &engine->catTop[engine->bunsetuStart],
			    &engine->catTop[engine->bunsetuStart + 1]);
			copynum(engine->bunsetuNum, &engine->catSize[engine->bunsetuStart],
			    &engine->catSize[engine->bunsetuStart + 1]);
			copynum(engine->bunsetuNum, &engine->catTop2[engine->bunsetuStart],
			    &engine->catTop2[engine->bunsetuStart + 1]);
			copynum(engine->bunsetuNum, &engine->catSize2[engine->bunsetuStart],
			    &engine->catSize2[engine->bunsetuStart + 1]);
			engine->catSet[engine->bunsetuStart] = 0;
			kugiriNum = 1;
			kugiriHyokiSize = engine->curHyokiPos[1];
			recOn = engine->recOn;
			eijiOn = engine->eijiOn;
			againOn = engine->againOn;
			engine->recOn = 0;
			engine->eijiOn = 0;
			engine->againOn = 0;
			LoopStc();
			engine->againOn = againOn;
			engine->eijiOn = eijiOn;
			engine->recOn = recOn;
		}
		kugiriYomiEnd = kugiriNum = kugiriHyokiSize = 0;
		SetKnblst(engine->curYomiPos[engine->bunsetuNum]);
		SetKnyest(engine->curYomiPos[engine->bunsetuNum]);
		engine->yomiLen = cursor = engine->curYomiPos[engine->bunsetuNum];
		engine->romajiLen = engine->romajiPos[engine->yomiLen];
		analysis->sepainit(SEPAINIT_ALL, 0, 0);
	}
	if (kind == ATHEN_HIRAGANA)
		kind = ATHEN_KATAKANA;
	inputState = kind;
	kohoCur = 0;
	kohoTop = kohoEnd = 0;
	sepaNextReq = 0;
	kohoNum = 0;
	return 0;
}

/* CAPITAL_* */
void CManager::AtHenUpLow(short mode)
{
	engine->UCSCapitalCvtString(mode, engine->hyoki, engine->curHyokiPos[1] / sizeof(unsigned short),
	    engine->hyoki);
}

/*
 * Writes the phrase in engine->hyoki: the candidate kohoCur (or its reading, in INPUT_KOHO) if kind is 0, or in the
 * form ATHEN_*. What comes after it in the text moves. Returns 1 if the form ATHEN_* of the only phrase that is left is
 * too long: it was cut.
 */
int CManager::XferChg(short kind)
{
	register short i;
	register short pos;
	short len;
	short size;
	short num;
	short top;
	short diff;
	short oldSize;
	short yomiDiff;
	short yomiLen;
	unsigned char *src;
	unsigned char hyoki[HYOKI_SIZE_MAX + 2];
	short allLen;
	short part;

	if (!kind) {
		if (kohoCur != kohoNum && inputState != INPUT_KOHO) {
			top = engine->curYomiPos[1] - engine->jikoho[kohoCur].fuzoLen;
			size = engine->jikoho[kohoCur].hyokiSize;
			copynum(size, &engine->jikohoText[Hpcal(kohoCur)], hyoki);
		} else {
			top = size = 0;
		}
		num = engine->InhyMake_w(1, engine->curYomiPos[1] - top, &engine->yomi[top], &engine->yomiAttr[top],
		    &engine->yomiState[top], &engine->romaji[engine->romajiPos[top]], &engine->romajiPos[top],
		    (unsigned short *)&hyoki[size]);
		if (engine->unityOn && num) {
			if (*engine->yomiAttr & YOMI_FIXED && !size) {
				short restLen = num - engine->curBunsetu->hyokiSize / 2;
				short newLen;

				if (restLen > 0) {
					engine->UCSZenOrHanUnityString(
					    (unsigned short *)&hyoki[engine->curBunsetu->hyokiSize], restLen,
					    (unsigned short *)&hyoki[engine->curBunsetu->hyokiSize], &newLen,
					    (HYOKI_SIZE_MAX - size) / sizeof(unsigned short));
					num = newLen + engine->curBunsetu->hyokiSize / 2;
				}
			} else {
				engine->UCSZenOrHanUnityString((unsigned short *)&hyoki[size], num,
				    (unsigned short *)&hyoki[size], &num,
				    (HYOKI_SIZE_MAX - size) / sizeof(unsigned short));
			}
		}
		num *= 2;
		size += num;
	} else {
		yomiLen = engine->curYomiPos[1];
		if (inputState == INPUT_KUGIRI)
			yomiLen = cursor;
		if (kind == ATHEN_ALPHA || (kind == ATHEN_HAN && inputState == INPUT_ATOHEN_ALPHA)
		    || (kind == ATHEN_HAN && inputState == INPUT_ATOHEN_HAN && prevAtHenKind == ATHEN_ALPHA)) {
			len = inputState == INPUT_READING ? engine->romajiLen : engine->romajiPos[yomiLen];
			if (len == -1) {
				for (len = yomiLen; engine->romajiPos[len] == -1; len++)
					;
				len = engine->romajiPos[len];
			}
			src = engine->romaji;
		} else {
			len = inputState == INPUT_READING ? engine->yomiLen : yomiLen;
			src = engine->yomi;
		}
		if (len > ATHEN_LEN_MAX) {
			/* Only the beginning changes: it is divided from the rest, as when the user moves the end. */
			if (inputState == INPUT_READING) {
				BstSift(0);
				kugiriYomiEnd = engine->yomiLen;
			} else if (inputState != INPUT_KUGIRI) {
				kugiriYomiEnd = 0;
				if (engine->henkanMode == HENKANMODE_AUTO && GetKnblst() < engine->yomiLen)
					ToKugiriSub(engine->bunsetuNum + 1);
				else
					ToKugiriSub(1);
			}
			inputState = INPUT_KUGIRI;
			if (kind == ATHEN_ALPHA
			    || (kind == ATHEN_HAN && inputState == INPUT_ATOHEN_ALPHA /* redundant as written */)) {
				for (pos = 0, i = 0;; i++) {
					if (engine->romajiPos[i] > ATHEN_LEN_MAX) {
						len = engine->romajiPos[pos];
						break;
					}
					if (engine->romajiPos[i] != -1)
						pos = i;
				}
			} else {
				len = ATHEN_LEN_MAX;
				pos = ATHEN_LEN_MAX;
				if (engine->romajiPos[len] == -1) {
					len = OnShort(len);
					pos = len;
				}
			}
			cursor = pos;
		}
		part = 0;
		if (atHenPart && atHenLen < len) {
			part = 1;
			allLen = len;
			len = atHenLen;
		}
		if (kind == ATHEN_HIRAGANA || kind == ATHEN_KATAKANA || kind == ATHEN_ALPHA) {
			size = engine->hkcvt_w(kind == ATHEN_HIRAGANA, src, len, (unsigned short *)hyoki) * 2;
		} else {
			size = len;
			engine->HanCvts_w(src, size, (unsigned short *)hyoki);
			size += size;
		}
		atHenSize = size;
		if (part) {
			/* The rest is in hiragana. */
			i = engine->hkcvt_w(1, src + len, allLen - len, (unsigned short *)&hyoki[size]) * 2;
			size = i + size;
		}
		if (engine->unityAtoHenkan && engine->unityOn) {
			engine->UCSZenOrHanUnityString((unsigned short *)hyoki, size / sizeof(unsigned short),
			    (unsigned short *)hyoki, &size, HYOKI_SIZE_MAX / 2);
			size *= 2;
		}
	}
	if (inputState == INPUT_READING) {
		engine->bunsetuNum = 1;
		engine->curYomiPos[1] = engine->yomiLen;
		engine->hyokiSize = size;
		engine->curHyokiPos[1] = size;
		if (engine->henkanMode == HENKANMODE_AUTO) {
			analysis->sepainit(SEPAINIT_ALL, 0, 0);
			cursor = engine->yomiLen;
			SetKnblst(engine->yomiLen);
			SetKnyest(engine->yomiLen);
		}
	} else {
		if (inputState == INPUT_KUGIRI) {
			EndBstDelCheck(1, size);
			oldSize = 0;
			diff = size;
			yomiDiff = cursor;
			for (i = engine->bunsetuNum; i >= 0; i--) {
				engine->curHyokiPos[i + 1] = engine->curHyokiPos[i];
				engine->curYomiPos[i + 1] = engine->curYomiPos[i];
			}
			copynum(engine->bunsetuNum * sizeof(HTBL2), engine->curBunsetu, engine->curBunsetu + 1);
			engine->bunsetuNum++;
		} else {
			oldSize = engine->curHyokiPos[1];
			diff = size - oldSize;
			yomiDiff = 0;
			if (diff > 0 && engine->bunsetuNum > 1) {
				EndBstDelCheck(0, diff);
				if (!engine->bunsetuNum) {
					engine->bunsetuNum = 1;
					engine->hyokiSize = engine->curHyokiPos[1];
					engine->yomiLen = engine->curYomiPos[1];
					engine->romajiLen = engine->romajiPos[engine->yomiLen];
				}
			}
		}
		if (cursor > engine->yomiLen)
			cursor = engine->yomiLen;
		copynum_w((engine->hyokiSize - oldSize) / sizeof(unsigned short),
		    (unsigned short *)((unsigned char *)engine->hyoki + oldSize),
		    (unsigned short *)((unsigned char *)engine->hyoki + size));
		engine->hyokiSize += diff;
		for (i = 1; i <= engine->bunsetuNum; i++) {
			engine->curHyokiPos[i] += diff;
			engine->curYomiPos[i] += yomiDiff;
		}
	}
	if (engine->bunsetuStart > 0 && engine->bunsetuNum == 1
	    && engine->hyokiStart + engine->hyokiSize > HYOKI_SIZE_MAX) {
		Bst1stOverProc();
		if (kind)
			return 1;
	}
	if (engine->hyokiStart + size > HYOKI_SIZE_MAX)
		size = HYOKI_SIZE_MAX - engine->hyokiStart;
	copynum_w(size / sizeof(unsigned short), (unsigned short *)hyoki, engine->hyoki);
	return 0;
}

/* The only phrase that is left is too long: it is cut, and is no longer a word of the dictionaries. */
void CManager::Bst1stOverProc()
{
	if (engine->hyokiStart + engine->hyokiSize > HYOKI_SIZE_MAX)
		engine->hyokiSize = HYOKI_SIZE_MAX - engine->hyokiStart;
	engine->curHyokiPos[1] = engine->hyokiSize;
	SetSotoWordInfoAll(engine->bunsetuStart);
	if (kohoCur)
		engine->jikoho[kohoCur].hyokiNo = HYOKINO_NO_DIC;
}

/* Takes the last phrases away until there is room for num more, and `size` bytes. */
void CManager::EndBstDelCheck(short num, short size)
{
	for (; engine->bunsetuNum;) {
		if (engine->bunsetuStart + engine->bunsetuNum + num < BUNSETU_MAX
		    && engine->hyokiStart + engine->hyokiSize + size <= HYOKI_SIZE_MAX)
			break;
		engine->hyokiSize -=
		    engine->curHyokiPos[engine->bunsetuNum] - engine->curHyokiPos[engine->bunsetuNum - 1];
		engine->yomiLen -= engine->curYomiPos[engine->bunsetuNum] - engine->curYomiPos[engine->bunsetuNum - 1];
		engine->romajiLen = engine->romajiPos[engine->yomiLen];
		engine->bunsetuNum--;
	}
}

/* Finds the page of the list that has the candidate kohoCur: kohoTop and kohoEnd. */
void CManager::SnppSet()
{
	register short width; /* set, never read */
	register short no;
	short num; /* set, never read */

	while (kohoCur >= kohoEnd) {
		kohoTop = kohoEnd;
		for (width = 0; kohoEnd < kohoNum && kohoEnd < kohoTop + kohoPageMax;)
			kohoEnd++;
		if (kohoEnd >= kohoNum)
			break;
		if (kohoTop == kohoEnd) /* redundant as written */
			kohoEnd++;
	}
	if (kohoCur < kohoTop) {
		/* The page before this one: they are counted from the first. */
		kohoEnd = kohoTop;
		no = 0;
		kohoTop = 0;
		for (;;) {
			num = 0;
			for (width = 0; no < kohoEnd && no < kohoTop + kohoPageMax;) {
				num++;
				no++;
			}
			if (no >= kohoEnd)
				break;
			kohoTop = no;
		}
	}
}

/* Whether the two candidates of the list are the same text. */
int CManager::SetJyflg2menu()
{
	short size;
	short size2;
	short len;
	short top;
	unsigned char hyoki[HYOKI_SIZE_MAX + 2];
	unsigned char hyoki2[HYOKI_SIZE_MAX + 2];

	top = engine->curYomiPos[1] - engine->jikoho[0].fuzoLen;
	size = engine->jikoho[0].hyokiSize;
	copynum(size, &engine->jikohoText[Hpcal(0)], hyoki);
	engine->inhyMode = 1;
	engine->inhyget_w(top, engine->curYomiPos[1] - top, (unsigned short *)&hyoki[size], &len);
	len *= 2;
	engine->inhyMode = 0;
	size += len;
	hyoki[size] = 0;
	hyoki[size + 1] = 0;
	top = engine->curYomiPos[1] - engine->jikoho[1].fuzoLen;
	size2 = engine->jikoho[1].hyokiSize;
	copynum(size2, &engine->jikohoText[Hpcal(1)], hyoki2);
	engine->inhyMode = 1;
	engine->inhyget_w(top, engine->curYomiPos[1] - top, (unsigned short *)&hyoki2[size2], &len);
	len *= 2;
	engine->inhyMode = 0;
	size2 += len;
	hyoki2[size2] = 0;
	hyoki2[size2 + 1] = 0;
	if (size == size2 && !yystrcmp_w((unsigned short *)hyoki, (unsigned short *)hyoki2))
		return 1;
	return 0;
}

/* The user does not want the word of the phrase, or of the one before it: its category is to be cancelled. */
void CManager::SetCatLearnK(short prev)
{
	register unsigned short no;
	unsigned char top;
	unsigned char top2;
	unsigned char end;

	no = engine->bunsetuStart;
	if (prev) {
		if (no)
			no--;
		else
			no = CATLEARN_PREV;
	}
	if (no == CATLEARN_PREV) {
		if ((engine->catGak2.set = prevCatSet)) {
			engine->catGak2.pos = prevCatPos;
			top2 = prevCatTop2;
			copynum(engine->catGak2.size = top2, prevCatHyoki, engine->catGak2.hyoki);
			engine->catGak2.size2 = prevCatSize - top2;
			copynum(engine->catGak2.size2, &prevCatHyoki[top2], engine->catGak2.hyoki2);
		}
	} else if (no < GAKU_BUNSETU_MAX - 1) {
		if ((engine->catGak2.set = engine->catSet[no])) {
			engine->catGak2.pos = engine->catPos[no];
			top = engine->catTop[no];
			top2 = engine->catTop2[no];
			end = top2 + engine->catSize2[no];
			copynum(engine->catGak2.size = top2 - top, &engine->catHyoki[top], engine->catGak2.hyoki);
			copynum(engine->catGak2.size2 = end - top2, &engine->catHyoki[top2], engine->catGak2.hyoki2);
		}
	}
}

/* preKari: the phrase before those that the analysis is to make. */
void CManager::PreKariSet()
{
	short top;
	short len;
	short no;

	if (engine->henkanMode == HENKANMODE_AUTO && engine->bunsetuNum > 0) {
		no = engine->bunsetuStart + engine->bunsetuNum - 1;
		top = engine->yomiPos[no];
		len = engine->yomiPos[no + 1] - top;
		if (len <= PREBUNSETU_YOMI_MAX) {
			engine->preKariEnable = PREKAKU_WORD;
			engine->preKari.yomiLen = len;
			copynum(len, &engine->yomiBuf[engine->yomiStart + top], engine->preKari.yomi);
			copynum(len, &engine->yomiAttrBuf[engine->yomiStart + top], engine->preKari.yomiAttr);
			engine->preKari.hyokiNo = engine->bunsetu[no].hyokiNo;
			engine->preKari.hyokiSize = engine->bunsetu[no].hyokiSize;
			engine->preKari.fuzoLen = engine->bunsetu[no].fuzoLen;
			copynum(engine->preKari.hyokiSize, &engine->hyokiBuf[engine->hyokiPos[no] + engine->hyokiStart],
			    engine->preKari.hyoki);
			copynum(sizeof(engine->preKari.hinsi), engine->bunsetu[no].hinsi, engine->preKari.hinsi);
			if (IS_NOT_SYSTEM_WORD(engine->preKari.hyokiNo))
				engine->preKariEnable = PREKAKU_YOMI;
		} else {
			SetPreKakuFlg(PREKAKU_NONE);
			engine->preKariEnable = PREKAKU_NONE;
		}
	} else if (engine->bunsetuStart) {
		no = engine->bunsetuStart - 1;
		top = engine->yomiPos[no] - engine->yomiPos[0];
		len = engine->yomiStart - top;
		if (len <= PREBUNSETU_YOMI_MAX) {
			engine->preKariEnable = PREKAKU_WORD;
			engine->preKari.yomiLen = len;
			copynum(len, &engine->yomiBuf[top], engine->preKari.yomi);
			copynum(len, &engine->yomiAttrBuf[top], engine->preKari.yomiAttr);
			engine->preKari.hyokiNo = engine->bunsetu[no].hyokiNo;
			engine->preKari.hyokiSize = engine->bunsetu[no].hyokiSize;
			engine->preKari.fuzoLen = engine->bunsetu[no].fuzoLen;
			copynum(engine->preKari.hyokiSize,
			    &engine->hyokiBuf[engine->hyokiPos[no] - engine->hyokiPos[0]], engine->preKari.hyoki);
			copynum(sizeof(engine->preKari.hinsi), engine->bunsetu[no].hinsi, engine->preKari.hinsi);
			if (IS_NOT_SYSTEM_WORD(engine->preKari.hyokiNo))
				engine->preKariEnable = PREKAKU_YOMI;
		} else {
			SetPreKakuFlg(PREKAKU_NONE);
			engine->preKariEnable = PREKAKU_NONE;
		}
	} else {
		engine->preKariEnable = PREKAKU_NONE;
	}
	if (engine->preKariEnable != PREKAKU_WORD)
		mstring(engine->preKari.hinsi, sizeof(engine->preKari.hinsi), 0);
}

/* Goes to the next group of candidates. */
void CManager::KohoNextAtr()
{
	if (JmpNextHinKoho(1))
		JikohoDsp();
}

/* Goes to the group of candidates before this one. */
void CManager::KohoPrevAtr()
{
	if (JmpNextHinKoho(0))
		JikohoDsp();
}

/* The candidate is chosen: the list goes away. */
void CManager::KohoSelKaku()
{
	if (FukuKakChk(0)) {
		gakuKugiri = 1;
		SetCatLearnK(1);
	}
	SetKoho2WordInfo(kohoCur);
	analysis->SepProofRead(PRF_CHECK_ALL, engine->bunsetuStart, 0);
	SetGakuInfo(0);
	kohoCur = kohoNum = 0;
	inputState = INPUT_CONVERTED;
	SysDisp();
}

/* The list goes away, and the first candidate comes back. */
void CManager::KohoSelEsc()
{
	kohoCur = 0;
	JikohoDsp();
	kohoNum = 0;
	inputState = INPUT_CONVERTED;
	SysDisp();
}

/* Sets kohoCur to the first candidate of the next group, or of the one before. Returns 0 if there is no other. */
int CManager::JmpNextHinKoho(short next)
{
	int no;
	int top;

	if (decHisOn && resultKind == RESULT_COMPLEMENT) {
		if (!abbrev)
			return 0;
		no = next ? abbrev->GetNextKohoGroup(kohoCur) : abbrev->GetPrevKohoGroup(kohoCur);
	} else if (next) {
		for (no = kohoCur + 1; no != kohoCur; no++) {
			if (no >= kohoNum) {
				no = 0;
				if (no == kohoCur)
					break;
			}
			if (!isSameKohoGroup(kohoCur, no))
				break;
		}
	} else {
		for (no = kohoCur - 1; no != kohoCur; no--) {
			if (no < 0) {
				no = kohoNum - 1;
				if (no == kohoCur)
					break;
			}
			if (!isSameKohoGroup(kohoCur, no))
				break;
		}
		if (no != kohoCur) {
			/* The first one of the group. */
			for (; no > 0; no--) {
				if (!isSameKohoGroup(no - 1, no))
					break;
			}
		}
	}
	if (no < 0 || no >= kohoNum)
		return 0;
	if (kohoCur < no) {
		kohoCur = no;
		for (no = kohoTop; no < kohoCur; no++) {
			top = kohoTop;
			SnppSet();
			if (top == kohoTop)
				break;
		}
		return 1;
	} else if (no < kohoCur) {
		kohoCur = no;
		kohoTop = kohoEnd = 0;
		for (no = 0; no < kohoCur; no++) {
			top = kohoTop;
			SnppSet();
			if (top == kohoTop)
				break;
		}
		return 1;
	} else {
		return 0;
	}
}

/*
 * The groups of the list: the candidates with as many attached characters, and at its end the other forms of the
 * reading. If it is sorted, those that begin with the same character, and the other forms; with KOHOSORT_TAIL there is
 * first a group of the words that end as the first one.
 */
int CManager::isSameKohoGroup(int a, int b)
{
	int i;
	int atoTop = 0;

	if (!kohoSort) {
		atoTop = kohoNum;
		for (i = kohoNum - 1; i >= 0; i--) {
			if (IS_ATOHENKAN(engine->jikoho[i]))
				atoTop = i;
			else
				break;
		}
	}

	const int isAtoA = atoTop <= a && IS_ATOHENKAN(engine->jikoho[a]);
	const int isAtoB = atoTop <= b && IS_ATOHENKAN(engine->jikoho[b]);

	if (!kohoSort) {
		if (engine->jikoho[a].fuzoLen != engine->jikoho[b].fuzoLen)
			return 0;
		if ((!isAtoA && isAtoB) || (isAtoA && !isAtoB))
			return 0;
	} else if (kohoSort == KOHOSORT_HEAD || kohoSort == KOHOSORT_CODE) {
		if (isAtoA && isAtoB)
			return 1;
		if (KOHO_HEAD(a) != KOHO_HEAD(b))
			return 0;
	} else if (kohoSort == KOHOSORT_TAIL) {
		if (isAtoA && isAtoB)
			return 1;

		const unsigned short tail = KOHO_TAIL(0);
		const unsigned short tailA = KOHO_TAIL(a);
		const unsigned short tailB = KOHO_TAIL(b);

		if (tail == tailA || tail == tailB) {
			if (tailA != tailB)
				return 0;
		} else {
			if (KOHO_HEAD(a) != KOHO_HEAD(b))
				return 0;
		}
	} else {
		/* no other order has groups */
	}
	return 1;
}

/* The next form with each call: hiragana, katakana, half-width, letters, half-width. */
void CManager::TransInOrder()
{
	switch (atHenKind) {
	case ATHEN_HIRAGANA:
		AtHenProc(ATHEN_KATAKANA);
		break;
	case ATHEN_KATAKANA:
		AtHenProc(ATHEN_HAN);
		break;
	case ATHEN_HAN:
		if (prevAtHenKind != ATHEN_ALPHA)
			AtHenProc(ATHEN_ALPHA);
		else
			AtHenProc(ATHEN_HIRAGANA);
		break;
	case ATHEN_ALPHA:
		AtHenProc(ATHEN_HAN);
		break;
	default:
		AtHenProc(ATHEN_HIRAGANA);
		break;
	}
}

/* The next form of the letters with each call: full-width, half-width. */
void CManager::TransAlphabetInOrder()
{
	if (atHenKind != ATHEN_ALPHA)
		AtHenProc(ATHEN_ALPHA);
	else
		AtHenProc(ATHEN_HAN);
}

/* The next form of the kana with each call: hiragana, katakana, half-width. */
void CManager::TransKanaInOrder()
{
	switch (atHenKind) {
	case ATHEN_HIRAGANA:
		AtHenProc(ATHEN_KATAKANA);
		break;
	case ATHEN_KATAKANA:
		AtHenProc(ATHEN_HAN);
		break;
	default:
		AtHenProc(ATHEN_HIRAGANA);
		break;
	}
}

/* Goes to the first page of the list. */
void CManager::KohoHead()
{
	if (inputState == INPUT_JIKOHO && kohoNum) {
		kohoCur = 0;
		kohoTop = 0;
		kohoEnd = kohoPageMax > kohoNum ? kohoNum : kohoPageMax;
		JikohoDsp();
	}
}

/* Goes to the last candidate. If there are more pages, the last is full and the short one is before it: SnppSet(). */
void CManager::KohoTail()
{
	if (inputState == INPUT_JIKOHO && kohoNum) {
		kohoCur = kohoNum - 1;
		kohoTop = kohoNum / kohoPageMax * kohoPageMax;
		kohoEnd = kohoNum % kohoPageMax;
		JikohoDsp();
	}
}
