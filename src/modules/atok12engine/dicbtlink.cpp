/*
 * The table of the records of a block: for each one the parts of speech of its reading, and where the words are.
 */

#include "constatok.h"
#include "constdic.h"
#include "dicbtlink.h"
#include "atokerror.h"
#include "memutil.h"

/* In the link of a record: the offset of the address of its contents, and of their size. */
#define BTLINK_ADDR 4
#define BTLINK_SIZE 6

CDicBtLink::CDicBtLink()
{
	indexMax = 0;
}

CDicBtLink::~CDicBtLink()
{}

/* Fails without an error code if len is not a whole number of links. */
int CDicBtLink::Read(CAtokFile &file, unsigned long pos, unsigned long len)
{
	if (len % DIC_BTLINK_LEN)
		return 0;
	indexMax = len / DIC_BTLINK_LEN;
	if (!AllocData(DIC_BTLINK_SIZE_MAX))
		return 0;
	return CDicData::Read(file, pos, len);
}

int CDicBtLink::Write(CAtokFile &file, unsigned long pos, unsigned long len)
{
	return CDicData::Write(file, pos, len);
}

/* Copies the link `no` to the record; returns 0 if there are not so many. */
int CDicBtLink::GetBcTailLinkInfo(CDicRecord &record, unsigned long no)
{
	unsigned char buf[DIC_BTLINK_LEN];

	if (no > indexMax)
		return 0;
	dCopyMemory(buf, data + (no - 1) * DIC_BTLINK_LEN, DIC_BTLINK_LEN);
	record.SetBtLinkIndex(no);
	record.SetAppInfo(buf[0]);
	record.SetTgkAndExApp(buf[1]);
	record.SetHinOrNo(buf[2] * 0x100 | buf[3]);
	record.SetContAddr(buf[4] * 0x100 | buf[5]);
	record.SetContSize(buf[6] * 0x100 | buf[7]);
	return 1;
}

/* Adds the link of a new record; returns 0 if the block has no room for it. no: its number. */
int CDicBtLink::AddBcTailLinkInfo(CDicRecord &record, unsigned long *no)
{
	unsigned short w;
	unsigned char buf[DIC_BTLINK_LEN];

	if (indexMax == DIC_BTLINK_MAX)
		return 0;
	buf[0] = record.GetAppInfo();
	buf[1] = record.GetTgkAndExApp();
	w = record.GetHinOrNo();
	buf[2] = w / 0x100;
	buf[3] = w;
	w = record.GetContAddr();
	buf[4] = w / 0x100;
	buf[5] = w;
	w = record.GetContSize();
	buf[6] = w / 0x100;
	buf[7] = w;
	dCopyMemory(data + indexMax * DIC_BTLINK_LEN, buf, DIC_BTLINK_LEN);
	indexMax++;
	if (no)
		*no = indexMax;
	return 1;
}

int CDicBtLink::SetBcTailLinkInfo(CDicRecord &record, unsigned long no)
{
	unsigned char buf[DIC_BTLINK_LEN];
	unsigned short w;

	if (no > indexMax)
		return 0;
	buf[0] = record.GetAppInfo();
	buf[1] = record.GetTgkAndExApp();
	w = record.GetHinOrNo();
	buf[2] = w / 0x100;
	buf[3] = w;
	w = record.GetContAddr();
	buf[4] = w / 0x100;
	buf[5] = w;
	w = record.GetContSize();
	buf[6] = w / 0x100;
	buf[7] = w;
	dCopyMemory(data + (no - 1) * DIC_BTLINK_LEN, buf, DIC_BTLINK_LEN);
	return 1;
}

int CDicBtLink::Init()
{
	indexMax = 0;
	if (!AllocData(DIC_BTLINK_SIZE_MAX))
		return 0;
	changed = 0;
	return 1;
}

unsigned short CDicBtLink::GetTailSize()
{
	unsigned short addr;
	unsigned short contSize;
	unsigned short tailSize;
	unsigned char *p;
	unsigned long i;

	tailSize = 0;
	for (i = 0; i < indexMax; i++) {
		p = data + i * DIC_BTLINK_LEN + BTLINK_ADDR;
		addr = p[0];
		addr = (addr * 0x100 & 0xFF00) + p[1];
		contSize = p[2];
		contSize = (contSize * 0x100 & 0xFF00) + p[3];
		if (tailSize < addr + contSize)
			tailSize = addr + contSize;
	}
	return tailSize;
}

unsigned short CDicBtLink::GetTailPos()
{
	unsigned short addr;
	unsigned short contSize;
	unsigned short tailPos;
	unsigned char *p;
	unsigned long i;

	tailPos = 0;
	for (i = 0; i < indexMax; i++) {
		p = data + i * DIC_BTLINK_LEN + BTLINK_ADDR;
		addr = p[0];
		addr = (addr * 0x100 & 0xFF00) + p[1];
		contSize = p[2];
		contSize = (contSize * 0x100 & 0xFF00) + p[3];
		if (tailPos < addr + contSize)
			tailPos = addr + contSize;
	}
	return tailPos;
}

unsigned short CDicBtLink::GetContSize(unsigned long no)
{
	unsigned char *p;
	unsigned short contSize;

	p = data + (no - 1) * DIC_BTLINK_LEN + BTLINK_SIZE;
	contSize = p[0];
	contSize = (contSize * 0x100 & 0xFF00) + p[1];
	return contSize;
}

unsigned long CDicBtLink::GetMovableCont(unsigned long pos)
{
	unsigned long addr;
	unsigned long first = 0xFFFFFFFF;
	unsigned long no = DICBTLINK_NONE;
	unsigned long i;

	for (i = 0; i < indexMax; i++) {
		addr = GetContAddr(i + 1);
		if (pos <= addr && addr < first) {
			first = addr;
			no = i + 1;
		}
	}
	return no;
}

unsigned short CDicBtLink::GetContAddr(unsigned long no)
{
	unsigned char *p;
	unsigned short addr;

	p = data + (no - 1) * DIC_BTLINK_LEN + BTLINK_ADDR;
	addr = p[0];
	addr = (addr * 0x100 & 0xFF00) + p[1];
	return addr;
}

void CDicBtLink::SetContAddr(unsigned long no, unsigned short addr)
{
	unsigned char *p;

	p = data + (no - 1) * DIC_BTLINK_LEN + BTLINK_ADDR;
	p[0] = addr / 0x100;
	p[1] = addr;
}

int CDicBtLink::IsLastContAddr(unsigned long no, unsigned short addr)
{
	unsigned long i;

	for (i = 0; i < indexMax; i++) {
		if (i == no - 1)
			continue;
		if (GetContAddr(i + 1) > addr)
			return 0;
	}
	return 1;
}

/* Keeps a buffer that is large enough, and what is in it. */
int CDicBtLink::AllocData(unsigned long len)
{
	if (data) {
		if (size >= len)
			return 1;
		delete[] data;
	}
	data = new unsigned char[len];
	if (!data) {
		error = ATOKERR_NO_MEMORY;
		return 0;
	} else {
		size = len;
		return 1;
	}
}
