/*
 * The table of the blocks of a dictionary file: reading and writing it, finding the block of a reading, and the place
 * of the blocks in the file as they grow, are divided or are deleted.
 */

#include "constatok.h"
#include "constdic.h"
#include "blockinfo.h"
#include "atokerror.h"
#include "memutil.h"

/* A range of blocks of this size or less is not divided again: its indexes are read one by one. */
#define SEARCH_RANGE_MIN 10

/* The size of a CDicBc without readings. */
#define BC_SIZE_EMPTY 12

CBlockInfo::CBlockInfo()
{
	blockKosu = 0;
	blockNoTop = 0;
	dicStartAddr = 0;
	table = 0;
}

CBlockInfo::CBlockInfo(unsigned long kosu, unsigned long noTop, unsigned long startAddr)
{
	blockKosu = kosu;
	blockNoTop = noTop;
	dicStartAddr = startAddr;
	table = 0;
}

CBlockInfo::~CBlockInfo()
{
	if (table)
		delete[] table;
}

int CBlockInfo::Read(CAtokFile &file, unsigned long pos, unsigned long len)
{
	unsigned char *buf;
	unsigned long addr;
	unsigned short size;

	if (!file.Seek(pos)) {
		error = file.GetLastError();
		return 0;
	}
	buf = new unsigned char[len];
	if (!buf) {
		error = ATOKERR_NO_MEMORY;
		return 0;
	}
	if (!file.Read(buf, len)) {
		error = file.GetLastError();
		delete[] buf;
		return 0;
	}
	if (!table) {
		table = new tagBLOCKTBL[blockKosu + 1];
		if (!table) {
			error = ATOKERR_NO_MEMORY;
			delete[] buf;
			return 0;
		}
	}

	unsigned char *p = buf;
	for (unsigned long i = 0; i < blockKosu + 1; i++) {
		dCopyMemory(table[i].index, p, DIC_BLOCKINDEX_SIZE);
		p += DIC_BLOCKINDEX_SIZE;
		addr = p[0];
		addr = (addr * 0x100 & 0xFF00) + p[1];
		addr = (addr * 0x100 & 0xFFFF00) + p[2];
		addr = (addr * 0x100 & 0xFFFFFF00) + p[3];
		table[i].addr = addr;
		p += 4;
		size = p[0];
		size = (size * 0x100 & 0xFF00) + p[1];
		table[i].bcSize = size;
		p += 2;
		size = p[0];
		size = (size * 0x100 & 0xFF00) + p[1];
		table[i].btLinkSize = size;
		p += 2;
		size = p[0];
		size = (size * 0x100 & 0xFF00) + p[1];
		table[i].tailSize = size;
		p += 2;
		size = p[0];
		size = (size * 0x100 & 0xFF00) + p[1];
		table[i].gabSize = size;
		p += 2;
		size = p[0];
		size = (size * 0x100 & 0xFF00) + p[1];
		table[i].linkNo = size;
		p += 2;
	}
	delete[] buf;
	return 1;
}

int CBlockInfo::Write(CAtokFile &file, unsigned long pos, unsigned long len)
{
	unsigned char *buf;
	unsigned char *p;
	unsigned long addr;
	unsigned short size;

	buf = new unsigned char[len];
	if (!buf) {
		error = ATOKERR_NO_MEMORY;
		return 0;
	}
	p = buf;
	for (unsigned long i = 0; i < blockKosu + 1; i++) {
		dCopyMemory(p, table[i].index, DIC_BLOCKINDEX_SIZE);
		p += DIC_BLOCKINDEX_SIZE;
		addr = table[i].addr;
		*p++ = addr >> 24;
		*p++ = addr >> 16;
		*p++ = addr >> 8;
		*p++ = addr;
		size = table[i].bcSize;
		*p++ = size / 0x100 & 0xFF;
		*p++ = size & 0xFF;
		size = table[i].btLinkSize;
		*p++ = size / 0x100 & 0xFF;
		*p++ = size & 0xFF;
		size = table[i].tailSize;
		*p++ = size / 0x100 & 0xFF;
		*p++ = size & 0xFF;
		size = table[i].gabSize;
		*p++ = size / 0x100 & 0xFF;
		*p++ = size & 0xFF;
		size = table[i].linkNo;
		*p++ = size / 0x100 & 0xFF;
		*p++ = size & 0xFF;
	}
	dZeroMemory(p, len - (p - buf));
	if (!file.Seek(pos)) {
		error = file.GetLastError();
		delete[] buf;
		return 0;
	}
	if (!file.Write(buf, len)) {
		error = file.GetLastError();
		delete[] buf;
		return 0;
	}
	changed = 0;
	delete[] buf;
	return 1;
}

