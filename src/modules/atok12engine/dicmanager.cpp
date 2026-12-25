/*
 * The calls that the engine and the utilities make to the dictionaries. The first half is for the conversion and works
 * on the set in use, or on the settings; the second half is for the utilities, that open a file or a set and get a
 * handle.
 */

#include "constatok.h"
#include "constdic.h"
#include "dicset.h"
#include "dicmanager.h"
#include "convertasciistrtoucs2zen.h"
#include "dicfileuser.h"
#include "atokdic.h"
#include "atokerror.h"
#include "catinfo.h"
#include "dicget.h"
#include "dichinsi.h"
#include "dicold.h"
#include "dicresource.h"
#include "memutil.h"
#include "srchpac.h"
#include "system.h"
#include "tango.h"

#define SHARE_NAME_SIZE 32

/* A string before every reading, the first reading that there can be and a character after the last one. */
#define YOMI_BEFORE_ALL "!"
#define YOMI_FIRST "#"
#define YOMI_LAST 0xE5

/* The longest title of a file, with the 0. */
#define DICTITLE_MAX 65

/* The memory where the processes share the words that the engine registers for a set (CTmpAuto). */
static const char SHARE_NAMES[DICSET_KOSU][SHARE_NAME_SIZE] = {
	"SHARE_DATA_ATOK12DE_SHARE_REG0",
	"SHARE_DATA_ATOK12DE_SHARE_REG1",
	"SHARE_DATA_ATOK12DE_SHARE_REG2",
	"SHARE_DATA_ATOK12DE_SHARE_REG3",
	"SHARE_DATA_ATOK12DE_SHARE_REG4",
	"SHARE_DATA_ATOK12DE_SHARE_REG5",
	"SHARE_DATA_ATOK12DE_SHARE_REG6",
	"SHARE_DATA_ATOK12DE_SHARE_REG7",
	"SHARE_DATA_ATOK12DE_SHARE_REG8",
	"SHARE_DATA_ATOK12DE_SHARE_REG9",
};

CDicManager::CDicManager()
{
	unsigned long i;

	readFile = writeFile = 0;
	readSet = writeSet = 0;
	old = 0;
	writeSetHandle = -1;
	readSetHandle = -1;
	for (i = 0; i < DICSET_KOSU; i++)
		sets[i] = 0;
}

CDicManager::~CDicManager()
{
	unsigned long i;

	if (readFile)
		delete readFile;
	if (writeFile)
		delete writeFile;
	if (readSet)
		delete readSet;
	if (writeSet)
		delete writeSet;
	if (old)
		delete old;
	for (i = 0; i < DICSET_KOSU; i++) {
		if (sets[i])
			delete sets[i];
	}
}

int CDicManager::Init(const unsigned short *userName, const unsigned short *hostName)
{
	property.Init(userName, hostName);
	return 1;
}

int CDicManager::GetDicName(tagDICFILESET *set)
{
	property.GetDicName(set);
	return 1;
}

/* Makes the set again with other files; none of them is opened yet. */
int CDicManager::SetDicName(const tagDICFILESET *set)
{
	unsigned long no = set->no;
	CDicSet *dicSet;
	unsigned char name[DICSET_NAME_MAX * 3]; /* a name of SHARE_NAMES, the user and the host */

	if (no >= DICSET_KOSU)
		return 0;
	if (sets[no]) {
		sets[no]->RcvTmpAuto();
		delete sets[no];
		sets[no] = 0;
	}
	if (!property.SetDicName(set)) {
		error = property.GetLastError();
		return 0;
	}
	dicSet = new CDicSet;
	if (dicSet) {
		dicSet->uid = uid;
		dicSet->gid = gid;
		if (dicSet->SetUserDic(set->user)) {
			if (dicSet->SetSystemDic(set->system)
			    && dicSet->SetAssistDic((const unsigned char **)set->assist)) {
				property.MakeShareName(name, (const unsigned char *)SHARE_NAMES[no]);
				dicSet->InitTmpAuto(property.shareDic, no, name);
				sets[no] = dicSet;
				return 1;
			}
		} else {
			error = dicSet->GetLastError();
			delete dicSet;
			return 0;
		}
		/* Without a good name for the system dictionary there is no set, but this is not an error. */
		delete dicSet;
		return 1;
	}
	error = ATOKERR_NO_MEMORY;
	return 0;
}

int CDicManager::GetDicTitle(tagDICTITLESET *set)
{
	unsigned long no = set->no;

	if (no >= DICSET_KOSU)
		return 0;
	if (sets[no] == 0) {
		error = ATOKERR_NO_DICSET;
		return 0;
	}
	return sets[no]->GetDicTitle(set);
}

int CDicManager::GetDicTitle(const unsigned char *name, unsigned short *title)
{
	CDicFile file;
	unsigned char str[DICTITLE_MAX];

	if (!file.SetFileName(name)) {
		error = file.GetLastError();
		return 0;
	}
	if (!file.GetDicTitle(str)) {
		error = file.GetLastError();
		return 0;
	}
	dMultiByteStrToWideCharStr(title, DICTITLE_MAX, str);
	return 1;
}

void CDicManager::DisableSharedMemory()
{
	unsigned long i;

	property.DisableSharedMemory();
	for (i = 0; i < DICSET_KOSU; i++) {
		if (sets[i])
			sets[i]->DisableSharedMemory();
	}
}

int CDicManager::SetShareDic(int share, int *old)
{
	unsigned char name[DICSET_NAME_MAX * 3];
	unsigned long i;

	if (!property.SetShareDic(share, old)) {
		error = property.GetLastError();
		return 0;
	}
	for (i = 0; i < DICSET_KOSU; i++) {
		if (sets[i]) {
			property.MakeShareName(name, (const unsigned char *)SHARE_NAMES[i]);
			sets[i]->InitTmpAuto(property.shareDic, i, name);
		}
	}
	return 1;
}

/* Makes all the sets again if another process has changed their files. */
int CDicManager::CheckSharedDic()
{
	unsigned char name[DICSET_NAME_MAX * 3];
	unsigned long i;
	CDicSet *dicSet;

	if (property.CheckSharedDic()) {
		for (i = 0; i < DICSET_KOSU; i++) {
			if (sets[i]) {
				delete sets[i];
				sets[i] = 0;
			}
			dicSet = new CDicSet;
			if (dicSet) {
				dicSet->uid = uid;
				dicSet->gid = gid;
				if (dicSet->SetUserDic(property.files[i].user)
				    && dicSet->SetSystemDic(property.files[i].system)
				    && dicSet->SetAssistDic((const unsigned char **)property.files[i].assist)) {
					property.MakeShareName(name, (const unsigned char *)SHARE_NAMES[i]);
					dicSet->InitTmpAuto(property.shareDic, i, name);
					sets[i] = dicSet;
					continue;
				}
				delete dicSet;
			} else {
				error = ATOKERR_NO_MEMORY;
				return 0;
			}
		}
	}
	return 1;
}

/* Whether the set learns: it never does without a dictionary of the user. */
unsigned long CDicManager::GetGakuMode(unsigned long no)
{
	if (no >= DICSET_KOSU)
		return 0;
	if (sets[no] && sets[no]->IsDicNull()) {
		property.SetGakuMode(no, 0, 0);
		return 0;
	}
	return property.GetGakuMode(no);
}

void CDicManager::SetGakuMode(unsigned long no, unsigned long mode, unsigned long *old)
{
	if (no >= DICSET_KOSU)
		return;
	if (sets[no] && sets[no]->IsDicNull())
		mode = 0;
	property.SetGakuMode(no, mode, old);
}

