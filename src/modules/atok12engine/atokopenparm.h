/*
 * ATOKOPENPARM: the settings that the client gives when it opens a session.
 */

#ifndef ATOK12ENGINE_ATOKOPENPARM_H
#define ATOK12ENGINE_ATOKOPENPARM_H

#include "autoappend.h"
#include "clientconst.h"

/* The value of a setting that is not given: it keeps its default. */
#define OPENPARM_NONE_BYTE 0xFF
#define OPENPARM_NONE 0xFFFF
#define OPENPARM_NONE_PTR ((void *)-1)

/* ATOKOPENPARM::keyboard. The clients for the PC-98 give the type that Windows knows. */
#define KEYBOARD_101 0
#define KEYBOARD_AX 1
#define KEYBOARD_106 2 /* the Japanese one, as any other number that is not here */
#define KEYBOARD_AX_13 13
#define KEYBOARD_J3100 14
#define KEYBOARD_J3100_15 15
#define KEYBOARD_98 -2
#define KEYBOARD_98_D01 0x0D01
#define KEYBOARD_98_D04 0x0D04

#define OPENPARM_DICSET_MAX 16
#define OPENPARM_AMET_MAX 10

/*
 * Unless its comment says otherwise, a setting goes to the field with the same name of CManager or CConvertEngine.
 * The engine does not use the unk_ fields.
 */