/* Returns BLOCK_NONE, with the error set, if yomi begins with a space or a lower code. */
unsigned long CBlockInfo::GetBlockNo(const unsigned char *yomi)
{
	unsigned char index[32];
	unsigned long low = 0;
	unsigned long mid;
	unsigned long high = blockKosu;
	unsigned long n;
	long cmp;

	if (yomi[0] <= ' ') {
		error = ATOKERR_KEY_BAD_START;
		return BLOCK_NONE;
	}
	for (;;) {
		if ((n = high - low) <= SEARCH_RANGE_MIN)
			break;
		mid = (low + high) / 2;
		GetBlockIndex(mid, index);
		if ((cmp = IndexCompare(index, yomi)) > 0)
			high = mid;
		else if (cmp < 0)
			low = mid;
		else
			return mid;
	}

	unsigned long i = 0;
	while (i < n) {
		GetBlockIndex(low + i, index);
		if (IndexCompare(index, yomi) > 0)
			break;
		else
			i++;
	}
	return low + i - 1;
}

int CBlockInfo::GetBlockInfo(const unsigned char *yomi, tagBLOCKTBL *info, unsigned long *no)
{
	unsigned long n;

	if (!info)
		return 0;
	n = GetBlockNo(yomi);
	if (n == BLOCK_NONE)
		return 0;
	dCopyMemory(info->index, table[n].index, DIC_BLOCKINDEX_SIZE);
	info->addr = table[n].addr;
	info->bcSize = table[n].bcSize;
	info->btLinkSize = table[n].btLinkSize;
	info->tailSize = table[n].tailSize;
	info->gabSize = table[n].gabSize;
	info->linkNo = table[n].linkNo;
	*no = n;
	return 1;
}

int CBlockInfo::GetBlockInfo(unsigned long no, tagBLOCKTBL *info)
{
	if (!info)
		return 0;
	dCopyMemory(info->index, table[no].index, DIC_BLOCKINDEX_SIZE);
	info->addr = table[no].addr;
	info->bcSize = table[no].bcSize;
	info->btLinkSize = table[no].btLinkSize;
	info->tailSize = table[no].tailSize;
	info->gabSize = table[no].gabSize;
	info->linkNo = table[no].linkNo;
	return 1;
}

/* index has one byte more, for the end. The end of the table, whose index is empty, comes after every reading. */
int CBlockInfo::GetBlockIndex(unsigned long no, unsigned char *index)
{
	if (!index)
		return 0;
	index[DIC_BLOCKINDEX_SIZE] = 0;
	dCopyMemory(index, table[no].index, DIC_BLOCKINDEX_SIZE);
	if (index[0] == 0)
		index[0] = DIC_YOMI_END;
	return 1;
}

int CBlockInfo::SetBlockIndex(unsigned long no, const unsigned char *index)
{
	if (!index)
		return 0;
	dZeroMemory(table[no].index, DIC_BLOCKINDEX_SIZE);
	dCopyMemory(table[no].index, index, DIC_BLOCKINDEX_SIZE);
	return 1;
}

int CBlockInfo::SetBlockAddress(unsigned long no, unsigned long addr)
{
	table[no].addr = addr;
	return 1;
}

int CBlockInfo::SetBcSize(unsigned long no, unsigned short n)
{
	table[no].bcSize = n;
	return 1;
}

int CBlockInfo::SetTailSize(unsigned long no, unsigned short n)
{
	table[no].tailSize = n;
	return 1;
}

int CBlockInfo::SetBtLinkSize(unsigned long no, unsigned short n)
{
	table[no].btLinkSize = n;
	return 1;
}

int CBlockInfo::SetGabSize(unsigned long no, unsigned short n)
{
	table[no].gabSize = n;
	return 1;
}

int CBlockInfo::SetLinkNo(unsigned long no, short link)
{
	table[no].linkNo = link;
	return 1;
}

