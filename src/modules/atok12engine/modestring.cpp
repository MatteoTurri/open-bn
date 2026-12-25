/*
 * The texts that the session shows, in UCS-2: the names of the modes, and what goes to the system line, that is the
 * kind of the codes, the brackets around a code, and the error messages.
 */

#include "consthin.h"
#include "cmanager.h"
#include "kana.h"
#include "mgrdata.h"

/* From the lowest four bits of YOMI_*. */
unsigned char ModeMojiKindTbl[13] = { 0, MODEMOJI_HIRAGANA, MODEMOJI_KATAKANA, 0, MODEMOJI_ALPHA, 0, 0, 0, 0,
	MODEMOJI_KATAKANA_HAN, MODEMOJI_KATAKANA_HAN, 0, MODEMOJI_ALPHA_HAN };

unsigned short ModeMojiKindStrNone[] = { ' ', ' ', 0 };
unsigned short ModeMojiKindStrHira[] = { 0x3042, 0 }; /* hiragana: a */
unsigned short ModeMojiKindStrKata[] = { 0x30A2, 0 }; /* katakana: a */
unsigned short ModeMojiKindStrMuhn[] = { UCS_ZEN('A'), 0 }; /* letters (muhenkan: not converted) */
unsigned short ModeMojiKindStrHKata[] = { 0xFF71, ' ', 0 }; /* the same in half-width */
unsigned short ModeMojiKindStrHMuhn[] = { 'A', ' ', 0 };
unsigned short ModeMojiKindStrEiji[] = { UCS_ZEN('*'), 0 }; /* letters among the kana (eiji) */
unsigned short ModeMojiKindStrHEiji[] = { '*', ' ', 0 };
unsigned short *ModeMojiKindStrAddr[MODEMOJI_KOSU] = { ModeMojiKindStrNone, ModeMojiKindStrHira, ModeMojiKindStrKata,
	ModeMojiKindStrMuhn, ModeMojiKindStrHKata, ModeMojiKindStrHMuhn, ModeMojiKindStrEiji, ModeMojiKindStrHEiji };
unsigned short ModeMojiKindStrSize[MODEMOJI_KOSU] = { 2, 1, 1, 1, 2, 2, 1, 2 };

/* The conversion: HENKANMODE_* and MODETRNS_FIXED. */
unsigned short ModeTrnsKindStrRen[] = { 0x9023, 0 }; /* ren: phrase by phrase (renbunsetu) */
unsigned short ModeTrnsKindStrFuku[] = { 0x8907, 0 }; /* fuku: compound words (fukugo) */
unsigned short ModeTrnsKindStrJido[] = { 0x81EA, 0 }; /* ji: while the user types (jido) */
unsigned short ModeTrnsKindStrKote[] = { 0x56FA, 0 }; /* ko: fixed (kotei) */
unsigned short *ModeTrnsKindStrAddr[MODETRNS_KOSU] = { ModeTrnsKindStrRen, ModeTrnsKindStrFuku, ModeTrnsKindStrJido,
	ModeTrnsKindStrKote };
unsigned short ModeTrnsKindStrSize[MODETRNS_KOSU] = { 1, 1, 1, 1 };

/* What the keys give. */
unsigned short ModeRomaKindStrRoma[] = { UCS_ZEN('R'), 0 };
unsigned short ModeRomaKindStrKana[] = { 0xFF76, 0xFF85, 0 }; /* kana */
unsigned short *ModeRomaKindStrAddr[2] = { ModeRomaKindStrRoma, ModeRomaKindStrKana };
unsigned short ModeRomaKindStrSize[2] = { 1, 2 };

unsigned short ModeKanjiStr[] = { 0x6F22, 0 }; /* kan(ji) */

/* Half-width, by CManager::hanMode. */
unsigned short ModeHankKindStrNorm[] = { ' ', ' ', ' ', ' ', 0x534A, 0x89D2, 0 }; /* hankaku: half-width */
unsigned short ModeHankKindStrHatu[] = { 0x767A, 0x97F3, 0x534A, 0x89D2, 0 }; /* hatsuon: with the phonetic signs */
unsigned short ModeHankKindStrOubn[] = { 0x6B27, 0x6587, 0x534A, 0x89D2, 0 }; /* oubun: of the European languages */
unsigned short ModeHankKindStrDoku[] = { 0x72EC, 0x8A9E, 0x534A, 0x89D2, 0 }; /* dokugo: German */
unsigned short ModeHankKindStrFutu[] = { 0x4ECF, 0x8A9E, 0x534A, 0x89D2, 0 }; /* futsugo: French */
unsigned short *ModeHankKindStrAddr[MODEHANK_KOSU] = { ModeHankKindStrNorm, ModeHankKindStrHatu, ModeHankKindStrOubn,
	ModeHankKindStrDoku, ModeHankKindStrFutu };
