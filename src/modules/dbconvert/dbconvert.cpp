/*
 * The dbconvert module (/opt0/bn/modules/dbconvert.so): the Small natives "dbconv*", which convert the photo, music
 * and movie databases from PostgreSQL to SQLite on a job thread, and start and stop the PostgreSQL server.
 */

#include <errno.h>
#include <fcntl.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <iostream.h>
#include <strstream.h>
#include <string>
#include "amx.h"
#include "thread/thjob.h"
#include "db_files.h"
#include "db_op.h"
#include "pgsql_op.h"
#include "sqlite_op.h"

/* The PostgreSQL database that holds the tables of the three SQLite ones. */
#define PGSQL_DB_NAME "bndb"
#define SQLITE_DIR    "/opt1/database/sqlite"

#define POSTGRES_SCRIPT   "/etc/rc.d/init.d/postgresql"
#define POSTGRES_PID_FILE "/var/run/postmaster.pid"
/* Made when the result is positive: also for CONV_RECORDS_IN_BOTH and CONV_NO_RECORDS. */
#define CONVERTED_FILE "/var/lock/dbconv"

/* The most records of a table that are converted. */
static const int MAX_RECORDS = 100000;

/* The status of the conversion: CONV_RUNNING, then the result of ConvertDatabases. */
enum {
	CONV_TOO_MANY_RECORDS = -2,
	CONV_FAILED = -1,
	CONV_RUNNING = 0,
	CONV_CONVERTED = 1,
	CONV_RECORDS_IN_BOTH = 2, /* a table has records in both databases */
	CONV_NO_RECORDS = 3       /* the last table had no records, or could not be read */
};

/* The columns that the conversion functions look at. */
enum {
	PHOTO_INFO_TYPE = 0,
	PHOTO_ALBUM_URI = 5
};
enum {
	MUSIC_FORMAT = 18
};
enum {
	MOVIE_CONTENT_ATTR = 7
};

/* Changes the records of a table, read from the two databases, before they are written to SQLite. */
typedef int (*ch_proc)(db_files &pgsql_data, db_files &sqlite_data);

/* A SQLite database. */
struct conv_database {
	/* 0x00 */ unsigned int count; /* number of tables */
	/* 0x04 */ const char *path;
	/* 0x08 */ const char **names;   /* the names of the tables */
	/* 0x0C */ const char **columns; /* their column definitions */
	/* 0x10 */ ch_proc *procs;       /* their conversion functions, 0 where there is none */
}; /* size = 0x14 */

/* The flags of conv_option. */
enum {
	CONV_KEEP_PGSQL = 1 /* leave the records in PostgreSQL */
};

/* The options of ConvertDatabases. unk_04 is only ever set to 0, which does not tell what it is. */
struct conv_option {
	/* 0x00 */ unsigned short flags; /* CONV_KEEP_PGSQL */
	/* 0x04 */ int unk_04;           /* unused, but part of the layout */
}; /* size = 0x08 */

/* The progress of the conversion. unk_04 is only ever set to 0, as in conv_option. */
struct conv_progress {
	/* 0x00 */ int status; /* CONV_* */
	/* 0x04 */ int unk_04; /* unused, but part of the layout */
	/* 0x08 */ int database; /* the database being converted, from 1 */
	/* 0x0C */ int tables;   /* the number of tables of all the databases */
	/* 0x10 */ int record;   /* the records of the current table already written */
	/* 0x14 */ int records;  /* the number of records of the current table, at least 1 */
}; /* size = 0x18 */

static int photo_ch_proc(db_files &pgsql_data, db_files &sqlite_data);
static int music_ch_proc(db_files &pgsql_data, db_files &sqlite_data);
static int movie_ch_proc(db_files &pgsql_data, db_files &sqlite_data);

static bool IsPostgresRunning();

static thJob *conv_job = 0;
static conv_progress progress;

static const char *movie_names[] = {
	"sce_movie",
};

static const char *music_names[] = {
	"scei_jukebox",
	"scei_jukebox_pd",
	"scei_jukebox_favorite_color",
};

static const char *photo_names[] = {
	"sce_photo",
};

