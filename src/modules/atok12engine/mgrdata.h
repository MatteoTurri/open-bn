/*
 * The tables and the strings of the session.
 */

#ifndef ATOK12ENGINE_MGRDATA_H
#define ATOK12ENGINE_MGRDATA_H

#define STATUS_KOSU 11
#define INPUT_KOSU 9

/* The number of the state (GetAtModeStateNo()): by CManager::status, and in STATUS_CONVERSION by inputState. */
extern unsigned short MainAtModeStateNo[STATUS_KOSU];
extern unsigned short KanAtModeStateNo[INPUT_KOSU];

/* FNGSTATE_* of the state (GetFngStateBit()), in the same way. */
extern unsigned long MainFngStateBit[STATUS_KOSU];
extern unsigned long KanFngStateBit[INPUT_KOSU];

extern int fEnableThread; /* the analysis can go on in a thread */

#define MOUSEMASK_SIZE 5

/* A bit for each function of the mouse, from FNO_MOUSE_FIRST on: 0 = it is off. */
extern unsigned char MouseMask[MOUSEMASK_SIZE];

/* The keys of a function: up to four codes. */
#define AAJ_MAX 4
#define AAJ_NONE 0xFFFF

/* GetKanjiKeyAllTbl(), GetFkeyindex(): the table of the keys of each state. */
#define FKEYINDEX_KOSU 13
#define FKEYINDEX_KIGOU 15 /* of FNGSTATE_KIGOU; its keys work in FNGSTATE_CODE too */
#define FKEYINDEX_NONE 0xFFFF
#define FKEYINDEX_STATE_END 0xFFFFFFFF

struct FKEYINDEXTBL {
	unsigned long state; /* FNGSTATE_* */
	unsigned short index;
};

extern FKEYINDEXTBL FngStateBitToFkeyIndexTbl[FKEYINDEX_KOSU + 1];

/* FNGSTATE_* of each number of GetAtModeStateNo(). */
#define ATMODESTATE_KOHO_ALL 5 /* STATUS_CONVERSION, with GUIDE_KOHO_ALL */
#define ATMODESTATE_KOSU 13

extern unsigned long AtModeStateNo_FngStateBitTbl[ATMODESTATE_KOSU];

/* SetVerticalKeyAssign(): the functions (FNO_*) whose keys turn with the text, and the keys (VKEY_*). */
#define FKEYCNV_END 0xFFFF

extern unsigned short VerticalFKeyCnvTbl[];
extern unsigned short VerticalConvRule[]; /* pairs: from, to */

/* The tables that are looked at for the keys of a function that does not work in the present state. */
extern unsigned short FkeyindexMaybeAAJMenuTbl[];

/*
 * ChkMcPosEv(): when the functions of the mouse (from FNO_MOUSE_FIRST on) are called. Two numbers for each: the events
 * (_tagATOKCEPACKET::mouseEvent), and the first and the last place in the text. MCEV_NONE is not an event.
 */
#define MCEV_KOSU 32
#define MCEV_LEFT 1 /* the left button goes down */
#define MCEV_LEFT_UP 2 /* the left button goes up */
#define MCEV_LEFT_DOUBLE 3 /* a double click */
#define MCEV_LEFT_DRAG 4 /* the mouse moves with the button down */
#define MCEV_RIGHT 0x10 /* + the same numbers: the right button */
#define MCEV_MIDDLE 0x20
#define MCEV_NONE 0xFFFF
#define MCPOS_LAST 0xFFFF

extern unsigned short McEvCusTable[MCEV_KOSU * 2];
extern unsigned short McEvPosTable[MCEV_KOSU * 2];

/* For j_busyu(): a reading in half-width kana, BUSYU_END and the first character of Shift JIS with that radical. */
#define BUSYU_END 0xF0
#define BUSYU_SIZE 2048

extern unsigned char BusyuData[BUSYU_SIZE];

/* For each ROTMODE_*, from 1 on: the function (FNO_*) that goes to it. */
extern unsigned char InvRotFkeyTbl[4];

/*
 * The kinds of character, in the order in which the keys go through them. MOJI_NONE is another mode, or no fixed mode;
 * for AtrCnvZxorH and AtrCnvKanaAlph it is the kana that was there before the letters.
 */
#define MOJI_HIRAGANA 0
#define MOJI_KATAKANA 1
#define MOJI_KANA_HAN 2
#define MOJI_ALPHA_ZEN 3
#define MOJI_ALPHA_HAN 4
#define MOJI_NONE 5
#define MOJI_KOSU 6

extern unsigned char atrcnvb1[16]; /* MOJI_*, from the lowest four bits of YOMI_* */
extern unsigned char atrcnvb2[MOJI_KOSU]; /* YOMI_*, from MOJI_* */

