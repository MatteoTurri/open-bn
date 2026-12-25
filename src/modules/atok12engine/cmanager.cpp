/*
 * CManager: a session, that is one user of the input method and the text being typed. It owns the conversion engine,
 * its analysis, the dictionaries, the table of the romaji and those of the keys. Here it begins and ends, and gets its
 * defaults, the settings of the client and the tables. The comment of the class says where the rest is, that of
 * CAnalysis::sepamain() how the analysis works.
 */

#include <pwd.h>
#include "consthin.h"
#include "constnum.h"
#include "constflag.h"
#include "constatok.h"
#include "constlim.h"
#include "atfindresource.h"
#include "atokcepacket.h"
#include "atokdic.h"
#include "atokopenparm.h"
#include "atokprocessattach.h"
#include "canalysis.h"
#include "cconvertengine.h"
#include "cmanager.h"
#include "cmntmanager.h"
#include "coderange.h"
#include "cromakana.h"
#include "dicproperty.h"
#include "funcno.h"
#include "global.h"
#include "issonant.h"
#include "kana.h"
#include "mgrdata.h"
#include "mstrlen.h"
#include "suusi.h"

#define USERNAME_MAX 48 /* with the 0 at the end */
#define FILENAME_MAX_SIZE 260

#define INPUT_MAX_MIN 30 /* CManager::inputMaxOption: the least that the client can ask for */

/* setATOKCstmdata(), packet->bx: the table. */
#define CUSTOM_KEYS 0
#define CUSTOM_ROMAJI 2
/* setATOKCstmdata(), `ask`: the table is given to the client, not taken from it. */
#define CUSTOM_GET 0x8000

CManager::CManager()
{
	mstring((unsigned char *)this, sizeof(CManager), 0);
	CreateSyncObjects();
}

CManager::~CManager()
{
	DeleteSyncObjects();
	CheckDeleteThread();
	if (dic)
		delete dic;
	if (analysis)
		delete analysis;
	if (engine)
		delete engine;
	if (romaKana)
		delete romaKana;
	if (mapMem)
		CloseMapMem();
}

/* Returns 0 on an error. */
int CManager::Init(ATOKOPENPARM *parm)
{
	struct passwd *user;
	struct passwd nobody;
	int i;
	char name[3072];

	if (!OpenMapMem(parm->userName, parm->sharedMem))
		return 0;
	romaKana = new CRomaKanaA;
	if (romaKana) {
		romaKana->Init(&mapMem->romaKana);
		/* A table without pairs becomes the default one. */
		if (!romaKana->GetNumber()) {
			mapMem->romaKana.flags |= ROMAKANA_DEFAULT;
			romaKana->EraseAll();
			romaKana->Init(&mapMem->romaKana);
		}
		dic = new CAtokDic;
		if (dic) {
			/* The files that the dictionaries create are given to this user. */
			for (i = 0;; i++) {
				if ((name[i] = parm->userName[i]) == '\0')
					break;
			}
			user = getpwnam(name);
			if (!user) {
				user = getpwnam("nobody");
				if (!user) {
					nobody.pw_uid = -1;
					nobody.pw_gid = -1;
					user = &nobody;
				}
			}
			dic->uid = user->pw_uid;
			dic->gid = user->pw_gid;
			engine = new CConvertEngine(this);
			if (engine) {
				analysis = new CAnalysis(engine, this, dic, &cmntManager);
				if (analysis && cmntManager) {
					DicInit(parm->userName, parm->hostName);
					SotoAllDataInit();
					analysis->NakaInit();
					OpenDicFileSet(parm);
					OpenFlagSet(parm);
					OpenAdjust();
					OpenHardAdjust(parm->keyboard);
					return 1;
				}
				/* Never reached, nor is what follows: `new` does not return 0. */
				delete engine;
			}
			delete dic;
		}
		delete romaKana;
	}
	return 0;
}

