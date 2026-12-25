/*
 * The comments of a word: one of them (CCmntData), and all of them (CCmntInfo).
 */

#include "constatok.h"
#include "constdic.h"
#include "cmntinfo.h"
#include "atokerror.h"
#include "memutil.h"

/* MergeCmnt() adds no comment over this number. */
#define MERGE_KOSU_MAX 10

CCmntData::CCmntData()
{
	unsigned long i;

	size = 0;
	id = 0;
	attr = 0;
	hinsiNo = 0;
	subKosu = 0;
	dZeroMemory(str, sizeof(str));
	for (i = 0; i < CMNT_KOSU_MAX; i++)
		sub[i] = 0;
}

CCmntData::~CCmntData()
{
	unsigned long i;

	if (attr & CMNT_ATTR_SUB) {
		for (i = 0; i < subKosu; i++)
			delete[] sub[i];
	}
}

int CCmntData::Init()
{
	unsigned long i;

	size = 0;
	id = 0;
	hinsiNo = 0;
	dZeroMemory(str, sizeof(str));
	if (attr & CMNT_ATTR_SUB) {
		for (i = 0; i < subKosu; i++)
			delete[] sub[i];
	}
	attr = 0;
	subKosu = 0;
	return 1;
}

int CCmntData::Copy(const CCmntData &src)
{
	unsigned short len;
	unsigned long i;

	Init();
	size = src.size;
	id = src.id;
	attr = src.attr;
	if (attr & CMNT_ATTR_HINSI)
		hinsiNo = src.hinsiNo;
	if (attr & CMNT_ATTR_STR)
		dWStrCopy(str, src.str);
	if (attr & CMNT_ATTR_SUB) {
		subKosu = src.subKosu;
		for (i = 0; i < subKosu; i++) {
			len = dWStrLength(src.sub[i]);
			if (!len)
				break;
			sub[i] = new unsigned short[len + 1];
			if (!sub[i]) {
				error = ATOKERR_NO_MEMORY;
				return 0;
			}
			dWStrCopy(sub[i], src.sub[i]);
		}
	}
	return 1;
}

/* The copy is for hinsi, or as src if it is 0. */
int CCmntData::Copy(const CCmntData &src, unsigned long hinsi)
{
	unsigned short len;
	unsigned long i;

	Init();
	size = src.size;
	id = src.id;
	attr = src.attr;
	if (attr & CMNT_ATTR_HINSI)
		hinsiNo = src.hinsiNo;
	if (attr & CMNT_ATTR_STR)
		dWStrCopy(str, src.str);
	if (attr & CMNT_ATTR_SUB) {
		subKosu = src.subKosu;
		for (i = 0; i < subKosu; i++) {
			len = dWStrLength(src.sub[i]);
			if (!len)
				break;
			sub[i] = new unsigned short[len + 1];
			if (!sub[i]) {
				error = ATOKERR_NO_MEMORY;
				return 0;
			}
			dWStrCopy(sub[i], src.sub[i]);
		}
	}
	if (hinsi)
		SetHinsiInfo(hinsi);
	return 1;
}

int CCmntData::SetCmntData(const unsigned char *src, unsigned short &pos)
{
	unsigned short high;

	if (src[0] & CMNT_SIZE_LONG) {
		high = src[1];
		size = high * 0x80 + (src[0] & 0x7F);
		pos = 2;
	} else {
		size = src[0] & 0x7F;
		pos = 1;
	}
	id = src[pos++];
	attr = src[pos++];
	if (attr & CMNT_ATTR_HINSI)
		hinsiNo = src[pos++];
	if (attr & CMNT_ATTR_STR) {
		unsigned char len = src[pos++];

		dCopyBtoWMemory(str, &src[pos], len);
		str[len / 2] = 0;
		pos += len;
	}
	if (attr & CMNT_ATTR_SUB) {
		unsigned char len;
		unsigned long i;

		subKosu = src[pos++];
		for (i = 0; i < subKosu; i++) {
			len = src[pos++];
			sub[i] = new unsigned short[len / 2 + 1];
			if (!sub[i]) {
				error = ATOKERR_NO_MEMORY;
				return 0;
			}
			dCopyBtoWMemory(sub[i], &src[pos], len);
			sub[i][len / 2] = 0;
			pos += len;
		}
	} else {
		subKosu = 0;
	}
	return 1;
}

