/*
 * CManager: the beginning and the end of the input of kanji (Kanm = kanji mode), and of the half-width one, that uses
 * the same functions.
 */

#include "consthin.h"
#include "cmanager.h"

void CManager::KanmOn()
{
	SetInpMax();
}

void CManager::KanmOff()
{
	guide = GUIDE_NONE;
	DicFileClose();
	transInit();
	SetPreKakuFlg(PREKAKU_NONE);
	SetbDocFeedAddMode(0);
	rundoclr();
}

void CManager::KanmStart(short mode)
{
	rotMode = (unsigned char)mode; /* redundant as written */
	statusInit();
}

void CManager::KanmEnd(short mode)
{
	sysclr();
	if (guide != GUIDE_NONE && (guide & GUIDE_KOHO)) /* GUIDE_NONE has that bit too */
		guide = GUIDE_NONE;
}

/* Returns 1 if the mode cannot be left: something is typed. */
int CManager::KanmStatSence(short mode)
{
	if (status != STATUS_INPUT && status != STATUS_HANKAKU)
		return 1;
	else
		return 0;
}
