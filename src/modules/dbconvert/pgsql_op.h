/*
 * pgsql_op: db_op for PostgreSQL.
 */

#ifndef PGSQL_OP_H
#define PGSQL_OP_H

#include "libpq-fe.h"
#include "db_op.h"

class pgsql_op : public db_op {
public:
	pgsql_op();

	virtual bool ConnectDB(string name);
	virtual int BeginTransctionDB();
	virtual bool ExecSQLStatement(string statement);
	virtual int StoreQueryResult();
	virtual void ReleaseQueryResult();
	virtual int EndTransctionDB();
	virtual int CloseDB();
	virtual ~pgsql_op();

private:
	/* The parameters of the connection: all 0, the defaults of libpq. */
	/* 0x3C */ char *m_host;
	/* 0x40 */ char *m_port;
	/* 0x44 */ char *m_options;
	/* 0x48 */ char *m_tty;
	/* 0x4C */ PGconn *m_conn;
	/* 0x50 */ PGresult *m_result; /* the result of the last command */
	/* 0x54 */ int m_fieldCount; /* the number of columns of m_result */
	/* 0x58 */ int m_rowCount; /* the number of rows of m_result */
}; /* size = 0x5C */

#endif
