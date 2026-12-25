/*
 * CDicSet: a set of dictionaries that are searched together: the system one, up to four assistant ones and the user's
 * one, the only one that learns.
 */

#ifndef ATOK12ENGINE_DICSET_H
#define ATOK12ENGINE_DICSET_H

#include "dicfile.h"
#include "dicsetlist.h"
#include "tmpauto.h"
#include "atokdicexcept.h"
#include "autoappend.h"

/* The dictionaries of a set. */
#define DICSET_SYSTEM 0
#define DICSET_ASSIST 1
#define DICSET_USER 5
#define DICSET_FILE_KOSU 6

struct tagCATGET;
struct tagCMNTGET;
struct tagCMNTPAC;
struct tagDICGET;
struct tagEXCGET;
struct tagGAKINF;
struct tagGAKTGT;
struct tagHYOKIMODE;
struct tagIMIGET;
struct tagKGRINF;
struct tagPRONOUN;
struct tagRECOUT;
struct tagSRCHPAC;
struct tagTANGO;

/* The titles of the files of a set, as tagDICFILESET. */
struct tagDICTITLESET {
	unsigned long no;
	unsigned short *user;
	unsigned short *system;
	unsigned short *assist[4];
};

class CDicSet {
	friend class CDicSetList;

public:
	CDicSet();
	~CDicSet();
	int SetUserDic(const unsigned char *name);
	int SetSystemDic(const unsigned char *name);
	int SetAssistDic(const unsigned char **names);
	int SetNullDic();
	int GetDicTitle(tagDICTITLESET *titles);
	int SetDicOpenMode(unsigned long mode);
	int Open();
	int Close();
	int CloseLite();
	int CheckAtokDic(unsigned long mode, unsigned long *version, int *writable);
	void DisableSharedMemory();
	int CheckDic();
	int IsDicChanged();
	int GetHinsi(tagDICGET *get);
	int GetFirst(tagDICGET *get, tagIMIGET *imi, tagHYOKIMODE &mode);
	int GetNext(tagDICGET *get, tagIMIGET *imi, tagHYOKIMODE &mode);
	int GetKakari(tagDICGET *get, unsigned short no);
	int GetAutoHinsi(tagDICGET *get);
	int GetAutoFirst(tagDICGET *get, tagIMIGET *imi, tagHYOKIMODE &mode);
	int GetAutoNext(tagDICGET *get, tagIMIGET *imi, tagHYOKIMODE &mode);
	int GetCatFirst(tagDICGET *get, tagIMIGET *imi, tagCATGET *cat, tagHYOKIMODE &mode);
	int GetCatNext(tagDICGET *get, tagIMIGET *imi, tagCATGET *cat, tagHYOKIMODE &mode);
	int GetCatHyokiNo(tagDICGET *get, tagIMIGET *imi, tagCATGET *cat, tagHYOKIMODE &mode);
	int GetByHyokiNo(tagDICGET *get, tagHYOKIMODE &mode);
	int GetCatProNoun(tagPRONOUN *pronoun);
	int GetCatCancel(const unsigned short *key, const unsigned short *hyoki, unsigned char kind);
	int ReviveCatCancel(const unsigned short *key, const unsigned short *hyoki, unsigned char kind);
	int SetCatCancel(const unsigned short *key, const unsigned short *hyoki, unsigned char kind);
	int SetCatCancelAll(const unsigned short *key, const unsigned short *hyoki);
	int GetRecCancel(tagRECOUT *rec);
	int ReviveRecCancel(tagRECOUT *rec);
	void SetRecCancel(const tagRECOUT *rec, unsigned long write);
	int InitExc(tagEXCGET *get);
	int SearchExc(tagEXCGET *get);
	int GetExc(tagEXCGET *get);
	int GetExcCancel(tagEXCGET *get);
	int SetExcCancel(tagEXCGET *get);
	int LrnStart(const tagDICGET *get);
	int LrnEnd(const tagDICGET *get);
	int LrnTango(const tagDICGET *get, tagHYOKIMODE &mode);
	int LrnKakari(const tagDICGET *get, unsigned short no);
	int LrnKakari(const tagTANGO *tango);
	int LrnTangokan(const tagDICGET *get, tagHYOKIMODE &mode);
	/* to: AUTOAPPEND_*. */
	int LrnAutoTangoReal(tagDICGET *get, tagHYOKIMODE &mode, unsigned long to);
	int AppendWordAuto(tagDICGET *get, tagHYOKIMODE &mode, unsigned long to, const tagKGRINF *kugiri);
	int AppendWordAtoHira(tagDICGET *get, tagHYOKIMODE &mode, unsigned long to)
	{
		return AppendWordAuto(get, mode, to, 0);
	}
	int AppendWordAtoKata(tagDICGET *get, tagHYOKIMODE &mode, unsigned long to)
	{
		return AppendWordAuto(get, mode, to, 0);
	}
	int AppendWordAtoEiji(tagDICGET *get, tagHYOKIMODE &mode, unsigned long to)
	{
		return AppendWordAuto(get, mode, to, 0);
	}
	int AppendWordMitoroku(tagDICGET *get, tagHYOKIMODE &mode, unsigned long to)
	{
		return AppendWordAuto(get, mode, to, 0);
	}
	int AppendWordFukugo(tagDICGET *get, const tagKGRINF *kugiri, tagHYOKIMODE &mode, unsigned long to)
	{
		return AppendWordAuto(get, mode, to, kugiri);
	}
	int AppendWordKugiri(tagDICGET *get, const tagKGRINF *kugiri, tagHYOKIMODE &mode, unsigned long to)
	{
		return AppendWordAuto(get, mode, to, kugiri);
	}
	int AppendWordFukugoEi(tagDICGET *get, const tagKGRINF *kugiri, tagHYOKIMODE &mode, unsigned long to)
	{
		return AppendWordAuto(get, mode, to, kugiri);
	}
	int LrnCat(const tagGAKTGT *tgt, const tagGAKINF *inf, tagHYOKIMODE &mode);
	/* search: 0 if the reading is the one of the last call. */
	int GetCmntDataFirst(tagDICGET *get, tagCMNTGET *cmnt, tagHYOKIMODE &mode, int search);
	int GetCmntDataNext(tagDICGET *get, tagCMNTGET *cmnt, tagHYOKIMODE &mode);

