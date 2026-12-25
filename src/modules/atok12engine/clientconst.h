/*
 * Most of the constants that a client shares with the engine: the values of the settings (ATOKOPENPARM), and those of
 * the calls and of their results (_tagATOKCEPACKET). Only #define, for C too: src/ime/atok.c is a client.
 */

#ifndef ATOK12ENGINE_CLIENTCONST_H
#define ATOK12ENGINE_CLIENTCONST_H

/* The attributes of a character of the reading (yomi). */
#define YOMI_HIRAGANA 0x01
#define YOMI_KATAKANA 0x02
#define YOMI_ALPHA 0x04 /* write the letters that were typed */
#define YOMI_HAN 0x08   /* half-width */
#define YOMI_FIXED 0x10 /* typed as it is: not to be converted */
#define YOMI_DIRECT 0x20 /* the character itself was given, not the key of a letter or of a kana */
#define YOMI_TENKEY 0x40
#define YOMI_DIGIT 0x80
#define YOMI_MASK 0x1F
#define YOMI_FIXED_ALPHA (YOMI_FIXED | YOMI_ALPHA) /* a letter that stays as it is */

/*
 * _tagATOKCEPACKET::dispAttr: the colors of the text that is typed, those of syscolor.h. BUN is the phrase (bunsetu)
 * that is being converted, CUR the character with the cursor.
 */
#define DISPCOL_INPUT 0
#define DISPCOL_HENBUN 1
#define DISPCOL_HENKAN 2   /* the other phrases that are converted */
/* The phrase of HENBUN: up to the end that the user moves, showing its reading (INPUT_KOHO), or from the history. */
#define DISPCOL_MIHENBUN 3
#define DISPCOL_INPUT_CUR 5
#define DISPCOL_KOTEI 6 /* in the fixed mode (kotei) */
#define DISPCOL_KOTEI_CUR 7
#define DISPCOL_KOTEIBUN 8
#define DISPCOL_COMMENTBUN 9
#define DISPCOL_COMMENT 10

/* The modes of kana, one bit for each: CheckAttrKind(). */
#define CHARKIND_HIRAGANA 0x01
#define CHARKIND_KATAKANA 0x02
#define CHARKIND_ALPHA 0x04
#define CHARKIND_KATAKANA_HAN 0x08
#define CHARKIND_ALPHA_HAN 0x10
#define CHARKIND_ALL 0x1F

/* The attribute of the characters, for the client: setCharAttribute(). */
#define CHARATTR_HIRAGANA 1
#define CHARATTR_KATAKANA 2
#define CHARATTR_ALPHA 3
#define CHARATTR_KATAKANA_HAN 4
#define CHARATTR_ALPHA_HAN 5
#define CHARATTR_FIXED_HIRAGANA 6
#define CHARATTR_FIXED_KATAKANA 7
#define CHARATTR_FIXED_ALPHA 8
#define CHARATTR_FIXED_KATAKANA_HAN 9
#define CHARATTR_FIXED_ALPHA_HAN 10
#define CHARATTR_DIRECT 11 /* grphMode */
#define CHARATTR_DIRECT_HAN 12

/* CManager::rotMode: the kind of input. For the client 3 and 4 are the other way round: ROTMODE_CLIENT_*. */
#define ROTMODE_KANJI 1
#define ROTMODE_HANKAKU 2
#define ROTMODE_KIGOU 3
#define ROTMODE_CODE 4
#define ROTMODE_CLIENT_CODE 3
#define ROTMODE_CLIENT_KIGOU 4

/* CConvertEngine::henkanMode: what the conversion (henkan) makes of the reading */
#define HENKANMODE_BUNSETU 0 /* phrases, one after another */
#define HENKANMODE_FUKUGO 1  /* a compound word (fukugo) */
#define HENKANMODE_AUTO 2    /* phrases, while the user types */

/* CConvertEngine::fukugoKind */
#define FUKUGO_ALL 0
#define FUKUGO_JINMEI 1 /* the names of people (jinmei) */
#define FUKUGO_CHIMEI 2 /* the names of places (chimei) */