/* The defaults of the settings, before those that the client gives. */
void CManager::SotoAllDataInit()
{
	int i;
	int n;

	SotoPtrDataInit();
	engine->catOn = 1;
	engine->recOn = 1;
	engine->recRomajiRules = RECROMAJI_ALL;
	engine->recKanaRules = RECKANA_DAKUTEN | RECKANA_TU | RECKANA_WA;
	engine->suusiForm = SUUSIFORM_KANJI_KETA;
	engine->kanMode = YOMI_HIRAGANA;
	rotOn = 1;
	undoKey = VKEY_BACKSPACE;
	spaceFncKinds = CHARKIND_HIRAGANA | CHARKIND_KATAKANA | CHARKIND_ALPHA | CHARKIND_KATAKANA_HAN;
	spaceResultKinds = CHARKIND_HIRAGANA | CHARKIND_KATAKANA | CHARKIND_ALPHA;
	romajiBackMode = ROMAJIBACK_EIJI;
	engine->eijiOn = 1;
	preReadOn = 1;
	autoDecideOn = 1;
	kohoSw2 = 1;
	errMesOn = 1;
	errBeepOn = 1;
	guide = GUIDE_NONE;
	prevGuide = GUIDE_NONE;
	extMl2 = EXTML2_KOHO_RETURN;
	extMl3 = EXTML3_KOHO_GUIDE | EXTML3_KOHO_ALL;
	unk_10BC = 0xFFFF;
	deletePrevGuide = GUIDE_NONE;
	ametOn = 1; /* bit 0 is no table: all of them are off */
	inputMaxOption = INPUT_MAX_DEFAULT;
	inputMax = INPUT_MAX_DEFAULT;
	kanaKeyY = KANA_N;
	kanaKeyN = KANA_MI;
	kanaKeyC = KANA_SO;
	dispCol = 0;
	sysLineLen = SYSTEXT_LEN;
	sysLineLen2 = 72;
	unk_138E = 56;
	kohoPageMax = 9;
	errMesCol = 16;
	codeModeCol = 0;
	kigouCol = 12;
	kigouCodeCol = 1;
	kigouWidth = 2;
	unk_139C = 20;
	unk_139E = 4;
	codeMode = CODEMODE_SJIS;
	kigouMax = 10;
	kigouTop = SJIS_FIRST;
	hanModeOn = 1;
	unk_1554 = -1;
	unk_155C = -1;
	unk_1560 = -1;
	unk_1564 = -1;
	unk_1568 = -1;
	kutoutenHenkanOn = 0;
	kutoutenHenkanKinds = KUTOHENKAN_KUTEN | KUTOHENKAN_QUESTION | KUTOHENKAN_EXCLAMATION;
	kohoListCount = 2;
	recKutoutenRules = RECKUTO_ALL;
	kanaLockOn = 1;
	kanaLockHanOn = 1;
	sepaThreadOn = fEnableThread;
	engine->romajiPos[0] = 0; /* redundant as written; the two below too */
	engine->curYomiPos[0] = 0;
	engine->curHyokiPos[0] = 0;
	for (i = 0; i < CLIENTKEY_MAX; i++) {
		sKeyCode[i] = CLIENTKEY_NONE;
		tKeyCode[i] = CLIENTKEY_NONE;
	}
	/* All the functions are on, those of the keys and those of the mouse. */
	for (i = 0; i < FKEY_KOSU / 8; i++)
		fkeyOn[i] = 0xFF;
	for (i = 0; i < MOUSEMASK_SIZE; i++)
		MouseMask[i] = 0xFF;
	for (i = 0; i < GAKU_BUNSETU_MAX; i++) {
		engine->gakuFlag[i] = 0;
		engine->gakuDicNo[i] = engine->systemDicNo;
	}
	engine->charRule = RULE_TILDE;
	kutoMode = 1;
	mapMem->kutouten = KUTOUTEN_ALL;
	romaKana->AddOldKutouten(mapMem->kutouten);
	/* The space and all the signs of ASCII, but for '~'. */
	n = 0;
	for (i = ' '; i < '0'; i++) {
		engine->hanSymbols[n] = i;
		n++;
	}
	for (i = ':'; i < 'A'; i++) {
		engine->hanSymbols[n] = i;
		n++;
	}
	for (i = '['; i < 'a'; i++) {
		engine->hanSymbols[n] = i;
		n++;
	}
	for (i = '{'; i < '~'; i++) {
		engine->hanSymbols[n] = i;
		n++;
	}
	engine->unityFlags |= UNITY_ALPHA_HAN | UNITY_DIGIT_HAN;
	prevModeStateNo = 0xFFFF; /* no state yet */
	engine->abbrevKohoOn = 1;
	verticalKeysOn = 1;
	cmntOpenLen = 1;
	cmntCloseLen = 1;
	cmntIndexLen = 1;
	cmntOpen[0] = 0x226A;  /* the sign "much less than" */
	cmntClose[0] = 0x226B; /* the sign "much greater than" */
	cmntIndex[0] = UCS_KOME;
	cmntManager->initCmnt(0);
}

void CManager::SotoPtrDataInit()
{
	BufPtrReset();
}

/*
 * The settings of the dictionaries, and those of the width of the written forms (unity). Each one goes through the call
 * that a client makes to change it.
 */
