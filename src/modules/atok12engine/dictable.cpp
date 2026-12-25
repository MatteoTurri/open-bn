/*
 * How a table of a dictionary file is read and written; the tables with a format of their own do more.
 */

#include "constatok.h"
#include "constdic.h"
#include "dictable.h"

CDicTable::CDicTable()
{}

CDicTable::~CDicTable()
{}

/* The memory of the table gets the size len first. */
int CDicTable::Read(CAtokFile &file, unsigned long pos, unsigned long len)
{
	if (!AllocData(len))
		return 0;
	return CDicData::Read(file, pos, len);
}

int CDicTable::Write(CAtokFile &file, unsigned long pos, unsigned long len)
{
	return CDicData::Write(file, pos, len);
}

void CDicTable::SetTableID(unsigned long id)
{
	tableID = id;
}
