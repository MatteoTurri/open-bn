/*
 * The settings of the dictionaries: the files of each set, what it learns, how the words are written. The changes of
 * the sets are made also in the copy for the other processes (share), but its memory is of this process only.
 */

#include "constatok.h"
#include "constdic.h"
#include "dicproperty.h"
#include "atokerror.h"
#include "issonant.h"
#include "kana.h"
#include "memutil.h"
#include "system.h"

/* CDicProperty::shareHandle when there is no shared memory. */
#define SHARE_CLOSED ((void *)-1)

/* A set in the shared memory. */
struct tagDICSHARESET {
	unsigned char user[DICSET_NAME_MAX];
	unsigned char system[DICSET_NAME_MAX];
	unsigned char assist[DICSET_ASSIST_KOSU][DICSET_NAME_MAX];
	tagDICSETMODE mode;
};

struct tagDICSHARE {
	/* Whether all the processes use the same dictionaries. */
	int shareDic;
	unsigned long defaultDic;
	tagDICSHARESET sets[DICSET_KOSU];
};

/* "jisyo 1" and so on (dictionary), the number in full width. */
static const unsigned short DEFAULT_TITLES[DICSET_KOSU][DICSET_TITLE_SIZE] = {
	{ 0x8F9E, 0x66F8, UCS_ZEN('1') },
	{ 0x8F9E, 0x66F8, UCS_ZEN('2') },
	{ 0x8F9E, 0x66F8, UCS_ZEN('3') },
	{ 0x8F9E, 0x66F8, UCS_ZEN('4') },
	{ 0x8F9E, 0x66F8, UCS_ZEN('5') },
	{ 0x8F9E, 0x66F8, UCS_ZEN('6') },
	{ 0x8F9E, 0x66F8, UCS_ZEN('7') },
	{ 0x8F9E, 0x66F8, UCS_ZEN('8') },
	{ 0x8F9E, 0x66F8, UCS_ZEN('9') },
	{ 0x8F9E, 0x66F8, UCS_ZEN('0') },
};

/* The symbols that are written in half width. */
static const unsigned char DEFAULT_HAN_KIGO[] = " !\"#$%&'()*+,-./:;?@[\\]^_`{|}~";

static const unsigned char SHARE_NAME[] = "SHARE_DATA_ATOK12DE_SHARED_DIC";

CDicProperty::CDicProperty()
{
	unsigned long i;

	defaultDic = 0;
	activeDic = 0;
	hyokiMode.hnZnTangoKind = TANGOKIND_SYSTEM;
	hyokiMode.zenCodeRule = RULE_TILDE;
	hyokiMode.okuri = 0;
	hyokiMode.hnZn = 0;
	hyokiMode.hnZnKind = 0;
	dStrCopy(hyokiMode.hanKigo, DEFAULT_HAN_KIGO);
	hyokiMode.zenKigo[0] = 0;
	shareDic = 0;
	shareHandle = SHARE_CLOSED;
	share = 0;
	userName = 0;
	hostName = 0;
	for (i = 0; i < DICSET_KOSU; i++) {
		dZeroMemory(&files[i], sizeof(files[i]));
		SetDefaultProperty(i);
	}
}

CDicProperty::~CDicProperty()
{
	unsigned long i;
	unsigned long j;

	for (i = 0; i < DICSET_KOSU; i++) {
		if (files[i].user)
			delete[] files[i].user;
		if (files[i].system)
			delete[] files[i].system;
		for (j = 0; j < DICSET_ASSIST_KOSU; j++) {
			if (files[i].assist[j])
				delete[] files[i].assist[j];
		}
	}
	if (userName)
		delete[] userName;
	if (hostName)
		delete[] hostName;
	if (share)
		UnmapSharedMem(shareHandle, share);
}

