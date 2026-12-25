/*
 * CDicHeader: the header of a dictionary file, and here is how such a file is made. Every number has its high byte
 * first, but for those of CKyokiBuf and for the sizes in a record (diccontedit.h).
 *
 *   0x000  what begins every file of JustSystems (CCmnHeader), in the first 0x80 bytes
 *   0x100  this header: the limits of the format, the counters, the address and the size of each table (DICTABLE_*)
 *   0x200  what there is for the readings of one character (CDicIchion)
 *   0x500  the code of each character in the tries (CDicCode)
 *   0x700  only in the dictionary of the user: the words not to be offered together (CKyokiBuf); the corrections that
 *          were taken back (CRecoverBuf), at 0xB00; the cancelled exceptions (CAtokList), at 0xF00
 *   then   the sets of parts of speech (CDicHinOrTbl), at 0x1300 for the user and at 0x700 in the other dictionaries;
 *          the table of the blocks (CBlockInfo); the blocks
 *
 * A record is a reading (yomi) with all its words. A block (CDicBlock) has the records between two readings, in three
 * parts. The trie of the readings (CDicBc) ends each one with the number of its record. The link of that number
 * (CDicBtLink) has a summary, to know what there is without the words, and the place of the contents in the last part,
 * the tail (CDicTail). The contents (CDicContEdit) are the words, each one a CTangoInfoEdit: the written form (hyoki),
 * the parts of speech (hinsi, CDicHinsi) and what else is known of it.
 */

#ifndef ATOK12ENGINE_DICHEADER_H
#define ATOK12ENGINE_DICHEADER_H

#include "dictable.h"

const int DICHEADER_SIZE = 0x100;
/* The first part is written only with the file (ro = read only); the counters and the tables after it change. */
const int DICHEADER_RO_SIZE = 0x40;
const int DICHEADER_RW_POS = 0x40;
const int DICHEADER_RESERVED_SIZE = 0x24;
const int DICHEADER_TABLE_SIZE = 0x80;
const int DICHEADER_03 = 0x100; /* nothing uses it */
const int DICHEADER_TABLE_KOSU = 0x10;
/* The size of the table of the blocks is a multiple of it. */
const int DICHEADER_TABLE_STEP = 0x400;

/* catLearnID and recOutID: the engine writes and reads them, but does not look at them. */
const unsigned short DICHEADER_CAT_LEARN_ID = 0x2001;
const unsigned short DICHEADER_REC_OUT_ID = 0x3001;
/*
 * The meanings (imi) of the names: of a person (family, given, other), of a place, of an organization, of a product;
 * any person.
 */
const unsigned short DICHEADER_MA_NAME_SEI = 0x1001;
const unsigned short DICHEADER_MA_NAME_MEI = 0x1002;
const unsigned short DICHEADER_MA_NAME_ETC = 0x1003;
const unsigned short DICHEADER_MA_PLACE = 0x1101;
const unsigned short DICHEADER_MA_SYSTEM = 0x1201;
const unsigned short DICHEADER_MA_GOODS = 0x1301;
const unsigned short DICHEADER_MA_HUMAN_ALL = 0x10FF;

/* The tables of the file; the blocks follow the last one. */
enum {
	DICTABLE_HEADER = 0,
	DICTABLE_ICHION = 1,
	DICTABLE_CODE = 2,
	/* The next three are only in the dictionary of the user: in the others their address and size are 0. */
	DICTABLE_CATCANCEL = 3,
	DICTABLE_RECCANCEL = 4,
	DICTABLE_EXC = 5,
	DICTABLE_HINOR = 6,
	DICTABLE_BLOCKINFO = 7,
	DICTABLE_BLOCKS = 8
};

/* The kinds of dictionaries: one that comes with the engine, the one of the user. */
enum {
	DICKIND_SYSTEM = 0,
	DICKIND_USER = 1
};

/* The place of a table in the file. */
struct tagDICTABLE {
	unsigned long addr;
	unsigned long size;
};

