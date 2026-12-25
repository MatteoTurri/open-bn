/*
 * CBlockInfo: the table of the blocks of a dictionary file.
 *
 * The blocks are kept in the order of their first reading (index); in the file they are in the order of the links, that
 * begins with blockNoTop. After every block there is a gap (gab), where the block can grow. The table has one entry
 * more, for the end of the last block.
 */

#ifndef ATOK12ENGINE_BLOCKINFO_H
#define ATOK12ENGINE_BLOCKINFO_H

#include "dicblock.h"
#include "dictable.h"

/*
 * GAB_SIZE is the gap before a new block, whose address is then the next multiple of UNIT; without room for that, the
 * gap is divided in two. GAB_MIN is only for CalcGabSize(), that nothing calls.
 */
const unsigned short BLOCKINFO_GAB_MIN = 100;
const unsigned short BLOCKINFO_UNIT = 0x100;
const unsigned short BLOCKINFO_GAB_SIZE = 0x100;

#define BLOCK_NONE ((unsigned long)-1)

class CBlockInfo : public CDicTable {
public:
	CBlockInfo();
	CBlockInfo(unsigned long kosu, unsigned long noTop, unsigned long startAddr);
	virtual ~CBlockInfo();
	virtual int Read(CAtokFile &file, unsigned long pos, unsigned long len);
	virtual int Write(CAtokFile &file, unsigned long pos, unsigned long len);
	/* The block where yomi has its place. */
	unsigned long GetBlockNo(const unsigned char *yomi);
	int GetBlockInfo(const unsigned char *yomi, tagBLOCKTBL *info, unsigned long *no);
	int GetBlockInfo(unsigned long no, tagBLOCKTBL *info);
	int GetBlockIndex(unsigned long no, unsigned char *index);
	int SetBlockIndex(unsigned long no, const unsigned char *index);
	int SetBlockAddress(unsigned long no, unsigned long addr);
	int SetBcSize(unsigned long no, unsigned short n);
	int SetTailSize(unsigned long no, unsigned short n);
	int SetBtLinkSize(unsigned long no, unsigned short n);
	int SetGabSize(unsigned long no, unsigned short n);
	int SetLinkNo(unsigned long no, short link);
	unsigned short CalcGabSize(unsigned long no);
	/* 1, 0 or -1; the index of a block has 16 characters at most. */
	int IndexCompare(const unsigned char *a, const unsigned char *b);
	unsigned long GetLastBlockNo();
	/* Makes room for the new sizes of a block: in the gaps beside it, in another one or at the end of the file. */
	int ManageMemory(CDicBlock &block, unsigned long limit);
	/* The block before `no` in the file. */
	unsigned long GetPreBlockNo(unsigned long no);
	int IsMixup(unsigned long no, unsigned long pre, unsigned long size);
	unsigned long GetBlockSize(unsigned long no);
	/* The block with the smallest gap over size. */
	unsigned long GetAbsorbableNo(unsigned long no, unsigned long size);
	/* Joins the gaps before and after a block and puts it in the middle. */
	int Mixup(unsigned long no, unsigned long pre, unsigned long size);
	/* Moves a block in the gap after the block `to`, or before the first one if `to` is BLOCK_NONE. */
	int Absorb(unsigned long no, unsigned long pre, unsigned long to, unsigned long size);
	/* Moves a block to the end. */
	int Move(unsigned long no, unsigned long pre, unsigned long size, unsigned long limit);
	/* A new block after `no`. */
	int InsertBlockInfo(unsigned long no, unsigned char *index, CDicBlock &block);
	/* Moves the first block away, to have room for the tables before it. */
	int MoveTopBlock(unsigned long limit);
	int RemakeBlockInfo(CDicBlock &block, unsigned long no);
	void CutLastGab();
	/* Deletes an empty block; no is the number of another one, that can change. */
	int DeleteNoUseBlock(unsigned long *no);
	void SetBlockKosu(unsigned long n);
	/* A table with empty blocks; index: their indexes, 16 bytes each, ended by an empty one. */
	int SetBlockInfo(const unsigned char *index);
	unsigned short GetBcSizeMax();
	unsigned short GetBtLinkSizeMax();
	unsigned short GetTailSizeMax();
	unsigned char *GetBlockIndex(unsigned long no) const { return table[no].index; }
	unsigned long GetBlockAddress(unsigned long no) const { return table[no].addr; }
	unsigned short GetBcSize(unsigned long no) const { return table[no].bcSize; }
	unsigned short GetBtLinkSize(unsigned long no) const { return table[no].btLinkSize; }
	unsigned short GetTailSize(unsigned long no) const { return table[no].tailSize; }
	unsigned short GetGabSize(unsigned long no) const { return table[no].gabSize; }
	short GetLinkNo(unsigned long no) const { return table[no].linkNo; }
	unsigned long GetBlockKosu() const { return blockKosu; }
	unsigned long GetBlockNoTop() const { return blockNoTop; }
	tagBLOCKTBL *GetBlockTbl(unsigned long no) const { return &table[no]; }
	void SetBlockNoTop(unsigned long no) { blockNoTop = no; }
	void SetDicStartAddr(unsigned long addr) { dicStartAddr = addr; }

private:
	tagBLOCKTBL *table;
	unsigned long blockKosu;
	unsigned long blockNoTop;
	/* Where the blocks begin in the file. */
	unsigned long dicStartAddr;
};

#endif
