/*
 * The words that are learnt only for the session. A new word goes at the end of the ring of the records and, in the
 * index, before the others with its reading; without room the oldest records go away. A word is changed by deleting it
 * and adding it again. All this comes in two kinds: in the memory of the process, or in one that the processes share.
 */

#include "constatok.h"
#include "constdic.h"
#include "tmpauto.h"
#include "dichinsi.h"
#include "convertasciistrtoucs2zen.h"
#include "kgrinf.h"
#include "system.h"
#include "tango.h"

/* The bytes of the parts of speech that a record keeps, from HINSI_ANL_MASK on; a relation (kakari) has as many. */
#define TMPREC_HINSI_NUM HINSI_ANL_MASK_SIZE
/* The bit of the first of them in the first byte of the packed form; the others have the lower ones. */
#define TMPREC_HINSI_FIRST 0x20

CTmpAutoData::CTmpAutoData()
{
	data = 0;
	top = bottom = 0;
}

CTmpAutoData::~CTmpAutoData()
{
	if (data)
		delete[] data;
}

unsigned short CTmpAutoData::PackHinsi(unsigned char *dst, const unsigned char *hinsi)
{
	unsigned char flags;
	unsigned char *p = dst;
	unsigned char buf[TMPREC_HINSI_NUM];
	unsigned short n, i;
	unsigned char bit;

	n = 0;
	flags = 0;
	for (i = 0, bit = TMPREC_HINSI_FIRST; i < TMPREC_HINSI_NUM; i++, bit >>= 1) {
		if (hinsi[i + HINSI_ANL_MASK]) {
			flags |= bit;
			buf[n++] = hinsi[i + HINSI_ANL_MASK];
		}
	}
	*p++ = flags;
	for (i = 0; i < n; i++)
		*p++ = buf[i];
	*p = hinsi[TMPREC_HINSI_AUTO];
	return n + 2;
}

unsigned short CTmpAutoData::PackHinsi(unsigned char *dst, const unsigned char *hinsi, int kugiri)
{
	unsigned char flags;
	unsigned char *p = dst;
	unsigned char buf[TMPREC_HINSI_NUM];
	unsigned short n, i;
	unsigned char bit;

	n = 0;
	flags = 0;
	for (i = 0, bit = TMPREC_HINSI_FIRST; i < TMPREC_HINSI_NUM; i++, bit >>= 1) {
		if (hinsi[i + HINSI_ANL_MASK]) {
			flags |= bit;
			buf[n++] = hinsi[i + HINSI_ANL_MASK];
		}
	}
	if (kugiri)
		flags |= TMPREC_HINSI_KUGIRI;
	*p++ = flags;
	for (i = 0; i < n; i++)
		*p++ = buf[i];
	*p = hinsi[TMPREC_HINSI_AUTO];
	return n + 2;
}

/* `hinsi`: from HINSI_ANL_MASK on, not the whole form. */
unsigned short CTmpAutoData::PackKgrHinsi(unsigned char *dst, const unsigned char *hinsi)
{
	unsigned char flags;
	unsigned char *p = dst;
	unsigned char buf[TMPREC_HINSI_NUM];
	unsigned short n, i;
	unsigned char bit;

	n = 0;
	flags = 0;
	for (i = 0, bit = TMPREC_HINSI_FIRST; i < TMPREC_HINSI_NUM; i++, bit >>= 1) {
		if (hinsi[i]) {
			flags |= bit;
			buf[n++] = hinsi[i];
		}
	}
	*p++ = flags;
	for (i = 0; i < n; i++)
		*p++ = buf[i];
	return n + 1;
}

unsigned short CTmpAutoData::UnpackHinsi(unsigned char *hinsi, const unsigned char *src)
{
	unsigned char flags;
	const unsigned char *p = src;
	unsigned short i;
	unsigned char bit;

	dZeroMemory(hinsi, HINSI_ANL_SIZE);
	flags = *p++;
	for (i = 0, bit = TMPREC_HINSI_FIRST; i < TMPREC_HINSI_NUM; i++, bit >>= 1) {
		if (flags & bit)
			hinsi[i + HINSI_ANL_MASK] = *p++;
		else
			hinsi[i + HINSI_ANL_MASK] = 0; /* redundant as written */
	}
	hinsi[TMPREC_HINSI_AUTO] = *p;
	return HINSI_ANL_SIZE;
}

/* kugiri: set to 1 if a division follows, else left as it is. */
unsigned short CTmpAutoData::UnpackHinsi(unsigned char *hinsi, const unsigned char *src, int &kugiri)
{
	unsigned char flags;
	const unsigned char *p = src;
	unsigned short i;
	unsigned char bit;

	dZeroMemory(hinsi, HINSI_ANL_SIZE);
	flags = *p++;
	if (flags & TMPREC_HINSI_KUGIRI)
		kugiri = 1;
	for (i = 0, bit = TMPREC_HINSI_FIRST; i < TMPREC_HINSI_NUM; i++, bit >>= 1) {
		if (flags & bit)
			hinsi[i + HINSI_ANL_MASK] = *p++;
		else
			hinsi[i + HINSI_ANL_MASK] = 0; /* redundant as written */
	}
	hinsi[TMPREC_HINSI_AUTO] = *p;
	return HINSI_ANL_SIZE;
}

unsigned short CTmpAutoData::UnpackKgrHinsi(unsigned char *hinsi, const unsigned char *src)
{
	unsigned char flags;
	const unsigned char *p = src;
	unsigned short i;
	unsigned char bit;

	flags = *p++;
	for (i = 0, bit = TMPREC_HINSI_FIRST; i < TMPREC_HINSI_NUM; i++, bit >>= 1) {
		if (flags & bit)
			hinsi[i] = *p++;
		else
			hinsi[i] = 0;
	}
	return TMPREC_HINSI_NUM;
}