/* The kind after each one, among the kana or among the letters: SwtchKoteKanaProc() and the functions beside it. */
extern unsigned char AtrCnvKana[MOJI_KOSU];
extern unsigned char AtrCnvAlph[MOJI_KOSU];
extern unsigned char AtrCnvKana2[MOJI_KOSU]; /* as AtrCnvKana, without MOJI_NONE */

/* SwitchMojiAorK(): the kind after each one, for each of these ways through the kana and the letters. */
#define KANAALPH_HIRA_KATA 0 /* hiragana, katakana, letters */
#define KANAALPH_LAST 1      /* the last kana, letters */
#define KANAALPH_HIRA 2      /* hiragana, letters */
#define KANAALPH_KATA 3      /* katakana, letters */
#define KANAALPH_KOSU 4
extern unsigned char AtrCnvKanaAlph[KANAALPH_KOSU * MOJI_KOSU];

/* SwtchMojiZorH(): the same kind in the other width, half-width (hankaku) or full width (zenkaku). */
extern unsigned char AtrCnvZxorH[MOJI_KOSU];

/* ROTMODE_*: the one after each of them. */
extern unsigned char rotxctbl[5];

/* CManager::status when ROTMODE_* begins, from 1 on. */
extern unsigned char rTOsTable[4];

/* The signs of punctuation that begin the conversion: two bytes for each bit of KUTOHENKAN_*, and 0. */
extern unsigned char spkgtbl[10];

/* For meseg(): what is written, and where. */
extern unsigned short ap_mod;     /* the line of the modes */
extern unsigned short ap_clr;     /* the system line: nothing */
extern unsigned short ap_err;     /* the system line: an error */
extern unsigned short ap_syscode; /* the system line: the input by code */
extern unsigned short ap_syskigo; /* the system line: the symbols */
extern unsigned short ap_syscand; /* the system line: the candidates; nothing is written with it */
extern unsigned short ap_sysprof; /* the system line: the notes on the text (CommentGuideDisp()) */

extern unsigned short udcsr[2]; /* the cursor after the digits of a code */

/* The modes of the characters: for each one YOMI_* and the number that the client uses. */
#define KOTE_KOSU 6
#define KOTENO_KANA_HAN 4

extern unsigned char kote_T[KOTE_KOSU * 2];

/* The names of the kinds of code, by CManager::codeMode, and their columns. */
extern unsigned short CodeModeDispStrSize[3];
extern unsigned short CodeSftDsp[];
extern unsigned short CodeJisDsp[];
extern unsigned short CodeKutnDsp[];

/* The brackets around the code of a symbol, of 4 digits and of 5. */
extern unsigned short KigoKako1Dsp[];
extern unsigned short KigoKako2Dsp[];

/* The names of the modes, that modmsg() writes with ap_mod; the Size tables have the columns that they take. */

/* The kind of characters, from the lowest four bits of YOMI_*. */
#define MODEMOJI_HIRAGANA 1
#define MODEMOJI_KATAKANA 2
#define MODEMOJI_ALPHA 3
#define MODEMOJI_KATAKANA_HAN 4
#define MODEMOJI_ALPHA_HAN 5
#define MODEMOJI_DIRECT 6 /* CManager::grphMode */
#define MODEMOJI_DIRECT_HAN 7
#define MODEMOJI_KOSU 8

extern unsigned char ModeMojiKindTbl[13];
extern unsigned short *ModeMojiKindStrAddr[MODEMOJI_KOSU];
extern unsigned short ModeMojiKindStrSize[MODEMOJI_KOSU];

/* The conversion: HENKANMODE_*, or MODETRNS_FIXED in the fixed mode. */
#define MODETRNS_FIXED 3
#define MODETRNS_KOSU 4

extern unsigned short *ModeTrnsKindStrAddr[MODETRNS_KOSU];
extern unsigned short ModeTrnsKindStrSize[MODETRNS_KOSU];

/* What the keys give: letters (romaji), or kana. */
extern unsigned short *ModeRomaKindStrAddr[2];
extern unsigned short ModeRomaKindStrSize[2];

/* The input of Japanese. */
extern unsigned short ModeKanjiStr[];

/* The half-width input, by CManager::hanMode. */
#define MODEHANK_KOSU 5
extern unsigned short *ModeHankKindStrAddr[MODEHANK_KOSU];
extern unsigned short ModeHankKindStrSize[MODEHANK_KOSU];

/* The accent that was typed, by CManager::tkState. */
#define MODETDRJ_THROUGH 8
#define MODETDRJ_KOSU 9
extern unsigned short *ModeTdrjKindStrAddr[MODETDRJ_KOSU];
extern unsigned short ModeTdrjKindStrSize[MODETDRJ_KOSU];

/* The input by code, and that of the symbols. */
extern unsigned short ModeCodeStr[];
extern unsigned short ModeKigoKindStrNorm[];

/* The messages of emeseg(), by SEPERR_*. */
#define ERRMES_KOSU 36
extern unsigned short *ErrMesBuf[ERRMES_KOSU];

#endif
