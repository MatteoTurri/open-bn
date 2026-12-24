/*
 * The operations of pgsql_op, through libpq.
 */

#include <strstream.h>
#include "pgsql_op.h"

pgsql_op::pgsql_op()
{
	m_host = 0;
	m_port = 0;
	m_options = 0;
	m_tty = 0;

	m_types["bool"] = db_files::DT_TINYINT;
	m_types["int2"] = db_files::DT_SMALLINT;
	m_types["int4"] = db_files::DT_INT;
	m_types["int8"] = db_files::DT_BIGINT;
	m_types["date"] = db_files::DT_DATE;
	m_types["time"] = db_files::DT_TIME;
	m_types["timestamp"] = db_files::DT_TIMESTAMP;
	m_types["bpchar"] = db_files::DT_CHAR;
	m_types["varchar"] = db_files::DT_VARCHAR;
}

pgsql_op::~pgsql_op()
{
	m_types.clear();
}

/* Connects to the database name of the default server. */
bool pgsql_op::ConnectDB(string name)
{
	m_name = name;
	m_conn = PQsetdb(m_host, m_port, m_options, m_tty, m_name.c_str());
	if (PQstatus(m_conn) == CONNECTION_BAD) {
		m_errorMessage = "Could not connect DB <" + m_name + ">";
		m_state = DB_NOT_CONNECTED;
		m_name.erase(m_name.begin(), m_name.end());
		PQfinish(m_conn);
		return false;
	}
	m_state = DB_CONNECTED;
	return true;
}

int pgsql_op::BeginTransctionDB()
{
	m_result = PQexec(m_conn, "BEGIN");
	if (PQresultStatus(m_result) != PGRES_COMMAND_OK) {
		m_errorMessage = "Could not begin transcation DB <" + m_name + ">";
		m_state = DB_FAILED;
		m_name.erase(m_name.begin(), m_name.end());
		PQclear(m_result);
		PQfinish(m_conn);
		return 0;
	}
	m_state = DB_TRANSACTION_OK;
	m_queryStatus = QUERY_COMMAND_OK;
	PQclear(m_result);
	return 1;
}

/* Executes a statement and stores its answer, if it has one, in m_answer. */
bool pgsql_op::ExecSQLStatement(string statement)
{
	bool succeeded;

	m_result = PQexec(m_conn, statement.c_str());
	switch (PQresultStatus(m_result)) {
	case PGRES_COMMAND_OK:
		m_queryStatus = QUERY_COMMAND_OK;
		m_fieldCount = 0;
		m_rowCount = 0;
		m_answer.clear();
		succeeded = true;
		break;
	case PGRES_TUPLES_OK:
		m_fieldCount = PQnfields(m_result);
		m_rowCount = PQntuples(m_result);
		if (!StoreQueryResult()) {
			m_queryStatus = QUERY_NOT_STORED;
			succeeded = false;
		} else {
			m_queryStatus = QUERY_TUPLES_OK;
			succeeded = true;
		}
		break;
	case PGRES_FATAL_ERROR:
		m_errorMessage = PQresultErrorMessage(m_result);
		m_errorMessage += "\nError:";
		m_errorMessage += PQresStatus(PQresultStatus(m_result));
		m_errorMessage += ". Statement: " + statement;
		m_queryStatus = QUERY_FAILED;
		PQclear(m_result);
		/* A missing table: a new transaction, since the error has aborted the current one. */
		if (m_errorMessage.find("does not exist") != string::npos) {
			EndTransctionDB();
			BeginTransctionDB();
		}
		return false;
	default:
		m_errorMessage = PQresultErrorMessage(m_result);
		m_errorMessage += "\nError:";
		m_errorMessage += PQresStatus(PQresultStatus(m_result));
		m_errorMessage += ". Statement: " + statement;
		m_queryStatus = QUERY_FAILED;
		succeeded = false;
		break;
	}
	PQclear(m_result);
	return succeeded;
}

/*
 * Copies the columns and the rows of m_result to m_answer. The name of a column type comes from the table pg_type; a
 * type that is not in m_types counts as DT_TINYINT.
 */
int pgsql_op::StoreQueryResult()
{
	int row, field;

	m_answer.clear();
	map<Oid, db_files::DataType> types; /* the types already looked up in pg_type */
	for (field = 0; field < m_fieldCount; field++) {
		db_files::tag_field_attr attr;
		strstream query;

		attr.name = PQfname(m_result, field);
		int oid = PQftype(m_result, field);
		if (types.end() == types.find(oid)) {
			query << "SELECT * FROM pg_type WHERE oid=" << oid << ";" << ends;
			/* NOTE: bug: nobody frees the buffer that str() returns */
			PGresult *result = PQexec(m_conn, query.str());
			if (PQresultStatus(result) != PGRES_TUPLES_OK) {
				m_errorMessage = "Could not get TYPE OID";
				m_answer.clear();
				PQclear(result);
				return 0;
			}
			types[oid] = m_types[PQgetvalue(result, 0, 0)];
			PQclear(result);
			query.clear(); /* redundant as written */
		}
		attr.type = types[oid];
		attr.size = PQfsize(m_result, field);
		attr.modification = PQfmod(m_result, field);
		if (attr.type == db_files::DT_CHAR)
			attr.modification -= 4; /* PQfmod counts the 4 bytes of the length header too */
		m_answer.AddField(attr);
	}
	for (row = 0; row < m_rowCount; row++) {
		m_answer.AddNewTupleLine();
		for (field = 0; field < m_fieldCount; field++) {
			string data(PQgetvalue(m_result, row, field));

			m_answer.AddNewData(data);
		}
	}
	return 1;
}

void pgsql_op::ReleaseQueryResult()
{
	m_answer.clear();
}

int pgsql_op::EndTransctionDB()
{
	m_result = PQexec(m_conn, "END");
	if (PQresultStatus(m_result) != PGRES_COMMAND_OK) {
		m_errorMessage = "Could not end transcation DB <" + m_name + ">";
		m_state = DB_FAILED;
		m_name.erase(m_name.begin(), m_name.end());
		PQclear(m_result);
		PQfinish(m_conn);
		return 0;
	}
	m_state = DB_TRANSACTION_OK;
	m_queryStatus = QUERY_COMMAND_OK;
	PQclear(m_result);
	return 1;
}

int pgsql_op::CloseDB()
{
	m_name.erase(m_name.begin(), m_name.end());
	ReleaseQueryResult();
	PQfinish(m_conn);
	return 1;
}
