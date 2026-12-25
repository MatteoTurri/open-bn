/*
 * What the engine and the dictionary utilities do with a set of dictionaries. Reading takes the words of all the files
 * together, in one order; whatever is learnt or registered goes to the file of the user, or to the words of the session
 * (tmpAuto). To change a word of another file, a copy of it in the user's file takes its place.
 */

#include "constatok.h"
#include "constdic.h"
#include "dicset.h"
#include "dicfilenull.h"
#include "convertasciistrtoucs2zen.h"
#include "atokerror.h"
#include "dicproperty.h"
#include "gaktgt.h"
#include "hyokimode.h"
#include "memutil.h"
#include "srchpac.h"
#include "system.h"

/* tagHYOKIMODE::okuri: a word is given once for each okurigana that it can have. */
const int OKURI_ALL = OKURI_ANY;

/* The dictionary of the user has more than the others. */
#define USER_FILE ((CDicFileUser *)files[DICSET_USER])

/* tagDICGET::okuri: the number of the candidate and, in the high bits, which okurigana it has. */
#define OKURI_NO(okuri) ((okuri) & KOHO_NO_MASK)
#define OKURI_NARABI(okuri) (((okuri) & TANGO_OKURI_MASK) >> TANGO_OKURI_FORM_SHIFT)

/* The longest title of a file, with its end. */
#define DIC_TITLE_SIZE 65

/* tagTANGO::kind of a word that the engine registers, with how it does it in the high half. */
#define TANGO_KIND_AUTO(kind) ((((kind) << 16) & 0xFFFF0000) | TANGOKIND_AUTO)

/* The dictionaries before the one of the user. */
#define DICSET_OTHER_KOSU DICSET_USER

CDicSet::CDicSet()
{
	unsigned long i;

	for (i = 0; i < DICSET_FILE_KOSU; i++) {
		files[i] = 0;
		exist[i] = 0;
	}
	nextNo = 0;
	list = 0;
	tmpAuto = 0;
	unk_88C = 0;
	dicNull = 0;
}

CDicSet::~CDicSet()
{
	unsigned long i;

	for (i = 0; i < DICSET_FILE_KOSU; i++) {
		if (files[i])
			delete files[i];
	}
	if (list)
		delete list;
	if (tmpAuto)
		delete tmpAuto;
}

/* Without a name the set gets a CDicFileNull, and does not learn. */
int CDicSet::SetUserDic(const unsigned char *name)
{
	unsigned long len;

	if (files[DICSET_USER])
		delete files[DICSET_USER];
	if (name && (len = dStrLength(name)) && len < DICSET_NAME_MAX) {
		files[DICSET_USER] = new CDicFileUser;
		if (!files[DICSET_USER]) {
			error = ATOKERR_NO_MEMORY;
			return 0;
		}
		files[DICSET_USER]->uid = uid;
		files[DICSET_USER]->gid = gid;
		files[DICSET_USER]->SetFileName(name);
		return 1;
	} else {
		files[DICSET_USER] = new CDicFileNull;
		if (!files[DICSET_USER]) {
			error = ATOKERR_NO_MEMORY;
			return 0;
		}
		files[DICSET_USER]->uid = uid;
		files[DICSET_USER]->gid = gid;
		dicNull = 1;
		return 1;
	}
}

int CDicSet::SetSystemDic(const unsigned char *name)
{
	unsigned long len;

	if (files[DICSET_SYSTEM])
		delete files[DICSET_SYSTEM];
	if (!name || !(len = dStrLength(name)) || len > DICSET_NAME_MAX) {
		error = ATOKERR_NO_DIC_NAME;
		return 0;
	}
	files[DICSET_SYSTEM] = new CDicFile;
	if (!files[DICSET_SYSTEM]) {
		error = ATOKERR_NO_MEMORY;
		return 0;
	}
	files[DICSET_SYSTEM]->uid = uid;
	files[DICSET_SYSTEM]->gid = gid;
	files[DICSET_SYSTEM]->SetFileName(name);
	return 1;
}

int CDicSet::SetAssistDic(const unsigned char **names)
{
	unsigned long i;

	for (i = 0; i < DICSET_ASSIST_KOSU; i++) {
		if (files[DICSET_ASSIST + i]) {
			delete files[DICSET_ASSIST + i];
			files[DICSET_ASSIST + i] = 0;
		}
	}
	for (i = 0; i < DICSET_ASSIST_KOSU; i++) {
		if (names[i] && dStrLength(names[i])) {
			files[DICSET_ASSIST + i] = new CDicFile;
			if (!files[DICSET_ASSIST + i]) {
				error = ATOKERR_NO_MEMORY;
				return 0;
			}
			files[DICSET_ASSIST + i]->uid = uid;
			files[DICSET_ASSIST + i]->gid = gid;
			files[DICSET_ASSIST + i]->SetFileName(names[i]);
		}
	}
	return 1;
}

/* No code calls it: SetUserDic() is what makes the set without a dictionary of the user. */
int CDicSet::SetNullDic()
{
	if (files[DICSET_USER])
		delete files[DICSET_USER];
	files[DICSET_USER] = new CDicFileUser;
	if (!files[DICSET_USER]) {
		error = ATOKERR_NO_MEMORY;
		return 0;
	}
	files[DICSET_USER]->uid = uid;
	files[DICSET_USER]->gid = gid;
	return 1;
}

/* Fails if one title cannot be read, so always for a set without a dictionary of the user: that has no file. */
int CDicSet::GetDicTitle(tagDICTITLESET *titles)
{
	unsigned char title[DIC_TITLE_SIZE];
	unsigned long i;

	if (files[DICSET_USER]) {
		if (!files[DICSET_USER]->GetDicTitle(title)) {
			error = files[DICSET_USER]->GetLastError();
			return 0;
		}
		dMultiByteStrToWideCharStr(titles->user, DIC_TITLE_SIZE, title);
	}
	if (files[DICSET_SYSTEM]) {
		if (!files[DICSET_SYSTEM]->GetDicTitle(title)) {
			error = files[DICSET_SYSTEM]->GetLastError();
			return 0;
		}
		dMultiByteStrToWideCharStr(titles->system, DIC_TITLE_SIZE, title);
	}
	for (i = 0; i < DICSET_ASSIST_KOSU; i++) {
		if (files[DICSET_ASSIST + i]) {
			if (!files[DICSET_ASSIST + i]->GetDicTitle(title)) {
				error = files[DICSET_ASSIST + i]->GetLastError();
				return 0;
			}
			dMultiByteStrToWideCharStr(titles->assist[i], DIC_TITLE_SIZE, title);
		}
	}
	return 1;
}

/* The mode is for the file of the user: the others are only read. */
int CDicSet::SetDicOpenMode(unsigned long mode)
{
	unsigned long i;

	if (!files[DICSET_USER]->SetOpenMode(mode)) {
		error = files[DICSET_USER]->GetLastError();
		return 0;
	}
	files[DICSET_SYSTEM]->SetOpenMode(FILE_READ);
	for (i = 0; i < DICSET_ASSIST_KOSU; i++) {
		if (files[DICSET_ASSIST + i])
			files[DICSET_ASSIST + i]->SetOpenMode(FILE_READ);
	}
	return 1;
}

/* The files that are open and have not changed stay as they are. */
int CDicSet::Open()
{
	unsigned long i;

	if (!files[DICSET_USER]->DicOpen()) {
		error = files[DICSET_USER]->GetLastError();
		return 0;
	}
	if (!files[DICSET_SYSTEM]->DicOpen()) {
		error = files[DICSET_SYSTEM]->GetLastError();
		return 0;
	}
	for (i = 0; i < DICSET_ASSIST_KOSU; i++) {
		if (files[DICSET_ASSIST + i]) {
			if (!files[DICSET_ASSIST + i]->DicOpen()) /* NOTE: bug: error is not set */
				return 0;
		}
	}
	return 1;
}

/* The file of the user first gets the cancelled exceptions and those of its tables that have changed. */
int CDicSet::Close()
{
	unsigned long i;

	if (files[DICSET_SYSTEM])
		files[DICSET_SYSTEM]->DicClose();
	for (i = 0; i < DICSET_ASSIST_KOSU; i++) {
		if (files[DICSET_ASSIST + i])
			files[DICSET_ASSIST + i]->DicClose();
	}
	if (files[DICSET_USER]) {
		if (USER_FILE->excChanged)
			except.SaveExceptBuf(USER_FILE->exc);
		if (!files[DICSET_USER]->DicClose()) {
			error = files[DICSET_USER]->GetLastError();
			return 0;
		}
	}
	koho.Init();
	return 1;
}

/* Closes the files without writing anything; the candidates stay. */
int CDicSet::CloseLite()
{
	unsigned long i;

	if (files[DICSET_SYSTEM])
		files[DICSET_SYSTEM]->DicCloseLite();
	for (i = 0; i < DICSET_ASSIST_KOSU; i++) {
		if (files[DICSET_ASSIST + i])
			files[DICSET_ASSIST + i]->DicCloseLite();
	}
	if (files[DICSET_USER])
		files[DICSET_USER]->DicCloseLite();
	return 1;
}

/* writable is that of the last file, the one of the user, that is to be opened with mode. */
int CDicSet::CheckAtokDic(unsigned long mode, unsigned long *version, int *writable)
{
	int fileVersion;
	unsigned long kind;
	const unsigned char *name;
	void *find;
	tagFILEINFO info;
	int found;
	unsigned long i;

	for (i = 0; i < DICSET_FILE_KOSU; i++) {
		if (files[i]) {
			name = files[i]->GetFileName();
			if (!name || !dStrLength(name)) {
				if (i == DICSET_USER) {
					*writable = mode != (FILE_READ | FILE_WRITE);
					continue;
				} else {
					error = ATOKERR_NO_DIC_NAME;
					return 0;
				}
			}
			found = dFindFirstFile(name, &info, &find, uid, gid);
			dFindClose(find);
			if (!found) {
				error = ATOKERR_FILE_NOT_FOUND;
				return 0;
			}
			if (info.attr & FILE_ATTR_DIRECTORY) {
				error = ATOKERR_NOT_DIC;
				return 0;
			}
			if (i == DICSET_USER && mode == (FILE_READ | FILE_WRITE) && (info.attr & FILE_ATTR_READONLY))
				*writable = 0;
			else
				*writable = 1;
			if (!files[i]->SetOpenMode(FILE_READ)) {
				error = files[i]->GetLastError();
				return 0;
			}
			if (!files[i]->CheckAtokDic(&fileVersion, &kind)) {
				error = files[i]->GetLastError();
				return 0;
			}
		}
	}
	*version = fileVersion;
	return 1;
}

void CDicSet::DisableSharedMemory()
{
	if (tmpAuto)
		tmpAuto->DisableSharedMemory();
}

int CDicSet::CheckDic()
{
	unsigned long i;

	for (i = 0; i < DICSET_FILE_KOSU; i++) {
		if (files[i]) {
			if (!files[i]->CheckDic()) {
				error = files[i]->GetLastError();
				return 0;
			}
		}
	}
	return 1;
}

/*
 * Returns 1 if the files are still the same, 0 if one has changed or cannot be read: Open() then reads its tables
 * again. A set without a dictionary of the user always counts as changed.
 */