int CCmntData::GetCmntData(unsigned char *dst, unsigned short &pos)
{
	unsigned char len;
	unsigned long i;

	if (size < CMNT_SIZE_LONG) {
		dst[0] = size;
		pos = 1;
	} else {
		dst[0] = (size & 0x7F) | CMNT_SIZE_LONG;
		dst[1] = size / 0x80;
		pos = 2;
	}
	dst[pos] = id;
	pos++;
	dst[pos] = attr;
	pos++;
	if (attr & CMNT_ATTR_HINSI) {
		dst[pos] = hinsiNo;
		pos++;
	}
	if (attr & CMNT_ATTR_STR) {
		len = dWStrLength(str) * 2;
		dst[pos] = len;
		pos++;
		dCopyWtoBMemory(&dst[pos], str, len);
		pos += len;
	}
	if (attr & CMNT_ATTR_SUB) {
		dst[pos] = subKosu;
		pos++;
		for (i = 0; i < subKosu; i++) {
			len = dWStrLength(sub[i]) * 2;
			dst[pos] = len;
			pos++;
			dCopyWtoBMemory(&dst[pos], sub[i], len);
			pos += len;
		}
	}
	return 1;
}

unsigned long CCmntData::GetCmntHinsiNo() const
{
	if (attr & CMNT_ATTR_HINSI)
		return hinsiNo;
	return 0;
}

/* Compares the kind, the part of speech and the string; hinsi: the one that other is for, if it does not say it. */
int CCmntData::IsSameCmntData(const CCmntData &other, unsigned long hinsi)
{
	unsigned char otherAttr;

	if (id != other.GetCmntID())
		return 0;
	otherAttr = other.GetCmntAttr();
	if (attr & CMNT_ATTR_HINSI) {
		if (otherAttr & CMNT_ATTR_HINSI) {
			if (hinsiNo != other.GetCmntAttrEx())
				return 0;
		} else if (hinsiNo != (unsigned char)hinsi) {
			return 0;
		}
	}
	if (attr & CMNT_ATTR_STR) {
		if (otherAttr & CMNT_ATTR_STR)
			return dWStrCompare(str, other.GetCmntStr()) == 0;
		else
			return 0;
	} else if (attr & CMNT_ATTR_STR) { /* NOTE: bug: must be otherAttr: no string passes for any string */
		return 0;
	} else {
		return 1;
	}
}

/* Adds the sub strings of src that it does not have, while there is room. */
int CCmntData::MergeCmntData(const CCmntData &src)
{
	if (src.attr & CMNT_ATTR_SUB) {
		if (attr & CMNT_ATTR_SUB) {
			int isNew;
			int len;
			unsigned long i;
			unsigned long j;

			for (i = 0; i < src.subKosu; i++) {
				isNew = 1;
				for (j = 0; j < subKosu; j++) {
					if (!dWStrCompare(sub[j], src.sub[i]))
						isNew = 0;
				}
				if (isNew && subKosu < CMNT_KOSU_MAX) {
					len = dWStrLength(src.sub[i]);
					sub[subKosu] = new unsigned short[len + 1];
					if (!sub[subKosu]) {
						error = ATOKERR_NO_MEMORY;
						return 0;
					}
					dWStrCopy(sub[subKosu], src.sub[i]);
					size += (unsigned short)len * 2 + 1;
					subKosu++;
				}
			}
		} else {
			int len;
			unsigned long i;

			subKosu = src.subKosu;
			for (i = 0; i < subKosu; i++) {
				len = dWStrLength(src.sub[i]);
				sub[i] = new unsigned short[len + 1];
				if (!sub[i]) {
					error = ATOKERR_NO_MEMORY;
					return 0;
				}
				dWStrCopy(sub[i], src.sub[i]);
				size += (unsigned short)len * 2 + 1;
			}
			attr |= CMNT_ATTR_SUB; /* NOTE: bug: size does not count the byte of subKosu */
		}
	}
	return 1;
}

