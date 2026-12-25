/*
 * CManager: the functions of the keys: which one a key has in the present state, and which keys a function has; the
 * mouse; the conversions between Shift JIS and UCS-2 for the client; the state when the kind of input changes.
 */

#include "consthin.h"
#include "atfindresource.h"
#include "cmanager.h"
#include "funcno.h"
#include "issonant.h"
#include "kana.h"
#include "mgrdata.h"
#include "syscolor.h"

/* The kana on the keys Y and N. */
#define KANA_KEY_Y KANA_N
#define KANA_KEY_N KANA_MI

/* CManager::mouseLine: nowhere, after a double click */
#define MOUSELINE_NONE (-0x8000)

/* The function `no` (FNO_*) works, or not. */
void CManager::FKval(short no)
{
	unsigned char bit = 1;
	unsigned char *p;

	p = &fkeyOn[no / 8];
	bit <<= no % 8;
	*p |= bit;
}

void CManager::FKinval(short no)
{
	unsigned char bit = 1;
	unsigned char *p;

	p = &fkeyOn[no / 8];
	bit <<= no % 8;
	*p &= ~bit;
}

/* Whether the function is off. */
int CManager::FKVget(short no)
{
	unsigned char bit = 1;
	unsigned char *p;

	p = &fkeyOn[no / 8];
	bit <<= no % 8;
	if (!(bit & *p))
		return 1;
	else
		return 0;
}

/* Whether the key gives a character; 2 = the space. */
int CManager::IsMojiKey(unsigned short code)
{
	if (!(code & (KEYCODE_VKEY | KEYCODE_CONTROL | KEYCODE_ALT))) {
		if ((code & 0xFF) == ' ')
			return 2;
		return 1;
	}
	return 0;
}

/* Whether the key can have a function. */
int CManager::IsAtokFuncKey(unsigned short code)
{
	if (code & (KEYCODE_VKEY | KEYCODE_CONTROL | KEYCODE_ALT))
		return 1;
	if ((code & 0xFF) <= ' ')
		return 1;
	return 0;
}

/* The half-width modes with the accents (tokushu = special). */
int CManager::ChkTokuMode()
{
	if (hanModeOn == 1)
		return 1;
	else
		return 0;
}

void CManager::GaijCnvs(unsigned char *str, unsigned char c)
{}

/* The mouse, from the packet. */
void CManager::SetMcPtoG(_tagATOKCEPACKET *packet)
{
	prevMouseLine = mouseLine;
	prevMousePos = mousePos;
	prevMouseHalf = mouseHalf;
	mouseEvent = packet->mouseEvent;
	mouseEvent &= 0xFF;
	mouseLine = packet->mouseLine;
	mousePos = packet->mousePos;
	mouseHalf = packet->mouseHalf;
	mouseBunsetu = engine->bunsetuStart;
	if (mouseDoubleClick == 1) {
		if (mouseEvent == MCEV_LEFT_DRAG || mouseEvent == (MCEV_RIGHT | MCEV_LEFT_DRAG)
		    || mouseEvent == (MCEV_MIDDLE | MCEV_LEFT_DRAG))
			mouseLine = MOUSELINE_NONE;
		else
			mouseDoubleClick = 0;
	}
	if (mouseEvent == MCEV_LEFT_DOUBLE || mouseEvent == (MCEV_RIGHT | MCEV_LEFT_DOUBLE)
	    || mouseEvent == (MCEV_MIDDLE | MCEV_LEFT_DOUBLE))
		mouseDoubleClick = 1;
}

/* The answer to a question [Y/N]: 1 = yes, 0 = no, -1 = another key. */
int CManager::ChkExtYesNo()
{
	if (fno == FNO_ENTER)
		return 1;
	if (fno == FNO_CANCEL)
		return 0;
	return ChkYesNo(key);
}

/* Only the low byte of the code counts: Y with Ctrl is an answer too. */
int CManager::ChkYesNo(unsigned short code)
{
	switch (ToUpper(code)) {
	case 'Y':
	case KANA_KEY_Y:
		return 1;
		break; /* redundant as written; the same below */
	case 'N':
	case KANA_KEY_N:
		return 0;
		break;
	default:
		return -1;
	}
}

