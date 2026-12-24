/*
 * sqlite_op: db_op for SQLite.
 */

#ifndef SQLITE_OP_H
#define SQLITE_OP_H

#include "db_op.h"

struct sqlite;

class sqlite_op : public db_op {
public:
	sqlite_op();

	virtual bool ConnectDB(string name);
	virtual int BeginTransctionDB();
	virtual bool ExecSQLStatement(string statement);
	virtual int StoreQueryResult();
	virtual void ReleaseQueryResult();
	virtual int EndTransctionDB();
	virtual int CloseDB();
	virtual ~sqlite_op();

private:
	/* 0x3C */ struct sqlite *m_db;
	/* 0x40 */ int m_result; /* the SQLite result of the last statement */
}; /* size = 0x44 */

#endif