/* Makes the comment one for hinsi; 0 leaves it as it is. */
int CCmntData::SetHinsiInfo(unsigned long hinsi)
{
	if (!hinsi)
		return 1;
	if (!(attr & CMNT_ATTR_HINSI)) {
		attr |= CMNT_ATTR_HINSI;
		size++;
	}
	hinsiNo = hinsi;
	return 1;
}

int CCmntData::SetCmntData(const tagCMNTPAC *pac, unsigned long hinsi)
{
	unsigned long len;
	unsigned long subLen;
	unsigned long n;
	unsigned long i;

	size = 2; /* id and attr */
	id = pac->id;
	if (pac->autoSubst)
		attr |= CMNT_ATTR_AUTO_SUBST;
	if (hinsi) {
		attr |= CMNT_ATTR_HINSI;
		hinsiNo = hinsi;
		size++;
	}
	if ((len = dWStrLength(pac->str)) != 0) {
		dWStrCopy(str, pac->str);
		attr |= CMNT_ATTR_STR;
	}
	size += (unsigned short)(len * 2 + 1); /* NOTE: bug: without a string there is no byte for its length */
	n = 0; /* redundant as written */
	for (i = 0; i < pac->subKosu; i++) {
		subLen = dWStrLength(pac->sub[i]);
		if (!subLen)
			break;
		sub[i] = new unsigned short[subLen + 1];
		if (!sub[i]) {
			error = ATOKERR_NO_MEMORY;
			return 0;
		}
		attr |= CMNT_ATTR_SUB;
		dWStrCopy(sub[i], pac->sub[i]);
		size += (unsigned short)(subLen * 2 + 1);
	}
	subKosu = pac->subKosu; /* NOTE: bug: also those from an empty one on, that sub does not have */
	if (attr & CMNT_ATTR_SUB)
		size++;
	return 1;
}

int CCmntData::GetCmntData(tagCMNTPAC *pac)
{
	unsigned long i;

	pac->id = id;
	if (attr & CMNT_ATTR_STR)
		dWStrCopy(pac->str, str); /* NOTE: bug: else pac->str keeps what it had */
	pac->autoSubst = attr & CMNT_ATTR_AUTO_SUBST;
	if (attr & CMNT_ATTR_SUB) {
		pac->subKosu = subKosu;
		for (i = 0; i < subKosu; i++)
			dWStrCopy(pac->sub[i], sub[i]);
	} else {
		pac->subKosu = 0;
	}
	return 1;
}

/* Of a comment of the user the string is compared too, of one of the system only the kind. */
int CCmntData::IsSameCmntData(const tagCMNTPAC *pac, unsigned long hinsi)
{
	if (hinsi) {
		if (!(attr & CMNT_ATTR_HINSI))
			return 0;
		if (hinsiNo != (unsigned char)hinsi)
			return 0;
	}
	if (id == CMNT_ID_USER) {
		if (id != (unsigned char)pac->id)
			return 0;
		if (dWStrCompare(str, pac->str))
			return 0;
	} else {
		if (id != (unsigned char)pac->id)
			return 0;
	}
	return 1;
}

int CCmntData::GetCmntData(tagCMNTGET *get)
{
	unsigned long i;

	get->id = id;
	if (attr & CMNT_ATTR_STR)
		dWStrCopy(get->str, str);
	else
		get->str[0] = 0;
	get->autoSubst = attr & CMNT_ATTR_AUTO_SUBST;
	get->subKosu = subKosu;
	if (attr & CMNT_ATTR_SUB) {
		for (i = 0; i < subKosu; i++)
			get->sub[i] = sub[i];
	}
	return 1;
}

CCmntInfo::CCmntInfo()
{
	size = 0;
	kosu = 0;
	data = 0;
}

