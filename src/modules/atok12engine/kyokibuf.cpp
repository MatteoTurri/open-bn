/*
 * The pairs of words that the user does not want together: a table of the user dictionary, with the newest pair first.
 * A pair stands there once, whichever of the two is the key: the flags tell the two orders and the two kinds.
 */

#include "constatok.h"
#include "constdic.h"
#include "cattbl.h"
#include "kyokibuf.h"
#include "memutil.h"

static unsigned short GetCatLrnFlags(const unsigned short *key, const unsigned short *hyoki, unsigned char kind,
    int search);

CKyokiBuf::CKyokiBuf()
{}

CKyokiBuf::~CKyokiBuf()
{}

int CKyokiBuf::Init()
{
	if (!data) {
		if (!AllocData(KYOKIBUF_SIZE))
			return 0;
		dZeroMemory(data, KYOKIBUF_SIZE);
		*data = KYOKIBUF_ID;
		pairs = data + KYOKIBUF_HEADER_SIZE;
		pairsSize = KYOKIBUF_SIZE - KYOKIBUF_HEADER_SIZE;
	}
	return 1;
}

/* len is not used: the table has always KYOKIBUF_SIZE bytes. */
int CKyokiBuf::Read(CAtokFile &file, unsigned long pos, unsigned long len)
{
	int ret = 1;

	len = KYOKIBUF_SIZE;
	if (!data) {
		if (!AllocData(KYOKIBUF_SIZE))
			return 0;
	}
	if (len) /* redundant as written */
		ret = CDicData::Read(file, pos, len);
	pairs = data + KYOKIBUF_HEADER_SIZE;
	pairsSize = len - KYOKIBUF_HEADER_SIZE;
	/* A table that does not begin with this byte is not valid: it starts empty. */
	if (*data != KYOKIBUF_ID) {
		dZeroMemory(data, len);
		*data = KYOKIBUF_ID;
		changed = 1;
	}
	return ret;
}

int CKyokiBuf::Write(CAtokFile &file, unsigned long pos, unsigned long len)
{
	return CDicTable::Write(file, pos, len);
}

int CKyokiBuf::SearchCatLrn(const unsigned short *key, const unsigned short *hyoki, unsigned char kind,
    unsigned char **info)
{
	unsigned short flags;
	unsigned char first[80]; /* NOTE: bug: 40 characters, where a word can have DIC_WORD_MAX (64) */
	unsigned char second[80];
	unsigned long firstLen;
	unsigned long secondLen;
	unsigned long pos;
	unsigned long size;
	unsigned long pairSize;
	unsigned long keyLen;
	unsigned long hyokiLen;

	keyLen = dWStrLength(key);
	hyokiLen = dWStrLength(hyoki);
	pairSize = (keyLen + hyokiLen + 2) * sizeof(unsigned short);
	flags = GetCatLrnFlags(key, hyoki, kind, info == 0);
	if (dWStrCompare(key, hyoki) <= 0) {
		dCopyWtoBMemory(first, key, keyLen * sizeof(unsigned short));
		dCopyWtoBMemory(second, hyoki, hyokiLen * sizeof(unsigned short));
		firstLen = keyLen;
		secondLen = hyokiLen;
	} else {
		dCopyWtoBMemory(second, key, keyLen * sizeof(unsigned short));
		dCopyWtoBMemory(first, hyoki, hyokiLen * sizeof(unsigned short));
		firstLen = hyokiLen;
		secondLen = keyLen;
	}
	pos = 0;
	while (pairs[pos] + (pairs[pos + 1] << 8) != 0 && pos < pairsSize /* redundant as written */) {
		size = pairs[pos] + (pairs[pos + 1] << 8);
		pos += 2;
		if (pos + size >= pairsSize)
			break; /* NewCatLrn() may have cut this pair, the last one */
		if (pairSize == size
		    && dWStrCompareN((unsigned short *)first, (unsigned short *)&pairs[pos], firstLen) == 0
		    && dWStrCompareN((unsigned short *)second,
		           (unsigned short *)&pairs[(firstLen + 1) * sizeof(unsigned short) + pos], secondLen)
		        == 0) {
			pos += size - 2;
			if (info) {
				*info = &pairs[pos];
				return 1;
			}
			if (flags & (pairs[pos] + (pairs[pos + 1] << 8)))
				return 1;
			return 0;
		}
		pos += size;
	}
	return 0;
}

