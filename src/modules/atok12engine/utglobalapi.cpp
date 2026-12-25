/*
 * CUTGlobalApi: the calls for a dictionary utility of ATOK. Neither bn nor its modules use them.
 *
 * UTAPIDicOpen() gives the handle that some of the calls take; those that take the name of a dictionary open it and
 * close it by themselves, but for UTAPIMakeDic(). The arguments and the results of dic_dll_call() are members of the
 * class.
 */

#include <pwd.h>
#include <string.h>
#include "constatok.h"
#include "constcmnt.h"
#include "atokdic.h"
#include "atokerror.h"
#include "dicold.h"
#include "dicproperty.h"
#include "kana.h"
#include "searchword.h"
#include "srchpac.h"
#include "system.h"
#include "tango.h"
#include "utglobalapi.h"

/* Some of the parts of speech of constword.h. HINSI_PROPER_FIRST is the first of the proper nouns. */
#define HINSI_MEISHI 1
#define HINSI_PROPER_FIRST 2
#define HINSI_KOYU_HOKA 4
#define HINSI_KOYU_SHOHIN 7
#define HINSI_KOYU_IPPAN 8
#define HINSI_SETSUBIGO 21
#define HINSI_JOSUSHI 22

#define BC_ERR_FULL 14 /* of dicbc.h: the block is full */

/* The result of CheckReading(): those of convertasciistrtoucs2zen.h */
#define READING_BAD_CHAR 1
#define READING_BAD_START 2
#define READING_TOO_LONG 4
#define WORD_READING_MAX (DIC_YOMI_SIZE - 1)

/* The names that SetAtokStatus() gets for each set: the title, and the files. */
#define UTNAME_KOSU (3 + UTASSIST_KOSU)

/*
 * A character with two full-width forms, and the setting that chooses one of them. Only `on` and zen are read; section,
 * key and value are the setting as a text.
 */
struct HZDATA {
	const char *section;
	const char *key;
	const char *value;
	int on;
	unsigned short han;
	unsigned short zen; /* in Shift JIS */
	unsigned short otherZen;
};

#define HZDATA_KOSU 3

/*
 * In EUC: nyuuryoku/henkan (input and conversion), hankaku zenkaku taiou (half and full width), suru and sinai (yes and
 * no).
 */
#define SECTION_INPUT "\xC6\xFE\xCE\xCF\xA1\xA6\xCA\xD1\xB4\xB9"
#define KEY_HANZEN "\xC8\xBE\xB3\xD1\xC1\xB4\xB3\xD1\xC2\xD0\xB1\xFE"
#define VALUE_YES "\xA4\xB9\xA4\xEB"
#define VALUE_NO "\xA4\xB7\xA4\xCA\xA4\xA4"

HZDATA InitHZData[HZDATA_KOSU] = {
	{ SECTION_INPUT, KEY_HANZEN "(~:\xA1\xC1)", VALUE_YES, 1, '~', 0x8160, 0x8150 },
	{ SECTION_INPUT, KEY_HANZEN "(`:\xA1\xC6)", VALUE_NO, 0, '`', 0x8165, 0x814D },
	{ SECTION_INPUT, KEY_HANZEN "(*:\xA2\xA8)", VALUE_NO, 0, '*', 0x81A6, 0x8196 },
};

/* The tables of sconve(), as those of the same names of CConvertEngine (global.h). */
/* clang-format off */
static unsigned int toktbl2[] = {
	/* The small ka and ke: sconve() begins after them. */
	0x20E2, 0x2575, 0xE220, 0x2575, 0x20E3, 0x2576, 0xE320, 0x2576,
	0x20DE, 0x212B, 0x20DF, 0x212C, 0xDE20, 0x212B, 0xDF20, 0x212C,
	0xDEB3, 0x2574, 0x20B0, 0x213C, 0xB020, 0x213C, 0, 0
};
static unsigned int *toktbl2Top = &toktbl2[8];

static unsigned char bkfk21[] = {
	0x20, 0x21, 0x21, 0x2A, 0x22, 0x49, 0x23, 0x74, 0x24, 0x70, 0x25, 0x73, 0x26, 0x75, 0x27, 0x47,
	0x28, 0x4A, 0x29, 0x4B, 0x2A, 0x76, 0x2B, 0x5C, 0x2C, 0x24, 0x2D, 0x5D, 0x2E, 0x25, 0x2F, 0x3F,
	0x3A, 0x27, 0x3B, 0x28, 0x3C, 0x63, 0x3D, 0x61, 0x3E, 0x64, 0x3F, 0x29, 0x40, 0x77, 0x5B, 0x4E,
	0x5C, 0x6F, 0x5D, 0x4F, 0x5E, 0x30, 0x5F, 0x32, 0x60, 0x2E, 0x7B, 0x50, 0x7C, 0x43, 0x7D, 0x51,
	0x7E, 0x31, 0xA1, 0x23, 0xA2, 0x56, 0xA3, 0x57, 0xA4, 0x22, 0xA5, 0x26, 0xDE, 0x2B, 0xDF, 0x2C,
	0xFF, 0xFF, 0xB1, 0x22, 0xB2, 0x24, 0xB3, 0x26, 0xB4, 0x28, 0xB5, 0x2A, 0xB6, 0x2B, 0xB7, 0x2D,
	0xB8, 0x2F, 0xB9, 0x31, 0xBA, 0x33, 0xBB, 0x35, 0xBC, 0x37, 0xBD, 0x39, 0xBE, 0x3B, 0xBF, 0x3D,
	0xC0, 0x3F, 0xC1, 0x41, 0xC2, 0x44, 0xC3, 0x46, 0xC4, 0x48, 0xC5, 0x4A, 0xC6, 0x4B, 0xC7, 0x4C,
	0xC8, 0x4D, 0xC9, 0x4E, 0xCA, 0x4F, 0xCB, 0x52, 0xCC, 0x55, 0xCD, 0x58, 0xCE, 0x5B, 0xCF, 0x5E,
	0xD0, 0x5F, 0xD1, 0x60, 0xD2, 0x61, 0xD3, 0x62, 0xD4, 0x64, 0xD5, 0x66, 0xD6, 0x68, 0xD7, 0x69,
	0xD8, 0x6A, 0xD9, 0x6B, 0xDA, 0x6C, 0xDB, 0x6D, 0xDC, 0x6F, 0xDD, 0x73, 0xA6, 0x72, 0xA7, 0x21,
	0xA8, 0x23, 0xA9, 0x25, 0xAA, 0x27, 0xAB, 0x29, 0xAC, 0x63, 0xAD, 0x65, 0xAE, 0x67, 0xAF, 0x43,
	0xE0, 0x70, 0xE1, 0x71, 0xE2, 0x75, 0xE3, 0x76, 0xE4, 0x6E, 0x00, 0x00
};

static unsigned char fksde[] = {
	0xB3, 0x74, 0xB6, 0x2C, 0xB7, 0x2E, 0xB8, 0x30, 0xB9, 0x32, 0xBA, 0x34, 0xBB, 0x36, 0xBC, 0x38,
	0xBD, 0x3A, 0xBE, 0x3C, 0xBF, 0x3E, 0xC0, 0x40, 0xC1, 0x42, 0xC2, 0x45, 0xC3, 0x47, 0xC4, 0x49,
	0xCA, 0x50, 0xCB, 0x53, 0xCC, 0x56, 0xCD, 0x59, 0xCE, 0x5C, 0xB3, 0x74, 0x00, 0x00
};

static unsigned char fksdf[] = {
	0xCA, 0x51, 0xCB, 0x54, 0xCC, 0x57, 0xCD, 0x5A, 0xCE, 0x5D, 0x00, 0x00, 0xFF, 0xFF
};
/* clang-format on */

static unsigned char *bkfkKana = &bkfk21[BKFK_KANA];

/* It is not defined anywhere; only CheckOldKoyu() and CheckOldSetubigo(), that nothing calls, use it. */
void aut_wcharcpy(unsigned short *dst, unsigned short *src);

CUTGlobalApi::CUTGlobalApi()
{
	pdic12 = &dic12;
	pdic10 = &dic10;
	pdic11 = &dic11;
	psetting12 = &setting12;
	psetting10 = &setting10;
	psetting11 = &setting11;
}

CUTGlobalApi::~CUTGlobalApi()
{}

void CUTGlobalApi::StrcpyWithoutDQuote(char *dst, char *src)
{
	if (dst == 0 || src == 0)
		return;
	if (*src == '"')
		src++;
	for (; (*dst = *src) != 0; dst++, src++) {
		if (*dst == '"') {
			*dst = 0;
			break;
		}
	}
}

/* activeNo: from 1 to 9, 0 for the last set. */
void CUTGlobalApi::SetAtokStatus(ATOKSTATUS *status, int activeNo, unsigned char **names, unsigned char *userName)
{
	int i;
	int j;
	TDICSETS *dic;
	tagDICFILESET set;
	tagCMNPAC pac;
	struct passwd *user;

	if (status)
		this->status = *status;

	user = getpwnam((char *)userName);
	if (!user) {
		struct passwd nobody;

		user = getpwnam("nobody");
		if (!user) {
			nobody.pw_uid = (unsigned int)-1;
			nobody.pw_gid = (unsigned int)-1;
			user = &nobody;
		}
	}
	uid = user->pw_uid;
	gid = user->pw_gid;
	pdic12->uid = uid;
	pdic12->gid = gid;
	pdic10->uid = uid;
	pdic10->gid = gid;
	pdic11->uid = uid;
	pdic11->gid = gid;
	pdic12->CallDicCmn(DICCMN_INIT, 0);
	pdic10->CallDicCmn(DICCMN_INIT, 0);
	pdic11->CallDicCmn(DICCMN_INIT, 0);

	dic = &psetting12->dic;
	pac.value = this->status.okuri;
	pdic12->CallDicCmn(DICCMN_SET_OKURI_MODE, &pac);
	pac.flag = 0;
	pdic12->CallDicCmn(DICCMN_SET_HNZN_HYOKI_MODE, &pac);
	dic->active = (activeNo + UTDICSET_KOSU - 1) % UTDICSET_KOSU; /* nothing reads it */
	for (i = 0; i < UTDICSET_KOSU; i++) {
		StrcpyWithoutDQuote((char *)dic->sets[i].title, (char *)names[i * UTNAME_KOSU]);
		StrcpyWithoutDQuote((char *)dic->sets[i].system, (char *)names[i * UTNAME_KOSU + 1]);
		StrcpyWithoutDQuote((char *)dic->sets[i].user, (char *)names[i * UTNAME_KOSU + 2]);
		StrcpyWithoutDQuote((char *)dic->sets[i].assist[0], (char *)names[i * UTNAME_KOSU + 3]);
		StrcpyWithoutDQuote((char *)dic->sets[i].assist[1], (char *)names[i * UTNAME_KOSU + 4]);
		StrcpyWithoutDQuote((char *)dic->sets[i].assist[2], (char *)names[i * UTNAME_KOSU + 5]);
		StrcpyWithoutDQuote((char *)dic->sets[i].assist[3], (char *)names[i * UTNAME_KOSU + 6]);
		set.no = (i + 1) % UTDICSET_KOSU;
		set.user = dic->sets[i].user;
		set.system = dic->sets[i].system;
		if (*set.system || *set.user) {
			for (j = 0; j < UTASSIST_KOSU; j++) {
				set.assist[j] = dic->sets[i].assist[j];
				if (*set.assist[j] == 0)
					set.assist[j] = 0;
			}
			pac.set = &set;
			pdic12->CallDicCmn(DICCMN_SET_DIC_NAME, &pac);
		}
	}
}

