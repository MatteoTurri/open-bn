// The limits of the pages of the channel

#if defined _capcom_included
	#endinput
#endif
#define _capcom_included

#include <bn>

// Elements of a page
const IMAGE_MAX = 8;
const TEXT_MAX = 8;
const BOX_MAX = 4;
const MENU_MAX = 16;

// Elements of one page of a document (page.inc)
const PAGE_IMAGE_MAX = 8;
const PAGE_TEXT_MAX = 4;
const PAGE_BOX_MAX = 4;

// Link of a menu that goes back to PSBBN
stock g_exit_link[] = "__BACK_GAME_CHANNEL__";
