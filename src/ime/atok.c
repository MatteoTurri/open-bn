/*
 * ATOK engine client: loads the two engine modules (atokcodeconv.so and
 * atok12engine.so) with dlopen, configures a session and exchanges
 * messages with it for the front-end processor.
 */

#include <pwd.h>
#include <unistd.h>
#include <dlfcn.h>
#include "textim_debug.h"
#include "atok.h"
#include "atok_tables.h"
#include "fepbar.h"
#include "feplist.h"
#include "fepmain.h"
#include "modules/atok12engine/atokcepacket.h"
#include "modules/atok12engine/atokopenparm.h"
#include "modules/atok12engine/customdata.h"
#include <string.h>

typedef void *AtokHandle;

typedef struct _tagATOKCEPACKET AtokPacket;

#define ATOK_KEY_NONE 0xffff  /* no key, as in the key maps; sent before and after the requests that are not a key */

static AtokHandle g_atokHandle = 0;
static int g_atokInited = 0;  /* atok_connect succeeded */
int atok_havepreedit, atok_preeditcurpos, atok_halfchar_flag;
static int g_atokModeActive;  /* the conversion is on */

static AtokPacket g_atokMsg;  /* the calls of a session: its answers stay for the next one */

/* The candidates as the engine gives them: the texts, one after the other, their lengths,
 * and how many characters of the reading are attached words (fuzokugo), which bn does not use. */
static unsigned char g_candLenSrc[FEPLIST_MAX_CANDS];
static unsigned char g_candFuzoLen[FEPLIST_MAX_CANDS];
static short g_candTextBuf[JIKOHOTEXT_SIZE / sizeof(short)];
static int g_candLenOut[FEPLIST_MAX_CANDS];
static short *g_candPtrOut[FEPLIST_MAX_CANDS];

const char szAtokEnginePath[] = "/usr/lib/locale/ja/atokserver/";
const char szAtokUsersBasePath[] = "/var/locale/ja/atokserver/users/";

void *atok_handle = 0;
void *conv_handle = 0;
int (*pAtokEngineAttach)(void *, void *);
int (*pAtokEngineDettach)(void);
AtokHandle (*pAtokCreateSession)(void *);
void (*pAtokDestroySession)(AtokHandle);
int (*pAtokCommunicate)(int code, AtokHandle h, void *msg);
void *psjis2ucs;
void *pucs2sjis;
void *peuc2ucs;
void *pucs2euc;

/* Loads the code converter and engine modules and resolves their
 * symbols. */
static int atok_connect(void)
{
	char path[4416];

	strcpy(path, szAtokEnginePath);
	strcat(path, "atokcodeconv.so");
	conv_handle = dlopen(path, RTLD_LAZY);
	if (conv_handle == 0)
		return 0;
	psjis2ucs = dlsym(conv_handle, "sjis2ucs");
	pucs2sjis = dlsym(conv_handle, "ucs2sjis");
	peuc2ucs = dlsym(conv_handle, "euc2ucs");
	pucs2euc = dlsym(conv_handle, "ucs2euc");
	if (psjis2ucs == 0 || pucs2sjis == 0 || peuc2ucs == 0 || pucs2euc == 0) {
		dlclose(conv_handle);
		conv_handle = 0;
		return 0;
	}

	strcpy(path, szAtokEnginePath);
	strcat(path, "atok12engine.so");
	atok_handle = dlopen(path, RTLD_LAZY);
	if (atok_handle == 0) {
		dlclose(conv_handle);
		conv_handle = 0;
		return 0;
	}
	pAtokEngineAttach = dlsym(atok_handle, "AtokEngineAttach");
	pAtokEngineDettach = dlsym(atok_handle, "AtokEngineDettach");
	pAtokCreateSession = dlsym(atok_handle, "AtokCreateSession");
	pAtokDestroySession = dlsym(atok_handle, "AtokDestroySession");
	pAtokCommunicate = dlsym(atok_handle, "AtokCommunicate");
	if (pAtokEngineAttach == 0 || pAtokEngineDettach == 0 || pAtokCreateSession == 0 || pAtokDestroySession == 0
	    || pAtokCommunicate == 0) {
		dlclose(atok_handle);
		atok_handle = 0;
		dlclose(conv_handle);
		conv_handle = 0;
		return 0;
	}
	return pAtokEngineAttach(psjis2ucs, pucs2sjis);
}

