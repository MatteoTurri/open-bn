/*
 * CRecoverBuf: the corrections of a reading that the user took back (tagRECOUT), as the user dictionary keeps them.
 *
 * Two bytes, RECOVERBUF_ID and the number of the next record, then the records: kind, no and the two characters of each
 * part of tagRECOUT, one byte each; the last two parts only for RECCHG_EIJI.
 */

#ifndef ATOK12ENGINE_RECOVERBUF_H
#define ATOK12ENGINE_RECOVERBUF_H

#include "dictable.h"
#include "recout.h"

const int RECOVERBUF_SIZE = 0x400;
const int RECOVERBUF_01 = 0; /* nothing uses these two */
const int RECOVERBUF_02 = 1;
/* The bytes before the records, the size of a record and the first byte. */
const unsigned short RECOVERBUF_HEADER_SIZE = 2;
const unsigned short RECOVERBUF_RECORD_SIZE = 10;
const unsigned char RECOVERBUF_ID = 100;

/* The number of the next record is one byte. */
#define RECOVERBUF_NO_MAX 255

class CRecoverBuf : public CDicTable {
public:
	CRecoverBuf();
	virtual ~CRecoverBuf();
	virtual int Init();
	virtual int Read(CAtokFile &file, unsigned long pos, unsigned long len);
	virtual int Write(CAtokFile &file, unsigned long pos, unsigned long len);
	/* 0 if the record is not there. */
	unsigned char *SearchRecOutPos(const tagRECOUT *rec);
	int SearchRecOut(tagRECOUT *rec);
	int SearchRecOutRevive(tagRECOUT *rec);
	void SetRecOut(const tagRECOUT *rec);

private:
	unsigned char *records;
	unsigned short recordsSize;
	/* The place of the next record: when they are all taken it starts again from the first one. */
	int recordNo;
	/* The records that there is room for. */
	int recordMax;
};

#endif