int CDicManager::GetRegisterWordStyle(tagHINSTR *style)
{
	CDicResource resource;

	if (!resource.GetRegWordStyle(style)) {
		error = resource.GetLastError();
		return 0;
	}
	return 1;
}

/* Returns 1 also if there is no file or if it is not a dictionary: check says so. */
int CDicManager::CheckAtokDic(const unsigned char *name, tagDICCHECK *check, int *update)
{
	void *find;
	tagFILEINFO info;

	dZeroMemory(check, sizeof(*check));
	check->exists = dFindFirstFile(name, &info, &find, uid, gid);
	dFindClose(find);
	if (!check->exists)
		return 1;
	check->attr = info.attr;

	CDicFile file;

	if (!file.SetFileName(name)) {
		error = file.GetLastError();
		return 0;
	}
	if (!file.SetOpenMode(FILE_READ)) {
		error = file.GetLastError();
		return 0;
	}
	if (!file.CheckAtokDic(&check->version, &check->user))
		check->valid = 0;
	else
		check->valid = 1;
	/* Only such a file says whether a record was written to it; for the others the answer is always yes. */
	if (check->version == DICVER_ATOK12 && check->user == 0) {
		if (update)
			*update = file.GetUpdateFlag();
	} else {
		if (update)
			*update = 1;
	}
	return 1;
}

int CDicManager::Open(unsigned long mode)
{
	unsigned long no = property.activeDic;

	if (sets[no]) {
		if (!sets[no]->SetDicOpenMode(mode)) {
			error = sets[no]->GetLastError();
			return 0;
		}
		if (!sets[no]->Open()) {
			error = sets[no]->GetLastError();
			return 0;
		}
		return 1;
	}
	error = ATOKERR_NO_DICSET;
	return 0;
}

int CDicManager::Close()
{
	unsigned long no = property.activeDic;

	if (sets[no]) {
		if (!sets[no]->Close()) {
			/* Not the error that GetLastError() returns. */
			property.error = sets[no]->GetLastError();
			return 0;
		}
		return 1;
	}
	error = ATOKERR_NO_DICSET;
	return 0;
}

int CDicManager::CloseLite()
{
	unsigned long no = property.activeDic;

	if (sets[no]) {
		if (!sets[no]->CloseLite()) {
			error = sets[no]->GetLastError();
			return 0;
		}
		return 1;
	}
	error = ATOKERR_NO_DICSET;
	return 0;
}

unsigned long CDicManager::GetDefaultDic()
{
	return property.GetDefaultDic();
}

/* Registers a word in the set in use, that is opened for writing and closed again. */
int CDicManager::AppendWord(const tagTANGO *tango)
{
	unsigned long no = property.activeDic;
	int ret;

	if (sets[no] == 0) {
		error = ATOKERR_NO_DICSET;
		return 0;
	}
	if (!sets[no]->SetDicOpenMode(FILE_READ | FILE_WRITE)) {
		error = sets[no]->GetLastError();
		return 0;
	}
	if (!sets[no]->Open()) {
		error = sets[no]->GetLastError();
		return 0;
	}
	ret = sets[no]->AppendWord(tango, property.hyokiMode, 0, 0, 0);
	error = sets[no]->GetLastError();
	/* A word that was there already is learnt too. */
	if (ret || error == ATOKERR_WORD_EXISTS)
		sets[no]->LrnKakari(tango);
	if (!sets[no]->Close()) {
		error = sets[no]->GetLastError();
		return 0;
	}
	return ret;
}

unsigned long CDicManager::GetAppWordError()
{
	unsigned long ret = APPWORDERR_FILE;

	switch (error) {
	case 0:
	case ATOKERR_NO_FILE:
	case ATOKERR_WRITE_PROTECT:
	case ATOKERR_FILE_NOT_FOUND:
	case ATOKERR_FILE_EXISTS:
		break;
	case ATOKERR_NOT_DIC:
	case ATOKERR_BAD_VERSION:
		ret = APPWORDERR_FILE;
		break;
	case ATOKERR_CANNOT_OPEN:
		break;
	case ATOKERR_WORD_EXISTS:
		ret = APPWORDERR_WORD_EXISTS;
		break;
	case ATOKERR_WORD_NOT_FOUND:
		break;
	case ATOKERR_DISK_FULL:
		ret = APPWORDERR_DISK_FULL;
		break;
	case ATOKERR_BLOCK_FULL:
	case BC_ERR_FULL:
		ret = APPWORDERR_BLOCK_FULL;
		break;
	case ATOKERR_RECORD_FULL:
		ret = APPWORDERR_RECORD_FULL;
		break;
	case ATOKERR_WRONG_KIND:
	case ATOKERR_NO_DIC_NAME:
		ret = APPWORDERR_NO_USER_DIC;
		break;
	case ATOKERR_NO_LIBRARY:
		break;
	case ATOKERR_KEY_TOO_LONG:
		ret = APPWORDERR_KEY_TOO_LONG;
		break;
	case ATOKERR_KEY_BAD_CHAR:
		ret = APPWORDERR_KEY_BAD_CHAR;
		break;
	case ATOKERR_KEY_BAD_START:
		ret = APPWORDERR_KEY_BAD_START;
		break;
	case ATOKERR_WORD_TOO_LONG:
	case ATOKERR_WORD_BAD_CHAR:
		ret = APPWORDERR_WORD;
		break;
	case ATOKERR_NO_MEMORY:
	case ATOKERR_DRIVE_NOT_READY:
		break;
	default:
		break;
	}
	return ret;
}

int CDicManager::DeleteWord(const tagTANGO *tango)
{
	unsigned long no = property.activeDic;
	int ret;

	if (sets[no] == 0) {
		error = ATOKERR_NO_DICSET;
		return 0;
	}
	if (!sets[no]->SetDicOpenMode(FILE_READ | FILE_WRITE)) {
		error = sets[no]->GetLastError();
		return 0;
	}
	if (!sets[no]->Open()) {
		error = sets[no]->GetLastError();
		return 0;
	}
	ret = sets[no]->DeleteWord(tango, property.hyokiMode);
	if (!sets[no]->Close()) {
		error = sets[no]->GetLastError();
		return 0;
	}
	return ret;
}

/* Returns 0 only on an error, as GetFirst() and GetNext(): get->found says whether something was found. */
int CDicManager::GetHinsi(tagDICGET *get)
{
	unsigned long no = property.activeDic;

	if (sets[no] == 0) {
		error = ATOKERR_NO_DICSET;
		return 0;
	}
	if (!sets[no]->GetHinsi(get)) {
		error = sets[no]->GetLastError();
		return 0;
	}
	return 1;
}

int CDicManager::GetFirst(tagDICGET *get, tagIMIGET *imi)
{
	unsigned long no = property.activeDic;

	if (sets[no] == 0) {
		error = ATOKERR_NO_DICSET;
		return 0;
	}
	if (!sets[no]->GetFirst(get, imi, property.hyokiMode)) {
		error = sets[no]->GetLastError();
		return 0;
	}
	return 1;
}

int CDicManager::GetNext(tagDICGET *get, tagIMIGET *imi)
{
	unsigned long no = property.activeDic;

	if (sets[no] == 0) {
		error = ATOKERR_NO_DICSET;
		return 0;
	}
	if (!sets[no]->GetNext(get, imi, property.hyokiMode)) {
		error = sets[no]->GetLastError();
		return 0;
	}
	return 1;
}

