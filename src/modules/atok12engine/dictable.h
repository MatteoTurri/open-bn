/*
 * CDicTable: one of the tables that the header of a dictionary file lists.
 */

#ifndef ATOK12ENGINE_DICTABLE_H
#define ATOK12ENGINE_DICTABLE_H

#include "dicdata.h"

class CDicTable : public CDicData {
public:
	CDicTable();
	virtual ~CDicTable();
	virtual int Read(CAtokFile &file, unsigned long pos, unsigned long len);
	virtual int Write(CAtokFile &file, unsigned long pos, unsigned long len);
	void SetTableID(unsigned long id);
	unsigned long GetTableID() { return tableID; }

private:
	unsigned long tableID;
};

#endif