/* With checkOnly 1 the dictionary is not opened: the result is 0 if it could be, or -1. */
int CUTGlobalApi::UTAPIDicOpen(unsigned char *name, int *handle, int *blockKosu, int write, int checkOnly)
{
	int ret;
	int err = 0;
	DICINFO info;

	strncpy((char *)info.name, (char *)name, sizeof(info.name));
	ret = dic_check(&info, &err, write ? UTACCESS_BOTH : UTACCESS_READ);
	if (ret) {
		if (checkOnly == 1)
			return -1;
		return err;
	}
	if (checkOnly == 1)
		return 0;
	this->info = info;
	param1 = info.version;
	if (write == 0)
		param2 = UTACCESS_READ;
	else
		param2 = UTACCESS_BOTH;
	param3 = status.okuri; /* redundant as written, as param4; the same below */
	param4 = status.unk_148;
	ret = dic_dll_call(DICDLL_OPEN, &err, pdic12, 0, 0, 0);
	if (ret) {
		ret = err;
	} else {
		if (handle)
			*handle = this->handle;
		if (blockKosu)
			*blockKosu = param3;
	}
	return ret;
}

int CUTGlobalApi::UTAPICmntOperation(unsigned char *yomi, unsigned short *hyoki, int hinsi, int kind, int hasCmnt,
    unsigned char *name, tagCMNTPAC *cmnt, int *kosu, int mode)
{
	int ret = 0; /* redundant as written */
	int err = 0;
	int pos;
	int n = 0; /* redundant as written */
	DICINFO info;
	unsigned char yomiBuf[DIC_HYOKI_SIZE * 2];
	unsigned short hyokiBuf[DIC_HYOKI_SIZE];

	wstrcpy(hyokiBuf, hyoki);
	strncpy((char *)info.name, (char *)name, sizeof(info.name));
	ret = dic_check(&info, &err, UTACCESS_BOTH);
	if (ret) {
		return err;
	} else {
		ret = CC_Reading(yomi, yomiBuf, 0);
		if (ret) {
			return ret;
		} else {
			ret = CheckHyokiw(hyokiBuf, &pos);
			if (ret)
				return ret;
		}
	}

	info.version = DICVER_ATOK12; /* redundant as written */
	this->info = info;
	param1 = info.version;
	param2 = UTACCESS_BOTH;
	ret = dic_dll_call(DICDLL_OPEN, &err, pdic12, 0, 0, 0);
	if (ret)
		return err;
	else
		info.handle = handle;

	strcpy((char *)tango.yomi, (char *)yomiBuf);
	wstrcpy(tango.hyoki, hyokiBuf);
	tango.hinsi = hinsi;
	tango.kind = kind;
	handle = info.handle; /* redundant as written; the same below and in the other calls that open it */
	param2 = 0;
	found = 0; /* redundant as written; the same below */
	if (mode == 0) {
		n = 0;
		if (hasCmnt) {
			do {
				ret = dic_dll_call(DICDLL_CMNT_GET, &err, pdic12, 0, &cmnt[n], 0);
				if (found)
					break;
				if (ret) {
					ret = err;
					break;
				}
				n++;
				param2 = 1;
				/* Only the last test is not redundant as written; the same below. */
			} while (ret == 0 && found == 0 && n < (int)CMNT_KOSU_MAX);
		}
		if (kosu)
			*kosu = n;
	} else if (mode == 1) {
		tagCMNTPAC old[CMNT_KOSU_MAX];
		int oldKosu;
		int i;

		if (hasCmnt) {
			oldKosu = 0;
			do {
				handle = info.handle;
				found = 0;
				ret = dic_dll_call(DICDLL_CMNT_GET, &err, pdic12, 0, &old[oldKosu], 0);
				if (found == 1)
					break;
				if (ret) {
					ret = err;
					break;
				}
				oldKosu++;
				param2 = 1;
			} while (ret == 0 && oldKosu < (int)CMNT_KOSU_MAX);
			if (ret == 0 && oldKosu > 0) {
				for (i = 0; i < oldKosu; i++) {
					handle = info.handle;
					param2 = 0; /* redundant as written; the same below */
					found = 0;
					ret = dic_dll_call(DICDLL_CMNT_DELETE, &err, pdic12, 0, &old[i], 0);
					/* UTERR_WORD_EXISTS: redundant as written, the call never gives it. */
					if (ret && err == UTERR_WORD_EXISTS) {
						ret = 0;
						err = 0;
					}
					if (ret) {
						ret = err;
						break;
					}
				}
				/*
				 * Redundant as written, down to found: tango and handle have not changed, and nothing
				 * reads param2 and found before they are set again.
				 */
				strcpy((char *)tango.yomi, (char *)yomiBuf);
				wstrcpy(tango.hyoki, hyokiBuf);
				tango.hinsi = hinsi;
				tango.kind = kind;
				handle = info.handle;
				param2 = 0;
				found = 0;
			}
		}
		if (ret == 0) {
			n = *kosu;
			if (ret == 0 /* redundant as written */ && n > 0) {
				for (i = 0; i < n; i++) {
					handle = info.handle;
					param2 = 0;
					found = 0;
					ret = dic_dll_call(DICDLL_CMNT_APPEND, &err, pdic12, 0, &cmnt[i], 0);
					if (ret) {
						if (err == UTERR_WORD_EXISTS) { /* the same comment is there already */
							ret = 0;
							err = 0;
						} else {
							ret = err;
							break;
						}
					}
				}
			}
		}
	}
	param1 = 0; /* redundant as written; the same before every DICDLL_CLOSE */
	dic_dll_call(DICDLL_CLOSE, &err, pdic12, 0, 0, 0);
	return ret;
}

/*
 * flags: SRCHFLAG_* and TANGOKIND_*; mode: SRCH_* or UTSRCH_RESUME; found: SRCHRES_*. count: how many words the reading
 * has, set only when the search comes to a new one. percent: how much of the search is done.
 */
int CUTGlobalApi::UTAPISearch(unsigned char *yomi, unsigned short *hyoki, int *hinsi, int *kind, tagSEARCH *search,
    tagKGRINF *kugiri, unsigned char *hinsiTbl, int flags, int mode, int handle, int *found, int *count, int *percent,
    int *hasKugiri, int *hasCmnt)
{
	int ret;
	int err = 0;

	this->handle = handle;
	strcpy((char *)searchFirst, (char *)search->first);
	strcpy((char *)searchLast, (char *)search->last);
	strcpy((char *)searchCurrent, (char *)search->current);
	memcpy(this->hinsiTbl, hinsiTbl, HINSI_KOSU);
	this->kugiri = *kugiri;
	param1 = flags;
	param2 = mode;
	ret = dic_dll_call(DICDLL_SEARCH, &err, pdic12, 0, 0, 0);
	if (ret)
		ret = err; /* 0 if the search has only to go on, or is at its end */
	if (count)
		*count = param1;
	if (percent)
		*percent = param3;
	if (found)
		*found = this->found;
	if (hinsi)
		*hinsi = tango.hinsi;
	if (kind)
		*kind = tango.kind;
	if (hasKugiri)
		*hasKugiri = this->hasKugiri;
	if (hasCmnt)
		*hasCmnt = tango.hasCmnt;
	strcpy((char *)yomi, (char *)tango.yomi);
	wstrcpy(hyoki, tango.hyoki);
	if (hinsi) /* redundant as written */
		*hinsi = tango.hinsi;
	return ret;
}

/*
 * Takes the gaps away from the block *next, -1 for the first one; with extend, divides the first block from *next on
 * that is too large (there the first one is 0). The next step begins at the *next that comes back.
 */
int CUTGlobalApi::UTAPIGabCollect(int handle, int *next, int *found, int extend)
{
	int ret;
	int err = 0;

	if (found == 0) /* redundant as written, as the test of next: DUTGabCollect() makes them */
		return -1;
	if (next == 0) {
		*found = -1;
		return -1;
	}
	this->handle = handle;
	param1 = *next;
	if (extend == 0) {
		ret = dic_dll_call(DICDLL_GAB_COLLECT, &err, pdic12, 0, 0, 0);
		if (ret && ret != 1)
			ret = err;
		*next = param1;
	} else {
		ret = dic_dll_call(DICDLL_BLOCK_EXTEND, &err, pdic12, 0, 0, 0);
		if (ret && ret != 1)
			ret = err;
		*next = param2;
	}
	*found = this->found;
	return ret;
}

int CUTGlobalApi::UTAPIDicClose(int handle)
{
	int ret;
	int err;

	this->handle = handle;
	param1 = 0;
	ret = dic_dll_call(DICDLL_CLOSE, &err, pdic12, 0, 0, 0);
	return ret;
}

/* Registers two words that go together. An error of the closing is lost: callErr is then 0. */
int CUTGlobalApi::UTAPIYoureiAppend(unsigned char *yomi, unsigned short *hyoki, unsigned char *yomi2,
    unsigned short *hyoki2, int hinsi, int hinsi2, unsigned short frontMask, unsigned short backMask,
    unsigned char *name)
{
	int ret;
	int closeRet;
	int callErr = 0;
	unsigned char yomiBuf[DIC_HYOKI_SIZE * 2];
	unsigned char yomiBuf2[DIC_HYOKI_SIZE * 2];
	int pos;
	int err = 0;
	DICINFO info;
	unsigned short hyokiBuf[DIC_HYOKI_SIZE];
	unsigned short hyokiBuf2[DIC_HYOKI_SIZE];
	unsigned char yomiSrc[DIC_HYOKI_SIZE * 2];
	unsigned char yomiSrc2[DIC_HYOKI_SIZE * 2];

	strcpy((char *)yomiSrc, (char *)yomi);
	strcpy((char *)yomiSrc2, (char *)yomi2);
	wstrcpy(hyokiBuf, hyoki);
	wstrcpy(hyokiBuf2, hyoki2);
	strncpy((char *)info.name, (char *)name, sizeof(info.name));
	ret = dic_check(&info, &err, UTACCESS_BOTH);
	if (ret) {
		return err;
	} else {
		ret = CC_Reading(yomiSrc, yomiBuf, 1);
		if (ret) {
			return ret;
		} else {
			ret = CC_Reading(yomiSrc2, yomiBuf2, 1);
			if (ret) {
				return ret;
			} else {
				ret = CheckHyokiw(hyokiBuf, &pos);
				if (ret) {
					return ret;
				} else {
					ret = CheckHyokiw(hyokiBuf2, &pos);
					if (ret)
						return ret;
				}
			}
		}
	}

	this->info = info;
	param1 = info.version;
	param2 = UTACCESS_BOTH;
	param3 = status.okuri;
	param4 = status.unk_148;
	ret = dic_dll_call(DICDLL_OPEN, &err, pdic12, 0, 0, 0);
	if (ret)
		return err;
	else
		info.handle = handle;

	strcpy((char *)tango.yomi, (char *)yomiBuf);
	wstrcpy(tango.hyoki, hyokiBuf);
	tango.hinsi = hinsi;
	strcpy((char *)tango2.yomi, (char *)yomiBuf2);
	wstrcpy(tango2.hyoki, hyokiBuf2);
	tango2.hinsi = hinsi2;
	handle = info.handle;
	param2 = 1; /* a pair that is there takes the new masks */
	if (status.systemWords) {
		tango.kind = DICTANGO_SYSTEM;
		tango2.kind = DICTANGO_SYSTEM;
	} else {
		tango.kind = DICTANGO_USER;
		tango2.kind = DICTANGO_USER;
	}
	this->frontMask[0] = frontMask >> 8;
	this->frontMask[1] = frontMask & 0xFF;
	this->backMask[0] = backMask >> 8;
	this->backMask[1] = backMask & 0xFF;
	ret = dic_dll_call(DICDLL_EX_APPEND, &err, pdic12, 0, 0, 0);
	if (ret)
		callErr = err;

	handle = info.handle;
	param1 = 0;
	closeRet = dic_dll_call(DICDLL_CLOSE, &err, pdic12, 0, 0, 0);
	if (closeRet)
		ret = ret ? error : closeRet;
	if (ret == 0)
		return 0;
	if (ret) /* redundant as written */
		ret = callErr;
	return ret;
}