void CManager::OpenDicFileSet(ATOKOPENPARM *parm)
{
	int i;
	int n;
	unsigned short *str;
	unsigned long code;
	unsigned short kind;
	unsigned short low;
	unsigned char c;
	short num = getDicNoMax();

	if (parm->dicShared != OPENPARM_NONE) {
		openPacket.ax = parm->dicShared;
		atok_int(CMCALL_DIC_SHARED, &openPacket);
	}
	for (i = 0; i < num; i++) {
		openPacket.ax = 0;
		openPacket.bx = i;
		openPacket.ptr1 = 0;
		openPacket.ptr2 = 0;
		openPacket.ptr3 = 0;
		openPacket.ptr4 = 0;
		openPacket.ptr5 = 0;
		openPacket.ptr6 = 0;
		if (parm->dicUser[i] != OPENPARM_NONE_PTR)
			openPacket.ptr1 = parm->dicUser[i];
		if (parm->dicSystem[i] != OPENPARM_NONE_PTR)
			openPacket.ptr2 = parm->dicSystem[i];
		if (parm->dicAssist1[i] != OPENPARM_NONE_PTR)
			openPacket.ptr3 = parm->dicAssist1[i];
		if (parm->dicAssist2[i] != OPENPARM_NONE_PTR)
			openPacket.ptr4 = parm->dicAssist2[i];
		if (parm->dicAssist3[i] != OPENPARM_NONE_PTR)
			openPacket.ptr5 = parm->dicAssist3[i];
		if (parm->dicAssist4[i] != OPENPARM_NONE_PTR)
			openPacket.ptr6 = parm->dicAssist4[i];
		atok_int(CMCALL_DIC_NAME, &openPacket);
		if (parm->dicTitle[i] != OPENPARM_NONE_PTR) {
			openPacket.ax = 0;
			openPacket.bx = i;
			openPacket.ptr1 = parm->dicTitle[i];
			atok_int(CMCALL_DIC_SET_TITLE, &openPacket);
		}
		if (parm->dicGakuMode[i] != OPENPARM_NONE_BYTE) {
			openPacket.ax = parm->dicGakuMode[i];
			openPacket.bx = i;
			atok_int(CMCALL_DIC_GAKU_MODE, &openPacket);
		}
		if (parm->dicAppendCaps[i] != OPENPARM_NONE_BYTE) {
			openPacket.ax = parm->dicAppendCaps[i];
			openPacket.bx = i;
			atok_int(CMCALL_APPEND_CAPS, &openPacket);
		}
		if (parm->dicAiGakuMode[i] != OPENPARM_NONE_BYTE) {
			openPacket.ax = parm->dicAiGakuMode[i];
			openPacket.bx = i;
			atok_int(CMCALL_AI_GAKU_MODE, &openPacket);
		}
		if (parm->dicAutoAppend[APPENDWORD_KUGIRI][i] != OPENPARM_NONE_BYTE) {
			openPacket.ax = parm->dicAutoAppend[APPENDWORD_KUGIRI][i];
			openPacket.bx = i;
			openPacket.cx = APPENDWORD_KUGIRI;
			atok_int(CMCALL_AUTO_APPEND_MODE, &openPacket);
		}
		if (parm->dicAutoAppend[APPENDWORD_FUKUGO][i] != OPENPARM_NONE_BYTE) {
			openPacket.ax = parm->dicAutoAppend[APPENDWORD_FUKUGO][i];
			openPacket.bx = i;
			openPacket.cx = APPENDWORD_FUKUGO;
			atok_int(CMCALL_AUTO_APPEND_MODE, &openPacket);
		}
		if (parm->dicAutoAppend[APPENDWORD_MITOROKU][i] != OPENPARM_NONE_BYTE) {
			openPacket.ax = parm->dicAutoAppend[APPENDWORD_MITOROKU][i];
			openPacket.bx = i;
			openPacket.cx = APPENDWORD_MITOROKU;
			atok_int(CMCALL_AUTO_APPEND_MODE, &openPacket);
		}
		if (parm->dicAutoAppend[APPENDWORD_ATO_EIJI][i] != OPENPARM_NONE_BYTE) {
			openPacket.ax = parm->dicAutoAppend[APPENDWORD_ATO_EIJI][i];
			openPacket.bx = i;
			openPacket.cx = APPENDWORD_ATO_EIJI;
			atok_int(CMCALL_AUTO_APPEND_MODE, &openPacket);
		}
		if (parm->dicAutoAppend[APPENDWORD_ATO_KATA][i] != OPENPARM_NONE_BYTE) {
			openPacket.ax = parm->dicAutoAppend[APPENDWORD_ATO_KATA][i];
			openPacket.bx = i;
			openPacket.cx = APPENDWORD_ATO_KATA;
			atok_int(CMCALL_AUTO_APPEND_MODE, &openPacket);
		}
		if (parm->dicAutoAppend[APPENDWORD_ATO_HIRA][i] != OPENPARM_NONE_BYTE) {
			openPacket.ax = parm->dicAutoAppend[APPENDWORD_ATO_HIRA][i];
			openPacket.bx = i;
			openPacket.cx = APPENDWORD_ATO_HIRA;
			atok_int(CMCALL_AUTO_APPEND_MODE, &openPacket);
		}
		if (parm->dicAutoAppend[APPENDWORD_FUKUGO_EI][i] != OPENPARM_NONE_BYTE) {
			openPacket.ax = parm->dicAutoAppend[APPENDWORD_FUKUGO_EI][i];
			openPacket.bx = i;
			openPacket.cx = APPENDWORD_FUKUGO_EI;
			atok_int(CMCALL_AUTO_APPEND_MODE, &openPacket);
		}
	}
	if (parm->okuriMode != OPENPARM_NONE) {
		openPacket.ax = parm->okuriMode;
		atok_int(CMCALL_OKURI_MODE, &openPacket);
	}
	if (parm->systemDicNo < DICSET_KOSU) {
		openPacket.ax = parm->systemDicNo;
		atok_int(CMCALL_SYSTEM_DIC_NO, &openPacket);
	}
	if (parm->unityOn != OPENPARM_NONE) {
		openPacket.ax = parm->unityOn;
		atok_int(CMCALL_UNITY, &openPacket);
	}
	if (parm->unityKana != OPENPARM_NONE) {
		openPacket.ax = parm->unityKana;
		openPacket.bx = HYKTYPE_KANA;
		atok_int(CMCALL_UNITY_TYPE, &openPacket);
	}
	if (parm->unityAlpha != OPENPARM_NONE) {
		openPacket.ax = parm->unityAlpha;
		openPacket.bx = HYKTYPE_ALPHA;
		atok_int(CMCALL_UNITY_TYPE, &openPacket);
	}
	if (parm->unityDigit != OPENPARM_NONE) {
		openPacket.ax = parm->unityDigit;
		openPacket.bx = HYKTYPE_DIGIT;
		atok_int(CMCALL_UNITY_TYPE, &openPacket);
	}
	/* The lists of signs come in UCS-2. Here they are in ASCII or half-width kana, without what is not a sign. */
	if (parm->zenSymbols != OPENPARM_NONE_PTR) {
		str = parm->zenSymbols;
		n = 0;
		for (i = 0; i < UNITY_SYMBOL_MAX; i++) {
			if (str[i] == '\0') {
				engine->zenSymbols[n++] = '\0';
				break;
			}
			code = UCSToAscii(str[i], engine->charRule);
			kind = code >> 16;
			if (kind & KIND_SYMBOL) {
				low = code;
				c = low;
				engine->zenSymbols[n++] = c;
			}
		}
		openPacket.ptr1 = engine->zenSymbols;
		openPacket.ax = 0;
		openPacket.bx = HYKSYMBOL_ZEN;
		atok_int(CMCALL_UNITY_SYMBOLS, &openPacket);
	}
	if (parm->hanSymbols != OPENPARM_NONE_PTR) {
		str = parm->hanSymbols;
		n = 0;
		for (i = 0; i < UNITY_SYMBOL_MAX; i++) {
			if (str[i] == '\0') {
				engine->hanSymbols[n++] = '\0';
				break;
			}
			code = UCSToAscii(str[i], engine->charRule);
			kind = code >> 16;
			if (kind & KIND_SYMBOL) {
				low = code;
				c = low;
				engine->hanSymbols[n++] = c;
			}
		}
		openPacket.ptr1 = engine->hanSymbols;
		openPacket.ax = 0;
		openPacket.bx = HYKSYMBOL_HAN;
		atok_int(CMCALL_UNITY_SYMBOLS, &openPacket);
	}
	if (parm->unityReading != OPENPARM_NONE) {
		openPacket.ax = parm->unityReading;
		openPacket.bx = HYKEXTRA_READING;
		atok_int(CMCALL_UNITY_EXTRA, &openPacket);
	}
	if (parm->unityHyoki != OPENPARM_NONE) {
		openPacket.ax = parm->unityHyoki;
		openPacket.bx = HYKEXTRA_HYOKI;
		atok_int(CMCALL_UNITY_EXTRA, &openPacket);
	}
	if (parm->unityAtoHenkan != OPENPARM_NONE) {
		openPacket.ax = parm->unityAtoHenkan;
		openPacket.bx = HYKEXTRA_ATO_HENKAN;
		atok_int(CMCALL_UNITY_EXTRA, &openPacket);
	}
	if (parm->ruleTilde != OPENPARM_NONE || parm->ruleBackquote != OPENPARM_NONE
	    || parm->ruleAsterisk != OPENPARM_NONE) {
		/* A rule that is not given has its default: only RULE_TILDE is on. */
		openPacket.ax = RULE_TILDE;
		if (parm->ruleTilde == 0)
			openPacket.ax &= ~RULE_TILDE;
		if (parm->ruleBackquote == 1)
			openPacket.ax |= RULE_BACKQUOTE;
		if (parm->ruleAsterisk == 1)
			openPacket.ax |= RULE_ASTERISK;
		atok_int(CMCALL_CHAR_RULE, &openPacket);
	}
}