unsigned short CBlockInfo::CalcGabSize(unsigned long no)
{
	unsigned long end;
	unsigned long rest;

	end = table[no].addr + table[no].bcSize + table[no].btLinkSize + table[no].tailSize + BLOCKINFO_GAB_MIN;
	rest = end & 0xFF;
	return BLOCKINFO_UNIT + BLOCKINFO_GAB_MIN - rest;
}

int CBlockInfo::IndexCompare(const unsigned char *a, const unsigned char *b)
{
	for (unsigned long i = 0; i < DIC_BLOCKINDEX_SIZE; i++) {
		if (a[i] > b[i])
			return 1;
		else if (a[i] < b[i])
			return -1;
		else if (a[i] == 0)
			return 0;
	}
	return 0;
}

/* Returns the number of the entry for the end, not that of a block. */
unsigned long CBlockInfo::GetLastBlockNo()
{
	unsigned long no;

	for (no = 0; table[no].linkNo != DIC_NO_BLOCK; no++)
		;
	return no;
}

/* limit: the free bytes of the disk, which Move() does not look at. */
int CBlockInfo::ManageMemory(CDicBlock &block, unsigned long limit)
{
	unsigned long no;
	int grow;
	unsigned long pre;
	unsigned long to;

	no = block.GetBlockNo();
	grow = block.GetBcSize() + block.GetBtLinkSize() + block.GetTailSize() - GetBlockSize(no);
	if (grow < 0) {
		/* What the block gives back goes to its gap. */
		table[no].bcSize = block.GetBcSize();
		table[no].btLinkSize = block.GetBtLinkSize();
		table[no].tailSize = block.GetTailSize();
		table[no].gabSize += grow * -1;
		return 1;
	}
	pre = GetPreBlockNo(no);
	if (IsMixup(no, pre, grow)) {
		Mixup(no, pre, grow);
	} else if (table[blockNoTop].addr - dicStartAddr >= GetBlockSize(no) + grow) {
		Absorb(no, pre, BLOCK_NONE, grow);
	} else {
		to = GetAbsorbableNo(no, GetBlockSize(no) + grow);
		if (to == BLOCK_NONE) {
			if (!Move(no, pre, grow, limit))
				return 0;
		} else {
			Absorb(no, pre, to, grow);
		}
	}
	table[no].bcSize = block.GetBcSize();
	table[no].btLinkSize = block.GetBtLinkSize();
	table[no].tailSize = block.GetTailSize();
	return 1;
}

unsigned long CBlockInfo::GetPreBlockNo(unsigned long no)
{
	if (no == blockNoTop)
		return BLOCK_NONE;
	for (unsigned long i = 0; i < blockKosu + 1; i++) {
		if (table[i].linkNo == (short)no)
			return i;
	}
	return BLOCK_NONE;
}

/*
 * Whether the gaps beside a block have room for it to grow. In this function and in those that move a block, pre is the
 * block before it in the file, BLOCK_NONE if it is the first, and size is by how many bytes it grows.
 */
int CBlockInfo::IsMixup(unsigned long no, unsigned long pre, unsigned long size)
{
	unsigned short gab = table[no].gabSize;

	if (pre != BLOCK_NONE) {
		if (gab + table[pre].gabSize >= size)
			return 1;
	} else {
		if (gab + table[blockNoTop].addr - dicStartAddr >= size)
			return 1;
	}
	return 0;
}

unsigned long CBlockInfo::GetBlockSize(unsigned long no)
{
	return table[no].bcSize + table[no].btLinkSize + table[no].tailSize;
}

unsigned long CBlockInfo::GetAbsorbableNo(unsigned long no, unsigned long size)
{
	unsigned long i = blockNoTop;
	unsigned long found = BLOCK_NONE;
	unsigned short gabMin = 0;
	unsigned long n = 0;

	while (i != BLOCK_NONE && n < blockKosu + 1) {
		if (i != no && table[i].gabSize > size && (table[i].gabSize < gabMin || gabMin == 0)) {
			found = i;
			gabMin = table[i].gabSize;
		}
		i = table[i].linkNo;
		n++;
	}
	return found;
}

int CBlockInfo::Mixup(unsigned long no, unsigned long pre, unsigned long size)
{
	unsigned long gab;

	if (pre == BLOCK_NONE) {
		gab = table[no].addr - dicStartAddr + table[no].gabSize - size;
		table[no].addr = dicStartAddr + gab / 2;
	} else {
		gab = table[no].gabSize + table[pre].gabSize - size;
		table[pre].gabSize = gab / 2;
		table[no].addr = table[pre].addr + GetBlockSize(pre) + gab / 2;
	}
	table[no].gabSize = gab - gab / 2;
	return 1;
}