/*
 * Looks for one of the words of a pair, before UTAPIYoureiAppend(). kosu and hinsiTbl: its parts of speech; wordNo: 2
 * for the second word, whose errors have other numbers. SEARCHWORD_NO_KIND comes back as it is. A search that fails
 * gives -1 and not the reason.
 */
int CUTGlobalApi::UTAPIYoureiCheck(unsigned char *yomi, unsigned short *hyoki, int hinsi, int *kosu,
    unsigned char *hinsiTbl, int *count, unsigned char *name, int wordNo)
{
	int ret;
	int closeRet;
	int result = -1; /* redundant as written */
	unsigned char yomiBuf[DIC_HYOKI_SIZE * 2];
	int pos;
	int err = 0;
	DICINFO info;
	unsigned short hyokiBuf[DIC_HYOKI_SIZE];
	unsigned char yomiSrc[DIC_HYOKI_SIZE * 2];

	strcpy((char *)yomiSrc, (char *)yomi);
	wstrcpy(hyokiBuf, hyoki);
	strncpy((char *)info.name, (char *)name, sizeof(info.name));
	if (count)
		*count = 0;
	ret = dic_check(&info, &err, UTACCESS_BOTH);
	if (ret) {
		return err;
	} else {
		ret = CC_Reading(yomiSrc, yomiBuf, 1);
		if (ret) {
			return ret;
		} else {
			ret = CheckHyokiw(hyokiBuf, &pos);
			if (ret)
				return ret;
		}
	}

	this->info = info;
	param1 = info.version;
	param2 = UTACCESS_BOTH;
	param3 = status.okuri;
	param4 = status.unk_148;
	ret = dic_dll_call(DICDLL_OPEN, &err, pdic12, 0, 0, 0);
	if (ret)
		return err;
	else
		info.handle = handle;

	strcpy((char *)tango.yomi, (char *)yomiBuf);
	wstrcpy(tango.hyoki, hyokiBuf);
	tango.hinsi = hinsi;
	tango.kind = UTKIND_ALL;
	handle = info.handle;
	memset(this->hinsiTbl, 0, HINSI_KOSU);
	ret = dic_dll_call(DICDLL_SEARCH_WORD, &err, pdic12, 0, 0, 0);
	if (ret) {
		if (count)
			*count = -1;
		result = ret;
		if (wordNo == 2) {
			if (result == SEARCHWORD_NO_HINSI)
				result = UTERR_YOUREI_NO_HINSI2;
			else if (result == SEARCHWORD_NO_HYOKI)
				result = UTERR_YOUREI_NO_HYOKI2;
			else if (result == SEARCHWORD_NO_YOMI)
				result = UTERR_YOUREI_NO_YOMI2;
		} else {
			if (result == SEARCHWORD_NO_HINSI)
				result = UTERR_YOUREI_NO_HINSI;
			else if (result == SEARCHWORD_NO_HYOKI)
				result = UTERR_YOUREI_NO_HYOKI;
			else if (result == SEARCHWORD_NO_YOMI)
				result = UTERR_YOUREI_NO_YOMI;
		}
	} else {
		result = 0;
		*kosu = param1;
		memcpy(hinsiTbl, this->hinsiTbl, HINSI_KOSU);
		if (count) {
			*count = 0; /* redundant as written */
			if (ret == 0) { /* redundant as written */
				if (param1 == 1)
					*count = 1;
				else if (param1 >= 2)
					*count = -2;
			}
		}
		/* Here count must be there, though everywhere else it can be 0. */
		if (*count == -2) {
			if (wordNo == 2)
				result = UTERR_YOUREI_MANY_HINSI2;
			else
				result = UTERR_YOUREI_MANY_HINSI;
		}
	}

	handle = info.handle;
	param1 = 0;
	closeRet = dic_dll_call(DICDLL_CLOSE, &err, pdic12, 0, 0, 0);
	/* `ret`: redundant as written, down to the end: the result does not depend on it. */
	if (closeRet)
		ret = ret ? error : closeRet;
	if (result == 0 && ret == 0)
		return 0;
	if (result)
		ret = result;
	return result;
}

/*
 * Adds or deletes a comment of a word, in a dictionary that is open for writing. With `word` it deletes the word too,
 * or adds it if the comment cannot be added without it. kind is not used.
 */
int CUTGlobalApi::UTAPICmntFile(unsigned char *yomi, unsigned short *hyoki, int hinsi, int kind, int handle,
    tagCMNTPAC *cmnt, int append, int word)
{
	int ret = 0; /* redundant as written */
	int err = 0;
	int pos;
	DICINFO info;
	unsigned char yomiBuf[DIC_HYOKI_SIZE * 2];
	unsigned short hyokiBuf[DIC_HYOKI_SIZE];

	wstrcpy(hyokiBuf, hyoki);
	ret = CC_Reading(yomi, yomiBuf, 1);
	if (ret) {
		return ret;
	} else {
		ret = CheckHyokiw(hyokiBuf, &pos);
		if (ret)
			return ret;
	}

	/* Nothing else of info is set: for a dictionary that is open only the handle counts. */
	info.handle = handle;
	info.version = DICVER_ATOK12;
	this->info = info;
	param1 = info.version; /* redundant as written, as param2 and found */
	memset(&kugiri, 0, sizeof(kugiri));
	strcpy((char *)tango.yomi, (char *)yomiBuf);
	wstrcpy(tango.hyoki, hyokiBuf);
	tango.hinsi = hinsi;
	this->handle = info.handle;
	param2 = 0;
	found = 0;
	if (append == 0) {
		tango.kind = UTKIND_ALL;
		if (cmnt) {
			ret = dic_dll_call(DICDLL_CMNT_DELETE, &err, pdic12, 0, cmnt, 0);
			if (ret) {
				if (err == UTERR_WORD_EXISTS) { /* redundant as written, as in UTAPICmntOperation() */
					ret = 0;
					err = 0;
				} else {
					ret = err;
				}
			}
		} else {
			ret = 0; /* redundant as written; the same below */
		}
		if (ret == 0 && word) {
			ret = dic_dll_call(DICDLL_DELETE_WORD, &err, pdic12, 0, 0, 0);
			if (ret)
				ret = err;
		}
	} else if (append) { /* redundant as written */
		tango.kind = DICTANGO_USER;
		if (cmnt == 0) {
			if (word) {
				ret = dic_dll_call(DICDLL_APPEND_WORD, &err, pdic12, 0, 0, 0);
				if (ret)
					ret = err;
			} else {
				ret = 0;
			}
		} else {
			ret = dic_dll_call(DICDLL_CMNT_APPEND, &err, pdic12, 0, cmnt, 0);
			if (ret) {
				if (err == UTERR_WORD_EXISTS) {
					ret = 0;
					err = 0;
				} else {
					ret = err;
				}
			}
			if (ret && word) {
				/*
				 * Any error is taken for a word that is not there yet. If the word cannot be added
				 * either, the result is -1: here err is not given back.
				 */
				err = 0;
				ret = dic_dll_call(DICDLL_APPEND_WORD, &err, pdic12, 0, 0, 0);
				if (ret == 0) {
					ret = dic_dll_call(DICDLL_CMNT_APPEND, &err, pdic12, 0, cmnt, 0);
					if (ret) {
						if (err == UTERR_WORD_EXISTS) {
							ret = 0;
							err = 0;
						} else {
							ret = err;
						}
					}
				}
			}
		}
	}
	return ret;
}

/* Adds or deletes a word, in a dictionary that is open for writing. */
int CUTGlobalApi::UTAPITangoFile(unsigned char *yomi, unsigned short *hyoki, int hinsi, int handle, int append)
{
	int ret;
	int closeRet; /* unused, but part of the layout */
	int callErr = 0; /* unused, but part of the layout */
	unsigned char yomiBuf[DIC_HYOKI_SIZE * 2];
	int pos;
	int err = 0;
	int bothCases; /* unused, but part of the layout */
	int failed = 0; /* unused, but part of the layout */
	DICINFO info;
	unsigned short hyokiBuf[DIC_HYOKI_SIZE];
	unsigned char yomiSrc[DIC_HYOKI_SIZE * 2];

	strcpy((char *)yomiSrc, (char *)yomi);
	wstrcpy(hyokiBuf, hyoki);
	ret = CC_Reading(yomiSrc, yomiBuf, 1);
	if (ret) {
		return ret;
	} else {
		ret = CheckHyokiw(hyokiBuf, &pos);
		if (ret)
			return ret;
	}

	/* As in UTAPICmntFile(), but here not even the version is set. */
	info.handle = handle;
	this->info = info;
	param1 = info.version; /* redundant as written, as the other three */
	param2 = UTACCESS_BOTH;
	param3 = status.okuri;
	param4 = status.unk_148;
	strcpy((char *)tango.yomi, (char *)yomiBuf);
	wstrcpy(tango.hyoki, hyokiBuf);
	tango.hinsi = hinsi;
	this->handle = info.handle;
	memset(&kugiri, 0, sizeof(kugiri));
	if (append) {
		if (status.systemWords)
			tango.kind = DICTANGO_SYSTEM;
		else
			tango.kind = DICTANGO_USER;
		ret = dic_dll_call(DICDLL_APPEND_WORD, &err, pdic12, 0, 0, 0);
	} else {
		tango.kind = UTKIND_ALL;
		ret = dic_dll_call(DICDLL_DELETE_WORD, &err, pdic12, 0, 0, 0);
	}
	if (ret)
		ret = err;
	return ret;
}

