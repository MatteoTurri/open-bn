/*
 * A block of a dictionary file in memory: how it is loaded and saved, how a reading is looked for and added, and how
 * the readings are taken in their order.
 */

#include "constatok.h"
#include "constdic.h"
#include "dicblock.h"
#include "atokerror.h"
#include "dicbclist.h"
#include "memutil.h"

CDicBlock::CDicBlock()
{
	blockNo = DIC_NO_BLOCK;
	bcList = 0;
	blockList = 0;
}

CDicBlock::~CDicBlock()
{
	if (bcList)
		delete bcList;
	if (blockList)
		delete blockList;
}

/*
 * Without loadTail the contents of the records stay in the file, and the block that is in memory already is not read
 * again.
 */
int CDicBlock::Load(CAtokFile &file, tagBLOCKTBL &tbl, unsigned long no, int loadTail)
{
	if (blockNo == no && !loadTail)
		return 1;
	blockNo = DIC_NO_BLOCK;
	if (!bc.Read(file, tbl.addr, tbl.bcSize)) {
		error = bc.GetLastError();
		return 0;
	}
	if (tbl.btLinkSize) {
		if (!btLink.Read(file, tbl.addr + tbl.bcSize, tbl.btLinkSize)) {
			error = btLink.GetLastError();
			return 0;
		}
	} else {
		if (!btLink.Init()) {
			error = btLink.GetLastError();
			return 0;
		}
	}
	if (loadTail && tbl.tailSize) {
		if (!tail.Read(file, tbl.addr + tbl.bcSize + tbl.btLinkSize, tbl.tailSize, loadTail)) {
			error = tail.GetLastError();
			return 0;
		}
	} else {
		if (!tail.Init(DIC_TAIL_SIZE_MAX)) {
			error = tail.GetLastError();
			return 0;
		}
		tail.SetTailAddress(tbl.addr + tbl.bcSize + tbl.btLinkSize);
	}
	blockNo = no;
	return 1;
}

int CDicBlock::Save(CAtokFile &file, tagBLOCKTBL &tbl, int saveTail)
{
	if (!bc.Write(file, tbl.addr, tbl.bcSize)) {
		error = bc.GetLastError();
		return 0;
	}
	if (tbl.btLinkSize) {
		if (!btLink.Write(file, tbl.addr + tbl.bcSize, tbl.btLinkSize)) {
			error = btLink.GetLastError();
			return 0;
		}
	}
	if (saveTail && tbl.tailSize) {
		if (!tail.Write(file, tbl.addr + tbl.bcSize + tbl.btLinkSize, tbl.tailSize)) {
			error = tail.GetLastError();
			return 0;
		}
	}
	return 1;
}

/* Returns 0 only if the contents cannot be read. */
int CDicBlock::Search(CAtokFile &file, CDicRecord &record, CDicCode &code, int &found, int getCont)
{
	short no;

	if (blockNo == DIC_NO_BLOCK) {
		found = 0;
		return 1;
	}
	if (!bc.Search(record.GetKey(), code, &no)) {
		found = no;
		return 1;
	}
	if (!btLink.GetBcTailLinkInfo(record, no)) {
		found = 0;
		return 1;
	}
	if (getCont) {
		if (!tail.GetCont(file, record)) {
			error = tail.GetLastError();
			return 0;
		}
	}
	found = 1;
	return 1;
}

/* Makes the block `no`, without any record. */
int CDicBlock::InitBlock(unsigned long no)
{
	if (!bc.Init(DIC_BC_SIZE_MAX))
		return 0;
	if (!btLink.Init())
		return 0;
	if (!tail.Init(DIC_TAIL_SIZE_MAX))
		return 0;
	blockNo = no;
	return 1;
}