/*
 * The settings of the conversion and of the keys. A value that is too great (for inputMax also too small) is as one
 * that is not given: where a setting has a greatest value, the test with OPENPARM_NONE or OPENPARM_NONE_BYTE is
 * redundant as written.
 */
void CManager::OpenFlagSet(ATOKOPENPARM *parm)
{
	int i;

	if (parm->kanaInput != OPENPARM_NONE_BYTE && parm->kanaInput <= 1)
		engine->kanaInput = parm->kanaInput;
	if (parm->kanMode != OPENPARM_NONE_BYTE && parm->kanMode < YOMI_FIXED)
		engine->kanMode = parm->kanMode;
	if (parm->codeMode != OPENPARM_NONE_BYTE && parm->codeMode < CODEMODE_KOSU) {
		codeMode = parm->codeMode;
		if (codeMode < CODEMODE_KUTEN)
			codeMode = codeMode ^ 1; /* CMCODEMODE_* to CODEMODE_* */
	}
	if (parm->kutouten != OPENPARM_NONE_BYTE && parm->kutouten <= KUTOUTEN_ALL) {
		openPacket.ax = parm->kutouten;
		atok_int(CMCALL_KUTOUTEN, &openPacket);
	}
	if (parm->henkanMode != OPENPARM_NONE_BYTE && parm->henkanMode <= HENKANMODE_AUTO)
		engine->henkanMode = parm->henkanMode;
	if (parm->romajiBackMode != OPENPARM_NONE_BYTE && parm->romajiBackMode <= ROMAJIBACK_EIJI) {
		engine->eijiOn = 0;
		romajiBackMode = parm->romajiBackMode;
		if (romajiBackMode == ROMAJIBACK_EIJI)
			engine->eijiOn = 1;
	}
	if (parm->errMesOn != OPENPARM_NONE_BYTE && parm->errMesOn <= 1)
		errMesOn = parm->errMesOn;
	if (parm->errBeepOn != OPENPARM_NONE_BYTE && parm->errBeepOn <= 1)
		errBeepOn = parm->errBeepOn;
	if (parm->recOn != OPENPARM_NONE_BYTE && parm->recOn <= 1)
		engine->recOn = parm->recOn;
	if (parm->recRomajiRules != OPENPARM_NONE_BYTE && parm->recRomajiRules <= RECROMAJI_ALL)
		engine->recRomajiRules = parm->recRomajiRules;
	if (parm->recKanaRules != OPENPARM_NONE_BYTE
	    && parm->recKanaRules <= (RECKANA_DAKUTEN | RECKANA_TU | RECKANA_WA))
		engine->recKanaRules = parm->recKanaRules;
	if (parm->kanaLockOn != OPENPARM_NONE_BYTE && parm->kanaLockOn <= 1)
		kanaLockOn = parm->kanaLockOn;
	if (parm->spaceFncKinds != OPENPARM_NONE_BYTE && parm->spaceFncKinds <= CHARKIND_ALL)
		spaceFncKinds = parm->spaceFncKinds;
	if (parm->preReadOn != OPENPARM_NONE_BYTE && parm->preReadOn <= 1)
		preReadOn = parm->preReadOn;
	if (parm->inputMax != OPENPARM_NONE && parm->inputMax >= INPUT_MAX_MIN && parm->inputMax <= INPUT_MAX_DEFAULT)
		inputMaxOption = parm->inputMax;
	if (parm->kohoListCount != OPENPARM_NONE && parm->kohoListCount <= 0xFF)
		kohoListCount = parm->kohoListCount;
	if (parm->kohoSw2 != OPENPARM_NONE_BYTE && parm->kohoSw2 <= 1)
		kohoSw2 = parm->kohoSw2;
	if (parm->autoDecideOn != OPENPARM_NONE_BYTE && parm->autoDecideOn <= 1)
		autoDecideOn = parm->autoDecideOn;
	/* The first test should be with OPENPARM_NONE, but the second one is enough. */
	if (parm->recKutoutenRules != OPENPARM_NONE_BYTE && parm->recKutoutenRules <= RECKUTO_ALL)
		recKutoutenRules = parm->recKutoutenRules;
	if (parm->fukugoKind != OPENPARM_NONE && parm->fukugoKind <= FUKUGO_CHIMEI)
		engine->fukugoKind = parm->fukugoKind;
	if (parm->kougoMode != OPENPARM_NONE && parm->kougoMode <= 1)
		engine->kougoMode = parm->kougoMode;
	if (parm->kutoutenHenkanOn != OPENPARM_NONE && parm->kutoutenHenkanOn <= 1)
		kutoutenHenkanOn = parm->kutoutenHenkanOn;
	if (parm->kutoutenHenkanKinds != OPENPARM_NONE && parm->kutoutenHenkanKinds <= KUTOHENKAN_ALL)
		kutoutenHenkanKinds = parm->kutoutenHenkanKinds;
	if (parm->systemCmntOn != OPENPARM_NONE && parm->systemCmntOn <= 1)
		engine->systemCmntOn = parm->systemCmntOn;
	if (parm->kouseiJyoshi != OPENPARM_NONE && parm->kouseiJyoshi <= KOUSEIJYOSHI_ALL)
		engine->kouseiJyoshi = parm->kouseiJyoshi;
	if (parm->kouseiRanuki != OPENPARM_NONE && parm->kouseiRanuki <= KOUSEIRANUKI_CORRECT)
		engine->kouseiRanuki = parm->kouseiRanuki;
	if (parm->kouseiBuntai != OPENPARM_NONE && parm->kouseiBuntai <= 7) /* from 4 to 7: both styles are shown */
		engine->kouseiBuntai = parm->kouseiBuntai;
	if (parm->kouseiSyusyoku != OPENPARM_NONE && parm->kouseiSyusyoku <= 1)
		engine->kouseiSyusyoku = parm->kouseiSyusyoku;
	if (parm->kouseiUkemi != OPENPARM_NONE && parm->kouseiUkemi <= 1)
		engine->kouseiUkemi = parm->kouseiUkemi;
	if (parm->cmntOpen != OPENPARM_NONE_PTR) {
		openPacket.ax = 0;
		openPacket.bx = 0;
		openPacket.ptr1 = parm->cmntOpen;
		atok_int(CMCALL_PROOF_MARKS, &openPacket);
	}
	if (parm->cmntClose != OPENPARM_NONE_PTR) {
		openPacket.ax = 0;
		openPacket.bx = 1;
		openPacket.ptr1 = parm->cmntClose;
		atok_int(CMCALL_PROOF_MARKS, &openPacket);
	}
	if (parm->againOn != OPENPARM_NONE && parm->againOn <= 1)
		engine->againOn = parm->againOn;
	if (parm->cmntGuideOn != OPENPARM_NONE && parm->cmntGuideOn <= 1)
		cmntGuideOn = parm->cmntGuideOn;
	if (parm->tenKeyInputOn != OPENPARM_NONE && parm->tenKeyInputOn <= 1)
		tenKeyInputOn = parm->tenKeyInputOn;
	if (parm->sepaThreadOn != OPENPARM_NONE) {
		if (parm->sepaThreadOn == 0)
			sepaThreadOn = 0;
		else
			sepaThreadOn = 1;
	}
	if (parm->koteiResultKinds != OPENPARM_NONE_BYTE && parm->koteiResultKinds <= CHARKIND_ALL)
		koteiResultKinds = parm->koteiResultKinds;
	if (parm->spaceResultKinds != OPENPARM_NONE_BYTE && parm->spaceResultKinds <= CHARKIND_ALL)
		spaceResultKinds = parm->spaceResultKinds;
	if (parm->kouseiHitei != OPENPARM_NONE && parm->kouseiHitei <= 1)
		engine->kouseiHitei = parm->kouseiHitei;
	if (parm->komagireMode != OPENPARM_NONE && parm->komagireMode <= 1)
		engine->komagireMode = parm->komagireMode;
	if (parm->kakkoHenkanOn != OPENPARM_NONE && parm->kakkoHenkanOn <= 1)
		engine->kakkoHenkanOn = parm->kakkoHenkanOn;
	if (parm->bunyaOn != OPENPARM_NONE && parm->bunyaOn <= 1)
		engine->bunyaOn = parm->bunyaOn;
	if (parm->kanaLockSubOn != OPENPARM_NONE_BYTE && parm->kanaLockSubOn <= 1)
		kanaLockSubOn = parm->kanaLockSubOn;
	if (parm->userCmntOn != OPENPARM_NONE && parm->userCmntOn <= 1)
		engine->userCmntOn = parm->userCmntOn;
	if (parm->cmntKugiriOn != OPENPARM_NONE && parm->cmntKugiriOn <= 1)
		engine->cmntKugiriOn = parm->cmntKugiriOn;
	if (parm->cmntFukugoOn != OPENPARM_NONE && parm->cmntFukugoOn <= 1)
		engine->cmntFukugoOn = parm->cmntFukugoOn;
	if (parm->cmntFukugoEiOn != OPENPARM_NONE && parm->cmntFukugoEiOn <= 1)
		engine->cmntFukugoEiOn = parm->cmntFukugoEiOn;
	if (parm->cmntIndex != OPENPARM_NONE_PTR) {
		openPacket.ax = 0;
		openPacket.ptr1 = parm->cmntIndex;
		atok_int(CMCALL_PROOF_INDEX_MARK, &openPacket);
	}
	if (parm->kanaLockHanOn != OPENPARM_NONE_BYTE && parm->kanaLockHanOn <= 1)
		kanaLockHanOn = parm->kanaLockHanOn;
	if (parm->romanShiftEijiOn != OPENPARM_NONE && parm->romanShiftEijiOn <= 1)
		romanShiftEijiOn = parm->romanShiftEijiOn;
	if (parm->romanEijiReadOn != OPENPARM_NONE && parm->romanEijiReadOn <= 1)
		romanEijiReadOn = parm->romanEijiReadOn;
	if (parm->abbrevKohoOn != OPENPARM_NONE && parm->abbrevKohoOn <= 1)
		engine->abbrevKohoOn = parm->abbrevKohoOn;
	if (parm->atoHenkanKoho != OPENPARM_NONE && parm->atoHenkanKoho <= ATOKOHO_ALL)
		engine->atoHenkanKoho = parm->atoHenkanKoho;
	if (parm->keyTopKoho != OPENPARM_NONE && parm->keyTopKoho <= KEYTOPKOHO_ALL)
		engine->keyTopKoho = parm->keyTopKoho;
	if (parm->goyouCmntOn != OPENPARM_NONE && parm->goyouCmntOn <= 1)
		engine->goyouCmntOn = parm->goyouCmntOn;
	if (parm->syouhyouCmntOn != OPENPARM_NONE && parm->syouhyouCmntOn <= 1)
		engine->syouhyouCmntOn = parm->syouhyouCmntOn;
	if (parm->kanaCmntOn != OPENPARM_NONE && parm->kanaCmntOn <= 1)
		engine->kanaCmntOn = parm->kanaCmntOn;
	if (parm->kouseiCode != OPENPARM_NONE && parm->kouseiCode <= KOUSEICODE_ALL)
		engine->kouseiCode = parm->kouseiCode;
	if (parm->sijiOn != OPENPARM_NONE && parm->sijiOn <= 1)
		engine->sijiOn = parm->sijiOn;
	if (parm->verticalKeysOn != OPENPARM_NONE && parm->verticalKeysOn <= 1)
		verticalKeysOn = parm->verticalKeysOn;
	if (parm->zenHanKana != OPENPARM_NONE) {
		openPacket.ax = parm->zenHanKana;
		openPacket.bx = ZNHN_KANA;
		atok_int(CMCALL_KOHO_ZEN_HAN, &openPacket);
	}
	if (parm->zenHanAlpha != OPENPARM_NONE) {
		openPacket.ax = parm->zenHanAlpha;
		openPacket.bx = ZNHN_ALPHA;
		atok_int(CMCALL_KOHO_ZEN_HAN, &openPacket);
	}
	if (parm->zenHanDigit != OPENPARM_NONE) {
		openPacket.ax = parm->zenHanDigit;
		openPacket.bx = ZNHN_DIGIT;
		atok_int(CMCALL_KOHO_ZEN_HAN, &openPacket);
	}
	if (parm->zenHanSymbol != OPENPARM_NONE) {
		openPacket.ax = parm->zenHanSymbol;
		openPacket.bx = ZNHN_SYMBOL;
		atok_int(CMCALL_KOHO_ZEN_HAN, &openPacket);
	}
	for (i = 0; i < OPENPARM_AMET_MAX; i++) {
		if (parm->ametOn[i] != OPENPARM_NONE_BYTE) {
			openPacket.ax = parm->ametOn[i];
			openPacket.bx = i + 1;
			atok_int(CMCALL_AMET, &openPacket);
		}
	}
	if (parm->romajiOnly != -1) {
		mapMem->romajiOnly = parm->romajiOnly;
		if (mapMem->romajiOnly) {
			FKinval(FNO_MENU_ROMAJI);
			FKinval(FNO_SWITCH_KANA_INPUT);
			engine->kanaInput = 0;
		}
	}
}

