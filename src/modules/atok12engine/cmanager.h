/*
 * CManager: a session of the input method: its state, the keys, the text being typed and what the client is told.
 */

#ifndef ATOK12ENGINE_CMANAGER_H
#define ATOK12ENGINE_CMANAGER_H

#include "atokcepacket.h"
#include "cconvertengine.h"
#include "cromakana.h"

struct ATOKOPENPARM;
class CAbbrev;
class CAnalysis;
class CAtokDic;
class CCmntManager;
class CConvertEngine;
class CDecisionHistory;
struct HTBL2;

/* CManager::status */
#define STATUS_OFF 0
#define STATUS_INPUT 1      /* nothing is typed */
#define STATUS_CONVERSION 2 /* there is a reading */
#define STATUS_HANKAKU 3    /* half-width */
#define STATUS_CODE 4       /* input by code: nothing is typed */
#define STATUS_CODE_TYPED 5 /* input by code: some digits are typed */
#define STATUS_KIGOU 6      /* the choice of a symbol (kigou) */
#define STATUS_DELETE_WORD 7 /* the user deletes a word from the dictionary: TanDelProc() */
#define STATUS_KIGOU_CALLED 9 /* the choice of a symbol, called from another state */

/* CManager::inputState */
#define INPUT_NONE 0
#define INPUT_READING 1
#define INPUT_CONVERTED 2
#define INPUT_KOHO 3 /* the phrase shows its reading, which comes after the last candidate (koho) */
/* The phrase has a form that a key gives after the conversion (ato henkan): ATHEN_*. KANA is also for hiragana. */
#define INPUT_ATOHEN_KANA 4
#define INPUT_ATOHEN_ALPHA 5
#define INPUT_ATOHEN_HAN 6
#define INPUT_JIKOHO 7 /* the candidates of the phrase (jikoho) are shown in a list */
#define INPUT_KUGIRI 8 /* the user changes where the phrase ends */

#define MODETEXT_LEN 16
#define SYSTEXT_LEN 80

/* CManager::sysMsgOn, meseg(): the message stays until the next key */
#define SYSMSG_NEXT_KEY 0x8000

#define ERRKIND_MESSAGE 2
#define ERRICON_STOP 0x10 /* the icon of a message box */

#define CURSORTAIL_ON 0x8000 /* CManager::cursorTail */

/* CManager::tkState: the accent that waits for its letter */
#define TKSTATE_NONE 0
#define TKSTATE_ACUTE 1
#define TKSTATE_GRAVE 2
#define TKSTATE_CIRCUMFLEX 3
#define TKSTATE_UMLAUT 4
#define TKSTATE_THROUGH 0x80 /* the accents are switched off: the letters are typed as they are */

/* CManager::beepReq */
#define CMREQ_BEEP 1

/* CManager::rotMode: the kind of input. For the client 3 and 4 are the other way round: ROTMODE_CLIENT_*. */
#define ROTMODE_KANJI 1
#define ROTMODE_HANKAKU 2
#define ROTMODE_KIGOU 3
#define ROTMODE_CODE 4
#define ROTMODE_CLIENT_CODE 3
#define ROTMODE_CLIENT_KIGOU 4

/* CManager::codeMode */
#define CODEMODE_JIS 0
#define CODEMODE_SJIS 1
#define CODEMODE_KUTEN 2 /* row (ku) and cell (ten) */
#define CODEMODE_KOSU 3

/* CManager::hanMode */
#define HANMODE_NORMAL 0
#define HANMODE_PHONETIC 1
#define HANMODE_EUROPEAN 2 /* the accents of all the languages: SwtchHanProc() does not stop here */
#define HANMODE_GERMAN 3
#define HANMODE_FRENCH 4
#define HANMODE_KOSU 5

/* MoveBunProc(): the number of a phrase, or one of these */
#define MOVEBUN_NEXT 0x8000
#define MOVEBUN_PREV 0x8001
#define MOVEBUN_LAST 0x8002
#define MOVEBUN_FIRST 0x8003

/* CManager::extMl1 */
#define EXTML1_KIGOU 0x0C /* the client draws the symbols by itself, and there is no input by code */

/* CManager::extMl2 */
#define EXTML2_KOHO_RETURN 0x08 /* the list of the candidates (GUIDE_KOHO) comes back after GUIDE_DELETE_WORD */

/* CManager::extMl3 */
#define EXTML3_KOHO_GUIDE 0x01 /* the client shows the list of the candidates by itself: GUIDE_KOHO */
#define EXTML3_KOHO_ALL 0x02 /* the client shows all the candidates in a list */

/* CManager::packKind: what goes back to the client */
#define PACK_NONE 0
#define PACK_THROW 1  /* the key was not used */
#define PACK_DECIDE 2 /* a decided text */
#define PACK_UNDO 4   /* a decided text comes back */
#define PACK_DECIDE_PART 5 /* a decided text, while the rest is still being typed */
#define PACK_RECONVERT 16 /* the client is to give the text to convert again */
#define PACK_ASK_HISTORY 17 /* the client is to give its history of the words: CManager::resultKind */

/* CManager::guide */
#define GUIDE_NONE 0xFFFF
#define GUIDE_CODE 2
#define GUIDE_KIGOU 3
/* The client shows a window or a menu. */
#define GUIDE_APPEND_WORD 0x4000 /* the user adds a word to the dictionary */
#define GUIDE_DIC_FILE 0x4001    /* the user works on the files of the dictionaries */
#define GUIDE_MENU_MODE 0x4002   /* the menu of the modes of input */
#define GUIDE_DELETE_WORD 0x4003 /* the question of STATUS_DELETE_WORD */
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

/* CManager::kanaLockReq */
#define KANALOCK_ON 0x10
#define KANALOCK_OFF 0x20
#define KANALOCK_SWITCH 0x100 /* on if it is off, off if it is on */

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

/* CManager::undoState, reverseUndoState */
#define UNDO_NONE 0
#define UNDO_SAVED 1
#define UNDO_CALLED 2

/* CManager::kigouReturn: where the symbols were called from */
#define KIGOURETURN_NONE 0
#define KIGOURETURN_KANJI 1
#define KIGOURETURN_CODE 2

/* CManager::decideKind: what the client writes of the decided text in the history */
#define DECIDEKIND_SAME 0 /* the last text, which had come back, a cancelled reconversion, or the fixed mode */
#define DECIDEKIND_NEW 1
#define DECIDEKIND_HISTORY 3 /* its word comes from the history */

#define TOKANJI 0x8000 /* CManager::toKanji */

/* RomKanEx(), RkbufIns(): added to the number of letters. No other letter comes, so the last ones become kana too. */
#define ROMKAN_END 0x8000

/* CManager::decidePart: what the client gets of the text that is decided */
#define DECIDEPART_ALL 0
#define DECIDEPART_HEAD 1 /* the first character */
#define DECIDEPART_TAIL 2 /* the last character */

/* CManager::atHenKind, AtHenProc(): the form that a key gives to the reading, after the conversion (ato henkan) */
#define ATHEN_HIRAGANA 3
#define ATHEN_KATAKANA 4
#define ATHEN_ALPHA 5 /* the letters that were typed */
#define ATHEN_HAN 6   /* the present form in half-width */
#define ATHEN_HAN_ALPHA 7 /* ATHEN_ALPHA before ATHEN_HAN: nothing is shown yet */

/* CManager::kohoSort: the order of the list of the candidates */
#define KOHOSORT_NONE 0
#define KOHOSORT_CODE 1 /* by the code of their first character */
#define KOHOSORT_HEAD 2 /* first those that begin with the same character as the current one */
#define KOHOSORT_TAIL 3 /* first those that end with the same character as the current one */

/* CManager::complState: the word that the history completes, among the candidates */
#define COMPL_NONE 0
#define COMPL_FOUND 1 /* the history has one */
#define COMPL_SHOWN 2 /* the candidates are those of the history */

/* CnvReadAny(), ChangeReadProc(): the mode, which can also be READKEY_*. */
#define CHANGEREAD_CONVERT 0x1000 /* the text is converted again */
#define CHANGEREAD_KEEP 0x2000 /* the converted text stays, with another reading */

/* CManager::reconvKoho: the first candidate of a text that is converted again */
#define RECONVKOHO_NONE 0
#define RECONVKOHO_ORG 1 /* the text itself */
#define RECONVKOHO_OTHER 2

/* CManager::resultKind: what SetResultStcClass() goes on with */
#define RESULT_NONE 0
#define RESULT_COMPLEMENT 1
#define RESULT_REVERSE_UNDO 2
#define RESULT_CONVERSION 3
#define RESULT_CONVERSION_PREV 4
#define RESULT_ALL_KOHO 5
#define RESULT_CONVERSION_DIC 6

/* IsAlpNumSig(): the kinds of characters that it looks for */
#define ALPNUMSIG_ALPHA 0x0001
#define ALPNUMSIG_DIGIT 0x0002
#define ALPNUMSIG_SIGN 0x0004
#define ALPNUMSIG_ALL (ALPNUMSIG_ALPHA | ALPNUMSIG_DIGIT | ALPNUMSIG_SIGN)

/* The modes of kana, one bit for each: CheckAttrKind(). */
#define CHARKIND_HIRAGANA 0x01
#define CHARKIND_KATAKANA 0x02
#define CHARKIND_ALPHA 0x04
#define CHARKIND_KATAKANA_HAN 0x08
#define CHARKIND_ALPHA_HAN 0x10
#define CHARKIND_ALL 0x1F

/* CManager::romajiBackMode */
#define ROMAJIBACK_EIJI 2 /* also turns on the English words: CConvertEngine::eijiOn */

#define INPUT_MAX_DEFAULT 100 /* CManager::inputMax: also the most that the client can ask for */

/* The tables of the keys (AMET): CManager::ametOn. */
#define AMET_MAX 10

#define FKEY_KOSU 264

/* CManager::sKeyCode, tKeyCode */
#define CLIENTKEY_MAX 4
#define CLIENTKEY_NONE 0xFFFF

/* CManager::statusKeyKind: the table that has the key, or 0 */
#define STATUSKEY_T 1
#define STATUSKEY_S 2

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

/* CManager::cursorFlags */
#define CURSORFLAG_COLUMN 0x0002 /* the cursor after the text has a column of its own */

#define CMNTMARK_MAX 7

/* CManager::setALchkCX(), setAXchkCX(): added to `range`, the value changes only if chkstatus() is not 1 (no text). */
#define SETRANGE_IDLE 0x0100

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

/* GetExpectInputModeKanaState(): whether the mode takes kana from the keyboard; ANY = the kana lock does not matter */
#define KANASTATE_NO 0
#define KANASTATE_YES 1
#define KANASTATE_ANY 2

/* The part of the table of the keys that is for a state (FngStateBitToFkeyIndexTbl). */
struct FKEYINDEX {
	unsigned short start;
	unsigned short end;
};

#define FKEYASSIGN_KEY_MAX 4