/* CConvertEngine::komagireMode */
#define KOMAGIRE_AUTO 0  /* only if the phrase is likely to go on; with 1, always */
#define KOMAGIRE_FORCE 2 /* for CManager::KomagireFuzokugo(): also if the phrase has taken some already */

/* CRomaKanaA::AddOldKutouten(): the signs of punctuation (kutouten) that are given, instead of those of the keys. */
#define KUTOUTEN_NAKAGURO 0x01 /* the dot in the middle, for '/' */
#define KUTOUTEN_KAGI 0x02     /* the brackets (kagikakko), for '[' and ']' */
#define KUTOUTEN_KUTEN 0x04    /* the full stop, for '.' */
#define KUTOUTEN_TOUTEN 0x08   /* the comma, for ',' */
#define KUTOUTEN_ALL 0x0F

/* CManager::kutoutenHenkanKinds, in the order of spkgtbl */
#define KUTOHENKAN_ALL 0x0F
#define KUTOHENKAN_KUTEN 0x01  /* the full stop */
#define KUTOHENKAN_TOUTEN 0x02 /* the comma */
#define KUTOHENKAN_QUESTION 0x04
#define KUTOHENKAN_EXCLAMATION 0x08

/* CManager::recKutoutenRules */
#define RECKUTO_ALL 0x0F
#define RECKUTO_KUTEN 0x01  /* the full stop */
#define RECKUTO_TOUTEN 0x02 /* the comma */
#define RECKUTO_NAKAGURO 0x04 /* the dot in the middle */
#define RECKUTO_CHOUON 0x08 /* the mark of a long vowel */

/* CConvertEngine::recRomajiRules: the errors in the letters that are corrected */
#define RECROMAJI_LONG 0x01 /* a long vowel with a kana too much, or without its "u" */
#define RECROMAJI_SMALL_TU 0x02 /* two small "tu" */
#define RECROMAJI_N 0x04 /* an "n" too much or too few */
#define RECROMAJI_ALL 0x07

/* CConvertEngine::recKanaRules: the errors that are corrected when the keys give kana */
#define RECKANA_DAKUTEN 0x01 /* the two marks, dakuten and handakuten */
#define RECKANA_TU 0x02 /* "tu" and its small form */
#define RECKANA_WA 0x04 /* "wa" and "wo" */
#define RECKANA_ALL 0x0F

/* CManager::romajiBackMode */
#define ROMAJIBACK_EIJI 2 /* also turns on the English words: CConvertEngine::eijiOn */

/* The size of the texts of the candidates, for CMCALL_KOHO_NO: CConvertEngine::jikohoText. */
#define JIKOHOTEXT_SIZE 2900

#define INPUT_MAX_DEFAULT 100 /* CManager::inputMax: also the most that the client can ask for */
#define INPUT_MAX_MIN 30 /* CManager::inputMaxOption: the least that the client can ask for */

/* CConvertEngine::atoHenkanKoho: the forms of the reading that are candidates too */
#define ATOKOHO_HIRAGANA 0x01
#define ATOKOHO_KATAKANA 0x02
#define ATOKOHO_ALPHA_ZEN 0x04
#define ATOKOHO_KATAKANA_HAN 0x08
#define ATOKOHO_ALPHA_HAN 0x10
#define ATOKOHO_ALL 0x1F

/* CConvertEngine::keyTopKoho: the same for the characters on the other face of the keys */
#define KEYTOPKOHO_HAN 0x01
#define KEYTOPKOHO_ZEN 0x02
#define KEYTOPKOHO_ALL 0x03

/* CConvertEngine::kouseiJyoshi */
#define KOUSEIJYOSHI_ALL 0x0F

/* CConvertEngine::kouseiBuntai (buntai = style) */
#define KOUSEIBUNTAI_NONE 0
#define KOUSEIBUNTAI_CHANGE 1 /* show where the style changes */
#define KOUSEIBUNTAI_KEITAI 2 /* show what is in the polite style (keitai) */
#define KOUSEIBUNTAI_JOUTAI 3 /* show what is in the plain style (joutai) */

/* CConvertEngine::kouseiRanuki */
#define KOUSEIRANUKI_NONE 0
#define KOUSEIRANUKI_SHOW 1
#define KOUSEIRANUKI_CORRECT 2

