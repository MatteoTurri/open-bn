/*
 * The table of the codes that the characters of the readings have in a dictionary, in memory and in the file.
 */

#include "constatok.h"
#include "constdic.h"
#include "diccode.h"
#include "memutil.h"

CDicCode::CDicCode()
{}

CDicCode::~CDicCode()
{}

int CDicCode::Read(CAtokFile &file, unsigned long pos, unsigned long len)
{
	if (!CDicTable::Read(file, pos, len))
		return 0;
	SetData();
	return 1;
}

/* The table stays in the form of the file: GetDicCode() is wrong until SetData(). */
int CDicCode::Write(CAtokFile &file, unsigned long pos, unsigned long len)
{
	return CDicData::Write(file, pos, len);
}

int CDicCode::SetDicCode(const short *src)
{
	if (!AllocData(DIC_CODE_SIZE))
		return 0;
	code = (short *)data;
	dCopyMemory(code, src, DIC_CODE_SIZE);
	return 1;
}

/* Changes the table into the form of the file, the high byte first, in the same memory. */
unsigned char *CDicCode::GetData()
{
	unsigned char *p = data;
	unsigned short w;
	unsigned long i;

	for (i = 0; i * 2 < size; i++) {
		w = code[i];
		p[i * 2] = w >> 8;
		p[i * 2 + 1] = w;
	}
	return data;
}

/* Changes the form of the file back into numbers, in the same memory. */
void CDicCode::SetData()
{
	unsigned char *p;
	unsigned short w;
	unsigned long i;

	code = (short *)data;
	p = data;
	for (i = 0; i * 2 < size; i++) {
		w = p[i * 2];
		code[i] = (w * 0x100 & 0xFF00) + p[i * 2 + 1];
	}
}