	/* For the dictionary utilities. hinsi: 0, or the parts of speech in the form of the analysis. */
	int AppendWord(const tagTANGO *tango, tagHYOKIMODE &mode, unsigned long tangokan, const unsigned char *hinsi,
	    const tagKGRINF *kugiri);
	int DeleteWord(const tagTANGO *tango, tagHYOKIMODE &mode);
	int ChangeWord(const tagTANGO *from, const tagTANGO *to, tagHYOKIMODE &mode);
	/* Marks in hinsiTbl the parts of speech with which the word is there; result: SEARCHWORD_*. */
	int SearchWord(const tagTANGO *tango, unsigned char *hinsiTbl, unsigned long *kosu, tagHYOKIMODE &mode,
	    int &result);
	int GabCollect(unsigned long no, unsigned long *next, int &more);
	int ExtendBlock(unsigned long start, unsigned long *next, unsigned long *percent, int &more);
	int AppendCmnt(const tagTANGO *tango, const tagCMNTPAC *cmnt, tagHYOKIMODE &mode);
	int DeleteCmnt(const tagTANGO *tango, const tagCMNTPAC *cmnt, tagHYOKIMODE &mode);
	int MergeCmnt(const tagTANGO *tango, const tagCMNTPAC *cmnt, tagHYOKIMODE &mode);
	/* The first comment of the word if next is 0, else the next one; end: set to 1 if there are no more. */
	int GetCmnt(const tagTANGO *tango, unsigned long next, tagCMNTPAC *cmnt, tagHYOKIMODE &mode, int &end);
	/* percent: how much of the search is done. */
	int Search(tagSRCHPAC *search, tagTANGO *tango, tagKGRINF *kugiri, unsigned long &flags, unsigned long *count,
	    unsigned long *percent, tagHYOKIMODE &mode, int &result);
	int AppendUserKyoki(tagTANGO *key, tagTANGO *target, unsigned char *frontMask, unsigned char *backMask,
	    int merge, tagHYOKIMODE &mode);
	int DeleteUserKyoki(tagTANGO *key, tagTANGO *target, unsigned char *frontMask, unsigned char *backMask,
	    tagHYOKIMODE &mode);
	int SearchUserKyoki(tagSRCHPAC *search, tagTANGO *key, tagTANGO *target, unsigned long *percent,
	    unsigned char *frontMask, unsigned char *backMask, tagHYOKIMODE &mode, int &result);
	int SearchCatGet(tagSRCHPAC *search, tagTANGO *tango, tagCATGET *cat, unsigned long *percent,
	    tagHYOKIMODE &mode, int &result);
	int AppendCatGet(const tagTANGO *tango, const tagCATGET *cat, int learn, tagHYOKIMODE &mode);