int CDicManager::GetCatFirst(tagDICGET *get, tagIMIGET *imi, tagCATGET *cat)
{
	unsigned long no = property.activeDic;

	if (sets[no] == 0) {
		error = ATOKERR_NO_DICSET;
		return 0;
	}
	if (!sets[no]->GetCatFirst(get, imi, cat, property.hyokiMode)) {
		error = sets[no]->GetLastError();
		return 0;
	}
	return 1;
}

int CDicManager::GetCatNext(tagDICGET *get, tagIMIGET *imi, tagCATGET *cat)
{
	unsigned long no = property.activeDic;

	if (sets[no] == 0) {
		error = ATOKERR_NO_DICSET;
		return 0;
	}
	if (!sets[no]->GetCatNext(get, imi, cat, property.hyokiMode)) {
		error = sets[no]->GetLastError();
		return 0;
	}
	return 1;
}

int CDicManager::GetCatHyokiNo(tagDICGET *get, tagIMIGET *imi, tagCATGET *cat)
{
	unsigned long no = property.activeDic;

	if (sets[no] == 0) {
		error = ATOKERR_NO_DICSET;
		return 0;
	}
	if (!sets[no]->GetCatHyokiNo(get, imi, cat, property.hyokiMode)) {
		error = sets[no]->GetLastError();
		return 0;
	}
	return 1;
}

int CDicManager::GetCatProNoun(tagPRONOUN *pronoun)
{
	unsigned long no = property.activeDic;

	if (sets[no] == 0) {
		error = ATOKERR_NO_DICSET;
		return 0;
	}
	if (!sets[no]->GetCatProNoun(pronoun)) {
		error = sets[no]->GetLastError();
		return 0;
	}
	return 1;
}

int CDicManager::GetCatCancel(const unsigned short *key, const unsigned short *hyoki, unsigned char kind)
{
	unsigned long no = property.activeDic;

	if (sets[no] == 0) {
		error = ATOKERR_NO_DICSET;
		return 0;
	}
	return sets[no]->GetCatCancel(key, hyoki, kind);
}

int CDicManager::GetRecCancel(tagRECOUT *rec)
{
	unsigned long no = property.activeDic;

	if (sets[no] == 0) {
		error = ATOKERR_NO_DICSET;
		return 0;
	}
	if (!sets[no]->GetRecCancel(rec)) {
		error = sets[no]->GetLastError();
		return 0;
	}
	return 1;
}

int CDicManager::ReviveRecCancel(tagRECOUT *rec)
{
	unsigned long no = property.activeDic;

	if (sets[no] == 0) {
		error = ATOKERR_NO_DICSET;
		return 0;
	}
	if (!sets[no]->ReviveRecCancel(rec)) {
		error = sets[no]->GetLastError();
		return 0;
	}
	return 1;
}

int CDicManager::SetRecCancel(const tagRECOUT *rec)
{
	unsigned long no = property.activeDic;

	if (sets[no] == 0) {
		error = ATOKERR_NO_DICSET;
		return 0;
	}
	sets[no]->SetRecCancel(rec, GetGakuMode(no));
	return 1;
}

int CDicManager::InitExc(tagEXCGET *get)
{
	unsigned long no = property.activeDic;

	if (sets[no] == 0) {
		error = ATOKERR_NO_DICSET;
		return 0;
	}
	if (!sets[no]->InitExc(get)) {
		error = sets[no]->GetLastError();
		return 0;
	}
	return 1;
}

int CDicManager::SearchExc(tagEXCGET *get)
{
	unsigned long no = property.activeDic;

	if (sets[no] == 0)
		return 0;
	return sets[no]->SearchExc(get);
}

int CDicManager::GetExc(tagEXCGET *get)
{
	unsigned long no = property.activeDic;

	if (sets[no] == 0)
		return 0;
	return sets[no]->GetExc(get);
}

int CDicManager::GetExcCancel(tagEXCGET *get)
{
	unsigned long no = property.activeDic;

	if (sets[no] == 0) {
		error = ATOKERR_NO_DICSET;
		return 0;
	}
	if (!sets[no]->GetExcCancel(get)) {
		error = sets[no]->GetLastError();
		return 0;
	}
	return 1;
}

/* Returns 1 and does nothing if the set in use does not learn. */
int CDicManager::SetExcCancel(tagEXCGET *get)
{
	unsigned long no = property.activeDic;

	if (!GetGakuMode(no))
		return 1;
	if (sets[no] == 0) {
		error = ATOKERR_NO_DICSET;
		return 0;
	}
	if (!sets[no]->SetExcCancel(get)) {
		error = sets[no]->GetLastError();
		return 0;
	}
	return 1;
}

int CDicManager::GetKakari(tagDICGET *get, unsigned short koho)
{
	unsigned long no = property.activeDic;

	if (sets[no] == 0) {
		error = ATOKERR_NO_DICSET;
		return 0;
	}
	if (!sets[no]->GetKakari(get, koho)) {
		error = sets[no]->GetLastError();
		return 0;
	}
	return 1;
}

int CDicManager::GetAutoHinsi(tagDICGET *get)
{
	unsigned long no = property.activeDic;

	if (sets[no] == 0) {
		error = ATOKERR_NO_DICSET;
		return 0;
	}
	if (!sets[no]->GetAutoHinsi(get)) {
		error = sets[no]->GetLastError();
		return 0;
	}
	return 1;
}

int CDicManager::GetAutoFirst(tagDICGET *get, tagIMIGET *imi)
{
	unsigned long no = property.activeDic;

	if (sets[no] == 0) {
		error = ATOKERR_NO_DICSET;
		return 0;
	}
	if (!sets[no]->GetAutoFirst(get, imi, property.hyokiMode)) {
		error = sets[no]->GetLastError();
		return 0;
	}
	return 1;
}

int CDicManager::GetAutoNext(tagDICGET *get, tagIMIGET *imi)
{
	unsigned long no = property.activeDic;

	if (sets[no] == 0) {
		error = ATOKERR_NO_DICSET;
		return 0;
	}
	if (!sets[no]->GetAutoNext(get, imi, property.hyokiMode)) {
		error = sets[no]->GetLastError();
		return 0;
	}
	return 1;
}

/* Never finds a word. */
int CDicManager::GetAutoCatFirst(tagDICGET *get, tagIMIGET *imi, tagCATGET *cat)
{
	get->found = 0;
	return 1;
}

/* Never finds a word. */
int CDicManager::GetAutoCatNext(tagDICGET *get, tagIMIGET *imi, tagCATGET *cat)
{
	get->found = 0;
	return 1;
}

/* Returns 1 if the files are still the same, 0 if one has changed or there is no set. no: -1 for the set in use. */
int CDicManager::IsDicChanged(unsigned long no)
{
	if (no == -1)
		no = property.activeDic;
	if (sets[no])
		return sets[no]->IsDicChanged();
	return 0;
}

int CDicManager::CheckDic()
{
	unsigned long no = property.activeDic;

	if (sets[no] == 0) {
		error = ATOKERR_NO_DICSET;
		return 0;
	}
	if (!sets[no]->CheckDic()) {
		error = sets[no]->GetLastError();
		return 0;
	}
	return 1;
}

int CDicManager::GetCmntDataFirst(tagDICGET *get, tagCMNTGET *cmnt, int search)
{
	unsigned long no = property.activeDic;

	if (sets[no] == 0) {
		error = ATOKERR_NO_DICSET;
		return 0;
	}
	if (!sets[no]->GetCmntDataFirst(get, cmnt, property.hyokiMode, search)) {
		error = sets[no]->GetLastError();
		return 0;
	}
	return 1;
}