unsigned short CTmpAutoData::Create(unsigned char *record, const tagDICGET *get, const tagKGRINF *kugiri)
{
	unsigned short pos;
	unsigned long time;
	unsigned short yomiLen, hyokiSize, hinsiSize, size;

	pos = 0;
	pos++;
	yomiLen = dStrLength(get->yomi);
	record[pos++] = yomiLen;
	dCopyMemory(record + pos, get->yomi, yomiLen);
	pos += yomiLen;
	hyokiSize = dWStrLength(get->hyoki) * 2;
	record[pos++] = hyokiSize;
	dCopyMemory(record + pos, get->hyoki, hyokiSize);
	pos += hyokiSize;
	time = get->timeInfo;
	record[pos++] = time >> 24;
	record[pos++] = time >> 16;
	record[pos++] = time >> 8;
	record[pos++] = time;
	hinsiSize = PackHinsi(record + pos, get->kakari, kugiri != 0);
	pos += hinsiSize;
	if (kugiri) {
		unsigned short kugiriSize;

		kugiriSize = SetKugiriInfo(record + pos, kugiri);
		pos += kugiriSize;
	}
	/* Even, to leave bit 0 for TMPREC_DELETED. */
	size = (pos + 1) & TMPREC_SIZE_MASK;
	record[0] = size;
	return size;
}

unsigned short CTmpAutoData::SetKugiriInfo(unsigned char *dst, const tagKGRINF *kugiri)
{
	unsigned short pos, n;

	pos = 0;
	dst[pos++] = kugiri->kugiriPos;
	dst[pos++] = kugiri->yomiLen1;
	dCopyMemory(dst + pos, kugiri->yomi1, kugiri->yomiLen1);
	pos += kugiri->yomiLen1;
	dst[pos++] = kugiri->hyokiLen1;
	n = PackKgrHinsi(dst + pos, kugiri->hinsi1 + HINSI_ANL_MASK);
	pos += n;
	dst[pos++] = kugiri->yomiLen2;
	dCopyMemory(dst + pos, kugiri->yomi2, kugiri->yomiLen2);
	pos += kugiri->yomiLen2;
	dst[pos++] = kugiri->hyokiLen2;
	n = PackKgrHinsi(dst + pos, kugiri->hinsi2 + HINSI_ANL_MASK);
	pos += n;
	return pos;
}

unsigned short CTmpAutoData::SetRecord(unsigned short size, unsigned char *record)
{
	unsigned short no;

	no = bottom;
	dCopyMemory(data + no, record, size);
	bottom += size;
	return no;
}

/* Returns 0 if there is no record at this place. Only the first and the last one give their room back at once. */
int CTmpAutoData::Kill(unsigned short no)
{
	unsigned short size;

	size = data[no] & TMPREC_SIZE_MASK;
	if (top <= bottom) {
		if (no < top || bottom <= no)
			return 0;
	} else {
		if (bottom <= no && no < top)
			return 0;
	}
	if (size == 0)
		return 0;
	data[no] |= TMPREC_DELETED;
	if (no + size == bottom) {
		bottom -= size;
	} else if (no == top) {
		top += size;
		if (top >= TMPAUTO_DATA_SIZE)
			top = 0;
	}
	return 1;
}

/* `no`: the place that the record had. */
int CTmpAutoData::KillOldest(unsigned short &no)
{
	no = top;
	return Kill(top);
}

int CTmpAutoData::CheckRest(unsigned short size)
{
	unsigned short end;

	if (bottom >= TMPAUTO_DATA_SIZE) {
		if (top == 0)
			return 0;
		else
			bottom = 0;
	}
	/* The oldest records may be deleted already. */
	while (bottom != top && (data[top] & TMPREC_DELETED)) {
		unsigned char len;

		len = data[top] & TMPREC_SIZE_MASK;
		top += len;
		if (top >= TMPAUTO_DATA_SIZE)
			top = 0;
	}
	/* If top and bottom are equal the ring is empty, never full. */
	end = bottom + size;
	if (top <= bottom) {
		if (end < TMPAUTO_DATA_SIZE) {
			return 1;
		} else {
			/* The rest up to the end of the memory becomes a deleted record. */
			data[bottom] = (unsigned char)(TMPAUTO_DATA_SIZE - bottom) | TMPREC_DELETED;
			if (top == 0) {
				bottom = TMPAUTO_DATA_SIZE;
				return 0;
			} else {
				bottom = 0;
				end = size;
			}
		}
	}
	if (bottom < top && end < top) /* bottom < top: redundant as written */
		return 1;
	return 0;
}

/* Compares the reading with the one of a record: TMPCMP_EQUAL, TMPCMP_LESS or TMPCMP_GREATER. */
int CTmpAutoData::CompareYomi(unsigned char *yomi, unsigned short no)
{
	unsigned char *a = yomi;
	unsigned char *b = &data[no + 2];
	unsigned char len = data[no + 1] & TMPREC_YOMI_MASK;
	unsigned char i;

	for (i = 0; i < len; i++, a++, b++) {
		if (*a < *b)
			return TMPCMP_LESS;
		else if (*a > *b)
			return TMPCMP_GREATER;
	}
	if (*a == 0)
		return TMPCMP_EQUAL;
	return TMPCMP_GREATER;
}

/* Returns TMPCMP_PART if the record has a longer reading that starts with this one, TMPCMP_NOT_FOUND if they differ. */
int CTmpAutoData::CompareYomi2(unsigned char *yomi, unsigned short no)
{
	unsigned char *a = yomi;
	unsigned char *b = &data[no + 2];
	unsigned char len = data[no + 1] & TMPREC_YOMI_MASK;
	unsigned char i;

	for (i = 0; i < len; i++, a++, b++) {
		if (*a != *b)
			break;
	}
	if (*a == 0) {
		if (i < len)
			return TMPCMP_PART;
		else
			return TMPCMP_EQUAL;
	} else {
		return TMPCMP_NOT_FOUND;
	}
}

int CTmpAutoData::GetYomi(unsigned short no, unsigned char *yomi)
{
	unsigned short len;

	len = data[no + 1] & TMPREC_YOMI_MASK;
	dCopyMemory(yomi, &data[no + 2], len);
	yomi[len] = 0;
	return 1;
}

int CTmpAutoData::GetHyoki(unsigned short no, unsigned short *hyoki)
{
	unsigned short pos, size;

	pos = no;
	pos++;
	pos += (data[pos] & TMPREC_YOMI_MASK) + 1;
	size = data[pos];
	dCopyMemory(hyoki, &data[pos + 1], size);
	hyoki[size / 2] = 0;
	return 1;
}

