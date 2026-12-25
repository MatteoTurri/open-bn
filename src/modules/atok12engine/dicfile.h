/*
 * CDicFile: a dictionary file, with one of its blocks and one of its records in memory.
 */

#ifndef ATOK12ENGINE_DICFILE_H
#define ATOK12ENGINE_DICFILE_H

#include "cmnheader.h"
#include "dicheader.h"
#include "dicichion.h"
#include "diccode.h"
#include "dichinortbl.h"
#include "blockinfo.h"

/* A flag of CDicFileUser::AppendWord(): the word keeps its time. */
const int DICFILE_KEEP_TIME = (int)0x80000000;

class CListTango;
struct tagPRONOUN;
struct tagRECOUT;
struct tagSRCHPAC;

class CDicFile : public CAtokFile {
	friend class CDicSet;
	friend class CDicSetList;

public:
	CDicFile();
	virtual ~CDicFile();
	virtual int Init();
	/* Reads the tables of the file, if it is not open or if it has changed. */
	virtual int DicOpen();
	virtual int DicClose();
	virtual int DicCloseLite();
	virtual int GetDicTitle(unsigned char *title);
	/* Notes whether the file has changed since the last call. */
	virtual int CheckDic();
	/* version: ATOKVER_12 and so on; kind: DICKIND_*. */
	virtual int CheckAtokDic(int *version, unsigned long *kind);
	/* The parts of speech of all the words with a reading; result: 1 if it is there, 2 if others begin with it. */
	virtual int GetHinsi(const unsigned char *yomi, unsigned char *hinOr, unsigned long &tangokan, int &result);
	/* The record of a reading; result: 1 if it is there. */
	virtual int GetCont(const unsigned char *yomi, int &result, int loadTail);
	/* The same, but it returns the result, -1 on failure. */
	virtual int SearchKey(const unsigned char *yomi, int loadTail);
	virtual int ReadBlock(const unsigned char *yomi, int loadTail);
	virtual int ReadBlock(CDicBlock &dst, unsigned long no, int loadTail);
	/* kugiri may be 0; limit: 1 if the record may not have more words than can be offered. */
	virtual int AppendWord(const tagTANGO *tango, tagHYOKIMODE &mode, const tagKGRINF *kugiri, int limit);
	virtual int DeleteWord(const tagTANGO *tango, tagHYOKIMODE &mode);
	virtual int ChangeWord(const tagTANGO *from, const tagTANGO *to, tagHYOKIMODE &mode);
	/* Puts the record in its block and writes the block, after a division if it has no room. */
	virtual int WriteRecord(const unsigned char *yomi);
	/* The next word of a search; result: SRCHRES_* (srchpac.h), percent: how far the search is. */
	virtual int Search(tagSRCHPAC *search, tagTANGO *tango, tagKGRINF *kugiri, unsigned long &flags,
	    unsigned long *count, unsigned long *percent, tagHYOKIMODE &mode, int &result);
	virtual int SearchWord(tagTANGO *tango, unsigned char *hinsiTbl, unsigned long *kosu, tagHYOKIMODE &mode,
	    int &result);
	/* Takes the gaps away from the block `no`, BLOCK_NONE for the first one; more: 0 after the last one. */
	virtual int GabCollect(unsigned long no, unsigned long *next, int &more);
	virtual int DivideBlock(unsigned long no);
	/* Divides the first block from start on that is too large; more: 0 if there is none. */
	virtual int ExtendBlock(unsigned long start, unsigned long *next, unsigned long *percent, int &more);
	virtual int WriteNewFile(const unsigned char *title);
	virtual int AppendCmnt(const tagTANGO *tango, const tagCMNTPAC *pac, tagHYOKIMODE &mode);
	virtual int DeleteCmnt(const tagTANGO *tango, const tagCMNTPAC *pac, tagHYOKIMODE &mode);
	virtual int MergeCmnt(const tagTANGO *tango, const tagCMNTPAC *pac, tagHYOKIMODE &mode);
	/* The first comment, or the one after that of the last call if next; end: set to 1 if there are no more. */
	virtual int GetCmnt(const tagTANGO *tango, unsigned long next, tagCMNTPAC *pac, tagHYOKIMODE &mode, int &end);
	virtual int GetCatProNoun(tagPRONOUN *pronoun);
	/* What was taken back or refused is only in the dictionary of the user (CDicFileUser). */
	virtual int GetCatCancel(const unsigned short *key, const unsigned short *hyoki, unsigned char kind)
	{
		return 1;
	}
	virtual int ReviveCatCancel(const unsigned short *key, const unsigned short *hyoki, unsigned char kind)
	{
		return 1;
	}
	virtual int SetCatCancel(const unsigned short *key, const unsigned short *hyoki, unsigned char kind)
	{
		return 1;
	}
	virtual int SetCatCancelAll(const unsigned short *key, const unsigned short *hyoki) { return 1; }
	virtual int GetRecCancel(tagRECOUT *rec) { return 1; }
	virtual int ReviveRecCancel(tagRECOUT *rec) { return 1; }
	virtual int SetRecCancel(const tagRECOUT *rec, unsigned long write) { return 1; }
	virtual int LrnKakari(const tagDICGET *get, unsigned short no) { return 1; }
	virtual int LrnKakari(const tagTANGO *tango) { return 1; }
	/* The words that go together (kyoki). */
	virtual int AppendUserKyoki(tagTANGO *key, tagTANGO *target, unsigned char *frontMask, unsigned char *backMask,
	    int merge, tagHYOKIMODE &mode);
	virtual int DeleteUserKyoki(tagTANGO *key, tagTANGO *target, unsigned char *frontMask, unsigned char *backMask,
	    tagHYOKIMODE &mode);
	virtual int SearchUserKyoki(tagSRCHPAC *search, tagTANGO *key, tagTANGO *target, unsigned long *percent,
	    unsigned char *frontMask, unsigned char *backMask, tagHYOKIMODE &mode, int &result);
	virtual int SearchCatGet(tagSRCHPAC *search, tagTANGO *tango, tagCATGET *info, unsigned long *percent,
	    tagHYOKIMODE &mode, int &result);
	virtual int AppendCatGet(const tagTANGO *tango, const tagCATGET *info, int learn, tagHYOKIMODE &mode);
	virtual unsigned long GetBlockKosu() { return blockInfo.GetBlockKosu(); }
	virtual int GetUpdateFlag() { return header.GetUpdateFlag(); }
	/* Reads the next record of a search. */
	virtual int GetListRecord(tagSRCHPAC *search, unsigned long &flags, unsigned long *percent, int &result);
	/* Whether yomi is the start of the index of the block `no`. */
	int CompareNextIndex(const unsigned char *yomi, unsigned long no);
	/* Writes the block and the tables that a word can change. */
	int AppendWordEnd(const unsigned char *yomi);
	/* The record of the block after yomi, or from yomi on if first. */
	int SearchBlock(unsigned char *yomi, CDicRecord &rec, int first);
	/* first: the first reading of the new block back, cut to what tells it from `last`, the last one of front. */
	int RemakeBlockIndex(unsigned char *first, unsigned char *last, CDicBlock &front, CDicBlock &back,
	    unsigned long no);
	unsigned long GetDiskSpace();
	/* Moves away the blocks that are in the way of the tables. */
	int MoveTopBlocks();
	/* Decodes the first 64 bytes of a file of the oldest versions, where each number was rotated by 1 to 8 bits. */
	void MemoryRight(unsigned char *p);
	/* Makes the list of the words of the record that a search wants. */
	int MakeListImage(const unsigned char *hinsi, unsigned long &flags, unsigned long *count, tagHYOKIMODE &mode,
	    int &result, int inSet);
	int GetListTango(tagTANGO *tango, tagKGRINF *kugiri, unsigned long &flags, int &result);
	int GetListKyoki(tagTANGO *tango, tagCATGET *info, int &result);
	/* Changes yomi into the last reading before it. */
	static void MakeLastYomi(unsigned char *yomi);

	/* 1 if the tables are those of the file. */
	int opened;

protected:
	CCmnHeader cmnHeader;
	CDicHeader header;
	CDicIchion ichion;
	CDicCode code;
	CDicHinOrTbl hinOrTbl;
	CBlockInfo blockInfo;
	CDicRecord record;
	CDicBlock block;
	/* Where GetCmnt() goes on. */
	unsigned short cmntPos;
	/* The search: its reading, its word in listTango, its block, how many there are after the first, the first. */
	unsigned char listYomi[33];
	unsigned long listTangoNo;
	unsigned long listBlockNo;
	unsigned long listBlockKosu;
	unsigned long listBlockStart;
	CListTango *listTango;
	int listCatNo; /* the next pair of words that go together (kyoki) that SearchUserKyoki() gives */
};

#endif
