/*
 * The header of a dictionary file: how it is read, changed and written, and where the tables of the file are.
 */

#include "constatok.h"
#include "constdic.h"
#include "dicheader.h"
#include "hinsianl.h"
#include "memutil.h"

/* A number in the file. */
#define GET_WORD(p, x) ((x) = *(p)++, (x) = ((x) * 0x100 & 0xFF00) + *(p)++)
#define GET_LONG(p, x) \
	((x) = *(p)++, (x) = ((x) * 0x100 & 0xFF00) + *(p)++, (x) = ((x) * 0x100 & 0xFFFF00) + *(p)++, \
	 (x) = ((x) * 0x100 & 0xFFFFFF00) + *(p)++)
#define PUT_WORD(p, x) (*(p)++ = (x) / 0x100 & 0xFF, *(p)++ = (x) & 0xFF)
#define PUT_LONG(p, x) \
	(*(p)++ = (x) / 0x1000000 & 0xFF, *(p)++ = (x) / 0x10000 & 0xFF, *(p)++ = (x) / 0x100 & 0xFF, \
	    *(p)++ = (x) & 0xFF)

CDicHeader::CDicHeader()
{}

CDicHeader::~CDicHeader()
{}

int CDicHeader::Read(CAtokFile &file, unsigned long pos, unsigned long len)
{
	unsigned char buf[DICHEADER_SIZE];

	if (!file.Seek(pos)) {
		error = file.GetLastError();
		return 0;
	}
	if (!file.Read(buf, len)) {
		error = file.GetLastError();
		return 0;
	}
	SetData(buf);
	return 1;
}

int CDicHeader::Write(CAtokFile &file, unsigned long pos, unsigned long len)
{
	unsigned char buf[DICHEADER_SIZE - DICHEADER_RO_SIZE];

	if (!file.Seek(pos + DICHEADER_RW_POS)) {
		error = file.GetLastError();
		return 0;
	}
	dZeroMemory(buf, sizeof(buf));
	if (!file.Write(GetData(buf), len - DICHEADER_RO_SIZE)) {
		error = file.GetLastError();
		return 0;
	}
	return 1;
}

/* Writes both parts, for a new file. */
int CDicHeader::WriteAll(CAtokFile &file, unsigned long pos, unsigned long len)
{
	unsigned char buf[DICHEADER_SIZE];

	dZeroMemory(buf, DICHEADER_RO_SIZE);
	if (!file.Seek(pos)) {
		error = file.GetLastError();
		return 0;
	}
	if (!file.Write(GetROData(buf), DICHEADER_RO_SIZE)) {
		error = file.GetLastError();
		return 0;
	}
	dZeroMemory(buf, DICHEADER_SIZE - DICHEADER_RO_SIZE);
	if (!file.Write(GetData(buf), len - DICHEADER_RO_SIZE)) {
		error = file.GetLastError();
		return 0;
	}
	return 1;
}

/* Makes the header of a file without words; only dicKind is not set. */
int CDicHeader::Init()
{
	yomiLen = DIC_YOMI_MAX;
	hyokiLen = DIC_HYOKI_MAX;
	hinsiLen = HINSI_ANL_SIZE;
	btLinkLen = DIC_BTLINK_LEN;
	yomiEnd = DIC_YOMI_END;
	indexLen = DIC_BLOCKINDEX_SIZE;
	hinOrLen = DIC_HINOR_LEN;
	hinOrKosuLimit = DIC_HINOR_KOSU_MAX;
	blockKosuLimit = DIC_BLOCK_KOSU_MAX;
	bcSizeLimit = DIC_BC_SIZE_MAX;
	btLinkSizeLimit = DIC_BTLINK_SIZE_MAX;
	tailSizeLimit = DIC_TAIL_SIZE_MAX;
	contSizeLimit = DIC_CONT_SIZE_MAX;
	catLearnID = DICHEADER_CAT_LEARN_ID;
	recOutID = DICHEADER_REC_OUT_ID;
	maNameSei = DICHEADER_MA_NAME_SEI;
	maNameMei = DICHEADER_MA_NAME_MEI;
	maNameEtc = DICHEADER_MA_NAME_ETC;
	maPlace = DICHEADER_MA_PLACE;
	maSystem = DICHEADER_MA_SYSTEM;
	maGoods = DICHEADER_MA_GOODS;
	maHumanAll = DICHEADER_MA_HUMAN_ALL;
	dicTableCtr = hinOrKosu = blockKosu = blockNoTop = bcSizeMax = btLinkSizeMax = tailSizeMax = 0;
	timeInfo = dicTimeLow = dicTimeHigh = 0;
	updateFlag = 0;
	dZeroMemory(reserved, sizeof(reserved));
	dZeroMemory(dicTable, sizeof(dicTable));
	return 1;
}

