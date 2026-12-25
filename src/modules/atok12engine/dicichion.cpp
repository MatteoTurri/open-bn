/*
 * A summary of the readings of a single character: a small table, to know their parts of speech without the blocks.
 */

#include "constatok.h"
#include "constdic.h"
#include "dicichion.h"
#include "memutil.h"

CDicIchion::CDicIchion()
{}

CDicIchion::~CDicIchion()
{}

int CDicIchion::Read(CAtokFile &file, unsigned long pos, unsigned long len)
{
	unsigned char buf[DICICHION_SIZE];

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

/* Does nothing if the table has not changed. */
int CDicIchion::Write(CAtokFile &file, unsigned long pos, unsigned long len)
{
	unsigned char buf[DICICHION_SIZE];

	if (!changed)
		return 1;
	if (!file.Seek(pos)) {
		error = file.GetLastError();
		return 0;
	}
	if (!file.Write(GetData(buf), len)) {
		error = file.GetLastError();
		return 0;
	}
	changed = 0;
	return 1;
}

int CDicIchion::ChangeAppInfo(unsigned short c, unsigned char info)
{
	if (appInfo[c] == info)
		return 1;
	appInfo[c] = info;
	changed = 1;
	return 1;
}

int CDicIchion::ChangeIchion(unsigned short c, unsigned short hinOrNo)
{
	if (hinOrIchion[c] == hinOrNo) {
		return 1;
	} else {
		hinOrIchion[c] = hinOrNo;
		changed = 1;
		return 1;
	}
}

/* Makes a table where no character is a reading. */
int CDicIchion::Init()
{
	dZeroMemory(appInfo, sizeof(appInfo));
	dFillMemory(hinOrIchion, sizeof(hinOrIchion), 0xFF);
	return 1;
}

int CDicIchion::SetIchionDic(const unsigned char *info, const unsigned short *hinOrNo)
{
	dCopyMemory(appInfo, info, sizeof(appInfo));
	dCopyMemory(hinOrIchion, hinOrNo, sizeof(hinOrIchion));
	return 1;
}

/* Takes the table from the form that it has in the file, the high byte first. */
void CDicIchion::SetData(const unsigned char *src)
{
	unsigned short w;
	unsigned long i;

	dCopyMemory(appInfo, src, DICICHION_KOSU);
	src += DICICHION_KOSU;
	for (i = 0; i < DICICHION_KOSU; i++) {
		w = src[i * 2];
		hinOrIchion[i] = (w * 0x100 & 0xFF00) + src[i * 2 + 1];
	}
}

/* Writes the table in the form that it has in the file; returns dst. */
unsigned char *CDicIchion::GetData(unsigned char *dst)
{
	unsigned char *p = dst;
	unsigned short w;
	unsigned long i;

	dCopyMemory(p, appInfo, DICICHION_KOSU);
	p += DICICHION_KOSU;
	for (i = 0; i < DICICHION_KOSU; i++) {
		w = hinOrIchion[i];
		p[i * 2] = w / 0x100;
		p[i * 2 + 1] = w;
	}
	return dst;
}