	/* Reads the record of a reading in every dictionary and makes the candidates; init: even if they are there. */
	int GetCont(const unsigned char *yomi, tagHYOKIMODE &mode, int init);
	void MakeLineupKoho(const unsigned char *yomi, tagHYOKIMODE &mode);
	/* Looks for a word from the candidate `no` on, that becomes the one found; -1 if there is none. */
	int SearchSameTango(const unsigned char *yomi, CTangoInfoEdit &tango, tagHYOKIMODE &mode, unsigned short &no,
	    int withUser);
	/* The same from the index no on; 0 if there is none. */
	int SearchSameTango(const tagTANGO *tango, tagHYOKIMODE &mode, unsigned long &no, int single);
	int SetTangoEx(tagDICGET *get, tagIMIGET *imi, tagHYOKIMODE &mode, tagCATGET *cat);
	int SetTangoCmnt(tagDICGET *get, tagCMNTGET *cmnt, tagHYOKIMODE &mode);
	int SetCatGet(const unsigned char *yomi, CTangoInfoEdit &tango, tagIMIGET *imi, tagCATGET *cat,
	    tagHYOKIMODE &mode);
	/* The information of the second part of a divided word. */
	int GetKugiriBackWordCat(const unsigned char *yomi, CTangoInfoEdit &tango, tagIMIGET *imi, tagCATGET *cat,
	    tagHYOKIMODE &mode);
	/* Adds the parts of speech of a dictionary to those found. */
	void MakeHinSowa(unsigned char *sowa, const unsigned char *hinsi);
	unsigned char GetAppInfo();
	void IncOkuriIndex(unsigned short no);
	void InitOkuriIndex(unsigned short no);
	unsigned long GetHinsiNo(const unsigned char *hinsi);
	unsigned long GetAutoKind(const unsigned char *hinsi);
	/* The word at the index n of koho, with what its equals after it add; userOnly: CTangoInfoEdit::Merge(). */
	int GetMergeTango(CTangoInfoEdit &tango, unsigned long n, int userOnly);
	/* The word of a candidate, to be added to the user's dictionary. */
	int GetAppendTango(CTangoInfoEdit &tango, unsigned short no, unsigned long okuriMode, unsigned long okuri);
	int InitTmpAuto(int share, unsigned long no, const unsigned char *name);
	void InitTables();
	void RcvTmpAuto();
	int GetCmntInfo(const tagTANGO *tango, CCmntInfo &info, tagHYOKIMODE &mode);
	int SetCmntInfo(const tagTANGO *tango, const CCmntInfo &info, tagHYOKIMODE &mode);
	int GetBlockKosu(unsigned long no) { return files[no]->GetBlockKosu(); }
	unsigned long GetLastError() { return error; }
	int IsDicNull() { return dicNull; }

private:
	unsigned long error;
	CDicFile *files[DICSET_FILE_KOSU];
	/* Which files have a record for the reading. */
	int exist[DICSET_FILE_KOSU];
	CLineupKoho koho;
	/* The index in koho where GetNext() goes on. */
	unsigned long nextNo;
	CDicSetList *list;
	CAtokDicExcept except;
	CTmpAuto *tmpAuto;
	int unk_88C; /* set to 0, never read */
	/* The files are open for the learning. */
	int learning;
	/* The dictionary of the user is a CDicFileNull. */
	int dicNull;
	/* The place in the comments of a word where GetCmnt() and GetCmntDataNext() go on; the word of the latter. */
	unsigned short cmntPos;
	CTangoInfoEdit cmntTango;
	/* The next pair of words that go together (kyoki) to give. */
	int catNo;

public:
	/* The owner of the files that are made. */
	unsigned long uid;
	unsigned long gid;
};

#endif
