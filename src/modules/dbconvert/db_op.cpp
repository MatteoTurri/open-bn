/*
 * db_op: the operations on a database that do not depend on its kind.
 */

#include "db_op.h"

db_op::db_op()
{
	m_state = DB_CONNECTED;
	m_queryStatus = QUERY_COMMAND_OK;
}

/* Connects to the database and begins a transaction. */
bool db_op::TransactionBegin(const char *name)
{
	if (!ConnectDB(string(name)))
		return false;
	return BeginTransctionDB();
}

/* Executes a statement; returns whether it succeeded. */
bool db_op::DoQuery(const char *statement)
{
	return ExecSQLStatement(string(statement)) == true;
}

void db_op::ReleaseAnswer()
{
	ReleaseQueryResult();
}

/* Do nothing: the transaction ends in TransactionEnd. */
bool db_op::TransactionCommit()
{
	return true;
}

bool db_op::TransactionAbort()
{
	return true;
}

/* Ends the transaction and closes the connection, which sqlite_op leaves open. */
bool db_op::TransactionEnd()
{
	if (!EndTransctionDB())
		return false;
	return CloseDB();
}