static const char *movie_columns[] = {
	"\"title\" character varying, \"album_name\" character varying, \"create_date\" character varying, "
	"\"uri\" character varying, \"album_id\" character varying, \"content_type\" integer, "
	"\"content_subtype\" integer, \"content_attr\" integer, \"table_version\" integer",
};

static const char *music_columns[] = {
	"\"version\" smallint DEFAULT 1,\"url\" charactor varying, \"trackno\" integer, \"discid\" charator(8), "
	"\"language\" smallint DEFAULT 0, \"albumname\" character varying DEFAULT 'Unknown title', "
	"\"albumname2\" character varying DEFAULT 'Unknown title', "
	"\"songname\" character varying DEFAULT 'Unknown title', "
	"\"songname2\" character varying DEFAULT 'Unknown title', "
	"\"artistname\" character varying DEFAULT 'Unknown Artist', "
	"\"artistname2\" character varying DEFAULT 'Unknown Artist', \"length\" time, \"datasize\" integer, "
	"\"playtimes\" integer DEFAULT 0, \"checkouttimes\" integer DEFAULT 0, "
	"\"importdate\" timestamp with time zone, \"lastplaydate\" timestamp with time zone, "
	"\"genre\" character varying, \"format\" smallint, \"usagerule\" character varying, \"album_no\" integer",
	"\"version\" smallint DEFAULT 1, \"pdtype\" smallint, \"contenturi\" character varying, "
	"\"usageruleuri\" character varying, \"mgid\" character(32), \"fileno\" integer, "
	"\"hashid\" character(16), \"contentid\" character(40)",
	"\"version\" smallint DEFAULT 1, \"url\" character varying, \"favorite\" smallint, "
	"\"entrydate\" timestamp with time zone",
};

static const char *photo_columns[] = {
	"\"info_type\" integer DEFAULT 0, \"info_flag\" integer DEFAULT 0, "
	"\"title\" character varying DEFAULT 'unknown title', "
	"\"album_name\" character varying DEFAULT 'unknown album', \"content_uri\" character varying, "
	"\"album_uri\" character varying, "
	"\"create_date\" timestamp with time zone DEFAULT '2000-01-01 00:00:00', "
	"\"play_order\" integer DEFAULT 0, \"publish_id\" character(16) DEFAULT 'BNIMG-00000', "
	"\"table_verion\" integer DEFAULT 200",
};

ch_proc photo_ch_proc_ary[] = {
	photo_ch_proc,
};

ch_proc music_ch_proc_ary[] = {
	music_ch_proc,
	0,
	0,
};

ch_proc movie_ch_proc_ary[] = {
	movie_ch_proc,
};

static const conv_database databases[] = {
	{ 1, SQLITE_DIR "/photo.db", photo_names, photo_columns, photo_ch_proc_ary },
	{ 3, SQLITE_DIR "/music.db", music_names, music_columns, music_ch_proc_ary },
	{ 1, SQLITE_DIR "/movie.db", movie_names, movie_columns, movie_ch_proc_ary },
};

/* Creates the table name, unless it exists already; returns 0, -1 on an error. */
int CreateNewTable(string &name, db_op &op)
{
	strstream query;
	unsigned int i;
	unsigned int j;

	/* The bound counts the words of the table, not its rows; every name is found before the end of the table. */
	for (i = 0; i < sizeof(databases) / sizeof(int); i++) {
		for (j = 0; j < databases[i].count; j++) {
			if (name == databases[i].names[j])
				break;
		}
		if (j < databases[i].count)
			break;
	}
	query << "CREATE TABLE " << name << " (" << databases[i].columns[j] << ");" << ends;
	/* Once the table is made, the second attempt ends the loop. */
	while (1) {
		if (!op.DoQuery(query.str())) { /* NOTE: bug: nobody frees the buffer that str() returns */
			string message = op.GetErrorMessage();

			if (message.find("already exists") != string::npos)
				break;
			cout << message << endl;
			return -1;
		}
	}
	return 0;
}

