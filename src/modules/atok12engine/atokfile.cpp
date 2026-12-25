/*
 * A file of the engine, on the calls of the system layer. The functions return 0 on a failure, but for GetLength().
 */

#include "constatok.h"
#include "constdic.h"
#include "atokerror.h"
#include "atokfile.h"
#include "memutil.h"
#include "system.h"

CAtokFile::CAtokFile()
{
	file = FILE_CLOSED;
	info.valid = 0;
	name[0] = 0;
	error = 0;
	gid = -1;
	uid = -1;
}

CAtokFile::~CAtokFile()
{
	if (file != FILE_CLOSED)
		Close();
}

int CAtokFile::SetFileName(const unsigned char *file_name)
{
	dStrCopy(name, file_name);
	return 1;
}

/* Closes the file if it is open in another mode. */
int CAtokFile::SetOpenMode(unsigned long mode)
{
	if (file != FILE_CLOSED) {
		if (open_mode == mode)
			return 1;
		else
			Close();
	}
	open_mode = mode;
	return 1;
}

/* The mode is not kept: nothing sets share_mode. */
int CAtokFile::SetShareMode(unsigned long mode)
{
	return 1;
}

/* Reads the information again; file_info gets what the call before had read, if it had found the file. */
int CAtokFile::GetFileInfo(tagFILEINFO *file_info)
{
	void *find;

	if (info.valid && file_info)
		dCopyMemory(file_info, &info, sizeof(info));
	info.valid = 0;
	if (!dFindFirstFile(name, &info, &find, uid, gid)) {
		error = ATOKERR_FILE_NOT_FOUND;
		return 0;
	}
	info.valid = 1;
	dFindClose(find);
	return 1;
}

int CAtokFile::Open()
{
	int share;

	if (file != FILE_CLOSED) {
		error = ATOKERR_OPEN;
		return 0;
	}
	share = !(open_mode & FILE_WRITE); /* dOpenFile() does not look at it */
	if (!dOpenFile(name, open_mode, share, &file, uid, gid)) {
		error = dConvertErrorCode();
		return 0;
	}
	return 1;
}

int CAtokFile::Open(const unsigned char *file_name, unsigned long mode)
{
	SetFileName(file_name);
	SetOpenMode(mode);
	return Open();
}

int CAtokFile::Create()
{
	if (file != FILE_CLOSED) {
		error = ATOKERR_OPEN;
		return 0;
	}
	if (!dCreateFile(name, &file, uid, gid)) {
		error = dConvertErrorCode();
		return 0;
	}
	return 1;
}

int CAtokFile::Create(const unsigned char *file_name)
{
	SetFileName(file_name);
	return Create();
}

/* Returns 1 also when the file has fewer bytes than size. */
int CAtokFile::Read(void *buf, unsigned long size)
{
	if (!buf || !size)
		return 0;
	if (!dReadFile(file, (unsigned char *)buf, size)) {
		error = dConvertErrorCode();
		return 0;
	}
	return 1;
}

int CAtokFile::Write(const void *buf, unsigned long size)
{
	if (!size)
		return 0;
	if (!dWriteFile(file, (const unsigned char *)buf, size)) {
		error = dConvertErrorCode();
		return 0;
	}
	return 1;
}

int CAtokFile::Seek(unsigned long offset)
{
	if (!dSetFilePointer(file, offset, FILE_FROM_BEGIN, 0)) {
		error = dConvertErrorCode();
		return 0;
	}
	return 1;
}

int CAtokFile::SeekToBegin()
{
	if (!dSetFilePointer(file, 0, FILE_FROM_BEGIN, 0)) {
		error = dConvertErrorCode();
		return 0;
	}
	return 1;
}

int CAtokFile::SeekToEnd()
{
	if (!dSetFilePointer(file, 0, FILE_FROM_END, 0)) {
		error = dConvertErrorCode();
		return 0;
	}
	return 1;
}

int CAtokFile::Flush()
{
	if (!dFlushFileBuf(file)) {
		error = dConvertErrorCode();
		return 0;
	}
	return 1;
}

int CAtokFile::Close()
{
	if (file != FILE_CLOSED) {
		if (!dCloseFile(file)) {
			error = dConvertErrorCode();
			return 0;
		}
		file = FILE_CLOSED;
	}
	return 1;
}

int CAtokFile::Lock(unsigned long offset, unsigned long size)
{
	if (!dLockFile(file, offset, size)) {
		error = dConvertErrorCode();
		return 0;
	}
	return 1;
}

int CAtokFile::Unlock(unsigned long offset, unsigned long size)
{
	if (!dUnlockFile(file, offset, size)) {
		error = dConvertErrorCode();
		return 0;
	}
	return 1;
}

/* Only goes to length: dSetEndOfFile() does not cut the file. */
int CAtokFile::SetLength(unsigned long length)
{
	if (!Seek(length))
		return 0;
	if (!dSetEndOfFile(file)) {
		error = dConvertErrorCode();
		return 0;
	}
	return 1;
}

/* Returns the size of the file, -1 on a failure; the position goes to the end. */
unsigned long CAtokFile::GetLength()
{
	unsigned long pos;

	if (!dSetFilePointer(file, 0, FILE_FROM_END, &pos)) {
		error = dConvertErrorCode();
		return -1;
	} else {
		return pos;
	}
}