int CTmpAutoData::GetHyokiLen(unsigned short no, unsigned short &len)
{
	unsigned short pos;

	pos = no;
	pos++;
	pos += (data[pos] & TMPREC_YOMI_MASK) + 1;
	len = data[pos] / 2;
	return 1;
}

int CTmpAutoData::GetTimeInfo(unsigned short no, unsigned long &time)
{
	unsigned short pos, i;

	pos = no;
	pos++;
	pos += (data[pos] & TMPREC_YOMI_MASK) + 1;
	pos += data[pos] + 1;
	time = 0;
	for (i = 0; i < TMPREC_TIME_SIZE; i++)
		time = (time << 8) + data[pos++];
	return 1;
}

/* kugiri: may be 0; it is filled only if the word has a division. */
int CTmpAutoData::GetHinsi(unsigned short no, unsigned char *hinsi, tagKGRINF *kugiri)
{
	unsigned short pos;
	int divided;

	pos = no;
	pos += (data[no + 1] & TMPREC_YOMI_MASK) + 2;
	pos += data[pos] + 1;
	pos += TMPREC_TIME_SIZE;
	divided = 0;
	UnpackHinsi(hinsi, data + pos, divided);
	if (divided && kugiri) {
		unsigned char packed[HINSI_ANL_SIZE];

		pos = PackHinsi(packed, hinsi) + pos;
		GetKugiriInfo(data + pos, kugiri);
	}
	return 1;
}

void CTmpAutoData::GetKugiriInfo(unsigned char *src, tagKGRINF *kugiri)
{
	unsigned short pos;

	pos = 0;
	kugiri->kugiriPos = src[pos++];
	kugiri->yomiLen1 = src[pos++];
	dCopyMemory(kugiri->yomi1, src + pos, kugiri->yomiLen1);
	kugiri->yomi1[kugiri->yomiLen1] = 0;
	pos += kugiri->yomiLen1;
	kugiri->hyokiLen1 = src[pos++];
	UnpackKgrHinsi(kugiri->hinsi1 + HINSI_ANL_MASK, src + pos);
	pos = GetPackedHinsiLen(src + pos) + pos;
	kugiri->yomiLen2 = src[pos++];
	dCopyMemory(kugiri->yomi2, src + pos, kugiri->yomiLen2);
	kugiri->yomi2[kugiri->yomiLen2] = 0;
	pos += kugiri->yomiLen2;
	kugiri->hyokiLen2 = src[pos++];
	UnpackKgrHinsi(kugiri->hinsi2 + HINSI_ANL_MASK, src + pos);
}

/* Returns the size of what PackKgrHinsi() has written. */
unsigned short CTmpAutoData::GetPackedHinsiLen(unsigned char *src)
{
	unsigned short n, flags, i, bit;

	n = 0;
	flags = *src++;
	for (i = 0, bit = TMPREC_HINSI_FIRST; i < TMPREC_HINSI_NUM; i++, bit >>= 1) {
		if (flags & bit)
			n++;
	}
	return n + 1;
}

int CTmpAutoData::IsKakari(unsigned short no)
{
	unsigned short pos;

	pos = no;
	pos++;
	return data[pos] / TMPREC_KAKARI;
}

/* Copies the TMPREC_HINSI_NUM bytes of the parts of speech from HINSI_ANL_MASK on. */
int CTmpAutoData::GetKakari(unsigned short no, unsigned char *kakari)
{
	unsigned char hinsi[HINSI_ANL_SIZE];

	if (!GetHinsi(no, hinsi, 0))
		return 0;
	/* NOTE: bug: DicGet() takes the first byte for HINPOS_DIC_DOSHI, here it is HINPOS_KOYU. */
	dCopyMemory(kakari, hinsi + HINSI_ANL_MASK, TMPREC_HINSI_NUM);
	return 1;
}

/* Whether the relation is the one of this word. */
int CTmpAutoData::IsKakariTgt(unsigned short no, unsigned char *kakari)
{
	unsigned char hinsi[HINSI_ANL_SIZE];

	if (!GetHinsi(no, hinsi, 0))
		return 0;
	/* NOTE: bug: GKakariMain() gives HINPOS_DIC_DOSHI in the first byte: a proper noun is not recognized. */
	if (hinsi[HINANL_POS_KOYU] == kakari[0] && hinsi[HINANL_POS_MEISHI] == kakari[1]
	    && hinsi[HINANL_POS_FUKUSHI] == kakari[2] && hinsi[HINANL_POS_DOSHI] == kakari[3]
	    && hinsi[HINANL_POS_GODAN] == kakari[4] && hinsi[HINANL_POS_GODAN + 1] == kakari[5])
		return 1;
	else
		return 0;
}

void CTmpAutoData::SetKakari(unsigned short no, int on)
{
	unsigned short pos;

	pos = no;
	pos++;
	if (on)
		data[pos] |= TMPREC_KAKARI;
	else
		data[pos] &= TMPREC_YOMI_MASK;
}

/* From here on the same as above, with top and bottom in info. */
CTmpAutoDataShared::CTmpAutoDataShared()
{
	info = 0;
	Recovery(); /* redundant as written */
}

CTmpAutoDataShared::~CTmpAutoDataShared()
{
	/* The memory is not of this object. */
	data = 0;
}

/* CTmpAutoIndex::Recovery() does not come here but to the one of CTmpAutoData, which is not virtual. */
void CTmpAutoDataShared::Recovery()
{
	if (info)
		info->bottom = info->top = 0;
}

unsigned short CTmpAutoDataShared::SetRecord(unsigned short size, unsigned char *record)
{
	unsigned short no;

	no = info->bottom;
	dCopyMemory(data + no, record, size);
	info->bottom += size;
	return no;
}

int CTmpAutoDataShared::Kill(unsigned short no)
{
	unsigned short size;

	size = data[no] & TMPREC_SIZE_MASK;
	if (info->top <= info->bottom) {
		if (no < info->top || info->bottom <= no)
			return 0;
	} else {
		if (info->bottom <= no && no < info->top)
			return 0;
	}
	if (size == 0)
		return 0;
	data[no] |= TMPREC_DELETED;
	if (no + size == info->bottom) {
		info->bottom -= size;
	} else if (no == info->top) {
		info->top += size;
		if (info->top >= TMPAUTO_DATA_SIZE)
			info->top = 0;
	}
	return 1;
}