/* Looks for `c` in a string that ends with `end`. */
unsigned char *CManager::StdStrChr(unsigned char *str, unsigned char c, unsigned char end)
{
	while (*str != end) {
		if (*str == c)
			return str;
		str++;
	}
	return 0;
}

unsigned char CManager::ToUpper(unsigned char c)
{
	if (c >= 'a' && c <= 'z')
		c -= 'a' - 'A';
	return c;
}

/* Makes the letters of a string in Shift JIS capitals. */
void CManager::ToUppers(unsigned char *str)
{
	unsigned char c;

	while (*str) {
		c = *str;
		*str++ = korhUpper(c);
		if (upperKanji) {
			if (!*str)
				break;
			str++;
		}
	}
}

/* 0xE0, the first byte of some kanji, is taken for a character of one byte: nothing calls ToUppers(). */
unsigned char CManager::korhUpper(unsigned char c)
{
	if (c >= 0x81 && (c < 0xA0 || c >= 0xE1)) {
		upperKanji = 1;
		return c;
	}
	upperKanji = 0;
	if (c >= 'a' && c <= 'z')
		c -= 'a' - 'A';
	return c;
}

/* Whether the kana `c` can take this mark of voicing. In katakana the U can take it too. */
int CManager::chkdaku(short hira, unsigned char c, unsigned char mark)
{
	if (!hira && mark == KANA_DAKUTEN && c == KANA_U)
		return 1;
	return dakschk(c, mark);
}

int CManager::dakschk(unsigned char c, unsigned char mark)
{
	if (mark == KANA_DAKUTEN && c >= KANA_KA && c <= KANA_TO)
		return 1;
	if (mark != KANA_DAKUTEN && mark != KANA_HANDAKUTEN)
		return 0;
	if (c >= KANA_HA && c <= KANA_HO)
		return 1;
	return 0;
}

int CManager::dakchk(unsigned char c)
{
	if (c == KANA_DAKUTEN || c == KANA_HANDAKUTEN)
		return 1;
	return 0;
}

/*
 * What the key does in the state FNGSTATE_*: FNO_*, FNO_CHAR for a character, or FNO_NONE if it does nothing or the
 * function is off. The code can be a function already (KEYCODE_FNO).
 */
int CManager::GetFkeyNo(unsigned short code, unsigned long state)
{
	short no;

	if ((code & 0xFF00) != KEYCODE_FNO) {
		if (!SrchFkey(code, state, (unsigned short *)&no)) {
			if (IsAtokFuncKey(code))
				return FNO_NONE;
			return FNO_CHAR;
		}
		if (FKVget(no))
			return FNO_NONE;
		return no;
	} else {
		code &= 0xFF;
		if (!IsEnableVfkey(code, state))
			return FNO_NONE;
		return (short)code;
	}
}

/* Looks for the function of the key; returns 0 if there is none. */
int CManager::SrchFkey(unsigned short code, unsigned long state, unsigned short *no)
{
	unsigned short index;

	index = GetFkeyIndex(state);
	return SrchFkeyI(code, state, no, index, 1);
}

/*
 * The same with the number of the table of the state. If `other` is not 0, FNO_COMPLEMENT also works in
 * FNGSTATE_CONVERTED and FNGSTATE_KOHO, with its keys of FNGSTATE_READING, and FNO_REVERSE_UNDO in all three, with its
 * keys of FNGSTATE_INPUT.
 */
int CManager::SrchFkeyI(unsigned short code, unsigned long state, unsigned short *no, unsigned short index, int other)
{
	int found = 0; /* redundant as written */

again:
	found = SrchFkeyFromIndex(code, state, no, index);
	if (!found)
		found = SrchVFkeyFromVTbl(code, state, no);
	if (!found) {
		if (state == FNGSTATE_CODE && index != FKEYINDEX_KIGOU) {
			index = FKEYINDEX_KIGOU;
			goto again;
		}
		if (other) {
			if (state & (FNGSTATE_CONVERTED | FNGSTATE_KOHO)) {
				unsigned short *keys;
				int i;

				if (GetPAAJsFromFkeynoI(FNO_COMPLEMENT, FNGSTATE_READING, &keys)) {
					for (i = 0; i < FKEYASSIGN_KEY_MAX; i++) {
						if (code == keys[i]) {
							*no = FNO_COMPLEMENT;
							found = 1;
							goto end;
						}
					}
				}
			}
			if (state & (FNGSTATE_READING | FNGSTATE_CONVERTED | FNGSTATE_KOHO)) {
				unsigned short *keys;
				int i;

				if (GetPAAJsFromFkeynoI(FNO_REVERSE_UNDO, FNGSTATE_INPUT, &keys)) {
					for (i = 0; i < FKEYASSIGN_KEY_MAX; i++) {
						if (code == keys[i]) {
							*no = FNO_REVERSE_UNDO;
							found = 1;
							goto end;
						}
					}
				}
			}
		}
	}
end:
	return found;
}

