/*
 * CDicManager: the sets of dictionaries, the one in use and the files that the dictionary utilities open.
 */

#ifndef ATOK12ENGINE_DICMANAGER_H
#define ATOK12ENGINE_DICMANAGER_H

#include "dicfile.h"
#include "tmpauto.h"
#include "atokdicexcept.h"
#include "dicproperty.h"

/* A handle of a dictionary: its kind, and the number of the set. */
const int DICHANDLE_FILE_READ = (int)0x80000000;
const int DICHANDLE_FILE_WRITE = 0x40000000;
const int DICHANDLE_SET_READ = 0x20000000;
const int DICHANDLE_SET_WRITE = 0x10000000;
const int DICHANDLE_OLD = 0x08000000;
const int DICHANDLE_05 = 0x04000000; /* nothing uses it */
const int DICHANDLE_KIND_MASK = (int)0xFC000000;
const int DICHANDLE_NO_MASK = 0xF;

class CDicOld;
class CDicSet;
struct tagCATGET;
struct tagCMNTGET;
struct tagCMNTPAC;
struct tagDICCHECK;
struct tagDICGET;
struct tagDICSET;
struct tagDICTITLESET;
struct tagEXCGET;
struct tagGAKINF;
struct tagGAKTGT;
struct tagHINSTR;
struct tagIMIGET;
struct tagKGRINF;
struct tagPRONOUN;
struct tagRECOUT;
struct tagSEARCH;
struct tagTANGO;
struct tagUTPAC;

/* What CheckAtokDic() finds out about a file. */
struct tagDICCHECK {
	int exists;
	unsigned long attr;
	/* 1 if it is a dictionary. */
	int valid;
	int version;
	/* 1 for the dictionary of the user. */
	unsigned long user;
};

/* What GetAppWordError() returns: why a word was not added. */
enum {
	APPWORDERR_RECORD_FULL = 1,
	APPWORDERR_BLOCK_FULL,
	APPWORDERR_DISK_FULL,
	APPWORDERR_NO_USER_DIC,
	APPWORDERR_WORD,
	APPWORDERR_FILE,
	APPWORDERR_KEY_TOO_LONG,
	APPWORDERR_KEY_BAD_CHAR,
	APPWORDERR_WORD_EXISTS,
	APPWORDERR_KEY_BAD_START
};