int CTmpAutoDataShared::KillOldest(unsigned short &no)
{
	no = info->top;
	return Kill(info->top);
}

int CTmpAutoDataShared::CheckRest(unsigned short size)
{
	unsigned short end;

	if (info->bottom >= TMPAUTO_DATA_SIZE) {
		if (info->top == 0)
			return 0;
		else
			info->bottom = 0;
	}
	/* The oldest records may be deleted already. */
	while (info->bottom != info->top && (data[info->top] & TMPREC_DELETED)) {
		unsigned char len;

		len = data[info->top] & TMPREC_SIZE_MASK;
		info->top += len;
		if (info->top >= TMPAUTO_DATA_SIZE)
			info->top = 0;
	}
	end = info->bottom + size;
	if (info->top <= info->bottom) {
		if (end < TMPAUTO_DATA_SIZE) {
			return 1;
		} else {
			/* The rest up to the end of the memory becomes a deleted record. */
			data[info->bottom] = (unsigned char)(TMPAUTO_DATA_SIZE - info->bottom) | TMPREC_DELETED;
			if (info->top == 0) {
				info->bottom = TMPAUTO_DATA_SIZE;
				return 0;
			} else {
				info->bottom = 0;
				end = size;
			}
		}
	}
	if (info->bottom < info->top && end < info->top) /* bottom < top: redundant as written */
		return 1;
	return 0;
}

CTmpAutoIndex::~CTmpAutoIndex()
{
	if (index)
		delete[] index;
	if (marks)
		delete[] marks;
	if (data)
		delete data;
}

int CTmpAutoIndex::Init(unsigned long no, const unsigned char *name)
{
	if (data)
		delete data;
	data = new CTmpAutoData;
	if (!data) {
		error = ATOKERR_NO_MEMORY;
		return 0;
	}
	if (!data->Init())
		return 0;
	if (index)
		delete[] index;
	index = new unsigned short[TMPAUTO_WORD_MAX];
	if (!index) {
		delete data;
		data = 0;
		error = ATOKERR_NO_MEMORY;
		return 0;
	}
	if (marks)
		delete[] marks;
	marks = new unsigned short[TMPAUTO_MARK_MAX];
	if (!marks) {
		delete data;
		data = 0;
		delete[] index;
		index = 0;
		error = ATOKERR_NO_MEMORY;
		return 0;
	}
	num = 0;
	return 1;
}

int CTmpAutoIndex::DisableSharedMemory()
{
	return 1;
}

int CTmpAutoIndex::GetHinsiSum(tagDICGET *get)
{
	unsigned short i;
	int result; /* redundant as written */
	unsigned char *yomi;
	unsigned char *sum;
	unsigned char hinsi[HINSI_ANL_SIZE];
	unsigned short j;

	yomi = get->yomi;
	sum = get->hinsi;
	get->found = 0;
	if (SearchYomiTop(yomi, i) == TMPCMP_EQUAL) {
		get->tangokan = GetTangokan(i);
		dZeroMemory(sum, HINSI_ANL_SIZE);
		while (i < num && (result = CompareYomi2(yomi, i)) == TMPCMP_EQUAL) {
			GetHinsi(i, hinsi, 0);
			for (j = HINSI_ANL_MASK; j < HINSI_ANL_SIZE; j++)
				sum[j] |= hinsi[j];
			i++;
		}
		get->found = 1;
		return 1;
	} else {
		if (i < num && CompareYomi2(yomi, i) == TMPCMP_PART)
			get->found = 2; /* only longer readings */
		return 1;
	}
}

/* The first word with the reading and one of the parts of speech of get->kakari. */
int CTmpAutoIndex::GetTangoFirst(tagDICGET *get)
{
	unsigned short i;
	unsigned char *yomi;
	int result;

	yomi = get->yomi;
	result = 0;
	get->found = 0;
	if (SearchYomiTop(yomi, i) == TMPCMP_EQUAL) {
		while (i < num && CompareYomi(yomi, i) == TMPCMP_EQUAL) {
			result = GetTango(i, get);
			if (result) {
				current = i;
				break;
			}
			i++;
		}
	}
	found = result;
	return result;
}

int CTmpAutoIndex::GetTangoNext(tagDICGET *get)
{
	unsigned short i;
	int result;
	unsigned char *yomi;

	result = 0;
	yomi = get->yomi;
	get->found = 0;
	i = current + 1;
	if (i < num && found) {
		while (i < num && CompareYomi(yomi, i) == TMPCMP_EQUAL) {
			result = GetTango(i, get);
			if (result) {
				current = i;
				break;
			}
			i++;
		}
	}
	found = result;
	return result;
}

/* Returns 0 if the word has none of the parts of speech of get->kakari. */
int CTmpAutoIndex::GetTango(unsigned short i, tagDICGET *get)
{
	unsigned char hinsi[HINSI_ANL_SIZE];
	unsigned short len;

	GetHinsi(i, hinsi, 0);
	if ((get->kakari[HINANL_POS_KOYU] & hinsi[HINANL_POS_KOYU])
	    || (get->kakari[HINANL_POS_MEISHI] & hinsi[HINANL_POS_MEISHI])
	    || (get->kakari[HINANL_POS_FUKUSHI] & hinsi[HINANL_POS_FUKUSHI])
	    || (get->kakari[HINANL_POS_DOSHI] & hinsi[HINANL_POS_DOSHI])) {
		dCopyMemory(get->hinsi, hinsi, HINSI_ANL_SIZE);
		GetHyoki(i, get->hyoki);
		GetHyokiLen(i, len);
		get->hyokiLen = len;
		GetTimeInfo(i, get->timeInfo);
		get->okuri = hinsi[4]; /* always 0: a record does not keep this byte */
		get->okuri |= TMPGET_AUTO;
		return 1;
	} else {
		return 0;
	}
}

