/*
 * CManager: the conversion of a text that is already in the document (reconvert), and the text beside the cursor that
 * the application gives as the context of what is typed (document feed).
 */

#include "consthin.h"
#include "constnum.h"
#include "constflag.h"
#include "constatok.h"
#include "constlim.h"
#include "canalysis.h"
#include "cconvertengine.h"
#include "atokcepacket.h"
#include "cattbl.h"
#include "cmanager.h"
#include "linkmrp.h"
#include "mstrlen.h"

/* What is converted at once at the most. */
#define RCNV_SYUTA_MAX 100
#define RCNV_HYOKI_MAX 100

#define DOCFEED_YOMI_MAX 60
#define DOCFEED_HYOKI_MAX 160 /* bytes */

/*
 * Chooses what is converted again, before CMCALL_RECONVERT: the morphemes from rcnvNo on. The selected text can grow or
 * shrink to whole phrases; without one, it is the phrase at the cursor. With `exact` a selected text that would change
 * is an error, and without one the cursor must be at the end of a morpheme that is not the last, and what is after it
 * does not count.
 */
void CManager::CheckReConvertString(_tagATOKCEPACKET *packet, unsigned short exact)
{
	int i;
	int n;
	int same = 0; /* redundant as written */
	int csrNo;
	int wordNo; /* the word where the conversion begins, */
	int startNo; /* and the first of those that are decided before it */
	int suffixEnd;
	int next;
	int pos;
	int prevNo;
	int selLen;
	int yomiLen;
	int selPos;
	int orgEnd;
	int first;
	int firstHyoki;
	int firstYomi;
	int end;
	int endHyoki;
	int endYomi;
	int bunNo;
	int num;
	int error = 0;
	unsigned char *yomi;
	unsigned short *hyoki;
	long *yomiPos;
	long *hyokiPos;
	short *hinsi;
	unsigned char oldTkState;

	if (!CheckReconvApiPack(packet))
		goto fail;
	if (status == STATUS_HANKAKU) {
		rotMode = ROTMODE_KANJI;
		redispOn = 1;
		oldTkState = tkState;
		tkState = TKSTATE_NONE;
		statusInit();
		reconvHankaku = 1;
	}
	if (status != STATUS_INPUT)
		goto fail;

	yomi = (unsigned char *)packet->ptr1;
	hyoki = (unsigned short *)packet->ptr2;
	yomiPos = (long *)packet->ptr3;
	hyokiPos = (long *)packet->ptr4;
	hinsi = (short *)packet->ptr5;
	endHyoki = packet->cx; /* redundant as written */
	orgEnd = end = packet->dx;
	selPos = packet->ex;
	selLen = packet->fx;

	if (selPos >= hyokiPos[end]) {
		if (exact)
			goto fail;
		selPos = hyokiPos[end - 1];
	}
	i = selPos + selLen;
	if (i > hyokiPos[end]) {
		if (exact)
			goto fail;
		selLen = hyokiPos[end] - selPos;
	}
	if (exact) {
		for (n = end; n > 0; n--) {
			if (i == hyokiPos[n])
				break;
		}
		if (n == 0)
			goto fail;
		orgEnd = end = n;
	}

	firstHyoki = selPos;
	csrNo = GetCursorSyutaPos(firstHyoki, end, hyokiPos);
	if (yomi[yomiPos[csrNo]] == ' ') {
		if (selLen)
			error = SEPERR_RCNV_BAD_CHAR;
		else
			error = SEPERR_RCNV_NO_YOMI;
		goto fail;
	}

	if (exact && selLen) {
		startNo = wordNo = csrNo;
	} else {
		/* The word at the cursor or before it, with up to two words before it: they are its context. */
		wordNo = 0;
		for (i = 0; i < end; i++) {
			if (IS_MRP_WORD(hinsi[i]))
				wordNo = i;
			if (firstHyoki < hyokiPos[i + 1])
				break;
		}
		if (!IS_MRP_WORD(hinsi[wordNo])) {
			startNo = wordNo = csrNo;
		} else {
			startNo = wordNo;
			if (GetPrevJirituPos(startNo, end, hinsi, &prevNo)) {
				startNo = prevNo;
				if (GetPrevJirituPos(startNo, end, hinsi, &prevNo))
					startNo = prevNo;
				n = CheckYomiString(yomi, yomiPos[startNo], yomiPos[wordNo], 1);
				if (yomiPos[startNo] < n)
					startNo = wordNo;
			}
		}
	}

	/* If what can be converted at once does not cover the selected text, go without the words before. */
	first = startNo;
	firstHyoki = hyokiPos[first];
	firstYomi = yomiPos[first];
	end = GetRcnvEposLight(first, end, hyokiPos, yomiPos, hinsi);
	endHyoki = hyokiPos[end];
	endYomi = yomiPos[end];
	if (selLen && endHyoki < selPos + selLen && startNo != wordNo) {
		startNo = wordNo;
		first = wordNo;
		firstHyoki = hyokiPos[first];
		firstYomi = yomiPos[first];
		/* NOTE: bug: should be orgEnd: `end` is already cut, and the text cannot be longer again */
		end = GetRcnvEposLight(first, end, hyokiPos, yomiPos, hinsi);
		endHyoki = hyokiPos[end];
		endYomi = yomiPos[end];
	}
	if (exact && selLen && end != orgEnd) {
		error = SEPERR_RCNV_TOO_LONG;
		goto fail;
	}

	/* The same if one of those words has a character without a reading. After them, the text ends there. */
	n = CheckYomiString(yomi, yomiPos[startNo], endYomi, 0);
	if (startNo != wordNo && n < yomiPos[wordNo]) {
		startNo = wordNo;
		first = wordNo;
		firstHyoki = hyokiPos[first];
		firstYomi = yomiPos[first];
		n = CheckYomiString(yomi, yomiPos[startNo], endYomi, 0);
	}
	if (endYomi > n) {
		for (i = startNo; i < end; i++) {
			if (n <= yomiPos[i])
				break;
		}
		end = i;
		endHyoki = hyokiPos[end];
		endYomi = yomiPos[end];
		if (exact && selLen && end != orgEnd) {
			error = SEPERR_RCNV_BAD_CHAR;
			goto fail;
		}
		for (i = firstYomi; i < endYomi; i++) {
			if (!engine->GetYomiCharKindA(yomi[i]))
				yomi[i] = ' ';
		}
		for (i = firstHyoki; i < endHyoki; i++) {
			if (hyoki[i] < ' ')
				hyoki[i] = ' ';
		}
	}
	if (first == end)
		goto fail;

	/* Convert, until a phrase begins at the word. */
retry:
	SetPreKakuFlg(PREKAKU_NONE);
	SetbDocFeedAddMode(0);
	SetCompositionFromSyuta(first, end, yomi, hyoki, yomiPos, hyokiPos);
	n = yomiPos[wordNo] - yomiPos[startNo];
	if (n && n < engine->curYomiPos[1]) {
		wordNo = startNo;
		n = 0;
	}
	if (n) {
		same = IsSameATOKReadKugiri(n, &bunNo);
		if (!same) {
			GetPrevJirituPos(wordNo, end, hinsi, &pos);
			if (pos > startNo && pos < wordNo) {
				n = yomiPos[pos] - yomiPos[startNo];
				if (IsSameATOKReadKugiri(n, &bunNo)) {
					wordNo = pos;
					same = 1;
				}
			}
			if (!same) {
				startNo = wordNo;
				first = wordNo;
				/* Redundant as written; so are the other positions and the new `end`. */
				firstHyoki = hyokiPos[first];
				firstYomi = yomiPos[first];
				end = GetRcnvEposLight(first, end, hyokiPos, yomiPos, hinsi);
				endHyoki = hyokiPos[end];
				endYomi = yomiPos[end];
				goto retry;
			}
		}
		/* The phrases of the words before become the decided text, the context of the rest. */
		KakuteiBun(bunNo);
		first = wordNo;
		firstHyoki = hyokiPos[first]; /* redundant as written; the same below */
		firstYomi = yomiPos[first];
	}

	/* The phrases that cover the selected text, or the one with the cursor. */
	num = end - first;
	if (selLen) {
		n = selLen;
		if (selPos > hyokiPos[wordNo])
			n += selPos - hyokiPos[wordNo];
		for (i = 0; i < num; i++) {
			if (hyokiPos[wordNo + i] - hyokiPos[wordNo] >= n)
				break;
		}
		yomiLen = yomiPos[wordNo + i] - yomiPos[wordNo];
		for (; engine->yomiLen < yomiLen;) {
			if (i < 2)
				break;
			i--;
			yomiLen = yomiPos[wordNo + i] - yomiPos[wordNo];
		}
		IsSameATOKReadKugiri(yomiLen, &bunNo);
		if (bunNo >= 2 && (engine->curBunsetu[bunNo - 1].hyokiNo & HYOKINO_SOTO))
			bunNo--;
	} else {
		bunNo = 1;
		next = GetCursorSyutaPos(selPos, end, hyokiPos);
		next++;
		i = yomiPos[next] - yomiPos[wordNo];
		if (engine->curYomiPos[bunNo] < i)
			IsSameATOKReadKugiri(i, &bunNo);
	}
	engine->yomiLen = engine->curYomiPos[bunNo];
	for (i = 0; i < num; i++) {
		if (engine->yomiLen <= yomiPos[wordNo + i] - yomiPos[wordNo])
			break;
	}
	first = wordNo; /* redundant as written */
	firstHyoki = hyokiPos[first];
	end = first + i;
	endHyoki = hyokiPos[end];
	docFeedOn = SetDocFeedSfixInfo(end, first + num, yomi, hyoki, yomiPos, hyokiPos, hinsi, bunNo, &suffixEnd);
	atokFlash();
	if (exact && selLen && end != orgEnd) {
		error = SEPERR_RCNV_TOO_LONG;
		goto fail;
	}

	packet->rcnvHyokiPos = firstHyoki;
	packet->rcnvHyokiLen = endHyoki - firstHyoki;
	packet->rcnvNo = first;
	packet->rcnvNum = end - first;
	packet->rcnvPrefixNo = startNo;
	packet->rcnvSuffixEnd = suffixEnd;
	packet->rcnvDecLen = 0;
	packet->rcnvFeedLen = 0;
	packet->ptr6 = engine->decHyoki;
	packet->ptr7 = docFeedHyoki;
	if (engine->decEnable)
		packet->rcnvDecLen = engine->decHyokiSize / sizeof(unsigned short);
	if (docFeedOn)
		packet->rcnvFeedLen = docFeedHyokiSize / sizeof(unsigned short);
	if (!reconvHankaku) {
		kanaLockReq = 0;
		beepReq = 0;
		dispFlags = 0;
	}
	return;

fail:
	packet->rcnvHyokiPos = 0;
	packet->rcnvHyokiLen = 0;
	packet->rcnvNo = 0;
	packet->rcnvNum = 0;
	packet->rcnvPrefixNo = 0;
	packet->rcnvSuffixEnd = 0;
	packet->rcnvDecLen = 0;
	packet->rcnvFeedLen = 0;
	packet->ptr6 = engine->decHyoki;
	packet->ptr7 = docFeedHyoki;
	packet->ax = CMAX_ERROR;
	if (reconvHankaku) {
		rotMode = ROTMODE_HANKAKU;
		redispOn = 1;
		/* NOTE: bug: it has no value if the call before found a text: that one has changed status already */
		tkState = oldTkState;
		statusInit();
		reconvHankaku = 0;
	}
	kanaLockReq = 0;
	beepReq = 0;
	dispFlags = 0;
	sysMsgOn &= 0xFF;
	if (error) {
		emeseg(error);
		dispFlags &= DISPFLAG_ERROR | DISPFLAG_SYSLINE | DISPFLAG_SYSLINE_GONE;
	}
	return;
}