void CManager::OpenAdjust()
{}

/* Takes what the keys give on this keyboard. OpenMapMemInit() has set those of the Japanese one of 106 keys. */
void CManager::OpenHardAdjust(unsigned short type)
{
	int i;
	void *resource;
	void *mem;
	unsigned char *src;

	keyboardType = type;
	switch (type) {
	case KEYBOARD_101:
		resource = AtFindResource(MI, "mapKT101", "KEYTOP101DAT");
		break;
	case KEYBOARD_AX:
	case KEYBOARD_AX_13:
		resource = AtFindResource(MI, "mapKTAX", "KEYTOPAXDAT");
		break;
	case KEYBOARD_J3100:
	case KEYBOARD_J3100_15:
		resource = AtFindResource(MI, "mapKTJ3100", "KEYTOPJ3100DAT");
		break;
	case KEYBOARD_98: /* never taken: `type` has no sign, so it is 0xFFFE */
	case KEYBOARD_98_D01:
	case KEYBOARD_98_D04:
		resource = AtFindResource(MI, "mapKT98", "KEYTOP98DAT");
		break;
	default:
		return;
	}
	if (!resource)
		goto end;
	mem = AtLoadResource(MI, resource);
	if (!mem)
		goto end;
	if ((src = (unsigned char *)AtLockResource(mem)) == 0)
		goto free;
	for (i = 0; i < KEYTOP_OWN_KOSU; i++) {
		copynum(sizeof(KEYTOP), src, &mapMem->keyTop[KEYTOP_COMMON_KOSU + i]);
		src += sizeof(KEYTOP);
	}
	AtUnlockResource(mem);
free:
	AtFreeResource(mem);
end:;
}