int CDicHeader::SetDicTableCtr(unsigned short n)
{
	dicTableCtr = n;
	return 1;
}

/* Returns 0, and changes nothing, if `n` is over the limit of the format; so do the five functions after it. */
int CDicHeader::SetHinOrKosu(unsigned short n)
{
	if (n > hinOrKosuLimit)
		return 0;
	hinOrKosu = n;
	return 1;
}

int CDicHeader::SetBlockKosu(unsigned short n)
{
	if (n > blockKosuLimit)
		return 0;
	blockKosu = n;
	return 1;
}

int CDicHeader::SetBlockNoTop(unsigned short n)
{
	if (n > blockKosuLimit)
		return 0;
	blockNoTop = n;
	return 1;
}

int CDicHeader::SetBcSizeMax(unsigned short n)
{
	if (n > bcSizeLimit)
		return 0;
	bcSizeMax = n;
	return 1;
}

int CDicHeader::SetBtLinkSizeMax(unsigned short n)
{
	if (n > btLinkSizeLimit)
		return 0;
	btLinkSizeMax = n;
	return 1;
}

int CDicHeader::SetTailSizeMax(unsigned short n)
{
	if (n > tailSizeLimit)
		return 0;
	tailSizeMax = n;
	return 1;
}

int CDicHeader::SetTimeInfo(unsigned long time)
{
	timeInfo = time;
	return 1;
}

int CDicHeader::SetDicTime(unsigned long low, unsigned long high)
{
	dicTimeLow = low;
	dicTimeHigh = high;
	return 1;
}

/* Writes the first part in the form of the file, 46 bytes; returns buf. */
unsigned char *CDicHeader::GetROData(unsigned char *buf)
{
	unsigned char *p = buf;

	PUT_WORD(p, yomiLen);
	PUT_WORD(p, hyokiLen);
	PUT_WORD(p, hinsiLen);
	PUT_WORD(p, btLinkLen);
	PUT_WORD(p, yomiEnd);
	PUT_WORD(p, indexLen);
	PUT_WORD(p, hinOrLen);
	PUT_WORD(p, hinOrKosuLimit);
	PUT_WORD(p, blockKosuLimit);
	PUT_WORD(p, bcSizeLimit);
	PUT_WORD(p, btLinkSizeLimit);
	PUT_WORD(p, tailSizeLimit);
	PUT_WORD(p, contSizeLimit);
	PUT_WORD(p, catLearnID);
	PUT_WORD(p, recOutID);
	PUT_WORD(p, maNameSei);
	PUT_WORD(p, maNameMei);
	PUT_WORD(p, maNameEtc);
	PUT_WORD(p, maPlace);
	PUT_WORD(p, maSystem);
	PUT_WORD(p, maGoods);
	PUT_WORD(p, maHumanAll);
	PUT_WORD(p, dicKind);
	return buf;
}

/* Writes the second part in the form of the file; returns buf. */
unsigned char *CDicHeader::GetData(unsigned char *buf)
{
	unsigned char *p = buf;
	unsigned long addr;
	unsigned long size;
	unsigned long i;

	PUT_WORD(p, dicTableCtr);
	PUT_WORD(p, hinOrKosu);
	PUT_WORD(p, blockKosu);
	PUT_WORD(p, blockNoTop);
	PUT_WORD(p, bcSizeMax);
	PUT_WORD(p, btLinkSizeMax);
	PUT_WORD(p, tailSizeMax);
	PUT_LONG(p, timeInfo);
	PUT_LONG(p, dicTimeLow);
	PUT_LONG(p, dicTimeHigh);
	PUT_WORD(p, updateFlag);
	dCopyMemory(p, reserved, sizeof(reserved));
	p += sizeof(reserved);
	for (i = 0; i < dicTableCtr && i < DICHEADER_TABLE_KOSU; i++) {
		addr = dicTable[i].addr;
		size = dicTable[i].size;
		PUT_LONG(p, addr);
		PUT_LONG(p, size);
	}
	return buf;
}

