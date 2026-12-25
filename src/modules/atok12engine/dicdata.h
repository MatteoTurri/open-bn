/*
 * CDicData: a piece of a dictionary file in memory, the base of the classes that know a format.
 */

#ifndef ATOK12ENGINE_DICDATA_H
#define ATOK12ENGINE_DICDATA_H

#include "atokfile.h"

class CDicData {
public:
	CDicData();
	virtual ~CDicData();
	virtual int Read(CAtokFile &file, unsigned long pos, unsigned long len);
	virtual int Write(CAtokFile &file, unsigned long pos, unsigned long len);
	int IsChanged() { return changed; }
	virtual unsigned char *GetData() { return data; }
	virtual int Init();
	virtual int AllocData(unsigned long len);
	virtual int FreeData();
	virtual int IsDataExist() { return data != 0; }
	virtual unsigned long GetLastError() const { return error; }
	virtual void ClearChgFlag() { changed = 0; }

protected:
	unsigned char *data;
	unsigned long size;
	int changed;
	unsigned long error;
};

#endif