int CDicSet::IsDicChanged()
{
	tagFILEINFO info;
	unsigned long i;

	for (i = 0; i < DICSET_FILE_KOSU; i++) {
		if (files[i]) {
			/* info gets what was known before, nothing if the file was never looked at. */
			if (!files[i]->GetFileInfo(&info)) {
				files[i]->opened = 0;
				error = files[i]->GetLastError();
				return 0;
			}
			if (!files[i]->info.valid || !info.valid) {
				files[i]->opened = 0;
				return 0;
			}
			if (files[i]->info.attr != info.attr) {
				files[i]->opened = 0;
				return 0;
			}
			if (files[i]->info.time_high != info.time_high || files[i]->info.time_low != info.time_low) {
				files[i]->opened = 0;
				return 0;
			}
			if (files[i]->info.size_high != info.size_high || files[i]->info.size_low != info.size_low) {
				files[i]->opened = 0;
				return 0;
			}
		}
	}
	return 1;
}

/*
 * The parts of speech that the reading has in all the files. get->found: 1 if it is there, 2 if there are only longer
 * readings that begin with it, 0 if there is nothing. get->tangokan comes from the first file that has it, the user's
 * one before the others.
 */
int CDicSet::GetHinsi(tagDICGET *get)
{
	unsigned char hinOr[HINSI_ANL_SIZE];
	unsigned char sowa[HINSI_ANL_SIZE];
	unsigned long tangokan;
	int found = 0;
	int start = 0;
	int result;
	unsigned long i;

	if (!SetDicOpenMode(FILE_READ))
		return 0;
	if (!Open())
		return 0;
	dZeroMemory(sowa, sizeof(sowa));
	get->appInfo = tangokan = 0;
	if (files[DICSET_USER]->GetHinsi(get->yomi, hinOr, tangokan, result)) {
		if (result == 1) {
			MakeHinSowa(sowa, hinOr);
			get->tangokan = tangokan;
			sowa[HINANL_POS_APPINFO] |= files[DICSET_USER]->record.GetAppInfo();
			found = 1;
		} else if (result == 2) {
			start = 1;
		}
	} else {
		error = files[DICSET_USER]->GetLastError();
		return 0;
	}
	if (files[DICSET_SYSTEM]->GetHinsi(get->yomi, hinOr, tangokan, result)) {
		if (result == 1) {
			MakeHinSowa(sowa, hinOr);
			sowa[HINANL_POS_APPINFO] |= files[DICSET_SYSTEM]->record.GetAppInfo();
			if (!found)
				get->tangokan = tangokan;
			found = 1;
		} else if (result == 2 && !found) {
			start = 1;
		}
	} else {
		error = files[DICSET_SYSTEM]->GetLastError();
		return 0;
	}
	for (i = 0; i < DICSET_ASSIST_KOSU; i++) {
		if (files[DICSET_ASSIST + i]) {
			if (files[DICSET_ASSIST + i]->GetHinsi(get->yomi, hinOr, tangokan, result)) {
				if (result == 1) {
					MakeHinSowa(sowa, hinOr);
					sowa[HINANL_POS_APPINFO] |= files[DICSET_ASSIST + i]->record.GetAppInfo();
					if (!found)
						get->tangokan = tangokan;
					found = 1;
				} else if (result == 2 && !found) {
					start = 1;
				}
			} else {
				error = files[DICSET_ASSIST + i]->GetLastError();
				return 0;
			}
		}
	}
	if (found) {
		dCopyMemory(get->hinsi, sowa, sizeof(sowa));
		get->appInfo = sowa[HINANL_POS_APPINFO];
		get->found = 1;
	} else {
		get->found = start ? 2 : 0;
	}
	return 1;
}

/* The first candidate of a reading, then with GetNext() the others; get->found is 0 after the last one. */
int CDicSet::GetFirst(tagDICGET *get, tagIMIGET *imi, tagHYOKIMODE &mode)
{
	if (!GetCont(get->yomi, mode, 0))
		return 0;
	nextNo = 0;
	if (!SetTangoEx(get, imi, mode, 0))
		return 0;
	return 1;
}

int CDicSet::GetNext(tagDICGET *get, tagIMIGET *imi, tagHYOKIMODE &mode)
{
	return SetTangoEx(get, imi, mode, 0);
}

/* The words of the session come before the dictionary of the user. */
int CDicSet::GetKakari(tagDICGET *get, unsigned short no)
{
	if (tmpAuto && tmpAuto->GetKakari(get) && get->found == 1)
		return 1;
	if (!USER_FILE->GetKakari(get, no)) {
		error = files[DICSET_USER]->GetLastError();
		return 0;
	}
	return 1;
}

int CDicSet::GetAutoHinsi(tagDICGET *get)
{
	if (!tmpAuto) {
		get->found = 0;
		return 1;
	}
	tmpAuto->GetHinsi(get);
	return 1;
}

int CDicSet::GetAutoFirst(tagDICGET *get, tagIMIGET *imi, tagHYOKIMODE &mode)
{
	if (!tmpAuto) {
		get->found = 0;
		return 1;
	}
	get->found = tmpAuto->GetFirst(get, imi);
	return 1;
}

int CDicSet::GetAutoNext(tagDICGET *get, tagIMIGET *imi, tagHYOKIMODE &mode)
{
	if (!tmpAuto) {
		get->found = 0;
		return 1;
	}
	get->found = tmpAuto->GetNext(get, imi);
	return 1;
}

/* As GetFirst() and GetNext(), with the words that go together with the candidate (cat). */
int CDicSet::GetCatFirst(tagDICGET *get, tagIMIGET *imi, tagCATGET *cat, tagHYOKIMODE &mode)
{
	if (!GetCont(get->yomi, mode, 0))
		return 0;
	nextNo = 0;
	if (!SetTangoEx(get, imi, mode, cat))
		return 0;
	return 1;
}

int CDicSet::GetCatNext(tagDICGET *get, tagIMIGET *imi, tagCATGET *cat, tagHYOKIMODE &mode)
{
	return SetTangoEx(get, imi, mode, cat);
}

/* As GetCatFirst(), for the candidate that get->okuri says; get->found is 0 if there is none. */
int CDicSet::GetCatHyokiNo(tagDICGET *get, tagIMIGET *imi, tagCATGET *cat, tagHYOKIMODE &mode)
{
	unsigned short no;
	unsigned long n;

	get->found = 0;
	if (!GetCont(get->yomi, mode, 0))
		return 0;
	no = OKURI_NO(get->okuri);
	n = koho.GetIndex(no);
	if (n == -1)
		return 1;

	CTangoInfoEdit merged;
	CTangoInfoEdit *tango;

	if (koho.Get(n) & KOHO_SAME_NEXT) {
		if (!GetMergeTango(merged, n, 0))
			return 0;
		tango = &merged;
	} else {
		unsigned long dic = KOHO_DIC(no);

		tango = files[dic]->record.GetTangoInfoPtr(KOHO_TANGO(no));
	}
	tango->GetInfo(get, mode);
	if (tango->IsKugiriInfoExist()) {
		if (!SetCatGet(get->yomi, *tango, imi, cat, mode))
			return 0;
	} else {
		tango->GetInfo(imi, cat);
	}
	get->found = 1;
	return 1;
}

/* The candidate that get->okuri says, to learn from it: the files are opened for the learning. */
int CDicSet::GetByHyokiNo(tagDICGET *get, tagHYOKIMODE &mode)
{
	unsigned short no;
	unsigned long n;

	if (!learning) {
		SetDicOpenMode(FILE_READ | FILE_WRITE);
		if (!Open())
			return 0;
		learning = 1;
	}
	get->found = 0;
	if (!GetCont(get->yomi, mode, 0))
		return 0;
	no = OKURI_NO(get->okuri);
	n = koho.GetIndex(no);
	if (n == -1)
		return 1;

	CTangoInfoEdit merged;
	CTangoInfoEdit *tango;

	if (koho.Get(n) & KOHO_SAME_NEXT) {
		if (!GetMergeTango(merged, n, 0))
			return 0;
		tango = &merged;
	} else {
		unsigned long dic = KOHO_DIC(no);

		tango = files[dic]->record.GetTangoInfoPtr(KOHO_TANGO(no));
	}
	tango->GetInfo(get, mode);
	get->found = 1;
	return 1;
}

int CDicSet::GetCatProNoun(tagPRONOUN *pronoun)
{
	if (!files[DICSET_SYSTEM]->GetCatProNoun(pronoun)) {
		error = files[DICSET_SYSTEM]->GetLastError();
		return 0;
	}
	return 1;
}

int CDicSet::GetCatCancel(const unsigned short *key, const unsigned short *hyoki, unsigned char kind)
{
	return files[DICSET_USER]->GetCatCancel(key, hyoki, kind);
}

int CDicSet::ReviveCatCancel(const unsigned short *key, const unsigned short *hyoki, unsigned char kind)
{
	if (!learning) {
		if (!SetDicOpenMode(FILE_READ | FILE_WRITE))
			return 0;
		if (!Open())
			return 0;
		learning = 1;
	}
	files[DICSET_USER]->ReviveCatCancel(key, hyoki, kind);
	return 1;
}

int CDicSet::SetCatCancel(const unsigned short *key, const unsigned short *hyoki, unsigned char kind)
{
	if (!learning) {
		if (!SetDicOpenMode(FILE_READ | FILE_WRITE))
			return 0;
		if (!Open())
			return 0;
		learning = 1;
	}
	files[DICSET_USER]->SetCatCancel(key, hyoki, kind);
	return 1;
}

int CDicSet::SetCatCancelAll(const unsigned short *key, const unsigned short *hyoki)
{
	if (!learning) {
		if (!SetDicOpenMode(FILE_READ | FILE_WRITE))
			return 0;
		if (!Open())
			return 0;
		learning = 1;
	}
	files[DICSET_USER]->SetCatCancelAll(key, hyoki);
	return 1;
}

int CDicSet::GetRecCancel(tagRECOUT *rec)
{
	return files[DICSET_USER]->GetRecCancel(rec);
}

int CDicSet::ReviveRecCancel(tagRECOUT *rec)
{
	files[DICSET_USER]->ReviveRecCancel(rec);
	return 1;
}

void CDicSet::SetRecCancel(const tagRECOUT *rec, unsigned long write)
{
	files[DICSET_USER]->SetRecCancel(rec, write);
}

/* Loads the exceptions and, from the dictionary of the user, which of them are cancelled. */
int CDicSet::InitExc(tagEXCGET *get)
{
	unsigned char *cancel;

	except.LoadExceptData();
	cancel = USER_FILE->GetExcCancel();
	if (cancel)
		except.LoadExceptBuf(cancel);
	except.SearchInit(get);
	return 1;
}

int CDicSet::SearchExc(tagEXCGET *get)
{
	return except.Search(get);
}

int CDicSet::GetExc(tagEXCGET *get)
{
	return except.Get(get);
}

int CDicSet::GetExcCancel(tagEXCGET *get)
{
	return except.GetCancel(get);
}

int CDicSet::SetExcCancel(tagEXCGET *get)
{
	if (!learning) {
		if (!SetDicOpenMode(FILE_READ | FILE_WRITE))
			return 0;
		if (!Open())
			return 0;
		learning = 1;
	}
	USER_FILE->excChanged = 1;
	except.SetCancel(get);
	return 1;
}