int CDicManager::GetCmntDataNext(tagDICGET *get, tagCMNTGET *cmnt)
{
	unsigned long no = property.activeDic;

	if (sets[no] == 0) {
		error = ATOKERR_NO_DICSET;
		return 0;
	}
	if (!sets[no]->GetCmntDataNext(get, cmnt, property.hyokiMode)) {
		error = sets[no]->GetLastError();
		return 0;
	}
	return 1;
}

int CDicManager::LrnStart(const tagDICGET *get)
{
	unsigned long i;

	for (i = 0; i < DICSET_KOSU; i++) {
		if (sets[i])
			sets[i]->LrnStart(get);
	}
	return 1;
}

/* Closes in every set the files that were open to learn; a set where this fails does not learn any more. */
int CDicManager::LrnEnd(const tagDICGET *get)
{
	unsigned long old;
	int ret = 1;
	unsigned long i;

	for (i = 0; i < DICSET_KOSU; i++) {
		if (sets[i] && !sets[i]->LrnEnd(get)) {
			property.SetGakuMode(i, 0, &old);
			error = sets[i]->GetLastError();
			ret = 0;
		}
	}
	/* The default set is opened again, only to read. */
	if (sets[property.defaultDic]) {
		if (!sets[property.defaultDic]->SetDicOpenMode(FILE_READ)) {
			error = sets[property.defaultDic]->GetLastError();
			ret = 0;
		}
		if (!sets[property.defaultDic]->Open()) {
			error = sets[property.defaultDic]->GetLastError();
			ret = 0;
		}
	}
	return ret;
}

/* Returns 1 and does nothing if the set in use does not learn; so do the functions from here to SetCatCancelAll(). */
int CDicManager::LrnTango(const tagDICGET *get)
{
	unsigned long no = property.activeDic;

	if (!GetGakuMode(no))
		return 1;
	if (sets[no] == 0) {
		error = ATOKERR_NO_DICSET;
		return 0;
	}
	if (!sets[no]->LrnTango(get, property.hyokiMode)) {
		error = sets[no]->GetLastError();
		return 0;
	}
	return 1;
}

int CDicManager::LrnTangokan(const tagDICGET *get)
{
	unsigned long no = property.activeDic;

	if (!GetGakuMode(no))
		return 1;
	if (sets[no] == 0) {
		error = ATOKERR_NO_DICSET;
		return 0;
	}
	if (!sets[no]->LrnTangokan(get, property.hyokiMode)) {
		error = sets[no]->GetLastError();
		return 0;
	}
	return 1;
}

int CDicManager::AppendWordAtoHira(tagDICGET *get)
{
	unsigned long no = property.activeDic;

	if (!GetGakuMode(no))
		return 1;
	if (sets[no] == 0) {
		error = ATOKERR_NO_DICSET;
		return 0;
	}
	if (!sets[no]->AppendWordAtoHira(get, property.hyokiMode,
	        property.GetAutoAppendMode(no, APPENDWORD_ATO_HIRA))) {
		error = sets[no]->GetLastError();
		return 0;
	}
	return 1;
}

int CDicManager::AppendWordAtoKata(tagDICGET *get)
{
	unsigned long no = property.activeDic;

	if (!GetGakuMode(no))
		return 1;
	if (sets[no] == 0) {
		error = ATOKERR_NO_DICSET;
		return 0;
	}
	if (!sets[no]->AppendWordAtoKata(get, property.hyokiMode,
	        property.GetAutoAppendMode(no, APPENDWORD_ATO_KATA))) {
		error = sets[no]->GetLastError();
		return 0;
	}
	return 1;
}

int CDicManager::AppendWordAtoEiji(tagDICGET *get)
{
	unsigned long no = property.activeDic;

	if (!GetGakuMode(no))
		return 1;
	if (sets[no] == 0) {
		error = ATOKERR_NO_DICSET;
		return 0;
	}
	if (!sets[no]->AppendWordAtoEiji(get, property.hyokiMode,
	        property.GetAutoAppendMode(no, APPENDWORD_ATO_EIJI))) {
		error = sets[no]->GetLastError();
		return 0;
	}
	return 1;
}

int CDicManager::AppendWordMitoroku(tagDICGET *get)
{
	unsigned long no = property.activeDic;

	if (!GetGakuMode(no))
		return 1;
	if (sets[no] == 0) {
		error = ATOKERR_NO_DICSET;
		return 0;
	}
	if (!sets[no]->AppendWordMitoroku(get, property.hyokiMode,
	        property.GetAutoAppendMode(no, APPENDWORD_MITOROKU))) {
		error = sets[no]->GetLastError();
		return 0;
	}
	return 1;
}

int CDicManager::AppendWordFukugo(tagDICGET *get, const tagKGRINF *kugiri)
{
	unsigned long no = property.activeDic;

	if (!GetGakuMode(no))
		return 1;
	if (sets[no] == 0) {
		error = ATOKERR_NO_DICSET;
		return 0;
	}
	if (!sets[no]->AppendWordFukugo(get, kugiri, property.hyokiMode,
	        property.GetAutoAppendMode(no, APPENDWORD_FUKUGO))) {
		error = sets[no]->GetLastError();
		return 0;
	}
	return 1;
}

int CDicManager::AppendWordKugiri(tagDICGET *get, const tagKGRINF *kugiri)
{
	unsigned long no = property.activeDic;

	if (!GetGakuMode(no))
		return 1;
	if (sets[no] == 0) {
		error = ATOKERR_NO_DICSET;
		return 0;
	}
	if (!sets[no]->AppendWordKugiri(get, kugiri, property.hyokiMode,
	        property.GetAutoAppendMode(no, APPENDWORD_KUGIRI))) {
		error = sets[no]->GetLastError();
		return 0;
	}
	return 1;
}

int CDicManager::AppendWordFukugoEi(tagDICGET *get, const tagKGRINF *kugiri)
{
	unsigned long no = property.activeDic;

	if (!GetGakuMode(no))
		return 1;
	if (sets[no] == 0) {
		error = ATOKERR_NO_DICSET;
		return 0;
	}
	if (!sets[no]->AppendWordFukugoEi(get, kugiri, property.hyokiMode,
	        property.GetAutoAppendMode(no, APPENDWORD_FUKUGO_EI))) {
		error = sets[no]->GetLastError();
		return 0;
	}
	return 1;
}

int CDicManager::LrnKakari(const tagDICGET *get, unsigned short koho)
{
	unsigned long no = property.activeDic;

	if (!GetGakuMode(no))
		return 1;
	if (sets[no] == 0) {
		error = ATOKERR_NO_DICSET;
		return 0;
	}
	if (!sets[no]->LrnKakari(get, koho)) {
		error = sets[no]->GetLastError();
		return 0;
	}
	return 1;
}

int CDicManager::LrnAutoTangoReal(tagDICGET *get)
{
	unsigned long no = property.activeDic;
	unsigned long to;

	if (!GetGakuMode(no))
		return 1;
	if (sets[no] == 0) {
		error = ATOKERR_NO_DICSET;
		return 0;
	}
	to = GetAutoAppMode(get->kakari);
	if (!sets[no]->LrnAutoTangoReal(get, property.hyokiMode, to)) {
		error = sets[no]->GetLastError();
		return 0;
	}
	return 1;
}

