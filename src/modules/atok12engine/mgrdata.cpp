/*
 * The tables of the sessions: the numbers of the states, the functions of the keys and of the mouse, the changes from
 * one mode to another. They are the same for all the sessions.
 */

#include "consthin.h"
#include "cconvertengine.h"
#include "cmanager.h"
#include "funcno.h"
#include "kana.h"
#include "mgrdata.h"

/* The letters of the keys that write a small kana. */
#define ROMANSHIFT_KOSU 12
#define ROMANSHIFT_VOWEL 0x01
#define ROMANSHIFT_Y 0x02
#define ROMANSHIFT_T 0x04
#define ROMANSHIFT_END 0xFF

struct ROMANSHIFT {
	unsigned char kana;
	unsigned char letter;
	unsigned char lastLetter;
	unsigned char kind; /* ROMANSHIFT_* */
	int smallKana;
};

unsigned char MouseMask[MOUSEMASK_SIZE];

unsigned short VerticalFKeyCnvTbl[] = { FNO_RIGHT, FNO_LEFT, FNO_TAIL, FNO_HEAD, FNO_LONGER, FNO_SHORTER,
	FNO_MOVE_BUNSETU, FNO_MOVE_BUNSETU + 1, FNO_MOVE_BUNSETU + 2, FNO_MOVE_BUNSETU + 3, FNO_CONVERT,
	FNO_CONVERT_PREV, FNO_ROMAJI_RIGHT, FNO_ROMAJI_LEFT, FNO_DECIDE_ONE, FNO_DECIDE_PART, FKEYCNV_END };

unsigned short VerticalConvRule[] = { VKEY_UP, VKEY_RIGHT, VKEY_LEFT, VKEY_UP, VKEY_RIGHT, VKEY_DOWN, VKEY_DOWN,
	VKEY_LEFT, FKEYCNV_END, FKEYCNV_END };

unsigned short MainAtModeStateNo[STATUS_KOSU] = { 0, 1, 0, 7, 9, 10, 8, 12, 0, 11, 0 };
unsigned short KanAtModeStateNo[INPUT_KOSU] = { 1, 2, 3, 4, 3, 3, 3, 4, 6 };

unsigned long MainFngStateBit[STATUS_KOSU] = { FNGSTATE_OFF, FNGSTATE_INPUT, 0, FNGSTATE_HANKAKU, FNGSTATE_CODE,
	FNGSTATE_CODE_TYPED, FNGSTATE_KIGOU, FNGSTATE_DELETE_WORD, 0, FNGSTATE_KIGOU_CALLED, 0 };

unsigned long KanFngStateBit[INPUT_KOSU] = { FNGSTATE_INPUT, FNGSTATE_READING, FNGSTATE_CONVERTED, FNGSTATE_KOHO,
	FNGSTATE_CONVERTED, FNGSTATE_CONVERTED, FNGSTATE_CONVERTED, FNGSTATE_KOHO, FNGSTATE_KUGIRI };

FKEYINDEXTBL FngStateBitToFkeyIndexTbl[FKEYINDEX_KOSU + 1] = {
	{ FNGSTATE_OFF, 0 },
	{ FNGSTATE_INPUT, 0 },
	{ FNGSTATE_READING, 1 },
	{ FNGSTATE_CONVERTED, 2 },
	{ FNGSTATE_KOHO, 3 },
	{ FNGSTATE_KOHO_ALL, 4 },
	{ FNGSTATE_KUGIRI, 5 },
	{ FNGSTATE_HANKAKU, 14 },
	{ FNGSTATE_KIGOU, 15 },
	{ FNGSTATE_CODE, 0 },
	{ FNGSTATE_CODE_TYPED, 1 },
	{ FNGSTATE_KIGOU_CALLED, 15 },
	{ FNGSTATE_DELETE_WORD, 2 },
	{ FKEYINDEX_STATE_END, FKEYINDEX_NONE },
};

unsigned long AtModeStateNo_FngStateBitTbl[ATMODESTATE_KOSU] = { FNGSTATE_OFF, FNGSTATE_INPUT, FNGSTATE_READING,
	FNGSTATE_CONVERTED, FNGSTATE_KOHO, FNGSTATE_KOHO_ALL, FNGSTATE_KUGIRI, FNGSTATE_HANKAKU, FNGSTATE_KIGOU,
	FNGSTATE_CODE, FNGSTATE_CODE_TYPED, FNGSTATE_KIGOU_CALLED, FNGSTATE_DELETE_WORD };

unsigned short FkeyindexMaybeAAJMenuTbl[] = { 0, 1, 2, 3, 5, 4, 14, 15, FKEYINDEX_NONE };