/* The keys of a function. */
struct FKEYASSIGN {
	unsigned short key[FKEYASSIGN_KEY_MAX]; /* KEYCODE_* */
	unsigned short fno; /* FNO_* */
};

#define FKEYINDEX_MAX 16
#define FKEYASSIGN_MAX 800
#define VFKEYASSIGN_MAX 32
#define VFKEYASSIGN_KOSU 2 /* how many are in use */

/* The code of a key: VKEY_* or a character, with these bits. */
#define KEYCODE_MASK 0x01FF
#define KEYCODE_VKEY 0x0100 /* it is one of VKEY_* */
#define KEYCODE_TENKEY 0x0200 /* a key of the ten-key pad */
#define KEYCODE_FNO 0x0300 /* not a key: the function (FNO_*) itself */
#define KEYCODE_SHIFT 0x0400
#define KEYCODE_CONTROL 0x1000
#define KEYCODE_SIGN 0x0A00 /* the low byte is an accent (TKSTATE_*), or the number of a phonetic sign */
#define KEYCODE_ALT 0x2000
#define KEYCODE_CAPS 0x4000

#define KEYCODE_DECIDE 0x031D /* KEYCODE_FNO with FNO_DECIDE */
#define VKEY_BACKSPACE 0x0108
#define VKEY_F1 0x0121
#define VKEY_151 0x0151 /* a key that works in the same way with Shift: MajorCtrlProc() */
#define VKEY_UP 0x0165
#define VKEY_LEFT 0x0166
#define VKEY_RIGHT 0x0167
#define VKEY_DOWN 0x0168
#define VKEY_ACCENT 0x016A /* the keys of the accents: CManager::GetTKcode() */
#define VKEY_ACCENT_2 0x016B

#define FUNCTIONKEY_KOSU 15

/* What a key of the characters gives, in letters and in kana. */
struct KEYTOP {
	unsigned char alpha;
	unsigned char shiftAlpha;
	unsigned char kana;
	unsigned char shiftKana;
};

/* The rows of ATOKMAPMEM::tuduri: the capital letters, ae, and the phonetic signs by their code in their font. */
#define TUDURI_A 0
#define TUDURI_I 1
#define TUDURI_U 2
#define TUDURI_E 3
#define TUDURI_O 4
#define TUDURI_AE 5
#define TUDURI_SIGN_BB 6
#define TUDURI_SIGN_A4 7
#define TUDURI_SIGN_B4 8
#define TUDURI_SIGN_A7 9
#define TUDURI_SIGN_AB 10
#define TUDURI_SIGN_B0 11
#define TUDURI_KOSU 12
/* The columns of ATOKMAPMEM::tuduri: the accents from TKSTATE_ACUTE to TKSTATE_UMLAUT. 0 = there is no such letter. */
#define TUDURI_ACCENT_KOSU 4

#define KEYTOP_COMMON_KOSU 30 /* the keys that are the same on all the keyboards */
#define KEYTOP_OWN_KOSU 26    /* the keys that change from one keyboard to another */
#define KEYTOP_KOSU (KEYTOP_COMMON_KOSU + KEYTOP_OWN_KOSU)
#define KEYTOP_NONE 0xFF

/*
 * The tables of a session. They are made to be shared by all the sessions of a user, but there is no shared memory
 * here: each one has its own. Nothing uses the unk_ fields.
 */
struct ATOKMAPMEM {
	unsigned short useCount;
	FKEYINDEX fkeyIndex[FKEYINDEX_MAX];
	FKEYASSIGN fkeyAssign[FKEYASSIGN_MAX];
	FKEYASSIGN fkeyAssignVertical[FKEYASSIGN_MAX]; /* with the arrows turned, for a text from top to bottom */
	FKEYASSIGN vfkeyAssign[VFKEYASSIGN_MAX]; /* the keys that are the same in all the states */
	unsigned long fkeyState[256]; /* where each function (FNO_*) works: FNGSTATE_* */
	/* The function of F1 to F15 in each state: alone, with Shift, with Control and with both. */
	unsigned short functionKeyNo[13][4][FUNCTIONKEY_KOSU];
	/* Spelling (tuduri), the letters with an accent: GetTKcode(). */
	unsigned short tuduri[TUDURI_KOSU][TUDURI_ACCENT_KOSU];
	unsigned char unk_4A7C[2];
	KEYTOP keyTop[KEYTOP_KOSU];
	tag_RomaKanaInfo romaKana;
	unsigned char kutouten; /* KUTOUTEN_* of cromakana.h */
	unsigned char unk_6F49[0x8B];
	int romajiOnly; /* no input by kana */
};

#define SYSLINE_ITEM_MAX 10

/* The system line, for a client that draws it. The engine does not use unk_C and unk_30. */
struct SYSLINE {
	/* 0x000 */ unsigned long shown; /* the kinds that are new */
	/* 0x004 */ unsigned long gone;  /* the kinds that are no longer there */
	/* 0x008 */ unsigned long kinds; /* the kinds that are there: SYSGUIDE_* */
	/* 0x00C */ unsigned char unk_C[4];
	/* 0x010 */ unsigned long guideKind;
	/* 0x014 */ unsigned long guideFlags;
	/* 0x018 */ unsigned long prevGuideKind;
	/* 0x01C */ unsigned long prevGuideFlags;
	/* 0x020 */ int itemNum;
	/* 0x024 */ int itemCur;
	/* 0x028 */ int noteKind; /* SYSNOTE_* */
	/* 0x02C */ int unk_2C;   /* 1 with SYSNOTE_TYPED_CODE, 2 with SYSNOTE_KIGOU_CODE, or 0; never read */
	/* 0x030 */ unsigned char unk_30[0x10];
	/* 0x040 */ int itemPos[SYSLINE_ITEM_MAX + 1]; /* where the items begin in items */
	/* 0x06C */ unsigned short items[SYSTEXT_LEN + 1];
	/* 0x10E */ unsigned short note[SYSTEXT_LEN + 1]; /* what goes with the items */
}; /* size = 0x1B0 */

/* SYSLINE::guideKind, and the bits of kinds */
#define SYSGUIDE_CODE 0x0001
#define SYSGUIDE_KIGOU 0x0002
#define SYSGUIDE_KOHO 0x0004
#define SYSGUIDE_ERROR 0x0008
#define SYSGUIDE_NOTE 0x0100

/* SYSLINE::guideFlags */
#define SYSGUIDEFLAG_INPUT 0x10000000 /* what the user types or chooses from */
#define SYSGUIDEFLAG_ERROR 0x40000000
#define SYSGUIDEFLAG_NOTE 0x80000000 /* it stays beside the next one */

#define SYSNOTE_NONE 0
#define SYSNOTE_TYPED_CODE 2
#define SYSNOTE_KIGOU_CODE 3

/* The messages of PostSepErrMesEvent() and CallSepErrMesEvent(): their place in ErrMesBuf. */
#define SEPERR_NONE 0
#define SEPERR_DIC_NOT_FOUND 1
#define SEPERR_NOT_DIC 2
#define SEPERR_CANNOT_OPEN 3
#define SEPERR_NO_DIC 4 /* no dictionary is set */
#define SEPERR_WRITE_PROTECT 10
#define SEPERR_DRIVE_NOT_READY 11
#define SEPERR_BAD_YOMI 17
#define SEPERR_CANNOT_DELETE 18
#define SEPERR_NO_MEMORY 19
/* The text that the client has selected cannot be converted again. */
#define SEPERR_RCNV_TOO_LONG 20
#define SEPERR_RCNV_BAD_CHAR 21 /* a character of its reading is unknown */
#define SEPERR_RCNV_NO_YOMI 22  /* there is no reading */

/*
 * A session: a user of the input method and the text being typed. AtokCreateSession() makes it and
 * AtokCommunicate() (atokengineattach.cpp) gives it the calls. Where the functions are, by what they do:
 * - The calls of the client: atok_int() (atokint.cpp) does what comes before and after each one, and puts the state of
 *   the screen in the packet; MajorCtrlProc() (majorctrlproc.cpp) turns the input on and off, and InputInt()
 *   (inputint.cpp) goes to the function of the call. The settings are in
 *   setalchkcx.cpp, settkeycode.cpp, dicopen.cpp and kanjion.cpp.
 * - A key: TransProc() (transproc.cpp) looks first for a change of the kind of input (transinputctrl.cpp,
 *   kanonkeyproc.cpp). The input of kanji goes on in KanmTransProc() (kanmtransproc.cpp) and KanTransMain()
 *   (kantransmain.cpp), the input by code and the symbols in CodmTransProc() (codmint.cpp). The function of a key
 *   (FNO_*) is found by KeyToFno() in the tables that fkval.cpp searches, and JmpKanTable() calls its method: both
 *   are in kantransmain.cpp.
 * - The functions of the keys: editinitproc.cpp, curtailproc.cpp, decisiononeproc.cpp, swtchkoteallproc.cpp (the
 *   modes), tangproc.cpp (the menus), tandelchkstart.cpp (to delete a word) and kanmousemain.cpp (the mouse).
 * - The reading: MojiProc() (mojiproc.cpp) takes a character, RkbufIns() (sepamaincall.cpp) makes the letters kana,
 *   with the table of cromakana.cpp. The buffers are in onshort.cpp and bstsift.cpp. The letters with an accent of
 *   the half-width mode are in chktkope.cpp.
 * - The conversion: HenProc() (mojiproc.cpp) calls the analysis with LoopStc() (sepamaincall.cpp); the comment of
 *   CAnalysis::sepamain() says how that works. The candidates are in cnvreadaork.cpp, the decision, the undo and what
 *   is learnt in kakuteiall.cpp. A text of the document that is converted again comes from checkreconvertstring.cpp.
 * - The screen: SysDisp() (sysdisp.cpp) makes the text for the client, sysclr.cpp the system line, modmsg.cpp the names
 *   of the modes, postseperrmesevent.cpp the error messages.
 */
class CManager {
public:
	void _codeInProc();
	void codeInProc();
	int codeInTrans();
	unsigned short CodeTextToBin();
	unsigned short codeInCheck(unsigned short, unsigned short *);
	int codeInStock();
	void codeInDisp();
	void codeInTransDisp();

	void CodmInt(_tagATOKCEPACKET *);
	void CodmTransProc(_tagATOKCEPACKET *);
	int CodmReadPack(_tagATOKCEPACKET *);
	void CodmWritePack(_tagATOKCEPACKET *);
	void writePack01_cod(_tagATOKCEPACKET *);
	void writePack02_cod(_tagATOKCEPACKET *);
	void writePack03_cod(_tagATOKCEPACKET *);

	void CodmTransMain();
	void CodTransM();
	void status4proc(short);
	void status5proc(short);
	void status6proc(short);
	void status9proc(short);
	void ChngRot1FromKigou();
	void CodmNopProc();
	void CodmNullproc();
	void CodmPreStatusProc();
	short CodmStateCmnProc(short);
	short CodmCodeModeProc(short);
	short CodmKeyToFno(short);
	unsigned long CodmGetFngStateBit();
	void CodKanjiInputProc();