/* The files are opened for the learning only by the first function that writes. */
int CDicSet::LrnStart(const tagDICGET *get)
{
	learning = 0;
	return 1;
}

int CDicSet::LrnEnd(const tagDICGET *get)
{
	if (learning) {
		learning = 0;
		if (!Close())
			return 0;
		koho.Init(); /* redundant as written */
	}
	return 1;
}

/*
 * The word that get->okuri says becomes the first candidate, with a new time. One of another file is copied to the
 * dictionary of the user, as a word that is only learnt.
 */
int CDicSet::LrnTango(const tagDICGET *get, tagHYOKIMODE &mode)
{
	unsigned short no;
	unsigned char narabi;

	if (!learning) {
		if (!SetDicOpenMode(FILE_READ | FILE_WRITE))
			return 0;
		if (!Open())
			return 0;
		learning = 1;
	}
	if (!GetCont(get->yomi, mode, 1))
		return 0;
	no = OKURI_NO(get->okuri);
	narabi = OKURI_NARABI(get->okuri);
	if (KOHO_DIC(no) == DICSET_USER) {
		if (mode.okuri == OKURI_ALL && narabi)
			files[DICSET_USER]->record.SetOkuriNarabi(KOHO_TANGO(no), narabi);
		if (!koho.Move(0, no)) /* NOTE: bug: error is not set; the same for SetLineupInfo() below */
			return 0;
		USER_FILE->ChgTimeInfo(KOHO_TANGO(no));
		if (!files[DICSET_USER]->record.SetLineupInfo(KOHO_TANGO(no), 0))
			return 0;
		if (!files[DICSET_USER]->WriteRecord(get->yomi)) {
			error = files[DICSET_USER]->GetLastError();
			return 0;
		}
	} else {
		CTangoInfoEdit tango;

		if (!GetAppendTango(tango, no, mode.okuri, narabi))
			return 0;
		if (!USER_FILE->AppendWord(get->yomi, tango, mode, 0)) {
			error = files[DICSET_USER]->GetLastError();
			return 0;
		}
	}
	return 1;
}

int CDicSet::LrnKakari(const tagDICGET *get, unsigned short no)
{
	if (!learning) {
		if (!SetDicOpenMode(FILE_READ | FILE_WRITE))
			return 0;
		if (!Open())
			return 0;
		learning = 1;
	}
	if (tmpAuto)
		tmpAuto->LrnKakari(get);
	if (!files[DICSET_USER]->LrnKakari(get, no)) {
		error = files[DICSET_USER]->GetLastError();
		return 0;
	}
	return 1;
}

/* After a word that the user registers: the files are open already. */
int CDicSet::LrnKakari(const tagTANGO *tango)
{
	if (tmpAuto)
		tmpAuto->LrnKakari(tango);
	if (!files[DICSET_USER]->LrnKakari(tango)) {
		error = files[DICSET_USER]->GetLastError();
		return 0;
	}
	return 1;
}

/*
 * The tangokan is kept in the record of the user. If he has none for the reading, one is made with the first word of
 * the first file that has it.
 */
int CDicSet::LrnTangokan(const tagDICGET *get, tagHYOKIMODE &mode)
{
	unsigned long i;
	int found;

	if (tmpAuto)
		tmpAuto->LrnTangokan(get);
	if (!learning) {
		if (!SetDicOpenMode(FILE_READ | FILE_WRITE))
			return 0;
		if (!Open())
			return 0;
		learning = 1;
	}
	if (!GetCont(get->yomi, mode, 1))
		return 0;
	found = 0;
	for (i = 0; i < DICSET_FILE_KOSU; i++) {
		if (exist[i]) {
			found = 1;
			break;
		}
	}
	if (!found)
		return 1;
	if (exist[DICSET_USER]) {
		files[DICSET_USER]->record.SetTangokan(get->tangokan);
		if (!files[DICSET_USER]->WriteRecord(get->yomi)) {
			error = files[DICSET_USER]->GetLastError();
			return 0;
		}
	} else {
		CTangoInfoEdit tango;
		unsigned short no = (unsigned short)KOHO_NO(i, 0);

		if (!GetAppendTango(tango, no, 0, 0))
			return 0;
		if (!USER_FILE->AppendWord(get->yomi, tango, mode, get->tangokan | DICFILE_KEEP_TIME)) {
			error = files[DICSET_USER]->GetLastError();
			return 0;
		}
	}
	return 1;
}

/*
 * For a word of the session that the user has taken: it goes to his dictionary, or stays in the session with a new
 * time. With AUTOAPPEND_NONE it is only deleted from the session.
 */
int CDicSet::LrnAutoTangoReal(tagDICGET *get, tagHYOKIMODE &mode, unsigned long to)
{
	tagDICGET found;
	unsigned char yomi[DIC_YOMI_SIZE];
	unsigned short hyoki[DIC_HYOKI_SIZE];
	unsigned char hinsi[HINSI_ANL_SIZE];
	tagKGRINF info;
	tagKGRINF *kugiri;

	if (!learning) {
		if (!SetDicOpenMode(FILE_READ | FILE_WRITE))
			return 0;
		if (!Open())
			return 0;
		learning = 1;
	}
	dStrCopy(yomi, get->yomi);
	dWStrCopy(hyoki, get->hyoki);
	found.yomi = yomi;
	found.hyoki = hyoki;
	found.kakari = get->kakari;
	found.hinsi = hinsi;
	found.okuri = get->okuri;
	kugiri = 0;
	if (tmpAuto) {
		dZeroMemory(&info, sizeof(info));
		if (!tmpAuto->GetByHyokiNo(&found, &info))
			return 1;
		if (info.yomiLen2)
			kugiri = &info;
		tmpAuto->DeleteTangoAuto(get);
	}
	switch (to) {
	case AUTOAPPEND_NONE:
	default:
		return 1;
	case AUTOAPPEND_USER:
	case AUTOAPPEND_TMP_USER:
		tagTANGO tango;

		tango.yomi = get->yomi;
		tango.hyoki = get->hyoki;
		tango.hinsi = GetHinsiNo(get->kakari);
		tango.kind = TANGO_KIND_AUTO(GetAutoKind(get->kakari));
		return AppendWord(&tango, mode, 0, get->kakari, kugiri);
	case AUTOAPPEND_TMP:
		if (!tmpAuto)
			return 1;
		USER_FILE->IncTimeInfo(get->timeInfo);
		return tmpAuto->LrnTangoAuto(get, kugiri);
	}
}

/*
 * Registers a word that the engine has made. With AUTOAPPEND_TMP_USER it goes to the session the first time and to the
 * dictionary of the user the second one. A reading or a written form that is not good is not an error.
 */
int CDicSet::AppendWordAuto(tagDICGET *get, tagHYOKIMODE &mode, unsigned long to, const tagKGRINF *kugiri)
{
	int deleted;
	tagTANGO tango;

	if (!learning) {
		if (!SetDicOpenMode(FILE_READ | FILE_WRITE))
			return 0;
		if (!Open())
			return 0;
		learning = 1;
	}
	if (!CheckKey(get->yomi, error))
		return 1;
	if (!CheckWord(get->hyoki, error))
		return 1;
	switch (to) {
	case AUTOAPPEND_NONE:
		return 1;
	case AUTOAPPEND_TMP:
		if (!tmpAuto)
			return 1;
		else
			tmpAuto->DeleteTangoAuto(get);
		USER_FILE->IncTimeInfo(get->timeInfo);
		return tmpAuto->LrnTangoAuto(get, kugiri);
	case AUTOAPPEND_TMP_USER:
		if (!tmpAuto) {
			return 1;
			deleted = 0; /* redundant as written */
		} else {
			deleted = tmpAuto->DeleteTangoAuto(get);
		}
		if (!deleted) {
			USER_FILE->IncTimeInfo(get->timeInfo);
			return tmpAuto->LrnTangoAuto(get, kugiri);
		}
		/* fallthrough */
	case AUTOAPPEND_USER:
		tango.yomi = get->yomi;
		tango.hyoki = get->hyoki;
		tango.hinsi = GetHinsiNo(get->kakari);
		tango.kind = TANGO_KIND_AUTO(GetAutoKind(get->kakari));
		return AppendWord(&tango, mode, 0, get->kakari, kugiri);
	}
	return 1;
}

/*
 * Learns that the word tgt[1] goes together with the one before or after it. Only a word of the dictionary of the user
 * can keep this, so another one is copied there first.
 */
int CDicSet::LrnCat(const tagGAKTGT *tgt, const tagGAKINF *inf, tagHYOKIMODE &mode)
{
	unsigned char yomi[DIC_YOMI_SIZE];
	unsigned long len;
	unsigned short no;
	unsigned short tangoNo;
	unsigned char narabi;
	unsigned long n;

	if (!learning) {
		if (!SetDicOpenMode(FILE_READ | FILE_WRITE))
			return 0;
		if (!Open())
			return 0;
		learning = 1;
	}
	len = tgt[1].yomiLen - tgt[1].fuzoLen;
	dZeroMemory(yomi, sizeof(yomi));
	dCopyMemory(yomi, tgt[1].yomi, len);
	if (!GetCont(yomi, mode, 1))
		return 0;
	no = koho.GetLrnTgt(OKURI_NO((unsigned short)tgt[1].hyokiNo)) & KOHO_NO_MASK;
	tangoNo = KOHO_TANGO(no);
	narabi = OKURI_NARABI((unsigned short)tgt[1].hyokiNo);
	if (exist[DICSET_USER] && KOHO_DIC(no) == DICSET_USER) {
		n = koho.GetIndex(no);
		if (n == -1)
			return 0;

		CTangoInfoEdit tango;

		if (!GetMergeTango(tango, n, 1))
			return 0;
		if (!tango.LrnCat(tgt, inf)) {
			error = tango.GetLastError();
			return 0;
		}
		if (!files[DICSET_USER]->record.SetTangoInfo(tango, tangoNo)) {
			error = files[DICSET_USER]->record.GetLastError();
			return 0;
		}
		if (!files[DICSET_USER]->WriteRecord(yomi)) /* NOTE: bug: error is not set */
			return 0;
	} else {
		CTangoInfoEdit tango;

		n = koho.GetIndex(no);
		if (n == -1)
			return 0;
		if (!GetAppendTango(tango, no, mode.okuri, narabi))
			return 0;
		if (!tango.LrnCat(tgt, inf)) {
			error = tango.GetLastError();
			return 0;
		}
		if (!USER_FILE->AppendWord(yomi, tango, mode, 0)) {
			error = files[DICSET_USER]->GetLastError();
			return 0;
		}
	}
	return 1;
}

int CDicSet::GetCmntDataFirst(tagDICGET *get, tagCMNTGET *cmnt, tagHYOKIMODE &mode, int search)
{
	int ret;

	if (search) {
		ret = GetCont(get->yomi, mode, 0);
		if (!ret)
			return 0;
	}
	cmntPos = 0;
	return SetTangoCmnt(get, cmnt, mode);
}

int CDicSet::GetCmntDataNext(tagDICGET *get, tagCMNTGET *cmnt, tagHYOKIMODE &mode)
{
	return SetTangoCmnt(get, cmnt, mode);
}

/*
 * If the word is there already it becomes the first candidate, in the dictionary of the user, and error is
 * ATOKERR_WORD_EXISTS. The result is then 0 only if a user registers a word that he could see before: not deleted, not
 * invisible and not only learnt.
 */
