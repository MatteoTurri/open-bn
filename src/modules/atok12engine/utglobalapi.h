/*
 * CUTGlobalApi: the dictionaries for the dictionary utility (UT, registration of words): words, comments and pairs of
 * words that go together (kyoki; the utility calls them examples, yourei). The functions in C are in dutcreateinst.cpp.
 */

#ifndef ATOK12ENGINE_UTGLOBALAPI_H
#define ATOK12ENGINE_UTGLOBALAPI_H

#include "atokdic.h"
#include "cmntget.h"
#include "constatok.h"
#include "hyokimode.h"
#include "kgrinf.h"

struct tagSEARCH;
struct tagTANGO;

/* The error codes of the utility: the numbers of its messages. */
enum {
	UTERR_NONE = 0,
	UTERR_YOMI_TOO_LONG = 4,
	UTERR_HYOKI_TOO_LONG = 5,
	UTERR_YOMI_BAD_CHAR = 6,
	UTERR_YOMI_BAD_START = 7,
	UTERR_HYOKI_BAD_CHAR = 8,
	UTERR_FILE_NOT_FOUND = 13,
	UTERR_NOT_DIC = 14,
	UTERR_BAD_VERSION = 15,
	UTERR_OLD_DIC = 17, /* a dictionary of an older ATOK, that cannot be changed */
	UTERR_DIC = 21,
	UTERR_OTHER = 23,
	UTERR_DISK_FULL = 28,
	UTERR_BLOCK_FULL = 29,
	UTERR_RECORD_FULL = 31,
	UTERR_WORD_EXISTS = 32,
	UTERR_CANNOT_OPEN = 34,
	UTERR_WORD_NOT_FOUND = 35,
	UTERR_READONLY = 39,
	UTERR_IN_USE = 46,
	UTERR_NO_LIBRARY = 48,
	UTERR_NOT_USER_CMNT = 124,
	UTERR_CMNT_FULL = 126,
	/* UTAPIYoureiCheck(): what is wrong with the first word, and with the second one. */
	UTERR_YOUREI_NO_YOMI = 403,
	UTERR_YOUREI_NO_HYOKI = 407,
	UTERR_YOUREI_MANY_HINSI = 408,
	UTERR_YOUREI_NO_HINSI = 409,
	UTERR_YOUREI_NO_YOMI2 = 414,
	UTERR_YOUREI_NO_HYOKI2 = 418,
	UTERR_YOUREI_MANY_HINSI2 = 419,
	UTERR_YOUREI_NO_HINSI2 = 420
};

/* The numbers of dic_dll_call(), and the function of each. */
enum {
	DICDLL_GET_DLL_VERSION,
	DICDLL_CHECK_ATOK_DIC,
	DICDLL_LOCK,
	DICDLL_UNLOCK,
	DICDLL_OPEN,
	DICDLL_CLOSE,
	DICDLL_SEARCH, /* DICDLL_Search2(): nothing calls DICDLL_Search() */
	DICDLL_SEARCH_WORD,
	DICDLL_APPEND_WORD,
	DICDLL_DELETE_WORD,
	DICDLL_CHANGE_WORD,
	DICDLL_GAB_COLLECT,
	DICDLL_BLOCK_DIVIDE,
	DICDLL_BLOCK_EXTEND,
	DICDLL_END_PROC,
	DICDLL_MAKE,
	DICDLL_EX_SEARCH, /* EX: the pairs of words */
	DICDLL_EX_APPEND,
	DICDLL_EX_DELETE,
	DICDLL_EX_MERGE,
	DICDLL_CMNT_APPEND,
	DICDLL_CMNT_DELETE,
	DICDLL_CMNT_CHANGE,
	DICDLL_CMNT_GET,
	DICDLL_SEARCH2,
	DICDLL_CMNT_MERG,
	DICDLL_DICSET_UPDATE
};

/* The result of DICDLL_CheckAtokDic() for a file that can only be read. */
#define DICDLL_READONLY 11

/* What CheckTargetDicFace(), CheckTargetDic() and IsDicFile() find out about a dictionary. */
enum {
	DICFACE_OK = 0,
	DICFACE_1 = 1, /* nothing gives it; for CheckTargetDicFace() it is as DICFACE_NOT_FOUND */
	DICFACE_NOT_FOUND = 2, /* nothing gives it either */
	DICFACE_READONLY = 3,
	DICFACE_NOT_DIC = 4,
	DICFACE_IN_USE = 7
};