int CDicManager::LrnCat(const tagGAKTGT *tgt, const tagGAKINF *inf)
{
	unsigned long no = property.activeDic;

	if (!GetGakuMode(no))
		return 1;
	if (sets[no] == 0) {
		error = ATOKERR_NO_DICSET;
		return 0;
	}
	/* A failure leaves only the error code: the result is 1. */
	if (!sets[no]->LrnCat(tgt, inf, property.hyokiMode))
		error = sets[no]->GetLastError();
	return 1;
}

int CDicManager::ReviveCatCancel(const unsigned short *key, const unsigned short *hyoki, unsigned char kind)
{
	unsigned long no = property.activeDic;

	if (!GetGakuMode(no))
		return 1;
	if (sets[no] == 0) {
		error = ATOKERR_NO_DICSET;
		return 0;
	}
	if (!sets[no]->ReviveCatCancel(key, hyoki, kind)) {
		error = sets[no]->GetLastError();
		return 0;
	}
	return 1;
}

int CDicManager::SetCatCancel(const unsigned short *key, const unsigned short *hyoki, unsigned char kind)
{
	unsigned long no = property.activeDic;

	if (!GetGakuMode(no))
		return 1;
	if (sets[no] == 0) {
		error = ATOKERR_NO_DICSET;
		return 0;
	}
	if (!sets[no]->SetCatCancel(key, hyoki, kind)) {
		error = sets[no]->GetLastError();
		return 0;
	}
	return 1;
}

int CDicManager::SetCatCancelAll(const unsigned short *key, const unsigned short *hyoki)
{
	unsigned long no = property.activeDic;

	if (!GetGakuMode(no))
		return 1;
	if (sets[no] == 0) {
		error = ATOKERR_NO_DICSET;
		return 0;
	}
	if (!sets[no]->SetCatCancelAll(key, hyoki)) {
		error = sets[no]->GetLastError();
		return 0;
	}
	return 1;
}

/* Finds nothing if the set in use does not learn. */
int CDicManager::GetByHyokiNo(tagDICGET *get)
{
	unsigned long no = property.activeDic;

	if (!GetGakuMode(no)) {
		get->found = 0;
		return 1;
	}
	if (sets[no] == 0) {
		error = ATOKERR_NO_DICSET;
		return 0;
	}
	if (!sets[no]->GetByHyokiNo(get, property.hyokiMode)) {
		error = sets[no]->GetLastError();
		return 0;
	}
	return 1;
}

/* Opens a file or a set for a utility. blockKosu: how many blocks it has; for a set, the dictionary of the user. */
int CDicManager::Open(tagDICSET *set, unsigned long version, unsigned long mode, unsigned long *blockKosu)
{
	if (!OpenDicUseHandle(set, version, mode))
		return 0;
	if (set->no == -1) {
		if (version < DICVER_ATOK12) {
			if (old == 0) { /* mode asks to write too */
				error = ATOKERR_NO_DICSET;
			} else {
				if (old->Open(set, version, 0, 0, 0, 0, blockKosu))
					return 1;
			}
		} else {
			CDicFile *file = (set->handle & DICHANDLE_FILE_WRITE) ? writeFile : readFile;

			if (file->SetFileName(set->name) && file->SetOpenMode(mode)) {
				file->opened = 0;
				if (file->DicOpen()) {
					*blockKosu = file->GetBlockKosu();
					return 1;
				}
			}
		}
	} else {
		unsigned long no = set->no;

		if (sets[no] && sets[no]->SetDicOpenMode(mode)) {
			sets[no]->InitTables(); /* they are read again from the files */
			if (sets[no]->Open()) {
				*blockKosu = sets[no]->GetBlockKosu(DICSET_USER);
				return 1;
			}
		}
	}
	CloseDicUseHandle(set);
	return 0; /* NOTE: bug: if a file or a set does not open, error does not say why */
}

/* Closes what the handle stands for; the handle is free also after a failure. */
int CDicManager::Close(tagDICSET *set)
{
	unsigned long no;
	int ret; /* NOTE: bug: never set if the file or the set of the handle is gone */

	switch (set->handle & DICHANDLE_KIND_MASK) {
	case DICHANDLE_FILE_READ:
		if (readFile)
			ret = readFile->DicClose();
		break;
	case DICHANDLE_FILE_WRITE:
		if (writeFile)
			ret = writeFile->DicClose();
		break;
	case DICHANDLE_SET_READ:
	case DICHANDLE_SET_WRITE:
		no = set->handle & DICHANDLE_NO_MASK;
		if (sets[no])
			ret = sets[no]->Close();
		break;
	case DICHANDLE_OLD:
		if (old)
			ret = old->Close();
		break;
	default:
		return 0;
	}
	CloseDicUseHandle(set);
	return ret;
}

/* Gives set a handle; what it stands for is opened later. There can be one of each kind. */
int CDicManager::OpenDicUseHandle(tagDICSET *set, unsigned long version, unsigned long mode)
{
	tagDICCHECK check;

	if (set->no == -1) {
		if (mode == FILE_READ) {
			if (version < DICVER_ATOK12) {
				if (old) {
					error = ATOKERR_HANDLE_IN_USE;
					return 0;
				} else {
					old = new CDicOld;
					if (old == 0) {
						error = ATOKERR_NO_MEMORY;
						return 0;
					}
					if (!old->Init()) {
						delete old; /* the error code of Init() goes with it */
						old = 0;
						return 0;
					}
					set->handle = DICHANDLE_OLD;
					return 1;
				}
			} else {
				if (readFile) {
					error = ATOKERR_HANDLE_IN_USE;
					return 0;
				} else {
					if (!CheckAtokDic(set->name, &check, 0))
						return 0;
					if (check.user)
						readFile = new CDicFileUser;
					else
						readFile = new CDicFile;
					if (readFile == 0) {
						error = ATOKERR_NO_MEMORY;
						return 0;
					}
					readFile->uid = uid;
					readFile->gid = gid;
					set->handle = DICHANDLE_FILE_READ;
					return 1;
				}
			}
		} else {
			if (writeFile) {
				error = ATOKERR_HANDLE_IN_USE;
				return 0;
			} else {
				if (!CheckAtokDic(set->name, &check, 0))
					return 0;
				if (check.user)
					writeFile = new CDicFileUser;
				else
					writeFile = new CDicFile;
				if (writeFile == 0) {
					error = ATOKERR_NO_MEMORY;
					return 0;
				}
				writeFile->uid = uid;
				writeFile->gid = gid;
				set->handle = DICHANDLE_FILE_WRITE;
				return 1;
			}
		}
	} else {
		if (mode == FILE_READ) {
			/* Another set takes the place of the one that has the handle. */
			if ((readSetHandle & DICHANDLE_NO_MASK) == set->no) {
				error = ATOKERR_HANDLE_IN_USE;
				return 0;
			} else {
				readSetHandle = set->no | DICHANDLE_SET_READ;
				set->handle = readSetHandle;
				return 1;
			}
		} else {
			if ((writeSetHandle & DICHANDLE_NO_MASK) == set->no) {
				error = ATOKERR_HANDLE_IN_USE;
				return 0;
			} else {
				writeSetHandle = set->no | DICHANDLE_SET_WRITE;
				set->handle = writeSetHandle;
				return 1;
			}
		}
	}
	return 1; /* redundant as written */
}