int CDicSet::AppendWord(const tagTANGO *tango, tagHYOKIMODE &mode, unsigned long tangokan, const unsigned char *hinsi,
    const tagKGRINF *kugiri)
{
	int found;
	unsigned long i;

	if (!CheckKey(tango->yomi, error))
		return 0;
	if (!CheckWord(tango->hyoki, error))
		return 0;
	if (!GetCont(tango->yomi, mode, 1))
		return 0;
	found = 0;
	for (i = 0; i < DICSET_FILE_KOSU; i++) {
		if (exist[i])
			found = 1;
	}

	CTangoInfoEdit edit;

	edit.SetTangoInfo(tango);
	if (hinsi)
		edit.SetHinsiAnl(hinsi);
	if (!found) {
		if (kugiri && kugiri->yomiLen2)
			edit.SetKugiriInfo(kugiri);
		if (!USER_FILE->AppendWord(tango->yomi, edit, mode, 0)) {
			error = files[DICSET_USER]->GetLastError();
			return 0;
		}
		return 1;
	}

	unsigned short no;
	unsigned short dic;
	unsigned long n = 0;
	int invisible;

	found = 0;
	if (SearchSameTango(tango, mode, n, 1)) {
		no = koho.Get(n);
		dic = KOHO_DIC(no);
		if (!files[dic]->record.IsInvisible(KOHO_TANGO(no)))
			found = 1;
	}
	invisible = 0;
	no = KOHO_NO(DICSET_SYSTEM, 0);
	if (SearchSameTango(tango->yomi, edit, mode, no, 1) != -1 || found) {
		if (found)
			no = koho.Get(n);
		else
			no = koho.GetLrnTgt(no);
		dic = KOHO_DIC(no);
		n = koho.GetIndex(no & KOHO_NO_MASK);

		int deleted = (no & KOHO_DELETED) != 0;
		int learnt = files[dic]->record.IsLrnTango(KOHO_TANGO(no)) && !(koho.Get(n) & KOHO_SAME_NEXT);

		if (dic == DICSET_USER) {
			invisible = files[DICSET_USER]->record.IsInvisible(KOHO_TANGO(no));
			if (invisible)
				files[DICSET_USER]->record.SetVisible(KOHO_TANGO(no));
			if (deleted) {
				/* The equal words that the user has come back together. */
				unsigned short same = no;

				while (KOHO_DIC(same) == DICSET_USER) {
					files[DICSET_USER]->record.SetUndelete(KOHO_TANGO(same));
					if (!(same & KOHO_SAME_NEXT))
						break;
					same = koho.Get(n + 1);
					n++;
				}
			}
			if (!files[DICSET_USER]->record.SetLineupInfo(KOHO_TANGO(no), 0)) {
				error = files[DICSET_USER]->record.GetLastError();
				return 0;
			}
			USER_FILE->ChgTimeInfo(KOHO_TANGO(no));
			if (deleted || invisible)
				files[DICSET_USER]->record.ChgTangoKind(KOHO_TANGO(no), tango->kind);
			if (learnt)
				files[DICSET_USER]->record.SetLrnToAppend(KOHO_TANGO(no), tango->kind);
		} else {
			if (files[DICSET_USER]->record.GetTangoInfoCtr() >= CONT_TANGO_MAX) {
				error = ATOKERR_RECORD_FULL;
				return 0;
			}
			edit.Init();
			if (!GetAppendTango(edit, no, 0, 0))
				return 0;
			invisible = edit.IsInvisible();
			if (invisible) {
				edit.SetVisible();
				edit.ChgTangoKind(tango->kind);
			}
			if (kugiri && kugiri->yomiLen2)
				edit.SetKugiriInfo(kugiri);
			if (!files[DICSET_USER]->record.SetTangoInfo(edit)) {
				error = files[DICSET_USER]->record.GetLastError();
				return 0;
			}
			if (!files[DICSET_USER]->record.SetLineupInfo(files[DICSET_USER]->record.GetTangoInfoCtr() - 1,
			        0)) {
				error = files[DICSET_USER]->record.GetLastError();
				return 0;
			}
			USER_FILE->ChgTimeInfo(files[DICSET_USER]->record.GetTangoInfoCtr() - 1);
		}
		files[DICSET_USER]->record.SetTangokan(tangokan);
		if (!files[DICSET_USER]->WriteRecord(tango->yomi)) /* NOTE: bug: error is not set */
			return 0;
		error = ATOKERR_WORD_EXISTS;
		return hinsi || deleted || invisible || learnt ? 1 : 0;
	} else {
		if (kugiri && kugiri->yomiLen2)
			edit.SetKugiriInfo(kugiri);
		if (!USER_FILE->AppendWord(tango->yomi, edit, mode, tangokan)) {
			error = files[DICSET_USER]->GetLastError();
			return 0;
		}
		return 1;
	}
}

/*
 * Deletes the word from the session and from the dictionary of the user, where it stays with a mark. One of another
 * file is copied there and gets the mark too: this hides it. If the word has more parts of speech only the one of
 * tango goes.
 */
int CDicSet::DeleteWord(const tagTANGO *tango, tagHYOKIMODE &mode)
{
	int tmpDeleted;
	int found;
	unsigned long i;

	tmpDeleted = 0;
	if (tmpAuto)
		tmpDeleted = tmpAuto->DeleteWord(tango);
	if (!GetCont(tango->yomi, mode, 1))
		return 0;
	found = 0;
	for (i = 0; i < DICSET_FILE_KOSU; i++) {
		if (exist[i])
			found = 1;
	}
	if (!found) {
		if (tmpDeleted) {
			return 1;
		} else {
			error = ATOKERR_WORD_NOT_FOUND;
			return 0;
		}
	}

	CTangoInfoEdit edit;
	int deleted = 0;
	unsigned short no;
	unsigned short tangoNo;
	unsigned long dic;
	unsigned long hinsiCtr;
	unsigned long kosu = koho.GetInfoCtr();

	for (i = 0; i < kosu;) {
		if (koho.IsDeleted(i)) {
			i = koho.GetNextIndex(i);
			continue;
		}
		no = koho.Get(i);
		dic = KOHO_DIC(no);
		tangoNo = KOHO_TANGO(no);
		if (!files[dic]->record.IsSameTango(tango, mode, tangoNo)) {
			i = koho.GetNextIndex(i);
			continue;
		}
		if (dic == DICSET_USER) {
			if (tango->hinsi != TANGO_HINSI_ALL) {
				hinsiCtr = files[DICSET_USER]->record.GetHinsiCtr(tangoNo, 0);
				if (hinsiCtr > 1)
					files[DICSET_USER]->record.SetDelHinsi(tangoNo, tango->hinsi);
				else
					files[DICSET_USER]->record.SetDelete(tangoNo);
			} else {
				files[DICSET_USER]->record.SetDelete(tangoNo);
			}
		} else {
			/* NOTE: bug: edit is not emptied: a second word keeps the flags of the first. */
			if (!GetAppendTango(edit, no, 0, 0))
				return 0;
			no = files[DICSET_USER]->record.GetTangoInfoCtr();
			if (no >= CONT_TANGO_MAX) {
				error = ATOKERR_RECORD_FULL;
				return 0;
			}
			if (!files[DICSET_USER]->record.SetTangoInfo(edit)) {
				error = files[DICSET_USER]->record.GetLastError();
				return 0;
			}
			if (!files[DICSET_USER]->record.SetLineupInfo(no, no)) {
				error = files[DICSET_USER]->record.GetLastError();
				return 0;
			}
			if (tango->hinsi != TANGO_HINSI_ALL) {
				hinsiCtr = edit.GetHinsiCtr(0);
				if (hinsiCtr > 1)
					files[DICSET_USER]->record.SetDelHinsi(no, tango->hinsi);
				else
					files[DICSET_USER]->record.SetDelete(no);
			} else {
				files[DICSET_USER]->record.SetDelete(no);
			}
		}
		deleted = 1;
		i = koho.GetNextIndex(i);
	}
	if (!deleted) {
		if (tmpDeleted) {
			return 1;
		} else {
			error = ATOKERR_WORD_NOT_FOUND;
			return 0;
		}
	}
	if (!files[DICSET_USER]->WriteRecord(tango->yomi)) {
		error = files[DICSET_USER]->GetLastError();
		return 0;
	}
	return 1;
}

/*
 * With another reading it registers the new word and deletes the old one. With the same reading the new word must not
 * be there, unless only the kind changes or it was invisible.
 */
int CDicSet::ChangeWord(const tagTANGO *from, const tagTANGO *to, tagHYOKIMODE &mode)
{
	CCmntInfo cmnt;

	if (!GetCmntInfo(from, cmnt, mode))
		return 0;
	cmnt.CheckAndDeleteCmntInfo(to->hinsi); /* NOTE: bug: not from->hinsi: a new part of speech loses them */
	if (dStrCompare(from->yomi, to->yomi) != 0) {
		if (!AppendWord(to, mode, 0, 0, 0))
			return 0;
		if (cmnt.GetCmntCtr()) {
			if (!SetCmntInfo(to, cmnt, mode))
				return 0;
		}
		if (!DeleteWord(from, mode))
			return 0;
		return 1;
	} else {
		int wordChanged = 0;
		int kindChanged = 0;
		int found;
		unsigned long i;

		if (!GetCont(from->yomi, mode, 1))
			return 0;
		found = 0;
		for (i = 0; i < DICSET_FILE_KOSU; i++) {
			if (exist[i])
				found = 1;
		}
		if (!found) {
			error = ATOKERR_WORD_NOT_FOUND;
			return 0;
		}
		if (dWStrCompare(from->hyoki, to->hyoki) != 0 || from->hinsi != to->hinsi) {
			wordChanged = 1;
		} else {
			if (from->kind == to->kind) {
				error = ATOKERR_WORD_EXISTS;
				return 0;
			}
			kindChanged = 1;
		}

		unsigned long n = 0;

		if (SearchSameTango(to, mode, n, 1)) {
			unsigned short no = koho.Get(n);
			unsigned long dic = KOHO_DIC(no);
			int invisible = files[dic]->record.IsInvisible(KOHO_TANGO(no));
			int multi = files[dic]->record.GetHinsiCtr(KOHO_TANGO(no), 0) > 1;

			if (wordChanged) {
				if (!invisible) {
					error = ATOKERR_WORD_EXISTS;
					return 0;
				}
			} else {
				unsigned long kind = files[dic]->record.GetTangoKind(KOHO_TANGO(no));

				if (!invisible && kind == to->kind) {
					error = ATOKERR_WORD_EXISTS;
					return 0;
				}
			}
			if (dic == DICSET_USER) {
				if (invisible)
					files[DICSET_USER]->record.SetVisible(KOHO_TANGO(no));
				if (multi) {
					/* Only this part of speech changes: it becomes a word of its own. */
					if (files[DICSET_USER]->record.GetTangoInfoCtr() >= CONT_TANGO_MAX) {
						error = ATOKERR_RECORD_FULL;
						return 0;
					}

					CTangoInfoEdit edit;

					edit.SetTangoInfo(to);
					if (cmnt.GetCmntCtr())
						edit.SetCmntInfo(cmnt);
					if (!files[DICSET_USER]->record.SetTangoInfo(edit)) {
						error = files[DICSET_USER]->record.GetLastError();
						return 0;
					}
					if (!files[DICSET_USER]->record.SetLineupInfo(
					        files[DICSET_USER]->record.GetTangoInfoCtr() - 1, 0)) {
						error = files[DICSET_USER]->record.GetLastError();
						return 0;
					}
					USER_FILE->ChgTimeInfo(files[DICSET_USER]->record.GetTangoInfoCtr() - 1);
					files[DICSET_USER]->record.SetDelHinsi(KOHO_TANGO(no), to->hinsi);
				} else {
					files[DICSET_USER]->record.ChgTangoKind(KOHO_TANGO(no), to->kind);
					USER_FILE->ChgTimeInfo(KOHO_TANGO(no));
				}
			} else {
				if (files[DICSET_USER]->record.GetTangoInfoCtr() >= CONT_TANGO_MAX) {
					error = ATOKERR_RECORD_FULL;
					return 0;
				}

				CTangoInfoEdit edit;

				if (!GetAppendTango(edit, no, 0, 0))
					return 0;
				if (invisible)
					edit.SetVisible();
				edit.ChgTangoKind(to->kind);
				if (cmnt.GetCmntCtr())
					edit.SetCmntInfo(cmnt);
				if (!files[DICSET_USER]->record.SetTangoInfo(edit)) {
					error = files[DICSET_USER]->record.GetLastError();
					return 0;
				}
				if (!files[DICSET_USER]->record.SetLineupInfo(
				        files[DICSET_USER]->record.GetTangoInfoCtr() - 1, 0)) {
					error = files[DICSET_USER]->record.GetLastError();
					return 0;
				}
				USER_FILE->ChgTimeInfo(files[DICSET_USER]->record.GetTangoInfoCtr() - 1);
			}
			if (!files[DICSET_USER]->WriteRecord(to->yomi)) {
				error = files[DICSET_USER]->GetLastError();
				return 0;
			}
			if (kindChanged)
				return 1;
		} else {
			CTangoInfoEdit edit;

			edit.SetTangoInfo(to);
			if (cmnt.GetCmntCtr())
				edit.SetCmntInfo(cmnt);
			if (!USER_FILE->AppendWord(to->yomi, edit, mode, 0)) {
				error = files[DICSET_USER]->GetLastError();
				return 0;
			}
		}
		return DeleteWord(from, mode);
	}
}