/* param2 of DICDLL_CHECK_ATOK_DIC and DICDLL_OPEN: the access to the file. */
#define UTACCESS_READ 0
#define UTACCESS_WRITE 1
#define UTACCESS_BOTH 2

/* param2 of DICDLL_SEARCH and DICDLL_SEARCH2: the SRCH_* of srchpac.h, or this, the same as SRCH_RESUME. */
#define UTSRCH_RESUME 6

/* tagTANGO::kind of a word to search or to delete, whatever its kind is. */
#define UTKIND_ALL (DICTANGO_SYSTEM | DICTANGO_USER | DICTANGO_AUTO)

#define DICNAME_SIZE 261

/* The sets of dictionaries of the settings, and the dictionaries of a set besides its first two. */
#define UTDICSET_KOSU 10
#define UTASSIST_KOSU 4

/* The ATOK whose settings have the set of dictionaries (DICINFO::atok). */
#define DICINFO_ATOK10 10
#define DICINFO_ATOK11 11
#define DICINFO_ATOK12 12

/* A dictionary file, or a set of dictionaries with the names of its files. */
struct DICINFO {
	int no; /* of the set, -1 for a file */
	unsigned char name[DICNAME_SIZE];
	int version; /* DICVER_* */
	unsigned long handle;
	unsigned char unk_114[12]; /* unused, but part of the layout */
	int atok; /* DICINFO_ATOK* */
	unsigned char user[DICNAME_SIZE];
	unsigned char system[DICNAME_SIZE];
	unsigned char assist[UTASSIST_KOSU][DICNAME_SIZE];
};

/* A word with room for its strings. */
struct UTTANGO {
	unsigned char yomi[66];
	unsigned short hyoki[DIC_HYOKI_SIZE];
	unsigned long hinsi;
	unsigned long kind;
	int hasCmnt;
};

/* The settings that the utility gives. Those without a comment are as in tagHYOKIMODE, with hnZnKind in three parts. */
struct ATOKSTATUS {
	/* 0x000 */ unsigned char unk_0[0x130]; /* unused, but part of the layout */
	/* 0x130 */ unsigned long okuri;
	/* 0x134 */ unsigned char unk_134[0x14]; /* unused, but part of the layout */
	/* 0x148 */ unsigned long unk_148; /* goes to param4, which nothing reads */
	/* 0x14C */ int hnZn;
	/* 0x150 */ unsigned long hnZnKind1;
	/* 0x154 */ unsigned long hnZnKind2;
	/* 0x158 */ unsigned long hnZnKind3;
	/* 0x15C */ unsigned char hanKigo[HYOKI_KIGO_SIZE];
	/* 0x186 */ unsigned char zenKigo[HYOKI_KIGO_SIZE];
	/* 0x1B0 */ unsigned char unk_1B0[0x2C]; /* unused, but part of the layout */
	/* 0x1DC */ int hnZnTangoKind;
	/* 0x1E0 */ int systemWords; /* the words are added as those of the system, not of the user */
	/* 0x1E4 */ int wordLimit;   /* the last argument of CDicManager::AppendWord() */
}; /* size = 0x1E8 */

#define TDIC_TITLE_SIZE 81
#define TDIC_PATH_SIZE 1025

/* The sets of dictionaries of the settings; the first one is the set 1 and the last one the set 0. */
struct TDICSET {
	unsigned char title[TDIC_TITLE_SIZE];
	unsigned char user[TDIC_PATH_SIZE];
	unsigned char system[TDIC_PATH_SIZE];
	unsigned char assist[UTASSIST_KOSU][TDIC_PATH_SIZE];
};

struct TDICSETS {
	short active;
	TDICSET sets[UTDICSET_KOSU];
};

struct tagTDICCHGINFO {
	short unk_0; /* unused, but part of the layout */
	TDICSETS dic;
	unsigned char unk_F36A[1030]; /* unused, but part of the layout */
};

class CUTGlobalApi {
public:
	CUTGlobalApi();
	~CUTGlobalApi();
	void StrcpyWithoutDQuote(char *dst, char *src);
	/* names: for each set the title, and the files (system, user, assist). */
	void SetAtokStatus(ATOKSTATUS *status, int activeNo, unsigned char **names, unsigned char *userName);