/*
 * With `shared`, mapMem is to be one for all the sessions of the user. There is no shared memory here (AtOpenMapMem()
 * returns 0), so in any case it is a block of this session.
 */
int CManager::OpenMapMem(unsigned short *userName, int shared)
{
	char mutexName[FILENAME_MAX_SIZE];
	unsigned char mapName[FILENAME_MAX_SIZE];
	unsigned char user[FILENAME_MAX_SIZE];
	unsigned int i;
	void *mutex;
	int opened;

	mapShared = 0;
	if (shared) {
		if (userName && userName != OPENPARM_NONE_PTR) {
			for (i = 0; i < USERNAME_MAX && userName[i]; i++)
				;
			/* A name that is too long becomes an empty one, also for the caller. */
			if (i >= USERNAME_MAX)
				userName[0] = '\0';
			UCS2toSJIS(userName, -1, user, FILENAME_MAX_SIZE);
		} else {
			user[0] = '\0';
		}
		mstrcpy((unsigned char *)mutexName, (const unsigned char *)MutexName);
		mstrcat((unsigned char *)mutexName, user);
		mstrcpy(mapName, (const unsigned char *)mapfilename);
		mstrcat(mapName, user);
		mutex = AtCreateMutex(mutexName);
		if (mutex)
			AtWaitForMutex(mutex, ATWAIT_FOREVER);
		opened = OpenMapMemSub((char *)mapName);
		if (mutex) {
			AtReleaseMutex(mutex);
			AtDestroyMutex(mutex);
		}
		if (opened) {
			mapMem->useCount++;
			return 1;
		}
	}
	mapMem = new ATOKMAPMEM;
	if (mapMem) {
		m0string(mapMem, sizeof(ATOKMAPMEM));
		return OpenMapMemInit();
	}
	return 0;
}

int CManager::OpenMapMemSub(char *name)
{
	mapHandle = AtOpenMapMem(name, sizeof(ATOKMAPMEM));
	if (!mapHandle)
		return 0;
	mapMem = (ATOKMAPMEM *)AtGetMapPtr(mapHandle, sizeof(ATOKMAPMEM));
	if (!mapMem)
		return 0;
	mapShared = 1;
	return OpenMapMemInit();
}