/* Whether the function works in this state. */
int CManager::IsEnableVfkey(short no, unsigned long state)
{
	short fno;

	if (no >= 0xFF)
		return 0;
	fno = no & 0xFF;
	if (FKVget(fno))
		return 0;
	if (mapMem->fkeyState[fno] & state)
		return 1;
	if (fno == FNO_COMPLEMENT) {
		if (state & (FNGSTATE_CONVERTED | FNGSTATE_KOHO))
			return 1;
	} else if (fno == FNO_REVERSE_UNDO) {
		if (state & (FNGSTATE_READING | FNGSTATE_CONVERTED | FNGSTATE_KOHO))
			return 1;
	}
	return 0;
}

/* In the table `index` of the keys. The table of FNGSTATE_OFF is that of FNGSTATE_INPUT, with only one function. */
int CManager::SrchFkeyFromIndex(unsigned short code, unsigned long state, unsigned short *no, unsigned short index)
{
	unsigned short i;
	int j;
	int found = 0;
	unsigned short start = mapMem->fkeyIndex[index].start;
	unsigned short end = mapMem->fkeyIndex[index].end;
	FKEYASSIGN *assign = GetPFkeyAssignData();

	for (i = start; i < end; i++) {
		for (j = 0; j < FKEYASSIGN_KEY_MAX; j++) {
			if (code == assign[i].key[j]) {
				*no = assign[i].fno;
				if (mapMem->fkeyState[*no] & state) {
					if (state == FNGSTATE_OFF) {
						if (*no == FNO_KANJI)
							found = 1;
					} else {
						found = 1;
					}
				}
				goto end;
			}
		}
	}
end:
	return found;
}

/* Among the keys that are the same in all the states. */
int CManager::SrchVFkeyFromVTbl(unsigned short code, unsigned long state, unsigned short *no)
{
	unsigned short i;
	int j;
	int found = 0;

	for (i = 0; i < VFKEYASSIGN_KOSU; i++) {
		for (j = 0; j < FKEYASSIGN_KEY_MAX; j++) {
			if (code == mapMem->vfkeyAssign[i].key[j]) {
				*no = mapMem->vfkeyAssign[i].fno;
				if (mapMem->fkeyState[*no] & state)
					found = 1;
				goto end;
			}
		}
	}
end:
	return found;
}

/* The function of a key (AAJ), 0xFFFF if it has none. */
unsigned short CManager::GetFkeynoFromAAJ(unsigned short code, unsigned long state)
{
	unsigned short index;
	unsigned short no;

	index = GetFkeyIndex(state);
	if (!SrchFkeyI(code, state, &no, index, 0))
		no = 0xFFFF;
	return no;
}

/* The keys (AAJ_MAX codes) of a function; returns 0 if it has none, or if it does not work in the state. */
int CManager::GetPAAJsFromFkeyno(unsigned short no, unsigned short **keys)
{
	unsigned long state;

	state = GetFngStateBit();
	return GetPAAJsFromFkeynoI(no, state, keys);
}

int CManager::GetPAAJsFromFkeynoI(unsigned short no, unsigned long state, unsigned short **keys)
{
	unsigned short index;

	index = GetFkeyIndex(state);
	return GetPAAJsFromFkeynoI(no, state, index, keys);
}

int CManager::GetPAAJsFromFkeynoI(unsigned short no, unsigned long state, unsigned short index, unsigned short **keys)
{
	int found = 0;

	if (mapMem->fkeyState[no] & state) {
		if (state != FNGSTATE_OFF || no == FNO_KANJI) {
			found = GetPAAJsFromFkeynoFkeyIndex(no, index, keys);
			if (state == FNGSTATE_CODE && !found)
				found = GetPAAJsFromFkeynoFkeyIndex(no, FKEYINDEX_KIGOU, keys);
			if (!found && no >= FNO_CANCEL)
				found = GetPAAJsFromVFkeyno(no, keys);
		}
	}
	return found;
}