int CUTGlobalApi::UTAPITangoAppend(unsigned char *yomi, unsigned short *hyoki, unsigned char *name, int bothCases,
    int hinsi)
{
	int ret;
	int closeRet;
	int callErr = 0; /* unused, but part of the layout */
	unsigned char yomiBuf[DIC_HYOKI_SIZE * 2];
	int pos;
	int err = 0;
	int both;
	int failed = 0;
	DICINFO info;
	unsigned short hyokiBuf[DIC_HYOKI_SIZE];
	unsigned char yomiSrc[DIC_HYOKI_SIZE * 2];

	strcpy((char *)yomiSrc, (char *)yomi);
	wstrcpy(hyokiBuf, hyoki);
	strncpy((char *)info.name, (char *)name, sizeof(info.name));
	both = bothCases != 0;
	ret = dic_check(&info, &err, UTACCESS_BOTH);
	if (ret) {
		return err;
	} else {
		ret = CC_Reading(yomiSrc, yomiBuf, 1);
		if (ret) {
			return ret;
		} else {
			ret = CheckHyokiw(hyokiBuf, &pos);
			if (ret)
				return ret;
		}
	}

	this->info = info;
	param1 = info.version;
	param2 = UTACCESS_BOTH;
	param3 = status.okuri;
	param4 = status.unk_148;
	ret = dic_dll_call(DICDLL_OPEN, &err, pdic12, 0, 0, 0);
	if (ret)
		return err;
	else
		info.handle = handle;

	strcpy((char *)tango.yomi, (char *)yomiBuf);
	wstrcpy(tango.hyoki, hyokiBuf);
	tango.hinsi = hinsi;
	handle = info.handle;
	if (status.systemWords)
		tango.kind = DICTANGO_SYSTEM;
	else
		tango.kind = DICTANGO_USER;
	memset(&kugiri, 0, sizeof(kugiri));
	ret = tango_apnd(pdic12, &both, &failed, &err);
	if (ret)
		ret = err;

	handle = info.handle;
	param1 = failed;
	closeRet = dic_dll_call(DICDLL_CLOSE, &err, pdic12, 0, 0, 0);
	if (closeRet && ret == 0)
		ret = closeRet;
	return ret;
}

int CUTGlobalApi::UTAPITangoDelete(unsigned char *yomi, unsigned short *hyoki, unsigned char *name, int hinsi)
{
	int ret;
	int closeRet;
	unsigned char yomiBuf[DIC_HYOKI_SIZE * 2];
	int pos;
	int err = 0;
	int failed = 0; /* unused, but part of the layout */
	DICINFO info;
	unsigned short hyokiBuf[DIC_HYOKI_SIZE];

	wstrcpy(hyokiBuf, hyoki);
	strncpy((char *)info.name, (char *)name, sizeof(info.name));
	ret = dic_check(&info, &err, UTACCESS_BOTH);
	if (ret) {
		return err;
	} else {
		ret = CC_Reading(yomi, yomiBuf, 0);
		if (ret) {
			return ret;
		} else {
			ret = CheckHyokiw(hyokiBuf, &pos);
			if (ret)
				return ret;
		}
	}

	this->info = info;
	param1 = info.version;
	param2 = UTACCESS_BOTH;
	param3 = status.okuri;
	param4 = status.unk_148;
	ret = dic_dll_call(DICDLL_OPEN, &err, pdic12, 0, 0, 0);
	if (ret)
		return err;
	else
		info.handle = handle;

	strcpy((char *)tango.yomi, (char *)yomiBuf);
	wstrcpy(tango.hyoki, hyokiBuf);
	tango.hinsi = hinsi;
	handle = info.handle;
	tango.kind = UTKIND_ALL;
	ret = dic_dll_call(DICDLL_DELETE_WORD, &err, pdic12, 0, 0, 0);
	if (ret)
		ret = err;

	handle = info.handle;
	param1 = 0;
	closeRet = dic_dll_call(DICDLL_CLOSE, &err, pdic12, 0, 0, 0);
	if (closeRet && ret == 0)
		ret = closeRet;
	return ret;
}

int CUTGlobalApi::UTAPITangoChange(unsigned char *yomi, unsigned short *hyoki, unsigned char *newYomi,
    unsigned short *newHyoki, int hinsi, int newHinsi, int kind, int newKind, int unused, unsigned char *name)
{
	int ret;
	int closeRet;
	int callErr = 0; /* unused, but part of the layout */
	unsigned char yomiBuf[DIC_HYOKI_SIZE * 2];
	unsigned char newYomiBuf[DIC_HYOKI_SIZE * 2];
	int pos;
	int err = 0;
	DICINFO info;
	unsigned short hyokiBuf[DIC_HYOKI_SIZE];
	unsigned short newHyokiBuf[DIC_HYOKI_SIZE];
	unsigned char yomiSrc[DIC_HYOKI_SIZE * 2]; /* unused, but part of the layout */
	unsigned char newYomiSrc[DIC_HYOKI_SIZE * 2]; /* unused, but part of the layout */

	wstrcpy(hyokiBuf, hyoki);
	wstrcpy(newHyokiBuf, newHyoki);
	strncpy((char *)info.name, (char *)name, sizeof(info.name));
	ret = dic_check(&info, &err, UTACCESS_BOTH);
	if (ret) {
		return err;
	} else {
		ret = CC_Reading(yomi, yomiBuf, 0);
		if (ret) {
			return ret;
		} else {
			ret = CC_Reading(newYomi, newYomiBuf, 0);
			if (ret) {
				return ret;
			} else {
				ret = CheckHyokiw(hyokiBuf, &pos);
				if (ret) {
					return ret;
				} else {
					ret = CheckHyokiw(newHyokiBuf, &pos);
					if (ret)
						return ret;
				}
			}
		}
	}

	this->info = info;
	param1 = info.version;
	param2 = UTACCESS_BOTH;
	param3 = status.okuri;
	param4 = status.unk_148;
	ret = dic_dll_call(DICDLL_OPEN, &err, pdic12, 0, 0, 0);
	if (ret)
		return err;
	else
		info.handle = handle;

	strcpy((char *)tango.yomi, (char *)yomiBuf);
	wstrcpy(tango.hyoki, hyokiBuf);
	tango.hinsi = hinsi;
	tango.kind = kind;
	strcpy((char *)tango2.yomi, (char *)newYomiBuf);
	wstrcpy(tango2.hyoki, newHyokiBuf);
	tango2.hinsi = newHinsi;
	tango2.kind = newKind;
	handle = info.handle;
	ret = dic_dll_call(DICDLL_CHANGE_WORD, &err, pdic12, 0, 0, 0);
	if (ret)
		ret = err;

	handle = info.handle;
	param1 = 0;
	closeRet = dic_dll_call(DICDLL_CLOSE, &err, pdic12, 0, 0, 0);
	if (closeRet && ret == 0)
		ret = closeRet;
	return ret;
}

int CUTGlobalApi::UTAPIMakeDic(unsigned char *name, int user, unsigned char *title)
{
	int ret;
	int err = 0;
	DICINFO info;

	strncpy((char *)info.name, (char *)name, sizeof(info.name));
	this->info = info;
	param1 = user != 0;
	param2 = (int)title;
	ret = dic_dll_call(DICDLL_MAKE, &err, pdic12, 0, 0, 0);
	if (ret)
		ret = err;
	return ret;
}

int CUTGlobalApi::CC_Reading(unsigned char *src, unsigned char *dst, int convert)
{
	int ret = 0;

	if (convert)
		ret = ConvertHalf(src, dst);
	else
		strcpy((char *)dst, (char *)src);
	if (ret == -1) {
		ret = UTERR_YOMI_BAD_CHAR;
	} else {
		ret = CheckReading(dst);
		if (ret & READING_BAD_CHAR)
			ret = UTERR_YOMI_BAD_CHAR;
		else if (ret & READING_BAD_START)
			ret = UTERR_YOMI_BAD_START;
		else if (ret & READING_TOO_LONG)
			ret = UTERR_YOMI_TOO_LONG;
	}
	return ret;
}

/* From Shift JIS to the half-width kana and letters of the dictionaries; -1 if a character has no such form. */
int CUTGlobalApi::ConvertHalf(unsigned char *src, unsigned char *dst)
{
	int i;
	int n;
	unsigned int c;
	unsigned int byte;
	unsigned int code;
	unsigned int first;
	int ret = 0;

	n = 0;
	for (i = 0; src[i]; i++) {
		first = src[i];
		c = first;
		if ((c >= 0x80 && c < 0xA0) || c >= 0xE0) {
			code = (c << 8) + src[++i];
			if (khcnv(&code, 0) == 0) {
				byte = code & 0xFF; /* redundant as written */
				dst[n++] = code;
				/* It is a voicing mark, or a character that CheckZHCode() keeps. */
				if ((code & 0xFF00) != ' ' << 8) {
					byte = (code >> 8) & 0xFF;
					dst[n++] = byte;
				}
			} else {
				ret = -1;
				break;
			}
		} else {
			dst[n++] = c;
		}
	}
	dst[n] = 0;
	return ret;
}

int CUTGlobalApi::khcnv(unsigned int *code, int check)
{
	if (CheckZHCode(code))
		return 0;
	/* From hiragana to katakana, whose code 0x837F is not used. */
	if (*code > 0x829E && *code <= 0x82F1)
		*code += *code > 0x82DD ? 0xA2 : 0xA1;
	*code = mconve(*code);
	if (sconve((unsigned short *)code) != -1 && (check == 0 || (check == 1 && cdchk((unsigned char)*code) == 0)))
		return 0;
	return -1;
}

/* Whether a setting has the character keep its full-width form; CheckReading() then refuses it. */
int CUTGlobalApi::CheckZHCode(unsigned int *code)
{
	int i;
	int ret = 0;

	for (i = 0; i < HZDATA_KOSU; i++) {
		if (InitHZData[i].on && *code == InitHZData[i].zen)
			ret = 1;
	}
	return ret;
}

unsigned short CUTGlobalApi::mconve(unsigned short c)
{
	unsigned short base;
	unsigned short lo = c & 0xFF;
	unsigned short hi = (c >> 8) & 0xFF;

	base = 0x71;
	if (hi >= 0xA0)
		base = 0xB1;
	hi = hi - base;
	hi <<= 1;
	hi++;
	if (lo >= 0x80)
		lo--;
	if (lo >= 0x9E) {
		lo -= 0x7D;
		hi++;
	} else {
		lo -= 0x1F;
	}
	return (hi << 8) + lo;
}

int CUTGlobalApi::sconve(unsigned short *code)
{
	int i;
	unsigned char *p;
	unsigned char hi;
	unsigned char lo;

	for (i = 1; toktbl2Top[i]; i += 2) {
		if (*code == toktbl2Top[i]) {
			i--;
			*code = toktbl2Top[i];
			goto end;
		}
	}

	/* The rows of the katakana, of the hiragana and of the signs. */
	hi = (*code & 0xFF00) >> 8;
	lo = *code & 0xFF;
	if (hi == 0x25 || hi == 0x24)
		p = bkfkKana;
	else if (hi == 0x21)
		p = bkfk21;
	else
		goto other;
	/* The three tables are one after the other: a kana is searched up to the end of fksdf. */
	for (; *p != BKFK_END; p++, p++) {
		if (*p && *(p + 1) == lo) {
			lo = *p;
			if (p < fksde)
				hi = ' ';
			else if (p < fksdf)
				hi = 0xDE;
			else
				hi = 0xDF;
			*code = (hi << 8) + lo;
			goto end;
		}
	}

other:
	/* The row of the digits and of the letters; 0xFFFF: there is no half-width form. */
	if (hi == 0x23) {
		hi = ' ';
		if (lo < '0')
			*code = 0xFFFF;
		else if (lo <= '9')
			*code = (hi << 8) + lo;
		else if (lo < 'A')
			*code = 0xFFFF;
		else if (lo <= 'Z')
			*code = (hi << 8) + lo;
		else if (lo < 'a')
			*code = 0xFFFF;
		else if (lo <= 'z')
			*code = (hi << 8) + lo;
		else
			*code = 0xFFFF;
	} else {
		*code = 0xFFFF;
	}

end:
	return (short)*code;
}