/* Reads at most maxlen characters from the cursor *pp and parses them as
 * hex. Returns 0xFFFF if the cursor is null or at the end of the string. */
static int unicode_readhex(unsigned char **pp, int maxlen)
{
	unsigned char *p;
	int i;
	int val;

	p = *pp;
	if (p == 0 || *p == 0)
		return 0xffff;
	{
		char buf[maxlen + 1];

		i = 0;
		while (i < maxlen && *p != 0)
			buf[i++] = *p++;
		buf[i] = 0;
		sscanf(buf, "%x", &val);
	}
	*pp = p;
	return val;
}

/* A key map in text: the FKEYINDEX of each state of the input, then the FKEYASSIGN of the
 * functions of each state, ATOK_KEY_NONE for a key that a function does not have. */
#define ATOK_KEYINDEX_SHORTS (sizeof(struct FKEYINDEX) / sizeof(short))
#define ATOK_KEYASSIGN_SHORTS (sizeof(struct FKEYASSIGN) / sizeof(short))

/* Parses a key map from 4-digit hex fields. Returns the number of FKEYASSIGN. */
static int unicode_parsetable(unsigned char *s, unsigned short *keyIndex, unsigned short *keyData)
{
	unsigned int i;
	unsigned short *d;

	if (s == 0)
		return 0;

	i = 0;
	d = keyIndex;
	do {
		if (*s == 0)
			return 0;
		d[0] = unicode_readhex(&s, 4);
		d[1] = unicode_readhex(&s, 4);
		d += ATOK_KEYINDEX_SHORTS;
		i++;
	} while (i < FKEYINDEX_MAX);

	i = 0;
	d = keyData;
	do {
		if (*s == 0)
			break;
		d[0] = unicode_readhex(&s, 4);
		d[1] = unicode_readhex(&s, 4);
		d[2] = unicode_readhex(&s, 4);
		d[3] = unicode_readhex(&s, 4);
		d[4] = unicode_readhex(&s, 4);
		d += ATOK_KEYASSIGN_SHORTS;
		i++;
	} while (i < FKEYASSIGN_MAX);

	return i;
}

/* Parses a romaji table from hex fields. Returns the number of pairs. */
static int unicode_parseblob(unsigned char *s, struct tag_RomaKanaInfo *t)
{
	unsigned int i;
	unsigned int n;

	if (s == 0 || t == 0)
		return 0;

	t->num = unicode_readhex(&s, 8);
	t->flags = unicode_readhex(&s, 8);

	i = 0;
	do {
		t->index[i] = unicode_readhex(&s, 8);
		i++;
	} while (i < ROMAKANA_INDEX_KOSU);

	i = 0;
	n = t->num;
	if (n != 0) {
		do {
			t->pair[i].pos = unicode_readhex(&s, 4);
			t->pair[i].romaLen = unicode_readhex(&s, 2);
			t->pair[i].kanaLen = unicode_readhex(&s, 2);
			i++;
		} while (i < n);
	}

	n = t->pair[i - 1].pos + t->pair[i - 1].romaLen + t->pair[i - 1].kanaLen;
	if (n != 0) {
		i = 0;
		do {
			t->text[i] = unicode_readhex(&s, 4);
			i++;
		} while (i < n);
	}

	return t->num;
}

/* The settings given to pAtokCreateSession, with 96 bytes that this engine does not read. */
struct AOP12Conf {
	/* 0x000 */ struct ATOKOPENPARM parm;
	/* 0x3A0 */ unsigned char unused[96];
}; /* size = 0x400 */