unsigned short ModeHankKindStrSize[MODEHANK_KOSU] = { 6, 4, 4, 4, 4 };

/* The accents that wait for their letter, by CManager::tkState; nothing sets those from the ring to the caron. */
unsigned short ModeTdrjKindStrNone[] = { ' ', ' ', 0 };
unsigned short ModeTdrjKindStrAcst[] = { 0x00B4, 0 }; /* acute */
unsigned short ModeTdrjKindStrAcsc[] = { UCS_ZEN('`'), 0 }; /* grave */
unsigned short ModeTdrjKindStrAcsy[] = { UCS_ZEN('^'), 0 }; /* circumflex */
unsigned short ModeTdrjKindStrUmrt[] = { 0x00A8, 0 }; /* umlaut */
unsigned short ModeTdrjKindStrMaru[] = { 0xFF9F, ' ', 0 }; /* ring (maru) */
unsigned short ModeTdrjKindStrBar[] = { '~', ' ', 0 };
unsigned short ModeTdrjKindStrVui[] = { 'v', ' ', 0 }; /* caron */
unsigned short ModeTdrjKindStrThr[] = { UCS_ZEN('N'), 0 }; /* TKSTATE_THROUGH */
unsigned short *ModeTdrjKindStrAddr[MODETDRJ_KOSU] = { ModeTdrjKindStrNone, ModeTdrjKindStrAcst, ModeTdrjKindStrAcsc,
	ModeTdrjKindStrAcsy, ModeTdrjKindStrUmrt, ModeTdrjKindStrMaru, ModeTdrjKindStrBar, ModeTdrjKindStrVui,
	ModeTdrjKindStrThr };
unsigned short ModeTdrjKindStrSize[MODETDRJ_KOSU] = { 2, 1, 1, 1, 1, 2, 2, 2, 1 };

unsigned short ModeCodeStr[] = { ' ', ' ', ' ', ' ', 0xFF7A, 0xFF70, 0xFF84, 0xFF9E, 0 }; /* code */
unsigned short ModeKigoKindStrNorm[] = { ' ', ' ', ' ', ' ', 0x8A18, 0x53F7, 0 }; /* kigou: symbols */

/* The kinds of code, by CManager::codeMode. */
unsigned short CodeModeDispStrSize[3] = { 6, 6, 4 };
unsigned short CodeSftDsp[] = { 0xFF7C, 0xFF8C, 0xFF84, 'J', 'I', 'S', 0 }; /* Shift JIS */
unsigned short CodeJisDsp[] = { ' ', ' ', 'J', 'I', 'S', ' ', 0 };
unsigned short CodeKutnDsp[] = { ' ', 0x533A, 0x70B9, ' ', 0 }; /* kuten: row and cell */

/* Brackets, with the room for a code. */
unsigned short KigoKako1Dsp[] = { 0x3010, ' ', ' ', ' ', ' ', ' ', ' ', 0x3011, ' ', 0 };
unsigned short KigoKako2Dsp[] = { 0x3010, ' ', ' ', ' ', ' ', ' ', ' ', ' ', 0x3011, 0 };

/* The messages, by SEPERR_*, with spaces to clear the line; SEPERR_RCNV_* have none. */
unsigned short ErrMes00[] = { 0 };
/* The file of the dictionary is not found. */
unsigned short ErrMes01[] = { ' ', ' ', 0x8F9E, 0x66F8, 0x30D5, 0x30A1, 0x30A4, 0x30EB, 0x304C, 0x898B, 0x3064, 0x304B,
	0x308A, 0x307E, 0x305B, 0x3093, ' ', ' ', ' ', ' ', ' ', ' ', 0 };
/* It cannot be used as a dictionary. */
unsigned short ErrMes02[] = { ' ', ' ', 0x8F9E, 0x66F8, 0x3068, 0x3057, 0x3066, 0x6271, 0x3048, 0x307E, 0x305B, 0x3093,
	' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', 0 };