int CDicManager::CloseDicUseHandle(tagDICSET *set)
{
	switch (set->handle & DICHANDLE_KIND_MASK) {
	case DICHANDLE_FILE_READ:
		if (readFile) {
			delete readFile;
			readFile = 0;
		}
		break;
	case DICHANDLE_FILE_WRITE:
		if (writeFile) {
			delete writeFile;
			writeFile = 0;
		}
		break;
	case DICHANDLE_SET_READ:
		readSetHandle = -1;
		break;
	case DICHANDLE_SET_WRITE:
		writeSetHandle = -1;
		break;
	case DICHANDLE_OLD:
		if (old) {
			delete old;
			old = 0;
		}
		break;
	default:
		return 0;
	}
	set->handle = 0;
	return 1;
}

/* Looks at a file, at the files of set->files or at a set of the engine; only for a file it sets update. */
int CDicManager::CheckAtokDic(const tagDICSET *set, unsigned long mode, unsigned long *version, int &writable,
    int *update)
{
	tagDICCHECK check;

	if (set->no == -1) {
		if (set->name) {
			int fileUpdate;

			if (!CheckAtokDic(set->name, &check, &fileUpdate))
				return 0;
			if (!check.exists)
				return 0; /* without an error code, as below */
			if (!check.valid)
				return 0;
			if ((check.attr & FILE_ATTR_READONLY) && mode == (FILE_READ | FILE_WRITE))
				writable = 0;
			else
				writable = 1;
			*update = fileUpdate;
			*version = check.version;
		} else {
			CDicSet dicSet;

			if (dicSet.SetUserDic(set->files->user) && dicSet.SetSystemDic(set->files->system)
			    && dicSet.SetAssistDic((const unsigned char **)set->files->assist)) {
				if (!dicSet.CheckAtokDic(mode, version, &writable)) {
					error = dicSet.GetLastError();
					return 0;
				}
				return 1;
			}
			error = dicSet.GetLastError();
			return 0;
		}
	} else {
		unsigned long no = set->no;

		if (sets[no] == 0) {
			error = ATOKERR_NO_DICSET;
			return 0;
		}
		if (!sets[no]->CheckAtokDic(mode, version, &writable)) {
			error = sets[no]->GetLastError();
			return 0;
		}
	}
	return 1;
}

/* hinsiTbl: gets a mark for each part of speech that the word has there; result: SEARCHWORD_*. */
int CDicManager::SearchWord(unsigned long handle, tagTANGO *tango, unsigned char *hinsiTbl, unsigned long *kosu,
    int &result)
{
	if (handle & DICHANDLE_FILE_READ) {
		if (!readFile->SearchWord(tango, hinsiTbl, kosu, property.hyokiMode, result)) {
			error = readFile->GetLastError();
			return 0;
		}
	} else if (handle & DICHANDLE_FILE_WRITE) {
		if (!writeFile->SearchWord(tango, hinsiTbl, kosu, property.hyokiMode, result)) {
			error = writeFile->GetLastError();
			return 0;
		}
	} else if (handle & DICHANDLE_SET_READ) {
		if (!sets[handle & DICHANDLE_NO_MASK]->SearchWord(tango, hinsiTbl, kosu, property.hyokiMode, result)) {
			error = sets[handle & DICHANDLE_NO_MASK]->GetLastError();
			return 0;
		}
	} else if (handle & DICHANDLE_SET_WRITE) {
		if (!sets[handle & DICHANDLE_NO_MASK]->SearchWord(tango, hinsiTbl, kosu, property.hyokiMode, result)) {
			error = sets[handle & DICHANDLE_NO_MASK]->GetLastError();
			return 0;
		}
	} else if (handle & DICHANDLE_OLD) {
		return 0; /* the library cannot do it */
	}
	return 1;
}

int CDicManager::AppendWord(unsigned long handle, const tagTANGO *tango, const tagKGRINF *kugiri, int limit)
{
	if (handle & DICHANDLE_FILE_WRITE) {
		if (!writeFile->AppendWord(tango, property.hyokiMode, kugiri, limit)) {
			error = writeFile->GetLastError();
			return 0;
		}
		return 1;
	} else if (handle & DICHANDLE_SET_WRITE) {
		unsigned long no = handle & DICHANDLE_NO_MASK;

		if (!sets[no]->AppendWord(tango, property.hyokiMode, 0, 0, kugiri)) {
			error = sets[no]->GetLastError();
			return 0;
		}
		return 1;
	}
	return 0;
}

int CDicManager::DeleteWord(unsigned long handle, const tagTANGO *tango)
{
	if (handle & DICHANDLE_FILE_WRITE) {
		if (!writeFile->DeleteWord(tango, property.hyokiMode)) {
			error = writeFile->GetLastError();
			return 0;
		}
		return 1;
	} else if (handle & DICHANDLE_SET_WRITE) {
		unsigned long no = handle & DICHANDLE_NO_MASK;

		if (!sets[no]->DeleteWord(tango, property.hyokiMode)) {
			error = sets[no]->GetLastError();
			return 0;
		}
		return 1;
	}
	return 0;
}

int CDicManager::ChangeWord(unsigned long handle, const tagTANGO *from, const tagTANGO *to)
{
	if (handle & DICHANDLE_FILE_WRITE) {
		if (!writeFile->ChangeWord(from, to, property.hyokiMode)) {
			error = writeFile->GetLastError();
			return 0;
		}
		return 1;
	} else if (handle & DICHANDLE_SET_WRITE) {
		if (!sets[handle & DICHANDLE_NO_MASK]->ChangeWord(from, to, property.hyokiMode)) {
			error = sets[handle & DICHANDLE_NO_MASK]->GetLastError();
			return 0;
		}
		return 1;
	}
	return 0;
}

/* Takes the gaps away from the block `no`; the caller goes on with *next as long as more is 1. */
int CDicManager::GabCollect(unsigned long handle, unsigned long no, unsigned long *next, int &more)
{
	if (handle & DICHANDLE_FILE_WRITE) {
		if (!writeFile->GabCollect(no, next, more)) {
			error = writeFile->GetLastError();
			return 0;
		}
		return 1;
	} else if (handle & DICHANDLE_SET_WRITE) {
		if (!sets[handle & DICHANDLE_NO_MASK]->GabCollect(no, next, more)) {
			error = sets[handle & DICHANDLE_NO_MASK]->GetLastError();
			return 0;
		}
		return 1;
	}
	return 0;
}

/* Divides one block that is too large, from start on; the caller goes on with *next as long as more is 1. */
int CDicManager::ExtendBlock(unsigned long handle, unsigned long start, unsigned long *next, unsigned long *percent,
    int &more)
{
	if (handle & DICHANDLE_FILE_WRITE) {
		if (!writeFile->ExtendBlock(start, next, percent, more)) {
			error = writeFile->GetLastError();
			return 0;
		}
		return 1;
	} else if (handle & DICHANDLE_SET_WRITE) {
		if (!sets[handle & DICHANDLE_NO_MASK]->ExtendBlock(start, next, percent, more)) {
			error = sets[handle & DICHANDLE_NO_MASK]->GetLastError();
			return 0;
		}
		return 1;
	}
	return 0;
}

/* Makes a file without words; there must not be one with that name. */
int CDicManager::MakeDicFile(const unsigned char *name, int user, const unsigned char *title)
{
	CDicFile normalFile;
	CDicFileUser userFile;
	CDicFile *file = user ? &userFile : &normalFile;

	file->SetFileName(name);
	file->uid = uid;
	file->gid = gid;
	if (file->GetFileInfo(0)) {
		error = ATOKERR_FILE_EXISTS;
		return 0;
	} else if (!file->Create()) {
		error = file->GetLastError();
		return 0;
	}
	if (!file->WriteNewFile(title)) {
		error = file->GetLastError();
		return 0;
	}
	if (!file->Close()) {
		error = file->GetLastError();
		return 0;
	}
	return 1;
}