	void CodmStart(short);
	void CodmEnd(short);
	int CodmStatSence(short);

	void kigouProc();
	void KgPageJmp(short);
	void KgKutenJmp(short);
	void kginidsp();
	void kigouinit();
	void kginicmn();
	void kigouDsp();
	void kgcoddsp();
	void CodeModeDsp();
	void kgocur();
	void KgBufSet(unsigned short *, short);
	void kgdimset(short);
	unsigned short kgchk(unsigned short, short);
	void CodeNoDispGet_w(unsigned short, unsigned short *);
	unsigned short HoseiCodeKutnPrv(unsigned short);

	unsigned short mconve(unsigned short);
	unsigned short jissft(unsigned short);
	unsigned short sftkuten(unsigned short);
	unsigned short kutensft(unsigned short);
	unsigned short j2kuten(unsigned short);
	unsigned short kuten2j(unsigned short);
	short SftJisLowChk(unsigned char);
	unsigned short GetCodeSftNo(unsigned short, short);
	unsigned short GetNoSftJis(unsigned short);
	short checkKuten(unsigned short);
	short checkSft(unsigned short, unsigned short *);
	short checkJis(unsigned short);
	short checkKtn(unsigned short);
	unsigned short YukoCode(short, unsigned short);
	unsigned short YukoKuten(unsigned short);
	unsigned short YukoKuten20(unsigned short);
	unsigned short YukoSft(unsigned short);
	unsigned short YukoJis(unsigned short);
	unsigned short YukoKutnCode(unsigned short);
	unsigned short HoseiCode(short, unsigned short);
	unsigned short HoseiCodeNext(unsigned short);
	unsigned short HoseiCodePrv(unsigned short);

	void SwtchCodeProc();
	void codemodexc();

	void KanjiOn(_tagATOKCEPACKET *);
	void KanjiOff(_tagATOKCEPACKET *);
	void getRotModeEX(_tagATOKCEPACKET *, unsigned short);
	void setRotMode(_tagATOKCEPACKET *, unsigned short);
	void setRotModeF(_tagATOKCEPACKET *, unsigned short);
	void setCharAttribute(_tagATOKCEPACKET *, unsigned short);
	short GetNowAttribute();
	void GrphinpAutoClear();
	void setKanMode(_tagATOKCEPACKET *, unsigned short);
	void sethenMode(_tagATOKCEPACKET *, unsigned short);
	void atokFlash();
	void dspSysLine();
	void setUndoClear();
	void undoclr();
	void rundoclr();
	void statSence(_tagATOKCEPACKET *);
	void UndoCmdProc();
	void reDispProc();
	void GetKanalockReq(_tagATOKCEPACKET *);
	void KanFlash();
	void Flash();
	int chkstatus();
	int IsRotModeNeutral();
	void setKanDsp(_tagATOKCEPACKET *, unsigned short);
	void setkoteMode(_tagATOKCEPACKET *, unsigned short);
	void setGrphMode(_tagATOKCEPACKET *, unsigned short);
	void SetResultStcClass(_tagATOKCEPACKET *, unsigned short);
	void SetErrorMessageString(_tagATOKCEPACKET *, unsigned short);
	void SetKigoNoExtMlData(_tagATOKCEPACKET *, unsigned short);
	void SetKigoCodeNoExtMlData(_tagATOKCEPACKET *, unsigned short);
	void SetKohoNoExtMlData(_tagATOKCEPACKET *, unsigned short);
	void SetFileNoExtMlData(_tagATOKCEPACKET *, unsigned short);
	void SetAmetNoExtMlData(_tagATOKCEPACKET *, unsigned short);
	void GetExtMlDataKoho(_tagATOKCEPACKET *, unsigned short, short);
	void GetWordInfMlData(_tagATOKCEPACKET *);
	void GetSepClauseInfo(_tagATOKCEPACKET *);

	unsigned short setALchkCX(unsigned short value, unsigned short range, unsigned char *now,
	    _tagATOKCEPACKET *packet);
	unsigned short setAXchkCX(unsigned short value, unsigned short range, short *now, _tagATOKCEPACKET *packet);
	void setcodeMode(_tagATOKCEPACKET *, unsigned short);
	void setSPCS(_tagATOKCEPACKET *, unsigned short);
	void setHanMode(_tagATOKCEPACKET *, unsigned short);
	void setHanModeF(_tagATOKCEPACKET *, unsigned short);
	void setSpaceFnc(_tagATOKCEPACKET *, unsigned short);
	void setRmRcvMode(_tagATOKCEPACKET *, unsigned short);
	void setPreReadSw(_tagATOKCEPACKET *, unsigned short);
	void setKAutoSw(_tagATOKCEPACKET *, unsigned short);
	void setKohoSw1(_tagATOKCEPACKET *, unsigned short);
	void setKohoSw2(_tagATOKCEPACKET *, unsigned short);
	void setErrMesSw(_tagATOKCEPACKET *, unsigned short);
	void setErrBeepSw(_tagATOKCEPACKET *, unsigned short);
	void setAutoRecMode(_tagATOKCEPACKET *, unsigned short);
	void setAutoRecType1(_tagATOKCEPACKET *, unsigned short);
	void setAutoRecType2(_tagATOKCEPACKET *, unsigned short);
	void setAutoRecType3(_tagATOKCEPACKET *, unsigned short);
	void setProofMode(_tagATOKCEPACKET *, unsigned short);
	void setProofJoshiKind(_tagATOKCEPACKET *, unsigned short);
	void setProofRanukiKind(_tagATOKCEPACKET *, unsigned short);
	void setProofBuntaiKind(_tagATOKCEPACKET *, unsigned short);
	void setProofSyuusyokuKind(_tagATOKCEPACKET *, unsigned short);
	void setProofUkemiKind(_tagATOKCEPACKET *, unsigned short);
	void setProofCommentPosMode(_tagATOKCEPACKET *, unsigned short);
	void setKutoutenTransMode(_tagATOKCEPACKET *, unsigned short);
	void setKutoutenTransKind(_tagATOKCEPACKET *, unsigned short);
	void setWideScopeTransMode(_tagATOKCEPACKET *, unsigned short);
	void setKougotaiTransMode(_tagATOKCEPACKET *, unsigned short);
	void setFukugougoTransKind(_tagATOKCEPACKET *, unsigned short);
	void setTenKeyInputMode(_tagATOKCEPACKET *, unsigned short);
	void setAutoKanaLock(_tagATOKCEPACKET *, unsigned short);
	void setSpaceResultMode(_tagATOKCEPACKET *, unsigned short);
	void setKoteiResultMode(_tagATOKCEPACKET *, unsigned short);
	void setProofHiteiKind(_tagATOKCEPACKET *, unsigned short);
	void setWordCommentMode(_tagATOKCEPACKET *, unsigned short);
	void setBunmyakuTransMode(_tagATOKCEPACKET *, unsigned short);
	void setKomagireTransMode(_tagATOKCEPACKET *, unsigned short);
	void setKakkoTransMode(_tagATOKCEPACKET *, unsigned short);
	void setAutoKanaLockSub(_tagATOKCEPACKET *, unsigned short);
	void setAutoKanaLockHanMode(_tagATOKCEPACKET *, unsigned short);
	void setProofGoyouKind(_tagATOKCEPACKET *, unsigned short);
	void setProofSyouhyouKind(_tagATOKCEPACKET *, unsigned short);
	void setProofKouseiKanaKind(_tagATOKCEPACKET *, unsigned short);
	void setProofKouseiCharCodeKind(_tagATOKCEPACKET *, unsigned short);
	void setRomanShiftAutoEijiMode(_tagATOKCEPACKET *, unsigned short);
	void setRomanEijiReadMode(_tagATOKCEPACKET *, unsigned short);
	void setKohoAbbrebAddMode(_tagATOKCEPACKET *, unsigned short);
	void setKohoAthenAddMode(_tagATOKCEPACKET *, unsigned short);
	void setKohoKeyrvsAddMode(_tagATOKCEPACKET *, unsigned short);
	void setSijiSyououMode(_tagATOKCEPACKET *, unsigned short);
	void setkutoMode(_tagATOKCEPACKET *, unsigned short);
	void setkutoData(_tagATOKCEPACKET *, unsigned short);
	void setVerticalMode(_tagATOKCEPACKET *, unsigned short);
	void setAMETExecType(_tagATOKCEPACKET *, unsigned short);
	void setProofCommentMarkStr(_tagATOKCEPACKET *, unsigned short);
	void setProofCommentIndxMarkStr(_tagATOKCEPACKET *, unsigned short);
	void setRomaTypeM(_tagATOKCEPACKET *, unsigned short);
	void setKohoZnhnAddMode(_tagATOKCEPACKET *, unsigned short);
	void setInifileRefrect(_tagATOKCEPACKET *, unsigned short);

	void DICopen(_tagATOKCEPACKET *);
	void DICmake(_tagATOKCEPACKET *, unsigned short);
	int DicInit(unsigned short *userName, unsigned short *hostName);
	void DisableSharedMem(_tagATOKCEPACKET *);
	void Process16Report(_tagATOKCEPACKET *);
	void DICclose(_tagATOKCEPACKET *);
	void setDICSharedMode(_tagATOKCEPACKET *, unsigned short);
	void setSysDFileNo(_tagATOKCEPACKET *, unsigned short);
	void getActDFileNo(_tagATOKCEPACKET *);
	void setFilename(_tagATOKCEPACKET *, unsigned short);
	void getFileTitle(_tagATOKCEPACKET *);
	void getFileToTitle(_tagATOKCEPACKET *);
	void setFileUserTitle(_tagATOKCEPACKET *, unsigned short);
	void setgakuMode(_tagATOKCEPACKET *, unsigned short);
	void setGakuFile(_tagATOKCEPACKET *, unsigned short);
	void setJappMode(_tagATOKCEPACKET *, unsigned short);
	void setCatLearnSw(_tagATOKCEPACKET *, unsigned short);
	void setEijiRegType(_tagATOKCEPACKET *, unsigned short);
	void setOkuriMode(_tagATOKCEPACKET *, unsigned short);
	void setZenkakuCodeRule(_tagATOKCEPACKET *, unsigned short);
	void setZnhnHykMode(_tagATOKCEPACKET *, unsigned short);
	void setZnhnHykType(_tagATOKCEPACKET *, unsigned short);
	void setZnhnHykKgoStr(_tagATOKCEPACKET *, unsigned short);
	void setZnhnHykExtraflg(_tagATOKCEPACKET *, unsigned short);
	void getTanHinNum(_tagATOKCEPACKET *);
	void getTanHinSet(_tagATOKCEPACKET *);
	void TanToroku(_tagATOKCEPACKET *);
	void TanDelete(_tagATOKCEPACKET *);
	void TanTorokuEx(_tagATOKCEPACKET *, unsigned short);
	void TanDeleteEx(_tagATOKCEPACKET *, unsigned short);
	void CheckDicFileName(_tagATOKCEPACKET *);
	void CheckDicSetValid(_tagATOKCEPACKET *, unsigned short);
	int DicFileOpen();
	int DicFileClose();
	int DicFileCloseLite();
	short getDicNoMax();
	short getSystemDicNo();
	short getActiveDicNo();
	short setActiveDicNo(short no);
	short getDicGakuMode(short no);
	short setDicGakuMode(short no, short mode);
	int getOkriValMax();
	short getOkriMode();
	short setOkriMode(short mode);
	int CheckActiveDicContent();