/*
 * Keeps the phrase bunNo in docFeed*, if a category has chosen its word together with the phrase before and if the text
 * from the morpheme `first` on begins with it. Returns 0 if not, or if it is too long. *end = the morpheme after it, or
 * `first`.
 */
int CManager::SetDocFeedSfixInfo(int first, int last, unsigned char *yomi, unsigned short *hyoki, long *yomiPos,
    long *hyokiPos, short *hinsi, int bunNo, int *end)
{
	int i;

	*end = first;
	if (bunNo) {
		if (engine->bunsetuNum <= bunNo)
			return 0;
		if (!engine->catSet[bunNo])
			return 0;
		if (!(engine->catPos[bunNo] & CATPOS_PREV) && !(engine->catPos[bunNo] & CATPOS_PREV2))
			return 0;
	} else {
		if (!engine->bunsetuNum)
			return 0;
	}
	docFeedYomiLen = engine->curYomiPos[bunNo + 1] - engine->curYomiPos[bunNo];
	docFeedHyokiSize = engine->curHyokiPos[bunNo + 1] - engine->curHyokiPos[bunNo];
	if (docFeedYomiLen > DOCFEED_YOMI_MAX)
		return 0;
	if (docFeedHyokiSize > DOCFEED_HYOKI_MAX)
		return 0;
	copynum(docFeedYomiLen, engine->yomi + engine->curYomiPos[bunNo], docFeedYomi);
	copynum_w(docFeedHyokiSize / sizeof(unsigned short),
	    (unsigned short *)((unsigned char *)engine->hyoki + engine->curHyokiPos[bunNo]), docFeedHyoki);
	docFeedYomi[docFeedYomiLen] = 0;
	docFeedHyoki[docFeedHyokiSize / sizeof(unsigned short)] = 0;
	if (hyokiPos[last] - hyokiPos[first] < (int)(docFeedHyokiSize / sizeof(unsigned short)))
		return 0;
	if (ystrcmp_w(docFeedHyoki, hyoki + hyokiPos[first]) == -1)
		return 0;
	for (i = first; i < last; i++) {
		if (hyokiPos[i] - hyokiPos[first] >= (int)(docFeedHyokiSize / sizeof(unsigned short)))
			break;
	}
	*end = i;
	return 1;
}

