/*
 * CManager: the text being typed, as it is on the screen: the phrases that are converted, the reading, the letters that
 * are not kana yet, and the comments on the phrases.
 */

#include "consthin.h"
#include "cmanager.h"
#include "cmntmanager.h"
#include "kana.h"
#include "mgrdata.h"
#include "mstrlen.h"
#include "syscolor.h"

/* The room of dispText, in bytes, and that of one comment in it, in characters. */
#define DISPTEXT_SIZE 200
#define CMNTDISP_MAX 80

/* CommentPhraseDisp(): no phrase is the current one */
#define ACTIVE_NONE -1

/* Makes dispText and dispAttr, and the cursor in them. All the lengths are in bytes. */
void CManager::SysDisp()
{
	short size;
	short len;
	short start;
	short inputTop;
	short csr;
	short tailSize;
	unsigned char attr;
	unsigned char curAttr;
	unsigned char append;
	short oldSize;
	short oldGuideLen;

	append = 0;
	if (dispAppend) {
		dispAppend = 0;
		if (dispReady == 1) {
			if (inputState == dispInputState)
				append = 1;
			else
				dispReady = 0;
		}
	}
	if (!append)
		cursorTail = 0;
	if (dispOff)
		goto end;
	if (packKind == PACK_DECIDE_PART)
		unk_10E0 = 2;

	if (status == STATUS_DELETE_WORD) {
		/* The word, and after it: delete? [Y/N] */
		unsigned short question[] = { 0x3092, 0x524A, 0x9664, ' ', '[', 'Y', '/', 'N', ']', 0 };

		csr = tailSize = 0;
		mstring(dispAttr, DISPTEXT_SIZE, InputHenCol);
		len = mstrcpy_w((unsigned short *)dispText, (unsigned short *)deleteHyoki);
		size = len;
		len = len * sizeof(unsigned short);
		mstring(dispAttr, len, HenBunCol);
		/* NOTE: bug: no test of the length: with more than 91 characters it goes on into dispAttr */
		size += mstrcpy_w((unsigned short *)&dispText[len], question);
		size = size * sizeof(unsigned short);
	} else {
		if (inputState == INPUT_JIKOHO) {
			if ((short)(extMl3 & EXTML3_KOHO_GUIDE))
				jikohoShown = 1;
			else
				SyslKohoDisp();
		} else if (jikohoShown) {
			if (guide != GUIDE_NONE)
				guide = GUIDE_NONE;
			else
				syscl2();
			jikohoShown = 0;
		}
		oldGuideLen = cmntGuideLen;
		if (append == 1) {
			size = dispEnd - dispTailSize;
			csr = dispCursor;
			tailSize = dispTailSize;
		} else {
			cmntGuideLen = cmntGuideNum = 0;
			mstring(dispAttr, DISPTEXT_SIZE, InputHenCol);
			size = InActivePhraseDisp(0);
			tailSize = 0;
			if (inputState == INPUT_KUGIRI) {
				size = KugiriPhraseDisp(size, &csr);
				dispChangeTop = csr;
			} else {
				dispInputTop = -1;
				if (inputState > INPUT_READING) {
					size = ActivePhraseDisp(size, &csr);
					dispChangeTop = 0;
				}
				/* The last test is redundant as written. */
				if (inputState <= INPUT_READING
				    || (engine->henkanMode == HENKANMODE_AUTO && inputState < INPUT_KUGIRI)) {
					/* The reading, after the phrases that are converted already. */
					start = engine->henkanMode == HENKANMODE_AUTO
					    ? engine->curYomiPos[engine->bunsetuNum]
					    : 0;
					engine->inhyget_w(start, cursor - start, (unsigned short *)&dispText[size],
					    &len);
					len = len * sizeof(unsigned short);
					katrset(start, cursor - start, &dispAttr[size]);
					size += len;
					if (inputLen) {
						/* The letters are at the cursor. */
						dispInputTop = size;
						if (inputAttr[0] & YOMI_FIXED) {
							attr = KoteiCol;
							curAttr = KoteiCurCol;
						} else {
							attr = InputHenCol;
							curAttr = InputHenCurCol;
						}
						if (inputAttr[0] & YOMI_HAN) {
							engine->HanCvts_w(inputBuf, inputLen,
							    (unsigned short *)&dispText[size]);
							len = inputLen * sizeof(unsigned short);
						} else {
							len = engine->hkcvt_w(0, inputBuf, inputLen,
							    (unsigned short *)&dispText[size]);
							len = len * sizeof(unsigned short);
						}
						if (engine->unityReading && engine->unityOn) {
							engine->UCSZenOrHanUnityString(
							    (unsigned short *)&dispText[size],
							    len / sizeof(unsigned short),
							    (unsigned short *)&dispText[size], &len,
							    DISPTEXT_SIZE / 2 - size / sizeof(unsigned short));
							len = len * sizeof(unsigned short);
						}
						mstring(&dispAttr[size], len, attr);
						if (inputCursor != inputLen) {
							inputTop = size;
							csr = inputTop + inputCursor * sizeof(unsigned short);
							dispAttr[csr] = dispAttr[csr + 1] = curAttr;
						}
						size += len;
						dispInputEnd = size;
					}
					if (cursor != engine->yomiLen) {
						engine->inhyget_w(cursor, engine->yomiLen - cursor,
						    (unsigned short *)&dispText[size], &len);
						len = len * sizeof(unsigned short);
						if (!inputLen || inputCursor == inputLen) {
							csr = size;
							if (engine->yomiAttr[cursor] & YOMI_FIXED)
								dispAttr[size] = KoteiCurCol;
							else
								dispAttr[size] = InputHenCurCol;
							dispAttr[size + 1] = dispAttr[size];
						}
						katrset(cursor, engine->yomiLen - cursor, &dispAttr[size]);
						size += len;
					} else {
						if (!inputLen || inputCursor == inputLen) {
							csr = size;
							if (size)
								cursorTail = CURSORTAIL_ON;
						}
					}
				}
			}
			dispTailSize = tailSize;
			if (dispInputTop == -1)
				dispInputTop = dispInputEnd = csr;
			dispCursor = csr;
			dispInputState = inputState;
			dispReady = 1;
		}
	}

	oldSize = dispSize;
	dispSize = size;
	size += tailSize;
	if ((unsigned short)size > DISPTEXT_SIZE)
		size = DISPTEXT_SIZE;
	dispEnd = size;
	dispText[size] = 0;
	dispText[size + 1] = 0;
	if (size || oldSize) {
		if (csr > size) /* redundant as written, with the next two lines: they are done again below */
			csr = size;
		clientCursor = csr;
		dispFlags |= DISPFLAG_TEXT | DISPFLAG_ATTR | DISPFLAG_CURSOR;
		if (cursorTail)
			dispFlags |= DISPFLAG_CURSOR_TAIL;
	}
	/* NOTE: bug: oldGuideLen has no value in STATUS_DELETE_WORD: the line can be cleared for nothing */
	if (oldGuideLen && !cmntGuideLen)
		syscl2();
	if (csr > size)
		csr = size;
	clientCursor = csr;
end:
	unk_10E0 = 0;
}

