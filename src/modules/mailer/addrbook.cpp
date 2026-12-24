/*
 * The address book. Every change writes the whole file again.
 */

#include "addrbook.h"
#include "lib/scepfsd.h"
#include "memcard/scemc.h"
#include "pfs.h"
#include <stdio.h>
#include <string.h>
#include <string>

#define ADDR_FILE HOME_URI "/mailaddr.dat"

struct ADDR_RECORD {
	/* 0x00 */ char name[ADDR_FIELD_SIZE];
	/* 0x80 */ char addr[ADDR_FIELD_SIZE];
}; /* size = 0x100 */

/* What AddrSetAddr does to the file. */
enum {
	ADDR_ADD = 0,
	ADDR_REPLACE = 1,
	ADDR_REMOVE = 2
};

/* Returns the number of records of the file, and goes back to its start. */
static int l_CountRecords(int fd)
{
	int count;

	scepfsLseek(fd, 0, SCE_SEEK_SET);
	count = scepfsLseek(fd, 0, SCE_SEEK_END) / sizeof(ADDR_RECORD);
	scepfsLseek(fd, 0, SCE_SEEK_SET);
	return count;
}

int AddrCountAddr()
{
	BOOL mounted;
	string uri = ADDR_FILE;
	string path = PfsConvUri(uri, &mounted);
	int count = 0;
	int fd = scepfsOpen(path.c_str(), SCE_RDONLY);

	if (fd >= 0) {
		count = l_CountRecords(fd);
		scepfsClose(fd);
	}
	return count;
}

/*
 * Replaces the entry index, or adds a first one if index is negative; if name and addr are both NULL, removes the
 * entry. Returns FALSE if addr is empty or the file cannot be opened.
 */
BOOL AddrSetAddr(int index, char *name, char *addr)
{
	BOOL mounted;
	string uri = ADDR_FILE;
	string path = PfsConvUri(uri, &mounted);
	int count = 0;
	ADDR_RECORD *records = NULL;
	int mode;
	int kept;
	int i;
	int fd;

	if (addr != NULL && strlen(addr) == 0)
		return FALSE;
	fd = scepfsOpen(path.c_str(), SCE_RDONLY);
	if (fd >= 0) {
		count = l_CountRecords(fd);
		if (count > 0) {
			records = new ADDR_RECORD[count];
			for (i = 0; i < count; i++)
				memset(&records[i], 0, sizeof(ADDR_RECORD));
			scepfsRead(fd, records, count * sizeof(ADDR_RECORD));
		}
		scepfsClose(fd);
	}
	fd = scepfsOpen(path.c_str(), SCE_WRONLY | SCE_CREAT | SCE_TRUNC); /* NOTE: bug: no mode for a new file */
	if (fd >= 0) {
		if (name == NULL && addr == NULL)
			mode = ADDR_REMOVE;
		else if (index <= -1)
			mode = ADDR_ADD;
		else
			mode = ADDR_REPLACE;
		switch (mode) {
		case ADDR_ADD:
			kept = 0;
			break;
		case ADDR_REPLACE:
			kept = index;
			break;
		case ADDR_REMOVE:
			kept = index;
			break;
		}
		/* NOTE: bug: the writes are not checked: on a full disk this cuts the book and returns TRUE */
		scepfsWrite(fd, records, kept * sizeof(ADDR_RECORD));
		i = kept;
		switch (mode) {
		case ADDR_ADD: {
			ADDR_RECORD record;

			memset(&record, 0, sizeof(record));
			strcpy(record.name, name);
			strcpy(record.addr, addr);
			scepfsWrite(fd, &record, sizeof(record));
			break;
		}
		case ADDR_REPLACE: {
			ADDR_RECORD record;

			memset(&record, 0, sizeof(record));
			strcpy(record.name, name);
			strcpy(record.addr, addr);
			scepfsWrite(fd, &record, sizeof(record));
			i++;
			break;
		}
		case ADDR_REMOVE:
			i++;
			break;
		}
		scepfsWrite(fd, records + i, (count - i) * sizeof(ADDR_RECORD));
		scepfsClose(fd);
		PfsSync();
	} else {
		if (records != NULL)
			delete[] records;
		return FALSE;
	}
	if (records != NULL)
		delete[] records;
	return TRUE;
}

/* Copies an entry; name and addr can be NULL. Returns TRUE even if the entry does not exist. */
BOOL AddrGetAddr(int index, char *name, char *addr)
{
	BOOL mounted;
	string uri = ADDR_FILE;
	string path = PfsConvUri(uri, &mounted);
	int fd = scepfsOpen(path.c_str(), SCE_RDONLY);

	if (fd >= 0) {
		char record[sizeof(ADDR_RECORD) + 1];

		l_CountRecords(fd);
		if (scepfsLseek(fd, index * sizeof(ADDR_RECORD), SCE_SEEK_CUR) >= 0
		    && scepfsRead(fd, record, sizeof(ADDR_RECORD)) > 0) {
			if (name != NULL)
				memcpy(name, record, ADDR_FIELD_SIZE);
			if (addr != NULL)
				memcpy(addr, record + ADDR_FIELD_SIZE, ADDR_FIELD_SIZE);
		}
		scepfsClose(fd);
	}
	return TRUE;
}

/* Returns the entry with this address, other than skip: -1 if there is none, -2 if there is no address book. */
int AddrCheckAddr(int skip, char *addr)
{
	ADDR_RECORD record;
	BOOL mounted;
	string uri = ADDR_FILE;
	string path = PfsConvUri(uri, &mounted);
	int result = -1;
	int fd = scepfsOpen(path.c_str(), SCE_RDONLY);

	if (fd >= 0) {
		int count = l_CountRecords(fd);

		for (int i = 0; i < count; i++) {
			scepfsRead(fd, &record, sizeof(record));
			if (i == skip)
				continue;
			if (strcmp(record.addr, addr) == 0) {
				result = i;
				break;
			}
		}
		scepfsClose(fd);
	} else {
		result = -2;
	}
	return result;
}