int CBlockInfo::Absorb(unsigned long no, unsigned long pre, unsigned long to, unsigned long size)
{
	unsigned long gab;
	unsigned long link = table[no].linkNo;

	if (to == BLOCK_NONE) {
		gab = table[blockNoTop].addr - dicStartAddr - (GetBlockSize(no) + size);
		table[no].addr = dicStartAddr + gab / 2;
		table[no].linkNo = blockNoTop;
		blockNoTop = no;
	} else {
		gab = table[to].gabSize - (GetBlockSize(no) + size);
		table[to].gabSize = gab / 2;
		table[no].addr = table[to].addr + GetBlockSize(to) + gab / 2;
		table[no].linkNo = table[to].linkNo;
		table[to].linkNo = no;
	}
	if (pre != BLOCK_NONE) {
		table[pre].gabSize += GetBlockSize(no) + table[no].gabSize;
		table[pre].linkNo = link;
	} else {
		blockNoTop = link;
	}
	table[no].gabSize = gab - gab / 2;
	return 1;
}

int CBlockInfo::Move(unsigned long no, unsigned long pre, unsigned long size, unsigned long limit)
{
	unsigned long gab;
	unsigned long link = table[no].linkNo;

	/* Already the last one: it stays so, with new gaps beside it. */
	if (link == blockKosu) {
		if (pre != BLOCK_NONE) {
			gab = table[pre].gabSize + table[no].bcSize + size;
			table[pre].gabSize = gab / 2;
			table[no].addr = table[pre].addr + GetBlockSize(pre) + table[pre].gabSize;
		} else {
			gab = table[no].bcSize + size;
		}
		table[no].gabSize = gab - gab / 2;
		table[link].addr = table[no].addr + GetBlockSize(no) + size + table[no].gabSize;
	} else {
		if (no != blockNoTop) {
			table[pre].linkNo = table[no].linkNo;
			table[pre].gabSize += GetBlockSize(no) + table[no].gabSize;
		} else {
			blockNoTop = table[no].linkNo;
		}
		pre = GetPreBlockNo(blockKosu);
		gab = table[pre].gabSize + table[no].bcSize + size;
		table[pre].gabSize = gab / 2;
		table[no].addr = table[pre].addr + GetBlockSize(pre) + table[pre].gabSize;
		table[no].gabSize = gab - gab / 2;
		table[blockKosu].addr = table[no].addr + GetBlockSize(no) + size + table[no].gabSize;
		table[pre].linkNo = no;
		table[no].linkNo = blockKosu;
	}
	return 1;
}

int CBlockInfo::InsertBlockInfo(unsigned long no, unsigned char *index, CDicBlock &block)
{
	tagBLOCKTBL *newTable;
	unsigned long i;

	newTable = new tagBLOCKTBL[blockKosu + 2];
	if (!newTable) {
		error = ATOKERR_NO_MEMORY;
		return 0;
	}
	for (i = 0; i < blockKosu + 1; i++) {
		dCopyMemory(newTable[i].index, table[i].index, DIC_BLOCKINDEX_SIZE);
		newTable[i].addr = table[i].addr;
		newTable[i].bcSize = table[i].bcSize;
		newTable[i].btLinkSize = table[i].btLinkSize;
		newTable[i].tailSize = table[i].tailSize;
		newTable[i].gabSize = table[i].gabSize;
		newTable[i].linkNo = table[i].linkNo;
	}
	delete[] table;
	table = newTable;
	/* The numbers of the blocks after `no` go up by one. */
	for (i = 0; i < blockKosu; i++) {
		if (table[i].linkNo > (short)no)
			table[i].linkNo++;
	}
	if (no < blockNoTop)
		blockNoTop++;
	for (i = blockKosu + 1; i > no + 1; i--) {
		dCopyMemory(table[i].index, table[i - 1].index, DIC_BLOCKINDEX_SIZE);
		table[i].addr = table[i - 1].addr;
		table[i].bcSize = table[i - 1].bcSize;
		table[i].btLinkSize = table[i - 1].btLinkSize;
		table[i].tailSize = table[i - 1].tailSize;
		table[i].gabSize = table[i - 1].gabSize;
		table[i].linkNo = table[i - 1].linkNo;
	}
	for (i = 0; i < blockKosu + 1; i++) {
		if (table[i].linkNo == (short)(no + 1))
			table[i].linkNo = table[no + 1].linkNo; /* redundant as written */
		/* In the file the new block is the last one. */
		if (table[i].linkNo == (short)(blockKosu + 1))
			table[i].linkNo = no + 1;
	}
	dCopyMemory(table[no + 1].index, index, DIC_BLOCKINDEX_SIZE);
	table[no + 1].addr = table[blockKosu + 1].addr;
	table[no + 1].bcSize = block.GetBcSize();
	table[no + 1].btLinkSize = block.GetBtLinkSize();
	table[no + 1].tailSize = block.GetTailSize();
	table[no + 1].gabSize = block.GetBcSize(); /* the gap is as large as the trie */
	table[no + 1].linkNo = blockKosu + 1;
	table[blockKosu + 1].addr = table[no + 1].addr + table[no + 1].bcSize + table[no + 1].btLinkSize
	    + table[no + 1].tailSize + table[no + 1].gabSize;
	blockKosu++;
	return 1;
}