struct AOP12Conf stAOP12_conf;
unsigned short stAOP12_keyindex[FKEYINDEX_MAX * ATOK_KEYINDEX_SHORTS];
unsigned short stAOP12_keydata[FKEYASSIGN_MAX * ATOK_KEYASSIGN_SHORTS];
struct tag_RomaKanaInfo stAOP12_romainfo;
char szUserName[4095];
unsigned short wzUserName[4095];
char szAtokDicPath[4095];
char szUsrDicName1[4095];
char szUsrDicName2[4095];
char szUsrDicName3[4095];
char szUsrDicName4[4095];
char szSystemDicName1[4095];
char szSystemDicName2[4095];
char szSystemDicName3[4095];
char szSystemDicName4[4095];
char szSystemDicName5[4095];
unsigned short szDummyName[1] = { 0 };

/* Fills stAOP12_conf, the settings of the engine, and parses the key map and the romaji
 * table: those of the PS2 IME if keyBind is 0, else those of ATOK. inputMax: the characters
 * that the text can have before it is decided, 0 for the default of the engine. */
static int atok_bind(int keyBind, int inputMax)
{
	struct passwd *pw;
	struct passwd pwbuf; /* unused, but part of the layout */
	char buf[1024];  /* unused, but part of the layout */
	int i;

	pw = getpwuid(getuid());
	printf(" <UserName=%s>\n", pw->pw_name);
	strcpy(szUserName, pw->pw_name);
	for (i = 0;; i++) {
		wzUserName[i] = szUserName[i];
		if (szUserName[i] == 0)
			break;
	}
	strcpy(szAtokDicPath, szAtokUsersBasePath);
	strcat(szAtokDicPath, szUserName);
	strcat(szAtokDicPath, "/");

	memset(&stAOP12_conf, OPENPARM_NONE_BYTE, sizeof(stAOP12_conf));
	stAOP12_conf.parm.sharedMem = 0;
	stAOP12_conf.parm.userName = wzUserName;
	stAOP12_conf.parm.hostName = 0;
	stAOP12_conf.parm.keyboard = KEYBOARD_106;
	stAOP12_conf.parm.sepaThreadOn = 0;
	stAOP12_conf.parm.kanaInput = 0;
	stAOP12_conf.parm.kanMode = YOMI_HIRAGANA;
	stAOP12_conf.parm.codeMode = CMCODEMODE_SJIS;
	stAOP12_conf.parm.kutouten = KUTOUTEN_ALL;
	stAOP12_conf.parm.henkanMode = HENKANMODE_BUNSETU;
	stAOP12_conf.parm.romajiBackMode = ROMAJIBACK_EIJI;
	stAOP12_conf.parm.errMesOn = 1;
	stAOP12_conf.parm.recOn = 0;
	stAOP12_conf.parm.recRomajiRules = RECROMAJI_ALL;
	stAOP12_conf.parm.recKanaRules = RECKANA_DAKUTEN | RECKANA_TU | RECKANA_WA;
	stAOP12_conf.parm.spaceFncKinds = CHARKIND_ALL;
	stAOP12_conf.parm.preReadOn = 1;
	stAOP12_conf.parm.kohoListCount = 2;
	stAOP12_conf.parm.koteiResultKinds = 0;
	stAOP12_conf.parm.spaceResultKinds = CHARKIND_HIRAGANA | CHARKIND_KATAKANA | CHARKIND_ALPHA;
	stAOP12_conf.parm.recKutoutenRules = RECKUTO_ALL;
	stAOP12_conf.parm.fukugoKind = FUKUGO_ALL;
	stAOP12_conf.parm.kougoMode = 0;
	stAOP12_conf.parm.kutoutenHenkanOn = 0;
	stAOP12_conf.parm.kutoutenHenkanKinds = KUTOHENKAN_KUTEN | KUTOHENKAN_QUESTION | KUTOHENKAN_EXCLAMATION;
	stAOP12_conf.parm.systemCmntOn = 0;
	stAOP12_conf.parm.kouseiJyoshi = KOUSEIJYOSHI_ALL;
	stAOP12_conf.parm.kouseiRanuki = KOUSEIRANUKI_SHOW;
	stAOP12_conf.parm.kouseiBuntai = KOUSEIBUNTAI_NONE;
	stAOP12_conf.parm.kouseiSyusyoku = 1;
	stAOP12_conf.parm.tenKeyInputOn = 0;
	stAOP12_conf.parm.komagireMode = KOMAGIRE_AUTO;
	stAOP12_conf.parm.kouseiHitei = 1;
	stAOP12_conf.parm.userCmntOn = 1;
	stAOP12_conf.parm.ruleTilde = 1;
	stAOP12_conf.parm.ruleBackquote = 0;
	stAOP12_conf.parm.ruleAsterisk = 0;
	stAOP12_conf.parm.unityOn = 0;
	stAOP12_conf.parm.unityKana = 0;
	stAOP12_conf.parm.unityAlpha = HYKTYPE_HAN;
	stAOP12_conf.parm.unityDigit = HYKTYPE_HAN;
	stAOP12_conf.parm.unityReading = 0;
	stAOP12_conf.parm.unityHyoki = 0;
	stAOP12_conf.parm.unityAtoHenkan = 0;
	stAOP12_conf.parm.abbrevKohoOn = 0;
	stAOP12_conf.parm.atoHenkanKoho = ATOKOHO_HIRAGANA | ATOKOHO_KATAKANA | ATOKOHO_ALPHA_HAN;
	stAOP12_conf.parm.keyTopKoho = 0;
	stAOP12_conf.parm.goyouCmntOn = 1;
	stAOP12_conf.parm.syouhyouCmntOn = 0;
	stAOP12_conf.parm.kanaCmntOn = 1;
	stAOP12_conf.parm.kouseiCode = KOUSEICODE_NOT_JIS;
	stAOP12_conf.parm.zenHanKana = 0;
	stAOP12_conf.parm.zenHanAlpha = 0;
	stAOP12_conf.parm.zenHanDigit = 0;
	stAOP12_conf.parm.zenHanSymbol = 0;
	if (inputMax > 0) {
		if (inputMax < INPUT_MAX_MIN)
			inputMax = INPUT_MAX_MIN;
		if (inputMax > INPUT_MAX_DEFAULT)
			inputMax = INPUT_MAX_DEFAULT;
		stAOP12_conf.parm.inputMax = inputMax;
	}

	strcpy(szUsrDicName1, szAtokDicPath);
	strcpy(szUsrDicName2, szUsrDicName1);
	strcpy(szUsrDicName3, szUsrDicName1);
	strcpy(szUsrDicName4, szUsrDicName1);
	strcpy(szSystemDicName1, szUsrDicName1);
	strcpy(szSystemDicName2, szUsrDicName1);
	strcpy(szSystemDicName3, szUsrDicName1);
	strcpy(szSystemDicName4, szUsrDicName1);
	strcpy(szSystemDicName5, szUsrDicName1);
	strcat(szUsrDicName1, "atok12u1.dic");
	strcat(szUsrDicName2, "atok12u2.dic");
	strcat(szUsrDicName3, "atok12u3.dic");
	strcat(szUsrDicName4, "atok12u4.dic");
	strcat(szSystemDicName1, "atok12.dic");
	strcat(szSystemDicName2, "atok12tk.dic");
	strcat(szSystemDicName3, "atok12y7.dic");
	strcat(szSystemDicName4, "facemi12.dic");
	strcat(szSystemDicName5, "atok12yc.dic");

	stAOP12_conf.parm.systemDicNo = 0;
	stAOP12_conf.parm.dicShared = 0;
	stAOP12_conf.parm.okuriMode = 0;
	for (i = 0; i < DICSET_KOSU; i++) {
		stAOP12_conf.parm.dicTitle[i] = szDummyName;
		stAOP12_conf.parm.dicUser[i] = (unsigned char *)szDummyName;
		stAOP12_conf.parm.dicSystem[i] = (unsigned char *)szDummyName;
		stAOP12_conf.parm.dicAssist1[i] = (unsigned char *)szDummyName;
		stAOP12_conf.parm.dicAssist2[i] = (unsigned char *)szDummyName;
		stAOP12_conf.parm.dicAssist3[i] = (unsigned char *)szDummyName;
		stAOP12_conf.parm.dicAssist4[i] = (unsigned char *)szDummyName;
		stAOP12_conf.parm.dicGakuMode[i] = 1;
		stAOP12_conf.parm.dicAppendCaps[i] = 1;
		stAOP12_conf.parm.dicAiGakuMode[i] = AIGAKU_ALL;
		stAOP12_conf.parm.dicAutoAppend[APPENDWORD_KUGIRI][i] = AUTOAPPEND_TMP_USER;
		stAOP12_conf.parm.dicAutoAppend[APPENDWORD_FUKUGO][i] = AUTOAPPEND_USER;
		stAOP12_conf.parm.dicAutoAppend[APPENDWORD_MITOROKU][i] = AUTOAPPEND_USER;
		stAOP12_conf.parm.dicAutoAppend[APPENDWORD_ATO_EIJI][i] = AUTOAPPEND_USER;
		stAOP12_conf.parm.dicAutoAppend[APPENDWORD_ATO_KATA][i] = AUTOAPPEND_USER;
		stAOP12_conf.parm.dicAutoAppend[APPENDWORD_ATO_HIRA][i] = AUTOAPPEND_USER;
		stAOP12_conf.parm.dicAutoAppend[APPENDWORD_FUKUGO_EI][i] = AUTOAPPEND_TMP_USER;
	}
	stAOP12_conf.parm.dicUser[0] = (unsigned char *)szUsrDicName1;
	stAOP12_conf.parm.dicUser[1] = (unsigned char *)szUsrDicName2;
	stAOP12_conf.parm.dicUser[2] = (unsigned char *)szUsrDicName3;
	stAOP12_conf.parm.dicUser[3] = (unsigned char *)szUsrDicName4;
	stAOP12_conf.parm.dicSystem[0] = (unsigned char *)szSystemDicName1;
	stAOP12_conf.parm.dicSystem[1] = (unsigned char *)szSystemDicName2;
	stAOP12_conf.parm.dicSystem[2] = (unsigned char *)szSystemDicName3;
	stAOP12_conf.parm.dicSystem[3] = (unsigned char *)szSystemDicName4;
	stAOP12_conf.parm.dicAssist1[2] = (unsigned char *)szSystemDicName5;

	if (keyBind == 0) {
		stAOP12_conf.parm.romanShiftEijiOn = 1;
		memset(stAOP12_keydata, 0, sizeof(stAOP12_keydata));
		unicode_parsetable(ps2ime_key, stAOP12_keyindex, stAOP12_keydata);
		memset(&stAOP12_romainfo, 0, sizeof(stAOP12_romainfo));
		unicode_parseblob(ps2ime_roma, &stAOP12_romainfo);
	} else {
		stAOP12_conf.parm.romanShiftEijiOn = 0;
		memset(stAOP12_keydata, 0, sizeof(stAOP12_keydata));
		unicode_parsetable(atok12n_key, stAOP12_keyindex, stAOP12_keydata);
		memset(&stAOP12_romainfo, 0, sizeof(stAOP12_romainfo));
		unicode_parseblob(atok12n_roma, &stAOP12_romainfo);
	}
	return 1;
}