/* Adds the record, or changes the one with its reading; returns 0 if there is no room. */
int CDicBlock::AppendRecord(CDicRecord &record, CDicCode &code)
{
	short no;
	const unsigned char *key;
	unsigned long linkNo;

	key = record.GetKey();
	if (!bc.Insert(key, code, &no))
		return 0;
	if (no < 0) {
		/* The reading exists: its contents stay in place if they fit or are the last, else go to the end. */
		unsigned short oldSize;
		unsigned short addr;
		unsigned short size;

		linkNo = no * -1;
		oldSize = btLink.GetContSize(linkNo);
		addr = btLink.GetContAddr(linkNo);
		size = record.GetContSize();
		if (!btLink.IsLastContAddr(linkNo, addr) && size > oldSize)
			addr = btLink.GetTailPos();
		if (addr + size > (unsigned long)DIC_TAIL_SIZE_MAX) {
			GabCollect();
			addr = btLink.GetTailPos();
			if (addr + size > (unsigned long)DIC_TAIL_SIZE_MAX)
				return 0;
		}
		record.SetContAddr(addr);
		if (!btLink.SetBcTailLinkInfo(record, linkNo))
			return 0;
	} else {
		/* A new reading: its node gets the number of the new link, negative. */
		unsigned short addr;
		unsigned short size;

		addr = btLink.GetTailPos();
		size = record.GetContSize();
		if (addr + size > (unsigned long)DIC_TAIL_SIZE_MAX) {
			GabCollect();
			addr = btLink.GetTailPos();
			if (addr + size > (unsigned long)DIC_TAIL_SIZE_MAX)
				return 0;
		}
		record.SetContAddr(addr);
		if (!btLink.AddBcTailLinkInfo(record, &linkNo))
			return 0;
		bc.WriteBase(no, (short)linkNo * -1);
		bc.InsertEnd(linkNo);
	}
	if (!tail.SetCont(record))
		return 0;
	return 1;
}

int CDicBlock::AppendRecord(CDicRecord &record, CDicCode &code, int &full)
{
	short no;
	const unsigned char *key;
	unsigned long linkNo;

	key = record.GetKey();
	if (!bc.Insert(key, code, &no)) {
		if (no == BC_ERR_FULL)
			full = 1;
		else
			error = full; /* not the code in no, that is lost */
		return 0;
	}
	if (no < 0) {
		/* The reading exists: its contents stay in place if they fit or are the last, else go to the end. */
		unsigned short oldSize;
		unsigned short addr;
		unsigned short size;

		linkNo = no * -1;
		oldSize = btLink.GetContSize(linkNo);
		addr = btLink.GetContAddr(linkNo);
		size = record.GetContSize();
		if (!btLink.IsLastContAddr(linkNo, addr) && size > oldSize)
			addr = btLink.GetTailPos();
		if (addr + size > (unsigned long)DIC_TAIL_SIZE_MAX) {
			GabCollect();
			addr = btLink.GetTailPos();
			if (addr + size > (unsigned long)DIC_TAIL_SIZE_MAX) {
				full = 1;
				return 0;
			}
		}
		record.SetContAddr(addr);
		if (!btLink.SetBcTailLinkInfo(record, linkNo)) {
			full = 1;
			return 0;
		}
	} else {
		/* A new reading: its node gets the number of the new link, negative. */
		unsigned short addr;
		unsigned short size;

		addr = btLink.GetTailPos();
		size = record.GetContSize();
		if (addr + size > (unsigned long)DIC_TAIL_SIZE_MAX) {
			GabCollect();
			addr = btLink.GetTailPos();
			if (addr + size > (unsigned long)DIC_TAIL_SIZE_MAX) {
				full = 1;
				return 0;
			}
		}
		record.SetContAddr(addr);
		if (!btLink.AddBcTailLinkInfo(record, &linkNo)) {
			full = 1;
			return 0;
		}
		bc.WriteBase(no, (short)linkNo * -1);
		bc.InsertEnd(linkNo);
	}
	if (!tail.SetCont(record))
		return 0;
	return 1;
}

int CDicBlock::GetCont(CAtokFile &file, CDicRecord &record)
{
	if (!tail.GetCont(file, record)) {
		error = tail.GetLastError();
		return 0;
	}
	return 1;
}