int CBlockInfo::MoveTopBlock(unsigned long limit)
{
	unsigned long to;
	unsigned long link = table[blockNoTop].linkNo;

	to = GetAbsorbableNo(blockNoTop, GetBlockSize(blockNoTop));
	if (to == BLOCK_NONE) {
		if (!Move(blockNoTop, BLOCK_NONE, 0, limit))
			return 0;
	} else {
		Absorb(blockNoTop, BLOCK_NONE, to, 0);
	}
	blockNoTop = link;
	return 1;
}

/* Sets the sizes of a block that was made smaller, and moves it towards the one before it in the file. */
int CBlockInfo::RemakeBlockInfo(CDicBlock &block, unsigned long no)
{
	unsigned long pre;
	unsigned long addr;
	unsigned short size;
	unsigned short gab;
	unsigned long start;
	unsigned short rest;

	if (blockNoTop != no) {
		pre = GetPreBlockNo(no);
		addr = table[pre].addr;
		size = GetBlockSize(pre);
		gab = table[pre].gabSize
		    + (GetBlockSize(no) - (block.GetBcSize() + block.GetBtLinkSize() + block.GetTailSize()))
		    + table[no].gabSize;
		if (gab < BLOCKINFO_GAB_SIZE * 2) {
			table[pre].gabSize = gab / 2;
			table[no].addr = addr + size + gab / 2;
			table[no].gabSize = gab - gab / 2;
		} else {
			start = addr + size + BLOCKINFO_GAB_SIZE;
			if (start % BLOCKINFO_UNIT) {
				rest = BLOCKINFO_UNIT - (start % BLOCKINFO_UNIT);
				table[pre].gabSize = BLOCKINFO_GAB_SIZE + rest;
				table[no].addr = start + rest;
				table[no].gabSize = gab - (unsigned short)(BLOCKINFO_GAB_SIZE + rest);
			} else {
				table[pre].gabSize = BLOCKINFO_GAB_SIZE;
				table[no].addr = start;
				table[no].gabSize = gab - BLOCKINFO_GAB_SIZE;
			}
		}
	} else if (dicStartAddr != table[no].addr) { /* NOTE: bug: else the bytes given back are in no gap */
		if (dicStartAddr % BLOCKINFO_UNIT)
			table[no].addr = dicStartAddr + (BLOCKINFO_UNIT - (dicStartAddr % BLOCKINFO_UNIT));
		else
			table[no].addr = dicStartAddr;
		table[no].gabSize = table[table[no].linkNo].addr
		    - (table[no].addr + block.GetBcSize() + block.GetBtLinkSize() + block.GetTailSize());
	}
	table[no].bcSize = block.GetBcSize();
	table[no].btLinkSize = block.GetBtLinkSize();
	table[no].tailSize = block.GetTailSize();
	return 1;
}

/* Leaves twice BLOCKINFO_GAB_SIZE at most between the last block and the end. */
void CBlockInfo::CutLastGab()
{
	unsigned long pre;
	unsigned short gab;

	pre = GetPreBlockNo(blockKosu);
	gab = table[pre].gabSize;
	if (gab > BLOCKINFO_GAB_SIZE * 2) {
		table[pre].gabSize = BLOCKINFO_GAB_SIZE * 2;
		table[blockKosu].addr = table[pre].addr + GetBlockSize(pre) + table[pre].gabSize;
	}
}

