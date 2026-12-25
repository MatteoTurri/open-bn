/*
 * The numbers of the functions of the input method: what a key does.
 */

#ifndef ATOK12ENGINE_FUNCNO_H
#define ATOK12ENGINE_FUNCNO_H

#define FNO_NONE -2 /* the key is not used */
#define FNO_CHAR -1 /* the key gives a character */

#define FNO_BACKSPACE 0
#define FNO_DELETE 1
#define FNO_RIGHT 2
#define FNO_LEFT 3
#define FNO_TAIL 4
#define FNO_HEAD 5
#define FNO_BUSYU 6 /* conversion by the radicals of the kanji (bushu) */
#define FNO_CONVERT_LIGHT 7
#define FNO_CONVERT 8
#define FNO_CONVERT_PREV 9
#define FNO_DECIDE_ONE 10 /* one phrase */
#define FNO_TO_ALPHA_HAN 11
#define FNO_TO_HIRAGANA 12
#define FNO_TO_KATAKANA 13
#define FNO_TO_KANA_HAN 14
#define FNO_TO_ALPHA_ZEN 15
#define FNO_MENU_DIC 16
#define FNO_CONVERT_DIC 17 /* with the dictionaries of set 1; the next ones up to 26 are those of the other sets */
#define FNO_DECIDE_PART 27
#define FNO_ALL_KOHO 28
#define FNO_DECIDE 29
#define FNO_ESCAPE 30
#define FNO_REVERSE_UNDO 31
#define FNO_UNDO 32
#define FNO_33 33 /* does nothing */
#define FNO_MENU 34
#define FNO_MENU_MOJI 35
#define FNO_MENU_KUTOTEN 36
/* The fixed mode (kotei): what is typed is not to be converted. */
#define FNO_SWITCH_FIXED 37       /* to the next form, among all of them */
#define FNO_SWITCH_FIXED_ALPHA 38 /* to the next form, among those of the letters */
#define FNO_SWITCH_FIXED_KANA 39  /* to the next form, among those of the kana */
#define FNO_SWITCH_KUTOTEN 40
#define FNO_FIXED_HIRAGANA 41 /* on, or off */
#define FNO_FIXED_KATAKANA 42
#define FNO_FIXED_KANA_HAN 43
#define FNO_FIXED_ALPHA_ZEN 44
#define FNO_FIXED_ALPHA_HAN 45
#define FNO_DIRECT 46      /* the letters stay letters among the kana (CManager::grphMode), on or off */
#define FNO_YOMI_ERROR 47  /* back to the reading, which has an error */
#define FNO_DECIDE_FIRST 48 /* only the first character: DECIDEPART_* */
#define FNO_DECIDE_LAST 49  /* only the last character: DECIDEPART_* */
#define FNO_CANCEL_BUNSETU 50 /* undoes the conversion of a phrase */
#define FNO_CANCEL_ALL 51     /* undoes the conversion of all the phrases */
#define FNO_LONGER 52         /* makes the phrase longer */
#define FNO_SHORTER 53
#define FNO_MOVE_BUNSETU 54 /* to the next phrase; then the previous, the last, the first: MOVEBUN_* */
#define FNO_DELETE_WORD 58
#define FNO_KOHO_PAGE_NEXT 62
#define FNO_KOHO_PAGE_PREV 63
#define FNO_SWITCH_WIDTH 64
#define FNO_APPEND_WORD 65
#define FNO_SWITCH_OKURIGANA 67
#define FNO_SWITCH_KANA_INPUT 68 /* the keys give kana, or letters */
#define FNO_SWITCH_CONVERSION 69
/* The mode of kana (CConvertEngine::kanMode). */
#define FNO_SWITCH_KANA 70 /* as FNO_SWITCH_FIXED */
#define FNO_SWITCH_KANA_ALPHA 71
#define FNO_SWITCH_KANA_KANA 72
#define FNO_KANA_HIRAGANA 73
#define FNO_KANA_KATAKANA 74
#define FNO_KANA_KANA_HAN 75
#define FNO_KANA_ALPHA_ZEN 76
#define FNO_KANA_ALPHA_HAN 77
#define FNO_DIC_FILE 78
#define FNO_SWITCH_KOUGO 79 /* the spoken language */
#define FNO_MENU_KOUGO 80
#define FNO_MENU_ROMAJI 81
#define FNO_MENU_CONVERSION 82
#define FNO_MENU_OKURIGANA 84
#define FNO_MENU_COMPOSITION 85
#define FNO_MENU_KOHO 86
#define FNO_SWITCH_KANJI_HAN 87 /* Japanese or half-width */
#define FNO_MENU_IM 88 /* the menu of the kinds of input (CManager::rotMode) */
#define FNO_KANJI 89   /* begins and ends the input of Japanese */
#define FNO_SWITCH_ROTMODE 90
#define FNO_MENU_OPERATION 92
#define FNO_MENU_REREAD 93
#define FNO_MENU_HAN 102
#define FNO_MENU_GUIDE 104
#define FNO_SWITCH_HAN 108

/* The input by code and the symbols. */
#define FNO_MENU_CODE 103
#define FNO_SWITCH_CODE 106
#define FNO_SYMBOL_DECIDE 109
#define FNO_SYMBOL_NEXT 110
#define FNO_SYMBOL_PREV 111
#define FNO_SYMBOL_PAGE_NEXT 112
#define FNO_SYMBOL_PAGE_PREV 113
#define FNO_SYMBOL_ROW_NEXT 114
#define FNO_SYMBOL_ROW_PREV 115
#define FNO_SYMBOL_FIRST 116
#define FNO_SYMBOL_GAIJI 117 /* the first character of the user */