/* Returns 0 if kind is not one of the two. */
int CKyokiBuf::SetCatLrn(const unsigned short *key, const unsigned short *hyoki, unsigned char kind)
{
	unsigned short flags;
	unsigned char *info;

	flags = GetCatLrnFlags(key, hyoki, kind, 0);
	if (!flags)
		return 0;
	if (SearchCatLrn(key, hyoki, kind, &info)) {
		if (*info + (*(info + 1) << 8) != flags) {
			*info |= flags;
			*(info + 1) |= flags >> 8;
			changed = 1;
		}
		return 1;
	} else {
		NewCatLrn(key, hyoki, flags);
		return 1;
	}
}

/* Sets the flags of both kinds, for the two words in any order. */
int CKyokiBuf::SetCatLrnAll(const unsigned short *key, const unsigned short *hyoki)
{
	unsigned short flags = KYOKIBUF_BACK_1 | KYOKIBUF_FRONT_1 | KYOKIBUF_BACK_2 | KYOKIBUF_FRONT_2;
	unsigned char *info;

	if (SearchCatLrn(key, hyoki, CATSET_KYOKI, &info)) {
		if (*info + (*(info + 1) << 8) != flags) {
			*info |= flags;
			*(info + 1) |= flags >> 8;
			changed = 1;
		}
		return 1;
	} else {
		NewCatLrn(key, hyoki, flags);
		return 1;
	}
}

/* The pair stays in the table without the flags of the kind; returns 0 if it was not there. */
int CKyokiBuf::ReviveCatLrn(const unsigned short *key, const unsigned short *hyoki, unsigned char kind)
{
	unsigned short flags;
	unsigned char *info;

	flags = GetCatLrnFlags(key, hyoki, kind, 0);
	if (SearchCatLrn(key, hyoki, kind, &info)) {
		*info &= ~flags;
		*(info + 1) &= ~(flags >> 8);
		changed = 1;
		return 1;
	}
	return 0;
}

/* Does nothing if the pair is larger than the table. */
void CKyokiBuf::NewCatLrn(const unsigned short *key, const unsigned short *hyoki, unsigned short flags)
{
	unsigned long keyLen;
	unsigned long hyokiLen;
	unsigned long size;
	unsigned long pos = 0;

	keyLen = dWStrLength(key);
	hyokiLen = dWStrLength(hyoki);
	size = (keyLen + hyokiLen + 2) * sizeof(unsigned short);
	if (size + 2 > pairsSize)
		return;
	/* The new pair is the first one, and the last ones are lost. */
	dMoveMemory(&pairs[size + 2], pairs, pairsSize - (size + 2));
	pairs[pos++] = size;
	pairs[pos++] = size >> 8;
	if (dWStrCompare(key, hyoki) <= 0) {
		dCopyWtoBMemory(&pairs[pos], key, (keyLen + 1) * sizeof(unsigned short));
		pos += (keyLen + 1) * sizeof(unsigned short);
		dCopyWtoBMemory(&pairs[pos], hyoki, hyokiLen * sizeof(unsigned short));
		pos += hyokiLen * sizeof(unsigned short);
	} else {
		dCopyWtoBMemory(&pairs[pos], hyoki, (hyokiLen + 1) * sizeof(unsigned short));
		pos += (hyokiLen + 1) * sizeof(unsigned short);
		dCopyWtoBMemory(&pairs[pos], key, keyLen * sizeof(unsigned short));
		pos += keyLen * sizeof(unsigned short);
	}
	pairs[pos++] = flags;
	pairs[pos] = flags >> 8;
	changed = 1;
}

/* The flags that a kind sets, or the one to look for. */
static unsigned short GetCatLrnFlags(const unsigned short *key, const unsigned short *hyoki, unsigned char kind,
    int search)
{
	unsigned short flags = 0;

	if (dWStrCompare(key, hyoki) <= 0) {
		if (search) {
			if (kind == CATSET_KYOKI)
				flags = KYOKIBUF_FRONT_1;
			else
				flags = KYOKIBUF_FRONT_2;
		} else {
			if (kind == CATSET_KYOKI)
				flags = KYOKIBUF_FRONT_1 | KYOKIBUF_FRONT_2;
			else if (kind == CATSET_KYOKI_TMP)
				flags = KYOKIBUF_FRONT_2;
		}
	} else {
		if (search) {
			if (kind == CATSET_KYOKI)
				flags = KYOKIBUF_BACK_1;
			else
				flags = KYOKIBUF_BACK_2;
		} else {
			if (kind == CATSET_KYOKI)
				flags = KYOKIBUF_BACK_1 | KYOKIBUF_BACK_2;
			else if (kind == CATSET_KYOKI_TMP)
				flags = KYOKIBUF_BACK_2;
		}
	}
	return flags;
}