int CDicProperty::Init(const unsigned short *user, const unsigned short *host)
{
	unsigned char name[DICSET_NAME_MAX * 3];
	unsigned long i;

	defaultDic = 0;
	activeDic = 0;
	shareDic = 0;
	hyokiMode.hnZnTangoKind = TANGOKIND_SYSTEM;
	hyokiMode.zenCodeRule = RULE_TILDE;
	hyokiMode.okuri = 0;
	hyokiMode.hnZn = 0;
	hyokiMode.hnZnKind = 0;
	dStrCopy(hyokiMode.hanKigo, DEFAULT_HAN_KIGO);
	hyokiMode.zenKigo[0] = 0;
	SetUserName(user, host);
	MakeShareName(name, 0);
	if (!MapSharedMem(shareHandle, (void **)&share, (const char *)name, sizeof(tagDICSHARE))) {
		shareHandle = SHARE_CLOSED;
		share = 0;
	} else {
		dZeroMemory(share, sizeof(tagDICSHARE));
		share->shareDic = 0; /* redundant as written */
		share->defaultDic = 0; /* redundant as written */
	}
	for (i = 0; i < DICSET_KOSU; i++) {
		dZeroMemory(&files[i], sizeof(files[i]));
		SetDefaultProperty(i);
	}
	return 1;
}

/* set: its buffers get the names of the files of set->no, empty if there is no file. */
int CDicProperty::GetDicName(tagDICFILESET *set)
{
	unsigned long no = set->no;
	unsigned long i;

	if (no >= DICSET_KOSU)
		return 0;
	if (files[no].user)
		dStrCopy(set->user, files[no].user);
	else
		set->user[0] = 0;
	if (files[no].system)
		dStrCopy(set->system, files[no].system);
	else
		set->system[0] = 0;
	for (i = 0; i < DICSET_ASSIST_KOSU; i++) {
		if (files[no].assist[i])
			dStrCopy(set->assist[i], files[no].assist[i]);
		else
			set->assist[i][0] = 0;
	}
	return 1;
}

int CDicProperty::SetDicName(const tagDICFILESET *set)
{
	unsigned long no = set->no;
	unsigned long j;

	if (no >= DICSET_KOSU)
		return 0;
	if (set->user && set->user[0]) {
		if (files[no].user == 0) {
			if ((files[no].user = new unsigned char[DICSET_NAME_MAX + 1]) == 0) {
				error = ATOKERR_NO_MEMORY;
				return 0;
			}
		}
		dStrCopy(files[no].user, set->user);
		if (share)
			dStrCopy(share->sets[no].user, set->user);
	} else {
		if (files[no].user)
			files[no].user[0] = 0;
		if (share)
			share->sets[no].user[0] = 0;
	}
	if (set->system && set->system[0]) {
		if (files[no].system == 0) {
			if ((files[no].system = new unsigned char[DICSET_NAME_MAX + 1]) == 0) {
				error = ATOKERR_NO_MEMORY;
				return 0;
			}
		}
		dStrCopy(files[no].system, set->system);
		if (share)
			dStrCopy(share->sets[no].system, set->system);
	} else {
		if (files[no].system)
			files[no].system[0] = 0;
		if (share)
			share->sets[no].system[0] = 0;
	}
	for (j = 0; j < DICSET_ASSIST_KOSU; j++) {
		if (set->assist[j] && set->assist[j][0]) {
			if (files[no].assist[j] == 0) {
				if ((files[no].assist[j] = new unsigned char[DICSET_NAME_MAX + 1]) == 0) {
					error = ATOKERR_NO_MEMORY;
					return 0;
				}
			}
			dStrCopy(files[no].assist[j], set->assist[j]);
			if (share)
				dStrCopy(share->sets[no].assist[j], set->assist[j]);
		} else {
			if (files[no].assist[j])
				files[no].assist[j][0] = 0;
			if (share)
				share->sets[no].assist[j][0] = 0;
		}
	}
	return 1;
}

void CDicProperty::SetDicSetTitle(unsigned long no, const unsigned short *title)
{
	if (no >= DICSET_KOSU)
		return;
	dWStrCopy(modes[no].title, title);
	if (share)
		dWStrCopy(share->sets[no].mode.title, title);
}

/* The set becomes also the one in use. */
int CDicProperty::SetDefaultDic(unsigned long no, unsigned long *old)
{
	if (no >= DICSET_KOSU)
		return 0;
	if (old)
		*old = defaultDic;
	defaultDic = activeDic = no;
	if (share)
		share->defaultDic = no;
	return 1;
}