/* Fetches the candidate list from the engine into the g_cand* tables and
 * hands it to feplist, or closes or moves the list. */
__inline__ void atok_setcandlist(AtokHandle h, AtokPacket *info)
{
	unsigned short flags = info->dispFlags;

	if (flags & (DISPFLAG_KOHO_OPEN | DISPFLAG_KOHO_CHANGE)) {
		int i, off;

		feplist_open();

		g_atokMsg.ax = CMAX_ASK;
		g_atokMsg.ptr2 = g_candTextBuf;
		g_atokMsg.ptr3 = g_candLenSrc;
		g_atokMsg.ptr4 = g_candFuzoLen;
		pAtokCommunicate(CMCALL_KOHO_NO, h, &g_atokMsg);

		off = 0;
		for (i = 0; i < g_atokMsg.dx; i++) {
			g_candLenOut[i] = g_candLenSrc[i];
			g_candPtrOut[i] = g_candTextBuf + off;
			off += g_candLenSrc[i];
		}
		feplist_setstring(info->kohoCur, info->kohoNum, g_candLenOut, g_candPtrOut);
	} else if (flags & DISPFLAG_KOHO_CLOSE) {
		feplist_close();
	} else {
		feplist_setcurrent(info->kohoCur, info->kohoNum);
	}
}