/* Converts the morphemes from `first` to the one before `last`, as if their reading had been typed. */
void CManager::SetCompositionFromSyuta(int first, int last, unsigned char *yomi, unsigned short *hyoki, long *yomiPos,
    long *hyokiPos)
{
	int firstHyoki;
	int firstYomi;
	int endHyoki;
	int endYomi;
	short yomiLen;
	short hyokiSize;
	short num;
	unsigned char yomiBuf[READING_MAX + 2];
	unsigned short hyokiBuf[HYOKI_SIZE_MAX / 2 + 2];
	short yomiKugiri[2];
	short hyokiKugiri[2];

	firstHyoki = hyokiPos[first];
	firstYomi = yomiPos[first];
	endHyoki = hyokiPos[last];
	endYomi = yomiPos[last];
	yomiLen = endYomi - firstYomi;
	hyokiSize = endHyoki - firstHyoki;
	copynum(yomiLen, yomi + yomiPos[first], yomiBuf);
	copynum_w(hyokiSize, hyoki + hyokiPos[first], hyokiBuf);
	hyokiSize *= sizeof(unsigned short);
	num = 1;
	yomiKugiri[0] = 0;
	yomiKugiri[1] = yomiLen;
	hyokiKugiri[0] = 0;
	hyokiKugiri[1] = hyokiSize;
	ReCnvProc(yomiLen, yomiBuf, hyokiSize, hyokiBuf, num, yomiKugiri, hyokiKugiri);
}