/* The word with the reading, the written form and all the parts of speech of get->kakari; always returns 1. */
int CTmpAutoIndex::GetTangoByHyokiNo(tagDICGET *get, tagKGRINF *kugiri)
{
	unsigned short i, len;
	unsigned short hyoki[TMPREC_HYOKI_SIZE];
	unsigned char hinsi[HINSI_ANL_SIZE];
	unsigned char *yomi;
	unsigned char *target;
	int result;

	yomi = get->yomi;
	target = get->kakari;
	result = 0;
	get->found = 0;
	if (SearchYomiTop(yomi, i) == TMPCMP_EQUAL) {
		while (i < num && CompareYomi(yomi, i) == TMPCMP_EQUAL) {
			GetHyoki(i, hyoki);
			GetHyokiLen(i, len);
			hyoki[len] = 0; /* redundant as written */
			GetHinsi(i, hinsi, kugiri); /* NOTE: bug: kugiri may be that of another word */
			if (dWStrCompare(hyoki, get->hyoki) == 0
			    && (target[HINANL_POS_KOYU] & hinsi[HINANL_POS_KOYU]) == target[HINANL_POS_KOYU]
			    && (target[HINANL_POS_MEISHI] & hinsi[HINANL_POS_MEISHI]) == target[HINANL_POS_MEISHI]
			    && (target[HINANL_POS_FUKUSHI] & hinsi[HINANL_POS_FUKUSHI]) == target[HINANL_POS_FUKUSHI]
			    && (target[HINANL_POS_DOSHI] & hinsi[HINANL_POS_DOSHI]) == target[HINANL_POS_DOSHI]) {
				result = 1;
				break;
			}
			i++;
		}
	}
	if (result)
		dCopyMemory(target, hinsi, HINSI_ANL_SIZE);
	else
		target[4] = get->okuri;
	dCopyMemory(get->hinsi, target, HINSI_ANL_SIZE);
	return 1;
}

int CTmpAutoIndex::SearchYomiTop(unsigned char *yomi, unsigned short &i)
{
	short low, high, mid;
	int result;
	int found;

	result = TMPCMP_LESS;
	found = 0;
	mid = 0;
	low = 0;
	high = num - 1;
	while (low <= high) {
		mid = (low + high) / 2;
		result = data->CompareYomi(yomi, Index2RecordNo(mid));
		if (result == TMPCMP_EQUAL) {
			found = 1;
			high = mid - 1;
		} else if (result == TMPCMP_LESS) {
			high = mid - 1;
		} else if (result == TMPCMP_GREATER) { /* redundant as written */
			low = mid + 1;
		}
	}
	if (result == TMPCMP_GREATER)
		i = low;
	else
		i = mid;
	return !found ? TMPCMP_NOT_FOUND : TMPCMP_EQUAL;
}

int CTmpAutoIndex::SearchYomiBotom(unsigned char *yomi, unsigned short &i)
{
	short low, high, mid;
	int result;
	int found;

	result = TMPCMP_LESS;
	found = 0;
	mid = 0;
	low = 0;
	high = num - 1;
	while (low <= high) {
		mid = (low + high) / 2;
		result = data->CompareYomi(yomi, Index2RecordNo(mid));
		if (result == TMPCMP_EQUAL) {
			found = 1;
			low = mid + 1;
		} else if (result == TMPCMP_LESS) {
			high = mid - 1;
		} else if (result == TMPCMP_GREATER) { /* redundant as written */
			low = mid + 1;
		}
	}
	if (result == TMPCMP_LESS)
		i = high;
	else
		i = mid;
	return !found ? TMPCMP_NOT_FOUND : TMPCMP_EQUAL;
}

/* Returns 0 only if the reading or the written form is not good, not if there was no room. */
int CTmpAutoIndex::LrnTangoAuto(const tagDICGET *get, const tagKGRINF *kugiri)
{
	unsigned short i;
	int found;
	unsigned long err;

	if (!CheckKey(get->yomi, err))
		return 0;
	if (!CheckWord(get->hyoki, err))
		return 0;
	found = SearchYomiTop(get->yomi, i);
	Modify(get, kugiri, i, found);
	return 1;
}

/* The short stem is read from the first word of the reading, so only that one gets it. */
int CTmpAutoIndex::LrnTangokan(const tagDICGET *get)
{
	unsigned short i;
	int found;

	found = SearchYomiTop(get->yomi, i);
	if (found == TMPCMP_EQUAL)
		SetTangokan(i, get->tangokan);
	return 1;
}

/* Finds the item of a record in the index, from the last one of its reading: the oldest are there. */
int CTmpAutoIndex::SearchRecord(unsigned short no, unsigned short &i)
{
	unsigned char yomi[TMPREC_YOMI_SIZE];
	unsigned short n;
	int result;

	result = TMPCMP_NOT_FOUND;
	data->GetYomi(no, yomi);
	if (SearchYomiBotom(yomi, n) == TMPCMP_EQUAL) {
		while (1) {
			if (Index2RecordNo(n) == no) {
				i = n;
				result = TMPCMP_EQUAL;
				break;
			}
			if (n == 0)
				break;
			n--;
			if (CompareYomi(yomi, n) != TMPCMP_EQUAL)
				break;
		}
	}
	return result;
}

/* Adds a word at the place `i` of the index; `found` is not used. */
int CTmpAutoIndex::Modify(const tagDICGET *get, const tagKGRINF *kugiri, unsigned short i, int found)
{
	unsigned char record[TMPREC_SIZE_MAX];
	unsigned short n, size, no;

	InitMark();
	size = data->Create(record, get, kugiri);
	/* The oldest words go away until there is room. */
	while (!data->CheckRest(size)) {
		if (data->KillOldest(no) && SearchRecord(no, n) == TMPCMP_EQUAL)
			Mark(n);
		else
			return 0;
	}
	n = i;
	n = ReflectMark(n);
	no = data->SetRecord(size, record);
	index[n] = no;
	return 1;
}

int CTmpAutoIndex::DeleteTango(const tagTANGO *tango)
{
	unsigned char anl[HINSI_ANL_SIZE];

	if (tango->hinsi != TANGO_HINSI_ALL) {
		CDicHinsi hinsi;

		hinsi.SetHinsiNo((unsigned short)tango->hinsi);
		hinsi.GetHinsiAnl(anl, 0);
	} else {
		unsigned short i;

		for (i = 0; i < HINSI_ANL_SIZE; i++)
			anl[i] = TMPREC_HINSI_ANY;
	}
	return DeleteWordCore(tango->yomi, tango->hyoki, anl);
}