/* Sends request code and handles the result: a key given back, the committed text, the
 * preedit, the candidate list and the input mode. Returns 1 if the engine updated its state. */
int atok_cmmu(AtokHandle h, int code, AtokPacket *msg)
{
	unsigned int result;
	unsigned short flags;

	if (!pAtokCommunicate(code & 0xffff, h, msg))
		return 0;

	result = msg->result;
	switch (result) {
	case CMRES_GUIDE | GUIDE_BYTE(GUIDE_APPEND_WORD):  /* nothing to do */
		break;
	case 0x100:  /* nothing to do for these, which the engine never gives */
	case 0x9000:
	case 0xa000:
	case 0xb000:
		break;
	case CMRES_ASK_HISTORY:  /* bn has no history to give */
		msg->ptr1 = 0;
		msg->ptr2 = 0;
		pAtokCommunicate(CMCALL_RESULT_CLASS, h, msg);
		break;
	case CMRES_KEY:
		if (msg->outKey != CMKEY_UNICODE)
			fepmain_recvkey(msg->outKey);
		else
			fepmain_recvucs2(msg->ch);
		break;
	}

	if (msg->dispChanged == 0)
		return 0;

	if (msg->dispFlags & DISPFLAG_DECIDE)
		fepmain_setcommit(msg->decideLen, msg->decideText);
	if (msg->dispFlags & DISPFLAG_TEXT)
		fepmain_setpreedit(msg->dispLen, msg->dispText, msg->dispAttr);

	flags = msg->dispFlags;
	if ((flags & (DISPFLAG_KOHO_OPEN | DISPFLAG_KOHO_CLOSE | DISPFLAG_KOHO_CHANGE))
	    || (msg->guide & 0xff) == GUIDE_BYTE(GUIDE_KOHO) || (msg->guide & 0xff) == GUIDE_BYTE(GUIDE_KOHO_AGAIN))
		atok_setcandlist(h, msg);

	atok_havepreedit = g_atokMsg.dispLen != 0;
	atok_preeditcurpos = g_atokMsg.cursor;

	if (msg->dispChanged == 0)
		return 0;

	switch (g_atokMsg.statusAndRotMode & 0xff) {
	case 0:  /* the input was never turned on */
		atok_halfchar_flag = 1;
		fepbar_disp_mode(FEPBAR_MODE_DIRECT);
		return 1;
	case ROTMODE_HANKAKU:
		atok_halfchar_flag = 1;
		fepbar_disp_mode(FEPBAR_MODE_DIRECT);
		return 1;
	case ROTMODE_KANJI:
		atok_halfchar_flag = 0;
		if (g_atokMsg.charMode & YOMI_HIRAGANA) {
			if (g_atokMsg.charMode & YOMI_FIXED)
				fepbar_disp_mode(FEPBAR_MODE_FIXED + FEPBAR_MODE_HIRAGANA);
			else
				fepbar_disp_mode(FEPBAR_MODE_HIRAGANA);
		}

		if (g_atokMsg.charMode & YOMI_KATAKANA) {
			if (g_atokMsg.charMode & YOMI_HAN) {
				if (g_atokMsg.charMode & YOMI_FIXED)
					fepbar_disp_mode(FEPBAR_MODE_FIXED + FEPBAR_MODE_HALF_KATAKANA);
				else
					fepbar_disp_mode(FEPBAR_MODE_HALF_KATAKANA);
			} else {
				if (g_atokMsg.charMode & YOMI_FIXED)
					fepbar_disp_mode(FEPBAR_MODE_FIXED + FEPBAR_MODE_KATAKANA);
				else
					fepbar_disp_mode(FEPBAR_MODE_KATAKANA);
			}
		}

		if (g_atokMsg.charMode & YOMI_ALPHA) {
			if (g_atokMsg.charMode & YOMI_HAN) {
				if (g_atokMsg.charMode & YOMI_FIXED)
					fepbar_disp_mode(FEPBAR_MODE_FIXED + FEPBAR_MODE_HALF_ALNUM);
				else
					fepbar_disp_mode(FEPBAR_MODE_HALF_ALNUM);
			} else {
				if (g_atokMsg.charMode & YOMI_FIXED)
					fepbar_disp_mode(FEPBAR_MODE_FIXED + FEPBAR_MODE_ALNUM);
				else
					fepbar_disp_mode(FEPBAR_MODE_ALNUM);
			}
		}
		break;
	default:
		atok_halfchar_flag = 1;
		fepbar_disp_mode(FEPBAR_MODE_DIRECT);
		break;
	}
	return 1;
}