/* Returns 0 if a reading can have the character, -1 otherwise. */
int CUTGlobalApi::cdchk(unsigned char c)
{
	unsigned char bad[] = "!,.?|\xA1\xA4\"()[]{}\xA2\xA3";
	unsigned char good[] = "\xE0\xE1\xE2\xE3\xE4"; /* the kana that JIS X 0201 does not have */
	int i;
	int ret = -1;

	for (i = 0; good[i]; i++) {
		if (c == good[i]) {
			ret = 0;
			break;
		}
	}
	if (ret == -1) {
		if (c <= 0x20 || (c >= 0x7F && c <= 0xA0) || c >= 0xE0) {
			ret = -1; /* redundant as written */
		} else {
			ret = 0;
			for (i = 0; bad[i]; i++) {
				if (c == bad[i]) {
					ret = -1;
					break;
				}
			}
		}
	}
	return ret;
}

/* Returns 0 if the dictionary is there and is one of ATOK 12; if not, err gets the reason. */
int CUTGlobalApi::dic_check(DICINFO *info, int *err, int access)
{
	switch (CheckTargetDicFace(info, access, 0)) {
	case DICFACE_OK:
		if (info->version == DICVER_ATOK12) {
			return 0;
		} else {
			*err = UTERR_OLD_DIC;
			break;
		}
	case DICFACE_NOT_FOUND: /* redundant as written; the default too */
		*err = UTERR_FILE_NOT_FOUND;
		break;
	case DICFACE_READONLY:
		*err = UTERR_READONLY;
		break;
	case DICFACE_NOT_DIC:
		*err = UTERR_NOT_DIC;
		break;
	case DICFACE_IN_USE:
		*err = UTERR_IN_USE;
		return -2;
	default:
		*err = UTERR_DIC;
		break;
	}
	return -1;
}

/*
 * Returns DICFACE_*. The name is the title of a set or, if there is no such set, that of a file. useAtok is always 0,
 * so only the sets of ATOK 12 count, whatever info->atok says.
 */
int CUTGlobalApi::CheckTargetDicFace(DICINFO *info, int access, int useAtok)
{
	int err;
	int ret;

	if (info->name == 0 /* redundant as written */ || strlen((char *)info->name) == 0)
		return DICFACE_NOT_DIC;
	if ((info->no = GetDicSetNameNo(info, useAtok)) != -1) {
		err = 0;
		this->info = *info;
		param2 = access;
		handle = 0;
		if (useAtok && info->atok == DICINFO_ATOK10) /* redundant as written, as the next one */
			ret = dic_dll_call(DICDLL_CHECK_ATOK_DIC, &err, pdic10, 0, 0, 0);
		else if (useAtok && info->atok == DICINFO_ATOK11)
			ret = dic_dll_call(DICDLL_CHECK_ATOK_DIC, &err, pdic11, 0, 0, 0);
		else
			ret = dic_dll_call(DICDLL_CHECK_ATOK_DIC, &err, pdic12, 0, 0, 0);
		if (ret == 0) {
			info->version = param1 & 0xFF;
			return DICFACE_OK;
		} else if (ret == DICDLL_READONLY) {
			return DICFACE_READONLY;
		} else if (err == UTERR_IN_USE) {
			return DICFACE_IN_USE;
		} else {
			return DICFACE_NOT_DIC;
		}
	}
	ret = CheckTargetDic(info, access);
	if (ret == DICFACE_1 || ret == DICFACE_NOT_FOUND) /* redundant as written */
		ret = DICFACE_NOT_DIC;
	else if (ret == DICFACE_OK)
		info->version = param1 & 0xFF;
	return ret;
}

/* Looks at a file with a CAtokDic of its own. */
int CUTGlobalApi::CheckTargetDic(DICINFO *info, int access)
{
	int ret;
	CAtokDic dic;
	unsigned char name[DICNAME_SIZE] = { 0 };

	strcpy((char *)name, (char *)info->name); /* redundant as written */
	dic.uid = uid;
	dic.gid = gid;
	dic.CallDicCmn(DICCMN_INIT, 0);
	SetDicSet(&dic, psetting12);
	return IsDicFile(&dic, info, access);
}

/* Gives the settings to dic. Returns 0 if it does not take the files of a set. */
int CUTGlobalApi::SetDicSet(CAtokDic *dic, tagTDICCHGINFO *setting)
{
	int i;
	int j;
	TDICSETS *sets;
	tagDICFILESET set;
	int no;
	unsigned long oldOkuri;
	tagCMNPAC pac;

	sets = &setting->dic;
	pac.value = status.okuri;
	dic->CallDicCmn(DICCMN_SET_OKURI_MODE, &pac);
	oldOkuri = pac.oldValue; /* redundant as written */
	if (status.hnZn) {
		pac.flag = 1;
		dic->CallDicCmn(DICCMN_SET_HNZN_HYOKI_MODE, &pac);
		pac.value = status.hnZnKind1;
		dic->CallDicCmn(DICCMN_SET_HNZN_HYOKI_KIND1, &pac);
		pac.value = status.hnZnKind2 << 8;
		dic->CallDicCmn(DICCMN_SET_HNZN_HYOKI_KIND2, &pac);
		pac.value = status.hnZnKind3 << 16;
		dic->CallDicCmn(DICCMN_SET_HNZN_HYOKI_KIND3, &pac);
		pac.data = status.hanKigo;
		dic->CallDicCmn(DICCMN_SET_HAN_HYOKI_KIGO, &pac);
		pac.data = status.zenKigo;
		dic->CallDicCmn(DICCMN_SET_ZEN_HYOKI_KIGO, &pac);
		pac.flag = status.hnZnTangoKind;
		dic->CallDicCmn(DICCMN_SET_HNZN_HYOKI_TANGO_KIND, &pac);
	} else {
		pac.flag = 0;
		dic->CallDicCmn(DICCMN_SET_HNZN_HYOKI_MODE, &pac);
	}
	for (i = 0; i < UTDICSET_KOSU; i++) {
		no = i != UTDICSET_KOSU - 1 ? i + 1 : 0;
		set.no = no;
		set.user = sets->sets[i].user;
		set.system = sets->sets[i].system;
		if (*set.system || *set.user) {
			for (j = 0; j < UTASSIST_KOSU; j++) {
				set.assist[j] = sets->sets[i].assist[j];
				if (*set.assist[j] == 0)
					set.assist[j] = 0;
			}
			pac.set = &set;
			if (!dic->CallDicCmn(DICCMN_SET_DIC_NAME, &pac))
				return 0;
		}
	}
	return 1;
}

/* Returns DICFACE_*. */
int CUTGlobalApi::IsDicFile(CAtokDic *dic, DICINFO *info, int access)
{
	int err;
	int ret = 0; /* redundant as written */

	info->no = GetDicSetNameNo(info, 0); /* redundant as written: it is -1 already */
	this->info = *info;
	param2 = access;
	handle = 0;
	err = 0;
	ret = dic_dll_call(DICDLL_CHECK_ATOK_DIC, &err, dic, 0, 0, 0);
	if (ret == 0)
		info->version = param1; /* redundant as written */
	else if (ret == DICDLL_READONLY)
		ret = DICFACE_READONLY;
	else if (err == UTERR_IN_USE)
		ret = DICFACE_IN_USE;
	else
		ret = DICFACE_NOT_DIC;
	return ret;
}

/* Returns 1 if a comes before b, -1 if it comes after it: the other way round of aut_cmphyokiw(). */
int CUTGlobalApi::aut_cmpyomi(unsigned char *a, unsigned char *b)
{
	int ret = 0;

	for (;;) {
		if (*a != *b) {
			if (*a < *b)
				ret = 1;
			else
				ret = -1;
			break;
		}
		if (*a == 0)
			break;
		a++;
		b++;
	}
	return ret;
}

int CUTGlobalApi::aut_cmphyokiw(unsigned short *a, unsigned short *b)
{
	int ret = 0;

	for (;;) {
		if (*a != *b) {
			if (*a < *b)
				ret = -1;
			else
				ret = 1;
			break;
		}
		if (*a == 0)
			break;
		a++;
		b++;
	}
	return ret;
}

int CUTGlobalApi::GetDicSetNameNo(DICINFO *info, int useAtok)
{
	int no = -1;

	if (CheckDicSetName(info->name) == 0)
		no = ssGetDicSetNameNo(info, useAtok);
	return no;
}

/* Returns 0 if a title can have this length, -1 if not. */
int CUTGlobalApi::CheckDicSetName(unsigned char *name)
{
	int len;
	int ret = 0;

	len = strlen((char *)name);
	if (len == 0 || len > TDIC_TITLE_SIZE - 1)
		return -1;
	return ret;
}

int CUTGlobalApi::ssGetDicSetNameNo(DICINFO *info, int useAtok)
{
	int ret = -1;
	int i;
	int no;
	TDICSETS *dic;
	int atok;
	unsigned char title[TDIC_TITLE_SIZE];

	atok = useAtok ? info->atok : DICINFO_ATOK12;
	if (atok == DICINFO_ATOK10 && info->atok == DICINFO_ATOK10) { /* redundant as written, as the next one */
		dic = &psetting10->dic;
	} else if (atok == DICINFO_ATOK11 && info->atok == DICINFO_ATOK11) {
		dic = &psetting11->dic;
	} else {
		info->atok = DICINFO_ATOK12;
		dic = &psetting12->dic;
	}
	for (i = 0; i < UTDICSET_KOSU; i++) {
		no = i != UTDICSET_KOSU - 1 ? i + 1 : 0;
		strcpy((char *)title, (char *)dic->sets[i].title);
		if (strcmp((char *)title, (char *)info->name) == 0) {
			int j;

			ret = no;
			strcpy((char *)info->user, (char *)dic->sets[i].user);
			strcpy((char *)info->system, (char *)dic->sets[i].system);
			for (j = 0; j < UTASSIST_KOSU; j++)
				strcpy((char *)info->assist[j], (char *)dic->sets[i].assist[j]);
			break;
		}
	}
	return ret;
}

/* pos: the bad character. The limit is one too high: UTTANGO::hyoki has no room for the end of 65 characters. */
int CUTGlobalApi::CheckHyokiw(unsigned short *hyoki, int *pos)
{
	int i;
	int ret = 0;

	for (i = 0; hyoki[i]; i++) {
		if (hyoki[i] < 0x20) {
			ret = UTERR_HYOKI_BAD_CHAR;
			break;
		}
		if (i > CMNT_STR_LEN) {
			ret = UTERR_HYOKI_TOO_LONG;
			break;
		}
	}
	if (ret)
		*pos = i;
	return ret;
}

