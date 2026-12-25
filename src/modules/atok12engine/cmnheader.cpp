/*
 * The bytes that begin every file of JustSystems: reading, writing and changing them.
 */

#include "constatok.h"
#include "constdic.h"
#include "cmnheader.h"
#include "memutil.h"

#define BCD(n) ((n) / 10 * 16 + (n) % 10)

CCmnHeader::CCmnHeader()
{
	version = 0;
	jsDicID = 0;
	lotNo = 0;
	dZeroMemory(jsFileID, CMNHEADER_ID_SIZE);
	dZeroMemory(jsFileDetail, CMNHEADER_ID_SIZE);
	dZeroMemory(comment, CMNHEADER_COMMENT_SIZE);
	dZeroMemory(date, sizeof(date));
}

CCmnHeader::~CCmnHeader()
{}

/* len: CMNHEADER_SIZE at most, here and in Write(). */
int CCmnHeader::Read(CAtokFile &file, unsigned long pos, unsigned long len)
{
	unsigned char buf[CMNHEADER_SIZE];

	if (!file.Seek(pos)) {
		error = file.GetLastError();
		return 0;
	}
	if (!file.Read(buf, len)) {
		error = file.GetLastError();
		return 0;
	}
	SetData(buf);
	return 1;
}

int CCmnHeader::Write(CAtokFile &file, unsigned long pos, unsigned long len)
{
	unsigned char buf[CMNHEADER_SIZE];

	if (!file.Seek(pos)) {
		error = file.GetLastError();
		return 0;
	}
	if (!file.Write(GetData(buf), len)) {
		error = file.GetLastError();
		return 0;
	}
	return 1;
}

void CCmnHeader::SetJSFileID(const unsigned char *id)
{
	dCopyMemory(jsFileID, id, CMNHEADER_ID_SIZE);
}

void CCmnHeader::SetJSFileDetail(const unsigned char *detail)
{
	dCopyMemory(jsFileDetail, detail, CMNHEADER_ID_SIZE);
}

int CCmnHeader::IsJsDic()
{
	if (!dStrCompare(jsFileID, (const unsigned char *)CMNHEADER_JS_ID))
		return 1;
	return 0;
}

int CCmnHeader::IsAtokDic()
{
	/* "ATOK": the version does not matter. */
	if (!dStrCompareN(jsFileDetail, (const unsigned char *)CMNHEADER_ATOK_ID, 4))
		return 1;
	return 0;
}

unsigned char *CCmnHeader::GetData(unsigned char *buf)
{
	unsigned char *p = buf;

	dZeroMemory(p, CMNHEADER_SIZE);
	dCopyMemory(p, jsFileID, CMNHEADER_ID_SIZE);
	p += CMNHEADER_ID_SIZE;
	dCopyMemory(p, jsFileDetail, CMNHEADER_ID_SIZE);
	p += CMNHEADER_ID_SIZE;
	/* The bytes that are skipped stay 0; what they are for, and the 1 after the date, is not known. */
	p += 2;
	*p = jsDicID;
	p++;
	*p = version;
	*p++;
	*p = lotNo;
	p++;
	dCopyMemory(p, date, sizeof(date));
	p += sizeof(date);
	p += 7;
	*p = 1;
	p++;
	p += 28;
	dCopyMemory(p, CMNHEADER_FORMAT_DATE, sizeof(CMNHEADER_FORMAT_DATE));
	p += sizeof(CMNHEADER_FORMAT_DATE);
	dCopyMemory(p, comment, CMNHEADER_COMMENT_SIZE);
	return buf;
}

void CCmnHeader::SetComment(const unsigned char *src)
{
	dCopyMemory(comment, src, CMNHEADER_COMMENT_SIZE);
}

void CCmnHeader::SetData(const unsigned char *src)
{
	dCopyMemory(jsFileID, src, CMNHEADER_ID_SIZE);
	src += CMNHEADER_ID_SIZE;
	dCopyMemory(jsFileDetail, src, CMNHEADER_ID_SIZE);
	src += CMNHEADER_ID_SIZE;
	src += 2;
	jsDicID = *src++;
	version = *src++;
	lotNo = *src;
	src++;
	/* The date and the rest are not kept. */
	src += 43;
	dCopyMemory(comment, src, CMNHEADER_COMMENT_SIZE);
}

void CCmnHeader::SetDate(unsigned short year, unsigned short month, unsigned short day)
{
	year %= 100;
	date[0] = BCD(year);
	date[1] = BCD(month);
	date[2] = BCD(day);
}