int atok_sendmsg(int type, int code)
{
	unsigned short c = (unsigned short)code;
	AtokHandle h = g_atokHandle;

	if (!h)
		return 0;

	switch (type) {
	case ATOK_SEND_KEY:
		g_atokMsg.key = c;
		g_atokMsg.ch = 0;
		atok_cmmu(h, CMCALL_TRANS, &g_atokMsg);
		break;
	case ATOK_SEND_UCS2:
		g_atokMsg.key = CMKEY_UNICODE;
		g_atokMsg.ch = c;
		atok_cmmu(h, CMCALL_TRANS, &g_atokMsg);
		break;
	case ATOK_SEND_CLEAR:
		atok_sendmsg(ATOK_SEND_KEY, ATOK_KEY_NONE);
		while (atok_havepreedit) {
			g_atokMsg.key = FEP_KEY_ESCAPE;
			g_atokMsg.ch = 0;
			atok_cmmu(h, CMCALL_TRANS, &g_atokMsg);
		}
		atok_sendmsg(ATOK_SEND_KEY, ATOK_KEY_NONE);
		break;
	case ATOK_SEND_SELECT:
		atok_sendmsg(ATOK_SEND_KEY, ATOK_KEY_NONE);
		g_atokMsg.ax = c;
		atok_cmmu(h, CMCALL_KOHO_NO, &g_atokMsg);
		g_atokMsg.key = FEP_KEY_KEYPAD | FEP_KEY_ESCAPE;
		g_atokMsg.ch = 0;
		atok_cmmu(h, CMCALL_TRANS, &g_atokMsg);
		atok_sendmsg(ATOK_SEND_KEY, ATOK_KEY_NONE);
		break;
	default:
		break;
	}
	return 1;
}