/*
 * Returns the end of what can be converted at once: at most RCNV_SYUTA_MAX morphemes. If they have too many
 * characters, it ends where the last word that fits whole begins, if there is one after `first`.
 */
int CManager::GetRcnvEposLight(int first, int last, long *hyokiPos, long *yomiPos, short *hinsi)
{
	int firstHyoki;
	int firstYomi;
	int endHyoki;
	int endYomi;
	int end;
	int i;
	int word;

	i = last - first;
	if (i > RCNV_SYUTA_MAX)
		last = first + RCNV_SYUTA_MAX;
	firstHyoki = hyokiPos[first];
	firstYomi = yomiPos[first];
	endHyoki = hyokiPos[last];
	endYomi = yomiPos[last];
	i = endHyoki - firstHyoki;
	if (i > RCNV_HYOKI_MAX)
		endHyoki = firstHyoki + RCNV_HYOKI_MAX;
	i = endYomi - firstYomi;
	if (i > READING_MAX)
		endYomi = firstYomi + READING_MAX;
	for (i = last; i > first; i--) {
		if (endHyoki >= hyokiPos[i] && endYomi >= yomiPos[i])
			break;
	}
	end = i;
	if (end < last) {
		for (i = first + 1, word = 0; i < end; i++) {
			if (IS_MRP_WORD(hinsi[i]))
				word = i;
		}
		if (word)
			end = word;
	}
	return end;
}