int CTmpAutoIndex::DeleteWordCore(unsigned char *yomi, unsigned short *hyoki, unsigned char *hinsi)
{
	int deleted;
	unsigned short i, len;
	unsigned short wordHyoki[TMPREC_HYOKI_SIZE];
	unsigned char wordHinsi[HINSI_ANL_SIZE];
	unsigned short no;
	unsigned long tangokan;

	deleted = 0;
	InitMark();
	if (SearchYomiTop(yomi, i) == TMPCMP_EQUAL) {
		tangokan = GetTangokan(i);
		while (i < num && CompareYomi(yomi, i) == TMPCMP_EQUAL) {
			/* All the words get it, because the first one may go away. */
			SetTangokan(i, tangokan);
			GetHyoki(i, wordHyoki);
			GetHyokiLen(i, len);
			wordHyoki[len] = 0; /* redundant as written */
			if (dWStrCompare(wordHyoki, hyoki) == 0) {
				GetHinsi(i, wordHinsi, 0);
				if ((hinsi[HINANL_POS_KOYU] & wordHinsi[HINANL_POS_KOYU])
				    || (hinsi[HINANL_POS_MEISHI] & wordHinsi[HINANL_POS_MEISHI])
				    || (hinsi[HINANL_POS_FUKUSHI] & wordHinsi[HINANL_POS_FUKUSHI])
				    || (hinsi[HINANL_POS_DOSHI] & wordHinsi[HINANL_POS_DOSHI])) {
					no = Index2RecordNo(i);
					if (!data->Kill(no)) {
						Recovery();
						return 0;
					}
					Mark(i);
					deleted = 1;
				}
			}
			i++;
		}
		if (deleted)
			ReflectMark(TMPINDEX_NO_INSERT);
	}
	return deleted;
}

void CTmpAutoIndex::InitMark()
{
	markNum = 0;
}

void CTmpAutoIndex::Mark(unsigned short i)
{
	unsigned short n;

	/* The marks are in the order of the index. */
	for (n = markNum; n; n--) {
		if (marks[n - 1] <= i)
			break;
		marks[n] = marks[n - 1];
	}
	marks[n] = i;
	markNum++;
}

unsigned short CTmpAutoIndex::ReflectMark(unsigned short insert)
{
	unsigned short result;
	unsigned short src, dst, i, n;

	result = insert;
	marks[markNum++] = num; /* the end of the index */
	src = 0;
	dst = 0;
	i = 0;
	if (insert != TMPINDEX_NO_INSERT) {
		/* The words before the new one go down, over those that are marked. */
		while (marks[i] < insert) {
			n = marks[i] - src;
			if (dst < src)
				Lshift(dst, src, n);
			dst += n;
			src = marks[i] + 1;
			i++;
		}
		n = insert - src;
		if (dst < src)
			Lshift(dst, src, n);
		dst += n;
		src += n;
		result = dst;
		dst++;
		/* Nothing was marked before it: the words up to the next mark go up by one. */
		if (src < dst) {
			n = marks[i] - src;
			Rshift(dst, src, n);
			dst += n;
			src = marks[i] + 1;
			i++;
		}
	}
	for (; i < markNum; i++) {
		n = marks[i] - src;
		if (dst < src)
			Lshift(dst, src, n);
		dst += n;
		src = marks[i] + 1;
	}
	num = dst;
	return result;
}

void CTmpAutoIndex::Lshift(unsigned short dst, unsigned short src, unsigned short n)
{
	unsigned short i;

	for (i = 0; i < n; i++)
		index[dst + i] = index[src + i];
}

void CTmpAutoIndex::Rshift(unsigned short dst, unsigned short src, unsigned short n)
{
	unsigned short i;

	for (i = n; i; i--)
		index[dst + i - 1] = index[src + i - 1];
}

int CTmpAutoIndex::GetKakari(tagDICGET *get)
{
	unsigned short i;
	unsigned char *yomi;
	int result;

	i = 0;
	yomi = get->yomi;
	result = 0;
	get->found = 0;
	if (SearchYomiTop(yomi, i) == TMPCMP_EQUAL) {
		while (i < num && CompareYomi(yomi, i) == TMPCMP_EQUAL) {
			if (IsKakari(i)) {
				GetKakariHinsi(i, get->hinsi);
				get->found = 1;
				result = 1;
				break;
			}
			i++;
		}
	}
	return result;
}

/* Marks the word of get->kakari, and only that one of its reading; returns 0 if there is none. */
int CTmpAutoIndex::LrnKakari(const tagDICGET *get)
{
	unsigned short i;
	unsigned char *yomi;
	int result;

	i = 0;
	yomi = get->yomi;
	result = 0;
	if (SearchYomiTop(yomi, i) == TMPCMP_EQUAL) {
		while (i < num && CompareYomi(yomi, i) == TMPCMP_EQUAL) {
			if (IsKakariTgt(i, get->kakari)) {
				SetKakari(i, 1);
				result = 1;
			} else {
				SetKakari(i, 0);
			}
			i++;
		}
	}
	return result;
}

int CTmpAutoIndex::LrnKakari(const tagTANGO *tango)
{
	unsigned short i;
	unsigned char *yomi;
	int result;

	i = 0;
	yomi = tango->yomi;
	result = 0;

	CDicHinsi hinsi;
	unsigned char anl[HINSI_ANL_SIZE];

	hinsi.SetHinsiNo(tango->hinsi);
	hinsi.GetHinsiAnl(anl, 0);
	if (SearchYomiTop(yomi, i) == TMPCMP_EQUAL) {
		while (i < num && CompareYomi(yomi, i) == TMPCMP_EQUAL) {
			if (IsKakariTgt(i, anl + HINSI_ANL_MASK)) {
				SetKakari(i, 1);
				result = 1;
			} else {
				SetKakari(i, 0);
			}
			i++;
		}
	}
	return result;
}

/* From here on the same as above, with the state in info. */
CTmpAutoIndexShared::CTmpAutoIndexShared()
{
	handle = 0;
	mapped = 0;
	info = 0;
}

CTmpAutoIndexShared::~CTmpAutoIndexShared()
{
	if (mapped) {
		if (handle && info) { /* NOTE: bug: handle is always 0: the memory is not released */
			info->users--;
			UnmapSharedMem(handle, info);
		}
	} else {
		if (info)
			delete info;
	}
	/* They are in info. */
	marks = 0;
	index = 0;
}

