/*
 * The sets of parts of speech of a dictionary, each one kept once: how to get a set from its number and the other way
 * round.
 */

#include "constatok.h"
#include "constdic.h"
#include "dichinortbl.h"
#include "atokerror.h"
#include "memutil.h"

CDicHinOrTbl::CDicHinOrTbl()
{
	hinOrLen = 0;
	hinOrKosu = 0;
}

CDicHinOrTbl::CDicHinOrTbl(unsigned long len, unsigned long kosu)
{
	hinOrLen = len;
	hinOrKosu = kosu;
}

CDicHinOrTbl::~CDicHinOrTbl()
{}

int CDicHinOrTbl::Read(CAtokFile &file, unsigned long pos, unsigned long len)
{
	return CDicTable::Read(file, pos, len);
}

/* Writes all the memory of the table, not len bytes. */
int CDicHinOrTbl::Write(CAtokFile &file, unsigned long pos, unsigned long len)
{
	return CDicTable::Write(file, pos, size);
}

int CDicHinOrTbl::GetHinOr(unsigned long no, unsigned char *hinOr)
{
	if (no > hinOrKosu) /* the number after the last set is let through */
		return 0;
	dCopyMemory(hinOr, data + hinOrLen * no, hinOrLen);
	return 1;
}

int CDicHinOrTbl::AddHinOr(unsigned long *no, unsigned char *hinOr)
{
	unsigned long len;

	if (GetHinOrNo(no, hinOr))
		return 1;
	hinOrKosu++;
	if (hinOrKosu * hinOrLen > size) {
		len = (hinOrKosu / DICHINOR_KOSU_STEP + 1) * DICHINOR_KOSU_STEP * hinOrLen;
		if (!AllocData(len))
			return 0;
	}
	dCopyMemory(data + (hinOrKosu - 1) * hinOrLen, hinOr, hinOrLen);
	changed = 1;
	if (no)
		*no = hinOrKosu - 1;
	return 1;
}

/* Returns 0 if no set has the same four bytes. */
int CDicHinOrTbl::GetHinOrNo(unsigned long *no, unsigned char *hinOr)
{
	unsigned long pos;
	unsigned long i;

	for (i = 0; i < hinOrKosu; i++) {
		pos = i * hinOrLen;
		if (*(data + pos) == hinOr[0] && *(data + pos + 1) == hinOr[1] && *(data + pos + 2) == hinOr[2]
		    && *(data + pos + 3) == hinOr[3]) {
			*no = i;
			return 1;
		}
	}
	return 0;
}

int CDicHinOrTbl::AllocData(unsigned long len)
{
	unsigned char *p;

	if (data) {
		if (size == len)
			return 1;
		p = new unsigned char[len];
		if (!p) {
			error = ATOKERR_NO_MEMORY;
			return 0;
		}
		if (size < len)
			dCopyMemory(p, data, size);
		else
			dCopyMemory(p, data, len);
		delete[] data;
		data = p;
		size = len;
		return 1;
	} else {
		data = new unsigned char[len];
		if (!data) {
			error = ATOKERR_NO_MEMORY;
			return 0;
		} else {
			size = len;
			return 1;
		}
	}
}