#define NO_EVENT MCEV_NONE, MCEV_NONE
#define ALL_TEXT 0, MCPOS_LAST

unsigned short McEvCusTable[MCEV_KOSU * 2] = {
	MCEV_RIGHT | MCEV_LEFT, MCEV_NONE, MCEV_LEFT, MCEV_NONE, /* FNO_MOUSE_FIRST */
	MCEV_LEFT, MCEV_NONE, MCEV_LEFT_DRAG, MCEV_NONE, /* FNO_MOUSE_BUNSETU */
	MCEV_LEFT_UP, MCEV_NONE, NO_EVENT, NO_EVENT, NO_EVENT, /* 0x1004 */
	NO_EVENT, NO_EVENT, NO_EVENT, NO_EVENT, /* 0x1008 */
	NO_EVENT, NO_EVENT, NO_EVENT, NO_EVENT, /* 0x100c */
	MCEV_LEFT_DOUBLE, MCEV_NONE, NO_EVENT, NO_EVENT, NO_EVENT, /* 0x1010 */
	NO_EVENT, NO_EVENT, NO_EVENT, NO_EVENT, /* 0x1014 */
	NO_EVENT, NO_EVENT, NO_EVENT, NO_EVENT, /* 0x1018 */
	NO_EVENT, NO_EVENT, NO_EVENT, NO_EVENT /* 0x101c */
};

unsigned short McEvPosTable[MCEV_KOSU * 2] = {
	ALL_TEXT, ALL_TEXT, ALL_TEXT, ALL_TEXT, /* FNO_MOUSE_FIRST to FNO_MOUSE_KUGIRI */
	ALL_TEXT, NO_EVENT, NO_EVENT, NO_EVENT, /* 0x1004 */
	NO_EVENT, NO_EVENT, NO_EVENT, NO_EVENT, /* 0x1008 */
	NO_EVENT, NO_EVENT, NO_EVENT, NO_EVENT, /* 0x100c */
	ALL_TEXT, NO_EVENT, NO_EVENT, NO_EVENT, /* 0x1010 */
	NO_EVENT, NO_EVENT, NO_EVENT, NO_EVENT, /* 0x1014 */
	NO_EVENT, NO_EVENT, NO_EVENT, NO_EVENT, /* 0x1018 */
	NO_EVENT, NO_EVENT, NO_EVENT, NO_EVENT /* 0x101c */
};

/* 0xFF: the sign has only one form. */
unsigned char spkgtbl[] = { '.', KANA_KUTEN, ',', KANA_TOUTEN, '?', 0xFF, '!', 0xFF, 0, 0 };

unsigned short ap_mod = 0x0001;
unsigned short ap_clr = 0x4002;
unsigned short ap_err = 0x8002;
unsigned short ap_syscode = 0x1102;
unsigned short ap_syskigo = 0x1202;
unsigned short ap_syscand = 0x1302;
unsigned short ap_sysprof = 0x2402;

/* The signs of punctuation of the kana keys, and those of the letters. Nothing uses it. */
unsigned char kttbl[] = { KANA_TOUTEN, ',', KANA_KUTEN, '.', KANA_KAGI_OPEN, '[', KANA_KAGI_CLOSE, ']', KANA_NAKATEN,
	'/', 0 };

unsigned char atrcnvb1[16] = { MOJI_NONE, MOJI_HIRAGANA, MOJI_KATAKANA, MOJI_NONE, MOJI_ALPHA_ZEN, MOJI_NONE, MOJI_NONE,
	MOJI_NONE, MOJI_NONE, MOJI_NONE, MOJI_KANA_HAN, MOJI_NONE, MOJI_ALPHA_HAN, MOJI_NONE, MOJI_NONE, MOJI_NONE };
unsigned char atrcnvb2[MOJI_KOSU] = { YOMI_HIRAGANA, YOMI_KATAKANA, YOMI_KATAKANA | YOMI_HAN, YOMI_ALPHA,
	YOMI_ALPHA | YOMI_HAN, 0 };

unsigned char AtrCnvKana[MOJI_KOSU] = { MOJI_NONE, MOJI_KANA_HAN, MOJI_HIRAGANA, MOJI_KATAKANA, MOJI_KATAKANA,
	MOJI_KATAKANA };
unsigned char AtrCnvAlph[MOJI_KOSU] = { MOJI_ALPHA_ZEN, MOJI_ALPHA_ZEN, MOJI_ALPHA_ZEN, MOJI_ALPHA_HAN, MOJI_NONE,
	MOJI_ALPHA_ZEN };
