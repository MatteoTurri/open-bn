/*
 * _tagATOKCEPACKET: a call of the engine: what the client asks and what it gets back.
 */

#ifndef ATOK12ENGINE_ATOKCEPACKET_H
#define ATOK12ENGINE_ATOKCEPACKET_H

#include "clientconst.h"

#ifdef __cplusplus
class CConvertEngine;
class CManager;
#endif
struct HTBL;
struct HTBL2;
struct SYSLINE;

/* The numbers of the calls (CManager::InputInt()). */
#define CMCALL_KANJI_ON 1
#define CMCALL_KANJI_OFF 2
#define CMCALL_HENKAN_MODE 4
#define CMCALL_CODE_MODE 5
#define CMCALL_GAKU_MODE 6
#define CMCALL_KUTOUTEN 8
#define CMCALL_KOTEI_MODE 9
#define CMCALL_OKURI_MODE 12
#define CMCALL_HAN_MODE_ON 13
#define CMCALL_KUTOUTEN_MODE 14
#define CMCALL_SKEY_CODE 18
#define CMCALL_TKEY_CODE 19
#define CMCALL_MENU_IM_VALID 20
#define CMCALL_HAN_MODE_FORCE 25
#define CMCALL_HAN_MODE 26
#define CMCALL_KANA_MODE 28
#define CMCALL_KANA_DISP 29
#define CMCALL_FKEY_VALID 30
#define CMCALL_DIC_OPEN 32
#define CMCALL_DIC_CLOSE 33
#define CMCALL_DIC_MAKE 34
#define CMCALL_DIC_SHARED 35
#define CMCALL_ROTMODE_FORCE 36
#define CMCALL_ROTMODE 37
#define CMCALL_GET_ROTMODE 38
#define CMCALL_DIC_NAME 42
#define CMCALL_SYSTEM_DIC_NO 43
#define CMCALL_AUTO_APPEND_MODE 44
#define CMCALL_SPACE_FNC 45
#define CMCALL_GRPH_MODE 46
#define CMCALL_CHAR_ATTRIBUTE 47
#define CMCALL_ROMAJI_BACK_MODE 51
#define CMCALL_UNITY_EXTRA_OLD 55 /* as CMCALL_UNITY_EXTRA */
#define CMCALL_APPEND_CAPS 56
#define CMCALL_GET_DIC_TITLE 57
#define CMCALL_GET_DIC_TITLES 58
#define CMCALL_DIC_GAKU_MODE 60
#define CMCALL_DIC_SET_TITLE 62
#define CMCALL_CHECK_DIC_NAME 63
#define CMCALL_PRE_READ 64
#define CMCALL_AUTO_DECIDE 65
#define CMCALL_KOHO_LIST_COUNT 66
#define CMCALL_KOHO_SW2 67
#define CMCALL_ERROR_MESSAGE 68
#define CMCALL_ERROR_BEEP 69
#define CMCALL_AI_GAKU_MODE 70
#define CMCALL_REC 71
#define CMCALL_REC_ROMAJI_RULES 72
#define CMCALL_REC_KANA_RULES 73
#define CMCALL_GET_ACTIVE_DIC_NO 74
#define CMCALL_REC_KUTOUTEN_RULES 76
#define CMCALL_CHECK_DIC_SET 77
#define CMCALL_PROOF 82
#define CMCALL_PROOF_MARKS 83
#define CMCALL_PROOF_JYOSHI 84
#define CMCALL_PROOF_RANUKI 85
#define CMCALL_PROOF_BUNTAI 86
#define CMCALL_PROOF_SYUSYOKU 87
#define CMCALL_PROOF_UKEMI 88
#define CMCALL_PROOF_COMMENT_POS 89
#define CMCALL_PROOF_HITEI 90
#define CMCALL_PROOF_INDEX_MARK 91
#define CMCALL_PROOF_GOYOU 92
#define CMCALL_PROOF_SYOUHYOU 93
#define CMCALL_PROOF_KANA 94
#define CMCALL_PROOF_CHAR_CODE 95
#define CMCALL_KUTOUTEN_HENKAN 96
#define CMCALL_KUTOUTEN_HENKAN_KINDS 97
#define CMCALL_AGAIN 98
#define CMCALL_KOUGO_MODE 99
#define CMCALL_FUKUGO_KIND 100
#define CMCALL_TEN_KEY_INPUT 101
#define CMCALL_KANALOCK 102
#define CMCALL_BUNYA 103
#define CMCALL_KOMAGIRE_MODE 104
#define CMCALL_KAKKO_HENKAN 105
#define CMCALL_SIJI 106
#define CMCALL_SPACE_RESULT_KINDS 113
#define CMCALL_KOTEI_RESULT_KINDS 114
#define CMCALL_CHAR_RULE 118
#define CMCALL_KANALOCK_SUB 119
#define CMCALL_KANALOCK_HAN 120
#define CMCALL_ROMAN_SHIFT_EIJI 121
#define CMCALL_ROMAN_EIJI_READ 122
#define CMCALL_ROMAJI_ONLY 123
#define CMCALL_SUUJI_TO_HYOKI 128
#define CMCALL_READ_TO_ZEN 132
#define CMCALL_USER_COMMENT 144
#define CMCALL_FLASH 160
#define CMCALL_UNDO_CLEAR 162
#define CMCALL_CUSTOM_DATA 178
#define CMCALL_OPEN_PARM 179 /* the settings of a file */
#define CMCALL_UNITY 192
#define CMCALL_UNITY_TYPE 193
#define CMCALL_UNITY_SYMBOLS 194
#define CMCALL_UNITY_EXTRA 195
#define CMCALL_KOHO_ABBREV 208
#define CMCALL_KOHO_ATO_HENKAN 209
#define CMCALL_KOHO_KEY_TOP 210
#define CMCALL_KOHO_ZEN_HAN 211
#define CMCALL_STR_TO_ZEN 259
#define CMCALL_STR_TO_HAN 260
#define CMCALL_READ_TO_ZEN2 261 /* as CMCALL_READ_TO_ZEN */
#define CMCALL_READ_TO_HAN 262
#define CMCALL_STR_TO_ZEN_HAN 263
#define CMCALL_STR_TO_READ 264
#define CMCALL_STR_ATTRIBUTE 276
#define CMCALL_STR_TO_CAPS 277
#define CMCALL_CHANGE_COMPOSITION_A 288 /* the client changes the text that is being typed */
#define CMCALL_CHANGE_COMPOSITION_W 289
#define CMCALL_CHECK_RECONVERT 290
#define CMCALL_RECONVERT 291
#define CMCALL_CHANGE_READ 292
#define CMCALL_DOCUMENT_FEED 293
#define CMCALL_RESULT_CLASS 294
#define CMCALL_VERTICAL 305
#define CMCALL_AMET 306
#define CMCALL_GET_FKEY_KEYS 309
#define CMCALL_GET_FKEY_KEYS_MENU 310 /* those of the menus too */
#define CMCALL_GET_KANJI_KEYS 314
#define CMCALL_IS_FKEY_ENABLED 319
#define CMCALL_TRANS_CHECK 320 /* whether this key would be used */
#define CMCALL_TRANS 352       /* a key */
#define CMCALL_APPEND_WORD 384
#define CMCALL_DELETE_WORD 385
#define CMCALL_GET_HINSI_NUM 386
#define CMCALL_GET_HINSI_NAMES 387
#define CMCALL_APPEND_WORD_W 388
#define CMCALL_DELETE_WORD_W 389
#define CMCALL_STAT_SENCE 513
#define CMCALL_REDISP 518
#define CMCALL_ERROR_STRING 519
#define CMCALL_UNDO 544
#define CMCALL_EXTML_TYPE1 801
#define CMCALL_EXTML_TYPE2 802
#define CMCALL_EXTML_TYPE3 803
#define CMCALL_KIGOU_NO 816
#define CMCALL_KIGOU_CODE_NO 817
#define CMCALL_FILE_NO 818
#define CMCALL_AMET_NO 819
#define CMCALL_GET_WORD_INFO 821
#define CMCALL_KOHO_NO 822
#define CMCALL_GET_BUNSETU_INFO 823
#define CMCALL_DISABLE_SHARED_MEM 1024
#define CMCALL_GET_KANALOCK_REQ 1025
#define CMCALL_REPORT_16BIT 1026
#define CMCALL_CURSOR_COLUMN 1158
#define CMCALL_GET_FUNCTION_KEYS 1159
#define CMCALL_JS_APL_ON 1281
#define CMCALL_JS_APL_OFF 1282
#define CMCALL_KEY_KANJI_ON 3841
#define CMCALL_KEY_KANJI_OFF 3842