	void setTkeycode(_tagATOKCEPACKET *, unsigned short);
	void setSkeycode(_tagATOKCEPACKET *, unsigned short);
	void setSkeycode01(_tagATOKCEPACKET *packet, unsigned short ask, short *keys);
	void CodeFlgSet();
	void imValid(_tagATOKCEPACKET *, unsigned short);
	void fkeyValid(_tagATOKCEPACKET *, unsigned short);
	void GetAAJFromFkey(_tagATOKCEPACKET *, unsigned short);
	void GetMaybeAAJFromFkey(_tagATOKCEPACKET *, unsigned short);
	void GetKanjiKeyAllTbl(_tagATOKCEPACKET *);
	void IsEnableStateFkey(_tagATOKCEPACKET *, unsigned short);
	void ReadToZenStrConvert(_tagATOKCEPACKET *, unsigned short);
	void ReadToHanStrConvert(_tagATOKCEPACKET *, unsigned short);
	void StrToZenStrConvert(_tagATOKCEPACKET *, unsigned short);
	void StrToHanStrConvert(_tagATOKCEPACKET *, unsigned short);
	void StrToZenHanStrConvert(_tagATOKCEPACKET *, unsigned short);
	void StrToReadConvert(_tagATOKCEPACKET *, unsigned short);
	void StrToCapsConvert(_tagATOKCEPACKET *, unsigned short);
	void CheckCodeStr(_tagATOKCEPACKET *, unsigned short);
	void SusiConvr(_tagATOKCEPACKET *, unsigned short);
	void SetApExtMlXchgType1(_tagATOKCEPACKET *, unsigned short);
	void SetApExtMlXchgType2(_tagATOKCEPACKET *, unsigned short);
	void SetApExtMlXchgType3(_tagATOKCEPACKET *, unsigned short);
	void SetExtMlXchgType00(_tagATOKCEPACKET *packet, unsigned short value, unsigned short *type,
	    unsigned short mask);
	void SetCsrData(_tagATOKCEPACKET *, unsigned short);

	void JSAplOn(_tagATOKCEPACKET *, short);
	void JSAplOff(_tagATOKCEPACKET *, short);

	short InputInt(unsigned short no, _tagATOKCEPACKET *);
	void InputInt2(unsigned short no, _tagATOKCEPACKET *);
	void IctPreProc();
	void IctAfterProc();

	void TransProc(_tagATOKCEPACKET *);
	void IctOffTrans(_tagATOKCEPACKET *);
	void TransProcCheck(_tagATOKCEPACKET *);
	short IsFncKey(short key, _tagATOKCEPACKET *);

	int TransInputCtrl(_tagATOKCEPACKET *);
	short IctCtrlProc(short no, _tagATOKCEPACKET *);
	short IctCtrlKeyToFno(short key, _tagATOKCEPACKET *);
	unsigned long IctCtrlGetState();
	int IctOffTransMain(short key, _tagATOKCEPACKET *);

	void ReTransCompA(_tagATOKCEPACKET *packet, unsigned short kind);
	void ReTransCompW(_tagATOKCEPACKET *packet, unsigned short kind);
	short SetReadString(short len, unsigned char *str);
	short SetStrAlphabet(short len, unsigned char *str, unsigned char attr);
	short SetStrKana(short len, unsigned char *str, unsigned char attr);
	short SetCompString(short len, unsigned char *str);
	short SetStrMention(short len, unsigned char *str, unsigned char attr);
	void SetOneChar(unsigned char c, unsigned char attr, unsigned short no);
	int InsKana(unsigned char *yomi, unsigned char *attr, unsigned short len, unsigned char *romaji,
	    unsigned char *newPos, unsigned short romajiNum);
	short ChgReadAtr(short len, unsigned char *attr);
	short ChgCompAtr(short len, unsigned char *attr);
	short SearchBuf_sh(short num, short *buf, short value);
	short ChkAtrbufSet(short len, unsigned char *attr, int kind);
	void SetUniTypeAttr(short len, unsigned char *attr, short *sizeW, unsigned char *attrW);
	short ChgReadCls(short len, int *clause);
	short ChgCompCls(short len, int *clause);
	void RemakeClsInfo(int *clause);

	/*
	 * The application gives a part of its text to convert again (reconvert): hyoki and its reading, yomi, in
	 * morphemes (syuta). hyokiPos and yomiPos: where each one begins, and the end of the last one; hinsi: MRPHIN_*.
	 */
	void CheckReConvertString(_tagATOKCEPACKET *packet, unsigned short exact);
	int SetDocFeedSfixInfo(int first, int last, unsigned char *yomi, unsigned short *hyoki, long *yomiPos,
	    long *hyokiPos, short *hinsi, int bunNo, int *end);
	void SetCompositionFromSyuta(int first, int last, unsigned char *yomi, unsigned short *hyoki, long *yomiPos,
	    long *hyokiPos);
	int GetRcnvEposLight(int first, int last, long *hyokiPos, long *yomiPos, short *hinsi);
	/* The nearest word that stands alone (jiritugo): 1 if there is one after `no`, or before it. */
	int GetNextJirituPos(int no, int num, short *hinsi, int *pos);
	int GetPrevJirituPos(int no, int num, short *hinsi, int *pos);
	/* Whether a phrase of the engine begins at this character of the reading, or the last one ends there. */
	int IsSameATOKReadKugiri(int yomiPos, int *bunNo);
	int CheckReconvApiPack(_tagATOKCEPACKET *packet);
	int CheckYomiString(unsigned char *yomi, int first, int last, int back);
	int GetCursorSyutaPos(int csr, int num, long *hyokiPos);
	void SetReConvertString(_tagATOKCEPACKET *packet, unsigned short);
	void SetChangeRead(_tagATOKCEPACKET *packet, unsigned short mode);
	void SetDocumentFeedString(_tagATOKCEPACKET *packet, unsigned short);

	int KanOnKeyProc(_tagATOKCEPACKET *packet);
	int KanOffKeyProc(_tagATOKCEPACKET *packet);
	int ToKanKeyProc(_tagATOKCEPACKET *packet);
	int ToHanKeyProc(_tagATOKCEPACKET *packet);
	int ToCodeKeyProc(_tagATOKCEPACKET *packet);
	int ToKigoKeyProc(_tagATOKCEPACKET *packet);
	int SwtchRotKeyProc(_tagATOKCEPACKET *packet);
	int KtohKeyProc(_tagATOKCEPACKET *packet);
	int MenuImKeyProc(_tagATOKCEPACKET *packet);
	int ChkRotVal(short mode);
	void InputAllM_On();
	void InputAllM_Off();
	int InputM_Change(short mode, _tagATOKCEPACKET *packet);
	void InputM_Start(short mode);
	void InputM_End();
	int InputM_StatSence();

	CManager();
	~CManager();
	int Init(ATOKOPENPARM *parm);
	void SotoAllDataInit();
	void SotoPtrDataInit();
	void OpenDicFileSet(ATOKOPENPARM *parm);
	void OpenFlagSet(ATOKOPENPARM *parm);
	void OpenAdjust();
	void OpenHardAdjust(unsigned short type);
	int OpenMapMem(unsigned short *userName, int shared);
	int OpenMapMemSub(char *name);
	int OpenMapMemInit();
	void CloseMapMem();
	void setATOKCstmdata(_tagATOKCEPACKET *packet, unsigned short ask);
	void SetVerticalKeyAssign();
	void SetFunctionKeyInfo();

	short busyu();
	void To_KigouInit(short code);
	int j_busyu();

	void KanmTransProc(_tagATOKCEPACKET *packet);
	void KanmPreProc(_tagATOKCEPACKET *packet);
	int KanReadPack(_tagATOKCEPACKET *packet);
	int TaroTkKeyCheck(short code, unsigned short *result);
	int AMETKeyCheck(short code, unsigned short *result);
	void KanWritePack(_tagATOKCEPACKET *packet);
	void writePack01(_tagATOKCEPACKET *packet);
	void writePack02(_tagATOKCEPACKET *packet);
	void writePack03(_tagATOKCEPACKET *packet);
	void writePack04(_tagATOKCEPACKET *packet);
	void phraseSet01(_tagATOKCEPACKET *packet, short num);
	void writePack99(_tagATOKCEPACKET *packet);
	void writePackAdd(_tagATOKCEPACKET *packet);

	void KanTransMain();
	void KanTransM();
	void status1proc();
	void status2proc();
	void status3proc();
	void status7proc();
	void KanmNopProc();
	void KanmNullProc();
	void JmpKanTable();
	void PreStatusProc();
	void CallEditMoji();
	void CallEditFunc();
	short KeyToFno(unsigned short code);
	short JudgeSpaceKey();
	short KaninTokuKeyToFno(unsigned short *code);
	short TokuSpaceToFno(unsigned short *code);
	short TokuJidoToFno(unsigned short *code);
	void DBCrtn(unsigned short c);
	void KanKanjiInputProc();

	void KanmOn();
	void KanmOff();
	void KanmStart(short mode);
	void KanmEnd(short mode);
	int KanmStatSence(short mode);

	short OnShort(short pos);
	short OnLong(short pos);
	short Hpcal(short no);
	void TbrSet();
	void AmriPut();
	void YomiPut();
	void YomiPut2();
	void YomiAmri();
	void SetDspBuf(short fixed, short len, short rest, unsigned char *text);
	void KanaMov(short dst, short src, short len);
	void IbufMov(short dst, short src, short len);
	void ClearWordInfoCmntLen(short start, short end);
	short GetWordInfoCmntLen(short start, short end);
	int KanaStrDelete(short start, short end);
	int KanaStrInsert(short len, short romajiNum, unsigned char *yomi, unsigned char *attr, unsigned char *state,
	    unsigned char *romaji, unsigned char *pos);
	int RevertOverCheck(short state);
	void VlInit();
	void ClearEditVals();
	void ClearGakuTbl(short no);
	void BufPtrReset();
	void SetSorenariKanaInfo(short len, unsigned char *src, unsigned char *yomi, unsigned char *attr,
	    unsigned char *state);
	short GetKohoStringW(int fuzo, int no, unsigned short *dst);
	int IsCatEffectBunsetu(short no);
	short GetKnblst();
	short GetKnyest();
	void SetKnblst(short pos);
	void SetKnyest(short pos);
	void SetPreKakuFlg(short flag);
	void SetbDocFeedAddMode(int on);