/* Copies the tables of the resources in mapMem, with an empty table of the romaji. On an error mapMem goes away. */
int CManager::OpenMapMemInit()
{
	int i;
	void *resource;
	void *mem;
	unsigned char *src;
	int size;

	mapMem->useCount = 0;
	mapMem->romaKana.num = 0;
	mapMem->romaKana.flags = ROMAKANA_IGNORE_CASE;

	resource = AtFindResource(MI, "mapFKEYINDEX", "FKEYASSIGNINDEX");
	if (!resource)
		goto error;
	mem = AtLoadResource(MI, resource);
	if (!mem)
		goto error;
	if ((src = (unsigned char *)AtLockResource(mem)) == 0)
		goto free;
	/* The size is in bytes: twice as much is copied, up to the first keys of fkeyAssign, that is filled next. */
	copynum_w(sizeof(mapMem->fkeyIndex), (unsigned short *)src, (unsigned short *)mapMem->fkeyIndex);
	AtUnlockResource(mem);
	AtFreeResource(mem);

	resource = AtFindResource(MI, "mapFKEYASSIGNDATA", "FKEYASSIGNDATA");
	if (!resource)
		goto error;
	mem = AtLoadResource(MI, resource);
	if (!mem)
		goto error;
	if ((src = (unsigned char *)AtLockResource(mem)) == 0)
		goto free;
	size = AtSizeofResource(MI, resource);
	copynum_w((unsigned short)size / 2, (unsigned short *)src, (unsigned short *)mapMem->fkeyAssign);
	AtUnlockResource(mem);
	AtFreeResource(mem);

	resource = AtFindResource(MI, "mapFKEYASSIGNDATA", "VFKEYASSIGNDATA");
	if (!resource)
		goto error;
	mem = AtLoadResource(MI, resource);
	if (!mem)
		goto error;
	if ((src = (unsigned char *)AtLockResource(mem)) == 0)
		goto free;
	size = AtSizeofResource(MI, resource);
	copynum_w((unsigned short)size / 2, (unsigned short *)src, (unsigned short *)mapMem->vfkeyAssign);
	AtUnlockResource(mem);
	AtFreeResource(mem);

	resource = AtFindResource(MI, "mapFKEYSTATETABLE", "FKEYSTATETABLE");
	if (!resource)
		goto error;
	mem = AtLoadResource(MI, resource);
	if (!mem)
		goto error;
	if ((src = (unsigned char *)AtLockResource(mem)) == 0)
		goto free;
	copynum_w(sizeof(mapMem->fkeyState) / 2, (unsigned short *)src, (unsigned short *)mapMem->fkeyState);
	AtUnlockResource(mem);
	AtFreeResource(mem);

	SetVerticalKeyAssign();
	SetFunctionKeyInfo();

	resource = AtFindResource(MI, "mapTUDURI", "TUDURI");
	if (!resource)
		goto error;
	mem = AtLoadResource(MI, resource);
	if (!mem)
		goto error;
	if ((src = (unsigned char *)AtLockResource(mem)) == 0)
		goto free;
	copynum_w(sizeof(mapMem->tuduri) / 2, (unsigned short *)src, mapMem->tuduri[0]);
	AtUnlockResource(mem);
	AtFreeResource(mem);

	resource = AtFindResource(MI, "mapKTCMN", "KEYTOPCMNDAT");
	if (!resource)
		goto error;
	mem = AtLoadResource(MI, resource);
	if (!mem)
		goto error;
	if ((src = (unsigned char *)AtLockResource(mem)) == 0)
		goto free;
	for (i = 0; i < KEYTOP_COMMON_KOSU; i++) {
		copynum(sizeof(KEYTOP), src, &mapMem->keyTop[i]);
		src += sizeof(KEYTOP);
	}
	AtUnlockResource(mem);
	AtFreeResource(mem);

	resource = AtFindResource(MI, "mapKT106", "KEYTOP106DAT");
	if (!resource)
		goto error;
	mem = AtLoadResource(MI, resource);
	if (!mem)
		goto error;
	if ((src = (unsigned char *)AtLockResource(mem)) == 0)
		goto free;
	for (i = 0; i < KEYTOP_OWN_KOSU; i++) {
		copynum(sizeof(KEYTOP), src, &mapMem->keyTop[KEYTOP_COMMON_KOSU + i]);
		src += sizeof(KEYTOP);
	}
	AtUnlockResource(mem);
	AtFreeResource(mem);

	mapMem->romajiOnly = 0;
	return 1;

free:
	AtFreeResource(mem);
error:
	CloseMapMem();
	return 0;
}

void CManager::CloseMapMem()
{
	if (mapMem) {
		if (mapShared) {
			AtUnmapViewOfFile(mapMem);
			AtDestroyMapMem(mapHandle);
		} else {
			delete mapMem;
		}
	}
	mapMem = 0;
}

/*
 * Gives or takes the tables of the user. The keys: CX and DX are the entries of FKEYINDEX (PTR1) and of FKEYASSIGN
 * (PTR2). The romaji: PTR1 and PTR2 are the number of the pairs and the flags, PTR3 the index, PTR4 the pairs and PTR5
 * their text; with CUSTOM_GET the client says how much it can take: DX entries of the index, EX pairs, FX characters.
 */
