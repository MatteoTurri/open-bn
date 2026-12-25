/*
 * CManager: the names of the modes that are on, for the user: the kind of the characters, the conversion, what the keys
 * give. They have a text of their own (modeText), apart from that of the system line.
 */

#include "consthin.h"
#include "cmanager.h"
#include "mgrdata.h"
#include "syscolor.h"

/* The columns of the names: the accent that was typed, and the modes. */
#define MODECOL_ACCENT 0
#define MODECOL_MODE 8

void CManager::modmsg()
{
	int i;

	for (i = 0; i < MODETEXT_LEN; i++) {
		modeText[i] = ' ';
		modeAttr[i] = SysLineBackCol;
	}
	modeText[i] = 0;
	switch (status) {
	case STATUS_OFF:
		modstatus0();
		break;
	case STATUS_INPUT:
	case STATUS_CONVERSION:
	case STATUS_DELETE_WORD:
	case 8: /* nothing sets it */
		modstatus1();
		break;
	case STATUS_HANKAKU:
		modstatus2();
		break;
	case STATUS_CODE:
	case STATUS_CODE_TYPED:
		modstatus3();
		break;
	case STATUS_KIGOU:
	case STATUS_KIGOU_CALLED:
		modstatus4();
		break;
	default:
		break;
	}
}

void CManager::modstatus0()
{}

/* Japanese: the kind of the characters, that of the conversion, what the keys give. */
void CManager::modstatus1()
{
	unsigned short *text;
	unsigned short size;
	short col;
	short kind;

	col = MODECOL_MODE;
	kind = ModeMojiKindTbl[koteMode ? koteMode : engine->kanMode];
	if (grphMode) {
		if ((kind == MODEMOJI_KATAKANA_HAN) | (kind == MODEMOJI_ALPHA_HAN))
			kind = MODEMOJI_DIRECT_HAN;
		else
			kind = MODEMOJI_DIRECT;
	}
	text = ModeMojiKindStrAddr[kind];
	size = ModeMojiKindStrSize[kind];
	meseg(ap_mod, col, (unsigned char *)text, (unsigned char)(koteMode ? KoteiModCol : KanSubModCol));
	col += size;

	if (!koteMode)
		kind = engine->henkanMode;
	else
		kind = MODETRNS_FIXED;
	text = ModeTrnsKindStrAddr[kind];
	size = ModeTrnsKindStrSize[kind];
	gakuMode = getDicGakuMode(engine->systemDicNo);
	meseg(ap_mod, col, (unsigned char *)text, (unsigned char)(!gakuMode ? GakuOffModCol : HenModCol));
	col += size;

	kind = engine->kanaInput;
	text = ModeRomaKindStrAddr[kind];
	size = ModeRomaKindStrSize[kind];
	meseg(ap_mod, col, (unsigned char *)text, KanModCol);
	col += size;

	meseg(ap_mod, col, (unsigned char *)ModeKanjiStr, RotModCol);
}

/*
 * Half-width: the kind of the letters, and before it, in brackets, the accent that waits for its letter, or N if the
 * accents are switched off.
 */
void CManager::modstatus2()
{
	unsigned short *text;
	unsigned short size;
	short col;
	short kind;
	unsigned short bracket; /* NOTE: bug: it is written as a string, but it has no end */

	col = MODECOL_MODE;
	if (hanMode && tkState) {
		col = MODECOL_ACCENT;
		bracket = 0x3010; /* the open bracket */
		meseg(ap_mod, col, (unsigned char *)&bracket, HosokuCol);
		col += 1;
		kind = tkState;
		if (kind & TKSTATE_THROUGH)
			kind = MODETDRJ_THROUGH;
		text = ModeTdrjKindStrAddr[kind];
		size = ModeTdrjKindStrSize[kind];
		meseg(ap_mod, col, (unsigned char *)text, HosokuCol);
		col += size;
		bracket = 0x3011; /* the closed one */
		meseg(ap_mod, col, (unsigned char *)&bracket, HosokuCol);
		col += 1;
	}
	kind = hanMode;
	text = ModeHankKindStrAddr[kind];
	size = ModeHankKindStrSize[kind]; /* redundant as written */
	meseg(ap_mod, col, (unsigned char *)text, RotModCol);
}

void CManager::modstatus3()
{
	meseg(ap_mod, MODECOL_MODE, (unsigned char *)ModeCodeStr, RotModCol);
}

void CManager::modstatus4()
{
	meseg(ap_mod, MODECOL_MODE, (unsigned char *)ModeKigoKindStrNorm, RotModCol);
}