/* _tagATOKCEPACKET::key */
#define CMKEY_MOUSE 0x7FFA
#define CMKEY_UNICODE 0x7FFB /* the character is in ch */
#define CMKEY_4000 0x4000    /* is not looked at */

/* _tagATOKCEPACKET::result */
#define CMRES_NONE 0
#define CMRES_KEY 1    /* the key is not used: it goes to the program */
#define CMRES_DECIDE 2 /* a text is decided */
#define CMRES_UNDO 3   /* a text that was decided comes back */
#define CMRES_RECONVERT 16 /* PACK_RECONVERT */
#define CMRES_ASK_HISTORY 17 /* PACK_ASK_HISTORY */
#define CMRES_STATUS_KEY 0x8100 /* + 0: a key of tKeyCode, or 0x100: of sKeyCode */
#define CMRES_AMET 0x8400       /* + the number of the table of the keys */
#define CMRES_GUIDE 0x8500      /* + the low half of the message: CManager::guide */
#define CMRES_CLIENT_FNO 0x86C0 /* + the function that the client has to do: FNO_CLIENT(n) */

/* _tagATOKCEPACKET::ax */
#define CMAX_ERROR 0xFFFF
#define CMAX_NO_KEY 0xFFFE /* CLIENTKEY_NONE: 0xFFFF is an error */
#define CMAX_ASK 0xFFFF /* as an argument: only give back the present value */

