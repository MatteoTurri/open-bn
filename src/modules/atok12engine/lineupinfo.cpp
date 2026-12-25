/*
 * The order in which the words of a record are offered (lineup): the list of their numbers, which is saved in the
 * record. A word that is learnt or registered goes to the first place.
 */

#include "constatok.h"
#include "constdic.h"
#include "lineupinfo.h"

CLineupInfo::CLineupInfo()
{
	infoCtr = 0;
}

CLineupInfo::~CLineupInfo()
{}

int CLineupInfo::Init()
{
	infoCtr = 0;
	return 1;
}

int CLineupInfo::Copy(const CLineupInfo &src)
{
	unsigned long i;

	infoCtr = src.infoCtr;
	for (i = 0; i < infoCtr; i++)
		info[i] = src.info[i];
	return 1;
}

/* The form of the file: how many words there are, then their numbers, two bytes each, the high one first. */
int CLineupInfo::GetData(unsigned char *dst)
{
	unsigned long i;

	*dst = infoCtr / 0x100;
	dst++;
	*dst = infoCtr;
	dst++;
	for (i = 0; i < infoCtr; i++) {
		*dst = info[i] / 0x100;
		dst++;
		*dst = info[i];
		dst++;
	}
	return 1;
}

int CLineupInfo::SetData(const unsigned char *src)
{
	unsigned short w;
	unsigned long i;

	w = *src++;
	infoCtr = w * 0x100 + *src++;
	if (infoCtr > LINEUP_MAX) {
		error = 0;
		return 0;
	}
	for (i = 0; i < infoCtr; i++) {
		w = *src++;
		info[i] = w * 0x100 + *src++;
	}
	return 1;
}

unsigned short CLineupInfo::Get(unsigned long n)
{
	if (infoCtr < n) /* the number after the last word is let through */
		return 0xFFFF;
	return info[n];
}

int CLineupInfo::Add(unsigned short tangoNo)
{
	if (infoCtr + 1 > sizeof(info) / sizeof(info[0]))
		return 0;
	info[infoCtr] = tangoNo;
	infoCtr++;
	return 1;
}

int CLineupInfo::Insert(unsigned long n, unsigned short tangoNo)
{
	if (infoCtr < n)
		return 0;
	/* The last word is lost if there is no more room. */
	if (infoCtr + 1 > sizeof(info) / sizeof(info[0]))
		infoCtr--;
	dMoveMemory(&info[n + 1], &info[n], (infoCtr - n) * sizeof(unsigned short));
	info[n] = tangoNo;
	infoCtr++;
	return 1;
}

/* n must not be after the word. A deleted word comes back. */
int CLineupInfo::Move(unsigned long n, unsigned short tangoNo)
{
	unsigned long i;

	for (i = 0; i < infoCtr; i++) {
		if ((info[i] & KOHO_NO_MASK) == tangoNo) {
			dMoveMemory(&info[n + 1], &info[n], (i - n) * sizeof(unsigned short));
			info[n] = tangoNo;
			return 1;
		}
	}
	return 0;
}

unsigned long CLineupInfo::GetIndex(unsigned short tangoNo)
{
	unsigned long i;

	for (i = 0; i < infoCtr; i++) {
		if ((info[i] & KOHO_NO_MASK) == tangoNo)
			return i;
	}
	return -1;
}

int CLineupInfo::Delete(unsigned short tangoNo)
{
	unsigned long n = GetIndex(tangoNo);

	if (n != -1) {
		info[n] |= KOHO_DELETED;
		return 1;
	}
	return 0;
}

int CLineupInfo::Undelete(unsigned short tangoNo)
{
	unsigned long n = GetIndex(tangoNo);

	if (n != -1) {
		info[n] &= ~KOHO_DELETED;
		return 1;
	}
	return 0;
}

/* Takes away the number of a word that is no longer in the record. */
int CLineupInfo::Remove(unsigned short tangoNo)
{
	unsigned long n = GetIndex(tangoNo);
	unsigned long i;

	if (n != -1) {
		if (n != infoCtr - 1)
			dMoveMemory(&info[n], &info[n + 1], (infoCtr - n) * sizeof(unsigned short));
		infoCtr--;
		/* The words after it in the record have one number less. */
		for (i = 0; i < infoCtr; i++) {
			if ((info[i] & KOHO_TANGO_MASK) > tangoNo)
				info[i] = (info[i] & KOHO_TANGO_MASK) - 1; /* NOTE: bug: KOHO_DELETED is lost */
		}
		return 1;
	}
	return 0;
}