int CTmpAutoIndexShared::Init(unsigned long no, const unsigned char *name)
{
	if (!MapSharedMem(handle, (void **)&info, (const char *)name, sizeof(tagTMPAUTOINFO)))
		return 0;
	info->users++; /* NOTE: bug: nothing clears the new memory: num, top and bottom have no value */
	mapped = 1;
	if (data)
		delete data;
	data = new CTmpAutoDataShared;
	if (!data) {
		error = ATOKERR_NO_MEMORY;
		return 0;
	}
	((CTmpAutoDataShared *)data)->Init(info);
	index = info->index;
	marks = info->marks;
	return 1;
}

int CTmpAutoIndexShared::DisableSharedMemory()
{
	if (mapped) {
		tagTMPAUTOINFO *copy;

		copy = new tagTMPAUTOINFO;
		if (copy) {
			info->users--;
			dCopyMemory(copy, info, sizeof(tagTMPAUTOINFO));
			UnmapSharedMem(handle, info);
			handle = 0;
			mapped = 0;
			info = copy; /* NOTE: bug: index and marks still point into the old memory, that is released */
			if (data)
				((CTmpAutoDataShared *)data)->Init(info);
		} else {
			error = ATOKERR_NO_MEMORY;
			return 0;
		}
	}
	return 1;
}

int CTmpAutoIndexShared::GetHinsiSum(tagDICGET *get)
{
	unsigned short i;
	int result; /* redundant as written */
	unsigned char *yomi;
	unsigned char *sum;
	unsigned char hinsi[HINSI_ANL_SIZE];
	unsigned short j;

	yomi = get->yomi;
	sum = get->hinsi;
	get->found = 0;
	if (SearchYomiTop(yomi, i) == TMPCMP_EQUAL) {
		get->tangokan = GetTangokan(i);
		dZeroMemory(sum, HINSI_ANL_SIZE);
		while (i < info->num && (result = CompareYomi2(yomi, i)) == TMPCMP_EQUAL) {
			GetHinsi(i, hinsi, 0);
			/* Without the rows of the verbs; DicGet() does not read them. */
			for (j = HINSI_ANL_MASK; j < HINANL_POS_GODAN; j++)
				sum[j] |= hinsi[j];
			i++;
		}
		get->found = 1;
		return 1;
	} else {
		if (i < info->num && CompareYomi2(yomi, i) == TMPCMP_PART)
			get->found = 2; /* only longer readings */
		return 1;
	}
}

int CTmpAutoIndexShared::GetTangoFirst(tagDICGET *get)
{
	unsigned short i;
	unsigned char *yomi;
	int result;

	yomi = get->yomi;
	result = 0;
	get->found = 0;
	if (SearchYomiTop(yomi, i) == TMPCMP_EQUAL) {
		while (i < info->num && CompareYomi(yomi, i) == TMPCMP_EQUAL) {
			result = GetTango(i, get);
			if (result) {
				info->current = i;
				break;
			}
			i++;
		}
	}
	info->found = result;
	return result;
}

int CTmpAutoIndexShared::GetTangoNext(tagDICGET *get)
{
	unsigned short i;
	int result;
	unsigned char *yomi;

	result = 0;
	yomi = get->yomi;
	get->found = 0;
	i = info->current + 1;
	if (i < info->num && info->found) {
		while (i < info->num && CompareYomi(yomi, i) == TMPCMP_EQUAL) {
			result = GetTango(i, get);
			if (result) {
				info->current = i;
				break;
			}
			i++;
		}
	}
	info->found = result;
	return result;
}

int CTmpAutoIndexShared::GetTangoByHyokiNo(tagDICGET *get, tagKGRINF *kugiri)
{
	unsigned short i, len;
	unsigned short hyoki[TMPREC_HYOKI_SIZE];
	unsigned char hinsi[HINSI_ANL_SIZE];
	unsigned char *yomi;
	unsigned char *target;
	int result;

	yomi = get->yomi;
	target = get->kakari;
	result = 0;
	get->found = 0;
	if (SearchYomiTop(yomi, i) == TMPCMP_EQUAL) {
		while (i < info->num && CompareYomi(yomi, i) == TMPCMP_EQUAL) {
			GetHyoki(i, hyoki);
			GetHyokiLen(i, len);
			hyoki[len] = 0; /* redundant as written */
			GetHinsi(i, hinsi, kugiri); /* NOTE: bug: kugiri may be that of another word */
			if (dWStrCompare(hyoki, get->hyoki) == 0
			    && (target[HINANL_POS_KOYU] & hinsi[HINANL_POS_KOYU]) == target[HINANL_POS_KOYU]
			    && (target[HINANL_POS_MEISHI] & hinsi[HINANL_POS_MEISHI]) == target[HINANL_POS_MEISHI]
			    && (target[HINANL_POS_FUKUSHI] & hinsi[HINANL_POS_FUKUSHI]) == target[HINANL_POS_FUKUSHI]
			    && (target[HINANL_POS_DOSHI] & hinsi[HINANL_POS_DOSHI]) == target[HINANL_POS_DOSHI]) {
				result = 1;
				break;
			}
			i++;
		}
	}
	if (result)
		dCopyMemory(target, hinsi, HINSI_ANL_SIZE);
	else
		target[4] = get->okuri;
	dCopyMemory(get->hinsi, target, HINSI_ANL_SIZE);
	return 1;
}

int CTmpAutoIndexShared::SearchYomiTop(unsigned char *yomi, unsigned short &i)
{
	short low, high, mid;
	int result;
	int found;

	result = TMPCMP_LESS;
	found = 0;
	mid = 0;
	low = 0;
	high = info->num - 1;
	while (low <= high) {
		mid = (low + high) / 2;
		result = data->CompareYomi(yomi, Index2RecordNo(mid));
		if (result == TMPCMP_EQUAL) {
			found = 1;
			high = mid - 1;
		} else if (result == TMPCMP_LESS) {
			high = mid - 1;
		} else if (result == TMPCMP_GREATER) { /* redundant as written */
			low = mid + 1;
		}
	}
	if (result == TMPCMP_GREATER)
		i = low;
	else
		i = mid;
	return !found ? TMPCMP_NOT_FOUND : TMPCMP_EQUAL;
}