int CManager::GetNextJirituPos(int no, int num, short *hinsi, int *pos)
{
	int i;

	if (!num)
		num = 1;
	if (no >= num)
		no = num - 1;
	for (i = no + 1; i < num; i++) {
		if (IS_MRP_WORD(hinsi[i])) {
			*pos = i;
			return 1;
		}
	}
	if (IS_MRP_WORD(hinsi[no])) {
		*pos = no;
		return 0;
	}
	if (!no) {
		*pos = no;
		return 0;
	}
	for (i = no - 1; i >= 0; i--) {
		if (IS_MRP_WORD(hinsi[i])) {
			*pos = i;
			return 0;
		}
	}
	*pos = 0;
	return 0;
}

int CManager::GetPrevJirituPos(int no, int num, short *hinsi, int *pos)
{
	int i;

	if (!no) {
		*pos = no;
		return 0;
	}
	for (i = no - 1; i >= 0; i--) {
		if (IS_MRP_WORD(hinsi[i])) {
			*pos = i;
			return 1;
		}
	}
	if (IS_MRP_WORD(hinsi[no])) {
		*pos = no;
		return 0;
	}
	if (!num)
		num = 1;
	if (no >= num)
		no = num - 1;
	for (i = no; i < num; i++) {
		if (IS_MRP_WORD(hinsi[i])) {
			*pos = i;
			return 0;
		}
	}
	*pos = 0;
	return 0;
}

int CManager::IsSameATOKReadKugiri(int yomiPos, int *bunNo)
{
	int i;

	for (i = 0; engine->bunsetuNum >= i; i++) {
		if (engine->curYomiPos[i] == yomiPos) {
			*bunNo = i;
			return 1;
		}
		if (engine->curYomiPos[i] > yomiPos)
			break;
	}
	if (engine->bunsetuNum < i)
		i = engine->bunsetuNum;
	*bunNo = i;
	return 0;
}

/* Whether the pieces of the text are well formed. */
int CManager::CheckReconvApiPack(_tagATOKCEPACKET *packet)
{
	int i;
	int num;
	long *yomiPos = (long *)packet->ptr3;
	long *hyokiPos = (long *)packet->ptr4;

	if (!packet->bx || !packet->cx || !packet->dx)
		return 0;
	if (yomiPos[0] || hyokiPos[0])
		return 0;
	num = packet->dx;
	for (i = 0; i < num; i++) {
		if (yomiPos[i + 1] <= yomiPos[i])
			return 0;
		if (hyokiPos[i + 1] <= hyokiPos[i])
			return 0;
	}
	return 1;
}

/*
 * Returns the place of the first character that has no reading (a space has none), or `last`; with `back` that of the
 * last one, or `first` - 1.
 */
int CManager::CheckYomiString(unsigned char *yomi, int first, int last, int back)
{
	int i;

	if (back) {
		for (i = last - 1; i >= first; i--) {
			if (!engine->GetYomiCharKindA(yomi[i]) || yomi[i] == ' ')
				break;
		}
	} else {
		for (i = first; i < last; i++) {
			if (!engine->GetYomiCharKindA(yomi[i]) || yomi[i] == ' ')
				break;
		}
	}
	return i;
}

/* Returns the morpheme with the character csr, num if it is after them all. */
int CManager::GetCursorSyutaPos(int csr, int num, long *hyokiPos)
{
	int i;

	for (i = 0; i < num; i++) {
		if (csr < hyokiPos[i + 1])
			break;
	}
	return i;
}