void CManager::setATOKCstmdata(_tagATOKCEPACKET *packet, unsigned short ask)
{
	if (packet->bx == CUSTOM_KEYS) {
		unsigned short i;
		unsigned short indexNum;
		unsigned short assignNum;
		FKEYINDEX *index;
		FKEYASSIGN *assign;

		if (ask == CUSTOM_GET) {
			indexNum = FKEYINDEX_MAX;
			if (indexNum > packet->cx)
				indexNum = packet->cx;
			assignNum = FKEYASSIGN_MAX;
			if (assignNum > packet->dx)
				assignNum = packet->dx;
			index = (FKEYINDEX *)packet->ptr1;
			assign = (FKEYASSIGN *)packet->ptr2;
			for (i = 0; i < indexNum; i++) {
				index[i].start = mapMem->fkeyIndex[i].start;
				index[i].end = mapMem->fkeyIndex[i].end;
			}
			for (i = 0; i < assignNum; i++) {
				assign[i].key[0] = mapMem->fkeyAssign[i].key[0];
				assign[i].key[1] = mapMem->fkeyAssign[i].key[1];
				assign[i].key[2] = mapMem->fkeyAssign[i].key[2];
				assign[i].key[3] = mapMem->fkeyAssign[i].key[3];
				assign[i].fno = mapMem->fkeyAssign[i].fno;
			}
		} else {
			indexNum = packet->cx;
			if (indexNum > FKEYINDEX_MAX)
				indexNum = FKEYINDEX_MAX;
			assignNum = packet->dx;
			if (assignNum > FKEYASSIGN_MAX)
				assignNum = FKEYASSIGN_MAX;
			index = (FKEYINDEX *)packet->ptr1;
			assign = (FKEYASSIGN *)packet->ptr2;
			for (i = 0; i < indexNum; i++) {
				mapMem->fkeyIndex[i].start = index[i].start;
				mapMem->fkeyIndex[i].end = index[i].end;
			}
			for (i = 0; i < assignNum; i++) {
				mapMem->fkeyAssign[i].key[0] = assign[i].key[0];
				mapMem->fkeyAssign[i].key[1] = assign[i].key[1];
				mapMem->fkeyAssign[i].key[2] = assign[i].key[2];
				mapMem->fkeyAssign[i].key[3] = assign[i].key[3];
				mapMem->fkeyAssign[i].fno = assign[i].fno;
			}
			SetVerticalKeyAssign();
			SetFunctionKeyInfo();
		}
	} else if (packet->bx == CUSTOM_ROMAJI) {
		if (ask == CUSTOM_GET) {
			unsigned long num;
			unsigned long textLen;

			if (packet->dx < ROMAKANA_INDEX_KOSU) {
				packet->ax = CMAX_ERROR;
				return;
			}
			copynum(sizeof(mapMem->romaKana.index), mapMem->romaKana.index, packet->ptr3);
			num = mapMem->romaKana.num;
			if (packet->ex < num || num == 0) {
				packet->ax = CMAX_ERROR;
				return;
			}
			copynum(num * sizeof(tag_RomaKanaPair), mapMem->romaKana.pair, packet->ptr4);
			textLen = mapMem->romaKana.pair[num - 1].pos + mapMem->romaKana.pair[num - 1].romaLen
			    + mapMem->romaKana.pair[num - 1].kanaLen;
			if (packet->fx < textLen) {
				packet->ax = CMAX_ERROR;
				return;
			}
			copynum(textLen * 2, mapMem->romaKana.text, packet->ptr5);
			*(unsigned long *)packet->ptr1 = mapMem->romaKana.num;
			*(unsigned long *)packet->ptr2 = mapMem->romaKana.flags;
			packet->ax = mapMem->romaKana.num;
		} else {
			romaKana->EraseAll();
			if (romaKana->AddStructFormat(*(unsigned long *)packet->ptr1, *(unsigned long *)packet->ptr2,
			        (unsigned long *)packet->ptr3, (tag_RomaKanaPair *)packet->ptr4,
			        (unsigned short *)packet->ptr5))
				packet->ax = mapMem->romaKana.num;
			else
				packet->ax = CMAX_ERROR;
			romaKana->AddOldKutouten(mapMem->kutouten);
		}
	} else {
		packet->ax = CMAX_ERROR;
	}
}

/* Makes fkeyAssignVertical from fkeyAssign: the arrows of the functions of VerticalFKeyCnvTbl turn. */
void CManager::SetVerticalKeyAssign()
{
	unsigned short no;
	unsigned short fno;
	unsigned short key;
	unsigned short *rule;
	int i;
	int j;
	unsigned short num = mapMem->fkeyIndex[FKEYINDEX_MAX - 1].end;

	copynum(sizeof(mapMem->fkeyAssign), mapMem->fkeyAssign, mapMem->fkeyAssignVertical);
	for (no = 0; no < num; no++) {
		i = 0;
		for (;;) {
			if ((fno = VerticalFKeyCnvTbl[i++]) == FKEYCNV_END)
				break;
			if (mapMem->fkeyAssign[no].fno == fno) {
				for (j = 0; j < FKEYASSIGN_KEY_MAX; j++) {
					key = mapMem->fkeyAssign[no].key[j] & KEYCODE_MASK;
					for (rule = VerticalConvRule; rule[0] != FKEYCNV_END; rule += 2) {
						if (rule[0] == key) {
							mapMem->fkeyAssignVertical[no].key[j] =
							    (mapMem->fkeyAssignVertical[no].key[j] & ~KEYCODE_MASK)
							    | rule[1];
							break;
						}
					}
				}
				break;
			}
		}
	}
}

void CManager::SetFunctionKeyInfo()
{
	int state;
	unsigned short no;

	for (state = 0; state < ATMODESTATE_KOSU; state++) {
		for (no = 0; no < FUNCTIONKEY_KOSU; no++)
			mapMem->functionKeyNo[state][0][no] =
			    GetFkeynoFromAAJ(VKEY_F1 + no, AtModeStateNo_FngStateBitTbl[state]);
		for (no = 0; no < FUNCTIONKEY_KOSU; no++)
			mapMem->functionKeyNo[state][1][no] =
			    GetFkeynoFromAAJ((KEYCODE_SHIFT | VKEY_F1) + no, AtModeStateNo_FngStateBitTbl[state]);
		for (no = 0; no < FUNCTIONKEY_KOSU; no++)
			mapMem->functionKeyNo[state][2][no] =
			    GetFkeynoFromAAJ((KEYCODE_CONTROL | VKEY_F1) + no, AtModeStateNo_FngStateBitTbl[state]);
		for (no = 0; no < FUNCTIONKEY_KOSU; no++)
			mapMem->functionKeyNo[state][3][no] = GetFkeynoFromAAJ(
			    (KEYCODE_CONTROL | KEYCODE_SHIFT | VKEY_F1) + no, AtModeStateNo_FngStateBitTbl[state]);
	}
}
