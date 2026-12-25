/*
 * CManager: the input of a character by its code (in JIS, in Shift JIS, or its row and cell): the last digit gives the
 * character, and FNO_DECIDE decides it.
 */

#include "consthin.h"
#include "atfindresource.h"
#include "cmanager.h"
#include "funcno.h"
#include "mgrdata.h"
#include "mstrlen.h"
#include "syscolor.h"

/* The columns of the digits and of the character, from the end of the name of the kind of code */
#define CODE_DIGIT_COL 4
#define CODE_CHAR_COL 12

/* The first digit. */
void CManager::_codeInProc()
{
	codeLen = 0;
	codeLenMax = 4;
	if (codeMode == CODEMODE_KUTEN)
		codeLenMax = 5;
	if (fno == FNO_CHAR) { /* redundant as written */
		CodeFlgSet();
		codeInProc();
	}
}

void CManager::codeInProc()
{
	unsigned short code;

	if (fno == FNO_CHAR) {
		if (!codeInStock()) {
			codeInDisp();
			/* The first digit of a kuten can be left out */
			if (codeLen == codeLenMax || (codeMode == CODEMODE_KUTEN && codeLen == 4)) {
				if (!codeInTrans())
					codeInTransDisp();
			}
		}
	} else if (fno == FNO_DECIDE) {
		if (codeLen == codeLenMax || (codeMode == CODEMODE_KUTEN && codeLen == 4)) {
			if (!codeInTrans())
				DBCrtn(engine->decideHyoki[0]);
			toKanji = TOKANJI;
			codeLen = 0;
			return;
		}
	} else if (fno == FNO_ESCAPE) {
		codeLen = 0;
		codeInDisp();
	} else if (fno == FNO_BACKSPACE) {
		if (codeLen) {
			inputBuf[--codeLen] = 0;
			codeInDisp();
			if (codeMode == CODEMODE_KUTEN && codeLen == 4) {
				if (!codeInTrans())
					codeInTransDisp();
			}
		}
	} else if (fno == FNO_CONVERT) {
		/* The symbols from this code on */
		if (codeLen) {
			if (codeLen < 4) {
				mstring(&inputBuf[codeLen], 4 - codeLen, '0');
				codeLen = 4;
			}
			code = YukoCode(codeMode, CodeTextToBin());
			kigouReturn = KIGOURETURN_CODE;
			To_KigouInit(code);
			codeLen = 0;
			return;
		}
	}
	status = STATUS_CODE;
	if (codeLen)
		status++; /* STATUS_CODE_TYPED */
}

/* Returns 0 if the digits are the code of a character, which goes to decideHyoki. */
int CManager::codeInTrans()
{
	static unsigned short code;
	unsigned char sjis[2];

	if (!codeInCheck(CodeTextToBin(), &code)) {
		sjis[0] = code >> 8;
		sjis[1] = code;
		if (!(engine->decideHyoki[0] = SolarisCodeBug(sjis)))
			MultiByteStrToWideCharStr(sjis, 2, engine->decideHyoki, 1);
		engine->decideHyoki[1] = 0;
		if (!engine->decideHyoki[0])
			engine->decideHyoki[0] = UCS_NO_CHAR;
		return 0;
	} else {
		if (codeMode != CODEMODE_KUTEN)
			Bell();
		else if (codeLen != 4)
			Bell();
		return 1;
	}
}

unsigned short CManager::CodeTextToBin()
{
	short i = 0;
	short digit;
	short code = 0;

	if (codeMode == CODEMODE_KUTEN) {
		do {
			/* NOTE: bug: from 65536 on the five digits do not fit: 70000 gives the character of 4464 */
			code = code * 10 + (short)(inputBuf[i] - '0');
		} while (++i < codeLen);
	} else {
		do {
			if ((digit = inputBuf[i] - '0') >= 10)
				digit -= 'A' - '0' - 10;
			code = (code << 4) + digit;
		} while (++i < 4);
	}
	return code;
}

/* Returns 0 if there can be a character with this code. */
unsigned short CManager::codeInCheck(unsigned short code, unsigned short *sjis)
{
	static unsigned short fixed;
	unsigned short error;

	if (codeMode >= CODEMODE_KUTEN) {
		if (checkKuten(code))
			return 1;
		*sjis = kutensft(code);
	} else if (codeMode == CODEMODE_SJIS) {
		*sjis = code;
	} else {
		if (checkJis(code))
			return 0xFFFF;
		*sjis = jissft(code);
	}
	error = checkSft(*sjis, &fixed);
	*sjis = fixed;
	return error;
}

/* Returns 0 if the key is a digit of the code, and there is room for it. */
int CManager::codeInStock()
{
	unsigned char c;

	if (codeLen < codeLenMax) {
		c = ToUpper(key);
		if (c >= '0') {
			if (c <= '9') {
				inputBuf[codeLen++] = c;
				return 0;
			} else if (codeMode == CODEMODE_KUTEN) {
				return 1;
			}
		}
		if (c >= 'A' && c <= 'F') {
			inputBuf[codeLen++] = c;
			return 0;
		}
	}
	return 1;
}

/* Shows the digits, with the cursor after them. */
void CManager::codeInDisp()
{
	short i;
	short col;
	unsigned short text[8];

	syscl2();
	CodeModeDsp();
	col = codeModeCol + CodeModeDispStrSize[codeMode] + CODE_DIGIT_COL;
	for (i = 0; i < codeLen && i < codeLenMax /* redundant as written */; i++)
		text[i] = inputBuf[i];
	text[i] = 0;
	meseg(ap_syscode, col, (unsigned char *)text, InputCol);
	meseg(ap_syscode, col + i, (unsigned char *)udcsr, InputCol);
	sysLine.itemNum = 0;
	sysLine.itemCur = 0;
	if (codeLen) {
		sysLine.noteKind = SYSNOTE_TYPED_CODE;
		sysLine.unk_2C = 1;
		mstrcpy_w(sysLine.note, text);
	} else {
		sysLine.noteKind = SYSNOTE_NONE;
		sysLine.unk_2C = 0;
	}
}

void CManager::codeInTransDisp()
{
	short col;

	col = codeModeCol + CodeModeDispStrSize[codeMode] + CODE_CHAR_COL;
	meseg(ap_syscode, dispCol + col, (unsigned char *)engine->decideHyoki, CodHenCol);
	sysLine.itemNum = 1;
	sysLine.itemCur = 0;
	sysLine.itemPos[1] = 1;
	mstrcpy_w(sysLine.items, engine->decideHyoki);
}
