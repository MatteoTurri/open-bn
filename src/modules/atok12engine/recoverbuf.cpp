/*
 * The corrections of readings that the user took back: a table of the user dictionary. When it is full the newest
 * record takes the place of the oldest one.
 */

#include "constatok.h"
#include "constdic.h"
#include "recoverbuf.h"
#include "recchg.h"
#include "memutil.h"

static void MakeRecord(unsigned char *record, const tagRECOUT *rec);

CRecoverBuf::CRecoverBuf()
{
	records = 0;
	recordsSize = 0;
	recordMax = 0;
	recordNo = 0;
}

CRecoverBuf::~CRecoverBuf()
{}

int CRecoverBuf::Init()
{
	if (!data) {
		if (!AllocData(RECOVERBUF_SIZE))
			return 0;
		dZeroMemory(data, RECOVERBUF_SIZE);
		*data = RECOVERBUF_ID;
		recordNo = 0;
		records = data + RECOVERBUF_HEADER_SIZE;
		recordsSize = RECOVERBUF_SIZE - RECOVERBUF_HEADER_SIZE;
		recordMax = recordsSize / RECOVERBUF_RECORD_SIZE;
	}
	return 1;
}

/* len is not used: the table has always RECOVERBUF_SIZE bytes. */
int CRecoverBuf::Read(CAtokFile &file, unsigned long pos, unsigned long len)
{
	int ret = 1;

	len = RECOVERBUF_SIZE;
	if (!data) {
		if (!AllocData(RECOVERBUF_SIZE))
			return 0;
	}
	if (len) /* redundant as written */
		ret = CDicTable::Read(file, pos, len);
	records = data + RECOVERBUF_HEADER_SIZE;
	recordsSize = len - RECOVERBUF_HEADER_SIZE;
	if (len > 0xFFFF) /* redundant as written */
		recordsSize = 0xF000 - RECOVERBUF_HEADER_SIZE;
	recordNo = *(data + 1);
	recordMax = recordsSize / RECOVERBUF_RECORD_SIZE;
	if (recordMax > RECOVERBUF_NO_MAX) /* redundant as written */
		recordMax = RECOVERBUF_NO_MAX;
	/* A table that does not begin with this byte is not valid: it starts empty. */
	if (*data != RECOVERBUF_ID) {
		dZeroMemory(data, len);
		*data = RECOVERBUF_ID;
		recordNo = 0;
		changed = 1;
	}
	return ret;
}

int CRecoverBuf::Write(CAtokFile &file, unsigned long pos, unsigned long len)
{
	if (recordNo > recordMax || recordNo > RECOVERBUF_NO_MAX /* redundant as written */)
		recordNo = 0;
	*(data + 1) = recordNo;
	return CDicTable::Write(file, pos, len);
}

unsigned char *CRecoverBuf::SearchRecOutPos(const tagRECOUT *rec)
{
	unsigned char record[RECOVERBUF_RECORD_SIZE];
	unsigned char *p;
	int i;
	int j;

	/* From the newest record to the oldest one. */
	MakeRecord(record, rec);
	for (i = recordNo - 1; i >= 0; i--) {
		p = &records[i * RECOVERBUF_RECORD_SIZE];
		for (j = 0; j < RECOVERBUF_RECORD_SIZE; j++) {
			if (record[j] != p[j])
				break;
		}
		if (j >= RECOVERBUF_RECORD_SIZE)
			return p;
	}
	/* The last record is empty until the first round is complete. */
	if (!*(recordMax * RECOVERBUF_RECORD_SIZE + records - RECOVERBUF_RECORD_SIZE))
		return 0;
	for (i = recordMax - 1; i >= recordNo; i--) {
		p = &records[i * RECOVERBUF_RECORD_SIZE];
		for (j = 0; j < RECOVERBUF_RECORD_SIZE; j++) {
			if (record[j] != p[j])
				break;
		}
		if (j >= RECOVERBUF_RECORD_SIZE)
			return p;
	}
	return 0;
}

int CRecoverBuf::SearchRecOut(tagRECOUT *rec)
{
	if (!data)
		return 0;
	return SearchRecOutPos(rec) != 0;
}

/* The correction can be made again; returns 0 if the user had not taken it back. */
int CRecoverBuf::SearchRecOutRevive(tagRECOUT *rec)
{
	unsigned char *p;

	if (!data)
		return 0;
	p = SearchRecOutPos(rec);
	if (!p)
		return 0;
	/* No correction has this kind. */
	*p = 0xFF;
	changed = 1;
	return 1;
}

void CRecoverBuf::SetRecOut(const tagRECOUT *rec)
{
	if (!data)
		return;
	MakeRecord(recordNo * RECOVERBUF_RECORD_SIZE + records, rec);
	if (++recordNo >= recordMax)
		recordNo = 0;
	changed = 1;
}

/* Writes the RECOVERBUF_RECORD_SIZE bytes of a correction. */
static void MakeRecord(unsigned char *record, const tagRECOUT *rec)
{
	*record = rec->kind;
	*(record + 1) = rec->no;
	dCopyMemory(record + 2, rec->part[0], 2);
	dCopyMemory(record + 4, rec->part[1], 2);
	if (rec->kind == RECCHG_EIJI) {
		dCopyMemory(record + 6, rec->part[2], 2);
		dCopyMemory(record + 8, rec->part[3], 2);
	} else {
		dZeroMemory(record + 6, 2);
		dZeroMemory(record + 8, 2);
	}
}