/* kosu: how many marks hinsiTbl has; it is only set if the word is there. */
int CDicSet::SearchWord(const tagTANGO *tango, unsigned char *hinsiTbl, unsigned long *kosu, tagHYOKIMODE &mode,
    int &result)
{
	if (!GetCont(tango->yomi, mode, 0))
		return 0;
	if (!exist[DICSET_SYSTEM] && !exist[DICSET_USER] && !exist[DICSET_ASSIST] && !exist[DICSET_ASSIST + 1]
	    && !exist[DICSET_ASSIST + 2] && !exist[DICSET_ASSIST + 3]) {
		result = SEARCHWORD_NO_YOMI;
		return 1;
	}

	CTangoInfoEdit merged;
	CTangoInfoEdit *edit;
	unsigned short no;
	unsigned short dic;
	unsigned long hinsiCtr;
	unsigned long i;
	unsigned long okuri;
	unsigned long hinsi;
	unsigned long kind;
	int sameHyoki = 0;
	int otherKind = 0;
	unsigned short hyoki[DIC_HYOKI_SIZE];
	unsigned long kohoKosu = koho.GetInfoCtr();
	unsigned long n;

	for (n = 0; n < kohoKosu; n = koho.GetNextIndex(n)) {
		no = koho.Get(n);
		if (no & KOHO_DELETED) {
			continue;
		} else if (no & KOHO_SAME_NEXT) {
			if (!GetMergeTango(merged, n, 0))
				return 0;
			edit = &merged;
		} else {
			dic = KOHO_DIC(no);
			edit = files[dic]->record.GetTangoInfoPtr(KOHO_TANGO(no));
		}
		edit->GetHyoki(tango->yomi, hyoki, mode, okuri); /* NOTE: bug: okuri has no value for OKURI_ANY */
		if (dWStrCompare(tango->hyoki, hyoki) != 0)
			continue;
		sameHyoki = 1;
		hinsiCtr = edit->GetHinsiCtr(1);
		if (tango->hinsi == TANGO_HINSI_ALL) {
			for (i = 0; i < hinsiCtr; i++) {
				hinsi = edit->GetHinsiNo(i, 1);
				if (hinsi) {
					kind = edit->GetTangoKind();
					if (kind & tango->kind)
						*(hinsiTbl + hinsi - 1) = 1;
					else
						otherKind = 1;
				}
			}
		} else {
			for (i = 0; i < hinsiCtr; i++) {
				hinsi = edit->GetHinsiNo(i, 1);
				if (hinsi == tango->hinsi) {
					kind = edit->GetTangoKind();
					if (kind & tango->kind) {
						*(hinsiTbl + hinsi - 1) = 1;
						*kosu = 1;
						result = SEARCHWORD_OK;
					} else {
						result = SEARCHWORD_NO_KIND;
					}
					return 1;
				}
			}
		}
	}
	if (tango->hinsi == TANGO_HINSI_ALL) {
		for (i = 0, hinsiCtr = 0; i < HINSI_KOSU; i++) {
			if (hinsiTbl[i])
				hinsiCtr++;
		}
		if (hinsiCtr) {
			*kosu = hinsiCtr;
			result = SEARCHWORD_OK;
		} else if (otherKind) {
			result = SEARCHWORD_NO_KIND;
		} else if (sameHyoki) {
			result = SEARCHWORD_NO_HINSI;
		} else {
			result = SEARCHWORD_NO_HYOKI;
		}
	} else if (sameHyoki) {
		result = SEARCHWORD_NO_HINSI;
	} else {
		result = SEARCHWORD_NO_HYOKI;
	}
	return 1;
}

/* Works on one block of the file of the user; the caller goes on with *next while there is more. */
int CDicSet::GabCollect(unsigned long no, unsigned long *next, int &more)
{
	if (!files[DICSET_USER]) {
		error = ATOKERR_NO_DIC_NAME;
		return 0;
	}
	if (!files[DICSET_USER]->GabCollect(no, next, more)) {
		error = files[DICSET_USER]->GetLastError();
		return 0;
	}
	return 1;
}

/* As GabCollect(), but divides one block that is too large. */
int CDicSet::ExtendBlock(unsigned long start, unsigned long *next, unsigned long *percent, int &more)
{
	if (!files[DICSET_USER]) {
		error = ATOKERR_NO_DIC_NAME;
		return 0;
	}
	if (!files[DICSET_USER]->ExtendBlock(start, next, percent, more)) {
		error = files[DICSET_USER]->GetLastError();
		return 0;
	}
	return 1;
}

/*
 * A word of another file is copied to the dictionary of the user, that keeps the comments. A word that is not found is
 * looked for once more with any okurigana.
 */
int CDicSet::AppendCmnt(const tagTANGO *tango, const tagCMNTPAC *cmnt, tagHYOKIMODE &mode)
{
	unsigned long i;
	int found;
	unsigned long n;
	tagHYOKIMODE searchMode;
	int retried;
	unsigned short no;
	unsigned short dic;

	if (!GetCont(tango->yomi, mode, 1))
		return 0;
	found = 0;
	for (i = 0; i < DICSET_FILE_KOSU; i++) {
		if (exist[i])
			found = 1;
	}
	if (!found) {
		error = ATOKERR_WORD_NOT_FOUND;
		return 0;
	}
	n = 0;
	retried = 0;
	dCopyMemory(&searchMode, &mode, sizeof(searchMode));
	do {
		if (SearchSameTango(tango, searchMode, n, 1)) {
			no = koho.Get(n);
			dic = KOHO_DIC(no);
			if (dic == DICSET_USER) {
				/* NOTE: bug: no break after it: the comment is added again, which fails. */
				if (!files[DICSET_USER]->AppendCmnt(tango, cmnt, searchMode)) {
					error = files[DICSET_USER]->GetLastError();
					return 0;
				}
			} else {
				CTangoInfoEdit edit;
				unsigned long hinsi;

				if (!GetAppendTango(edit, no, 0, 0))
					return 0;
				no = files[DICSET_USER]->record.GetTangoInfoCtr();
				if (no >= CONT_TANGO_MAX) {
					error = ATOKERR_RECORD_FULL;
					return 0;
				}
				/* With one part of speech the comment is for all of them. */
				hinsi = 0;
				if (edit.GetHinsiCtr(1) > 1)
					hinsi = tango->hinsi;
				if (!edit.SetCmntInfo(cmnt, hinsi)) {
					error = edit.GetLastError();
					return 0;
				}
				if (!files[DICSET_USER]->record.SetTangoInfo(edit)) {
					error = files[DICSET_USER]->record.GetLastError();
					return 0;
				}
				if (!files[DICSET_USER]->record.SetLineupInfo(no, no)) {
					error = files[DICSET_USER]->record.GetLastError();
					return 0;
				}
				if (!files[DICSET_USER]->WriteRecord(tango->yomi)) {
					error = files[DICSET_USER]->GetLastError();
					return 0;
				}
				break;
			}
		} else {
			if (!retried) {
				retried = 1;
				n = 0;
				searchMode.okuri = OKURI_ALL;
				continue;
			} else {
				error = ATOKERR_WORD_NOT_FOUND;
				return 0;
			}
		}
	} while (1);
	return 1;
}

/* error is ATOKERR_NOT_USER_CMNT if only another file can have the comment: those cannot be deleted. */
int CDicSet::DeleteCmnt(const tagTANGO *tango, const tagCMNTPAC *cmnt, tagHYOKIMODE &mode)
{
	unsigned long i;
	int found;
	unsigned long n;
	int retried;
	tagHYOKIMODE searchMode;
	unsigned short no;
	unsigned short dic;

	if (!GetCont(tango->yomi, mode, 1))
		return 0;
	found = 0;
	for (i = 0; i < DICSET_FILE_KOSU; i++) {
		if (exist[i])
			found = 1;
	}
	if (!found) {
		error = ATOKERR_WORD_NOT_FOUND;
		return 0;
	}
	n = 0;
	retried = 0;
	dCopyMemory(&searchMode, &mode, sizeof(searchMode));
	do {
		if (SearchSameTango(tango, searchMode, n, 1)) {
			no = koho.Get(n);
			dic = KOHO_DIC(no);
			no = KOHO_TANGO(no); /* redundant as written */
			if (dic == DICSET_USER) {
				if (!files[DICSET_USER]->DeleteCmnt(tango, cmnt, searchMode)) {
					error = files[DICSET_USER]->GetLastError();
					if (error == ATOKERR_WORD_NOT_FOUND) {
						for (i = 0; i < DICSET_OTHER_KOSU; i++) {
							if (exist[i]) {
								no = 0;
								if (files[i]->record.IsSameTangoExist(tango, mode, no,
								        1)) {
									error = ATOKERR_NOT_USER_CMNT;
									return 0;
								}
							}
						}
					}
					return 0;
				}
				break;
			} else {
				error = ATOKERR_NOT_USER_CMNT;
				return 0;
			}
		} else {
			if (!retried) {
				retried = 1;
				n = 0;
				searchMode.okuri = OKURI_ALL;
				continue;
			} else {
				error = ATOKERR_WORD_NOT_FOUND;
				return 0;
			}
		}
	} while (1);
	return 1;
}