/* mode 1 turns the conversion on, 0 off, 2 toggles it; then attr chooses what the characters
 * become (CHARATTR_*), 0 for half-width direct input. A negative attr leaves it as it is. */
int atok_set_inputmode(int mode, int attr)
{
	AtokHandle h = g_atokHandle;
	int halfchar;

	if (!h)
		return 0;

	atok_sendmsg(ATOK_SEND_KEY, ATOK_KEY_NONE);

	if (!g_atokModeActive) {
		if (mode > 0) {
			atok_cmmu(h, CMCALL_KANJI_ON, &g_atokMsg);
			g_atokModeActive = 1;
		}
	} else {
		if (mode == 0 || mode == 2) {
			atok_cmmu(h, CMCALL_KANJI_OFF, &g_atokMsg);
			g_atokModeActive = 0;
		}
	}

	atok_sendmsg(ATOK_SEND_KEY, ATOK_KEY_NONE);

	if (attr < 0) {
		int inactive = !g_atokModeActive;
		atok_halfchar_flag = inactive;
		if (inactive)
			fepbar_disp_mode(FEPBAR_MODE_DIRECT);
		return -1;
	}

	if (attr == 0) {
		g_atokMsg.ax = ROTMODE_HANKAKU;
		atok_cmmu(h, CMCALL_ROTMODE, &g_atokMsg);
	} else {
		g_atokMsg.ax = (unsigned short)attr;
		atok_cmmu(h, CMCALL_CHAR_ATTRIBUTE, &g_atokMsg);
		g_atokMsg.ax = ROTMODE_KANJI;
		atok_cmmu(h, CMCALL_ROTMODE, &g_atokMsg);
	}

	atok_sendmsg(ATOK_SEND_KEY, ATOK_KEY_NONE);

	halfchar = 0;
	if (attr == 0 || g_atokModeActive == 0)
		halfchar = 1;
	atok_halfchar_flag = halfchar;
	if (halfchar)
		fepbar_disp_mode(FEPBAR_MODE_DIRECT);
	return 1;
}