int CDicProperty::SetActiveDic(unsigned long no, unsigned long *old)
{
	if (no >= DICSET_KOSU)
		return 0;
	if (old)
		*old = activeDic;
	activeDic = no;
	return 1;
}

/* Without the shared memory it changes nothing. */
int CDicProperty::SetShareDic(int on, int *old)
{
	if (old)
		*old = shareDic;
	if (share)
		share->shareDic = shareDic = on;
	return 1;
}

void CDicProperty::SetGakuMode(unsigned long no, unsigned long mode, unsigned long *old)
{
	if (no >= DICSET_KOSU)
		return;
	if (mode != 1 && mode != 0)
		return;
	if (old)
		*old = modes[no].gaku;
	modes[no].gaku = mode;
	if (share)
		share->sets[no].mode.gaku = mode;
}

unsigned long CDicProperty::GetAutoAppendMode(unsigned long no, unsigned long kind)
{
	unsigned long mode;

	if (no >= DICSET_KOSU)
		return 0;
	if (kind >= APPENDWORD_KOSU)
		return 0;
	switch (kind) {
	case APPENDWORD_KUGIRI:
		mode = modes[no].kugiri;
		break;
	case APPENDWORD_FUKUGO:
		mode = modes[no].fukugo;
		break;
	case APPENDWORD_MITOROKU:
		mode = modes[no].mitoroku;
		break;
	case APPENDWORD_ATO_EIJI:
		mode = modes[no].atoEiji;
		break;
	case APPENDWORD_ATO_KATA:
		mode = modes[no].atoKata;
		break;
	case APPENDWORD_ATO_HIRA:
		mode = modes[no].atoHira;
		break;
	case APPENDWORD_FUKUGO_EI:
		mode = modes[no].fukugoEi;
		break;
	default:
		return -1; /* redundant as written */
	}
	return mode;
}

void CDicProperty::SetAutoAppendMode(unsigned long no, unsigned long kind, unsigned long mode, unsigned long *old)
{
	unsigned long oldMode;

	if (no >= DICSET_KOSU)
		return;
	if (kind >= APPENDWORD_KOSU)
		return;
	if (mode >= AUTOAPPEND_KOSU)
		return;
	switch (kind) {
	case APPENDWORD_KUGIRI:
		oldMode = modes[no].kugiri;
		modes[no].kugiri = mode;
		if (share)
			share->sets[no].mode.kugiri = mode;
		break;
	case APPENDWORD_FUKUGO:
		oldMode = modes[no].fukugo;
		modes[no].fukugo = mode;
		if (share)
			share->sets[no].mode.fukugo = mode;
		break;
	case APPENDWORD_MITOROKU:
		oldMode = modes[no].mitoroku;
		modes[no].mitoroku = mode;
		if (share)
			share->sets[no].mode.mitoroku = mode;
		break;
	case APPENDWORD_ATO_EIJI:
		oldMode = modes[no].atoEiji;
		modes[no].atoEiji = mode;
		if (share)
			share->sets[no].mode.atoEiji = mode;
		break;
	case APPENDWORD_ATO_KATA:
		oldMode = modes[no].atoKata;
		modes[no].atoKata = mode;
		if (share)
			share->sets[no].mode.atoKata = mode;
		break;
	case APPENDWORD_ATO_HIRA:
		oldMode = modes[no].atoHira;
		modes[no].atoHira = mode;
		if (share)
			share->sets[no].mode.atoHira = mode;
		break;
	case APPENDWORD_FUKUGO_EI:
		oldMode = modes[no].fukugoEi;
		modes[no].fukugoEi = mode;
		if (share)
			share->sets[no].mode.fukugoEi = mode;
		break;
	default:
		return; /* redundant as written */
	}
	if (old)
		*old = oldMode;
}

void CDicProperty::SetAiGakuMode(unsigned long no, unsigned long mode, unsigned long *old)
{
	if (no >= DICSET_KOSU)
		return;
	if (mode != AIGAKU_NONE && mode != AIGAKU_SURE && mode != AIGAKU_ALL)
		return;
	if (old)
		*old = modes[no].aiGaku;
	modes[no].aiGaku = mode;
	if (share)
		share->sets[no].mode.aiGaku = mode;
}