/* The file of the dictionary cannot be opened. */
unsigned short ErrMes03[] = { ' ', ' ', 0x8F9E, 0x66F8, 0x30D5, 0x30A1, 0x30A4, 0x30EB, 0x3092, 0x30AA, 0x30FC, 0x30D7,
	0x30F3, 0x3067, 0x304D, 0x307E, 0x305B, 0x3093, ' ', ' ', 0 };
/* No file is set for the dictionary. */
unsigned short ErrMes04[] = { ' ', ' ', 0x8F9E, 0x66F8, 0x30D5, 0x30A1, 0x30A4, 0x30EB, 0x304C, 0x8A2D, 0x5B9A, 0x3055,
	0x308C, 0x3066, 0x3044, 0x307E, 0x305B, 0x3093, ' ', ' ', 0 };
unsigned short ErrMes05[] = { 0 };
unsigned short ErrMes06[] = { 0 };
unsigned short ErrMes07[] = { 0 };
unsigned short ErrMes08[] = { 0 };
unsigned short ErrMes09[] = { 0 };
/* Error: write protected. */
unsigned short ErrMes10[] = { ' ', ' ', 0x66F8, 0x304D, 0x8FBC, 0x307F, 0x7981, 0x6B62, 0x30A8, 0x30E9, 0x30FC, ' ',
	' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', 0 };
/* The drive is not ready. */
unsigned short ErrMes11[] = { ' ', ' ', 0x30C9, 0x30E9, 0x30A4, 0x30D6, 0x306E, 0x6E96, 0x5099, 0x304C, 0x3067, 0x304D,
	0x3066, 0x3044, 0x307E, 0x305B, 0x3093, ' ', ' ', ' ', ' ', 0 };
unsigned short ErrMes12[] = { 0 };
unsigned short ErrMes13[] = { 0 };
unsigned short ErrMes14[] = { 0 };
unsigned short ErrMes15[] = { 0 };
unsigned short ErrMes16[] = { 0 };
/* The reading is not suitable. */
unsigned short ErrMes17[] = { ' ', ' ', 0x8AAD, 0x307F, 0x304C, 0x4E0D, 0x9069, 0x5207, 0x3067, 0x3059, ' ', ' ', ' ',
	' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', 0 };
/* It cannot be deleted. */
unsigned short ErrMes18[] = { ' ', ' ', 0x524A, 0x9664, 0x3067, 0x304D, 0x307E, 0x305B, 0x3093, ' ', ' ', ' ', ' ', ' ',
	' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', 0 };
/* Not enough memory. */
unsigned short ErrMes19[] = { ' ', ' ', 0x30E1, 0x30E2, 0x30EA, 0x4E0D, 0x8DB3, 0x3067, 0x3059, ' ', ' ', ' ', ' ', ' ',
	' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', ' ', 0 };
unsigned short ErrMes20[] = { 0 };
unsigned short ErrMes21[] = { 0 };
unsigned short ErrMes22[] = { 0 };
unsigned short ErrMes23[] = { 0 };
unsigned short ErrMes24[] = { 0 };
unsigned short ErrMes25[] = { 0 };
unsigned short ErrMes26[] = { 0 };
unsigned short ErrMes27[] = { 0 };
unsigned short ErrMes28[] = { 0 };
unsigned short ErrMes29[] = { 0 };
unsigned short ErrMes30[] = { 0 };
unsigned short ErrMes31[] = { 0 };
unsigned short ErrMes32[] = { 0 };
unsigned short ErrMes33[] = { 0 };
unsigned short ErrMes34[] = { 0 };
unsigned short ErrMes35[] = { 0 };

unsigned short *ErrMesBuf[ERRMES_KOSU] = { ErrMes00, ErrMes01, ErrMes02, ErrMes03, ErrMes04, ErrMes05, ErrMes06,
	ErrMes07, ErrMes08, ErrMes09, ErrMes10, ErrMes11, ErrMes12, ErrMes13, ErrMes14, ErrMes15, ErrMes16, ErrMes17,
	ErrMes18, ErrMes19, ErrMes20, ErrMes21, ErrMes22, ErrMes23, ErrMes24, ErrMes25, ErrMes26, ErrMes27, ErrMes28,
	ErrMes29, ErrMes30, ErrMes31, ErrMes32, ErrMes33, ErrMes34, ErrMes35 };