/* mode: 1 if the keys give kana, 0 if they give letters (romaji). */
__inline__ int atok_set_kanamode(int mode)
{
	AtokHandle h = g_atokHandle;
	if (!h)
		return 0;
	atok_sendmsg(ATOK_SEND_KEY, ATOK_KEY_NONE);
	g_atokMsg.ax = (short)mode;
	atok_cmmu(h, CMCALL_KANA_MODE, &g_atokMsg);
	atok_sendmsg(ATOK_SEND_KEY, ATOK_KEY_NONE);
	return 1;
}

/* Creates the engine session with the settings of atok_bind and sends it
 * the key map and the romaji table. */
int atok_open(void)
{
	AtokPacket msg;
	void *handle;
	void *h;
	unsigned short empty[2];

	empty[0] = 0;
	handle = pAtokCreateSession(&stAOP12_conf);
	if (!handle) {
		h = 0;
	} else {
		msg.cx = FKEYINDEX_MAX;
		msg.dx = FKEYASSIGN_MAX;
		msg.ax = 0;
		msg.bx = CUSTOM_KEYS;
		msg.ptr1 = stAOP12_keyindex;
		msg.ptr2 = stAOP12_keydata;
		pAtokCommunicate(CMCALL_CUSTOM_DATA, handle, &msg);

		msg.ax = 0;
		msg.bx = CUSTOM_ROMAJI;
		msg.ptr1 = &stAOP12_romainfo.num;
		msg.ptr2 = &stAOP12_romainfo.flags;
		msg.ptr3 = stAOP12_romainfo.index;
		msg.ptr4 = stAOP12_romainfo.pair;
		msg.ptr5 = stAOP12_romainfo.text;
		pAtokCommunicate(CMCALL_CUSTOM_DATA, handle, &msg);
		h = handle;
	}
	g_atokHandle = h;
	if (g_atokHandle) {
		atok_preeditcurpos = 0;
		atok_havepreedit = 0;
		fepmain_setpreedit(0, empty, empty);
		atok_set_inputmode(1, CHARATTR_HIRAGANA);
		atok_set_kanamode(0);
		return 1;
	}
	return 0;
}

__inline__ int atok_init(int keyBind, int inputMax)
{
	atok_havepreedit = 0;
	atok_preeditcurpos = 0;
	atok_halfchar_flag = 0;
	g_atokHandle = 0;
	{
		int inited = g_atokInited;
		g_atokModeActive = 0;
		if (inited)
			goto success;
	}
	if (atok_connect()) {
		g_atokInited = 1;
		atok_bind(keyBind, inputMax);
		goto success;
	}
	return 0;
success:
	return 1;
}

__inline__ void atok_close(void)
{
	if (g_atokHandle) {
		pAtokDestroySession(g_atokHandle);
		g_atokHandle = 0;
	}
}

__inline__ void atok_shutdown(void)
{
	atok_close();
	if (g_atokInited) {
		if (conv_handle) {
			dlclose(conv_handle);
			conv_handle = 0;
		}
		if (atok_handle) {
			pAtokEngineDettach();
			dlclose(atok_handle);
			atok_handle = 0;
		}
		g_atokInited = 0;
	}
}