int CManager::GetPAAJsFromFkeynoFkeyIndex(unsigned short no, unsigned short index, unsigned short **keys)
{
	unsigned short i;
	int found = 0;
	unsigned short start = mapMem->fkeyIndex[index].start;
	unsigned short end = mapMem->fkeyIndex[index].end;
	FKEYASSIGN *assign = GetPFkeyAssignData();

	for (i = start; i < end; i++) {
		if (no == assign[i].fno) {
			*keys = assign[i].key;
			found = 1;
			break;
		}
	}
	return found;
}

int CManager::GetPAAJsFromVFkeyno(unsigned short no, unsigned short **keys)
{
	unsigned short i;
	int found = 0;

	for (i = 0; i < VFKEYASSIGN_KOSU; i++) {
		if (no == mapMem->vfkeyAssign[i].fno) {
			*keys = mapMem->vfkeyAssign[i].key;
			found = 1;
			break;
		}
	}
	return found;
}

/*
 * Whether the function works now. In the list of FNO_REVERSE_UNDO the jump to another group of candidates does not, if
 * the list is not sorted.
 */
int CManager::IsEnableStateFkeyno(unsigned short no)
{
	int enable = 0;
	unsigned long state = GetFngStateBit();

	if (mapMem->fkeyState[no] & state && !FKVget(no)) {
		switch (no) {
		case FNO_KOHO_NEXT_HINSI:
		case FNO_KOHO_PREV_HINSI:
			if (decHisOn && resultKind == RESULT_REVERSE_UNDO && !kohoSort)
				break;
		default:
			enable = 1;
		}
	}
	return enable;
}

/* The table of the keys, for the direction of the text. */
FKEYASSIGN *CManager::GetPFkeyAssignData()
{
	if (verticalOn && verticalKeysOn)
		return mapMem->fkeyAssignVertical;
	else
		return mapMem->fkeyAssign;
}

/* The number of the state, for the client. */
unsigned short CManager::GetAtModeStateNo()
{
	unsigned short no;

	switch (status) {
	case STATUS_CONVERSION:
		if (guide == GUIDE_KOHO_ALL)
			no = ATMODESTATE_KOHO_ALL;
		else
			no = KanAtModeStateNo[inputState];
		break;
	default:
		no = MainAtModeStateNo[status];
	}
	return no;
}

/* FNGSTATE_* of the state. */
unsigned long CManager::GetFngStateBit()
{
	unsigned long state;

	switch (status) {
	case STATUS_CONVERSION:
		if (guide == GUIDE_KOHO_ALL)
			state = FNGSTATE_KOHO_ALL;
		else
			state = KanFngStateBit[inputState];
		break;
	default:
		state = MainFngStateBit[status];
	}
	return state;
}

/* The number of the table of the keys of a state, or FKEYINDEX_NONE. */
unsigned short CManager::GetFkeyIndex(unsigned long state)
{
	int i = 0;
	unsigned long tblState;
	unsigned short index = FKEYINDEX_NONE;

	for (;;) {
		if ((tblState = FngStateBitToFkeyIndexTbl[i].state) == state) {
			index = FngStateBitToFkeyIndexTbl[i].index;
			break;
		}
		i++;
		if (tblState == FKEYINDEX_STATE_END)
			break;
	}
	return index;
}

/* The key was used, and there is no decided text. */
void CManager::NonFixWritePackR(_tagATOKCEPACKET *packet)
{
	NonFixWritePack(packet);
}

void CManager::NonFixWritePack(_tagATOKCEPACKET *packet)
{
	packet->outKey = packet->key;
	packet->result = PACK_NONE;
	packet->decideLen = 0;
	packet->decideYomiLen = 0;
	packet->decideNum = 0;
	packet->decideText = engine->decideHyoki;
	packet->decideYomi = engine->decideYomi;
}

/* The key goes back to the client, with its character. */
void CManager::ThrowWritePackR(_tagATOKCEPACKET *packet)
{
	ThrowWritePack(packet);
}