class CDicHeader : public CDicTable {
public:
	CDicHeader();
	virtual ~CDicHeader();
	virtual int Read(CAtokFile &file, unsigned long pos, unsigned long len);
	/* Writes only the part that changes. */
	virtual int Write(CAtokFile &file, unsigned long pos, unsigned long len);
	int WriteAll(CAtokFile &file, unsigned long pos, unsigned long len);
	virtual int Init();
	int SetDicTableCtr(unsigned short n);
	int SetHinOrKosu(unsigned short n);
	int SetBlockKosu(unsigned short n);
	int SetBlockNoTop(unsigned short n);
	int SetBcSizeMax(unsigned short n);
	int SetBtLinkSizeMax(unsigned short n);
	int SetTailSizeMax(unsigned short n);
	int SetTimeInfo(unsigned long time);
	int SetDicTime(unsigned long low, unsigned long high);
	unsigned char *GetROData(unsigned char *buf);
	unsigned char *GetData(unsigned char *buf);
	void SetData(const unsigned char *buf);
	int GetDicTable(CAtokFile &file, CDicTable &table, unsigned long id);
	int SetDicTable(CAtokFile &file, CDicTable &table, unsigned long id);
	/* Makes room in the table id for size bytes by moving the tables after it; 0 if there is no need. */
	int CheckTopBlockMove(unsigned long size, unsigned long id);
	unsigned long GetDicTableAddr(unsigned long id) const { return dicTable[id].addr; }
	void SetDicTableAddr(unsigned long id, unsigned long addr) { dicTable[id].addr = addr; }
	unsigned long GetDicTableSize(unsigned long id) const { return dicTable[id].size; }
	void SetDicTableSize(unsigned long id, unsigned long n) { dicTable[id].size = n; }
	unsigned short GetYomiLen() const { return yomiLen; }
	unsigned short GetHyokiLen() const { return hyokiLen; }
	unsigned short GetHinsiLen() const { return hinsiLen; }
	unsigned short GetBtLinkLen() const { return btLinkLen; }
	unsigned short GetYomiEnd() const { return yomiEnd; }
	unsigned short GetIndexLen() const { return indexLen; }
	unsigned short GetHinOrLen() const { return hinOrLen; }
	unsigned short GetHinOrKosuLimit() const { return hinOrKosuLimit; }
	unsigned short GetBlockKosuLimit() const { return blockKosuLimit; }
	unsigned short GetBcSizeLimit() const { return bcSizeLimit; }
	unsigned short GetBtLinkSizeLimit() const { return btLinkSizeLimit; }
	unsigned short GetTailSizeLimit() const { return tailSizeLimit; }
	unsigned short GetContSizeLimit() const { return contSizeLimit; }
	unsigned short GetCatLearnID() const { return catLearnID; }
	unsigned short GetRecOutID() const { return recOutID; }
	unsigned short GetMANameSei() const { return maNameSei; }
	unsigned short GetMANameMei() const { return maNameMei; }
	unsigned short GetMANameEtc() const { return maNameEtc; }
	unsigned short GetMAPlace() const { return maPlace; }
	unsigned short GetMASystem() const { return maSystem; }
	unsigned short GetMAGoods() const { return maGoods; }
	unsigned short GetMAHumanAll() const { return maHumanAll; }
	unsigned short GetDicKind() const { return dicKind; }
	void SetDicKind(unsigned short kind) { dicKind = kind; }
	unsigned short GetDicTableCtr() const { return dicTableCtr; }
	unsigned short GetHinOrKosu() const { return hinOrKosu; }
	unsigned short GetBlockKosu() const { return blockKosu; }
	unsigned short GetBlockNoTop() const { return blockNoTop; }
	unsigned short GetBcSizeMax() const { return bcSizeMax; }
	unsigned short GetBtLinkSizeMax() const { return btLinkSizeMax; }
	unsigned short GetTailSizeMax() const { return tailSizeMax; }
	unsigned long GetTimeInfo() const { return timeInfo; }
	unsigned long GetDicTimeLow() const { return dicTimeLow; }
	unsigned long GetDicTimeHigh() const { return dicTimeHigh; }
	int GetUpdateFlag() const { return updateFlag; }
	void SetUpdateFlag(int flag) { updateFlag = flag; }

private:
	/* The first part: the sizes and the limits of the format, two IDs, the meanings of the names, DICKIND_*. */
	unsigned short yomiLen;
	unsigned short hyokiLen;
	unsigned short hinsiLen;
	unsigned short btLinkLen;
	unsigned short yomiEnd;
	unsigned short indexLen;
	unsigned short hinOrLen;
	unsigned short hinOrKosuLimit;
	unsigned short blockKosuLimit;
	unsigned short bcSizeLimit;
	unsigned short btLinkSizeLimit;
	unsigned short tailSizeLimit;
	unsigned short contSizeLimit;
	unsigned short catLearnID;
	unsigned short recOutID;
	unsigned short maNameSei;
	unsigned short maNameMei;
	unsigned short maNameEtc;
	unsigned short maPlace;
	unsigned short maSystem;
	unsigned short maGoods;
	unsigned short maHumanAll;
	unsigned short dicKind;

	/* The second part. */
	unsigned short dicTableCtr;
	unsigned short hinOrKosu;
	unsigned short blockKosu;
	unsigned short blockNoTop; /* the first block in the file */
	/* The largest of each part of a block. */
	unsigned short bcSizeMax;
	unsigned short btLinkSizeMax;
	unsigned short tailSizeMax;
	/* It goes up each time that a word is used, and becomes the time of the word: the latest has the greatest. */
	unsigned long timeInfo;
	/* Always 0. */
	unsigned long dicTimeLow;
	unsigned long dicTimeHigh;
	int updateFlag; /* 1 after a record was written */
	unsigned char reserved[DICHEADER_RESERVED_SIZE];
	tagDICTABLE dicTable[DICHEADER_TABLE_KOSU];
};

#endif
