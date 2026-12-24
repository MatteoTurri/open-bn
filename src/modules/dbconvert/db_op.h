/*
 * db_op: a connection to a database, with the operations that the conversion needs. pgsql_op and sqlite_op implement
 * them for PostgreSQL and SQLite.
 */

#ifndef DB_OP_H
#define DB_OP_H

#include <map>
#include <string>
#include "db_files.h"

class db_op {
public:
	/* The state of the connection (m_state). */
	enum {
		DB_CONNECTED = 0,
		DB_NOT_CONNECTED = 1,
		DB_IN_TRANSACTION = 2, /* SQLite only */
		DB_FAILED = 3, /* the transaction could not begin or end */
		DB_TRANSACTION_OK = 4 /* the BEGIN (PostgreSQL only) or END succeeded */
	};

	/* How the last statement ended (m_queryStatus). */
	enum {
		QUERY_COMMAND_OK = 0, /* it has no answer; for SQLite, it succeeded */
		QUERY_FAILED = 1,
		QUERY_TUPLES_OK = 2, /* the answer is in m_answer; never set for SQLite */
		QUERY_NOT_STORED = 3 /* StoreQueryResult failed */
	};

	db_op();

	virtual bool ConnectDB(string name) = 0;
	virtual int BeginTransctionDB() = 0;
	virtual bool ExecSQLStatement(string statement) = 0;
	virtual int StoreQueryResult() = 0;
	virtual void ReleaseQueryResult() = 0;
	virtual int EndTransctionDB() = 0;
	virtual int CloseDB() = 0;
	virtual ~db_op() {}

	bool TransactionBegin(const char *name);
	bool DoQuery(const char *statement);
	void ReleaseAnswer();
	bool TransactionCommit();
	bool TransactionAbort();
	bool TransactionEnd();

	db_files &GetAnswer() { return m_answer; }
	void SetAnswer(const db_files &answer) { m_answer = answer; }
	const char *GetErrorMessage() { return m_errorMessage.c_str(); }

	/* 0x00 */ db_files m_answer; /* the answer to the last query */
	/* 0x1C */ map<string, db_files::DataType> m_types; /* the column types by their name in the database */
	/* 0x28 */ int m_state; /* unused, but part of the layout */
	/* 0x2C */ int m_queryStatus; /* unused, but part of the layout */
	/* 0x30 */ string m_name; /* the name of the database */
	/* 0x34 */ string m_errorMessage;
}; /* size = 0x3C, with the pointer to the virtual functions at 0x38 */

#endif