int CBlockInfo::DeleteNoUseBlock(unsigned long *no)
{
	unsigned long pre;
	unsigned long i;
	unsigned long del = BLOCK_NONE;
	short link;

	for (i = 1; i < blockKosu; i++) {
		if (table[i].btLinkSize == 0 && table[i].tailSize == 0) {
			del = i;
			pre = GetPreBlockNo(del);
			if (pre != BLOCK_NONE) {
				table[pre].gabSize = GetBlockSize(del) + table[del].gabSize; /* NOTE: bug: not += */
				break;
			}
		}
	}
	if (del == BLOCK_NONE)
		return 0;
	link = table[del].linkNo;
	for (i = del; i < blockKosu; i++) {
		dCopyMemory(table[i].index, table[i + 1].index, DIC_BLOCKINDEX_SIZE);
		table[i].addr = table[i + 1].addr;
		table[i].bcSize = table[i + 1].bcSize;
		table[i].btLinkSize = table[i + 1].btLinkSize;
		table[i].tailSize = table[i + 1].tailSize;
		table[i].gabSize = table[i + 1].gabSize;
		table[i].linkNo = table[i + 1].linkNo;
	}
	dZeroMemory(table[i].index, DIC_BLOCKINDEX_SIZE);
	table[i].addr = 0;
	table[i].bcSize = 0;
	table[i].btLinkSize = 0;
	table[i].tailSize = 0;
	table[i].gabSize = 0;
	table[i].linkNo = 0;
	blockKosu--;
	for (i = 0; i < blockKosu; i++) {
		if (table[i].linkNo > (short)del) {
			table[i].linkNo--;
		} else if (table[i].linkNo == (short)del) {
			table[i].linkNo = link;
			if (link > (short)del)
				table[i].linkNo--;
		}
	}
	if (blockNoTop > del) /* NOTE: bug: if they are equal, the first one is link now */
		blockNoTop--;
	if (*no > del)
		(*no)--;
	return 1;
}

void CBlockInfo::SetBlockKosu(unsigned long n)
{
	if (blockKosu != n && table) {
		delete[] table;
		table = 0;
	}
	blockKosu = n;
}

/* The caller sets the addresses. */
int CBlockInfo::SetBlockInfo(const unsigned char *index)
{
	const unsigned char *p = index;
	unsigned long i;

	for (i = 0;; i++) {
		if (dStrLength(p) == 0) {
			SetBlockKosu(i);
			break;
		}
		p += DIC_BLOCKINDEX_SIZE;
	}
	if (!table) {
		table = new tagBLOCKTBL[blockKosu + 1];
		if (!table) {
			error = ATOKERR_NO_MEMORY;
			return 0;
		}
	}
	for (i = 0; i < blockKosu; i++) {
		SetBlockIndex(i, index);
		SetBcSize(i, BC_SIZE_EMPTY);
		SetBtLinkSize(i, 0);
		SetTailSize(i, 0);
		SetGabSize(i, BLOCKINFO_GAB_SIZE - BC_SIZE_EMPTY);
		SetLinkNo(i, i + 1);
		index += DIC_BLOCKINDEX_SIZE;
	}
	SetBlockIndex(i, index);
	SetBcSize(i, 0);
	SetBtLinkSize(i, 0);
	SetTailSize(i, 0);
	SetGabSize(i, 0);
	SetLinkNo(i, DIC_NO_BLOCK);
	return 1;
}

unsigned short CBlockInfo::GetBcSizeMax()
{
	unsigned short max = 0;

	for (unsigned long i = 0; i < blockKosu; i++) {
		if (max < table[i].bcSize)
			max = table[i].bcSize;
	}
	return max;
}

unsigned short CBlockInfo::GetBtLinkSizeMax()
{
	unsigned short max = 0;

	for (unsigned long i = 0; i < blockKosu; i++) {
		if (max < table[i].btLinkSize)
			max = table[i].btLinkSize;
	}
	return max;
}

unsigned short CBlockInfo::GetTailSizeMax()
{
	unsigned short max = 0;

	for (unsigned long i = 0; i < blockKosu; i++) {
		if (max < table[i].tailSize)
			max = table[i].tailSize;
	}
	return max;
}
