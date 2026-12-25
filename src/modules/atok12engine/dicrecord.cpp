/*
 * A record of the dictionary in memory, a reading with its words, and what the block and the tables of the file tell of
 * it: the place of its contents, the number of its set of parts of speech, the marks of what its words have.
 */

#include "constatok.h"
#include "constdic.h"
#include "dicrecord.h"
#include "atokerror.h"
#include "memutil.h"

/* No place and no number yet. */
#define RECORD_NONE 0xFFFF

CDicRecord::CDicRecord()
{
	key[0] = 0;
	contAddr = RECORD_NONE;
	hinOrNo = RECORD_NONE;
	btLinkIndex = RECORD_NONE;
	tgkAndExApp = 0;
	appInfo = 0;
	cont.Init();
}

CDicRecord::~CDicRecord()
{}

int CDicRecord::Init()
{
	key[0] = 0;
	btLinkIndex = 0;
	contAddr = RECORD_NONE;
	hinOrNo = RECORD_NONE;
	tgkAndExApp = 0;
	appInfo = 0;
	cont.Init();
	return 1;
}

int CDicRecord::SetKey(const unsigned char *src)
{
	unsigned long len;

	if (!src) {
		error = 0;
		return 0;
	}
	len = dStrLength(src);
	if (len > DIC_YOMI_MAX) {
		error = ATOKERR_KEY_TOO_LONG;
		return 0;
	}
	dStrCopy(key, src);
	key[len] = DIC_YOMI_END;
	key[len + 1] = 0;
	return 1;
}

int CDicRecord::SetCont(const CDicContEdit &src)
{
	if (!cont.Copy(src))
		return 0;
	appInfo = cont.GetAppInfo();
	return 1;
}

int CDicRecord::SetRecordData(const unsigned char *tail)
{
	unsigned short pos = 0;

	if (!cont.SetContData(&tail[contAddr], pos)) {
		error = cont.GetLastError();
		return 0;
	}
	return 1;
}

int CDicRecord::SetContData(const unsigned char *src)
{
	unsigned short pos = 0;

	if (!cont.SetContData(src, pos)) {
		error = cont.GetLastError();
		return 0;
	}
	return 1;
}

int CDicRecord::GetRecordData(unsigned char *tail)
{
	unsigned short pos = 0;

	if (!cont.GetContData(&tail[contAddr], pos)) {
		error = cont.GetLastError();
		return 0;
	}
	return 1;
}

/* Returns yomi, that gets the reading without DIC_YOMI_END. */
unsigned char *CDicRecord::GetYomi(unsigned char *yomi)
{
	unsigned long len;

	if (!(len = dStrLength(key))) {
		yomi[0] = 0;
	} else {
		dStrCopy(yomi, key);
		*(yomi + len - 1) = 0;
	}
	return yomi;
}

int CDicRecord::IsSameKey(const unsigned char *yomi)
{
	unsigned char buf[sizeof(key)];
	unsigned long len;

	dStrCopy(buf, key);
	len = dStrLength(buf);
	if (!len)
		return 0;
	buf[len - 1] = 0;
	if (dStrCompare(buf, yomi) == 0)
		return 1;
	return 0;
}

/* Whether the record was found in a block after Init(): the numbers of the links begin with 1. */
int CDicRecord::IsBtLinkExist()
{
	return btLinkIndex != 0;
}

int CDicRecord::SetTangoInfo(const CTangoInfoEdit &tango)
{
	if (!cont.SetTangoInfo(tango)) {
		error = cont.GetLastError();
		return 0;
	}
	appInfo |= tango.GetAppInfo();
	return 1;
}

int CDicRecord::SetTangoInfo(const CTangoInfoEdit &tango, unsigned short no)
{
	if (!cont.SetTangoInfo(tango, no)) {
		error = cont.GetLastError();
		return 0;
	}
	appInfo |= tango.GetAppInfo();
	return 1;
}

int CDicRecord::DeleteTango(const tagTANGO *tango, tagHYOKIMODE &mode)
{
	if (!cont.DeleteTango(tango, mode)) {
		error = cont.GetLastError();
		return 0;
	}
	appInfo = cont.GetAppInfo();
	return 1;
}

int CDicRecord::ChangeTango(const tagTANGO *from, const tagTANGO *to, tagHYOKIMODE &mode, unsigned long time)
{
	if (!cont.ChangeTango(from, to, mode, time)) {
		error = cont.GetLastError();
		return 0;
	}
	appInfo = cont.GetAppInfo();
	return 1;
}

void CDicRecord::ChgTangoKind(unsigned short no, unsigned long kind)
{
	cont.ChgTangoKind(no, kind);
}

/* Puts the word `no` in the place n of the order in which the words are offered. */
int CDicRecord::SetLineupInfo(unsigned short no, unsigned long n)
{
	if (!cont.SetLineupInfo(no, n)) {
		error = cont.GetLastError();
		return 0;
	}
	return 1;
}

int CDicRecord::GetKakari(tagDICGET *get, unsigned short no)
{
	if (!cont.GetKakari(get, no)) {
		error = cont.GetLastError();
		return 0;
	}
	return 1;
}

/* Learns get->kakari for the reading, with the word `no`; the other form learns the part of speech of tango. */
int CDicRecord::LrnKakari(const tagDICGET *get, unsigned short no)
{
	if (!cont.LrnKakari(get, no)) {
		error = cont.GetLastError();
		return 0;
	}
	appInfo |= APPINFO_KAKARI;
	return 1;
}

int CDicRecord::LrnKakari(const tagTANGO *tango)
{
	if (!cont.LrnKakari(tango)) {
		error = cont.GetLastError();
		return 0;
	}
	appInfo |= APPINFO_KAKARI;
	return 1;
}

/* Whether the word has comments of the user; no: gets its number, and is where to start. */
int CDicRecord::IsUserCmntExist(const tagTANGO *tango, unsigned short &no, tagHYOKIMODE &mode)
{
	if (!cont.IsSameTangoExist(tango, mode, no, 1, 0))
		return 0;
	return cont.IsUserCmntExist(no, tango->hinsi);
}

int CDicRecord::GetCmntInfo(unsigned short no, CCmntInfo &info)
{
	if (!cont.GetCmntInfo(no, info)) {
		error = cont.GetLastError();
		return 0;
	}
	return 1;
}

int CDicRecord::SetCmntInfo(const tagTANGO *tango, tagHYOKIMODE &mode, const CCmntInfo &info)
{
	unsigned short no = 0;

	if (!cont.IsSameTangoExist(tango, mode, no, 1, 0)) {
		error = ATOKERR_WORD_NOT_FOUND;
		return 0;
	}
	if (!cont.SetCmntInfo(no, info)) {
		error = cont.GetLastError();
		return 0;
	}
	appInfo = cont.GetAppInfo();
	return 1;
}

/* A learnt word becomes a registered one; kind is without the AUTOKIND_* of its high half. */
void CDicRecord::SetLrnToAppend(unsigned short no, unsigned long kind)
{
	cont.SetLrnToAppend(no, kind & 0xFFFF);
	if (cont.IsDeleted(no))
		cont.SetUndelete(no);
	appInfo = cont.GetAppInfo();
}
