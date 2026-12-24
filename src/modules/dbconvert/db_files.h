/*
 * The contents of a database table in memory: the description of its columns and its rows, all kept as strings. The
 * two database classes (db_op.h) return the answer to a query in one.
 */

#ifndef DB_FILES_H
#define DB_FILES_H

#include <string>
#include <vector>

class db_files {
public:
	/* The type of a column, an index into the SQL type names of GetFieldTypeStr. */
	enum DataType {
		DT_TINYINT,
		DT_SMALLINT,
		DT_MEDIUMINT,
		DT_INT,
		DT_BIGINT,
		DT_FLOAT,
		DT_REAL,
		DT_NUMERIC,
		DT_DATE,
		DT_DATETIME,
		DT_TIMESTAMP,
		DT_TIME,
		DT_YEAR,
		DT_CHAR,
		DT_VARCHAR,
		DT_TINYTEXT,
		DT_TEXT,
		DT_MEDIUMTEXT,
		DT_LONGTEXT,
		DT_ENUM,
		DT_SET,
		DT_NCHAR,
		DT_NVARCHAR
	};

	/* A column. */
	struct tag_field_attr {
		/* 0x00 */ string name;
		/* 0x04 */ DataType type;
		/* 0x08 */ int size; /* the PQfsize of the column; 0 for SQLite */
		/* 0x0C */ int modification; /* the PQfmod of the column, 4 less for a DT_CHAR; 0 for SQLite */
	}; /* size = 0x10 */

	db_files();
	~db_files();

	int IsExistData();
	int GetFieldCount() { return m_fields.size(); }
	int GetRowCount() { return m_rows.size(); }
	void AddField(tag_field_attr &attr);
	void AddNewTupleLine();
	void AddNewData(string &data);
	void ModifyFieldname(int field, const char *name);
	const char *GetFieldName(int field);
	DataType GetFieldType(int field);
	const char *GetFieldTypeStr(int field);
	int GetFieldSize(int field);
	int GetFieldModification(int field);
	const char *GetFieldData(int row, int field);
	void DeleteRow(int row);
	void clear();
	db_files &operator=(const db_files &other);

private:
	/* 0x00 */ vector<tag_field_attr> m_fields;
	/* 0x0C */ vector<vector<string> > m_rows;
	/* 0x18 */ int m_exist; /* set once a column has been added */
}; /* size = 0x1C */

#endif
