/*
 * CCmnHeader: the 128 bytes that begin every file of JustSystems, with the format of the file and a comment.
 */

#ifndef ATOK12ENGINE_CMNHEADER_H
#define ATOK12ENGINE_CMNHEADER_H

#include "dicdata.h"

const int CMNHEADER_SIZE = 0x80;
const int CMNHEADER_ID_SIZE = 8;
const int CMNHEADER_COMMENT_SIZE = 0x40;
const char CMNHEADER_JS_ID[CMNHEADER_ID_SIZE] = "DIC";
const char CMNHEADER_ATOK_ID[CMNHEADER_ID_SIZE] = "ATOK12";
/* The date of the format, in BCD. */
const unsigned char CMNHEADER_FORMAT_DATE[4] = { 0x19, 0x89, 0x02, 0x22 };

class CCmnHeader : public CDicData {
public:
	CCmnHeader();
	virtual ~CCmnHeader();
	virtual int Read(CAtokFile &file, unsigned long pos, unsigned long len);
	virtual int Write(CAtokFile &file, unsigned long pos, unsigned long len);
	void SetJSFileID(const unsigned char *id);
	void SetJSFileDetail(const unsigned char *detail);
	int IsJsDic();
	int IsAtokDic();
	/* Writes the header in buf, as it is in the file. */
	unsigned char *GetData(unsigned char *buf);
	void SetComment(const unsigned char *src);
	void SetData(const unsigned char *src);
	void SetDate(unsigned short year, unsigned short month, unsigned short day);
	unsigned char *GetJsFileID() { return jsFileID; }
	unsigned char *GetJSFileDetail() { return jsFileDetail; }
	unsigned long GetJSDicID() { return jsDicID; }
	void SetJSDicID(unsigned long id) { jsDicID = id; }
	unsigned long GetVersion() { return version; }
	unsigned long GetLotNo() { return lotNo; }
	void SetVersion(unsigned long n) { version = n; }
	void SetLotNo(unsigned long n) { lotNo = n; }
	unsigned char *GetComment() { return comment; }

private:
	unsigned char jsFileID[CMNHEADER_ID_SIZE];
	unsigned char jsFileDetail[CMNHEADER_ID_SIZE];
	unsigned char comment[CMNHEADER_COMMENT_SIZE];
	unsigned long jsDicID;
	unsigned long version;
	unsigned long lotNo;
	/* Year, month and day in BCD. */
	unsigned char date[3];
};

#endif
