/*
 * CDicBlock: a block of a dictionary file, the records whose readings are between two limits: the trie of the readings
 * (CDicBc), the links to the contents (CDicBtLink) and the contents (CDicTail), one after the other. dicheader.h says
 * how the whole file is made.
 */

#ifndef ATOK12ENGINE_DICBLOCK_H
#define ATOK12ENGINE_DICBLOCK_H

#include "dicbc.h"
#include "dicbtlink.h"
#include "dictail.h"

class CDicBcList;

/* Nothing uses these. */
const int DICBLOCK_00 = 3;
const int DICBLOCK_01 = 3;
const int DICBLOCK_02 = 2;
const int DICBLOCK_03 = 1;
const int DICBLOCK_04 = 0;

/* A block in the table of the blocks (CBlockInfo); in the file an entry has 30 bytes, in this order. */
struct tagBLOCKTBL {
	unsigned char index[16]; /* its first reading, or the beginning of it */
	unsigned long addr;
	unsigned short bcSize;
	unsigned short btLinkSize;
	unsigned short tailSize;
	unsigned short gabSize; /* the free bytes after the block */
	short linkNo; /* the next block in the file; for the last one, the number of the blocks */
};

class CDicBlock {
public:
	CDicBlock();
	~CDicBlock();
	virtual int Load(CAtokFile &file, tagBLOCKTBL &tbl, unsigned long no, int loadTail);
	virtual int Save(CAtokFile &file, tagBLOCKTBL &tbl, int saveTail);
	/* found: 1 if the block has the reading of the record, 2 if it is the start of others, else 0. */
	virtual int Search(CAtokFile &file, CDicRecord &record, CDicCode &code, int &found, int getCont);
	int InitBlock(unsigned long no);
	int AppendRecord(CDicRecord &record, CDicCode &code);
	/* full: set to 1 if the block has no room. */
	int AppendRecord(CDicRecord &record, CDicCode &code, int &full);
	int GetCont(CAtokFile &file, CDicRecord &record);
	/* The record after yomi, or before it if back; first: yomi itself is good too. */
	int GetListWord(unsigned char *yomi, CDicRecord &record, CDicCode &code, int first, int back);
	/* The first record from start on. */
	int GetBlockListWord(unsigned char *start, unsigned char *yomi, CDicRecord &record, CDicCode &code);
	/* The record after the one of the last call whose reading is not start. */
	int GetBlockNextWord(unsigned char *start, unsigned char *yomi, CDicRecord &record, CDicCode &code);
	/* Moves the contents together. */
	int GabCollect();
	/* The record after the one in record. */
	int GetListWord(CDicRecord &record, CDicCode &code);
	unsigned long GetBlockNo() const { return blockNo; }
	unsigned short GetBcSize() { return bc.GetBcSize(); }
	unsigned short GetBtLinkSize() { return btLink.GetBtLinkSize(); }
	unsigned short GetTailSize() { return btLink.GetTailSize(); }
	unsigned long GetLastError() const { return error; }
	int IsTailLoaded() { return tail.IsLoaded(); }

private:
	/* DIC_NO_BLOCK if there is none. */
	unsigned long blockNo;
	CDicBc bc;
	CDicBtLink btLink;
	CDicTail tail;
	unsigned long error;
	CDicBcList *bcList;
	CDicBcList *blockList;
};

#endif