int CDicSet::MergeCmnt(const tagTANGO *tango, const tagCMNTPAC *cmnt, tagHYOKIMODE &mode)
{
	if (!files[DICSET_USER]->MergeCmnt(tango, cmnt, mode)) {
		error = files[DICSET_USER]->GetLastError();
		return 0;
	}
	return 1;
}

/* Without a first comment it fails with ATOKERR_WORD_NOT_FOUND, also if the word is there. */
int CDicSet::GetCmnt(const tagTANGO *tango, unsigned long next, tagCMNTPAC *cmnt, tagHYOKIMODE &mode, int &end)
{
	unsigned short no;
	unsigned short dic;
	unsigned long hinsiCtr;
	unsigned long i;
	unsigned long hinsi;

	koho.Init();
	if (!GetCont(tango->yomi, mode, 0))
		return 0;

	unsigned long okuri = 0;
	unsigned short hyoki[DIC_HYOKI_SIZE];
	CTangoInfoEdit merged;
	CTangoInfoEdit *edit;
	unsigned long kosu = koho.GetInfoCtr();
	unsigned long n;

	for (n = 0; n < kosu;) {
		no = koho.Get(n);
		if (no & KOHO_DELETED) {
			n = koho.GetNextIndex(n);
			continue;
		} else if (no & KOHO_SAME_NEXT) {
			if (!GetMergeTango(merged, n, 0))
				return 0;
			edit = &merged;
		} else {
			dic = KOHO_DIC(no);
			edit = files[dic]->record.GetTangoInfoPtr(KOHO_TANGO(no));
		}
		/* NOTE: bug: with OKURI_ANY a word is compared in the form of the one before. */
		edit->GetHyoki(tango->yomi, hyoki, mode, okuri);
		if (dWStrCompare(tango->hyoki, hyoki) != 0) {
			n = koho.GetNextIndex(n);
			continue;
		}
		hinsiCtr = edit->GetHinsiCtr(1);
		for (i = 0; i < hinsiCtr; i++) {
			hinsi = edit->GetHinsiNo(i, 1);
			if (hinsi == tango->hinsi) {
				if (!next)
					cmntPos = 0;
				if (hinsiCtr == 1)
					hinsi = 0; /* all its comments */
				if (edit->GetCmntInfo(cmnt, hinsi, cmntPos, end) && !end)
					return 1;
				break;
			}
		}
		n = koho.GetNextIndex(n);
	}
	if (next == 1) {
		end = 1;
		return 1;
	} else {
		error = ATOKERR_WORD_NOT_FOUND;
		return 0;
	}
}

int CDicSet::Search(tagSRCHPAC *search, tagTANGO *tango, tagKGRINF *kugiri, unsigned long &flags, unsigned long *count,
    unsigned long *percent, tagHYOKIMODE &mode, int &result)
{
	if (search->mode == SRCH_START) {
		if (!list) {
			list = new CDicSetList;
			if (!list) {
				error = ATOKERR_NO_MEMORY;
				return 0;
			}
		}
		list->Init(*this);
		if (!list->GetListStart(*this, search, tango, flags, count, percent, mode, result, kugiri, 0)) {
			error = list->GetLastError(); /* NOTE: bug: the list never sets it; the same below */
			return 0;
		}
	} else if (search->mode != SRCH_SAME_YOMI) {
		if (!list->GetList(*this, search, tango, flags, count, percent, mode, result, kugiri, 0)) {
			error = list->GetLastError();
			return 0;
		}
	} else {
		if (!list->GetListOnly(*this, tango, flags, percent, result, kugiri, 0)) {
			error = list->GetLastError();
			return 0;
		}
	}
	if (result != SRCHRES_END)
		*percent = list->GetPercent(*this);
	return 1;
}

/* One of the two words keeps the pair: GetKeyTango() may exchange key and target, with their masks. */
int CDicSet::AppendUserKyoki(tagTANGO *key, tagTANGO *target, unsigned char *frontMask, unsigned char *backMask,
    int merge, tagHYOKIMODE &mode)
{
	unsigned long i;
	int found;

	CCatInfo::GetKeyTango(&key, &target, frontMask, backMask);
	if (!GetCont(key->yomi, mode, 1))
		return 0;
	found = 0;
	for (i = 0; i < DICSET_FILE_KOSU; i++) {
		if (exist[i])
			found = 1;
	}
	if (!found) {
		error = ATOKERR_WORD_NOT_FOUND;
		return 0;
	}

	unsigned long n = 0;
	unsigned short no;
	unsigned short dic;

	if (SearchSameTango(key, mode, n, 1)) {
		no = koho.Get(n);
		dic = KOHO_DIC(no);
		if (dic == DICSET_USER) {
			if (!files[DICSET_USER]->AppendUserKyoki(key, target, frontMask, backMask, merge, mode)) {
				error = files[DICSET_USER]->GetLastError();
				return 0;
			}
		} else {
			CTangoInfoEdit edit;

			if (!GetAppendTango(edit, no, 0, 0))
				return 0;
			no = files[DICSET_USER]->record.GetTangoInfoCtr();
			if (no >= CONT_TANGO_MAX) {
				error = ATOKERR_RECORD_FULL;
				return 0;
			}
			if (!edit.AppendCat(key, target, frontMask, backMask, 0)) {
				error = edit.GetLastError();
				return 0;
			}
			if (!files[DICSET_USER]->record.SetTangoInfo(edit)) {
				error = files[DICSET_USER]->record.GetLastError();
				return 0;
			}
			if (!files[DICSET_USER]->record.SetLineupInfo(no, no)) {
				error = files[DICSET_USER]->record.GetLastError();
				return 0;
			}
			if (!files[DICSET_USER]->WriteRecord(key->yomi)) {
				error = files[DICSET_USER]->GetLastError();
				return 0;
			}
		}
		return 1;
	} else {
		error = ATOKERR_WORD_NOT_FOUND;
		return 0;
	}
}

int CDicSet::DeleteUserKyoki(tagTANGO *key, tagTANGO *target, unsigned char *frontMask, unsigned char *backMask,
    tagHYOKIMODE &mode)
{
	if (!files[DICSET_USER]->DeleteUserKyoki(key, target, frontMask, backMask, mode)) {
		error = files[DICSET_USER]->GetLastError();
		return 0;
	}
	return 1;
}

/* The next pair of words that the user has registered (catNo): the words that have none are passed over. */
int CDicSet::SearchUserKyoki(tagSRCHPAC *search, tagTANGO *key, tagTANGO *target, unsigned long *percent,
    unsigned char *frontMask, unsigned char *backMask, tagHYOKIMODE &mode, int &result)
{
	unsigned long flags;
	unsigned long count;
	tagCATGET cat;
	unsigned char catBuf[CAT_MAX_SIZE];

	cat.buf = catBuf;
	cat.size = CAT_MAX_SIZE;
	flags = SRCHFLAG_KYOKI | TANGO_KIND_ALL;
	if (search->mode == SRCH_START) {
		if (!list) {
			list = new CDicSetList;
			if (!list) {
				error = ATOKERR_NO_MEMORY;
				return 0;
			}
		}
		list->Init(*this);
		catNo = 0;
		if (!list->GetListStart(*this, search, key, flags, &count, percent, mode, result, 0, &cat)) {
			error = list->GetLastError(); /* NOTE: bug: the list never sets it; the same below */
			return 0;
		}
		if (result != SRCHRES_FOUND) {
			if (result != SRCHRES_END)
				*percent = list->GetPercent(*this);
			return 1;
		}
		if (CCatInfo::CnvCatGetToUtCat(&cat, catNo, key, target, frontMask, backMask, 0)) {
			*percent = list->GetPercent(*this);
			return 1;
		}
		list->NextTango(*this); /* NOTE: bug: catNo is not 0 again: the next word can lose its first pairs */
	} else if (search->mode != SRCH_SAME_YOMI) {
		catNo = 0;
		if (!list->GetList(*this, search, key, flags, &count, percent, mode, result, 0, &cat)) {
			error = list->GetLastError();
			return 0;
		}
		if (result != SRCHRES_FOUND) {
			if (result != SRCHRES_END)
				*percent = list->GetPercent(*this);
			return 1;
		}
		if (CCatInfo::CnvCatGetToUtCat(&cat, catNo, key, target, frontMask, backMask, 0)) {
			*percent = list->GetPercent(*this);
			return 1;
		}
		catNo = 0;
		list->NextTango(*this);
	}
	while (1) {
		if (!list->GetListOnly(*this, key, flags, percent, result, 0, &cat)) {
			error = list->GetLastError();
			return 0;
		}
		if (result == SRCHRES_NO_WORD)
			break;
		if (!CCatInfo::CnvCatGetToUtCat(&cat, catNo, key, target, frontMask, backMask, 0)) {
			catNo = 0;
			list->NextTango(*this);
			continue;
		}
		break;
	}
	if (result != SRCHRES_END) /* redundant as written */
		*percent = list->GetPercent(*this);
	return 1;
}

/* The next word that has a list of the words that go together with it; cat gets the list. */
int CDicSet::SearchCatGet(tagSRCHPAC *search, tagTANGO *tango, tagCATGET *cat, unsigned long *percent,
    tagHYOKIMODE &mode, int &result)
{
	unsigned long flags;
	unsigned long count;

	flags = SRCHFLAG_KYOKI | TANGO_KIND_ALL;
	if (search->mode == SRCH_START) {
		if (!list) {
			list = new CDicSetList;
			if (!list) {
				error = ATOKERR_NO_MEMORY;
				return 0;
			}
		}
		list->Init(*this);
		if (!list->GetListStart(*this, search, tango, flags, &count, percent, mode, result, 0, cat)) {
			error = list->GetLastError(); /* NOTE: bug: the list never sets it; the same below */
			return 0;
		}
	} else if (search->mode != SRCH_SAME_YOMI) {
		if (!list->GetList(*this, search, tango, flags, &count, percent, mode, result, 0, cat)) {
			error = list->GetLastError();
			return 0;
		}
	} else {
		list->NextTango(*this);
		if (!list->GetListOnly(*this, tango, flags, percent, result, 0, cat)) {
			error = list->GetLastError();
			return 0;
		}
	}
	if (result != SRCHRES_END)
		*percent = list->GetPercent(*this);
	return 1;
}