/* CConvertEngine::kouseiCode */
#define KOUSEICODE_USER_DEFINED 0x01 /* KIND_* of issonant.h */
#define KOUSEICODE_NOT_JIS 0x02
#define KOUSEICODE_NOT_SJIS 0x04
#define KOUSEICODE_ALL 0x07

#define DICSET_KOSU 10 /* the sets of dictionaries */

/* tagDICSETMODE::aiGaku: whether the words that go together (kyoki) are learnt. */
#define AIGAKU_NONE 0
#define AIGAKU_SURE 1 /* only if a known pair chose the word (CATSET_KYOKI), or two nouns with nothing between them */
#define AIGAKU_ALL 2

/* CManager::dispFlags: what has changed on the screen */
#define DISPFLAG_TEXT 0x0001 /* the text being typed */
#define DISPFLAG_ATTR 0x0002
#define DISPFLAG_CURSOR 0x0004
#define DISPFLAG_CURSOR_TAIL 0x0008 /* CManager::cursorTail */
#define DISPFLAG_DECIDE 0x0010 /* a text is decided */
#define DISPFLAG_NOTE 0x0040 /* the notes on the text */
#define DISPFLAG_ERROR 0x0080
#define DISPFLAG_MODE 0x0100
#define DISPFLAG_SYSLINE 0x0200
#define DISPFLAG_SYSLINE_GONE 0x0400 /* SYSLINE::gone */
/* These are only for the client, in _tagATOKCEPACKET. */
#define DISPFLAG_KOHO_OPEN 0x1000 /* the list of the candidates (GUIDE_KOHO) is to be shown */
#define DISPFLAG_KOHO_CLOSE 0x2000 /* the list of the candidates goes away */
#define DISPFLAG_KOHO_CHANGE 0x4000 /* the list of the candidates is another one */
#define DISPFLAG_STATE 0x8000 /* _tagATOKCEPACKET::modeStateNo */

/* CManager::guide */
#define GUIDE_NONE 0xFFFF
#define GUIDE_CODE 2
#define GUIDE_KIGOU 3
/* The client shows a window or a menu. */
#define GUIDE_APPEND_WORD 0x4000 /* the user adds a word to the dictionary */
#define GUIDE_DIC_FILE 0x4001    /* the user works on the files of the dictionaries */
#define GUIDE_MENU_MODE 0x4002   /* the menu of the modes of input */
#define GUIDE_DELETE_WORD 0x4003 /* the question of STATUS_DELETE_WORD, which the engine writes in the text itself */
/* These leave the previous message as it is: DspAddrSSub(). */
#define GUIDE_MENU 0x2000 /* all the menus together */
#define GUIDE_MENU_CONVERSION 0x2001
#define GUIDE_MENU_ROMAJI 0x2002
#define GUIDE_MENU_MOJI 0x2003
#define GUIDE_MENU_KOUGO 0x2004
#define GUIDE_MENU_KUTOTEN 0x2006
#define GUIDE_MENU_OKURIGANA 0x2008
#define GUIDE_MENU_CODE 0x2009
#define GUIDE_MENU_HAN 0x200A
#define GUIDE_MENU_COMPOSITION 0x200C
#define GUIDE_MENU_KOHO 0x200D
#define GUIDE_MENU_GUIDE 0x200E
#define GUIDE_MENU_DIC 0x2010
#define GUIDE_MENU_AMET 0x2011
#define GUIDE_MENU_OPERATION 0x2013
#define GUIDE_MENU_HELP 0x2014
#define GUIDE_MENU_REREAD 0x2015
#define GUIDE_KOHO 0x8000 /* the list of the candidates */
#define GUIDE_KOHO_ALL 0x8001 /* the list with all the candidates */
#define GUIDE_KOHO_AGAIN 0x8010 /* the same list again */
#define GUIDE_KOHO_END 0x8011 /* the list goes away, but the candidates stay */

/* The low half of _tagATOKCEPACKET::guide, for a message. */
#define GUIDE_BYTE(guide) (((guide) & 0xFF) | (guide) >> 8)

#endif