/* The phrases before bunsetuStart. Returns the size of the text. */
short CManager::InActivePhraseDisp(short size)
{
	if (engine->hyokiStart)
		size = CommentPhraseDisp(0, 0, 0, engine->bunsetuStart, ACTIVE_NONE);
	return size;
}

/* The phrases from bunsetuStart on: the first one is the current one. */
short CManager::ActivePhraseDisp(short size, short *csr)
{
	short top;

	top = size;
	size = CommentPhraseDisp(size, engine->hyokiStart, engine->bunsetuStart,
	    engine->bunsetuStart + engine->bunsetuNum, engine->bunsetuStart);
	*csr = top;
	return size;
}

/* While the user changes where the phrase ends: its reading, the part after the end, the next phrases. */
short CManager::KugiriPhraseDisp(short size, short *csr)
{
	short len;

	*csr = size;
	engine->inhyget_w(0, cursor, (unsigned short *)&dispText[size], &len);
	if (len)
		kugiriLastPos = (len - 1) * sizeof(unsigned short);
	else
		kugiriLastPos = 0;
	len = len * sizeof(unsigned short);
	mstring(&dispAttr[size], len, MihenBunCol);
	size += len;
	engine->inhyget_w(cursor, kugiriYomiEnd - cursor, (unsigned short *)&dispText[size], &len);
	len = len * sizeof(unsigned short);
	mstring(&dispAttr[size], len, InputHenCol);
	/* NOTE: bug: the text begins at *csr: hyokiStart lacks the comments of the phrases before this one */
	katrset(0, kugiriYomiEnd, &dispAttr[engine->hyokiStart]);
	size += len;
	if (engine->bunsetuNum)
		size = CommentPhraseDisp(size, engine->hyokiStart, engine->bunsetuStart,
		    engine->bunsetuStart + engine->bunsetuNum, ACTIVE_NONE);
	return size;
}