/* Calls a function of the dictionaries; if its result is less than 0, err gets a UTERR_*, unless it has one. */
int CUTGlobalApi::dic_dll_call(int no, int *err, CAtokDic *dic, CAtokDic *dic2, tagCMNTPAC *cmnt, tagCMNTPAC *cmnt2)
{
	int ret = 0;

	switch (no) {
	case DICDLL_GET_DLL_VERSION:
		ret = DICDLL_GetDllVersion(dic);
		break;
	case DICDLL_CHECK_ATOK_DIC:
		ret = DICDLL_CheckAtokDic(dic);
		break;
	case DICDLL_LOCK:
		ret = DICDLL_Lock(dic);
		break;
	case DICDLL_UNLOCK:
		ret = DICDLL_UnLock(dic);
		break;
	case DICDLL_OPEN:
		ret = DICDLL_Open(dic);
		break;
	case DICDLL_CLOSE:
		ret = DICDLL_Close(dic);
		break;
	case DICDLL_SEARCH:
		ret = DICDLL_Search2(dic);
		break;
	case DICDLL_APPEND_WORD:
		ret = DICDLL_AppendWord(dic);
		break;
	case DICDLL_DELETE_WORD:
		ret = DICDLL_DeleteWord(dic);
		break;
	case DICDLL_SEARCH_WORD:
		ret = DICDLL_SearchWord(dic);
		break;
	case DICDLL_CHANGE_WORD:
		ret = DICDLL_ChangeWord(dic);
		break;
	case DICDLL_GAB_COLLECT:
		ret = DICDLL_GabCollect(dic);
		break;
	case DICDLL_BLOCK_DIVIDE:
		ret = DICDLL_BlockDivide(dic);
		break;
	case DICDLL_BLOCK_EXTEND:
		ret = DICDLL_BlockExtend(dic);
		break;
	case DICDLL_END_PROC:
		ret = DICDLL_EndProc(dic);
		break;
	case DICDLL_MAKE:
		ret = DICDLL_Make(dic);
		break;
	case DICDLL_EX_SEARCH:
		ret = DICDLL_ExSearch(dic);
		break;
	case DICDLL_EX_APPEND:
		ret = DICDLL_ExAppend(dic);
		break;
	case DICDLL_EX_DELETE:
		ret = DICDLL_ExDelete(dic);
		break;
	case DICDLL_EX_MERGE:
		ret = DICDLL_ExMerge(dic, dic2);
		break;
	case DICDLL_CMNT_APPEND:
		ret = DICDLL_CmntAppend(dic, cmnt);
		break;
	case DICDLL_CMNT_DELETE:
		ret = DICDLL_CmntDelete(dic, cmnt);
		break;
	case DICDLL_CMNT_CHANGE:
		ret = DICDLL_CmntChange(dic, cmnt, cmnt2);
		break;
	case DICDLL_CMNT_GET:
		ret = DICDLL_CmntGet(dic, cmnt);
		break;
	case DICDLL_SEARCH2:
		ret = DICDLL_Search2(dic);
		break;
	case DICDLL_CMNT_MERG:
		ret = DICDLL_CmntMerg(dic, cmnt);
		break;
	case DICDLL_DICSET_UPDATE:
		ret = DICDLL_DicsetUpdate(dic);
		break;
	default:
		break;
	}
	if (ret < 0 && *err == 0)
		*err = exchange_errormsg(error);
	return ret;
}

/* From ATOKERR_* to UTERR_*; -1 if the dictionaries gave no reason. */
int CUTGlobalApi::exchange_errormsg(int error)
{
	int msg;

	switch (error) {
	case ATOKERR_RECORD_FULL:
		msg = UTERR_RECORD_FULL;
		break;
	case ATOKERR_BLOCK_FULL:
	case BC_ERR_FULL:
		msg = UTERR_BLOCK_FULL;
		break;
	case ATOKERR_DISK_FULL:
		msg = UTERR_DISK_FULL;
		break;
	case ATOKERR_WORD_NOT_FOUND:
		msg = UTERR_WORD_NOT_FOUND;
		break;
	case ATOKERR_WORD_EXISTS:
		msg = UTERR_WORD_EXISTS;
		break;
	case ATOKERR_CANNOT_OPEN:
		msg = UTERR_CANNOT_OPEN;
		break;
	case ATOKERR_BAD_VERSION:
		msg = UTERR_BAD_VERSION;
		break;
	case ATOKERR_NOT_DIC:
	case ATOKERR_WRONG_KIND:
	case ATOKERR_NO_DIC_NAME:
		msg = UTERR_NOT_DIC;
		break;
	case ATOKERR_HANDLE_IN_USE:
		msg = UTERR_IN_USE;
		break;
	case ATOKERR_FILE_NOT_FOUND:
		msg = UTERR_FILE_NOT_FOUND;
		break;
	case 0:
		msg = -1;
		break;
	case ATOKERR_NO_LIBRARY:
		msg = UTERR_NO_LIBRARY;
		break;
	case ATOKERR_NOT_USER_CMNT:
		msg = UTERR_NOT_USER_CMNT;
		break;
	case ATOKERR_CMNT_FULL:
		msg = UTERR_CMNT_FULL;
		break;
	default:
		msg = UTERR_OTHER;
		break;
	}
	return msg;
}

/* Adds the word of tango; if bothCases is 1, also with the capital and the small letters of its reading exchanged. */
int CUTGlobalApi::tango_apnd(CAtokDic *dic, int *bothCases, int *failed, int *err)
{
	int ret;
	int unused = 0; /* unused, but part of the layout */

again:
	ret = dic_dll_call(DICDLL_APPEND_WORD, err, dic, 0, 0, 0);
	if (ret == 0) {
		if (*bothCases == 1) {
			*bothCases = 0;
			if (reverse_yomi((char *)tango.yomi)) {
				unused = 0;
				goto again;
			}
		}
		if (dic_dll_call(DICDLL_END_PROC, err, dic, 0, 0, 0)) /* redundant as written */
			ret = -1;
	} else {
		*failed = 1;
	}
	return ret;
}

/* Exchanges the capital and the small letters. Returns 1 if there are any. */
int CUTGlobalApi::reverse_yomi(char *yomi)
{
	char diff = 'a' - 'A';
	int changed = 0;

	while (*yomi) {
		if (*yomi >= 'A' && *yomi <= 'Z') {
			*yomi = *yomi + diff;
			changed = 1;
		} else if (*yomi >= 'a' && *yomi <= 'z') {
			*yomi = *yomi - diff;
			changed = 1;
		}
		yomi++;
	}
	return changed;
}

void CUTGlobalApi::SetTangoSet1PreDllCall(tagTANGO *dst, UTTANGO *src)
{
	dst->yomi = src->yomi;
	dst->hyoki = src->hyoki;
	dst->hinsi = src->hinsi;
	dst->kind = src->kind;
}

void CUTGlobalApi::SetDicSetPreDllCall(tagUTPAC *pac, tagDICSET *dicSet)
{
	int i;

	dicSet->handle = handle;
	dicSet->no = info.no;
	if (info.atok == DICINFO_ATOK11 || info.atok == DICINFO_ATOK10) {
		if (dicSet->no == -1) {
			dicSet->name = info.name;
		} else {
			/* The dictionaries know only the sets of ATOK 12: here the set is its files. */
			dicSet->no = (unsigned long)-1;
			dicSet->name = 0;
			dicSet->files->no = dicSet->no;
			dicSet->files->user = info.user;
			dicSet->files->system = info.system;
			for (i = 0; i < UTASSIST_KOSU; i++)
				dicSet->files->assist[i] = info.assist[i];
		}
	} else {
		info.user[0] = 0;
		info.system[0] = 0;
		for (i = 0; i < UTASSIST_KOSU; i++)
			info.assist[i][0] = 0;
		dicSet->name = info.name;
	}
}

void CUTGlobalApi::SetSearchPreDLLCall(tagSEARCH *search)
{
	search->first = searchFirst;
	search->last = searchLast;
	search->current = searchCurrent;
}

/* Nothing calls it. */
void CUTGlobalApi::SetSearchHinsiSet(unsigned char *dst)
{
	strncpy((char *)dst, (char *)&hinsiTbl[1], HINSI_KOSU);
}

/* Returns READING_*, 0 if the reading is good. */
int CUTGlobalApi::CheckReading(unsigned char *yomi)
{
	int ret = 0;
	int i;

	if (CheckStartReading(*yomi) == -1)
		ret |= READING_BAD_START;
	for (i = 0; yomi[i]; i++) {
		if (cdchk(yomi[i]) == -1)
			ret |= READING_BAD_CHAR;
	}
	if (i > WORD_READING_MAX)
		ret |= READING_TOO_LONG;
	return ret;
}

/* Returns -1 for the long vowel mark and the voicing marks, that a reading cannot start with. */
int CUTGlobalApi::CheckStartReading(unsigned char c)
{
	unsigned char bad[] = "\xB0\xDE\xDF";
	int i;
	int ret = 0;

	for (i = 0; bad[i]; i++) {
		if (c == bad[i]) {
			ret = -1;
			break;
		}
	}
	return ret;
}

/* Does nothing, as the other DICDLL_ functions that only return 0. */
int CUTGlobalApi::DICDLL_GetDllVersion(CAtokDic *dic)
{
	return 0;
}

/* Returns 0, -1 or DICDLL_READONLY; param1 gets the version. */
int CUTGlobalApi::DICDLL_CheckAtokDic(CAtokDic *dic)
{
	tagUTPAC pac;
	int ret;
	tagDICSET dicSet;
	tagDICFILESET files;

	dicSet.files = &files;
	SetDicSetPreDllCall(&pac, &dicSet);
	pac.set = &dicSet;
	if (param2 == UTACCESS_READ)
		pac.value2 = FILE_READ;
	else if (param2 == UTACCESS_WRITE)
		pac.value2 = FILE_WRITE;
	else
		pac.value2 = FILE_READ | FILE_WRITE;
	ret = dic->CallDicUtl(DICUTL_CHECK_ATOK_DIC, &pac);
	found = pac.error; /* not pac.found, as in the other calls */
	param1 = pac.value;
	error = pac.error;
	if (ret && pac.flag == 0)
		return DICDLL_READONLY;
	return ret == 0 ? -1 : 0;
}

int CUTGlobalApi::DICDLL_Lock(CAtokDic *dic)
{
	return 0;
}

int CUTGlobalApi::DICDLL_UnLock(CAtokDic *dic)
{
	return 0;
}

int CUTGlobalApi::DICDLL_Open(CAtokDic *dic)
{
	tagUTPAC pac;
	int ret;
	tagDICSET dicSet;
	tagDICFILESET files;

	dicSet.files = &files;
	SetDicSetPreDllCall(&pac, &dicSet);
	pac.set = &dicSet;
	pac.value = param1;
	if (param2 == UTACCESS_READ)
		pac.value2 = FILE_READ;
	else if (param2 == UTACCESS_WRITE)
		pac.value2 = FILE_WRITE;
	else
		pac.value2 = FILE_READ | FILE_WRITE;
	ret = dic->CallDicUtl(DICUTL_OPEN, &pac);
	found = pac.found;
	param3 = pac.result;
	handle = pac.set->handle;
	error = pac.error;
	return ret == 0 ? -1 : 0;
}

int CUTGlobalApi::DICDLL_Close(CAtokDic *dic)
{
	tagUTPAC pac;
	int ret;
	tagDICSET dicSet;
	tagDICFILESET files;

	dicSet.files = &files;
	SetDicSetPreDllCall(&pac, &dicSet);
	pac.set = &dicSet;
	ret = dic->CallDicUtl(DICUTL_CLOSE, &pac);
	found = pac.found;
	error = pac.error;
	if (ret) {
		handle = 0;
		ret = 0;
	} else {
		ret = -1;
	}
	return ret;
}