/* _tagATOKCEPACKET::charMode */
#define CHARMODE_DIRECT 0x0020 /* CManager::grphMode */
#define CHARMODE_ROMAJI 0x0100 /* the keys give letters, not kana */

/* _tagATOKCEPACKET::codeMode */
#define CMCODEMODE_SJIS 0
#define CMCODEMODE_JIS 1
#define CMCODEMODE_KUTEN 2

/* _tagATOKCEPACKET::kutouten */
#define KUTOUTENMODE_ON 0x0100 /* CManager::kutoMode */

/* _tagATOKCEPACKET::kohoFlags */
#define KOHOFLAG_RECONV_ORG 0x0001 /* the first candidate is the text that is converted again */
#define KOHOFLAG_COMPL 0x0002 /* CManager::complState */
#define KOHOFLAG_RECONV_NEW 0x0004 /* the list of a text that is converted again has just begun */
#define KOHOFLAG_SORT_CODE 0x0100 /* KOHOSORT_* */
#define KOHOFLAG_SORT_HEAD 0x0200
#define KOHOFLAG_SORT_TAIL 0x0400
#define KOHOFLAG_COMPLEMENT 0x1000 /* the candidates are from the history: RESULT_COMPLEMENT */
#define KOHOFLAG_REVERSE_UNDO 0x2000 /* the candidates are from the history: RESULT_REVERSE_UNDO */

/* CMCALL_UNITY_TYPE, bx: the characters that are always written with the same width. */
#define HYKTYPE_KANA 0
#define HYKTYPE_ALPHA 1
#define HYKTYPE_DIGIT 2

/* CMCALL_UNITY_TYPE, ax: the width of those characters. */
#define HYKTYPE_HAN 1
#define HYKTYPE_ZEN 2

/* CMCALL_UNITY_EXTRA, bx: what else follows the widths of CMCALL_UNITY_TYPE. */
#define HYKEXTRA_READING 0
#define HYKEXTRA_HYOKI 1
#define HYKEXTRA_ATO_HENKAN 2

/* CMCALL_UNITY_SYMBOLS, bx: the list of symbols, by the width that they are written with. */
#define HYKSYMBOL_HAN 0
#define HYKSYMBOL_ZEN 1

/* CMCALL_KOHO_ZEN_HAN, bx: the characters whose half-width and full-width forms are added to the candidates. */
#define ZNHN_KANA 0
#define ZNHN_ALPHA 1
#define ZNHN_DIGIT 2
#define ZNHN_SYMBOL 3

