/*
 * CManager: the mouse on the text that is typed and converted. The functions of the mouse (mc = mouse cursor) have
 * numbers from FNO_MOUSE_FIRST on; McEvCusTable and McEvPosTable say which event calls each one, and where.
 */

#include "consthin.h"
#include "cmanager.h"
#include "funcno.h"
#include "mgrdata.h"

/* For the numbers of the characters in dispText, that is in UCS-2. */
#define UCS_SIZE sizeof(unsigned short)

void CManager::KanMouseMain()
{
	if (status == STATUS_CONVERSION)
		Msts2proc();
}

void CManager::Msts2proc()
{
	short no;

	if (mouseLine)
		return;
	if (mousePos != -1)
		mousePos--;
	if (!ChkMcPosEv(FNO_MOUSE_MENU) && !ChkCompStrRange(mousePos)) {
		KanMcTransFunc(FNO_MOUSE_MENU);
		return;
	}
	switch (inputState) {
	case INPUT_READING:
		if (!ChkCompStrRange(mousePos)) {
			if (mousePos != -1 && mouseHalf == 1)
				mousePos++;
			if (!ChkActBun(mousePos) && !ChkMcPosEv(FNO_MOUSE_CURSOR))
				KanMcTransFunc(FNO_MOUSE_CURSOR);
			else
				Msts2PreEditCmn();
		}
		break;
	case INPUT_CONVERTED:
	case INPUT_KOHO:
	case INPUT_ATOHEN_KANA:
	case INPUT_ATOHEN_ALPHA:
	case INPUT_ATOHEN_HAN:
	case INPUT_JIKOHO:
		if (!ChkCompStrRange(mousePos)) {
			if (!ChkActBun(mousePos) && !ChkMcPosEv(FNO_MOUSE_KUGIRI)) {
				if (mousePos != prevMousePos)
					KanMcTransFunc(FNO_MOUSE_KUGIRI);
			} else {
				no = GetWordNum(mousePos);
				if (no != engine->bunsetuStart) {
					if (!ChkMcPosEv(FNO_MOUSE_BUNSETU)) {
						mouseBunsetu = no;
						KanMcTransFunc(FNO_MOUSE_BUNSETU);
					} else {
						Msts2PreEditCmn();
					}
				} else {
					Msts2PreEditCmn();
				}
			}
		}
		break;
	case INPUT_KUGIRI:
		if (!ChkActBun(mousePos)) {
			if (!ChkMcPosEv(FNO_MOUSE_KUGIRI))
				KanMcTransFunc(FNO_MOUSE_KUGIRI);
			else if (!ChkMcPosEv(FNO_MOUSE_KUGIRI_CONVERT))
				KanMcTransFunc(FNO_MOUSE_KUGIRI_CONVERT);
			else
				Msts2PreEditCmn();
		}
		break;
	}
}

/* The functions that are the same in all the states of the text. */
void CManager::Msts2PreEditCmn()
{
	if (!ChkMcPosEv(FNO_MOUSE_CONVERT))
		KanMcTransFunc(FNO_MOUSE_CONVERT);
	else if (!ChkMcPosEv(FNO_MOUSE_DECIDE_PART))
		KanMcTransFunc(FNO_MOUSE_DECIDE_PART);
	else if (!ChkMcPosEv(FNO_MOUSE_CANCEL_BUNSETU))
		KanMcTransFunc(FNO_MOUSE_CANCEL_BUNSETU);
	else if (!ChkMcPosEv(FNO_MOUSE_ESCAPE))
		KanMcTransFunc(FNO_MOUSE_ESCAPE);
}

/* The number of the phrase that has the character pos of the text shown. */
short CManager::GetWordNum(short pos)
{
	short num = engine->bunsetuStart + engine->bunsetuNum;
	short end;
	short cmntLen = 0;
	short i;

	for (i = 1; i < num; i++) {
		cmntLen += GetWordInfoCmntLen(i - 1, i);
		end = (engine->hyokiPos[i] + engine->hyokiStart) / UCS_SIZE + cmntLen;
		if (pos < end)
			break;
	}
	i--;
	return i;
}

/* Returns 0 if the character pos is in the current phrase or after it, 1 if it is before. */
int CManager::ChkActBun(short pos)
{
	short start = GetWordInfoCmntLen(0, engine->bunsetuStart);

	start += engine->hyokiStart / UCS_SIZE;
	if (pos < start)
		return 1;
	return 0;
}

/* Returns 0 if the character pos is in the text shown or before it (-1), 1 if it is after the text. */
int CManager::ChkCompStrRange(short pos)
{
	if (pos < (short)(dispSize / UCS_SIZE))
		return 0;
	return 1;
}