int CDicManager::AppendCmnt(unsigned long handle, const tagTANGO *tango, const tagCMNTPAC *cmnt)
{
	tagHYOKIMODE mode;

	if (handle & DICHANDLE_FILE_WRITE) {
		if (!writeFile->AppendCmnt(tango, cmnt, property.hyokiMode)) {
			error = writeFile->GetLastError();
			if (error == ATOKERR_WORD_NOT_FOUND) {
				/* The word may be there with other okurigana. */
				dCopyMemory(&mode, &property.hyokiMode, sizeof(mode));
				mode.okuri = OKURI_ANY;
				if (writeFile->AppendCmnt(tango, cmnt, mode))
					return 1;
				error = writeFile->GetLastError();
			}
			return 0;
		}
		return 1;
	} else if (handle & DICHANDLE_SET_WRITE) {
		if (!sets[handle & DICHANDLE_NO_MASK]->AppendCmnt(tango, cmnt, property.hyokiMode)) {
			error = sets[handle & DICHANDLE_NO_MASK]->GetLastError();
			return 0;
		}
		return 1;
	}
	error = 0;
	return 0;
}

int CDicManager::DeleteCmnt(unsigned long handle, const tagTANGO *tango, const tagCMNTPAC *cmnt)
{
	tagHYOKIMODE mode;

	if (handle & DICHANDLE_FILE_WRITE) {
		if (!writeFile->DeleteCmnt(tango, cmnt, property.hyokiMode)) {
			error = writeFile->GetLastError();
			if (error == ATOKERR_WORD_NOT_FOUND) {
				/* The word may be there with other okurigana. */
				dCopyMemory(&mode, &property.hyokiMode, sizeof(mode));
				mode.okuri = OKURI_ANY;
				if (writeFile->DeleteCmnt(tango, cmnt, mode))
					return 1;
				error = writeFile->GetLastError();
			}
			return 0;
		}
		return 1;
	} else if (handle & DICHANDLE_SET_WRITE) {
		if (!sets[handle & DICHANDLE_NO_MASK]->DeleteCmnt(tango, cmnt, property.hyokiMode)) {
			error = sets[handle & DICHANDLE_NO_MASK]->GetLastError();
			return 0;
		}
		return 1;
	}
	error = 0;
	return 0;
}

int CDicManager::MergeCmnt(unsigned long handle, const tagTANGO *tango, const tagCMNTPAC *cmnt)
{
	tagHYOKIMODE mode;

	if (handle & DICHANDLE_FILE_WRITE) {
		if (!writeFile->MergeCmnt(tango, cmnt, property.hyokiMode)) {
			error = writeFile->GetLastError();
			if (error == ATOKERR_WORD_NOT_FOUND) {
				/* The word may be there with other okurigana. */
				dCopyMemory(&mode, &property.hyokiMode, sizeof(mode));
				mode.okuri = OKURI_ANY;
				if (writeFile->MergeCmnt(tango, cmnt, mode))
					return 1;
				error = writeFile->GetLastError();
			}
			return 0;
		}
		return 1;
	} else if (handle & DICHANDLE_SET_WRITE) {
		if (!sets[handle & DICHANDLE_NO_MASK]->MergeCmnt(tango, cmnt, property.hyokiMode)) {
			error = sets[handle & DICHANDLE_NO_MASK]->GetLastError();
			if (error == ATOKERR_WORD_NOT_FOUND) {
				/* The word may be there with other okurigana. */
				dCopyMemory(&mode, &property.hyokiMode, sizeof(mode));
				mode.okuri = OKURI_ANY;
				if (sets[handle & DICHANDLE_NO_MASK]->MergeCmnt(tango, cmnt, mode))
					return 1;
				error = sets[handle & DICHANDLE_NO_MASK]->GetLastError();
			}
			return 0;
		}
		return 1;
	}
	error = 0;
	return 0;
}

int CDicManager::GetCmnt(unsigned long handle, const tagTANGO *tango, unsigned long next, tagCMNTPAC *cmnt, int &end)
{
	if (handle & DICHANDLE_FILE_READ) {
		if (!readFile->GetCmnt(tango, next, cmnt, property.hyokiMode, end)) {
			error = readFile->GetLastError();
			return 0;
		}
		return 1;
	} else if (handle & DICHANDLE_FILE_WRITE) {
		if (!writeFile->GetCmnt(tango, next, cmnt, property.hyokiMode, end)) {
			error = writeFile->GetLastError();
			return 0;
		}
		return 1;
	} else if (handle & DICHANDLE_SET_READ) {
		if (!sets[handle & DICHANDLE_NO_MASK]->GetCmnt(tango, next, cmnt, property.hyokiMode, end)) {
			error = sets[handle & DICHANDLE_NO_MASK]->GetLastError();
			return 0;
		}
		return 1;
	} else if (handle & DICHANDLE_SET_WRITE) {
		if (!sets[handle & DICHANDLE_NO_MASK]->GetCmnt(tango, next, cmnt, property.hyokiMode, end)) {
			error = sets[handle & DICHANDLE_NO_MASK]->GetLastError();
			return 0;
		}
		return 1;
	} else if (handle & DICHANDLE_OLD) {
		if (!old->GetCmnt(tango, next, cmnt, end)) {
			error = old->GetLastError();
			return 0;
		}
		return 1;
	}
	error = 0;
	return 0;
}

/* Gives one word for each call: pac->value2 is SRCH_*, pac->found SRCHRES_*, pac->result2 the percentage done. */
int CDicManager::Search(tagUTPAC *pac)
{
	unsigned long handle = pac->set->handle;
	tagSRCHPAC search;
	tagTANGO *tango;
	tagKGRINF *kugiri;
	unsigned long *flags;
	unsigned long *count;
	unsigned long *percent;

	search.range = (tagSEARCH *)pac->data;
	search.hinsi = (unsigned char *)pac->data2;
	search.flags = pac->value & TANGO_KIND_ALL;
	search.mode = pac->value2;
	tango = pac->tango;
	kugiri = (tagKGRINF *)pac->data3;
	flags = &pac->value;
	count = &pac->result;
	percent = &pac->result2;
	if (handle & DICHANDLE_FILE_READ) {
		if (!readFile->Search(&search, tango, kugiri, *flags, count, percent, property.hyokiMode, pac->found)) {
			error = readFile->GetLastError();
			return 0;
		}
	} else if (handle & DICHANDLE_OLD) {
		if (!old->Search(&search, tango, kugiri, *flags, count, percent, pac->found)) {
			error = old->GetLastError();
			return 0;
		}
	} else if (handle & DICHANDLE_SET_READ) {
		if (!sets[handle & DICHANDLE_NO_MASK]->Search(&search, tango, kugiri, *flags, count, percent,
		        property.hyokiMode, pac->found)) {
			error = sets[handle & DICHANDLE_NO_MASK]->GetLastError();
			return 0;
		}
	} else {
		error = 0;
		return 0;
	}
	if (pac->found == SRCHRES_FOUND) {
		pac->flag = (*flags & FINDFLAG_KUGIRI) ? 1 : 0;
		pac->flag2 = (*flags & FINDFLAG_CMNT) ? 1 : 0;
	}
	return 1;
}