class CDicManager {
public:
	CDicManager();
	~CDicManager();
	int Init(const unsigned short *userName, const unsigned short *hostName);
	int GetDicName(tagDICFILESET *set);
	int SetDicName(const tagDICFILESET *set);
	int GetDicTitle(tagDICTITLESET *set);
	int GetDicTitle(const unsigned char *name, unsigned short *title);
	unsigned short *GetDicSetTitle(unsigned long no) { return property.GetDicSetTitle(no); }
	void SetDicSetTitle(unsigned long no, const unsigned short *title) { property.SetDicSetTitle(no, title); }
	void DisableSharedMemory();
	int GetShareDic() { return property.GetShareDic(); }
	int SetShareDic(int share, int *old);
	int CheckSharedDic();
	unsigned long GetGakuMode(unsigned long no);
	void SetGakuMode(unsigned long no, unsigned long mode, unsigned long *old);
	unsigned long GetAutoAppendMode(unsigned long no, unsigned long kind)
	{
		return property.GetAutoAppendMode(no, kind);
	}
	void SetAutoAppendMode(unsigned long no, unsigned long kind, unsigned long mode, unsigned long *old)
	{
		property.SetAutoAppendMode(no, kind, mode, old);
	}
	unsigned long GetAiGakuMode(unsigned long no) { return property.GetAiGakuMode(no); }
	void SetAiGakuMode(unsigned long no, unsigned long mode, unsigned long *old)
	{
		property.SetAiGakuMode(no, mode, old);
	}
	unsigned long GetOkuriMode() { return property.GetOkuriMode(); }
	void SetOkuriMode(unsigned long mode) { property.SetOkuriMode(mode); }
	int GetHnZnHyokiMode() { return property.GetHnZnHyokiMode(); }
	void SetHnZnHyokiMode(int mode) { property.SetHnZnHyokiMode(mode); }
	unsigned long GetHnZnHyokiKind() { return property.GetHnZnHyokiKind(); }
	void SetHnZnHyokiKind(unsigned long kind) { property.SetHnZnHyokiKind(kind); }
	unsigned long GetHnZnHyokiTangoKind() { return property.GetHnZnHyokiTangoKind(); }
	void SetHnZnHyokiTangoKind(unsigned long kind) { property.SetHnZnHyokiTangoKind(kind); }
	unsigned char *GetHanHyokiKigo() { return property.GetHanHyokiKigo(); }
	void SetHanHyokiKigo(const unsigned char *kigo) { property.SetHanHyokiKigo(kigo); }
	unsigned char *GetZenHyokiKigo() { return property.GetZenHyokiKigo(); }
	void SetZenHyokiKigo(const unsigned char *kigo) { property.SetZenHyokiKigo(kigo); }
	unsigned long GetZenkakuCodeRule() { return property.GetZenkakuCodeRule(); }
	void SetZenkakuCodeRule(unsigned long rule) { property.SetZenkakuCodeRule(rule); }
	unsigned long GetAppendCaps(unsigned long no) { return property.GetAppendCaps(no); }
	void SetAppendCaps(unsigned long no, unsigned long caps, unsigned long *old)
	{
		property.SetAppendCaps(no, caps, old);
	}
	int GetRegisterWordStyle(tagHINSTR *style);
	/* update may be 0. */
	int CheckAtokDic(const unsigned char *name, tagDICCHECK *check, int *update);
	int Open(unsigned long mode);
	int Close();
	int CloseLite();
	unsigned long GetActiveDic() { return property.GetActiveDic(); }
	int SetActiveDic(unsigned long no, unsigned long *old) { return property.SetActiveDic(no, old); }
	unsigned long GetDefaultDic();
	int SetDefaultDic(unsigned long no, unsigned long *old) { return property.SetDefaultDic(no, old); }
	void RestoreDefaultDic() { property.RestoreDefaultDic(); }
	int AppendWord(const tagTANGO *tango);
	unsigned long GetAppWordError();
	int DeleteWord(const tagTANGO *tango);
	int GetHinsi(tagDICGET *get);
	int GetFirst(tagDICGET *get, tagIMIGET *imi);
	int GetNext(tagDICGET *get, tagIMIGET *imi);
	int GetCatFirst(tagDICGET *get, tagIMIGET *imi, tagCATGET *cat);
	int GetCatNext(tagDICGET *get, tagIMIGET *imi, tagCATGET *cat);
	int GetCatHyokiNo(tagDICGET *get, tagIMIGET *imi, tagCATGET *cat);
	int GetCatProNoun(tagPRONOUN *pronoun);
	int GetCatCancel(const unsigned short *key, const unsigned short *hyoki, unsigned char kind);
	int GetRecCancel(tagRECOUT *rec);
	int ReviveRecCancel(tagRECOUT *rec);
	int SetRecCancel(const tagRECOUT *rec);
	int InitExc(tagEXCGET *get);
	int SearchExc(tagEXCGET *get);
	int GetExc(tagEXCGET *get);
	int GetExcCancel(tagEXCGET *get);
	int SetExcCancel(tagEXCGET *get);
	int GetKakari(tagDICGET *get, unsigned short koho);
	int GetAutoHinsi(tagDICGET *get);
	int GetAutoFirst(tagDICGET *get, tagIMIGET *imi);
	int GetAutoNext(tagDICGET *get, tagIMIGET *imi);
	int GetAutoCatFirst(tagDICGET *get, tagIMIGET *imi, tagCATGET *cat);
	int GetAutoCatNext(tagDICGET *get, tagIMIGET *imi, tagCATGET *cat);
	int IsDicChanged(unsigned long no);
	int IsDicSetAvailable(unsigned long no) { return sets[no] != 0; }
	int CheckDic();
	int GetCmntDataFirst(tagDICGET *get, tagCMNTGET *cmnt, int search);
	int GetCmntDataNext(tagDICGET *get, tagCMNTGET *cmnt);
	int LrnStart(const tagDICGET *get);
	int LrnEnd(const tagDICGET *get);
	int LrnTango(const tagDICGET *get);
	int LrnTangokan(const tagDICGET *get);
	int AppendWordAtoHira(tagDICGET *get);
	int AppendWordAtoKata(tagDICGET *get);
	int AppendWordAtoEiji(tagDICGET *get);
	int AppendWordMitoroku(tagDICGET *get);
	int AppendWordFukugo(tagDICGET *get, const tagKGRINF *kugiri);
	int AppendWordKugiri(tagDICGET *get, const tagKGRINF *kugiri);
	int AppendWordFukugoEi(tagDICGET *get, const tagKGRINF *kugiri);
	int LrnKakari(const tagDICGET *get, unsigned short koho);
	int LrnAutoTangoReal(tagDICGET *get);
	int LrnCat(const tagGAKTGT *tgt, const tagGAKINF *inf);
	int ReviveCatCancel(const unsigned short *key, const unsigned short *hyoki, unsigned char kind);
	int SetCatCancel(const unsigned short *key, const unsigned short *hyoki, unsigned char kind);
	int SetCatCancelAll(const unsigned short *key, const unsigned short *hyoki);
	int GetByHyokiNo(tagDICGET *get);
	int GetUserName(unsigned short *user, unsigned short *host) { return property.GetUserName(user, host); }
	int SetUserName(const unsigned short *user, const unsigned short *host)
	{
		return property.SetUserName(user, host);
	}