	void EditInitProc();
	void EditPreProc();
	void EditAfterProc();
	void EditMojiProc();
	void Main1MojiProc();
	int MojiUnchangeCheck(unsigned short key);
	void Main2MojiProc();
	void CnvMainPreProc();
	void CnvMainProc(void *history, void *arg);
	void CnvProc();
	void CnvPrevMainPreProc();
	void CnvPrevMainProc(void *history, void *arg);
	void CnvPrevProc();
	void CnvZCandMainPreProc();
	void CnvZCandMainProc(void *history, void *arg);
	void CnvZCandProc();
	void CandDirectMainPreProc();
	void CandDirectMainProc(void *history, void *arg);
	void CandDirect();
	void NextHenProc();
	void BusyuProc();
	void KakuOneProc();
	void CnvHiraProc();
	void CnvKanaProc();
	void CnvHanProc();
	void CnvMuhenProc();
	void CnvHanMuProc();
	void CnvDicMainPreProc();
	void CnvDicMainProc(void *history, void *arg);
	void CnvDicProc();
	void KakuBubunF();
	void CnvCanclProc();
	void CnvCanclAllProc();
	void FocusRightProc();
	void FocusLeftProc();
	void FocusBunProc();
	void CnvPgNextProc();
	void CnvPgPrevProc();
	void RevertFlushProc();
	void KohoCodeSortOnOff();
	void KohoHeadSortOnOff();
	void KohoTailSortOnOff();
	void CandOtherNextProc();
	void SaveDicPtrCnt();
	void KeyConve();
	void TransInit();
	void SetInpMax();

	void MojiProc();
	int InpMaxChk();
	void AutoChar();
	void PreSub();
	int SetRomanShiftEijiMode();
	void HenProc(short mode);
	void DocFeedLoopStc();
	int CheckDocFeedResult(short yomiLen, short *num);
	void KgHenProc();
	void KgHenProcSub();
	void ReHenProc();
	void HenProcLight();
	void EscProc();
	int JidoBsState();
	void XhenProc();
	void NokriHen();
	void SetJy();
	void TrInput();
	short TrInputReadCtr(short len, unsigned char *yomi, unsigned char *attr, unsigned char *romaji);
	void BstOverChk();
	int IsHenChar(unsigned short c, unsigned char *table);
	int IsHenChar2(unsigned short c, unsigned char *table);
	int IsHenTiming();
	void N_ope();

	short SepamainCall(short mode, short background);
	void SepamainBackGroundCall();
	int S_Sepam();
	void RkbufIns(short len);
	void LoopStc();
	int SepAgainCall();
	void Sorenari();
	void Xxstc();
	void SetHentbl2(HTBL2 *bunsetu);
	void XxstcChg();
	unsigned char CharReplace(unsigned char prev, unsigned char c);
	int IsAlpNumSig(unsigned char c, unsigned short kinds);
	int IsReplaceChar(unsigned char c);

	void KakuteiAll();
	void KakuteiOne();
	void KakuteiBun(short);
	void MoveBunProc(short);
	void MoveCurrentWord(short);
	void RUndoPreProc();
	void RUndoProc(void *, void *);
	void UndoProc();
	int CheckGakuFlash();
	void GakuFlashProc();
	void Bubun(short);
	void BlsiftKaku(short);
	void BlsiftMove(short);
	void BlsiftGaku(short, short);
	void BrsiftUndo(short);
	void BrsiftMove(short);
	void BrsiftGaku(short, short);
	void ZenkakuteiProc();
	void Set_UnDecisionBuf();
	void KbstcSet18(short, short);
	int KomagireFuzokugo();
	int KoteiFuzokugo();
	void GakuAllProc();
	void UndoSav();
	void JikohoInit();
	void SetGakuInfo(short);
	void BunGakuSameChk();
	void SetKoho2WordInfo(short);
	void SetOtherDicWordInfo(short);
	void SetAthenWordInfo(short);
	void SetSotoWordInfoLight(short);
	void SetSotoWordInfo(short);
	void SetSotoWordInfoAll(short);
	void setSotoWordInfoHinsi(short);
	void SetSotoDECWordInfo(short);
	void KakariReport(short);
	void AthenKakariReport();
	void Set_DecisionBuf(short);
	void Get_DecisionBuf();
	void Set_KAI_LastSave();
	void Set_KAIDecisionBuf(short);
	void PreKakuSet();
	void PreKakuSetKAI(short);
	void GakuMainKawa(short);
	int FukuPreChk();
	int FukuKakChk(short);

	void CnvReadAorK();
	void CnvReadAtoK();
	void CnvReadKtoA();
	void CnvReadAxK(short mode);
	void CnvReadAny(short mode, short len, unsigned char *str);
	void ReCnvPreProc();
	void ReCnvProc(short yomiLen, unsigned char *yomi, short hyokiSize, unsigned short *hyoki, short num,
	    short *yomiPos, short *hyokiPos);
	void ReCnvCandProc(short yomiLen, unsigned char *yomi, short hyokiSize, unsigned short *hyoki, short num,
	    short *yomiPos, short *hyokiPos);
	void CnvFake(short yomiLen, unsigned char *yomi, short hyokiSize, unsigned short *hyoki, short num,
	    short *yomiPos, short *hyokiPos);
	int SetFakeRead(short len, unsigned char *str, short pos);
	void ChangeReadProc(short mode, short oldLen, short oldCursor, short len, short newCursor, unsigned char *str,
	    unsigned char *attr, unsigned char *state);
	void ChangeReadPreProc(short *len, short *csr);
	void CnvComplPreProc();
	void CnvComplement(void *history, void *history2);
	void InitDecHisReplica(void *history, void *history2);
	void DeInitDecHisReplica();
	void DeInitDecHisReplicaCall();
	int GetDecHis1stComposition();
	int GetDecHisUserComposition(CDecisionHistory *history, short no, short *endNo, unsigned char *yomi,
	    short *yomiLen, short *yomiPos, unsigned short *hyoki, short *hyokiLen, short *hyokiPos, short num);
	int GetDecHisKohoYomi(int no, unsigned char *yomi, short *len);
	int DecHisWordExpand();
	void CompRound1Bunsetu(unsigned long flags, short reverseUndo);
	void ResultRound1Bunsetu(unsigned long flags, short reverseUndo);
	int GetCandAbbrevDecoration(unsigned char *yomi, short yomiLen, unsigned char *romaji, short romajiLen);
	void NextHen(int first);
	void SetSepKohoData();
	void NextHenNormal1st();
	void NextHenDecHis1st();
	void PrevHen();
	void XnextHen();
	void XprevHen();
	void SetJy_27();
	void JikohoDsp();
	void KohoListSort(int kind);
	int KohoBakaSort(int kind, int cur, int num, unsigned short **hyoki, unsigned short *len,
	    unsigned short *order);
	void KohoListShift(short from, short to);
	int KohoListAdd(short len, unsigned short *hyoki, unsigned long flags, short no);
	int RecoverOrgKohoList();
	void ToKugiri(short shorter);
	void KugiPreProc();
	void KugiDispProc();
	void ToKugiriSub(short num);
	void AtHenProc(short kind);
	int AtHenSrtProc(short kind);
	void AtHenUpLow(short mode);
	int XferChg(short kind);
	void Bst1stOverProc();
	void EndBstDelCheck(short num, short size);
	void SnppSet();
	int SetJyflg2menu();
	void SetCatLearnK(short prev);
	void PreKariSet();
	void KohoNextAtr();
	void KohoPrevAtr();
	void KohoSelKaku();
	void KohoSelEsc();
	int JmpNextHinKoho(short next);
	int isSameKohoGroup(int a, int b);
	void TransInOrder();
	void TransAlphabetInOrder();
	void TransKanaInOrder();
	void KohoHead();
	void KohoTail();

	void CurTailProc();
	void CurHeadProc();
	void CurErrYomiProc();
	void OutHeadProc();
	void OutTailProc();
	void ToJyflg1_2(short all);
	void CurRight();
	void CurLeft();
	void BstDumyMake();
	void BsProc();
	void DelProc();
	void CharDelProc();

	void BstSift(short pos);
	void RkbufDel();
	int IbufBack();
	int KanaRemake();
	short KanaPosBack(short forward, short pos);

	void DecisionOneProc();
	void DestructionOneProc();
	void PickOne();
	void StuffRest();
	void RomaAdjustChgRight();
	void RomaAdjustChgLeft();
	void RomaAdjustChgProc(short dir);
	int IsNoConvert(unsigned short pos);
	unsigned short RmAdjustRight(unsigned short pos);
	unsigned short RmAdjustLeft(unsigned short pos);
	int IsAlphabet(unsigned char c);
	void RomaStepBSProc();

	/* Capital letters become small ones, and small ones capital: how many. */
	int CheckEijiYomiXor(unsigned char *yomi);
	int CheckAttrKind(unsigned char attr, unsigned char kinds);
	/*
	 * READKEY_*: the reading as if the keys had given kana and not letters, or the other way round. `start` and
	 * *dstStart are the same place in the two readings. They return how many characters changed.
	 */
	short ChangeKanaReadSource(short mode, short len, short start, short max, unsigned char *yomi,
	    unsigned char *attr, unsigned char *state, short *dstLen, short *dstStart, unsigned char *dstYomi,
	    unsigned char *dstAttr, unsigned char *dstState);
	int CheckReadAorK(unsigned char c);
	int ChangeReadAtoK(unsigned char c, unsigned char state, unsigned char *dst);
	int ChangeReadKtoA(unsigned char c, unsigned char state, unsigned char *dst);
	short ChangeRomaReadSource(short mode, short len, short start, short max, unsigned char *yomi,
	    unsigned char *attr, unsigned char *state, unsigned char *romaji, short *romajiPos, short *dstLen,
	    short *dstStart, unsigned char *dstYomi, unsigned char *dstAttr, unsigned char *dstState);
	int CheckReadFRomaAttrEx(unsigned char c, unsigned char state);
	int ChangeReadFRomaOn(short len, short max, unsigned char *yomi, unsigned char *attr, unsigned char *state,
	    unsigned char *romaji, short *romajiPos, short *used, short *made, unsigned char *dstYomi,
	    unsigned char *dstAttr, unsigned char *dstState);
	int ChangeReadFRomaOff(short len, short max, unsigned char *yomi, unsigned char *attr, unsigned char *state,
	    unsigned char *romaji, short *romajiPos, short *used, short *made, unsigned char *dstYomi,
	    unsigned char *dstAttr, unsigned char *dstState);
	short GetChangeRomaKpos(short pos, unsigned char *yomi, unsigned char *attr);
	/* The characters of the reading from `start` on that go in max bytes, or 0 if they all do. */
	short InHychk_w(short start, short len, unsigned short max);
	short inhc_09_w(short yomiNum, short pos, short max);
	short ProperPos(short pos);
	int IsHanAlphabetW(unsigned short c);
	int IsHanNumericalW(unsigned short c);
	int IsHanSignW(unsigned short c);
	int IsHanKatakanaW(unsigned short c);
	void katrset(short start, short len, unsigned char *dst);
	void katrsetsub(unsigned char *col);