/* Adds to the word the list of another dictionary; learn: also the words that the engine has learnt. */
int CDicSet::AppendCatGet(const tagTANGO *tango, const tagCATGET *cat, int learn, tagHYOKIMODE &mode)
{
	unsigned long i;
	int found;

	if (!CheckKey(tango->yomi, error))
		return 0;
	if (!CheckWord(tango->hyoki, error))
		return 0;
	if (!GetCont(tango->yomi, mode, 1))
		return 0;
	found = 0;
	for (i = 0; i < DICSET_FILE_KOSU; i++) {
		if (exist[i])
			found = 1;
	}
	if (!found) {
		error = ATOKERR_WORD_NOT_FOUND;
		return 0;
	}

	unsigned long n = 0;
	unsigned short no;
	unsigned short dic;

	if (SearchSameTango(tango, mode, n, 1)) {
		no = koho.Get(n);
		dic = KOHO_DIC(no);
		if (dic == DICSET_USER) {
			if (!files[DICSET_USER]->AppendCatGet(tango, cat, learn, mode)) {
				error = files[DICSET_USER]->GetLastError();
				return 0;
			}
		} else {
			CTangoInfoEdit edit;

			if (!GetAppendTango(edit, no, 0, 0))
				return 0;
			no = files[DICSET_USER]->record.GetTangoInfoCtr();
			if (no >= CONT_TANGO_MAX) {
				error = ATOKERR_RECORD_FULL;
				return 0;
			}
			if (!edit.MergeCat(cat, CAT_APPEND, 0)) {
				error = edit.GetLastError();
				return 0;
			}
			if (learn) {
				if (!edit.MergeCat(cat, CAT_LEARN, 0)) {
					error = edit.GetLastError();
					return 0;
				}
			}
			if (!files[DICSET_USER]->record.SetTangoInfo(edit)) {
				error = files[DICSET_USER]->record.GetLastError();
				return 0;
			}
			if (!files[DICSET_USER]->record.SetLineupInfo(no, no)) {
				error = files[DICSET_USER]->record.GetLastError();
				return 0;
			}
			if (!files[DICSET_USER]->WriteRecord(tango->yomi)) {
				error = files[DICSET_USER]->GetLastError();
				return 0;
			}
		}
		return 1;
	} else {
		error = ATOKERR_WORD_NOT_FOUND;
		return 0;
	}
}

/* Fails only if a file cannot be read: a reading that no file has gives no candidates. */
int CDicSet::GetCont(const unsigned char *yomi, tagHYOKIMODE &mode, int init)
{
	int result = 0;
	unsigned long i;

	for (i = 0; i < DICSET_FILE_KOSU; i++) {
		if (files[i]) {
			if (!files[i]->GetCont(yomi, result, init)) {
				error = files[i]->GetLastError();
				return 0;
			}
			exist[i] = result == 1;
		} else {
			exist[i] = 0;
		}
	}
	if (init)
		koho.Init();
	MakeLineupKoho(yomi, mode);
	return 1;
}

/*
 * The words of the other files come in the order of the files, each with its equals after it. Of the words of the user,
 * one with a time goes to the front (n is the place of the next) and takes its equals with it; one without a time goes
 * before its equals, or to the end.
 */
void CDicSet::MakeLineupKoho(const unsigned char *yomi, tagHYOKIMODE &mode)
{
	unsigned short total;
	unsigned short tangoCtr;
	unsigned short i;
	unsigned short no;
	unsigned short tangoNo;
	unsigned short same;
	CTangoInfoEdit *tango;
	unsigned long dic;
	unsigned long front;
	unsigned long n;
	unsigned long next;
	unsigned long at;

	if (koho.IsSameKey(yomi))
		return;
	total = 0;
	koho.Init();
	for (dic = 0; dic < DICSET_OTHER_KOSU; dic++) {
		if (exist[dic]) {
			tangoCtr = files[dic]->record.GetTangoInfoCtr();
			for (i = 0; i < tangoCtr; i++) {
				/* One too many can pass, but Add() and Insert() check the room by themselves. */
				if (total + i > LINEUPKOHO_MAX)
					break;
				no = KOHO_NO(dic, i);
				tango = files[dic]->record.GetTangoInfoPtr(i);
				/* The same word in one of the files before. */
				same = 0;
				for (front = 0; front < dic; front++) {
					if (exist[front]) {
						if (files[front]->record.IsSameTangoExist(yomi, *tango, mode, same, 0)
						    == 0) {
							tangoNo = same; /* redundant as written */
							same |= KOHO_NO(front, 0);
							break;
						} else {
							same = 0;
						}
					}
				}
				if (same) {
					n = koho.GetIndex(same);
					next = koho.GetNextIndex(n);
					koho.Insert(next, no);
					koho.Chain(next - 1);
				} else {
					koho.Add(no);
				}
			}
			total += tangoCtr;
		}
	}
	if (exist[DICSET_USER]) {
		tangoCtr = files[DICSET_USER]->record.GetTangoInfoCtr();
		for (i = 0, n = 0; i < tangoCtr; i++) {
			if (files[DICSET_USER]->record.IsLineupInfoExist()) {
				no = files[DICSET_USER]->record.GetLineupInfo(i);
				tango = files[DICSET_USER]->record.GetTangoInfoPtr(KOHO_TANGO(no));
				tangoNo = no;
				no = KOHO_NO(DICSET_USER, tangoNo);
			} else {
				tango = files[DICSET_USER]->record.GetTangoInfoPtr(i);
				no = KOHO_NO(DICSET_USER, i);
			}
			same = 0;
			if (files[DICSET_USER]->record.IsSameUserTangoExist(yomi, *tango, mode, same, KOHO_TANGO(no))) {
				unsigned short user = KOHO_NO(DICSET_USER, same);

				koho.AddUserTango(no, user);
				if (koho.GetIndex(user) < n)
					n++;
			} else if (tango->GetTimeInfo()) {
				koho.Insert(n, no);
				n++;
				same = KOHO_NO(DICSET_SYSTEM, 0);
				if (SearchSameTango(yomi, *tango, mode, same, 0) == 0) {
					koho.Move(n, same);
					koho.Chain(n - 1);
					n = koho.GetNextIndex(n);
				}
			} else {
				same = KOHO_NO(DICSET_SYSTEM, 0);
				if (SearchSameTango(yomi, *tango, mode, same, 0) == 0) {
					at = koho.GetIndex(same);
					koho.Insert(at, no);
					koho.Chain(at);
				} else {
					koho.Add(no);
				}
			}
		}
	}
	koho.SetKey(yomi);
}

/*
 * Returns 0 for an equal word, 1 if one of the two only has some of the parts of speech of the other. withUser: looks
 * at the dictionary of the user too, and the result is for his word if it is an equal of the one found.
 */
int CDicSet::SearchSameTango(const unsigned char *yomi, CTangoInfoEdit &tango, tagHYOKIMODE &mode, unsigned short &no,
    int withUser)
{
	int result = -1;
	unsigned short dic = KOHO_DIC(no);
	unsigned short tangoNo = KOHO_TANGO(no);
	unsigned long end;
	CTangoInfoEdit *user;

	if (dic >= DICSET_FILE_KOSU)
		return -1;
	end = withUser ? DICSET_FILE_KOSU : DICSET_OTHER_KOSU;
	for (; dic < end; dic++) {
		if (exist[dic]) {
			result = files[dic]->record.IsSameTangoExist(yomi, tango, mode, tangoNo, withUser);
			if (result != -1) {
				no = KOHO_NO(dic, tangoNo);
				break;
			}
			tangoNo = 0;
		}
	}
	if (result != -1 && withUser) {
		tangoNo = koho.GetLrnTgt(no);
		if (KOHO_DIC(tangoNo) == DICSET_USER) {
			user = files[DICSET_USER]->record.GetTangoInfoPtr(KOHO_TANGO(tangoNo));
			result = user->Compare(yomi, tango, mode, 1);
		}
	}
	return result;
}

int CDicSet::SearchSameTango(const tagTANGO *tango, tagHYOKIMODE &mode, unsigned long &no, int single)
{
	CTangoInfoEdit *edit;
	unsigned short candidate;
	unsigned long dic;
	unsigned long n;
	unsigned long kosu = koho.GetInfoCtr();

	for (n = no; n < kosu;) {
		candidate = koho.Get(n);
		if (candidate & KOHO_DELETED) {
			n = koho.GetNextIndex(n);
			continue;
		}
		dic = KOHO_DIC(candidate);
		edit = files[dic]->record.GetTangoInfoPtr(KOHO_TANGO(candidate));
		if (edit->IsSameTango(tango, mode, single, 0)) {
			no = n;
			return 1;
		}
		n = koho.GetNextIndex(n);
	}
	return 0;
}

/*
 * Gives the next candidate that has the parts of speech of get->kakari, without the words that are deleted or only
 * learnt. With OKURI_ALL the same word is given again with its next okurigana, until it has no more.
 */
int CDicSet::SetTangoEx(tagDICGET *get, tagIMIGET *imi, tagHYOKIMODE &mode, tagCATGET *cat)
{
	CTangoInfoEdit merged;
	CTangoInfoEdit *tango;
	unsigned short no;
	unsigned short dic;
	unsigned long kosu = koho.GetInfoCtr();
	unsigned long n;

	for (n = nextNo; n < kosu;) {
		no = koho.Get(n);
		if (no & KOHO_DELETED) {
			n = koho.GetNextIndex(n);
			continue;
		} else if (no & KOHO_SAME_NEXT) {
			if (!GetMergeTango(merged, n, 0))
				return 0;
			tango = &merged;
		} else {
			dic = KOHO_DIC(no);
			tango = files[dic]->record.GetTangoInfoPtr(KOHO_TANGO(no));
		}
		if (tango->IsLrnTango()) {
			n = koho.GetNextIndex(n);
			continue;
		}
		if (tango->IsNeeded(get->kakari)) {
			get->okuri = 0;
			if (!tango->GetInfo(get, mode)) {
				InitOkuriIndex(no);
				n = koho.GetNextIndex(n);
				continue;
			}
			if (mode.okuri == OKURI_ALL && (get->okuri & TANGO_OKURI_MASK)) {
				IncOkuriIndex(no);
				nextNo = n;
			} else {
				nextNo = koho.GetNextIndex(n);
			}
			if (cat) {
				if (tango->IsKugiriInfoExist()) {
					if (!SetCatGet(get->yomi, *tango, imi, cat, mode))
						return 0;
				} else {
					tango->GetInfo(imi, cat);
				}
			} else {
				tango->GetInfo(imi, 0);
			}
			get->okuri |= OKURI_NO(no);
			get->found = 1;
			get->appInfo = get->hinsi[HINANL_POS_APPINFO] = GetAppInfo();
			return 1;
		} else {
			n = koho.GetNextIndex(n);
		}
	}
	get->found = 0;
	return 1;
}

/* The next comment of the candidate that get->okuri says; get->found is 0 if there are no more. */
int CDicSet::SetTangoCmnt(tagDICGET *get, tagCMNTGET *cmnt, tagHYOKIMODE &mode)
{
	unsigned short no;
	unsigned long dic;
	unsigned long n;
	CTangoInfoEdit *tango;

	get->found = 0;
	no = OKURI_NO(get->okuri);
	dic = KOHO_DIC(no);
	n = koho.GetIndex(no);
	if (n == -1)
		return 1;
	if (koho.Get(n) & KOHO_DELETED)
		return 1;
	if (koho.Get(n) & KOHO_SAME_NEXT) {
		if (!GetMergeTango(cmntTango, n, 0))
			return 0;
		tango = &cmntTango;
	} else {
		tango = files[dic]->record.GetTangoInfoPtr(KOHO_TANGO(no));
	}
	if (tango->IsLrnTango())
		return 1;
	if (!tango->GetCmntInfo(cmnt, get->kakari, cmntPos, mode, get->found)) {
		error = tango->GetLastError();
		return 0;
	}
	return 1;
}

/*
 * A divided word goes together with other words through its second part: cat gets the list of that part, added to its
 * own if it has one.
 */