void CDicProperty::SetAppendCaps(unsigned long no, unsigned long caps, unsigned long *old)
{
	if (no >= DICSET_KOSU)
		return;
	if (old)
		*old = modes[no].appendCaps;
	modes[no].appendCaps = caps;
	if (share)
		share->sets[no].mode.appendCaps = caps;
}

/* A set learns everything, but the words divided in another way and those joined with letters only the second time. */
void CDicProperty::SetDefaultProperty(unsigned long no)
{
	modes[no].gaku = 1;
	modes[no].kugiri = modes[no].fukugoEi = AUTOAPPEND_TMP_USER;
	modes[no].mitoroku = modes[no].fukugo = modes[no].atoEiji = modes[no].atoKata = modes[no].atoHira =
	    AUTOAPPEND_USER;
	modes[no].aiGaku = AIGAKU_ALL;
	modes[no].appendCaps = 1;
	dWStrCopy(modes[no].title, DEFAULT_TITLES[no]);
	if (share) {
		share->sets[no].mode.gaku = 1;
		share->sets[no].mode.kugiri = share->sets[no].mode.fukugoEi = AUTOAPPEND_TMP_USER;
		share->sets[no].mode.mitoroku = share->sets[no].mode.fukugo = share->sets[no].mode.atoEiji =
		    share->sets[no].mode.atoKata = share->sets[no].mode.atoHira = AUTOAPPEND_USER;
		share->sets[no].mode.aiGaku = AIGAKU_ALL;
		share->sets[no].mode.appendCaps = 1;
		dWStrCopy(share->sets[no].mode.title, DEFAULT_TITLES[no]);
	}
}

void CDicProperty::DisableSharedMemory()
{
	if (share) {
		UnmapSharedMem(shareHandle, share);
		shareHandle = SHARE_CLOSED;
		share = 0;
	}
}

/* It always returns 0: no other process can change the names of the files in the memory. */
int CDicProperty::CheckSharedDic()
{
	if (share == 0)
		return 0;
	if (share->shareDic == 0)
		return 0;
	LoadDicShareInfo();
	if (IsDicFileChanged()) {
		LoadDicFileShareInfo();
		return 1;
	}
	return 0;
}

void CDicProperty::LoadDicShareInfo()
{
	unsigned long i;

	if (share == 0)
		return;
	shareDic = share->shareDic;
	defaultDic = share->defaultDic;
	for (i = 0; i < DICSET_KOSU; i++) {
		modes[i].gaku = share->sets[i].mode.gaku;
		modes[i].kugiri = share->sets[i].mode.kugiri;
		modes[i].fukugo = share->sets[i].mode.fukugo;
		modes[i].mitoroku = share->sets[i].mode.mitoroku;
		modes[i].atoEiji = share->sets[i].mode.atoEiji;
		modes[i].atoKata = share->sets[i].mode.atoKata;
		modes[i].atoHira = share->sets[i].mode.atoHira;
		modes[i].fukugoEi = share->sets[i].mode.fukugoEi;
		modes[i].aiGaku = share->sets[i].mode.aiGaku;
		modes[i].appendCaps = share->sets[i].mode.appendCaps;
		modes[i].gaku = share->sets[i].mode.gaku; /* redundant as written */
		dWStrCopy(modes[i].title, share->sets[i].mode.title);
	}
}

