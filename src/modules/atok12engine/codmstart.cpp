/*
 * CManager: the beginning and the end of the input by code (Codm = code mode) and of the choice of a symbol.
 */

#include "consthin.h"
#include "cmanager.h"

void CManager::CodmStart(short mode)
{
	rotMode = (unsigned char)mode; /* redundant as written */
	statusInit();
	if (extMl1 & EXTML1_KIGOU) {
		guide = GUIDE_KIGOU;
		syscl2();
	}
}

void CManager::CodmEnd(short mode)
{
	if (guide == GUIDE_CODE || guide == GUIDE_KIGOU)
		guide = GUIDE_NONE;
	sysclr();
}

/* Returns 0 if the input can change: no digit is typed, and the symbols were not called from another input. */
int CManager::CodmStatSence(short mode)
{
	if (status == STATUS_CODE || status == STATUS_KIGOU)
		return 0;
	else
		return 1;
}