/* With first it looks from one end of the block, otherwise from the last reading found. yomi gets the new one. */
int CDicBlock::GetListWord(unsigned char *yomi, CDicRecord &record, CDicCode &code, int first, int back)
{
	int move;
	short no;
	unsigned char next[DIC_YOMI_MAX + 1];
	int cmp;

	if (!bcList) {
		bcList = new CDicBcList;
		if (!bcList) {
			error = ATOKERR_NO_MEMORY;
			return 0;
		}
	}
	if (first) {
		if (!bcList->Init(bc, code, back))
			return 0;
	}
	move = first == 0;
	for (;;) {
		if (back) {
			if (!bcList->CutDicBackYomi(bc, code, move, next, &no))
				return 0;
		} else {
			if (!bcList->CutDicYomi(bc, code, move, next, &no))
				return 0;
		}
		cmp = dStrCompare(yomi, next);
		if (((cmp < 0 || (cmp == 0 && first)) && !back) || (cmp >= 0 && back)) {
			dStrCopy(yomi, next);
			break;
		}
		move = 1;
	}
	if (!record.SetKey(yomi))
		return 0;
	if (!btLink.GetBcTailLinkInfo(record, no))
		return 0;
	if (!tail.GetCont(record))
		return 0;
	return 1;
}

int CDicBlock::GetBlockListWord(unsigned char *start, unsigned char *yomi, CDicRecord &record, CDicCode &code)
{
	int move;
	short no;
	unsigned char next[DIC_YOMI_MAX + 1];
	int cmp;

	if (!blockList) {
		blockList = new CDicBcList;
		if (!blockList) {
			error = ATOKERR_NO_MEMORY;
			return 0;
		}
	}
	if (!blockList->Init(bc, code, 0))
		return 0;
	move = 0;
	for (;;) {
		if (!blockList->CutDicYomi(bc, code, move, next, &no))
			return 0;
		cmp = dStrCompare(start, next);
		if (cmp == 0) {
			dStrCopy(yomi, next);
			break;
		} else if (cmp < 0) {
			dStrCopy(yomi, next);
			break;
		}
		move = 1;
	}
	if (!record.SetKey(yomi))
		return 0;
	if (!btLink.GetBcTailLinkInfo(record, no))
		return 0;
	if (!tail.GetCont(record))
		return 0;
	return 1;
}

int CDicBlock::GetBlockNextWord(unsigned char *start, unsigned char *yomi, CDicRecord &record, CDicCode &code)
{
	unsigned char next[DIC_YOMI_MAX + 1];
	short no;

	for (;;) {
		if (!blockList->CutDicYomi(bc, code, 1, next, &no))
			return 0;
		if (dStrCompare(start, next)) {
			dStrCopy(yomi, next);
			break;
		}
	}
	if (!record.SetKey(yomi))
		return 0;
	if (!btLink.GetBcTailLinkInfo(record, no))
		return 0;
	if (!tail.GetCont(record))
		return 0;
	return 1;
}

int CDicBlock::GabCollect()
{
	unsigned long no;
	unsigned short addr;
	unsigned short size;
	unsigned short pos;
	unsigned long kosu;
	unsigned long i;

	/* The contents in the order of their addresses, each one where the one before ends. */
	pos = 0;
	kosu = btLink.GetBtLinkIndexMax();
	for (i = 0; i < kosu; i++) {
		no = btLink.GetMovableCont(pos);
		if (no == DICBTLINK_NONE)
			break;
		addr = btLink.GetContAddr(no);
		size = btLink.GetContSize(no);
		tail.MoveCont(pos, addr, size);
		btLink.SetContAddr(no, pos);
		pos += size;
	}
	return 1;
}

/* Starts from the first reading of the block if the record has none. */
int CDicBlock::GetListWord(CDicRecord &record, CDicCode &code)
{
	int move;
	short no;
	unsigned char next[DIC_YOMI_MAX + 1];
	unsigned char yomi[DIC_YOMI_MAX + 1];
	int cmp;

	if (!bcList) {
		bcList = new CDicBcList;
		if (!bcList) {
			error = ATOKERR_NO_MEMORY;
			return 0;
		}
	}
	move = 0;
	if (dStrLength(record.GetYomi(yomi)) > 0) {
		move = 1;
	} else {
		if (!bcList->Init(bc, code, 0))
			return 0;
	}
	for (;;) {
		if (!bcList->CutDicYomi(bc, code, move, next, &no))
			return 0;
		cmp = dStrCompare(yomi, next);
		if (cmp < 0)
			break;
		move = 1;
	}
	if (!record.SetKey(next))
		return 0;
	if (!btLink.GetBcTailLinkInfo(record, no))
		return 0;
	if (!tail.GetCont(record))
		return 0;
	return 1;
}
