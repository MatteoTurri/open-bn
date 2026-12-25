/*
 * CDicIchion: what the dictionary has for the readings of a single character (ichion, one sound).
 */

#ifndef ATOK12ENGINE_DICICHION_H
#define ATOK12ENGINE_DICICHION_H

#include "dictable.h"

const unsigned short DICICHION_NO_HINOR = 0xFFFF;
const int DICICHION_KOSU = 0x100;
/* In the file: the bytes of appInfo, then the numbers of hinOrIchion. */
const int DICICHION_SIZE = 0x300;

class CDicIchion : public CDicTable {
public:
	CDicIchion();
	virtual ~CDicIchion();
	virtual int Read(CAtokFile &file, unsigned long pos, unsigned long len);
	virtual int Write(CAtokFile &file, unsigned long pos, unsigned long len);
	int ChangeAppInfo(unsigned short c, unsigned char info);
	int ChangeIchion(unsigned short c, unsigned short hinOrNo);
	virtual int Init();
	int SetIchionDic(const unsigned char *info, const unsigned short *hinOrNo);
	void SetData(const unsigned char *src);
	unsigned char *GetData(unsigned char *dst);
	unsigned char GetAppInfo(unsigned short c) { return appInfo[c]; }
	unsigned short GetHinOrIchion(unsigned short c) { return hinOrIchion[c]; }

private:
	unsigned char appInfo[DICICHION_KOSU]; /* APPINFO_* */
	/* The number of a set of CDicHinOrTbl, DICICHION_NO_HINOR if there is no word. */
	unsigned short hinOrIchion[DICICHION_KOSU];
};

#endif