unsigned long CDicManager::GetAutoAppMode(const unsigned char *hinsi)
{
	CDicHinsi dicHinsi;

	if (!dicHinsi.SetHinsiAnl(hinsi))
		return 0;

	unsigned long kind = dicHinsi.GetAutoKind();
	unsigned long mode = AUTOAPPEND_NONE;
	unsigned long no = property.activeDic;

	switch (kind) {
	case AUTOKIND_KUGIRI:
		mode = property.modes[no].kugiri;
		break;
	case AUTOKIND_FUKUGO:
		mode = property.modes[no].fukugo;
		break;
	case AUTOKIND_MITOROKU:
		mode = property.modes[no].mitoroku;
		break;
	case AUTOKIND_EIJI:
		mode = property.modes[no].atoEiji;
		break;
	case AUTOKIND_KATA:
		mode = property.modes[no].atoKata;
		break;
	case AUTOKIND_HIRA:
		mode = property.modes[no].atoHira;
		break;
	case AUTOKIND_FUKUGO_EI:
		mode = property.modes[no].fukugoEi;
		break;
	default:
		mode = AUTOAPPEND_NONE;
		break;
	}
	return mode;
}

int CDicManager::AppendUserKyoki(unsigned long handle, tagTANGO *key, tagTANGO *target, unsigned char *frontMask,
    unsigned char *backMask, int merge)
{
	if (handle & DICHANDLE_FILE_WRITE) {
		if (!writeFile->AppendUserKyoki(key, target, frontMask, backMask, merge, property.hyokiMode)) {
			error = writeFile->GetLastError();
			return 0;
		}
	} else if (handle & DICHANDLE_SET_WRITE) {
		if (!sets[handle & DICHANDLE_NO_MASK]->AppendUserKyoki(key, target, frontMask, backMask, merge,
		        property.hyokiMode)) {
			error = sets[handle & DICHANDLE_NO_MASK]->GetLastError();
			return 0;
		}
	} else {
		error = ATOKERR_NO_DICSET;
		return 0;
	}
	return 1;
}

int CDicManager::DeleteUserKyoki(unsigned long handle, tagTANGO *key, tagTANGO *target, unsigned char *frontMask,
    unsigned char *backMask)
{
	if (handle & DICHANDLE_FILE_WRITE) {
		if (!writeFile->DeleteUserKyoki(key, target, frontMask, backMask, property.hyokiMode)) {
			error = writeFile->GetLastError();
			return 0;
		}
	} else if (handle & DICHANDLE_SET_WRITE) {
		unsigned long no = handle & DICHANDLE_NO_MASK;

		if (!sets[no]->DeleteUserKyoki(key, target, frontMask, backMask, property.hyokiMode)) {
			error = sets[no]->GetLastError();
			return 0;
		}
	} else {
		error = ATOKERR_NO_DICSET;
		return 0;
	}
	return 1;
}

/* Gives, one for each call, the pairs of words that go together of the whole dictionary; result: SRCHRES_*. */
int CDicManager::SearchUserKyoki(unsigned long handle, tagSEARCH *range, unsigned long mode, tagTANGO *key,
    tagTANGO *target, unsigned char *frontMask, unsigned char *backMask, unsigned long *percent, int &result)
{
	tagSRCHPAC search;
	unsigned char hinsi[HINSI_KOSU];

	dFillMemory(hinsi, sizeof(hinsi), 1);
	search.range = range;
	dStrCopy(range->first, (const unsigned char *)YOMI_FIRST);
	range->last[0] = YOMI_LAST;
	range->last[1] = 0;
	search.mode = mode;
	search.hinsi = hinsi;
	if (mode == SRCH_START)
		dStrCopy(range->current, (const unsigned char *)YOMI_BEFORE_ALL);
	if (handle & DICHANDLE_FILE_READ) {
		if (!readFile->SearchUserKyoki(&search, key, target, percent, frontMask, backMask, property.hyokiMode,
		        result)) {
			error = readFile->GetLastError();
			return 0;
		}
	} else if (handle & DICHANDLE_OLD) {
		if (!old->SearchUserKyoki(&search, key, target, frontMask, backMask, percent, result)) {
			error = old->GetLastError();
			return 0;
		}
	} else if (handle & DICHANDLE_SET_READ) {
		unsigned long no = handle & DICHANDLE_NO_MASK;

		if (!sets[no]->SearchUserKyoki(&search, key, target, percent, frontMask, backMask, property.hyokiMode,
		        result)) {
			error = sets[no]->GetLastError();
			return 0;
		}
	} else {
		error = ATOKERR_NO_DICSET;
		return 0;
	}
	return 1;
}

int CDicManager::MergeUserKyoki(unsigned long handle, tagSEARCH *range, unsigned long mode, unsigned long to, int learn,
    unsigned long *percent, int &result)
{
	tagSRCHPAC search;
	unsigned char hinsi[HINSI_KOSU];
	tagCATGET cat;
	unsigned char catBuf[CAT_MAX_SIZE];
	tagTANGO tango;
	unsigned char yomi[DIC_YOMI_SIZE];
	unsigned short hyoki[DIC_HYOKI_SIZE];

	dFillMemory(hinsi, sizeof(hinsi), 1);
	dStrCopy(range->first, (const unsigned char *)YOMI_FIRST);
	range->last[0] = YOMI_LAST;
	range->last[1] = 0;
	if (mode == SRCH_START) {
		dStrCopy(range->current, (const unsigned char *)YOMI_BEFORE_ALL);
		mergeResult = 0;
	}
	search.range = range;
	if (mode == SRCH_RESUME && mergeResult == SRCHRES_RESUME)
		mode = SRCH_NEXT;
	search.mode = mode;
	search.hinsi = hinsi;
	cat.buf = catBuf;
	cat.size = sizeof(catBuf);
	tango.yomi = yomi;
	tango.hyoki = hyoki;
	if (handle & DICHANDLE_FILE_READ) {
		if (!readFile->SearchCatGet(&search, &tango, &cat, percent, property.hyokiMode, result)) {
			error = readFile->GetLastError();
			return 0;
		}
	} else if (handle & DICHANDLE_OLD) {
		if (!old->SearchCatGet(&search, &tango, &cat, percent, result)) {
			error = old->GetLastError();
			return 0;
		}
	} else if (handle & DICHANDLE_SET_READ) {
		if (!sets[handle & DICHANDLE_NO_MASK]->SearchCatGet(&search, &tango, &cat, percent, property.hyokiMode,
		        result)) {
			error = sets[handle & DICHANDLE_NO_MASK]->GetLastError();
			return 0;
		}
	} else {
		error = ATOKERR_NO_DICSET;
		return 0;
	}
	mergeResult = 0;
	if (result == SRCHRES_FOUND) {
		/* A word that the other dictionary does not have is left out. */
		if (to & DICHANDLE_FILE_WRITE) {
			if (!writeFile->AppendCatGet(&tango, &cat, learn, property.hyokiMode)) {
				if ((error = writeFile->GetLastError()) != ATOKERR_WORD_NOT_FOUND)
					return 0;
			}
		} else if (to & DICHANDLE_SET_WRITE) {
			if (!sets[to & DICHANDLE_NO_MASK]->AppendCatGet(&tango, &cat, learn, property.hyokiMode)) {
				if ((error = sets[to & DICHANDLE_NO_MASK]->GetLastError()) != ATOKERR_WORD_NOT_FOUND)
					return 0;
			}
		} else {
			error = ATOKERR_NO_DICSET;
			return 0;
		}
	} else if (result != SRCHRES_END) {
		if (result == SRCHRES_RESUME)
			mergeResult = result;
		result = SRCHRES_CONTINUE; /* the caller only has to go on */
	}
	return 1;
}