/* The candidates and the reading. */
#define FNO_KOHO_NEXT_HINSI 118 /* to the next candidate of another part of speech */
#define FNO_KOHO_PREV_HINSI 119
#define FNO_FORM_NEXT 120 /* the next form of the reading (CManager::atHenKind), among all of them */
#define FNO_FORM_NEXT_ALPHA 121 /* the next form, among those of the letters */
#define FNO_FORM_NEXT_KANA 122  /* the next form, among those of the kana */
#define FNO_ROMAJI_RIGHT 123 /* where the letters are divided into kana */
#define FNO_ROMAJI_LEFT 124
#define FNO_READ_SWAP 127 /* the reading, as if the keys gave kana and not letters, or letters and not kana */
#define FNO_READ_KANA_TO_ALPHA 128
#define FNO_READ_ALPHA_TO_KANA 129
#define FNO_SWITCH_HIRA_KATA 130 /* to the next of the kinds in the name; the four after it do the same */
#define FNO_SWITCH_HIRA_KATA_ALPHA 131
#define FNO_SWITCH_HI_KA_ALPHA 132
#define FNO_SWITCH_HIRA_ALPHA 133
#define FNO_SWITCH_KATA_ALPHA 134
#define FNO_FIXED 135 /* the fixed mode, on or off */
#define FNO_KOHO_SORT_CODE 141 /* KOHOSORT_* */
#define FNO_KOHO_SORT_HEAD 142
#define FNO_KOHO_SORT_TAIL 143

#define FNO_AMET 144 /* the menu of the tables of the keys; the next ten are the tables */
#define FNO_COMPLEMENT 158 /* the word that the history completes */
#define FNO_RECONVERT 159
#define FNO_TO_KANJI 160
#define FNO_TO_HAN 161
#define FNO_TO_CODE 162
#define FNO_TO_KIGOU 163
#define FNO_KANALOCK_ON 165
#define FNO_KANALOCK_OFF 166
#define FNO_KANALOCK_SWITCH 167
#define FNO_KOHO_HEAD 169
#define FNO_KOHO_DECIDE 173
#define FNO_KOHO_ESCAPE 174
#define FNO_KOHO_TAIL 175
#define FNO_MENU_HELP 176

/* A function of the client: it gets CMRES_CLIENT_FNO + n. */
#define FNO_CLIENT(n) (176 + (n))

#define FNO_CANCEL 224
#define FNO_ENTER 225
#define FNO_KOHO_DIRECT 226 /* a digit chooses the candidate */
/* The first two give up the typed text. */
#define FNO_FLASH_ESCAPE 227 /* as FNO_ESCAPE for a text that is converted again (CManager::reconvOn) */
#define FNO_FLASH_DECIDE 228 /* FNO_DECIDE in STATUS_CONVERSION, without GUIDE_KOHO_ALL */
#define FNO_DECIDE_ANY 229 /* in the input by code and in the symbols: the decision of that state */
#define FNO_KOHO_OTHER 230
#define FNO_SOLO_SHIFT 231 /* the shift key alone */

/* What the client asks for with the mouse or with a call. */
#define FNO_MOUSE_FIRST 0x1000
#define FNO_MOUSE_MENU 0x1000 /* FNO_MENU_COMPOSITION */
#define FNO_MOUSE_CURSOR 0x1001
#define FNO_MOUSE_BUNSETU 0x1002
#define FNO_MOUSE_KUGIRI 0x1003
#define FNO_MOUSE_KUGIRI_CONVERT 0x1004 /* FNO_CONVERT, after FNO_MOUSE_KUGIRI */
#define FNO_MOUSE_CONVERT 0x1010        /* FNO_CONVERT */
/* These have no event in McEvCusTable. */
#define FNO_MOUSE_DECIDE_PART 0x1011
#define FNO_MOUSE_CANCEL_BUNSETU 0x1012
#define FNO_MOUSE_ESCAPE 0x1013

/* ATOKMAPMEM::fkeyState: the states in which a function works. */
#define FNGSTATE_INPUT 0x00000001 /* STATUS_INPUT; the next ones are those of STATUS_CONVERSION, by INPUT_* */
#define FNGSTATE_READING 0x00000002
#define FNGSTATE_CONVERTED 0x00000004
#define FNGSTATE_KOHO 0x00000008
#define FNGSTATE_KOHO_ALL 0x00000010 /* GUIDE_KOHO_ALL */
#define FNGSTATE_KUGIRI 0x00000020
#define FNGSTATE_HANKAKU 0x00004000
#define FNGSTATE_KIGOU 0x00008000
#define FNGSTATE_CODE 0x00010000
#define FNGSTATE_CODE_TYPED 0x00020000
#define FNGSTATE_KIGOU_CALLED 0x00040000
#define FNGSTATE_OFF 0x00100000
#define FNGSTATE_DELETE_WORD 0x00200000
/* ATOKMAPMEM::fkeyState: the kind of the function. */
#define FNGSTATE_CONTROL 0x10000000 /* it changes the kind of input: IctCtrlProc() */
#define FNGSTATE_AMET 0x20000000    /* a table of the keys */

#endif
