/*
 * CDicTail: the contents of the records of a block.
 */

#ifndef ATOK12ENGINE_DICTAIL_H
#define ATOK12ENGINE_DICTAIL_H

#include "dicdata.h"
#include "dicrecord.h"

class CDicTail : public CDicData {
public:
	CDicTail();
	virtual ~CDicTail();
	virtual int Read(CAtokFile &file, unsigned long pos, unsigned long len, int load);
	virtual int Write(CAtokFile &file, unsigned long pos, unsigned long len);
	virtual int GetCont(CAtokFile &file, CDicRecord &record);
	virtual int GetCont(CDicRecord &record);
	virtual int Init(unsigned long len);
	virtual int SetCont(CDicRecord &record);
	virtual int AllocData(unsigned long len);
	virtual int MoveCont(unsigned short dst, unsigned short src, unsigned short len);
	virtual void SetTailAddress(unsigned long pos);
	virtual int IsLoaded() { return notLoaded == 0; }

private:
	/* The place of the tail in the file, for the contents that are not in memory. */
	unsigned long address;
	int notLoaded;
};

#endif