/*
 * The phrases from `start` to the one before `end`, each with its comment: they go to dispText from `size` on, their
 * written form is at hyokiPos. active is the current one.
 */
short CManager::CommentPhraseDisp(short size, short hyokiPos, short start, short end, short active)
{
	short attr;
	register short i;
	register short len;
	unsigned short text[96];
	const unsigned short *str;

	for (i = start; i < end; i++) {
		len = engine->hyokiPos[i + 1] - engine->hyokiPos[i];
		if (size + len > DISPTEXT_SIZE)
			len = DISPTEXT_SIZE - size;
		if (i == active) {
			if (inputState == INPUT_KOHO) {
				attr = MihenBunCol;
			} else {
				attr = HenBunCol;
				if (engine->bunsetu[i].hyokiNo & HYOKINO_RIREKI)
					attr = MihenBunCol;
			}
		} else {
			attr = HenkanCol;
		}
		MakeDsp(&dispText[size], &dispAttr[size], &engine->hyokiBuf[hyokiPos], attr, len);
		size += len;
		hyokiPos += len;

		len = cmntManager->getCmntStrLen(i);
		if (len) {
			int j;
			unsigned short c;

			if ((unsigned short)len > CMNTDISP_MAX)
				len = CMNTDISP_MAX;
			str = cmntManager->getCmntStr(i);
			mstrcpy_w(text, cmntOpen);
			for (j = 0; j < len; j++) {
				c = str[j];
				if (c == '\n')
					text[cmntOpenLen + j] = UCS_NAKATEN;
				else
					text[cmntOpenLen + j] = c;
			}
			mstrcpy_w(&text[cmntOpenLen + len], cmntClose);
			len += cmntOpenLen + cmntCloseLen;
			text[len] = 0;
			str = text;
			if (cmntGuideOn == 1) {
				/* It goes to the system line, and here there is only a mark. */
				CommentGuideDisp(len, text);
				cmntGuideNum++;
				len = cmntIndexLen;
				str = cmntIndex;
			}
			len = len * sizeof(unsigned short);
			if (size + len > DISPTEXT_SIZE)
				len = DISPTEXT_SIZE - size;
			attr = i == active ? CommentBunCol : CommentCol;
			MakeDsp(&dispText[size], &dispAttr[size], (unsigned char *)str, attr, len);
			size += len;
		}
	}
	return size;
}

/* Adds a comment to those on the system line. */
void CManager::CommentGuideDisp(short len, unsigned short *text)
{
	unsigned short buf[SYSTEXT_LEN + 1];

	if (!cmntGuideLen)
		syscl2();
	if (cmntGuideLen >= SYSTEXT_LEN)
		return;
	if (cmntGuideLen + len > SYSTEXT_LEN) {
		len = SYSTEXT_LEN - cmntGuideLen;
		copynum_w(len, text, buf);
		buf[len] = 0;
		text = buf;
	}
	meseg(ap_sysprof, cmntGuideLen, (unsigned char *)text, CommentCol);
	cmntGuideLen += len;
}

/* Copies `size` bytes, all of the same color. */
void CManager::MakeDsp(unsigned char *text, unsigned char *attr, unsigned char *src, short color, short size)
{
	mstring(attr, size, color);
	copynum(size, src, text);
}

/* The list of the candidates, for a client that does not show it itself: the system line is only cleared. */
void CManager::SyslKohoDisp()
{
	short i; /* unused, but part of the layout; the same below, except col */
	short end;
	short len;
	short attr;
	unsigned short col;
	unsigned short *text;
	int size;

	syscl2();
	col = dispCol; /* redundant as written */
}