/* Takes the names of the files from the shared memory. */
int CDicProperty::LoadDicFileShareInfo()
{
	unsigned long i;
	unsigned long j;

	if (share == 0)
		return 1;
	for (i = 0; i < DICSET_KOSU; i++) {
		if (share->sets[i].user[0] == 0) {
			if (files[i].user) {
				delete[] files[i].user;
				files[i].user = 0;
			}
		} else {
			if (files[i].user == 0) {
				if ((files[i].user = new unsigned char[DICSET_NAME_MAX + 1]) == 0) {
					error = ATOKERR_NO_MEMORY;
					return 0;
				}
			}
			dStrCopy(files[i].user, share->sets[i].user);
		}
		if (share->sets[i].system[0] == 0) {
			if (files[i].system) {
				delete[] files[i].system;
				files[i].system = 0;
			}
		} else {
			if (files[i].system == 0) {
				if ((files[i].system = new unsigned char[DICSET_NAME_MAX + 1]) == 0) {
					error = ATOKERR_NO_MEMORY;
					return 0;
				}
			}
			dStrCopy(files[i].system, share->sets[i].system);
		}
		for (j = 0; j < DICSET_ASSIST_KOSU; j++) {
			if (share->sets[i].assist[j][0] == 0) {
				if (files[i].assist[j]) {
					delete[] files[i].assist[j];
					files[i].assist[j] = 0;
				}
			} else {
				if (files[i].assist[j] == 0) {
					if ((files[i].assist[j] = new unsigned char[DICSET_NAME_MAX + 1]) == 0) {
						error = ATOKERR_NO_MEMORY;
						return 0;
					}
				}
				dStrCopy(files[i].assist[j], share->sets[i].assist[j]);
			}
		}
	}
	return 1;
}

/* Whether a file of a set has another name in the shared memory. */
int CDicProperty::IsDicFileChanged()
{
	unsigned long i;
	unsigned long j;

	if (share == 0)
		return 0;
	for (i = 0; i < DICSET_KOSU; i++) {
		if (files[i].user == 0) {
			if (share->sets[i].user[0])
				return 1;
		} else if (dStrCompare(files[i].user, share->sets[i].user)) {
			return 1;
		}
		if (files[i].system == 0) {
			if (share->sets[i].system[0])
				return 1;
		} else if (dStrCompare(files[i].system, share->sets[i].system)) {
			return 1;
		}
		for (j = 0; j < DICSET_ASSIST_KOSU; j++) {
			if (files[i].assist[j] == 0) {
				if (share->sets[i].assist[j][0])
					return 1;
			} else if (dStrCompare(files[i].assist[j], share->sets[i].assist[j])) {
				return 1;
			}
		}
	}
	return 0;
}

int CDicProperty::GetUserName(unsigned short *user, unsigned short *host)
{
	if (userName && userName[0])
		dWStrCopy(user, userName);
	else
		user[0] = 0;
	if (hostName && hostName[0])
		dWStrCopy(host, hostName);
	else
		host[0] = 0;
	return 1;
}

/* Without a name, 0 or empty, there is none. Returns 0 if one is longer than DICSET_NAME_MAX. */
int CDicProperty::SetUserName(const unsigned short *user, const unsigned short *host)
{
	unsigned long len;

	if (userName) {
		delete[] userName;
		userName = 0;
	}
	if (hostName) {
		delete[] hostName;
		hostName = 0;
	}
	if (user && user[0]) {
		len = dWStrLength(user);
		if (len > DICSET_NAME_MAX) {
			error = 0;
			return 0;
		}
		if ((userName = new unsigned short[len + 1]) == 0) {
			error = ATOKERR_NO_MEMORY;
			return 0;
		}
		dWStrCopy(userName, user);
	}
	if (host && host[0]) {
		len = dWStrLength(host);
		if (len > DICSET_NAME_MAX) {
			error = 0;
			return 0;
		}
		if ((hostName = new unsigned short[len + 1]) == 0) {
			error = ATOKERR_NO_MEMORY;
			return 0;
		}
		dWStrCopy(hostName, host);
	}
	return 1;
}

/* The name of the memory is followed by those of the user and of the host, so that each user has another one. */
void CDicProperty::MakeShareName(unsigned char *name, const unsigned char *base)
{
	unsigned char buf[DICSET_NAME_MAX];

	if (base)
		dStrCopy(name, base);
	else
		dStrCopy(name, SHARE_NAME);
	if (userName && userName[0]) {
		dWideCharStrToMultiByteStr(buf, sizeof(buf), userName);
		dStrCat(name, buf);
	}
	if (hostName && hostName[0]) {
		dWideCharStrToMultiByteStr(buf, sizeof(buf), hostName);
		dStrCat(name, buf);
	}
}
