/*
 * The operations of sqlite_op, through the SQLite library.
 */

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/stat.h>
#include <strstream.h>
#include "sqlite.h"
#include "sqlite_op.h"

/* Callback of the statements without an answer: ignores the row. */
static int IgnoreAnswer(void *arg, int count, char **values, char **names)
{
	return 0;
}

/* Callback of ExecSQLStatement: adds a row to the answer of the sqlite_op; the first one also sets its columns. */
static int StoreAnswer(void *arg, int count, char **values, char **names)
{
	sqlite_op *db = (sqlite_op *)arg;
	db_files files;

	files = db->GetAnswer();
	if (!files.IsExistData()) {
		files.clear();
		for (int i = 0; i < count; i++) {
			db_files::tag_field_attr attr;

			attr.name = names[i];
			attr.type = db_files::DT_TINYINT;
			attr.size = 0;
			attr.modification = 0;
			files.AddField(attr);
		}
	}
	files.AddNewTupleLine();
	for (int i = 0; i < count; i++) {
		string data;

		if (values[i] == 0)
			data = "";
		else
			data = values[i];
		files.AddNewData(data);
	}
	db->SetAnswer(files);
	return 0;
}

sqlite_op::sqlite_op()
{}

sqlite_op::~sqlite_op()
{}

/* Opens the database file name; makes its directory first if it is missing or a file. */
bool sqlite_op::ConnectDB(string name)
{
	char *message;

	m_name = name;
	{
		string dir = m_name;
		struct stat st;

		dir.erase(dir.rfind("/"), dir.length() - dir.rfind("/"));
		if (stat(dir.c_str(), &st) < 0) {
			mkdir(dir.c_str(), 776); /* NOTE: bug: the modes are in decimal */
		} else if (!S_ISDIR(st.st_mode)) {
			unlink(dir.c_str());
			mkdir(dir.c_str(), 667);
		}
	}
	m_db = sqlite_open(name.c_str(), 0666, &message);
	if (m_db == 0) {
		strstream text;

		/* NOTE: bug: no ends, so the text that str() returns is not terminated */
		text << "Cloud not open database <" << name << "> : " << message << endl;
		m_errorMessage = text.str(); /* NOTE: bug: nobody frees the buffer that str() returns */
		m_state = DB_NOT_CONNECTED;
		if (message != 0)
			free(message);
		return false;
	}
	m_state = DB_CONNECTED;
	if (message != 0)
		free(message);
	return true;
}

int sqlite_op::BeginTransctionDB()
{
	char *message = 0;

	m_result = sqlite_exec(m_db, "begin;", IgnoreAnswer, 0, &message);
	if (m_result != SQLITE_OK) {
		m_errorMessage = "Could not begin transction <" + m_name + "> : " + message;
		m_state = DB_FAILED;
		sqlite_close(m_db);
		m_db = 0;
		if (message != 0)
			free(message);
		return 0;
	}
	m_state = DB_IN_TRANSACTION;
	if (message != 0)
		free(message);
	return 1;
}

/* Executes a statement and adds its rows to m_answer. */
bool sqlite_op::ExecSQLStatement(string statement)
{
	char *message = 0;

	m_result = sqlite_exec(m_db, statement.c_str(), StoreAnswer, this, &message);
	if (m_result != SQLITE_OK) {
		strstream text;

		text << "Could not execute Command: <" << statement << "> " << "[" << m_result << "] " << message
		     << ends;
		m_errorMessage = text.str(); /* NOTE: bug: nobody frees the buffer that str() returns */
		m_state = DB_IN_TRANSACTION;
		m_queryStatus = QUERY_FAILED;
		if (message != 0)
			free(message);
		return false;
	}
	m_state = DB_IN_TRANSACTION;
	m_queryStatus = QUERY_COMMAND_OK;
	if (message != 0)
		free(message);
	return true;
}

/* Does nothing: ExecSQLStatement has stored the answer. */
int sqlite_op::StoreQueryResult()
{
	return 1;
}

void sqlite_op::ReleaseQueryResult()
{
	m_answer.clear();
}

int sqlite_op::EndTransctionDB()
{
	char *message;

	m_result = sqlite_exec(m_db, "end;", IgnoreAnswer, 0, &message);
	if (m_result != SQLITE_OK) {
		m_errorMessage = "Could not finish transction <" + m_name + "> : " + message;
		m_state = DB_FAILED;
		sqlite_close(m_db);
		m_db = 0;
		return 0; /* NOTE: bug: message is not freed */
	}
	m_state = DB_TRANSACTION_OK;
	return 1;
}

int sqlite_op::CloseDB()
{
	return 1; /* NOTE: bug: the database stays open */
}