CCmntInfo::~CCmntInfo()
{
	unsigned long i;

	for (i = 0; i < kosu; i++)
		delete data[i];
	delete[] data;
}

int CCmntInfo::Init()
{
	unsigned long i;

	size = 0;
	for (i = 0; i < kosu; i++)
		delete data[i];
	delete[] data;
	data = 0;
	kosu = 0;
	return 1;
}

int CCmntInfo::Copy(const CCmntInfo &src)
{
	unsigned long i;

	Init();
	size = src.GetCmntSize();
	kosu = src.GetCmntCtr();
	data = new CCmntData *[kosu];
	if (!data) {
		error = ATOKERR_NO_MEMORY;
		return 0;
	}
	for (i = 0; i < kosu; i++) {
		data[i] = new CCmntData;
		if (!data[i]) {
			error = ATOKERR_NO_MEMORY;
			return 0;
		}
		if (!data[i]->Copy(src.GetCmntData(i))) {
			error = data[i]->GetLastError();
			return 0;
		}
	}
	return 1;
}

/* The comments are for hinsi, or as in src if it is 0. */
int CCmntInfo::Copy(const CCmntInfo &src, unsigned long hinsi)
{
	unsigned long i;

	Init();
	size = src.GetCmntSize();
	kosu = src.GetCmntCtr();
	data = new CCmntData *[kosu];
	if (!data) {
		error = ATOKERR_NO_MEMORY;
		return 0;
	}
	for (i = 0; i < kosu; i++) {
		data[i] = new CCmntData;
		if (!data[i]) {
			error = ATOKERR_NO_MEMORY;
			return 0;
		}
		if (!data[i]->Copy(src.GetCmntData(i), hinsi)) {
			error = data[i]->GetLastError();
			return 0;
		}
	}
	return 1;
}

int CCmntInfo::SetCmntData(const unsigned char *src, unsigned short &pos)
{
	unsigned short high;
	unsigned short len;
	unsigned short n;
	unsigned long i;

	if (src[0] & CMNT_SIZE_LONG) {
		high = src[1];
		size = high * 0x80 + (src[0] & 0x7F);
		pos = 2;
	} else {
		size = src[0] & 0x7F;
		pos = 1;
	}
	kosu = src[pos++];
	data = new CCmntData *[kosu];
	if (!data) {
		error = ATOKERR_NO_MEMORY;
		return 0;
	}
	n = 0; /* redundant as written */
	for (i = 0; i < kosu; i++) {
		data[i] = new CCmntData;
		if (!data[i]) {
			error = ATOKERR_NO_MEMORY;
			return 0;
		}
		len = 0;
		if (!data[i]->SetCmntData(&src[pos], len))
			return 0;
		pos += len;
	}
	return 1;
}

int CCmntInfo::GetCmntData(unsigned char *dst, unsigned short &pos)
{
	unsigned short len;
	unsigned long i;

	if (size < CMNT_SIZE_LONG) {
		dst[0] = size;
		pos = 1;
	} else {
		dst[0] = (size & 0x7F) | CMNT_SIZE_LONG;
		dst[1] = size / 0x80;
		pos = 2;
	}
	dst[pos] = kosu;
	pos++;
	for (i = 0; i < kosu; i++) {
		len = 0;
		if (!data[i]->GetCmntData(&dst[pos], len))
			return 0;
		pos += len;
	}
	return 1;
}

