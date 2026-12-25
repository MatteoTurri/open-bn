/*
 * The words of the records of a block: either all of them are in memory, or those of one record at a time are read from
 * the file.
 */

#include "constatok.h"
#include "constdic.h"
#include "dictail.h"
#include "atokerror.h"
#include "memutil.h"

/* The contents up to this size are read without allocating memory. */
#define TAIL_BUF_SIZE 1024

CDicTail::CDicTail()
{
	address = 0;
	notLoaded = 1;
}

CDicTail::~CDicTail()
{}

/* Without load it only takes note of where the contents are in the file. */
int CDicTail::Read(CAtokFile &file, unsigned long pos, unsigned long len, int load)
{
	if (load) {
		if (!AllocData(DIC_TAIL_SIZE_MAX))
			return 0;
		if (!CDicData::Read(file, pos, len))
			return 0;
		notLoaded = 0;
		return 1;
	} else {
		address = pos;
		return 1;
	}
}

int CDicTail::Write(CAtokFile &file, unsigned long pos, unsigned long len)
{
	if (!CDicData::Write(file, pos, len))
		return 0;
	notLoaded = 0;
	return 1;
}

/* Gives the record its contents, that its address and its size say, from memory or from the file. */
int CDicTail::GetCont(CAtokFile &file, CDicRecord &record)
{
	if (notLoaded) {
		unsigned char *cont;
		unsigned char buf[TAIL_BUF_SIZE];
		unsigned char *longBuf = 0;

		if (record.GetContSize() > TAIL_BUF_SIZE) {
			longBuf = new unsigned char[record.GetContSize()];
			if (!longBuf) {
				error = ATOKERR_NO_MEMORY;
				return 0;
			}
			cont = longBuf;
		} else {
			cont = buf;
		}
		if (!file.Seek(record.GetContAddr() + address)) {
			error = file.GetLastError();
			if (longBuf)
				delete[] longBuf;
			return 0;
		}
		if (!file.Read(cont, record.GetContSize())) {
			error = file.GetLastError();
			if (longBuf)
				delete[] longBuf;
			return 0;
		}
		if (!record.SetContData(cont)) {
			error = record.GetLastError();
			if (longBuf)
				delete[] longBuf;
			return 0;
		}
		if (longBuf)
			delete[] longBuf;
	} else {
		if (!record.SetRecordData(data))
			return 0;
	}
	return 1;
}

/* Gives the record its contents from memory: the tail must be loaded. */
int CDicTail::GetCont(CDicRecord &record)
{
	if (data) {
		if (!record.SetRecordData(data))
			return 0;
		return 1;
	}
	return 0;
}

/* Makes room for len bytes; the tail counts as not loaded. */
int CDicTail::Init(unsigned long len)
{
	if (!AllocData(len))
		return 0;
	changed = 0;
	notLoaded = 1;
	address = 0;
	return 1;
}

/* Writes the contents of the record in the tail, at the address that the record has. */
int CDicTail::SetCont(CDicRecord &record)
{
	return record.GetRecordData(data);
}

/* Keeps a buffer that is large enough, and what is in it. */
int CDicTail::AllocData(unsigned long len)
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

int CDicTail::MoveCont(unsigned short dst, unsigned short src, unsigned short len)
{
	dMoveMemory(&data[dst], &data[src], len);
	return 1;
}

void CDicTail::SetTailAddress(unsigned long pos)
{
	address = pos;
}