	/*
	 * For the dictionary utilities. set: a set of the engine or, if its number is -1, a file; mode: FILE_READ or
	 * both FILE_READ and FILE_WRITE.
	 */
	int Open(tagDICSET *set, unsigned long version, unsigned long mode, unsigned long *blockKosu);
	int Close(tagDICSET *set);
	int OpenDicUseHandle(tagDICSET *set, unsigned long version, unsigned long mode);
	int CloseDicUseHandle(tagDICSET *set);
	/* writable: 0 if the file can only be read and mode asks for more. */
	int CheckAtokDic(const tagDICSET *set, unsigned long mode, unsigned long *version, int &writable, int *update);
	int SearchWord(unsigned long handle, tagTANGO *tango, unsigned char *hinsiTbl, unsigned long *kosu,
	    int &result);
	int AppendWord(unsigned long handle, const tagTANGO *tango, const tagKGRINF *kugiri, int limit);
	int DeleteWord(unsigned long handle, const tagTANGO *tango);
	int ChangeWord(unsigned long handle, const tagTANGO *from, const tagTANGO *to);
	int GabCollect(unsigned long handle, unsigned long no, unsigned long *next, int &more);
	int ExtendBlock(unsigned long handle, unsigned long start, unsigned long *next, unsigned long *percent,
	    int &more);
	/* user: 1 for a dictionary of the user. */
	int MakeDicFile(const unsigned char *name, int user, const unsigned char *title);
	int AppendCmnt(unsigned long handle, const tagTANGO *tango, const tagCMNTPAC *cmnt);
	int DeleteCmnt(unsigned long handle, const tagTANGO *tango, const tagCMNTPAC *cmnt);
	int MergeCmnt(unsigned long handle, const tagTANGO *tango, const tagCMNTPAC *cmnt);
	int GetCmnt(unsigned long handle, const tagTANGO *tango, unsigned long next, tagCMNTPAC *cmnt, int &end);
	int Search(tagUTPAC *pac);
	/* AUTOAPPEND_* for a word with these parts of speech, in the form of the analysis. */
	unsigned long GetAutoAppMode(const unsigned char *hinsi);
	int AppendUserKyoki(unsigned long handle, tagTANGO *key, tagTANGO *target, unsigned char *frontMask,
	    unsigned char *backMask, int merge);
	int DeleteUserKyoki(unsigned long handle, tagTANGO *key, tagTANGO *target, unsigned char *frontMask,
	    unsigned char *backMask);
	int SearchUserKyoki(unsigned long handle, tagSEARCH *range, unsigned long mode, tagTANGO *key, tagTANGO *target,
	    unsigned char *frontMask, unsigned char *backMask, unsigned long *percent, int &result);
	/* Adds the next word of handle, with the words that go together with it, to the dictionary of `to`. */
	int MergeUserKyoki(unsigned long handle, tagSEARCH *range, unsigned long mode, unsigned long to, int learn,
	    unsigned long *percent, int &result);
	unsigned long GetLastError() { return error; }

private:
	unsigned long error;
	CDicSet *sets[DICSET_KOSU];
	CDicProperty property;
	/* What the handles stand for. */
	CDicFile *readFile;
	CDicFile *writeFile;
	/* Always 0: the handle of a set is the one of sets. */
	CDicSet *readSet;
	CDicSet *writeSet;
	/* The handles of the sets, -1 if there is none. */
	unsigned long readSetHandle;
	unsigned long writeSetHandle;
	CDicOld *old;
	/* The last result of MergeUserKyoki(), if it is SRCHRES_RESUME. */
	int mergeResult;

public:
	/* The owner of the files that are made. */
	unsigned long uid;
	unsigned long gid;
};

#endif
