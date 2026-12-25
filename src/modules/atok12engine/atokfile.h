/*
 * CAtokFile: a file opened with the rights of a user.
 */

#ifndef ATOK12ENGINE_ATOKFILE_H
#define ATOK12ENGINE_ATOKFILE_H

#include "system.h"

/* The handle of a file that is not open. */
#define FILE_CLOSED ((void *)-1)

class CAtokFile {
	friend class CDicSet;

public:
	CAtokFile();
	virtual ~CAtokFile();
	virtual int SetFileName(const unsigned char *file_name);
	virtual int SetOpenMode(unsigned long mode);
	virtual int SetShareMode(unsigned long mode);
	virtual int GetFileInfo(tagFILEINFO *file_info);
	virtual int Open();
	virtual int Open(const unsigned char *file_name, unsigned long mode);
	virtual int Create();
	virtual int Create(const unsigned char *file_name);
	virtual int Seek(unsigned long offset);
	virtual int SeekToBegin();
	virtual int SeekToEnd();
	virtual int SetLength(unsigned long length);
	virtual unsigned long GetLength();
	virtual int Read(void *buf, unsigned long size);
	virtual int Write(const void *buf, unsigned long size);
	virtual int Lock(unsigned long offset, unsigned long size);
	virtual int Unlock(unsigned long offset, unsigned long size);
	virtual int Flush();
	virtual int Close();

	unsigned long GetLastError() const { return error; }
	const unsigned char *GetFileName() const { return name; }
	unsigned long GetOpenMode() { return open_mode; }
	unsigned long GetShareMode() { return share_mode; }

	/* The owner of the files that are made, -1 is nobody. */
	unsigned long uid;
	unsigned long gid;

protected:
	void *file;
	unsigned char name[264];
	tagFILEINFO info;
	unsigned long open_mode;
	unsigned long share_mode;
	unsigned long error;
};

#endif