	/* The calls of the utility. Unless said otherwise, the result is 0, -1 or a UTERR_*. */
	int UTAPIDicOpen(unsigned char *name, int *handle, int *blockKosu, int write, int checkOnly);
	/* mode 0: gets the comments of a word, 1: puts cmnt in their place. */
	int UTAPICmntOperation(unsigned char *yomi, unsigned short *hyoki, int hinsi, int kind, int hasCmnt,
	    unsigned char *name, tagCMNTPAC *cmnt, int *kosu, int mode);
	int UTAPISearch(unsigned char *yomi, unsigned short *hyoki, int *hinsi, int *kind, tagSEARCH *search,
	    tagKGRINF *kugiri, unsigned char *hinsiTbl, int flags, int mode, int handle, int *found, int *count,
	    int *percent, int *hasKugiri, int *hasCmnt);
	/* One step: if there is more to do found is 1 and the result 0, if not found is 0 and the result 1. */
	int UTAPIGabCollect(int handle, int *next, int *found, int extend);
	int UTAPIDicClose(int handle);
	int UTAPIYoureiAppend(unsigned char *yomi, unsigned short *hyoki, unsigned char *yomi2, unsigned short *hyoki2,
	    int hinsi, int hinsi2, unsigned short frontMask, unsigned short backMask, unsigned char *name);
	/* count: 1 if the word has one part of speech, -2 if it has more, -1 if it is not there. */
	int UTAPIYoureiCheck(unsigned char *yomi, unsigned short *hyoki, int hinsi, int *kosu, unsigned char *hinsiTbl,
	    int *count, unsigned char *name, int wordNo);
	int UTAPICmntFile(unsigned char *yomi, unsigned short *hyoki, int hinsi, int kind, int handle, tagCMNTPAC *cmnt,
	    int append, int word);
	int UTAPITangoFile(unsigned char *yomi, unsigned short *hyoki, int hinsi, int handle, int append);
	int UTAPITangoAppend(unsigned char *yomi, unsigned short *hyoki, unsigned char *name, int bothCases, int hinsi);
	int UTAPITangoDelete(unsigned char *yomi, unsigned short *hyoki, unsigned char *name, int hinsi);
	int UTAPITangoChange(unsigned char *yomi, unsigned short *hyoki, unsigned char *newYomi,
	    unsigned short *newHyoki, int hinsi, int newHinsi, int kind, int newKind, int unused, unsigned char *name);
	int UTAPIMakeDic(unsigned char *name, int user, unsigned char *title);

	/* The reading as the dictionaries keep it; convert: src has full width characters. */
	int CC_Reading(unsigned char *src, unsigned char *dst, int convert);
	int ConvertHalf(unsigned char *src, unsigned char *dst);
	/* code: from Shift JIS to half-width; check: only the characters that a reading can have. */
	int khcnv(unsigned int *code, int check);
	int CheckZHCode(unsigned int *code);
	/* From Shift JIS to JIS, and from JIS to half-width (as in CConvertEngine). */
	unsigned short mconve(unsigned short c);
	int sconve(unsigned short *code);
	int cdchk(unsigned char c);

	int dic_check(DICINFO *info, int *err, int access);
	int CheckTargetDicFace(DICINFO *info, int access, int useAtok);
	int CheckTargetDic(DICINFO *info, int access);
	int SetDicSet(CAtokDic *dic, tagTDICCHGINFO *setting);
	int IsDicFile(CAtokDic *dic, DICINFO *info, int access);
	int aut_cmpyomi(unsigned char *a, unsigned char *b);
	int aut_cmphyokiw(unsigned short *a, unsigned short *b);
	/* The number of the set with the title info->name, whose files go in info; -1 if there is none. */
	int GetDicSetNameNo(DICINFO *info, int useAtok);
	int CheckDicSetName(unsigned char *name);
	int ssGetDicSetNameNo(DICINFO *info, int useAtok);
	int CheckHyokiw(unsigned short *hyoki, int *pos);

	/* no: DICDLL_*. */
	int dic_dll_call(int no, int *err, CAtokDic *dic, CAtokDic *dic2, tagCMNTPAC *cmnt, tagCMNTPAC *cmnt2);
	int exchange_errormsg(int error);
	int tango_apnd(CAtokDic *dic, int *bothCases, int *failed, int *err);
	int reverse_yomi(char *yomi);
	void SetTangoSet1PreDllCall(tagTANGO *dst, UTTANGO *src);
	void SetDicSetPreDllCall(tagUTPAC *pac, tagDICSET *dicSet);
	void SetSearchPreDLLCall(tagSEARCH *search);
	void SetSearchHinsiSet(unsigned char *dst);
	int CheckReading(unsigned char *yomi);
	int CheckStartReading(unsigned char c);