void CManager::ThrowWritePack(_tagATOKCEPACKET *packet)
{
	packet->result = PACK_THROW;
	packet->outKey = packet->key;
	packet->decideLen = 1;
	packet->decideText = engine->decideHyoki;
	if (packet->key & 0x80)
		engine->decideHyoki[0] = AsciiToUCS(packet->key);
	else
		engine->decideHyoki[0] = (unsigned char)packet->key;
	engine->decideHyoki[1] = 0;
	packet->decideNum = 0;
	packet->decideYomiLen = 0;
	packet->decideYomi = engine->decideYomi;
}

/* From Shift JIS to UCS-2, for a client that has no UCS-2. Returns the length. */
int CManager::MultiByteStrToWideCharStr(unsigned char *src, int len, unsigned short *dst, int size)
{
	return SJIStoUCS2(src, len, dst, size);
}

/* The attributes of str: one for each byte there, one for each character here. */
int CManager::MultiByteAttrToWideCharAttr(unsigned char *str, unsigned char *attr, int len, unsigned short *dst,
    int size)
{
	int i;
	int j;

	for (i = j = 0; i < len && j < size; i++, j++) {
		dst[j] = attr[i];
		if (MbyteKorH(str[i]))
			i++;
	}
	return j;
}

/* Where the phrases of str begin, `size` is in bytes; returns the number of the phrases. */
int CManager::MultiByteClsToWideCharCls(unsigned char *str, unsigned long *cls, int size, unsigned long *dst, int max)
{
	int i;
	int j;
	int num;
	int len;
	int start;
	int end;

	if (!size || !max)
		return 0;
	num = size / sizeof(unsigned long);
	dst[0] = 0;
	for (i = 1; i < num && i <= max; i++) {
		start = cls[i - 1];
		end = cls[i];
		len = 0;
		for (j = start; j < end; j++) {
			if (MbyteKorH(str[j]))
				j++;
			len++;
		}
		dst[i] = dst[i - 1] + len;
	}
	return num - 1;
}

/* The characters before the byte pos. */
int CManager::MultiBytePosToWideCharPos(unsigned char *str, int pos)
{
	int i;
	int j;

	for (i = j = 0; i < pos; i++, j++) {
		if (MbyteKorH(str[i]))
			i++;
	}
	return j;
}

/* And from UCS-2 to Shift JIS. */
int CManager::WideCharStrToMultiByteStr(unsigned short *src, int len, unsigned char *dst, int size)
{
	return UCS2toSJIS(src, len, dst, size);
}

/* The width of every character is taken from the first one, which is wrong, but nothing calls this. */
int CManager::WideCharAttrToMultiByteAttr(unsigned short *str, unsigned short *attr, int len, unsigned char *dst,
    int size)
{
	int i;
	int j;

	for (i = j = 0; i < len && j < size; i++, j++) {
		dst[j] = attr[i];
		if (WcharKorH(*str)) {
			j++;
			dst[j] = attr[i];
		}
	}
	return j;
}

/* num phrases; the result is in bytes, with the end of the last one. */
int CManager::WideCharClsToMultiByteCls(unsigned short *str, unsigned long *cls, int num, unsigned long *dst, int size)
{
	int i;
	int j;
	int used;
	int len;
	int start;
	int end;

	if (!num || !size)
		return 0;
	dst[0] = 0;
	used = sizeof(unsigned long);
	for (i = 1; i <= num && used < size; i++) {
		start = cls[i - 1];
		end = cls[i];
		len = 0;
		for (j = start; j < end; j++) {
			if (WcharKorH(str[j]))
				len++;
			len++;
		}
		dst[i] = dst[i - 1] + len;
		used += sizeof(unsigned long);
	}
	return used;
}

/* The reading is not converted. */
int CManager::WideCharReadToSingleByteRead(unsigned short *src, int len, unsigned char *dst, int size)
{
	return 0;
}

int CManager::WideCharReadAttrToSingleByteReadAttr(unsigned short *str, unsigned short *attr, int len,
    unsigned char *dst, int size)
{
	return 0;
}

int CManager::WideCharReadClsToSingleByteReadCls(unsigned short *str, unsigned long *cls, int num, unsigned long *dst,
    int size)
{
	return 0;
}

