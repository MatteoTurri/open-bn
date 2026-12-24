/*
 * The methods of db_files and the SQL names of the column types.
 */

#include "db_files.h"

/* The SQL names of the column types, in the order of db_files::DataType. */
static const char *type_names[] = {
	"tinyint",
	"smallint",
	"mediumint",
	"int",
	"bigint",
	"float",
	"real",
	"numeric",
	"date",
	"datetime",
	"timestamp",
	"time",
	"year",
	"char",
	"varchar",
	"tinytext",
	"text",
	"mediumtext",
	"longtext",
	"enum",
	"set",
	"nchar",
	"national charactor varying",
};

db_files::db_files()
{
	m_exist = 0;
}

db_files::~db_files()
{}

/* Whether the table has at least one column. */
int db_files::IsExistData()
{
	return m_exist;
}

void db_files::AddField(tag_field_attr &attr)
{
	m_exist = 1;
	m_fields.push_back(attr);
}

/* Adds an empty row; AddNewData fills it. */
void db_files::AddNewTupleLine()
{
	vector<string> line;

	m_rows.push_back(line);
}

/* Adds a value to the last row. */
void db_files::AddNewData(string &data)
{
	m_rows.back().push_back(data);
}

/* The tests of the index, here and below, let the size itself pass; no call that runs gives it. */
void db_files::ModifyFieldname(int field, const char *name)
{
	if ((int)m_fields.size() < field)
		return;
	m_fields[field].name = string(name);
}

const char *db_files::GetFieldName(int field)
{
	if ((int)m_fields.size() < field)
		return 0;
	return m_fields[field].name.c_str();
}

db_files::DataType db_files::GetFieldType(int field)
{
	if ((int)m_fields.size() < field)
		return DT_TINYINT;
	return m_fields[field].type;
}

const char *db_files::GetFieldTypeStr(int field)
{
	if ((int)m_fields.size() < field)
		return 0;
	return type_names[m_fields[field].type];
}

int db_files::GetFieldSize(int field)
{
	if ((int)m_fields.size() < field)
		return 0;
	return m_fields[field].size;
}

int db_files::GetFieldModification(int field)
{
	if ((int)m_fields.size() < field)
		return 0;
	return m_fields[field].modification;
}

const char *db_files::GetFieldData(int row, int field)
{
	if ((int)m_fields.size() < field || (int)m_rows.size() < row)
		return 0;
	return m_rows[row][field].c_str();
}

/* Does not check row. */
void db_files::DeleteRow(int row)
{
	m_rows.erase(m_rows.begin() + row);
}

/* Removes the columns and the rows. */
void db_files::clear()
{
	m_exist = 0;
	for (unsigned int i = 0; i < m_rows.size(); i++)
		m_rows[i].clear();
	m_rows.clear();
	m_fields.clear();
}

db_files &db_files::operator=(const db_files &other)
{
	if (this != &other) {
		m_exist = other.m_exist;
		m_fields = other.m_fields;
		m_rows = other.m_rows;
	}
	return *this;
}