/* Adds the comments of src that it does not have, for hinsi if it is not 0; if it has none, it copies src as it is. */
int CCmntInfo::MergeCmnt(const CCmntInfo &src, unsigned long hinsi)
{
	unsigned short srcKosu;
	CCmntData **merged;
	unsigned long i;
	int same;
	unsigned long added;
	unsigned long n;

	if (!kosu)
		return Copy(src);
	srcKosu = src.GetCmntCtr();
	if (!srcKosu)
		return 1;
	merged = new CCmntData *[kosu + srcKosu];
	if (!merged) {
		error = ATOKERR_NO_MEMORY;
		return 0;
	}
	for (i = 0; i < kosu; i++)
		merged[i] = data[i];
	added = n = 0;
	for (; n < srcKosu; n++) {
		same = 0;
		for (i = 0; i < kosu; i++) {
			if (data[i]->IsSameCmntData(src.GetCmntData(n), hinsi)) {
				size -= CMNT_LEN_SIZE(merged[i]->GetCmntSize());
				if (!data[i]->MergeCmntData(src.GetCmntData(n))) {
					delete[] merged;
					return 0;
				}
				size += CMNT_LEN_SIZE(merged[i]->GetCmntSize());
				same = 1;
				break;
			}
		}
		if (!same) {
			if (kosu + added >= MERGE_KOSU_MAX)
				continue;
			merged[kosu + added] = new CCmntData;
			if (!merged[i]) { /* i is kosu: it is the new one only the first time */
				delete[] merged;
				error = ATOKERR_NO_MEMORY;
				return 0;
			}
			if (!merged[kosu + added]->Copy(src.GetCmntData(n), hinsi)) {
				delete[] merged;
				error = merged[kosu + added]->GetLastError(); /* merged is already deleted */
				return 0;
			}
			size += CMNT_LEN_SIZE(merged[kosu + added]->GetCmntSize());
			added++;
		}
	}
	delete[] data;
	data = merged;
	kosu += added;
	return 1;
}

unsigned short CCmntInfo::GetCmntCtr(unsigned long hinsi)
{
	if (!hinsi) {
		return kosu;
	} else {
		unsigned short n;
		unsigned long i;

		n = 0;
		for (i = 0; i < kosu; i++) {
			if (data[i]->GetCmntHinsiNo() == hinsi && data[i]->GetCmntID() == CMNT_ID_USER)
				n++;
		}
		return n;
	}
}

unsigned short CCmntInfo::GetCmntHinsiIndex(unsigned long hinsi, unsigned short no)
{
	unsigned short n;
	unsigned long i;

	n = 0;
	for (i = 0; i < kosu; i++) {
		if (data[i]->GetCmntHinsiNo() == hinsi) {
			if (n == no)
				return i;
			n++;
		}
	}
	return CMNT_INDEX_NONE;
}

/* Returns the size in the word, with the bytes that say it; 0 without comments. */
unsigned short CCmntInfo::GetSize()
{
	unsigned short n;

	n = 0;
	if (size)
		n += size >= CMNT_SIZE_LONG ? size + 2 : size + 1;
	return n;
}

/* Adds a comment; returns 0 if there are already CMNT_KOSU_MAX for hinsi. */
int CCmntInfo::SetCmntInfo(const tagCMNTPAC *pac, unsigned long hinsi)
{
	CCmntData **newData;
	unsigned long i;

	if (GetCmntCtr(hinsi) == CMNT_KOSU_MAX) {
		error = ATOKERR_CMNT_FULL;
		return 0;
	}
	newData = new CCmntData *[kosu + 1];
	if (!newData) {
		error = ATOKERR_NO_MEMORY;
		return 0;
	}
	for (i = 0; i < kosu; i++)
		newData[i] = data[i];
	delete[] data;
	data = newData;
	data[kosu] = new CCmntData;
	if (!data[kosu]) {
		error = ATOKERR_NO_MEMORY;
		return 0;
	}
	if (!data[kosu]->SetCmntData(pac, hinsi))
		return 0;
	if (!kosu)
		size = 1; /* the byte of kosu */
	size += CMNT_LEN_SIZE(data[kosu]->GetCmntSize());
	kosu++;
	return 1;
}

/* Adds the sub strings to the same comment; without one it does nothing. */
int CCmntInfo::MergeCmntInfo(const tagCMNTPAC *pac, unsigned long hinsi)
{
	CCmntData cmnt;
	unsigned long i;

	if (!cmnt.SetCmntData(pac, hinsi))
		return 0;
	for (i = 0; i < kosu; i++) {
		if (data[i]->IsSameCmntData(cmnt, 0)) {
			size -= CMNT_LEN_SIZE(data[i]->GetCmntSize());
			if (!data[i]->MergeCmntData(cmnt))
				return 0;
			size += CMNT_LEN_SIZE(data[i]->GetCmntSize());
			break;
		}
	}
	return 1;
}