unsigned char AtrCnvKana2[MOJI_KOSU] = { MOJI_KATAKANA, MOJI_KANA_HAN, MOJI_HIRAGANA, MOJI_HIRAGANA, MOJI_HIRAGANA,
	MOJI_HIRAGANA };

unsigned char AtrCnvKanaAlph[KANAALPH_KOSU * MOJI_KOSU] = {
	MOJI_KATAKANA, MOJI_ALPHA_ZEN, MOJI_ALPHA_HAN, MOJI_HIRAGANA, MOJI_KANA_HAN, MOJI_HIRAGANA, /* 0 */
	MOJI_ALPHA_ZEN, MOJI_ALPHA_ZEN, MOJI_ALPHA_HAN, MOJI_NONE, MOJI_KANA_HAN, MOJI_NONE, /* 1 */
	MOJI_ALPHA_ZEN, MOJI_HIRAGANA, MOJI_ALPHA_HAN, MOJI_HIRAGANA, MOJI_KANA_HAN, MOJI_HIRAGANA, /* 2 */
	MOJI_KATAKANA, MOJI_ALPHA_ZEN, MOJI_ALPHA_HAN, MOJI_KATAKANA, MOJI_KANA_HAN, MOJI_KATAKANA /* 3 */
};

unsigned char AtrCnvZxorH[MOJI_KOSU] = { MOJI_KANA_HAN, MOJI_KANA_HAN, MOJI_NONE, MOJI_ALPHA_HAN, MOJI_ALPHA_ZEN,
	MOJI_HIRAGANA };

unsigned char rotxctbl[] = { 0, ROTMODE_HANKAKU, ROTMODE_CODE, ROTMODE_KANJI, ROTMODE_KIGOU };

/* From ROTMODE_CLIENT_* to ROTMODE_*, and back. Nothing uses it, nor the tables from here to rot_T. */
unsigned char RotModCnv[] = { 0, ROTMODE_KANJI, ROTMODE_HANKAKU, ROTMODE_CODE, ROTMODE_KIGOU };

unsigned char kttbl_org[] = ",.[]/-";
unsigned char kttbl_org2[] = { KANA_TOUTEN, KANA_KUTEN, KANA_KAGI_OPEN, KANA_KAGI_CLOSE, KANA_NAKATEN, 0 };

unsigned char Boin[] = "AIUEO"; /* the vowels (boin) */

ROMANSHIFT RomanShiftTbl[ROMANSHIFT_KOSU] = {
	{ KANA_A, 'A', 'A', ROMANSHIFT_VOWEL, KANA_SMALL_A },
	{ KANA_I, 'I', 'I', ROMANSHIFT_VOWEL, KANA_SMALL_I },
	{ KANA_U, 'U', 'U', ROMANSHIFT_VOWEL, KANA_SMALL_U },
	{ KANA_E, 'E', 'E', ROMANSHIFT_VOWEL, KANA_SMALL_E },
	{ KANA_O, 'O', 'O', ROMANSHIFT_VOWEL, KANA_SMALL_O },
	{ KANA_YA, 'Y', 'A', ROMANSHIFT_Y, KANA_SMALL_YA },
	{ KANA_YU, 'Y', 'U', ROMANSHIFT_Y, KANA_SMALL_YU },
	{ KANA_YO, 'Y', 'O', ROMANSHIFT_Y, KANA_SMALL_YO },
	{ KANA_I, 'Y', 'I', ROMANSHIFT_Y, KANA_SMALL_I },
	{ KANA_I, 'Y', 'E', ROMANSHIFT_Y, KANA_SMALL_E },
	{ KANA_TU, 'T', 'U', ROMANSHIFT_T, KANA_SMALL_TU },
	{ ROMANSHIFT_END, ROMANSHIFT_END, ROMANSHIFT_END, ROMANSHIFT_END, -1 },
};

unsigned char rot_T[] = { 0, 0, 1, 0, 1, 1, 2, 0, 3, 0, 4, 0, 1, 0, 2, 1, 2, 2, 3, 1, 3, 2, 2, 3, 2, 4 };

unsigned char kote_T[KOTE_KOSU * 2] = { 0, 0, YOMI_HIRAGANA, 1, YOMI_KATAKANA, 2, YOMI_ALPHA, 3,
	YOMI_KATAKANA | YOMI_HAN, KOTENO_KANA_HAN, YOMI_ALPHA | YOMI_HAN, 5 };

unsigned char rTOsTable[] = { STATUS_INPUT, STATUS_HANKAKU, STATUS_KIGOU, STATUS_CODE };

unsigned short udcsr[] = { '_', 0 };

unsigned char BusyuData[BUSYU_SIZE] = {
#include "../../../assets/modules/atok12engine/busyudata.inc"
};
