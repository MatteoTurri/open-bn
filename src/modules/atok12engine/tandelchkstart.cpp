/*
 * CManager: the user deletes from the dictionaries the word that is shown (tanDel). The word with a question takes the
 * place of the text being typed, and in STATUS_DELETE_WORD the next key is the answer.
 */

#include "consthin.h"
#include "constnum.h"
#include "constflag.h"
#include "cmanager.h"
#include "mstrlen.h"
#include "tango.h"

/* FNO_DELETE_WORD: keeps the present word, or the present candidate, and asks. */
void CManager::TanDelChkStart()
{
	unsigned long hyokiNo;
	short hyokiSize;
	short yomiLen;
	short fuzoLen;
	unsigned char *hinsi;

	if (inputState == INPUT_CONVERTED || inputState == INPUT_JIKOHO) {
		if (kohoCur == 0) {
			hyokiNo = engine->bunsetu[engine->bunsetuStart].hyokiNo;
			hyokiSize = engine->bunsetu[engine->bunsetuStart].hyokiSize;
			fuzoLen = engine->bunsetu[engine->bunsetuStart].fuzoLen;
			hinsi = (engine->bunsetu + engine->bunsetuStart)->hinsi;
		} else {
			hyokiNo = engine->jikoho[kohoCur].hyokiNo;
			hyokiSize = engine->jikoho[kohoCur].hyokiSize;
			fuzoLen = engine->jikoho[kohoCur].fuzoLen;
			/* The parts of speech are those of the phrase here too. */
			hinsi = (engine->bunsetu + engine->bunsetuStart)->hinsi;
		}
		/* NOTE: bug: no test of the length, nor below: a long text of FNO_REVERSE_UNDO goes on up to signOn */
		copynum(hyokiSize, engine->hyokiBuf + engine->hyokiStart, deleteHyoki);
		deleteHyoki[hyokiSize] = '\0';
		deleteHyoki[hyokiSize + 1] = '\0';
		yomiLen = engine->yomiPos[engine->bunsetuStart + 1] - engine->yomiPos[engine->bunsetuStart] - fuzoLen;
		copynum(yomiLen, engine->yomiBuf + engine->yomiStart, deleteYomi);
		deleteYomi[yomiLen] = '\0';

		/* Some of the flags do not count; with any other one the word cannot be deleted. */
		hyokiNo &= ~HYOKINO_CMNT;
		if (hinsi[NUM_06] & FLG_34) {
			if (hinsi[NUM_06] & ANLHIN_WRONG_KANA)
				hyokiNo &= ~HYOKINO_NO_TANGO;
			else
				hyokiNo &= HYOKINO_MITOUROKU; /* no other flag counts */
		}
		if (!(hyokiNo & ~HYOKINO_MASK)) {
			deletePrevGuide = guide;
			guide = GUIDE_DELETE_WORD;
			status = STATUS_DELETE_WORD;
			SaveDicPtrCnt();
			SysDisp();
		} else {
			Bell();
		}
	} else {
		Bell();
	}
}

/* The answer: another key than those of Yes and No does nothing. */
void CManager::TanDelProc()
{
	short yes;

	yes = ChkExtYesNo();
	if (yes == 1)
		TanDelGo();
	else if (yes == 0)
		TanDelEsc(0);
}

void CManager::TanDelGo()
{
	_tagATOKCEPACKET packet;

	packet.ax = 0;
	packet.ptr1 = deleteYomi;
	packet.ptr2 = deleteHyoki;
	packet.dx = PACKET_HINSI_ALL;
	TanDelete(&packet);
	if (packet.ax) {
		emeseg(SEPERR_CANNOT_DELETE);
		TanDelEsc(1);
	} else {
		if (engine->activeDicNo != engine->systemDicNo)
			engine->activeDicNo = setActiveDicNo(engine->systemDicNo);
		undoDecided = 0;
		undoState = UNDO_NONE;
		status = STATUS_CONVERSION;
		BstSift(0);
		ToJyflg1_2(0);
		modmsg();
	}
}

/* The word stays. failed: it could not be deleted; not used. */
void CManager::TanDelEsc(short failed)
{
	if (extMl2 & EXTML2_KOHO_RETURN && deletePrevGuide != GUIDE_NONE && inputState == INPUT_JIKOHO) {
		guide = deletePrevGuide;
		if (guide == GUIDE_KOHO_AGAIN)
			guide = GUIDE_KOHO;
	}
	status = STATUS_CONVERSION;
	SysDisp();
	modmsg();
}