/* CMCALL_KOHO_ZEN_HAN, ax: the forms that are added. */
#define ZNHN_HAN 0x0001
#define ZNHN_ZEN 0x0002

/* The engine does not use the unk_ fields. */
struct _tagATOKCEPACKET {
	/* 0x000 */ unsigned short result; /* CMRES_* */
	/* 0x002 */ unsigned short key;
	/* CMKEY_MOUSE: as CManager::mouseEvent to mouseHalf */
	/* 0x004 */ unsigned short mouseEvent;
	/* 0x006 */ unsigned short mouseLine;
	/* 0x008 */ unsigned short mousePos;
	/* 0x00A */ unsigned short mouseHalf;
	/* 0x00C */ unsigned short outKey; /* the key, or the first character of the text that is decided */
	/* 0x00E */ unsigned short guide;  /* the message: the old one << 8 | the new one */
	/* 0x010 */ unsigned short clientReq; /* CMREQ_BEEP and KANALOCK_* */
	/* 0x012 */ unsigned short ch; /* UCS-2 */
	/* 0x014 */ unsigned short kohoNum;
	/* 0x016 */ unsigned short kohoCur;
	/* 0x018 */ unsigned char unk_18[0x16];
	/* 0x02E */ unsigned short decideKind; /* DECIDEKIND_* */
	/* 0x030 */ unsigned short decEnable; /* CConvertEngine::decEnable is not 0 */
	/* 0x032 */ unsigned short prevDecEnable; /* CConvertEngine::decEnable was not 0 before the call */
	/* 0x034 */ unsigned short complShortLen; /* CManager::complShortLen */
	/* 0x036 */ unsigned short shiftEijiOn; /* CManager::shiftEijiOn */
	/* 0x038 */ unsigned char unk_38[8];
	/* 0x040 */ unsigned short dispChanged;
	/* 0x042 */ unsigned short dispFlags; /* DISPFLAG_* */
	/* 0x044 */ unsigned short dispLen;
	/* 0x046 */ unsigned short yomiLen;
	/* 0x048 */ unsigned short bunsetuNum;
	/* 0x04A */ unsigned short cursor; /* in dispText */
	/* 0x04C */ unsigned short dispChangeTop; /* dispText has changed from here on */
	/* 0x04E */ unsigned short decideLen; /* the characters of the decided text */
	/* 0x050 */ unsigned short decideYomiLen; /* the characters of the reading of the decided text */
	/* 0x052 */ unsigned short decideNum; /* the phrases of the decided text */
	/* 0x054 */ unsigned short modeTextLen;
	/* 0x056 */ unsigned short sysTextLen;
	/* 0x058 */ unsigned short errKind; /* ERRKIND_MESSAGE, or 0 */
	/* 0x05A */ unsigned short errIcon; /* ERRICON_STOP, or 0 */
	/* The state of the session. */
	/* 0x05C */ unsigned short statusAndRotMode; /* CManager::status << 8 | ROTMODE_CLIENT_* */
	/* 0x05E */ unsigned short charMode; /* YOMI_* of the characters that are typed, and CHARMODE_* */
	/* 0x060 */ unsigned short henkanAndGakuMode; /* CConvertEngine::henkanMode << 8 | CManager::gakuMode */
	/* 0x062 */ unsigned short tkStateAndHanMode; /* CManager::tkState << 8 | CManager::hanMode */
	/* 0x064 */ unsigned short codeMode; /* CMCODEMODE_* */
	/* 0x066 */ unsigned short errTextLen;
	/* 0x068 */ unsigned short signOn; /* CManager::signOn */
	/* 0x06A */ unsigned short statusKeyKind; /* STATUSKEY_* */
	/* 0x06C */ unsigned short okuriMode;
	/* 0x06E */ unsigned short kutouten; /* KUTOUTEN_*, with KUTOUTENMODE_ON */
	/* 0x070 */ unsigned short unk_70[2];
	/* 0x074 */ unsigned short koteAndKanMode; /* CManager::koteMode << 8 | CConvertEngine::kanMode */
	/* 0x076 */ unsigned short fukugoAndKougoMode; /* CConvertEngine::fukugoKind << 8 | CConvertEngine::kougoMode */
	/* 0x078 */ unsigned short systemDicNo;
	/* 0x07A */ unsigned short activeDicNo;
	/* 0x07C */ unsigned short modeStateNo; /* CManager::GetAtModeStateNo() */
	/* 0x07E */ unsigned short kohoFlags; /* KOHOFLAG_* */
	/* 0x080 */ unsigned short *dispText;
	/* 0x084 */ unsigned short *dispAttr;
	/* 0x088 */ unsigned long *dispTextPos; /* where each phrase begins, and the end */
	/* 0x08C */ unsigned char *dispYomi;
	/* 0x090 */ unsigned char *dispYomiAttr;
	/* 0x094 */ unsigned long *dispYomiPos;
	/* 0x098 */ unsigned short *decideText;
	/* 0x09C */ unsigned long *decideTextPos; /* where each phrase begins, and the end */
	/* 0x0A0 */ unsigned char *decideYomi;
	/* 0x0A4 */ unsigned long *decideYomiPos;
	/* 0x0A8 */ unsigned short *decideAttr; /* for each phrase */
	/* The names of the modes, the system line and the error message, with their colors. */
	/* 0x0AC */ unsigned short *modeText;
	/* 0x0B0 */ unsigned short *modeAttr;
	/* 0x0B4 */ unsigned short *sysText;
	/* 0x0B8 */ unsigned short *sysAttr;
	/* 0x0BC */ unsigned short *errText;
	/* 0x0C0 */ struct SYSLINE *sysLine;
	/* 0x0C4 */ struct HTBL2 *bunsetu; /* CConvertEngine::bunsetu */
	/* 0x0C8 */ const unsigned short *cmntText; /* CCmntString: the comments */
	/* 0x0CC */ const short *cmntPos;
	/* 0x0D0 */ unsigned short *cmntGuideOn; /* CManager::cmntGuideOn and the fields after it */
	/* 0x0D4 */ struct HTBL *jikoho; /* CConvertEngine: the candidates */
	/* 0x0D8 */ unsigned short *jikohoText;
	/* 0x0DC */ struct HTBL2 *decideBunsetu; /* CConvertEngine: the phrases that are decided */
	/* 0x0E0 */ unsigned short *complWord; /* CManager::complWord */
	/* 0x0E4 */ void *unk_E4[5];
	/* 0x0F8 */ struct CConvertEngine *engine;
	/* 0x0FC */ struct CManager *manager;
	/* The arguments and the results of most calls. */
	/* 0x100 */ unsigned short ax;
	/* 0x102 */ unsigned short bx;
	/* 0x104 */ unsigned short cx;
	/* 0x106 */ unsigned short dx;
	/* 0x108 */ unsigned short ex;
	/* 0x10A */ unsigned short fx;
	/* CMCALL_CHECK_RECONVERT and CMCALL_DOCUMENT_FEED: the part of the text that is converted again. */
	/* 0x10C */ unsigned short rcnvHyokiPos; /* in characters */
	/* 0x10E */ unsigned short rcnvHyokiLen; /* in characters */
	/* 0x110 */ unsigned short rcnvNo; /* the first morpheme of the part */
	/* 0x112 */ unsigned short rcnvNum; /* the morphemes of the part */
	/* 0x114 */ unsigned short rcnvPrefixNo; /* the first morpheme before the part that is decided with it */
	/* 0x116 */ unsigned short rcnvSuffixEnd; /* the end of the words after the part: CManager::docFeedOn */
	/* 0x118 */ unsigned short rcnvDecLen; /* the characters of ptr6, the decided text */
	/* 0x11A */ unsigned short rcnvFeedLen; /* the characters of ptr7, the text that follows */
	/* 0x11C */ unsigned char unk_11C[4];
	/* 0x120 */ void *ptr1;
	/* 0x124 */ void *ptr2;
	/* 0x128 */ void *ptr3;
	/* 0x12C */ void *ptr4;
	/* 0x130 */ void *ptr5;
	/* 0x134 */ void *ptr6;
	/* 0x138 */ void *ptr7;
	/* 0x13C */ unsigned char unk_13C[0x24];
}; /* size = 0x160 */

#endif