/* Adds the records of data to a table, which is created if it does not exist; returns 0, -1 on an error. */
static int InsertRecords(string &table, db_op &op, db_files &data)
{
	strstream head;
	int i;
	int j;

	head << "INSERT INTO " << table;
	head << " ( ";
	for (j = 0; j < data.GetFieldCount(); j++) {
		head << data.GetFieldName(j);
		if (j < data.GetFieldCount() - 1)
			head << ", ";
	}
	head << " ) VALUES ( " << ends;
	progress.record = 0;
	for (i = 0; i < data.GetRowCount(); i++, progress.record++) {
		strstream query;

		query << head.str(); /* NOTE: bug: nobody frees the buffers that str() returns, here and below */
		for (j = 0; j < data.GetFieldCount(); j++) {
			{
				string value = data.GetFieldData(i, j);
				int pos = value.find("'");

				while (pos != string::npos) {
					value.insert(pos, "'");
					pos += 2;
					pos = value.find("'", pos);
				}
				query << "'" << value << "'";
			}
			if (j < data.GetFieldCount() - 1)
				query << ", ";
		}
		query << ");" << ends;
		if (!op.DoQuery(query.str())) {
			string message = op.GetErrorMessage();

			cout << op.GetErrorMessage() << endl;
			if (message.find("no such table") != string::npos
			    || message.find("does not exist") != string::npos) {
				if (CreateNewTable(table, op) < 0) {
					cout << op.GetErrorMessage() << endl;
					return -1;
				}
				i = -1; /* again from the first record; progress.record goes on */
			} else {
				return -1;
			}
		}
	}
	return 0;
}

/* Deletes the records of a table; returns 0, -1 on an error. */
static int DeleteRecords(db_op &op, string &table)
{
	string query;

	query = "DELETE FROM " + table + ";";
	if (!op.DoQuery(query.c_str())) {
		cout << op.GetErrorMessage() << endl;
		return -1;
	}
	return 0;
}

/*
 * Drops the PostgreSQL records of type 4 whose album is among those of SQLite. It never finds any: ConvertDatabases
 * stops before it when both databases have records.
 */
static int photo_ch_proc(db_files &pgsql_data, db_files &sqlite_data)
{
	if (!sqlite_data.IsExistData())
		return 0;
	for (int i = 0; i < pgsql_data.GetRowCount(); i++) {
		if (string(pgsql_data.GetFieldData(i, PHOTO_INFO_TYPE)) == "4") {
			/* NOTE: bug: no break after DeleteRow, row i may then be past the end */
			for (int j = 0; j < sqlite_data.GetRowCount(); j++) {
				if (string(sqlite_data.GetFieldData(j, PHOTO_ALBUM_URI))
				    == string(pgsql_data.GetFieldData(i, PHOTO_ALBUM_URI)))
					pgsql_data.DeleteRow(i);
			}
		}
	}
	return 0;
}

/* Looks for the records of format -2 in both databases, but does nothing with them. */
static int music_ch_proc(db_files &pgsql_data, db_files &sqlite_data)
{
	for (int i = 0; i < sqlite_data.GetRowCount(); i++) {
		if (string(sqlite_data.GetFieldData(i, MUSIC_FORMAT)) == "-2") {
			for (int j = 0; j < pgsql_data.GetRowCount(); j++) {
				if (string(pgsql_data.GetFieldData(j, MUSIC_FORMAT)) == "-2") {
					/* redundant as written */
				}
			}
		}
	}
	return 0;
}

/* Looks for the records with the content attribute 129 in both databases, but does nothing with them. */
static int movie_ch_proc(db_files &pgsql_data, db_files &sqlite_data)
{
	for (int i = 0; i < sqlite_data.GetRowCount(); i++) {
		if (string(sqlite_data.GetFieldData(i, MOVIE_CONTENT_ATTR)) == "129") {
			for (int j = 0; j < pgsql_data.GetRowCount(); j++) {
				if (string(pgsql_data.GetFieldData(j, MOVIE_CONTENT_ATTR)) == "129") {
					/* redundant as written */
				}
			}
		}
	}
	return 0;
}