	void KanMouseMain();
	void Msts2proc();
	void Msts2PreEditCmn();
	short GetWordNum(short pos);
	int ChkActBun(short pos);
	int ChkCompStrRange(short pos);
	void KanMcTransFunc(unsigned short no);
	int ChkMcPosEv(unsigned short no);
	void FMval(unsigned short no);
	void FMinval(unsigned short no);
	int FMVget(unsigned short no);
	void SetCurPos();
	void SetBunMove();
	void KugiriProc();
	void Jy8KugiriProc();
	void Jy27KugiriProc();

	short GetRomKanMakeCtr(unsigned char *yomi, unsigned char *attr, short len, short *used);
	void RomKanEx(unsigned char *src, unsigned char *attr, unsigned char *state, short len, unsigned char *dst,
	    unsigned char *dstAttr, unsigned char *dstState, short *dstLen, short *used, unsigned char *dstPos);
	unsigned char CnvKanaKanKutouten(unsigned char c);

	void SwtchKoteAllProc();
	void SwtchKoteAlphProc();
	void SwtchKoteKanaProc();
	void SwtchAllIndspProc();
	void SwtchAlphIndspProc();
	void SwtchKanaIndspProc();
	void SwtchMojiZorH();
	void SwitchMojiHiraKata();
	void SwitchMojiHiraKataEi();
	void SwitchMojiHiKaEi();
	void SwitchMojiHiraEi();
	void SwitchMojiKataEi();
	void SwitchMojiAorK(short);
	void ToIndspHiraProc();
	void ToIndspKanaProc();
	void ToIndspHkanaProc();
	void ToIndspMuhenProc();
	void ToIndspHanProc();
	void OnOffHiraProc();
	void OnOffKanaProc();
	void OnOffHkanaProc();
	void OnOffMuhenProc();
	void OnOffHanProc();
	void OnOffAlphProc();
	void OnOffFixedProc();
	void koteiProc(unsigned char);
	void kandspxcProc(unsigned char);
	void koteixcProc(unsigned char);
	void SwtchHenProc();
	void SwtchKjimProc();
	void kanxcProc(unsigned char);
	void SwtchHanProc();
	void hanxcProc(unsigned char);
	void SwtchKougoProc();
	void SwtchOkriProc();
	void SwtchKutoProc();
	void SoloShiftKeyProc();

	void tangProc();
	void DicFileProc();
	void MenuChgDicProc();
	void MenuChgAmetProc();
	void MenuAllProc();
	void MenuHanProc();
	void MenuHelpProc();
	void MenuKCodeProc();
	void MenuMojiProc();
	void MenuKutoProc();
	void MenuRomaProc();
	void MenuHenProc();
	void MenuOkriProc();
	void MenuKougoProc();
	void MenuCompAllProc();
	void MenuCandAllProc();
	void MenuGuideAllProc();
	void MenuOpeProc();
	void MenuReYomiProc();

	int SepaThreadMainInClass();
	void CreateSyncObjects();
	void DeleteSyncObjects();
	void WakeupSepaThread();
	void WaitSepaThread();
	void StopSepaThread();
	void CheckCreateThread();
	void CheckDeleteThread();

	void FKval(short);
	void FKinval(short);
	int FKVget(short);
	int IsMojiKey(unsigned short);
	int IsAtokFuncKey(unsigned short);
	int ChkTokuMode();
	void GaijCnvs(unsigned char *, unsigned char);
	void SetMcPtoG(_tagATOKCEPACKET *);
	int ChkExtYesNo();
	int ChkYesNo(unsigned short);
	unsigned char *StdStrChr(unsigned char *, unsigned char, unsigned char);
	unsigned char ToUpper(unsigned char);
	void ToUppers(unsigned char *);
	unsigned char korhUpper(unsigned char);
	int chkdaku(short, unsigned char, unsigned char);
	int dakschk(unsigned char, unsigned char);
	int dakchk(unsigned char);
	int GetFkeyNo(unsigned short, unsigned long);
	int SrchFkey(unsigned short, unsigned long, unsigned short *);
	int SrchFkeyI(unsigned short, unsigned long, unsigned short *, unsigned short, int);
	int IsEnableVfkey(short no, unsigned long state);
	int SrchFkeyFromIndex(unsigned short, unsigned long, unsigned short *, unsigned short);
	int SrchVFkeyFromVTbl(unsigned short, unsigned long, unsigned short *);
	unsigned short GetFkeynoFromAAJ(unsigned short, unsigned long);
	int GetPAAJsFromFkeyno(unsigned short, unsigned short **);
	int GetPAAJsFromFkeynoI(unsigned short, unsigned long, unsigned short **);
	int GetPAAJsFromFkeynoI(unsigned short, unsigned long, unsigned short, unsigned short **);
	int GetPAAJsFromFkeynoFkeyIndex(unsigned short, unsigned short, unsigned short **);
	int GetPAAJsFromVFkeyno(unsigned short, unsigned short **);
	int IsEnableStateFkeyno(unsigned short);
	FKEYASSIGN *GetPFkeyAssignData();
	unsigned short GetAtModeStateNo();
	unsigned long GetFngStateBit();
	unsigned short GetFkeyIndex(unsigned long);
	void NonFixWritePackR(_tagATOKCEPACKET *);
	void NonFixWritePack(_tagATOKCEPACKET *);
	void ThrowWritePackR(_tagATOKCEPACKET *);
	void ThrowWritePack(_tagATOKCEPACKET *);
	int MultiByteStrToWideCharStr(unsigned char *, int, unsigned short *, int);
	int MultiByteAttrToWideCharAttr(unsigned char *, unsigned char *, int, unsigned short *, int);
	int MultiByteClsToWideCharCls(unsigned char *, unsigned long *, int, unsigned long *, int);
	int MultiBytePosToWideCharPos(unsigned char *, int);
	int WideCharStrToMultiByteStr(unsigned short *, int, unsigned char *, int);
	int WideCharAttrToMultiByteAttr(unsigned short *, unsigned short *, int, unsigned char *, int);
	int WideCharClsToMultiByteCls(unsigned short *, unsigned long *, int, unsigned long *, int);
	int WideCharReadToSingleByteRead(unsigned short *, int, unsigned char *, int);
	int WideCharReadAttrToSingleByteReadAttr(unsigned short *, unsigned short *, int, unsigned char *, int);
	int WideCharReadClsToSingleByteReadCls(unsigned short *, unsigned long *, int, unsigned long *, int);
	int MbyteKstrToHstr(unsigned char *, int, unsigned char *, int);
	int WcharStrCmp(unsigned short *, unsigned short *, int);
	int WcharStrAttrCmp(unsigned short *, unsigned short *, unsigned short *, unsigned short *, int);
	void statusInit();
	void reDispSysline();
	void transInit();
	short rotTOstatus(short);
	void initDisp();

	void atok_int(unsigned short, _tagATOKCEPACKET *);
	void MajorIntProc(unsigned short, _tagATOKCEPACKET *);
	void MajorPreProc(unsigned short);
	void MajorAfterProc(unsigned short, _tagATOKCEPACKET *);
	void DspAddrSet(unsigned short, _tagATOKCEPACKET *);
	void DspAddrSSub(unsigned short, _tagATOKCEPACKET *);
	short DispClmToCtr(short, unsigned short *);
	int SysLIndxCheck();
	void CompositionInfoSet(_tagATOKCEPACKET *);
	void CompositionInfoSetSub(short, short, short, short, short);
	void DfCompositionInfoSet(_tagATOKCEPACKET *);

	int MajorCtrlProc(unsigned short, _tagATOKCEPACKET *);
	int OffStateMct(unsigned short, _tagATOKCEPACKET *);
	int TransStateMct(unsigned short, _tagATOKCEPACKET *);
	int IsKanjiKey(unsigned short, _tagATOKCEPACKET *);
	int IsOffEnableVKey(unsigned short, _tagATOKCEPACKET *);

	void sysclr();
	void syscl2();
	void sysclrs(short);
	void meseg(unsigned short, short, unsigned char *, short);
	void AplMessage(unsigned short, short, unsigned short *, unsigned short *);
	void SetGuideInfoExtra(unsigned long, unsigned long);
	void setdspl_w(short, unsigned short *, unsigned short *, short);
	void setmodl_w(short, unsigned short *, unsigned short, short);
	void setsysl_w(short, unsigned short *, unsigned short, short);

	void SysDisp();
	short InActivePhraseDisp(short);
	short ActivePhraseDisp(short, short *);
	short KugiriPhraseDisp(short, short *);
	short CommentPhraseDisp(short, short, short, short, short);
	void CommentGuideDisp(short, unsigned short *);
	void MakeDsp(unsigned char *, unsigned char *, unsigned char *, short, short);
	void SyslKohoDisp();

	void PostSepErrMesEvent(short no);
	void CallSepErrMesEvent(short no);
	void emeseg(short);

	void modmsg();
	void modstatus0();
	void modstatus1();
	void modstatus2();
	void modstatus3();
	void modstatus4();

	void Bell();
	int ch_nsen();
	void KanaLockOn();
	void KanaLockOff();
	void KanaLockXor();
	void AutoKanaLock(short);
	int CheckChangeKanjiInputMode(int);
	int GetExpectKanjiInputKanaState();
	short GetExpectInputModeKanaState();

	void TanDelChkStart();
	void TanDelProc();
	void TanDelGo();
	void TanDelEsc(short failed);

	int ChkTKOpe();
	int GetTKcode();
	void TKInit(unsigned short mode);