	int DICDLL_GetDllVersion(CAtokDic *dic);
	int DICDLL_CheckAtokDic(CAtokDic *dic);
	int DICDLL_Lock(CAtokDic *dic);
	int DICDLL_UnLock(CAtokDic *dic);
	int DICDLL_Open(CAtokDic *dic);
	int DICDLL_Close(CAtokDic *dic);
	int DICDLL_Search(CAtokDic *dic);
	int DICDLL_AppendWord(CAtokDic *dic);
	int DICDLL_DeleteWord(CAtokDic *dic);
	int DICDLL_SearchWord(CAtokDic *dic);
	int DICDLL_ChangeWord(CAtokDic *dic);
	int DICDLL_GabCollect(CAtokDic *dic);
	int DICDLL_BlockDivide(CAtokDic *dic);
	int DICDLL_BlockExtend(CAtokDic *dic);
	int DICDLL_EndProc(CAtokDic *dic);
	int DICDLL_Make(CAtokDic *dic);
	/* found: one bit for each part of speech, from the first one, with which the word is there already. */
	int CheckOldKoyu(CAtokDic *dic, UTTANGO *word, int hinsi, int *found);
	int CheckOldSetubigo(CAtokDic *dic, UTTANGO *word, int *found);
	int DICDLL_CmntAppend(CAtokDic *dic, tagCMNTPAC *cmnt);
	int DICDLL_CmntDelete(CAtokDic *dic, tagCMNTPAC *cmnt);
	int DICDLL_CmntChange(CAtokDic *dic, tagCMNTPAC *from, tagCMNTPAC *to);
	int DICDLL_CmntGet(CAtokDic *dic, tagCMNTPAC *cmnt);
	int DICDLL_Search2(CAtokDic *dic);
	int DICDLL_CmntMerg(CAtokDic *dic, tagCMNTPAC *cmnt);
	int DICDLL_DicsetUpdate(CAtokDic *dic);
	int DICDLL_ExSearch(CAtokDic *dic);
	int DICDLL_ExAppend(CAtokDic *dic);
	int DICDLL_ExDelete(CAtokDic *dic);
	int DICDLL_ExMerge(CAtokDic *dic, CAtokDic *dic2);
	int wstrcpy(unsigned short *dst, unsigned short *src);

private:
	/* From here to error: the arguments and the results of dic_dll_call(). */
	int found; /* tagUTPAC::found */
	int unk_4; /* unused, but part of the layout */
	DICINFO info;
	unsigned long handle;
	UTTANGO tango;
	UTTANGO tango2;
	unsigned char frontMask[3];
	unsigned char backMask[3];
	unsigned char searchFirst[65];
	unsigned char searchLast[65];
	unsigned char searchCurrent[65];
	unsigned char unk_9B9[7]; /* unused, but part of the layout */
	unsigned char hinsiTbl[HINSI_KOSU + 1];
	/* What they are depends on the call. Nothing reads param4. */
	int param1;
	int param2;
	int param3;
	int param4;
	int unk_9FC; /* unused, but part of the layout */
	int hasKugiri;
	unsigned char unk_A04[8]; /* unused, but part of the layout */
	/* Where the next step of DICDLL_ExSearch() or DICDLL_ExMerge() begins; nextTango2 is set, never read. */
	UTTANGO nextTango;
	UTTANGO nextTango2;
	tagKGRINF kugiri;
	int error; /* ATOKERR_* */

	ATOKSTATUS status;
	/* The dictionaries with the sets of ATOK 12, of ATOK 10 and of ATOK 11. */
	CAtokDic dic12;
	CAtokDic *pdic12;
	CAtokDic dic10;
	CAtokDic *pdic10;
	CAtokDic dic11;
	CAtokDic *pdic11;
	/* The sets themselves; only those of ATOK 12 are filled. */
	tagTDICCHGINFO setting12;
	tagTDICCHGINFO *psetting12;
	tagTDICCHGINFO setting10;
	tagTDICCHGINFO *psetting10;
	tagTDICCHGINFO setting11;
	tagTDICCHGINFO *psetting11;
	/* The owner of the files that are made. */
	unsigned long uid;
	unsigned long gid;
};

#endif