/* Nothing calls it. */
int CUTGlobalApi::DICDLL_Search(CAtokDic *dic)
{
	tagUTPAC pac;
	int ret;
	tagDICSET dicSet;
	tagSEARCH search;
	tagTANGO word;
	tagDICFILESET files;

	dicSet.files = &files;
	word.yomi = tango.yomi;
	word.hyoki = tango.hyoki;
	pac.tango = &word;
	SetDicSetPreDllCall(&pac, &dicSet);
	pac.set = &dicSet;
	SetSearchPreDLLCall(&search);
	pac.data = &search;
	pac.data2 = hinsiTbl;
	pac.data3 = &kugiri;
	pac.value = param1;
	pac.value2 = param2;
	ret = dic->CallDicUtl(DICUTL_SEARCH, &pac);
	param1 = pac.result;
	param3 = pac.result2;
	found = pac.found;
	tango.hinsi = pac.tango->hinsi;
	tango.kind = pac.tango->kind;
	error = pac.error;
	if (ret) {
		switch (pac.found) {
		case SRCHRES_END:
			ret = 2;
			break;
		case SRCHRES_FOUND:
			ret = 0;
			strcpy((char *)searchCurrent, (char *)tango.yomi);
			break;
		case SRCHRES_CONTINUE:
			ret = 1;
			break;
		case SRCHRES_NO_WORD:
			ret = 1;
			break;
		default:
			ret = -1;
		}
	} else {
		ret = -1;
	}
	return ret;
}

int CUTGlobalApi::DICDLL_AppendWord(CAtokDic *dic)
{
	tagUTPAC pac;
	int ret;
	tagDICSET dicSet;
	tagTANGO word;
	tagDICFILESET files;

	dicSet.files = &files;
	SetTangoSet1PreDllCall(&word, &tango);
	pac.tango = &word;
	SetDicSetPreDllCall(&pac, &dicSet);
	pac.set = &dicSet;
	pac.data = &kugiri;
	pac.flag = status.wordLimit;
	ret = dic->CallDicUtl(DICUTL_APPEND_WORD, &pac);
	found = pac.found;
	param1 = pac.value;
	error = pac.error;
	return ret == 0 ? -1 : 0;
}

int CUTGlobalApi::DICDLL_DeleteWord(CAtokDic *dic)
{
	tagUTPAC pac;
	int ret;
	tagDICSET dicSet;
	tagTANGO word;
	tagDICFILESET files;

	dicSet.files = &files;
	SetTangoSet1PreDllCall(&word, &tango);
	pac.tango = &word;
	SetDicSetPreDllCall(&pac, &dicSet);
	pac.set = &dicSet;
	ret = dic->CallDicUtl(DICUTL_DELETE_WORD, &pac);
	found = pac.found;
	error = pac.error;
	return ret == 0 ? -1 : 0;
}

/* Returns SEARCHWORD_*, -1 on an error; param1 gets how many parts of speech were found. */
int CUTGlobalApi::DICDLL_SearchWord(CAtokDic *dic)
{
	tagUTPAC pac;
	int ret;
	tagDICSET dicSet;
	tagTANGO word;
	tagDICFILESET files;

	dicSet.files = &files;
	SetDicSetPreDllCall(&pac, &dicSet);
	pac.set = &dicSet;
	SetTangoSet1PreDllCall(&word, &tango);
	pac.tango = &word;
	pac.data = hinsiTbl;
	ret = dic->CallDicUtl(DICUTL_SEARCH_WORD, &pac);
	found = pac.found;
	error = pac.error;
	if (ret) {
		switch (pac.found) {
		case SEARCHWORD_OK:
			ret = SEARCHWORD_OK;
			break;
		case 1: /* redundant as written, as the next one: there are no such results */
			ret = 1;
			break;
		case 2:
			ret = 2;
			break;
		case SEARCHWORD_NO_HINSI:
			ret = SEARCHWORD_NO_HINSI;
			break;
		case SEARCHWORD_NO_HYOKI:
			ret = SEARCHWORD_NO_HYOKI;
			break;
		case SEARCHWORD_NO_YOMI:
			ret = SEARCHWORD_NO_YOMI;
			break;
		case SEARCHWORD_NO_KIND:
			ret = SEARCHWORD_NO_KIND;
			break;
		}
	} else {
		ret = -1;
	}
	param1 = pac.value;
	return ret;
}

int CUTGlobalApi::DICDLL_ChangeWord(CAtokDic *dic)
{
	tagUTPAC pac;
	int ret;
	tagDICSET dicSet;
	tagTANGO word;
	tagTANGO newWord;
	tagDICFILESET files;

	dicSet.files = &files;
	SetTangoSet1PreDllCall(&word, &tango);
	SetTangoSet1PreDllCall(&newWord, &tango2);
	pac.tango = &word;
	pac.tango2 = &newWord;
	SetDicSetPreDllCall(&pac, &dicSet);
	pac.set = &dicSet;
	ret = dic->CallDicUtl(DICUTL_CHANGE_WORD, &pac);
	found = pac.found;
	error = pac.error;
	return ret == 0 ? -1 : 0;
}

/* Returns 0 if there is more to do, 1 if not, -1 on an error; so does DICDLL_BlockExtend(). */
int CUTGlobalApi::DICDLL_GabCollect(CAtokDic *dic)
{
	tagUTPAC pac;
	int ret;
	tagDICSET dicSet;
	tagDICFILESET files;

	dicSet.files = &files;
	SetDicSetPreDllCall(&pac, &dicSet);
	pac.set = &dicSet;
	pac.value = param1;
	ret = dic->CallDicUtl(DICUTL_GAB_COLLECT, &pac);
	found = pac.found;
	param1 = pac.value2;
	error = pac.error;
	if (ret) {
		switch (pac.found) {
		case 0:
			ret = 1;
			break;
		case 1:
			ret = 0;
			break;
		default:
			ret = -1;
			break;
		}
	} else {
		ret = -1;
	}
	return ret;
}

int CUTGlobalApi::DICDLL_BlockDivide(CAtokDic *dic)
{
	return 0;
}

int CUTGlobalApi::DICDLL_BlockExtend(CAtokDic *dic)
{
	tagUTPAC pac;
	int ret;
	tagDICSET dicSet;
	tagDICFILESET files;

	dicSet.files = &files;
	SetDicSetPreDllCall(&pac, &dicSet);
	pac.set = &dicSet;
	pac.value = param1;
	ret = dic->CallDicUtl(DICUTL_EXTEND_BLOCK, &pac);
	found = pac.found;
	param3 = pac.result;
	error = pac.error;
	if (ret) {
		switch (pac.found) {
		case 0:
			ret = 1;
			break;
		case 1:
			ret = 0;
			param2 = pac.value2;
			break;
		default:
			ret = -1;
			break;
		}
	} else {
		ret = -1;
	}
	return ret;
}

int CUTGlobalApi::DICDLL_EndProc(CAtokDic *dic)
{
	return 0;
}

int CUTGlobalApi::DICDLL_Make(CAtokDic *dic)
{
	tagUTPAC pac;
	int ret;
	tagDICSET dicSet;
	tagDICFILESET files;

	dicSet.files = &files;
	SetDicSetPreDllCall(&pac, &dicSet);
	pac.set = &dicSet;
	pac.data = (void *)param2;
	pac.flag = param1;
	ret = dic->CallDicUtl(DICUTL_MAKE_DIC_FILE, &pac);
	found = pac.found;
	error = pac.error;
	return ret == 0 ? -1 : 0;
}

/*
 * Looks which proper nouns the word is, but only for two pairs of its part of speech and `hinsi`: for the others it
 * returns 1. found: a bit for each part of speech from HINSI_PROPER_FIRST on, or the error. Nothing calls it, nor
 * CheckOldSetubigo().
 */
int CUTGlobalApi::CheckOldKoyu(CAtokDic *dic, UTTANGO *word, int hinsi, int *found)
{
	UTTANGO save = tango;
	int oldHinsi;
	int ret;
	int err;
	int i;
	int first;
	int last;
	int bit;

	oldHinsi = word->hinsi;
	first = HINSI_PROPER_FIRST;
	last = hinsi == HINSI_KOYU_IPPAN ? HINSI_KOYU_HOKA : HINSI_KOYU_IPPAN;
	bit = 1;
	*found = 0;
	if (hinsi == HINSI_KOYU_SHOHIN && oldHinsi == HINSI_KOYU_IPPAN)
		;
	else if (hinsi == HINSI_KOYU_IPPAN && oldHinsi == HINSI_KOYU_HOKA)
		;
	else
		return 1;

	aut_wcharcpy(tango.hyoki, word->hyoki);
	strcpy((char *)tango.yomi, (char *)word->yomi);
	tango.hinsi = TANGO_HINSI_ALL;
	tango.kind = UTKIND_ALL;
	memset(hinsiTbl, 0, HINSI_KOSU);
	ret = dic_dll_call(DICDLL_SEARCH_WORD, &err, dic, 0, 0, 0);
	if (ret > 0) {
		ret = 0;
	} else if (ret == -1) {
		*found = err;
		if (err == UTERR_WORD_NOT_FOUND)
			ret = 0;
	} else {
		for (i = first - 1; i <= last - 1; i++) {
			if (hinsiTbl[i])
				*found |= bit;
			bit <<= 1;
		}
	}
	tango = save;
	return ret;
}

int CUTGlobalApi::CheckOldSetubigo(CAtokDic *dic, UTTANGO *word, int *found)
{
	UTTANGO save = tango;
	int oldHinsi;
	int ret;
	int err;
	int i;
	int first;
	int last;
	int bit;

	oldHinsi = word->hinsi;
	err = 0;
	first = HINSI_SETSUBIGO;
	last = HINSI_JOSUSHI;
	bit = 1;
	*found = 0;
	if (oldHinsi != HINSI_SETSUBIGO)
		return 1;

	aut_wcharcpy(tango.hyoki, word->hyoki);
	strcpy((char *)tango.yomi, (char *)word->yomi);
	tango.hinsi = TANGO_HINSI_ALL;
	tango.kind = UTKIND_ALL;
	memset(hinsiTbl, 0, HINSI_KOSU);
	ret = dic_dll_call(DICDLL_SEARCH_WORD, &err, dic, 0, 0, 0);
	if (ret > 0) {
		ret = 0;
	} else if (ret == -1) {
		*found = err;
		if (err == UTERR_WORD_NOT_FOUND)
			ret = 0;
	} else {
		for (i = first - 1; i <= last - 1; i++) {
			if (hinsiTbl[i])
				*found |= bit;
			bit <<= 1;
		}
	}
	tango = save;
	return ret;
}

int CUTGlobalApi::DICDLL_CmntAppend(CAtokDic *dic, tagCMNTPAC *cmnt)
{
	tagUTPAC pac;
	int ret;
	tagDICSET dicSet;
	tagTANGO word;
	tagDICFILESET files;

	dicSet.files = &files;
	SetTangoSet1PreDllCall(&word, &tango);
	pac.tango = &word;
	SetDicSetPreDllCall(&pac, &dicSet);
	pac.set = &dicSet;
	pac.data = cmnt;
	ret = dic->CallDicUtl(DICUTL_APPEND_CMNT, &pac);
	found = pac.found;
	param1 = pac.value;
	error = pac.error;
	return ret == 0 ? -1 : 0;
}

