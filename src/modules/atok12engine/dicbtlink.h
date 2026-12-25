/*
 * CDicBtLink: links the readings of a block (CDicBc) to the contents of its records (CDicTail).
 *
 * The records are numbered from 1. Each takes 8 bytes: the information for the application, the byte with the short
 * stem (tan-gokan, RECORD_TANGOKAN), the number of the set of parts of speech (CDicHinOrTbl), the address of the
 * contents in the tail and their size, two bytes each.
 */

#ifndef ATOK12ENGINE_DICBTLINK_H
#define ATOK12ENGINE_DICBTLINK_H

#include "dicdata.h"
#include "dicrecord.h"

/* What GetMovableCont() returns if no contents are left. */
#define DICBTLINK_NONE 0xFFFFFFFF

class CDicBtLink : public CDicData {
public:
	CDicBtLink();
	virtual ~CDicBtLink();
	virtual int Read(CAtokFile &file, unsigned long pos, unsigned long len);
	virtual int Write(CAtokFile &file, unsigned long pos, unsigned long len);
	int GetBcTailLinkInfo(CDicRecord &record, unsigned long no);
	int AddBcTailLinkInfo(CDicRecord &record, unsigned long *no);
	int SetBcTailLinkInfo(CDicRecord &record, unsigned long no);
	virtual int Init();
	/* Both return the end of the contents that go furthest in the tail. */
	unsigned short GetTailSize();
	unsigned short GetTailPos();
	unsigned short GetContSize(unsigned long no);
	/* The record with the first contents from the address pos on, or DICBTLINK_NONE. */
	unsigned long GetMovableCont(unsigned long pos);
	unsigned short GetContAddr(unsigned long no);
	void SetContAddr(unsigned long no, unsigned short addr);
	/* Whether no other record has its contents after addr. */
	int IsLastContAddr(unsigned long no, unsigned short addr);
	virtual int AllocData(unsigned long len);
	unsigned short GetBtLinkSize() const { return indexMax * DIC_BTLINK_LEN; }
	unsigned long GetBtLinkIndexMax() const { return indexMax; }

private:
	unsigned long indexMax;
};

#endif