struct ATOKOPENPARM {
	/* 0x000 */ unsigned short keyboard; /* KEYBOARD_*, for CManager::OpenHardAdjust() */
	/* 0x002 */ unsigned char unk_2[6];
	/* 0x008 */ int sharedMem; /* the sessions of the user share ATOKMAPMEM */
	/* 0x00C */ unsigned short *userName;
	/* 0x010 */ unsigned short *hostName;
	/* 0x014 */ int romajiOnly; /* ATOKMAPMEM::romajiOnly */
	/* 0x018 */ unsigned char unk_18[8];
	/* 0x020 */ unsigned char kanaInput;
	/* 0x021 */ unsigned char kanMode;
	/* 0x022 */ unsigned char codeMode; /* CMCODEMODE_* */
	/* 0x023 */ unsigned char kutouten; /* KUTOUTEN_*: the argument of CMCALL_KUTOUTEN */
	/* 0x024 */ unsigned char henkanMode;
	/* 0x025 */ unsigned char romajiBackMode;
	/* 0x026 */ unsigned char unk_26[6];
	/* 0x02C */ unsigned char errMesOn;
	/* 0x02D */ unsigned char errBeepOn;
	/* 0x02E */ unsigned char recOn;
	/* 0x02F */ unsigned char recRomajiRules;
	/* 0x030 */ unsigned char recKanaRules;
	/* 0x031 */ unsigned char kanaLockOn;
	/* 0x032 */ unsigned char spaceFncKinds;
	/* 0x033 */ unsigned char preReadOn;
	/* 0x034 */ unsigned short inputMax; /* CManager::inputMaxOption */
	/* 0x036 */ unsigned short kohoListCount;
	/* 0x038 */ unsigned char kohoSw2;
	/* 0x039 */ unsigned char autoDecideOn;
	/* 0x03A */ unsigned char koteiResultKinds;
	/* 0x03B */ unsigned char spaceResultKinds;
	/* 0x03C */ unsigned char unk_3C[2];
	/* 0x03E */ unsigned char kanaLockSubOn;
	/* 0x03F */ unsigned char kanaLockHanOn;
	/* 0x040 */ unsigned short recKutoutenRules;
	/* 0x042 */ unsigned short sijiOn;
	/* 0x044 */ unsigned short fukugoKind;
	/* 0x046 */ unsigned short kougoMode;
	/* 0x048 */ unsigned short kutoutenHenkanOn;
	/* 0x04A */ unsigned short kutoutenHenkanKinds;
	/* 0x04C */ unsigned short systemCmntOn;
	/* 0x04E */ unsigned short kouseiJyoshi;
	/* 0x050 */ unsigned short kouseiRanuki;
	/* 0x052 */ unsigned short kouseiBuntai;
	/* 0x054 */ unsigned short kouseiSyusyoku;
	/* 0x056 */ unsigned short kouseiUkemi;
	/* 0x058 */ unsigned short *cmntOpen;
	/* 0x05C */ unsigned short *cmntClose;
	/* 0x060 */ unsigned short againOn;
	/* 0x062 */ unsigned short cmntGuideOn;
	/* 0x064 */ unsigned short tenKeyInputOn;
	/* 0x066 */ unsigned char unk_66[2];
	/* 0x068 */ unsigned short sepaThreadOn;
	/* 0x06A */ unsigned short komagireMode;
	/* 0x06C */ unsigned short bunyaOn;
	/* 0x06E */ unsigned short kakkoHenkanOn;
	/* 0x070 */ unsigned char ametOn[OPENPARM_AMET_MAX]; /* the arguments of CMCALL_AMET, one for each table */
	/* 0x07A */ unsigned char unk_7A[6];
	/* 0x080 */ unsigned short *cmntIndex;
	/* 0x084 */ unsigned short kouseiHitei;
	/* 0x086 */ unsigned char unk_86[6];
	/* 0x08C */ unsigned short romanShiftEijiOn;
	/* 0x08E */ unsigned short romanEijiReadOn;
	/* 0x090 */ unsigned short userCmntOn;
	/* 0x092 */ unsigned short cmntKugiriOn;
	/* 0x094 */ unsigned short cmntFukugoOn;
	/* 0x096 */ unsigned short cmntFukugoEiOn;
	/* charRule, one field for each RULE_*. */
	/* 0x098 */ unsigned short ruleTilde;
	/* 0x09A */ unsigned short ruleBackquote;
	/* 0x09C */ unsigned short ruleAsterisk;
	/* 0x09E */ unsigned short verticalKeysOn;
	/* 0x0A0 */ unsigned short unityOn;
	/* unityFlags, one field for each HYKTYPE_KANA...: HYKTYPE_HAN, HYKTYPE_ZEN, or 0. */
	/* 0x0A2 */ unsigned short unityKana;
	/* 0x0A4 */ unsigned short unityAlpha;
	/* 0x0A6 */ unsigned short unityDigit;
	/* 0x0A8 */ unsigned short *zenSymbols; /* UCS-2 */
	/* 0x0AC */ unsigned short *hanSymbols;
	/* 0x0B0 */ unsigned short unityReading;
	/* 0x0B2 */ unsigned short unityHyoki;
	/* 0x0B4 */ unsigned short unityAtoHenkan;
	/* 0x0B6 */ unsigned short abbrevKohoOn;
	/* 0x0B8 */ unsigned short atoHenkanKoho;
	/* 0x0BA */ unsigned short keyTopKoho;
	/* 0x0BC */ unsigned char unk_BC[4];
	/* 0x0C0 */ unsigned short goyouCmntOn;
	/* 0x0C2 */ unsigned short syouhyouCmntOn;
	/* 0x0C4 */ unsigned short kanaCmntOn;
	/* 0x0C6 */ unsigned short kouseiCode;
	/* 0x0C8 */ unsigned char unk_C8[4];
	/* zenHanKoho, one field for each ZNHN_*. */
	/* 0x0CC */ unsigned short zenHanKana;
	/* 0x0CE */ unsigned short zenHanAlpha;
	/* 0x0D0 */ unsigned short zenHanDigit;
	/* 0x0D2 */ unsigned short zenHanSymbol;
	/* 0x0D4 */ unsigned char unk_D4[0x2C];
	/* The sets of dictionaries: the title, the files as in tagDICFILESET, and the settings of tagDICSETMODE. */
	/* 0x100 */ unsigned short *dicTitle[OPENPARM_DICSET_MAX];
	/* 0x140 */ unsigned char *dicUser[OPENPARM_DICSET_MAX];
	/* 0x180 */ unsigned char *dicSystem[OPENPARM_DICSET_MAX];
	/* 0x1C0 */ unsigned char *dicAssist1[OPENPARM_DICSET_MAX];
	/* 0x200 */ unsigned char *dicAssist2[OPENPARM_DICSET_MAX];
	/* 0x240 */ unsigned char *dicAssist3[OPENPARM_DICSET_MAX];
	/* 0x280 */ unsigned char *dicAssist4[OPENPARM_DICSET_MAX];
	/* 0x2C0 */ unsigned char dicGakuMode[OPENPARM_DICSET_MAX];
	/* 0x2D0 */ unsigned char dicAppendCaps[OPENPARM_DICSET_MAX];
	/* 0x2E0 */ unsigned char dicAiGakuMode[OPENPARM_DICSET_MAX];
	/* 0x2F0 */ unsigned char unk_2F0[0x20];
	/* 0x310 */ unsigned short okuriMode;
	/* 0x312 */ unsigned short systemDicNo;
	/* 0x314 */ unsigned short dicShared; /* the argument of CMCALL_DIC_SHARED */
	/* 0x316 */ unsigned char unk_316[0x1A];
	/* AUTOAPPEND_* for each APPENDWORD_*. */
	/* 0x330 */ unsigned char dicAutoAppend[APPENDWORD_KOSU][OPENPARM_DICSET_MAX];
}; /* size = 0x3A0 */

#endif