int CTmpAutoIndexShared::SearchYomiBotom(unsigned char *yomi, unsigned short &i)
{
	short low, high, mid;
	int result;
	int found;

	result = TMPCMP_LESS;
	found = 0;
	mid = 0;
	low = 0;
	high = info->num - 1;
	while (low <= high) {
		mid = (low + high) / 2;
		result = data->CompareYomi(yomi, Index2RecordNo(mid));
		if (result == TMPCMP_EQUAL) {
			found = 1;
			low = mid + 1;
		} else if (result == TMPCMP_LESS) {
			high = mid - 1;
		} else if (result == TMPCMP_GREATER) { /* redundant as written */
			low = mid + 1;
		}
	}
	if (result == TMPCMP_LESS)
		i = high;
	else
		i = mid;
	return !found ? TMPCMP_NOT_FOUND : TMPCMP_EQUAL;
}

int CTmpAutoIndexShared::DeleteWordCore(unsigned char *yomi, unsigned short *hyoki, unsigned char *hinsi)
{
	int deleted;
	unsigned short i, len;
	unsigned short wordHyoki[TMPREC_HYOKI_SIZE];
	unsigned char wordHinsi[HINSI_ANL_SIZE];
	unsigned short no;
	unsigned long tangokan;

	deleted = 0;
	InitMark();
	if (SearchYomiTop(yomi, i) == TMPCMP_EQUAL) {
		tangokan = GetTangokan(i);
		while (i < info->num && CompareYomi(yomi, i) == TMPCMP_EQUAL) {
			/* All the words get it, because the first one may go away. */
			SetTangokan(i, tangokan);
			GetHyoki(i, wordHyoki);
			GetHyokiLen(i, len);
			wordHyoki[len] = 0; /* redundant as written */
			if (dWStrCompare(wordHyoki, hyoki) == 0) {
				GetHinsi(i, wordHinsi, 0);
				if ((hinsi[HINANL_POS_KOYU] & wordHinsi[HINANL_POS_KOYU])
				    || (hinsi[HINANL_POS_MEISHI] & wordHinsi[HINANL_POS_MEISHI])
				    || (hinsi[HINANL_POS_FUKUSHI] & wordHinsi[HINANL_POS_FUKUSHI])
				    || (hinsi[HINANL_POS_DOSHI] & wordHinsi[HINANL_POS_DOSHI])) {
					no = Index2RecordNo(i);
					if (!data->Kill(no)) {
						Recovery();
						return 0;
					}
					Mark(i);
					deleted = 1;
				}
			}
			i++;
		}
		if (deleted)
			ReflectMark(TMPINDEX_NO_INSERT);
	}
	return deleted;
}

void CTmpAutoIndexShared::InitMark()
{
	info->markNum = 0;
}

void CTmpAutoIndexShared::Mark(unsigned short i)
{
	unsigned short n;

	/* The marks are in the order of the index. */
	for (n = info->markNum; n; n--) {
		if (marks[n - 1] <= i)
			break;
		marks[n] = marks[n - 1];
	}
	marks[n] = i;
	info->markNum++;
}

unsigned short CTmpAutoIndexShared::ReflectMark(unsigned short insert)
{
	unsigned short result;
	unsigned short src, dst, i, n;

	result = insert;
	marks[info->markNum++] = info->num; /* the end of the index */
	src = 0;
	dst = 0;
	i = 0;
	if (insert != TMPINDEX_NO_INSERT) {
		/* The words before the new one go down, over those that are marked. */
		while (marks[i] < insert) {
			n = marks[i] - src;
			if (dst < src)
				Lshift(dst, src, n);
			dst += n;
			src = marks[i] + 1;
			i++;
		}
		n = insert - src;
		if (dst < src)
			Lshift(dst, src, n);
		dst += n;
		src += n;
		result = dst;
		dst++;
		/* Nothing was marked before it: the words up to the next mark go up by one. */
		if (src < dst) {
			n = marks[i] - src;
			Rshift(dst, src, n);
			dst += n;
			src = marks[i] + 1;
			i++;
		}
	}
	for (; i < info->markNum; i++) {
		n = marks[i] - src;
		if (dst < src)
			Lshift(dst, src, n);
		dst += n;
		src = marks[i] + 1;
	}
	info->num = dst;
	return result;
}

int CTmpAutoIndexShared::GetKakari(tagDICGET *get)
{
	unsigned short i;
	unsigned char *yomi;
	int result;

	i = 0;
	yomi = get->yomi;
	result = 0;
	get->found = 0;
	if (SearchYomiTop(yomi, i) == TMPCMP_EQUAL) {
		while (i < info->num && CompareYomi(yomi, i) == TMPCMP_EQUAL) {
			if (IsKakari(i)) {
				GetKakariHinsi(i, get->hinsi);
				get->found = 1;
				result = 1;
				break;
			}
			i++;
		}
	}
	return result;
}

int CTmpAutoIndexShared::LrnKakari(const tagDICGET *get)
{
	unsigned short i;
	unsigned char *yomi;
	int result;

	i = 0;
	yomi = get->yomi;
	result = 0;
	if (SearchYomiTop(yomi, i) == TMPCMP_EQUAL) {
		while (i < info->num && CompareYomi(yomi, i) == TMPCMP_EQUAL) {
			if (IsKakariTgt(i, get->kakari)) {
				SetKakari(i, 1);
				result = 1;
			} else {
				SetKakari(i, 0);
			}
			i++;
		}
	}
	return result;
}

int CTmpAutoIndexShared::LrnKakari(const tagTANGO *tango)
{
	unsigned short i;
	unsigned char *yomi;
	int result;

	i = 0;
	yomi = tango->yomi;
	result = 0;

	CDicHinsi hinsi;
	unsigned char anl[HINSI_ANL_SIZE];

	hinsi.SetHinsiNo(tango->hinsi);
	hinsi.GetHinsiAnl(anl, 0);
	if (SearchYomiTop(yomi, i) == TMPCMP_EQUAL) {
		while (i < info->num && CompareYomi(yomi, i) == TMPCMP_EQUAL) {
			if (IsKakariTgt(i, anl + HINSI_ANL_MASK)) {
				SetKakari(i, 1);
				result = 1;
			} else {
				SetKakari(i, 0);
			}
			i++;
		}
	}
	return result;
}

CTmpAuto::~CTmpAuto()
{
	if (index)
		delete index;
}
