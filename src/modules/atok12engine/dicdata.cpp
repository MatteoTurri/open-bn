/*
 * What all the parts of a dictionary file have in common: their memory, how they are read and written.
 */

#include "constatok.h"
#include "constdic.h"
#include "dicdata.h"
#include "atokerror.h"
#include "memutil.h"

CDicData::CDicData()
{
	data = 0;
	size = 0;
	changed = 0;
}

CDicData::~CDicData()
{
	if (data)
		delete[] data;
}

/* Reads len bytes into the memory that AllocData() has given. */
int CDicData::Read(CAtokFile &file, unsigned long pos, unsigned long len)
{
	if (!file.Seek(pos)) {
		error = file.GetLastError();
		return 0;
	}
	if (!file.Read(data, len)) {
		error = file.GetLastError();
		return 0;
	}
	return 1;
}

int CDicData::Write(CAtokFile &file, unsigned long pos, unsigned long len)
{
	if (!file.Seek(pos)) {
		error = file.GetLastError();
		return 0;
	}
	if (!file.Write(GetData(), len)) {
		error = file.GetLastError();
		return 0;
	}
	changed = 0;
	return 1;
}

int CDicData::Init()
{
	if (data) {
		delete[] data;
		data = 0;
	}
	size = 0;
	changed = 0;
	return 1;
}

/* The memory is len bytes and is always cleared. */
int CDicData::AllocData(unsigned long len)
{
	if (data) {
		if (size == len) {
			dZeroMemory(data, size);
			return 1;
		}
		delete[] data;
	}
	data = new unsigned char[len];
	if (!data) {
		error = ATOKERR_NO_MEMORY;
		return 0;
	} else {
		size = len;
		dZeroMemory(data, size);
		return 1;
	}
}

int CDicData::FreeData()
{
	if (!data)
		return 1;
	delete[] data;
	data = 0;
	size = 0;
	changed = 0;
	return 1;
}