int CCmntInfo::DeleteCmntInfo(const tagCMNTPAC *pac, unsigned long hinsi)
{
	unsigned long i;

	for (i = 0; i < kosu; i++) {
		if (data[i]->IsSameCmntData(pac, hinsi)) {
			size -= CMNT_LEN_SIZE(data[i]->GetCmntSize());
			delete data[i];
			for (; i + 1 < kosu; i++) {
				data[i] = data[i + 1];
				data[i + 1] = 0;
			}
			kosu--;
			return 1;
		}
	}
	error = ATOKERR_WORD_NOT_FOUND;
	return 0;
}

int CCmntInfo::GetCmntInfo(tagCMNTPAC *pac, unsigned long hinsi, unsigned short &pos, int *end)
{
	unsigned short index;
	unsigned long i;

	if (hinsi) {
		for (;;) {
			index = GetCmntHinsiIndex(hinsi, pos);
			if (index == CMNT_INDEX_NONE) {
				*end = 1;
				break;
			} else if (data[index]->GetCmntID() != CMNT_ID_USER) {
				pos++;
			} else {
				data[index]->GetCmntData(pac);
				pos++;
				*end = 0;
				break;
			}
		}
	} else {
		for (i = 0;; i++) {
			if (pos + i >= kosu) {
				*end = 1;
				break;
			} else {
				if (data[pos + i]->GetCmntID() != CMNT_ID_USER)
					continue;
				data[pos + i]->GetCmntData(pac);
				*end = 0;
				pos += (unsigned short)(i + 1);
				break;
			}
		}
	}
	return 1;
}

int CCmntInfo::IsSameCmntExist(const tagCMNTPAC *pac, unsigned long hinsi)
{
	unsigned long i;

	for (i = 0; i < kosu; i++) {
		if (data[i]->IsSameCmntData(pac, hinsi))
			return 1;
	}
	return 0;
}

/* Whether the user has a comment for hinsi. */
int CCmntInfo::IsCmntDataExist(unsigned long hinsi)
{
	unsigned long i;

	for (i = 0; i < kosu; i++) {
		if (data[i]->GetCmntHinsiNo() == hinsi && data[i]->GetCmntID() == CMNT_ID_USER)
			return 1;
	}
	return 0;
}

void CCmntInfo::CheckAndDeleteCmntInfo(unsigned long hinsi)
{
	unsigned long j;
	unsigned long i;

	i = 0;
	while (i < kosu) {
		if (!(data[i]->GetCmntAttr() & CMNT_ATTR_HINSI))
			break;
		if (data[i]->GetCmntAttrEx() != hinsi) {
			size -= data[i]->GetCmntSize(); /* NOTE: bug: without CMNT_LEN_SIZE() */
			delete data[i];
			data[i] = 0;
			for (j = i; j + 1 < kosu; j++)
				data[j] = data[j + 1];
			kosu--;
		} else {
			i++;
		}
	}
}

int CCmntInfo::GetCmntInfo(tagCMNTGET *get, unsigned long hinsi, unsigned short &pos, int *found)
{
	unsigned short index;
	unsigned long i;

	if (hinsi) {
		for (;;) {
			index = GetCmntHinsiIndex(hinsi, pos);
			if (index == CMNT_INDEX_NONE) {
				*found = 0;
				break;
			} else if (data[index]->GetCmntID() != CMNT_ID_USER) {
				pos++;
			} else {
				if (!data[index]->GetCmntData(get))
					return 0;
				pos++;
				*found = 1;
				break;
			}
		}
	} else {
		for (i = 0;; i++) {
			if (pos + i >= kosu) {
				*found = 0;
				break;
			} else {
				if (!data[pos + i]->GetCmntData(get))
					return 0;
				pos += (unsigned short)(i + 1);
				*found = 1;
				break;
			}
		}
	}
	return 1;
}