/* Shows the candidates of the text that CheckReConvertString() chose. */
void CManager::SetReConvertString(_tagATOKCEPACKET *packet, unsigned short)
{
	int i;
	short num;
	short yomiKugiri[2];
	short hyokiKugiri[2];

	if (status != STATUS_INPUT && status != STATUS_CONVERSION) {
		packet->ax = CMAX_ERROR;
		return;
	}
	if (!packet->bx || !packet->cx) {
		packet->ax = CMAX_ERROR;
		return;
	}
	if (reconvHankaku) {
		short kana;

		modmsg();
		kana = GetExpectInputModeKanaState();
		if (kana == KANASTATE_YES)
			AutoKanaLock(KANALOCK_ON);
		else if (kana == KANASTATE_NO)
			AutoKanaLock(KANALOCK_OFF);
		reconvHankaku = 0;
	}
	reconvYomiLen = packet->bx;
	reconvHyokiSize = packet->cx;
	if (reconvYomiLen > READING_MAX)
		reconvYomiLen = READING_MAX;
	if (reconvHyokiSize > RCNV_HYOKI_MAX)
		reconvHyokiSize = RCNV_HYOKI_MAX;
	copynum(reconvYomiLen, packet->ptr1, reconvYomi);
	copynum_w(reconvHyokiSize, (unsigned short *)packet->ptr2, reconvHyoki);
	for (i = 0; i < reconvYomiLen; i++) {
		if (!engine->GetYomiCharKindA(reconvYomi[i]))
			reconvYomi[i] = ' ';
	}
	for (i = 0; i < reconvHyokiSize; i++) {
		if (reconvHyoki[i] < ' ')
			reconvHyoki[i] = ' ';
	}
	reconvHyokiSize *= sizeof(unsigned short);
	num = 1;
	yomiKugiri[0] = 0;
	yomiKugiri[1] = reconvYomiLen;
	hyokiKugiri[0] = 0;
	hyokiKugiri[1] = reconvHyokiSize;
	if (status == STATUS_CONVERSION)
		atokFlash();
	ReCnvCandProc(reconvYomiLen, reconvYomi, reconvHyokiSize, reconvHyoki, num, yomiKugiri, hyokiKugiri);
	reconvOn = 1;
}

/* `mode` is CHANGEREAD_KEEP, or any other value for CHANGEREAD_CONVERT. */
void CManager::SetChangeRead(_tagATOKCEPACKET *packet, unsigned short mode)
{
	CnvReadAny(mode, packet->bx, (unsigned char *)packet->ptr1);
}

/*
 * At the first key of a reading: the phrase before the cursor is given to the engine as if it had just been decided,
 * and the one after it is kept to be converted together with the reading.
 */