int CUTGlobalApi::DICDLL_CmntDelete(CAtokDic *dic, tagCMNTPAC *cmnt)
{
	tagUTPAC pac;
	int ret;
	tagDICSET dicSet;
	tagTANGO word;
	tagDICFILESET files;

	dicSet.files = &files;
	SetTangoSet1PreDllCall(&word, &tango);
	pac.tango = &word;
	SetDicSetPreDllCall(&pac, &dicSet);
	pac.set = &dicSet;
	pac.data = cmnt;
	ret = dic->CallDicUtl(DICUTL_DELETE_CMNT, &pac);
	found = pac.found;
	param1 = pac.value;
	error = pac.error;
	return ret == 0 ? -1 : 0;
}

int CUTGlobalApi::DICDLL_CmntChange(CAtokDic *dic, tagCMNTPAC *from, tagCMNTPAC *to)
{
	return 0;
}

int CUTGlobalApi::DICDLL_CmntGet(CAtokDic *dic, tagCMNTPAC *cmnt)
{
	tagUTPAC pac;
	int ret;
	tagDICSET dicSet;
	tagTANGO word;
	tagDICFILESET files;

	dicSet.files = &files;
	SetTangoSet1PreDllCall(&word, &tango);
	pac.tango = &word;
	SetDicSetPreDllCall(&pac, &dicSet);
	pac.set = &dicSet;
	pac.value = param2;
	pac.data = cmnt;
	ret = dic->CallDicUtl(DICUTL_GET_CMNT, &pac);
	found = pac.found;
	param1 = pac.value;
	error = pac.error;
	return ret == 0 ? -1 : 0;
}

/*
 * As DICDLL_Search(), but it can go on with a search that has not come to a word yet. Returns 0 for a word, 1 if the
 * search has to go on, 2 at its end, -1 on an error.
 */
int CUTGlobalApi::DICDLL_Search2(CAtokDic *dic)
{
	static int resume = 0;
	tagUTPAC pac;
	int ret;
	tagDICSET dicSet;
	tagSEARCH search;
	tagTANGO word;
	tagDICFILESET files;

	dicSet.files = &files;
	word.yomi = tango.yomi;
	word.hyoki = tango.hyoki;
	pac.tango = &word;
	SetDicSetPreDllCall(&pac, &dicSet);
	pac.set = &dicSet;
	SetSearchPreDLLCall(&search);
	pac.data = &search;
	pac.data2 = hinsiTbl;
	pac.data3 = &kugiri;
	pac.value = param1;
	if (resume && (param2 == SRCH_RESUME || param2 == UTSRCH_RESUME))
		pac.value2 = SRCH_NEXT;
	else if (param2 == UTSRCH_RESUME)
		pac.value2 = SRCH_RESUME;
	else
		pac.value2 = param2;
	pac.found = 0;
	ret = dic->CallDicUtl(DICUTL_SEARCH, &pac);
	param1 = pac.result;
	param3 = pac.result2;
	found = pac.found;
	tango.hinsi = pac.tango->hinsi;
	tango.kind = pac.tango->kind;
	tango.hasCmnt = pac.flag2;
	hasKugiri = pac.flag;
	error = pac.error;
	if (ret) {
		resume = 0;
		switch (pac.found) {
		case SRCHRES_END:
			ret = 2;
			break;
		case SRCHRES_FOUND:
			ret = 0;
			strcpy((char *)searchCurrent, (char *)tango.yomi);
			break;
		case SRCHRES_CONTINUE:
			ret = 1;
			break;
		case SRCHRES_NO_WORD:
			ret = 1;
			break;
		case SRCHRES_RESUME:
			ret = 1;
			resume = 1;
			break;
		default:
			ret = -1;
		}
	} else {
		ret = -1;
	}
	return ret;
}

int CUTGlobalApi::DICDLL_CmntMerg(CAtokDic *dic, tagCMNTPAC *cmnt)
{
	tagUTPAC pac;
	int ret;
	tagDICSET dicSet;
	tagTANGO word;
	tagDICFILESET files;

	dicSet.files = &files;
	SetTangoSet1PreDllCall(&word, &tango);
	pac.tango = &word;
	SetDicSetPreDllCall(&pac, &dicSet);
	pac.set = &dicSet;
	pac.data = cmnt;
	ret = dic->CallDicUtl(DICUTL_MERGE_CMNT, &pac);
	found = pac.found;
	param1 = pac.value;
	error = pac.error;
	return ret == 0 ? -1 : 0;
}

int CUTGlobalApi::DICDLL_DicsetUpdate(CAtokDic *dic)
{
	return 0;
}

/* Gives the next pair of words, the one that comes first in tango; param1: SRCH_*. Nothing asks for it. */
int CUTGlobalApi::DICDLL_ExSearch(CAtokDic *dic)
{
	static int resume = 0;
	tagUTPAC pac;
	int ret;
	tagDICSET dicSet;
	tagSEARCH search;
	tagTANGO word;
	tagTANGO word2;
	tagDICFILESET files;
	int yomiCmp;
	int hyokiCmp;

	dicSet.files = &files;
	if (param1 == SRCH_START) {
		nextTango.yomi[0] = 0;
		nextTango.hyoki[0] = 0;
		nextTango.hinsi = HINSI_MEISHI;
		nextTango.kind = DICTANGO_SYSTEM;
	} else {
		tango = nextTango;
	}
	SetTangoSet1PreDllCall(&word, &tango);
	SetTangoSet1PreDllCall(&word2, &tango2);
	pac.tango = &word;
	pac.tango2 = &word2;
	SetDicSetPreDllCall(&pac, &dicSet);
	pac.set = &dicSet;
	SetSearchPreDLLCall(&search);
	pac.data = &search;
	if (resume && param1 == SRCH_RESUME)
		pac.value = SRCH_NEXT;
	else
		pac.value = param1;
	pac.data2 = frontMask;
	pac.data3 = backMask;
	ret = dic->CallDicUtl(DICUTL_SEARCH_USER_KYOKI, &pac);
	error = pac.error;
	if (ret) {
		tango.hinsi = pac.tango->hinsi;
		tango.kind = pac.tango->kind;
		tango2.hinsi = pac.tango2->hinsi;
		tango2.kind = pac.tango2->kind;
		nextTango = tango;
		nextTango2 = tango2;
		yomiCmp = aut_cmpyomi(tango.yomi, tango2.yomi);
		if (yomiCmp == -1 || (yomiCmp == 0 && (hyokiCmp = aut_cmphyokiw(tango.hyoki, tango2.hyoki)) == 1)
		    || (yomiCmp == 0 && hyokiCmp == 0 && (int)tango.hinsi > (int)tango2.hinsi)) {
			UTTANGO tmp;
			unsigned char mask[2];

			tmp = tango;
			tango = tango2;
			tango2 = tmp;
			mask[0] = frontMask[0];
			mask[1] = frontMask[1];
			frontMask[0] = backMask[0];
			frontMask[1] = backMask[1];
			backMask[0] = mask[0];
			backMask[1] = mask[1];
		}
	} else {
		nextTango.yomi[0] = 0;
		nextTango2.yomi[1] = 0; /* not the first character, but nothing reads nextTango2 */
	}
	param3 = pac.result2;
	found = pac.found;
	if (ret) {
		resume = 0;
		switch (pac.found) {
		case SRCHRES_END:
			ret = 2;
			break;
		case SRCHRES_FOUND:
			ret = 0;
			break;
		case SRCHRES_CONTINUE:
			ret = 1;
			break;
		case SRCHRES_NO_WORD:
			ret = 1;
			break;
		case SRCHRES_RESUME:
			ret = 1;
			resume = 1;
			break;
		default:
			ret = -1;
		}
	} else {
		ret = -1;
	}
	return ret;
}

int CUTGlobalApi::DICDLL_ExAppend(CAtokDic *dic)
{
	tagUTPAC pac;
	tagTANGO word;
	tagTANGO word2;
	int ret;
	tagDICSET dicSet;
	tagDICFILESET files;

	dicSet.files = &files;
	SetDicSetPreDllCall(&pac, &dicSet);
	pac.set = &dicSet;
	SetTangoSet1PreDllCall(&word, &tango);
	SetTangoSet1PreDllCall(&word2, &tango2);
	pac.tango = &word;
	pac.tango2 = &word2;
	frontMask[2] = 0;
	backMask[2] = 0;
	pac.data = frontMask;
	pac.data2 = backMask;
	pac.flag = param2;
	pac.found = 0;
	ret = dic->CallDicUtl(DICUTL_APPEND_USER_KYOKI, &pac);
	error = pac.error;
	found = pac.found;
	param1 = pac.value;
	return ret == 0 ? -1 : 0;
}

int CUTGlobalApi::DICDLL_ExDelete(CAtokDic *dic)
{
	tagUTPAC pac;
	tagTANGO word;
	tagTANGO word2;
	int ret;
	tagDICSET dicSet;
	tagDICFILESET files;

	dicSet.files = &files;
	SetDicSetPreDllCall(&pac, &dicSet);
	pac.set = &dicSet;
	SetTangoSet1PreDllCall(&word, &tango);
	SetTangoSet1PreDllCall(&word2, &tango2);
	pac.tango = &word;
	pac.tango2 = &word2;
	frontMask[2] = 0;
	backMask[2] = 0;
	pac.data = frontMask;
	pac.data2 = backMask;
	pac.found = 0;
	ret = dic->CallDicUtl(DICUTL_DELETE_USER_KYOKI, &pac);
	if (ret)
		ret = 0;
	else
		ret = -1;
	found = pac.found;
	error = pac.error;
	return ret;
}

/*
 * Does one step to put the pairs of words of the dictionary of the handle in the one of param2. Nothing asks for it,
 * nor for DICDLL_ExDelete().
 */
int CUTGlobalApi::DICDLL_ExMerge(CAtokDic *dic, CAtokDic *dic2)
{
	tagUTPAC pac;
	int ret;
	tagDICSET dicSet;
	tagSEARCH search;
	tagTANGO word;
	tagDICFILESET files;

	dicSet.files = &files;
	if (param1 == SRCH_START) {
		nextTango.yomi[0] = 0;
		nextTango.hyoki[0] = 0;
		nextTango.hinsi = HINSI_MEISHI;
		nextTango.kind = DICTANGO_SYSTEM;
	}
	SetDicSetPreDllCall(&pac, &dicSet);
	pac.set = &dicSet;
	SetTangoSet1PreDllCall(&word, &nextTango);
	pac.tango = &word;
	SetSearchPreDLLCall(&search);
	pac.data = &search;
	pac.value = param1;
	pac.value2 = param2;
	pac.flag = param3;
	pac.found = 0;
	ret = dic->CallDicUtl(DICUTL_MERGE_USER_KYOKI, &pac);
	found = pac.found;
	param4 = pac.result2;
	error = pac.error;
	if (ret) {
		nextTango.hinsi = pac.tango->hinsi;
		nextTango.kind = pac.tango->kind;
		switch (pac.found) {
		case SRCHRES_END:
			ret = 2;
			break;
		case SRCHRES_FOUND:
			ret = 0;
			break;
		case SRCHRES_CONTINUE:
			ret = 1;
			break;
		default:
			ret = -1;
		}
	} else {
		ret = -1;
	}
	return ret;
}

/* Returns how many characters it has copied, with the 0 at the end. */
int CUTGlobalApi::wstrcpy(unsigned short *dst, unsigned short *src)
{
	unsigned short *start = src;

	while (*dst++ = *src++)
		;
	return src - start;
}