/* Reads a table of PostgreSQL into data; returns 0, -1 on an error. */
static int ReadPgsqlTable(string &table, db_files &data)
{
	string query;
	pgsql_op op;

	if (!op.TransactionBegin(PGSQL_DB_NAME)) {
		cout << op.GetErrorMessage() << endl;
		return -1;
	}
	query = "SELECT * FROM " + table + ";";
	if (!op.DoQuery(query.c_str())) {
		cout << op.GetErrorMessage() << endl;
		return -1; /* NOTE: bug: no TransactionEnd, the connection stays open */
	}
	data = op.GetAnswer();
	op.ReleaseAnswer();
	if (!op.TransactionEnd()) {
		cout << op.GetErrorMessage() << endl;
		return -1;
	}
	return 0;
}

/* Adds the records of data to a table of PostgreSQL; returns 0, -1 on an error. Not called. */
static int WritePgsqlTable(string &table, db_files &data)
{
	pgsql_op op;
	int ret;

	if (!op.TransactionBegin(PGSQL_DB_NAME)) {
		cout << op.GetErrorMessage() << endl;
		return -1;
	}
	progress.records = data.GetRowCount();
	if (progress.records == 0)
		progress.records = 1;
	ret = InsertRecords(table, op, data);
	progress.record = 0;
	if (ret < 0)
		return ret; /* NOTE: bug: no TransactionEnd, the connection stays open */
	if (!op.TransactionEnd()) {
		cout << op.GetErrorMessage() << endl;
		return -1;
	}
	return 0;
}

/* Deletes the records of a table of PostgreSQL; returns 0, -1 on an error. */
static int DeletePgsqlTable(string &table)
{
	string query; /* unused, but part of the layout */
	pgsql_op op;

	if (!op.TransactionBegin(PGSQL_DB_NAME)) {
		cout << op.GetErrorMessage() << endl;
		return -1;
	}
	if (DeleteRecords(op, table) < 0) {
		cout << op.GetErrorMessage() << endl;
		return -1; /* NOTE: bug: no TransactionEnd, the connection stays open */
	}
	if (!op.TransactionEnd()) {
		cout << op.GetErrorMessage() << endl;
		return -1;
	}
	return 0;
}

/* Reads a table of the SQLite database path into data; returns 0, -1 on an error. */
static int ReadSqliteTable(string &path, string &table, db_files &data)
{
	sqlite_op op;
	strstream query;

	if (!op.TransactionBegin(path.c_str())) {
		cout << op.GetErrorMessage() << endl;
		return -1;
	}
	query << "SELECT * FROM " << table.c_str() << ";" << ends;
	if (!op.DoQuery(query.str())) { /* NOTE: bug: nobody frees the buffer that str() returns */
		cout << "Could not exectue SQL statement:" << query.str() << endl;
		op.TransactionEnd();
		return -1;
	}
	if (!op.TransactionEnd()) {
		cout << op.GetErrorMessage() << endl;
		return -1;
	}
	data = op.GetAnswer();
	op.ReleaseAnswer();
	return 0;
}

/* Adds the records of data to a table of the SQLite database path; returns 0, -1 on an error. */
static int WriteSqliteTable(string &path, string &table, db_files &data)
{
	sqlite_op op;
	int ret;

	if (!op.TransactionBegin(path.c_str())) {
		cout << op.GetErrorMessage() << endl;
		return -1;
	}
	CreateNewTable(table, op);
	progress.records = data.GetRowCount();
	if (progress.records == 0)
		progress.records = 1;
	ret = InsertRecords(table, op, data);
	if (ret < 0)
		return ret; /* NOTE: bug: no TransactionEnd, the database stays locked */
	if (!op.TransactionEnd()) {
		cout << op.GetErrorMessage() << endl;
		return -1;
	}
	return 0;
}

/* Deletes the records of a table of the SQLite database path; returns 0, -1 on an error. Not called. */
static int DeleteSqliteTable(string &path, string &table)
{
	string query; /* unused, but part of the layout */
	sqlite_op op;

	if (!op.TransactionBegin(path.c_str())) {
		cout << op.GetErrorMessage() << endl;
		return -1;
	}
	if (DeleteRecords(op, table) < 0) {
		cout << op.GetErrorMessage() << endl;
		return -1; /* NOTE: bug: no TransactionEnd, the database stays locked */
	}
	if (!op.TransactionEnd()) {
		cout << op.GetErrorMessage() << endl;
		return -1;
	}
	return 0;
}