	CConvertEngine *engine;
	CAtokDic *dic;
	CCmntManager *cmntManager;
	CAnalysis *analysis;
	CRomaKanaA *romaKana;
	ATOKMAPMEM *mapMem;
	void *mapHandle;
	int mapShared; /* mapMem is in the shared memory: always 0, it belongs to this session */
	short status;     /* STATUS_* */
	short inputState; /* INPUT_*, in STATUS_INPUT and STATUS_CONVERSION */
	unsigned char rotMode;  /* ROTMODE_* */
	unsigned char hanMode;  /* HANMODE_* */
	unsigned char koteMode; /* the fixed (kotei) mode of the characters: YOMI_* without YOMI_FIXED, or 0 */
	unsigned char grphMode; /* the letters stay letters among the kana: FNO_DIRECT, YOMI_DIRECT */
	short kanjiOn; /* the client has turned the input of Japanese on: MajorCtrlProc() */
	short transOn; /* the keys come here: 0 in STATUS_OFF */
	short gakuMode; /* getDicGakuMode() of CConvertEngine::systemDicNo */
	short okuriMode;
	unsigned char codeMode; /* CODEMODE_* */
	unsigned char kutoMode; /* always 1: setkutoMode() makes mapMem->kutouten its opposite instead */
	unsigned char spaceFncKinds;  /* CHARKIND_*: the modes of kana in which the space key is a function key */
	unsigned char romajiBackMode; /* how a kana that is deleted gives back its letters: ROMAJIBACK_* */
	unsigned char preReadOn;    /* convert while the user types */
	unsigned char autoDecideOn; /* in HENKANMODE_AUTO, decide the first phrases when there are many */
	unsigned char kohoSw2; /* the reading itself comes after the last candidate: INPUT_KOHO */
	unsigned char errMesOn; /* the error messages are shown */
	unsigned char errBeepOn; /* an error rings the bell */
	unsigned char kanaLockOn; /* the engine asks for the kana lock of the keyboard */
	unsigned short ametOn; /* a bit for each table of the keys (AMET), from 1 to 10 */
	unsigned char jsAplOn; /* the client is a program of JustSystems: set, never read */
	unsigned char rotOn; /* rotMode can be changed, by a key or by the client; setRotModeF() does it anyway */
	unsigned char hanModeOn; /* hanMode can be changed, by a key or by the client */
	unsigned char pad_3F[0x1];
	/* Keys that the client takes for itself: CLIENTKEY_NONE or the code of a key. */
	unsigned short sKeyCode[CLIENTKEY_MAX];
	unsigned short tKeyCode[CLIENTKEY_MAX];
	unsigned char fkeyOn[FKEY_KOSU / 8]; /* a bit for each function (FNO_*): FKVget() */
	unsigned char pad_71[0x1];
	unsigned short undoKey; /* the key that the client gets to take back a decided text */
	short extMl1; /* EXTML1_* */
	short extMl2; /* EXTML2_* */
	short extMl3; /* EXTML3_* */
	unsigned char pad_7A[0x2];
	unsigned short packKind; /* PACK_* */
	unsigned short guide;    /* GUIDE_*, the message on the system line */
	unsigned char ametKeyOn; /* the key calls a table of the keys (AMET): ametKey */
	unsigned char pad_81[0x1];
	unsigned short ametKey; /* the table that the key calls: CMRES_AMET + its number */
	short clientFno; /* FNO_CLIENT() that the client has to do, or 0 */
	unsigned short beepReq; /* CMREQ_BEEP: Bell() */
	unsigned short kanaLockReq; /* KANALOCK_* */
	unsigned short statusKeyKind; /* STATUSKEY_*: the key is one of tKeyCode or of sKeyCode, or 0 */
	/* The text being typed, for the client. */
	unsigned char dispYomiAttr[0xCC]; /* DISPCOL_* of each character of the reading: syscolor.h */
	unsigned long dispYomiPos[BUNSETU_MAX + 1]; /* where the phrases begin in the reading */
	unsigned long dispTextPos[BUNSETU_MAX + 1]; /* where the phrases begin in packDispText */
	/* The phrases of the text that is decided: where they begin, and their attributes. */
	unsigned long decideYomiPos[BUNSETU_MAX + 1];
	unsigned long decideTextPos[BUNSETU_MAX + 1];
	unsigned short decideAttr[BUNSETU_MAX + 1];
	unsigned short packDispText[102]; /* the text for _tagATOKCEPACKET::dispText */
	unsigned short packDispAttr[102]; /* the color of each character of packDispText: syscolor.h */
	/* The system line, for a client that shows it as it is: the names of the modes, then the rest. */
	unsigned short modeText[MODETEXT_LEN + 1];
	unsigned short modeAttr[MODETEXT_LEN + 1];
	unsigned short sysText[SYSTEXT_LEN + 1];
	unsigned short sysAttr[SYSTEXT_LEN + 1];
	unsigned short errText[SYSTEXT_LEN + 1]; /* an error message */
	short errTextLen;
	unsigned short errKind; /* ERRKIND_MESSAGE, or 0 */
	unsigned short errIcon; /* ERRICON_STOP, or 0 */
	short dispChangeTop; /* dispText has changed from here on */
	short clientCursor; /* the cursor in dispText, for the client, in bytes */
	short packDispSize; /* the size of packDispText */
	unsigned short modeTextLen; /* the end of what is new in modeText */
	short sysMsgOn; /* the length of sysText (sysLineLen2) if something is on it, with SYSMSG_NEXT_KEY, or 0 */
	short inputMaxOption; /* the choice of the client for inputMax, or INPUT_MAX_DEFAULT */
	unsigned short cursorTail; /* CURSORTAIL_ON: the cursor is after the last character */
	unsigned short dispFlags; /* DISPFLAG_* */
	unsigned char pad_C4A[0x2];
	unsigned short cursorFlags; /* CURSORFLAG_* */
	short dispSize; /* of dispText */
	short inputLen; /* of inputBuf */
	short inputCursor; /* the cursor in inputBuf */
	short cursor; /* in the reading */
	short decideSize; /* of the text that is decided, in bytes */
	short decideYomiLen; /* the reading of the text that is decided */
	short kugiriYomiEnd; /* INPUT_KUGIRI: where the phrases after the one that is changed begin */
	short kugiriNum; /* the phrases up to the one that is changed */
	short kugiriHyokiSize; /* the written form of the kugiriNum phrases, in bytes */
	unsigned char inputBuf[0x65]; /* the letters that are not kana yet, or the digits of a code */
	unsigned char inputAttr[0x65]; /* YOMI_* of inputBuf */
	unsigned char dispText[0xCA]; /* UCS-2 */
	unsigned char dispAttr[0xCA]; /* the color of each byte: syscolor.h */
	unsigned char decideBunAttr[BUNSETU_MAX + 1]; /* YOMI_* of the first character of each decided phrase */
	unsigned char pad_F23[0x1];
	unsigned short undoChar[2]; /* the first character of the text that UndoProc() takes back */
	short fno; /* FNO_* */
	short key;
	short keyChar; /* the character of the key */
	short keyTenKey; /* the character is from the ten-key pad */
	short keyDirect; /* grphMode was on */
	/* The mouse: SetMcPtoG(). Afterwards mousePos is the character itself, or -1. */
	short mouseEvent; /* MCEV_* */
	short mouseLine; /* 0 = on the text */
	short mousePos; /* the character of the text, from 1 on, 0 = before it */
	short mouseHalf; /* 1 = on the second half of the character */
	short mouseBunsetu; /* the phrase, for FNO_MOUSE_BUNSETU */
	short kohoCur;
	short kohoNum;
	short kohoTop; /* the first of the candidates that are shown */
	short kohoEnd; /* the one after the last of those that are shown */
	short allKohoReq; /* NextHen() is to show all the candidates */
	/* What is to be learnt of the current phrase: SetGakuInfo(). */
	unsigned char fukugoOn; /* it makes a compound word (fukugo) with the one before it, or with the next one */
	unsigned char fukugoPre; /* FUKUPRE_*: what the phrase before it can make a compound word with */
	short gakuKugiri; /* the user has changed where a phrase ends: what goes in GAKU_JOINED, or 0 */
	/* The current phrase and the one before it as the conversion made them: the user can change where they end. */
	short orgYomiLen; /* its reading, or 0 */
	short orgTangokanLen; /* HTBL2::tangokanLen; orgWordLenMax is HTBL2::wordLenMax */
	short prevOrgTangokanLen;
	short orgWordLenMax;
	short prevOrgWordLenMax;
	short undoState; /* UNDO_* */
	short undoDecided; /* HENKANMODE_AUTO: undoState stays while the user types other characters */
	short reverseUndoState; /* UNDO_* */
	short decideNum; /* the phrases that are decided */
	/* The undo fields have the state before the decision, for UndoProc(). */
	short undoBunsetuNum;
	short undoHyokiSize;
	short undoRomajiLen;
	short decideRomajiLen; /* the letters of the text that is decided */
	short undoInputState;
	short undoAnlStart;
	short undoAnlReadStart;
	short undoBstSiftReq;
	short undoYomiEnd; /* where the decided reading ends */
	short unk_F6E; /* set to 0, never read */
	/* The category of the phrase that was decided last, if it was alone: as CConvertEngine::catSet to catHyoki. */
	unsigned char prevCatSet;
	unsigned char prevCatPos;
	unsigned char prevCatTop; /* set, never read */
	unsigned char prevCatTop2;
	short prevCatSize; /* of the two written forms */
	unsigned char prevCatHyoki[0x104];
	short shiftRomajiLen; /* the letters of the phrases that are decided, or that come before the current one */
	short undoBunsetuStart;
	short undoHyokiStart;
	short undoYomiStart;
	short undoRomajiStart;
	short inputMax; /* the characters that can be typed */
	short dispSizeMax; /* the bytes of the text on the screen */
	short inputDispMax; /* no more characters are taken when dispSize is over it */
	short inputLenMax; /* no more characters are taken when inputLen gets to it */
	unsigned char atHenPart; /* ATHEN_KATAKANA again: only the first characters change */
	unsigned char pad_108D[0x1];
	short atHenLen; /* atHenPart: the characters of the reading that change */
	short atHenSize; /* atHenPart: the written form of the characters that change, in bytes */
	unsigned char atHenCase; /* the same form again: how many times, for AtHenUpLow() */
	unsigned char pad_1093[0x1];
	short atHenKind; /* ATHEN_*: the last form that the user has asked for */
	short prevAtHenKind; /* ATHEN_*: the form before ATHEN_HAN */
	short kigouReturn; /* KIGOURETURN_* */
	short kigouDecided; /* a symbol was decided */
	short keyAgainReq; /* the key has decided a text and is to be used again: KanmPreProc() */
	unsigned char tkState; /* an accent was typed and waits for its letter */
	unsigned char pad_109F[0x1];
	short sepaNextReq; /* the analysis begins again after the phrases that are there: PreSub() */
	short bstSiftReq; /* the phrases after the cursor are to be made again: BstSift() */
	unsigned char decidePart; /* DECIDEPART_* */
	unsigned char pad_10A5[0x1];
	short errMesShown; /* no error message, until the next call, EditAfterProc(), statusInit() or To_KigouInit() */
	unsigned char recClearReq; /* SepRecover() is to forget what it has corrected */
	unsigned char kohoListOn; /* the candidates are shown in a list */
	unsigned char dispOff; /* SysDisp() does nothing */
	unsigned char redispOn; /* the mode has changed: statusInit() does not clear the system line */
	short keyAgain; /* the key is being used again: a character that it decides is added to the text */
	unsigned short ametNo; /* the choice in the menu of the tables of the keys (AMET) */
	unsigned short dicFileNo; /* the choice in the menu of the dictionaries */
	unsigned char dicSwitched; /* this key has converted with another set of dictionaries: CnvDicProc() */
	unsigned char prevDicSwitched; /* the key before did: the set of the user comes back, if this one does not */
	/* All the text, with the phrases before CConvertEngine::bunsetuStart. */
	short yomiLen;
	short romajiLen;
	short bunsetuNum;
	short hyokiSize; /* in bytes */
	unsigned short unk_10BC; /* set, never read */
	unsigned short deletePrevGuide; /* guide before the question of STATUS_DELETE_WORD */
	/* The state before the call: MajorPreProc(). */
	unsigned short prevGuide;
	unsigned char pad_10C2[0x2];
	unsigned short orgKey; /* the key as it came, before KeyConve() */
	short prevStatus; /* set, never read */
	short prevInputState; /* set, never read */
	unsigned char prevRotMode;
	unsigned char pad_10CB[0x1];
	short prevSysMsgOn;
	unsigned char pad_10CE[0x2];
	unsigned long prevSysKinds; /* SYSLINE::kinds */
	unsigned short prevModeStateNo; /* of GetAtModeStateNo() */
	short dispInputTop; /* where the letters of inputBuf begin in dispText */
	short dispInputEnd; /* where the letters of inputBuf end in dispText */
	short dispCursor; /* where the cursor is in dispText */
	short dispEnd; /* the end of all the text */
	unsigned short dispTailSize; /* bytes after the text: always 0 */
	short unk_10E0; /* 2 = a part is decided or an undo begins, until SysDisp() ends; never read */
	short dispInputState; /* inputState when SysDisp() made the text */
	short jikohoShown; /* INPUT_JIKOHO: the client shows the candidates (EXTML3_KOHO_GUIDE) */
	unsigned char dispReady; /* dispText is as SysDisp() made it: RkbufIns() can write in it what the user adds */
	unsigned char dispAppend; /* this key only adds a character at the end: SysDisp() keeps dispText */
	short kugiriLastPos; /* INPUT_KUGIRI: the last character of the phrase, in bytes from its beginning */
	/* What the user adds to the reading: the characters, and YOMI_*. */
	unsigned char newYomi[ROMAJI_MAX + 1];
	unsigned char newYomiAttr[ROMAJI_MAX + 1];
	short newYomiLen;
	short newRomajiLen; /* the letters that newYomi comes from */
	unsigned char pad_1348[0x40];
	unsigned short dispCol; /* the column where the text begins */
	short sysLineLen; /* the length of the system line */
	short sysLineLen2; /* the length of the system line without the part of the modes */
	short unk_138E; /* set, never read */
	short kohoPageMax; /* candidates in a page */
	unsigned short errMesCol; /* where an error is written, after dispCol */
	short codeModeCol; /* the column of the name of the kind of code */
	short kigouCol; /* the column of the symbols, from the end of that name */
	short kigouCodeCol; /* the column of the code of the present symbol, from the end of that name */
	short kigouWidth; /* the columns of a symbol */
	short unk_139C; /* set, never read */
	short unk_139E; /* set, never read */
	unsigned short toKanji; /* TOKANJI: the input of kanji begins again after this key */
	short kigouMax; /* symbols in a page */
	unsigned short kigouTop; /* the first one of the page */
	short kigouCur;
	short kigouPrev;
	unsigned short kigouNum;
	unsigned short kigou[10]; /* in Shift JIS */
	short codeLenMax; /* the digits of a code */
	short codeLen;
	/* The kana of the keys Y, N and C: set, never read. */
	unsigned char kanaKeyY;
	unsigned char kanaKeyN;
	unsigned char kanaKeyC;
	unsigned char grphKanMode; /* the kanMode to put back after grphMode, or 0 */
	int sepaThreadOn; /* the conversion runs in a thread of its own */
	short sepErrMes; /* SEPERR_* to show, from the analysis in its thread */
	/* What is to be done after the dictionaries were closed. */
	short sepaResetReq; /* the analysis begins again */
	short dicCheckReq; /* activeDicNo and systemDicNo are read again */
	short gakuFlashReq; /* what is still to be learnt is forgotten, if the dictionaries have changed */
	unsigned short kutoutenHenkanOn; /* a sign of punctuation begins the conversion */
	unsigned short kutoutenHenkanKinds; /* KUTOHENKAN_*: the signs that begin the conversion */
	unsigned short recKutoutenRules; /* RECKUTO_*: the punctuation typed with the kana that is corrected */
	unsigned short tenKeyInputOn; /* the ten-key pad: fixed half-width characters; the first goes to the program */
	unsigned short kohoListCount; /* the conversion that shows the list: 2 = the second...; 0 and 1 = none */
	unsigned short kohoGuideShown; /* the list has been shown already */
	/* The word that STATUS_DELETE_WORD is about: its reading, and its written form in UCS-2. */
	unsigned char deleteYomi[0x22];
	unsigned char deleteHyoki[0x82];
	short keyboardType; /* KEYBOARD_*: set, never read */
	unsigned char pad_1486[0x2];
	unsigned short signOn; /* the character for the client is a phonetic sign: GetTKcode() */
	unsigned char pad_148A[0xC8];
	short verticalOn; /* the text is written from top to bottom */
	int unk_1554; /* set, never read */
	unsigned short busyuCode; /* what j_busyu() has found */
	unsigned short gakuKeep; /* BstSift() does not forget what is to be learnt: set by XhenProc(), never cleared */
	int unk_155C; /* set, never read */
	int unk_1560; /* set, never read */
	int unk_1564; /* set, never read */
	int unk_1568; /* set, never read */
	short cmntGuideLen; /* the length of the comments on the system line */
	unsigned short cmntGuideNum; /* how many comments are on the system line */
	unsigned short unicodeKey; /* the character of CMKEY_UNICODE */
	short addCharOn; /* there is an addChar for writePackAdd(): set, never read */
	unsigned char addYomi; /* the reading of addChar */
	unsigned char pad_1575[0x1];
	unsigned short addChar;
	unsigned char pad_1578[0x2];
	unsigned char spaceResultKinds; /* CHARKIND_*: the modes in which a space is decided at once */
	unsigned char koteiResultKinds; /* CHARKIND_*: the fixed modes in which what is typed is decided at once */
	unsigned char inputState2[0x65]; /* YOMISTATE_* of inputBuf */
	unsigned char pad_15E1[0x1];
	short unicodeKeyOn; /* the key is CMKEY_UNICODE: KanKanjiInputProc() */
	short keyUnicode; /* this character comes from CMKEY_UNICODE: MojiProc() */
	unsigned char newYomiState[ROMAJI_MAX + 1]; /* YOMISTATE_* */
	unsigned char pad_1713[0x1];
	short clientResult; /* CMRES_* to give back when nothing is decided; it is always 0 */
	unsigned char pad_1716[0x2];
	SYSLINE sysLine;
	/* 1 = the comments go to the system line, with the words that can take the place of the present one. */
	unsigned short cmntGuideOn;
	/* What goes before and after a comment, and what the text has in its place if it is on the system line. */
	unsigned short cmntOpenLen;
	unsigned short cmntCloseLen;
	unsigned short cmntIndexLen;
	unsigned char pad_18D0[0x8];
	unsigned short cmntOpen[CMNTMARK_MAX + 1];
	unsigned short cmntClose[CMNTMARK_MAX + 1];
	unsigned short cmntIndex[CMNTMARK_MAX + 1];
	unsigned char pad_1908[0x30];
	unsigned char decideYomiState[0xCA]; /* YOMISTATE_*, for CConvertEngine::decideYomi */
	/* mouseLine, mousePos and mouseHalf of the event before. */
	short prevMouseLine; /* set, never read */
	short prevMousePos;
	short prevMouseHalf; /* set, never read */
	unsigned char lastKanMode; /* the last kana (hiragana or katakana) of CConvertEngine::kanMode */
	unsigned char lastKoteMode; /* the last kana (hiragana or katakana) of koteMode */
	unsigned char kanaLockSubOn; /* the key of the kana lock changes the mode of the characters too: KanaLockOn() */
	unsigned char kanaLockHanOn; /* the half-width mode turns the kana lock off */
	/* The analysis in a thread of its own: SepaThreadMainInClass(). */
	void *sepaThread;
	void *sepaStartEvent; /* there is a reading to convert */
	void *sepaBegunEvent; /* the thread has seen sepaStartEvent */
	void *sepaMutex; /* the thread has it while it works */
	int sepaStopReq; /* the thread is to end */
	char upperKanji; /* korhUpper(): the byte is the first one of a kanji */
	unsigned char pad_1A21[0x3];
	_tagATOKCEPACKET openPacket; /* for the calls that the session makes to itself: OpenFlagSet() */
	short prevDecEnable; /* CConvertEngine::decEnable before the call */
	short kohoListChanged; /* the list is another one, though guide is the same */
	short kohoSort; /* KOHOSORT_* */
	short reconvKoho; /* RECONVKOHO_*, until the client has it */
	short reconvOrgShown; /* the first candidate is still the text itself */
	unsigned char pad_1B8E[0x2];
	int reconvOn; /* the text comes from the client, that converts it again: SetReConvertString() */
	int reconvHankaku; /* the state was STATUS_HANKAKU: CheckReConvertString() */
	short reconvYomiLen;
	short reconvHyokiSize; /* in bytes */
	short reconvOrgSize; /* the part of reconvHyoki that goes to CConvertEngine::reconvOrg, in bytes */
	short reconvWordSize; /* its word, without what is attached to it, in bytes: set, never read */
	unsigned char reconvYomi[READING_MAX + 2];
	unsigned short reconvHyoki[HYOKI_SIZE_MAX / 2 + 1];
	/*
	 * The client gives the word that follows the reading in the document (SetDocumentFeedString()): the reading is
	 * converted together with it.
	 */
	int docFeedOn;
	short docFeedYomiLen;
	short docFeedHyokiSize; /* in bytes */
	unsigned char docFeedYomi[62];
	unsigned short docFeedHyoki[81];
	int decHisOn; /* the client has given a history of the decisions: InitDecHisReplica() */
	short resultKind; /* RESULT_* */
	unsigned char pad_1E22[0x2];
	CAbbrev *abbrev; /* the words of the two histories that begin with the reading */
	CDecisionHistory *decHistory;
	CDecisionHistory *decHistory2; /* HYOKINO_LRN_KAKARI */
	short *decHisTop; /* RESULT_REVERSE_UNDO: for each candidate, where it begins in the history */
	unsigned short decideKind; /* DECIDEKIND_* */
	short complState; /* COMPL_* */
	short prevComplState;
	unsigned short complWord[81]; /* the word of the history; in COMPL_SHOWN the first one of the dictionaries */
	unsigned short complShortLen; /* the characters of complWord to show */
	short romanShiftEijiOn; /* a capital letter begins an English word */
	short romanShiftEijiZen; /* 1 = the word is full-width; nothing sets it */
	short shiftEijiOn; /* a capital letter has begun an English word (eiji): SetRomanShiftEijiMode() */
	short shiftEijiNum;
	short romanEijiReadOn; /* a setting of the client that the engine does not use */
	short gakuUser; /* the user has changed where the phrase ends: GAKU_USER */
	short verticalKeysOn; /* use fkeyAssignVertical when verticalOn */
	short mouseDoubleClick; /* the last event was MCEV_LEFT_DOUBLE: MCEV_LEFT_DRAG after it does nothing */
	unsigned char pad_1EEE[0x2];
};

#endif
