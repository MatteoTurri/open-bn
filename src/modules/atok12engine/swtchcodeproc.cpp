/*
 * CManager: the change of the kind of code (JIS, Shift JIS, row and cell).
 */

#include "consthin.h"
#include "cmanager.h"

void CManager::SwtchCodeProc()
{
	switch (status) {
	case STATUS_CODE:
		codemodexc();
		syscl2();
		codeInDisp();
		break;
	case STATUS_KIGOU:
	case STATUS_KIGOU_CALLED:
		codemodexc();
		syscl2();
		kigouinit();
		break;
	}
}

/* The next kind of code; after the last one, the first. */
void CManager::codemodexc()
{
	unsigned char next = codeMode + 1;

	codeMode = next < CODEMODE_KOSU ? next : CODEMODE_JIS;
}