/* From full width to half-width. */
int CManager::MbyteKstrToHstr(unsigned char *src, int len, unsigned char *dst, int size)
{
	int i;
	int j;
	unsigned char c;
	unsigned char c2;
	unsigned short code;

	for (i = 0, j = 0; i < len && j < size; i++, j++) {
		c = src[i];
		if (MbyteKorH(c) && (c < 0xE0 || c > 0xE4)) {
			i++;
			if (i >= len)
				break;
			c2 = src[i];
			code = mconve(c * 256 + c2);
			code = engine->sconve(code);
			/* NOTE: bug: the character has no half-width form, but j counts it: that byte is not written */
			if (code == 0xFFFF)
				continue;
			c2 = code >> 8;
			c = code;
			dst[j] = c;
			if (c2 == KANA_DAKUTEN || c2 == KANA_HANDAKUTEN) {
				j++;
				if (j >= size)
					break;
				dst[j] = c2;
			}
		} else {
			dst[j] = c;
		}
	}
	return j;
}

/* How many characters are the same, from the first on. */
int CManager::WcharStrCmp(unsigned short *a, unsigned short *b, int len)
{
	int i;

	for (i = 0; i < len; i++) {
		if (a[i] != b[i])
			break;
	}
	return i;
}

/* The same with their colors; that of the cursor is not a difference. */
int CManager::WcharStrAttrCmp(unsigned short *a, unsigned short *aAttr, unsigned short *b, unsigned short *bAttr,
    int len)
{
	unsigned short aCol;
	unsigned short bCol;
	int i;

	for (i = 0; i < len; i++) {
		if (a[i] != b[i])
			break;
		aCol = aAttr[i] & 0xFF;
		bCol = bAttr[i] & 0xFF;
		if (aCol == InputHenCurCol)
			aCol = InputHenCol;
		if (bCol == InputHenCurCol)
			bCol = InputHenCol;
		if (aCol == KoteiCurCol)
			aCol = KoteiCol;
		if (bCol == KoteiCurCol)
			bCol = KoteiCol;
		if (aCol != bCol)
			break;
	}
	return i;
}

/* The state begins again, from the kind of input (rotMode). The symbols go back to where they were called from. */
void CManager::statusInit()
{
	short from;

	if (rotMode == ROTMODE_KIGOU) {
		from = kigouReturn;
		kigouReturn = KIGOURETURN_NONE;
		if (from == KIGOURETURN_KANJI)
			rotMode = ROTMODE_KANJI;
		else if (from == KIGOURETURN_CODE)
			rotMode = ROTMODE_CODE;
	}
	if (rotMode == ROTMODE_CODE)
		codeLen = 0;
	status = rotTOstatus(rotMode);
	errMesShown = 1;
	DicFileCloseLite();
	errMesShown = 0;
	transInit();
	if (redispOn == 1) {
		redispOn = 0;
		modmsg();
		initDisp();
	} else {
		reDispSysline();
	}
}

void CManager::reDispSysline()
{
	sysclr();
	redispOn = 0;
	modmsg();
	initDisp();
}

/* Nothing is typed. */
void CManager::transInit()
{
	VlInit();
	inputState = INPUT_NONE;
	if (!(tkState & TKSTATE_THROUGH))
		tkState = 0;
}

/* The first state (STATUS_*) of a kind of input (ROTMODE_*). */
short CManager::rotTOstatus(short mode)
{
	mode &= 0xFF;
	if (!mode || mode >= 5)
		mode = ROTMODE_KANJI;
	mode--;
	mode = rTOsTable[mode];
	return mode;
}

void CManager::initDisp()
{
	short state;

	switch (rotMode) {
	case 0:
	case ROTMODE_HANKAKU:
		break;
	case ROTMODE_KANJI:
		SysDisp();
		break;
	case ROTMODE_KIGOU:
		kigouinit();
		break;
	case ROTMODE_CODE:
		codeInDisp();
		break;
	}
	if (prevRotMode != rotMode) {
		state = GetExpectInputModeKanaState();
		if (state == KANASTATE_YES)
			AutoKanaLock(KANALOCK_ON);
		else if (state == KANASTATE_NO)
			AutoKanaLock(KANALOCK_OFF);
	}
}