/*
 * Moves the records of every table from PostgreSQL to SQLite and keeps progress up to date; returns CONV_*. A
 * table that cannot be read from PostgreSQL is skipped. Stops at the first table that has records in both
 * databases: the tables after it are not converted.
 */
static int ConvertDatabases(conv_option &option)
{
	db_files pgsql_data;
	db_files sqlite_data;

	progress.database = 0;
	progress.tables = 0;
	if (!IsPostgresRunning()) {
		cout << "Postgres is not running" << endl;
		return CONV_FAILED;
	}
	{
		struct stat st;

		if (stat(SQLITE_DIR, &st) == -1) {
			if (mkdir(SQLITE_DIR, 0550) == -1 && errno != EEXIST)
				return CONV_FAILED;
		}
	}
	for (unsigned int i = 0; i < sizeof(databases) / sizeof(databases[0]); i++)
		progress.tables += databases[i].count;
	for (unsigned int i = 0; i < sizeof(databases) / sizeof(databases[0]); i++) {
		progress.record = 0;
		progress.database++;
		for (unsigned int j = 0; j < databases[i].count; j++) {
			string path = databases[i].path;
			string table = databases[i].names[j];

			pgsql_data.clear();
			sqlite_data.clear();
			if (ReadPgsqlTable(table, pgsql_data) < 0)
				continue;
			if (ReadSqliteTable(path, table, sqlite_data) < 0)
				sqlite_data.clear();
			if (sqlite_data.GetRowCount() > 0 && pgsql_data.GetRowCount() > 0)
				return CONV_RECORDS_IN_BOTH;
			if (pgsql_data.GetRowCount() > MAX_RECORDS) {
				cout << "over 100000 records in PostgreSQL DB" << endl;
				return CONV_TOO_MANY_RECORDS;
			}
			/*
			 * NOTE: bug: procs[i] should be procs[j]: music_ch_proc never runs, which changes nothing, and for
			 * the movies it reads past the end of movie_ch_proc_ary
			 */
			if (databases[i].procs && databases[i].procs[i] && databases[i].procs[j])
				databases[i].procs[j](pgsql_data, sqlite_data);
			/* NOTE: bug: the records are lost if writing them to SQLite then fails */
			if (!(option.flags & CONV_KEEP_PGSQL)) {
				if (DeletePgsqlTable(table) < 0)
					return CONV_FAILED;
			}
			if (WriteSqliteTable(path, table, pgsql_data) < 0)
				return CONV_FAILED;
		}
	}
	if (pgsql_data.GetRowCount() == 0)
		return CONV_NO_RECORDS;
	return CONV_CONVERTED;
}

/* Runs the script of the PostgreSQL server with command, and waits for its end unless that is "stop". */
static int ControlPostgres(const char *command)
{
	pid_t pid;
	int status;

	pid = fork();
	if (pid == -1)
		return -1;
	if (pid == 0) {
		execlp(POSTGRES_SCRIPT, POSTGRES_SCRIPT, command, 0);
		exit(0);
	}
	if (strcmp(command, "stop") != 0)
		wait(&status);
	return 0;
}

static int StartPostgres()
{
	return ControlPostgres("start");
}

static int StopPostgres()
{
	return ControlPostgres("stop");
}

static bool IsPostgresRunning()
{
	struct stat st;

	return stat(POSTGRES_PID_FILE, &st) == 0;
}

/* Job callback (worker thread): converts the databases. */
static void ConvertRun(thJob *job)
{
	conv_option option;

	option.flags = 0;
	option.unk_04 = 0;
	progress.status = ConvertDatabases(option);
	if (progress.status > 0) {
		close(open(CONVERTED_FILE, O_CREAT | O_SYNC, 0440));
		sync();
	}
}

/* Job callback: the job is complete as soon as its thread ends. */
static bool ConvertFinished(thJob *job, void *user)
{
	return true;
}