void CManager::SetDocumentFeedString(_tagATOKCEPACKET *packet, unsigned short)
{
	int i;
	int csr;
	int num;
	int hyokiLen;
	int yomiLen;
	unsigned char *yomi;
	unsigned short *hyoki;
	long *yomiPos;
	long *hyokiPos;
	unsigned short *hinsi;
	CLinkMrp *link;
	int frontYomi;
	int frontYomiLen;
	int backYomi;
	int backYomiLen;
	int frontHyoki;
	int frontHyokiLen;
	int backHyoki;
	int backHyokiLen;
	HTBL2 *front;
	HTBL2 *back;
	short bunNum;
	short yomiKugiri[2];
	short hyokiKugiri[2];
	unsigned short lastKey;
	unsigned short keyState;

	if (!CheckReconvApiPack(packet))
		goto fail;
	if (!(status == STATUS_CONVERSION && inputState == INPUT_READING && inputLen + engine->romajiLen == 1))
		goto fail;
	if (inputLen) {
		lastKey = inputBuf[0];
		keyState = inputState2[0];
	} else {
		lastKey = engine->romaji[0];
		keyState = engine->yomiState[0];
	}
	lastKey &= 0xFF; /* redundant as written */
	if (keyState & YOMISTATE_CAPS)
		lastKey |= KEYCODE_CAPS;
	if (keyState & YOMISTATE_SHIFT)
		lastKey |= KEYCODE_SHIFT;
	if (keyState & YOMISTATE_TENKEY)
		lastKey |= KEYCODE_TENKEY;

	yomi = (unsigned char *)packet->ptr1;
	hyoki = (unsigned short *)packet->ptr2;
	yomiPos = (long *)packet->ptr3;
	hyokiPos = (long *)packet->ptr4;
	hinsi = (unsigned short *)packet->ptr5;
	yomiLen = packet->bx;
	hyokiLen = packet->cx;
	num = packet->dx;
	csr = packet->ex;
	yomi[yomiLen] = 0;
	hyoki[hyokiLen] = 0;
	for (i = 0; i < yomiLen; i++) {
		if (!engine->GetYomiCharKindA(yomi[i]))
			yomi[i] = ' ';
	}
	for (i = 0; i < hyokiLen; i++) {
		if (hyoki[i] < ' ')
			hyoki[i] = ' ';
	}

	link = new CLinkMrp(analysis);
	if (link) {
		front = new HTBL2;
		back = new HTBL2;
		if (front && back) {
			SetPreKakuFlg(PREKAKU_NONE);
			SetbDocFeedAddMode(0);
			if (link->CreateBunsetu(hyoki, yomi, num, csr, hyokiPos, yomiPos, hinsi, MRPDIR_BACK, frontYomi,
			        frontYomiLen, frontHyoki, frontHyokiLen, front)) {
				bunNum = 1;
				yomiKugiri[0] = 0;
				yomiKugiri[1] = frontYomiLen;
				hyokiKugiri[0] = 0;
				hyokiKugiri[1] = frontHyokiLen * sizeof(unsigned short);
				CnvFake(frontYomiLen, yomi + frontYomi, frontHyokiLen * sizeof(unsigned short),
				    hyoki + frontHyoki, bunNum, yomiKugiri, hyokiKugiri);
				copynum(sizeof(HTBL2), front, engine->curBunsetu);
				KakuteiBun(1);
				atokFlash();
				/* The letter that was typed went away with the text. */
				key = lastKey;
				KanTransMain();
			}
			if (link->CreateBunsetu(hyoki, yomi, num, csr, hyokiPos, yomiPos, hinsi, MRPDIR_FORWARD,
			        backYomi, backYomiLen, backHyoki, backHyokiLen, back)) {
				docFeedYomiLen = backYomiLen;
				docFeedHyokiSize = backHyokiLen * sizeof(unsigned short);
				if (docFeedYomiLen < DOCFEED_YOMI_MAX && docFeedHyokiSize < DOCFEED_HYOKI_MAX) {
					copynum(docFeedYomiLen, yomi + backYomi, docFeedYomi);
					copynum_w(docFeedHyokiSize / sizeof(unsigned short), hyoki + backHyoki,
					    docFeedHyoki);
					docFeedYomi[docFeedYomiLen] = 0;
					docFeedHyoki[docFeedHyokiSize / sizeof(unsigned short)] = 0;
					SetbDocFeedAddMode(1);
				}
			}
			delete front;
			delete back;
		}
		delete link;
	}

	packet->rcnvHyokiPos = 0;
	packet->rcnvHyokiLen = 0;
	packet->rcnvNo = 0;
	packet->rcnvNum = 0;
	packet->rcnvPrefixNo = 0;
	packet->rcnvSuffixEnd = 0;
	packet->rcnvDecLen = 0;
	packet->rcnvFeedLen = 0;
	packet->ptr6 = engine->decHyoki;
	packet->ptr7 = docFeedHyoki;
	if (engine->decEnable)
		packet->rcnvDecLen = engine->decHyokiSize / sizeof(unsigned short);
	if (docFeedOn)
		packet->rcnvFeedLen = docFeedHyokiSize / sizeof(unsigned short);
	return;

fail:
	packet->rcnvHyokiPos = 0;
	packet->rcnvHyokiLen = 0;
	packet->rcnvNo = 0;
	packet->rcnvNum = 0;
	packet->rcnvPrefixNo = 0;
	packet->rcnvSuffixEnd = 0;
	packet->rcnvDecLen = 0;
	packet->rcnvFeedLen = 0;
	packet->ptr6 = engine->decHyoki;
	packet->ptr7 = docFeedHyoki;
	packet->ax = CMAX_ERROR;
	return;
}