int CDicSet::SetCatGet(const unsigned char *yomi, CTangoInfoEdit &tango, tagIMIGET *imi, tagCATGET *cat,
    tagHYOKIMODE &mode)
{
	if (tango.IsKugiriInfoExist()) { /* redundant as written */
		tagIMIGET backImi; /* unused, but part of the layout */
		tagCATGET frontCat; /* unused, but part of the layout */
		tagCATGET backCat;

		dZeroMemory(&backImi, sizeof(backImi));
		dZeroMemory(&frontCat, sizeof(frontCat));
		dZeroMemory(&backCat, sizeof(backCat));
		if (!tango.IsKyokiExist()) {
			GetKugiriBackWordCat(yomi, tango, imi, cat, mode);
		} else {
			backCat.size = cat->size;
			backCat.buf = cat->buf;

			/* A copy, because tango can be in a record that is read again for the second part. */
			CTangoInfoEdit merged;

			if (!merged.Copy(tango)) {
				error = merged.GetLastError();
				return 0;
			}
			if (!GetKugiriBackWordCat(yomi, tango, imi, &backCat, mode))
				return 1;
			if (!backCat.systemSize && !backCat.userSize) {
				merged.GetInfo(imi, cat);
			} else {
				if (!merged.MergeCat(&backCat, CAT_APPEND, 0)) {
					/* NOTE: bug: the error is in merged; the same below. */
					error = tango.GetLastError();
					return 0;
				}
				if (!merged.MergeCat(&backCat, CAT_LEARN, 0)) {
					error = tango.GetLastError();
					return 0;
				}
				merged.GetInfo(imi, cat);
			}
		}
	} else {
		tango.GetInfo(imi, cat);
	}
	return 1;
}

int CDicSet::GetKugiriBackWordCat(const unsigned char *yomi, CTangoInfoEdit &tango, tagIMIGET *imi, tagCATGET *cat,
    tagHYOKIMODE &mode)
{
	unsigned char backYomi[DIC_YOMI_SIZE];
	tagTANGO back;
	unsigned short hyoki[DIC_HYOKI_SIZE];
	unsigned long i;

	dStrCopy(backYomi, tango.GetKugiriBackYomi());

	unsigned long okuri = 0;
	CDicHinsi hinsi;
	unsigned long start;

	back.yomi = backYomi;
	back.hyoki = hyoki;
	back.kind = TANGO_KIND_ALL;
	hinsi.SetHinsiAnl(tango.GetKugiriBackHinsi());
	tango.GetHyoki(backYomi, hyoki, mode, okuri);
	/* The end of the written form is that of the second part. */
	start = dWStrLength(hyoki) - tango.GetKugiriBackHyokiLen();
	for (i = 0; i < tango.GetKugiriBackHyokiLen(); i++)
		hyoki[i] = hyoki[i + start];
	hyoki[i] = 0;
	if (cat)
		cat->systemSize = cat->userSize = 0;
	if (!GetCont(backYomi, mode, 0))
		return 0;
	if (!exist[DICSET_USER] && !exist[DICSET_SYSTEM] && !exist[DICSET_ASSIST] && !exist[DICSET_ASSIST + 1]
	    && !exist[DICSET_ASSIST + 2] && !exist[DICSET_ASSIST + 3]) {
		/* The record of the whole word again. */
		if (!GetCont(yomi, mode, 0))
			return 0;
		if (imi)
			imi->imiSize = imi->bunyaSize = 0;
		return 1;
	}

	unsigned long n = 0;
	unsigned long last = 0; /* unused, but part of the layout */
	unsigned long kosu = koho.GetInfoCtr();
	int found = 0;
	unsigned long j;
	unsigned long hinsiCtr = hinsi.GetHinsiCtr(1);

	if (hinsiCtr > 1) {
		for (j = 0; j < hinsiCtr; j++) {
			back.hinsi = hinsi.GetHinsiNo(j, 1);
			if (SearchSameTango(&back, mode, n, 1))
				found = 1;
		}
	} else {
		back.hinsi = hinsi.GetHinsiNo(0, 1);
		if (SearchSameTango(&back, mode, n, 1))
			found = 1;
	}
	if (!found) {
		if (!GetCont(yomi, mode, 0))
			return 0;
		if (imi)
			imi->imiSize = imi->bunyaSize = 0;
		return 1;
	}

	CTangoInfoEdit merged;
	CTangoInfoEdit *edit;
	unsigned short no = koho.Get(n);

	if (no & KOHO_SAME_NEXT) {
		if (!GetMergeTango(merged, n, 0))
			return 0;
		edit = &merged;
	} else {
		unsigned long dic = KOHO_DIC(no);

		edit = files[dic]->record.GetTangoInfoPtr(KOHO_TANGO(no));
	}
	edit->GetInfo(imi, cat);
	if (!GetCont(yomi, mode, 0))
		return 0;
	return 1;
}

void CDicSet::MakeHinSowa(unsigned char *sowa, const unsigned char *hinsi)
{
	sowa[HINSI_ANL_MASK] |= hinsi[0];
	sowa[HINSI_ANL_MASK + 1] |= hinsi[1];
	sowa[HINSI_ANL_MASK + 2] |= hinsi[2];
	sowa[HINSI_ANL_MASK + 3] |= hinsi[3];
}

unsigned char CDicSet::GetAppInfo()
{
	unsigned char info = 0;
	unsigned long i;

	for (i = 0; i < DICSET_FILE_KOSU; i++) {
		if (exist[i])
			info |= files[i]->record.GetAppInfo();
	}
	return info;
}

/* Goes to the next okurigana of the word. */
void CDicSet::IncOkuriIndex(unsigned short no)
{
	unsigned short dic = KOHO_DIC(no);
	unsigned short tangoNo = KOHO_TANGO(no);

	files[dic]->record.IncOkuriIndex(tangoNo);
}

void CDicSet::InitOkuriIndex(unsigned short no)
{
	unsigned short dic = KOHO_DIC(no);
	unsigned short tangoNo = KOHO_TANGO(no);

	files[dic]->record.InitOkuriIndex(tangoNo);
}

/* The first part of speech, HINSI_*; a noun that also is a verb with suru (sahen) if there is none. */
unsigned long CDicSet::GetHinsiNo(const unsigned char *hinsi)
{
	CDicHinsi dicHinsi;

	if (!dicHinsi.SetHinsiAnl(hinsi))
		return HINSI_MEISHI_SAHEN;
	return dicHinsi.GetHinsiNo(0, 0);
}

/* How the engine has made the word, AUTOKIND_*. */
unsigned long CDicSet::GetAutoKind(const unsigned char *hinsi)
{
	CDicHinsi dicHinsi;

	if (!dicHinsi.SetHinsiAnl(hinsi))
		return 0;
	return dicHinsi.GetAutoKind();
}

int CDicSet::GetMergeTango(CTangoInfoEdit &tango, unsigned long n, int userOnly)
{
	unsigned short no;
	unsigned long dic;
	unsigned long end;

	tango.Init();
	end = koho.GetNextIndex(n);
	for (; n < end; n++) {
		no = koho.Get(n);
		dic = KOHO_DIC(no);
		no = KOHO_TANGO(no);
		if (exist[dic]) {
			if (!tango.Merge(files[dic]->record.GetTangoInfo(no), dic == DICSET_SYSTEM, userOnly)) {
				error = tango.GetLastError();
				return 0;
			}
		}
	}
	return 1;
}

/* Returns 0 without an error if the dictionary of the candidate does not have the reading, or without memory. */
int CDicSet::GetAppendTango(CTangoInfoEdit &tango, unsigned short no, unsigned long okuriMode, unsigned long okuri)
{
	unsigned short dic = KOHO_DIC(no);
	unsigned short tangoNo = KOHO_TANGO(no);

	if (!exist[dic])
		return 0;
	if (!tango.MakeAppendTango(files[dic]->record.GetTangoInfo(tangoNo)))
		return 0;
	if (okuriMode == OKURI_ALL && okuri)
		tango.SetOkuriNarabi(okuri);
	return 1;
}

/* share: the words of the session are in the memory of MapSharedMem(), that is of this process only. */
int CDicSet::InitTmpAuto(int share, unsigned long no, const unsigned char *name)
{
	if (!tmpAuto) {
		if ((tmpAuto = new CTmpAuto) == 0) {
			error = ATOKERR_NO_MEMORY;
			return 0;
		}
	}
	if (!tmpAuto->Init(share, no, name)) {
		error = tmpAuto->GetLastError();
		delete tmpAuto;
		tmpAuto = 0;
		return 0;
	}
	return 1;
}

/* The files read their tables again the next time that they are opened. */
void CDicSet::InitTables()
{
	unsigned long i;

	for (i = 0; i < DICSET_FILE_KOSU; i++) {
		if (files[i])
			files[i]->opened = 0;
	}
}

void CDicSet::RcvTmpAuto()
{
	if (tmpAuto)
		tmpAuto->Recovery();
}

/* All the comments that the user has given to the word; returns 1 also if it is not there or has none. */
int CDicSet::GetCmntInfo(const tagTANGO *tango, CCmntInfo &info, tagHYOKIMODE &mode)
{
	unsigned short no;
	unsigned short dic;
	unsigned long hinsiCtr;
	unsigned long i;
	unsigned long hinsi;

	if (!GetCont(tango->yomi, mode, 1))
		return 0;

	unsigned long okuri = 0;
	unsigned short hyoki[DIC_HYOKI_SIZE];
	CTangoInfoEdit merged;
	CTangoInfoEdit *edit;
	unsigned long kosu = koho.GetInfoCtr();
	unsigned long n;

	for (n = 0; n < kosu;) {
		no = koho.Get(n);
		if (no & KOHO_DELETED) {
			n = koho.GetNextIndex(n);
			continue;
		} else if (no & KOHO_SAME_NEXT) {
			if (!GetMergeTango(merged, n, 0))
				return 0;
			edit = &merged;
		} else {
			dic = KOHO_DIC(no);
			edit = files[dic]->record.GetTangoInfoPtr(KOHO_TANGO(no));
		}
		/* NOTE: bug: with OKURI_ANY a word is compared in the form of the one before. */
		edit->GetHyoki(tango->yomi, hyoki, mode, okuri);
		if (dWStrCompare(tango->hyoki, hyoki) != 0) {
			n = koho.GetNextIndex(n);
			continue;
		}
		hinsiCtr = edit->GetHinsiCtr(1);
		for (i = 0; i < hinsiCtr; i++) {
			hinsi = edit->GetHinsiNo(i, 1);
			if (hinsi == tango->hinsi && edit->IsCmntInfoExist(0)) {
				edit->GetCmntInfo(info);
				return 1;
			}
		}
		n = koho.GetNextIndex(n);
	}
	return 1;
}

int CDicSet::SetCmntInfo(const tagTANGO *tango, const CCmntInfo &info, tagHYOKIMODE &mode)
{
	if (!GetCont(tango->yomi, mode, 1))
		return 0;
	if (!files[DICSET_USER]->record.SetCmntInfo(tango, mode, info)) {
		error = files[DICSET_USER]->record.GetLastError();
		return 0;
	}
	if (!files[DICSET_USER]->WriteRecord(tango->yomi)) {
		error = files[DICSET_USER]->GetLastError();
		return 0;
	}
	return 1;
}