void CManager::KanMcTransFunc(unsigned short no)
{
	if (no == FNO_MOUSE_MENU)
		fno = FNO_MENU_COMPOSITION;
	else if (no == FNO_MOUSE_CONVERT)
		fno = FNO_CONVERT;
	else if (no == FNO_MOUSE_KUGIRI_CONVERT)
		fno = FNO_CONVERT;
	else if (no == FNO_MOUSE_DECIDE_PART)
		fno = FNO_DECIDE_PART;
	else if (no == FNO_MOUSE_CANCEL_BUNSETU)
		fno = FNO_CANCEL_BUNSETU;
	else if (no == FNO_MOUSE_ESCAPE)
		fno = FNO_ESCAPE;
	else
		fno = no;
	KanTransM();
}

/* Returns 0 if the event and its place are those of this function, and the function is on. */
int CManager::ChkMcPosEv(unsigned short no)
{
	unsigned short i = (no - FNO_MOUSE_FIRST) * 2;

	if (mouseEvent != McEvCusTable[i] && mouseEvent != McEvCusTable[i + 1])
		return 1;
	if (!FMVget(no))
		return 1;
	if (mousePos >= McEvPosTable[i] && mousePos <= McEvPosTable[i + 1])
		return 0;
	return 1;
}

/* Turns a function of the mouse on. */
void CManager::FMval(unsigned short no)
{
	unsigned char bit;

	no -= FNO_MOUSE_FIRST;
	if (no >= MCEV_KOSU)
		return;
	bit = 1 << no % 8;
	MouseMask[no / 8] |= bit;
}

/* Turns a function of the mouse off. */
void CManager::FMinval(unsigned short no)
{
	unsigned char bit;

	no -= FNO_MOUSE_FIRST;
	if (no >= MCEV_KOSU)
		return;
	bit = 1 << no % 8;
	MouseMask[no / 8] &= ~bit;
}

int CManager::FMVget(unsigned short no)
{
	unsigned char bit;

	no -= FNO_MOUSE_FIRST;
	if (no >= MCEV_KOSU)
		return 0;
	bit = 1 << no % 8;
	if (bit & MouseMask[no / 8])
		return 1;
	else
		return 0;
}

/* Brings the cursor to the mouse, one character at a time. It stops where it cannot move. */
void CManager::SetCurPos()
{
	unsigned short pos = clientCursor / UCS_SIZE;
	unsigned short prev = 0xFFFF;

	if (mousePos > pos) {
		do {
			CurRight();
			pos = clientCursor / UCS_SIZE;
			if (pos == prev)
				break;
			prev = pos;
		} while (mousePos > pos);
	} else if (mousePos < pos) {
		do {
			CurLeft();
			pos = clientCursor / UCS_SIZE;
			if (pos == prev)
				break;
			prev = pos;
		} while (mousePos < pos);
	}
}

void CManager::SetBunMove()
{
	if (mouseBunsetu != (unsigned short)engine->bunsetuStart)
		MoveBunProc(mouseBunsetu);
}

void CManager::KugiriProc()
{
	if (inputState == INPUT_KUGIRI)
		Jy8KugiriProc();
	else
		Jy27KugiriProc();
}

/* INPUT_KUGIRI: makes the phrase longer or shorter, up to the mouse. */
void CManager::Jy8KugiriProc()
{
	unsigned short last = (engine->hyokiStart + kugiriLastPos) / UCS_SIZE;
	unsigned short cmntLen = GetWordInfoCmntLen(0, engine->bunsetuStart);

	last += cmntLen;
	if (mousePos > last) {
		do {
			if (cursor == kugiriYomiEnd) {
				ToKugiriSub(1);
				if (cursor == kugiriYomiEnd) {
					KugiDispProc();
					break;
				}
			}
			cursor = OnLong(cursor);
			KugiDispProc();
			if (cursor >= engine->yomiLen)
				break;
			last = (engine->hyokiStart + kugiriLastPos) / UCS_SIZE + cmntLen;
		} while (mousePos > last);
	} else if (mousePos < last) {
		do {
			cursor = OnShort(cursor);
			if (!cursor) {
				cursor = OnLong(cursor);
				KugiDispProc();
				break;
			}
			KugiDispProc();
			last = (engine->hyokiStart + kugiriLastPos) / UCS_SIZE + cmntLen;
		} while (mousePos < last);
	}
}

/* INPUT_CONVERTED to INPUT_JIKOHO: begins to change where the phrase ends. */
void CManager::Jy27KugiriProc()
{
	KugiPreProc();
	inputState = INPUT_KUGIRI;
	KugiDispProc();
}
