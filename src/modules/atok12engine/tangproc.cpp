/*
 * CManager: the menus and the windows for the words (tango) and the files of the dictionaries. The client shows them:
 * here they are only asked for.
 */

#include "consthin.h"
#include "cmanager.h"

void CManager::tangProc()
{
	guide = GUIDE_APPEND_WORD;
	errMesShown = 1; /* no error message from DicFileClose(); the same below */
	DicFileClose();
	rundoclr();
}

void CManager::DicFileProc()
{
	guide = GUIDE_DIC_FILE;
	errMesShown = 1;
	DicFileClose();
	rundoclr();
}

void CManager::MenuChgDicProc()
{
	guide = GUIDE_MENU_DIC;
}

void CManager::MenuChgAmetProc()
{
	guide = GUIDE_MENU_AMET;
}

void CManager::MenuAllProc()
{
	guide = GUIDE_MENU;
}

void CManager::MenuHanProc()
{
	if (ChkTokuMode())
		guide = GUIDE_MENU_HAN;
	else
		KanmNopProc();
}

void CManager::MenuHelpProc()
{
	guide = GUIDE_MENU_HELP;
}

void CManager::MenuKCodeProc()
{
	guide = GUIDE_MENU_CODE;
}

void CManager::MenuMojiProc()
{
	guide = GUIDE_MENU_MOJI;
}

void CManager::MenuKutoProc()
{
	guide = GUIDE_MENU_KUTOTEN;
}

void CManager::MenuRomaProc()
{
	guide = GUIDE_MENU_ROMAJI;
	rundoclr();
}

void CManager::MenuHenProc()
{
	guide = GUIDE_MENU_CONVERSION;
	rundoclr();
}

void CManager::MenuOkriProc()
{
	guide = GUIDE_MENU_OKURIGANA;
	rundoclr();
}

void CManager::MenuKougoProc()
{
	guide = GUIDE_MENU_KOUGO;
	rundoclr();
}

void CManager::MenuCompAllProc()
{
	guide = GUIDE_MENU_COMPOSITION;
}

void CManager::MenuCandAllProc()
{
	guide = GUIDE_MENU_KOHO;
}

void CManager::MenuGuideAllProc()
{
	guide = GUIDE_MENU_GUIDE;
}

void CManager::MenuOpeProc()
{
	guide = GUIDE_MENU_OPERATION;
}

void CManager::MenuReYomiProc()
{
	guide = GUIDE_MENU_REREAD;
}