static cell AMX_NATIVE_CALL n_dbconvStart(AMX *amx, cell *params);
static cell AMX_NATIVE_CALL n_dbconvGetStatus(AMX *amx, cell *params);
static cell AMX_NATIVE_CALL n_dbconvSync(AMX *amx, cell *params);
static cell AMX_NATIVE_CALL n_dbconvDestroy(AMX *amx, cell *params);
static cell AMX_NATIVE_CALL n_dbconvPQStart(AMX *amx, cell *params);
static cell AMX_NATIVE_CALL n_dbconvPQIsRun(AMX *amx, cell *params);

AMX_NATIVE_INFO FuncTable[] = {
	{ "dbconvStart", n_dbconvStart },
	{ "dbconvGetStatus", n_dbconvGetStatus },
	{ "dbconvDestroy", n_dbconvDestroy },
	{ "dbconvSync", n_dbconvSync },
	{ "dbconvPQStart", n_dbconvPQStart },
	{ "dbconvPQIsRun", n_dbconvPQIsRun },
	{ 0, 0 },
};

/* Entry points that bn resolves by name after dlopen (app/module.cpp): nothing to do. */
extern "C" void Init()
{}

extern "C" void Exit()
{}

/* dbconvStart(): starts the conversion; returns 0, -1 if there is one already. */
static cell AMX_NATIVE_CALL n_dbconvStart(AMX *amx, cell *params)
{
	/* NOTE: bug: reset before the test of conv_job: after a conversion, a second call leaves CONV_RUNNING */
	progress.status = CONV_RUNNING;
	progress.unk_04 = 0;
	progress.record = 0;
	progress.records = 1;
	if (conv_job != 0)
		return -1;
	conv_job = 0; /* redundant as written */
	conv_job = new thJob(0, ConvertRun, ConvertFinished, 0);
	conv_job->start();
	return 0;
}

/*
 * dbconvGetStatus(&database, &tables, &table_percent, &status): the database being converted, from 1, the number of
 * tables of all the databases, the percentage of the current table already converted, and CONV_*.
 */
static cell AMX_NATIVE_CALL n_dbconvGetStatus(AMX *amx, cell *params)
{
	cell *dest;

	if (amx_GetAddr(amx, params[1], &dest) == AMX_ERR_NONE)
		*dest = progress.database;
	if (amx_GetAddr(amx, params[2], &dest) == AMX_ERR_NONE)
		*dest = progress.tables;
	if (amx_GetAddr(amx, params[3], &dest) == AMX_ERR_NONE)
		*dest = (cell)((float)progress.record * 100.0f / (float)progress.records);
	if (amx_GetAddr(amx, params[4], &dest) == AMX_ERR_NONE)
		*dest = progress.status;
	return 1;
}

/* dbconvSync(): meant to return 0 while the conversion runs, then to release its thread and return 1. */
static cell AMX_NATIVE_CALL n_dbconvSync(AMX *amx, cell *params)
{
	if (conv_job == 0)
		return 1;
	if (conv_job->m_abortFlag)
		return 1;
	if (conv_job->IsRelease())
		return 1;
	/* NOTE: bug: the test is inverted: 1 while the conversion runs, 0 once it is over */
	if (conv_job->IsEnd())
		return 0;
	conv_job->release();
	conv_job = 0;
	return 1;
}

/* dbconvDestroy(): deletes the thread of the conversion and stops the PostgreSQL server. */
static cell AMX_NATIVE_CALL n_dbconvDestroy(AMX *amx, cell *params)
{
	delete conv_job; /* NOTE: bug: does not wait for the thread, which may go on in the memory freed here */
	conv_job = 0;
	StopPostgres();
	return 1;
}

/* dbconvPQStart(): starts the PostgreSQL server. */
static cell AMX_NATIVE_CALL n_dbconvPQStart(AMX *amx, cell *params)
{
	StartPostgres();
	return 1;
}

/* dbconvPQIsRun(): whether the PostgreSQL server runs. */
static cell AMX_NATIVE_CALL n_dbconvPQIsRun(AMX *amx, cell *params)
{
	return IsPostgresRunning();
}