/* Takes both parts from the form of the file. */
void CDicHeader::SetData(const unsigned char *buf)
{
	const unsigned char *p = buf;
	unsigned long addr;
	unsigned long size;
	unsigned long i;

	GET_WORD(p, yomiLen);
	GET_WORD(p, hyokiLen);
	GET_WORD(p, hinsiLen);
	GET_WORD(p, btLinkLen);
	GET_WORD(p, yomiEnd);
	GET_WORD(p, indexLen);
	GET_WORD(p, hinOrLen);
	GET_WORD(p, hinOrKosuLimit);
	GET_WORD(p, blockKosuLimit);
	GET_WORD(p, bcSizeLimit);
	GET_WORD(p, btLinkSizeLimit);
	GET_WORD(p, tailSizeLimit);
	GET_WORD(p, contSizeLimit);
	GET_WORD(p, catLearnID);
	GET_WORD(p, recOutID);
	GET_WORD(p, maNameSei);
	GET_WORD(p, maNameMei);
	GET_WORD(p, maNameEtc);
	GET_WORD(p, maPlace);
	GET_WORD(p, maSystem);
	GET_WORD(p, maGoods);
	GET_WORD(p, maHumanAll);
	dicKind = *p++;
	dicKind = (dicKind * 0x100 & 0xFF00) + *p;
	p = buf + DICHEADER_RW_POS;
	GET_WORD(p, dicTableCtr);
	GET_WORD(p, hinOrKosu);
	GET_WORD(p, blockKosu);
	GET_WORD(p, blockNoTop);
	GET_WORD(p, bcSizeMax);
	GET_WORD(p, btLinkSizeMax);
	GET_WORD(p, tailSizeMax);
	GET_LONG(p, timeInfo);
	GET_LONG(p, dicTimeLow);
	GET_LONG(p, dicTimeHigh);
	GET_WORD(p, updateFlag);
	dCopyMemory(reserved, p, sizeof(reserved));
	p += sizeof(reserved);
	for (i = 0; i < dicTableCtr && i < DICHEADER_TABLE_KOSU; i++) {
		GET_LONG(p, addr);
		GET_LONG(p, size);
		dicTable[i].addr = addr;
		dicTable[i].size = size;
	}
}

int CDicHeader::GetDicTable(CAtokFile &file, CDicTable &table, unsigned long id)
{
	unsigned long addr = GetDicTableAddr(id);
	unsigned long size = GetDicTableSize(id);

	return table.Read(file, addr, size);
}

int CDicHeader::SetDicTable(CAtokFile &file, CDicTable &table, unsigned long id)
{
	unsigned long addr = GetDicTableAddr(id);
	unsigned long size = GetDicTableSize(id);

	return table.Write(file, addr, size);
}

/* Only the header changes, by one step: if it returns 1, the caller has to move the blocks in the file. */
int CDicHeader::CheckTopBlockMove(unsigned long size, unsigned long id)
{
	unsigned long hinOrAddr = dicTable[DICTABLE_HINOR].addr;
	unsigned long infoAddr = dicTable[DICTABLE_BLOCKINFO].addr;
	unsigned long blockAddr = dicTable[DICTABLE_BLOCKS].addr;

	if (id == DICTABLE_HINOR) {
		if (infoAddr - hinOrAddr > size) {
			return 0;
		} else {
			dicTable[DICTABLE_HINOR].size += DICHEADER_TABLE_STEP;
			dicTable[DICTABLE_BLOCKINFO].addr += DICHEADER_TABLE_STEP;
			dicTable[DICTABLE_BLOCKS].addr += DICHEADER_TABLE_STEP;
			return 1;
		}
	} else if (id == DICTABLE_BLOCKINFO) {
		if (blockAddr - infoAddr > size) {
			return 0;
		} else {
			dicTable[DICTABLE_BLOCKINFO].size += DICHEADER_TABLE_STEP;
			dicTable[DICTABLE_BLOCKS].addr += DICHEADER_TABLE_STEP;
			return 1;
		}
	} else {
		return 0;
	}
}
