/*
 * CAnalysis: the search of an inflected ending (katuyou gobi) or of an attached word (fuzokugo) in their tables.
 */

#include "consthin.h"
#include "constnum.h"
#include "constflag.h"
#include "constatok.h"
#include "constlim.h"
#include "canalysis.h"
#include "fuzo.h"
#include "mstrlen.h"

#define FUZO_YOMI_SIZE 64 /* the longest reading that is searched, with its end */

/* The character i of a reading in the tables, 0 at its end. */
#define FUZO_CHAR(rec, i) (((rec)[i] & FUZOREC_MARK_MASK) != FUZOREC_MARK ? (rec)[i] : 0)

static int CompareFuzo(const unsigned char *str, const unsigned char *rec, int *len);
static int CompareFuzoHead(const unsigned char *str, const unsigned char *rec);

/*
 * Reads the records of the ending with this reading and returns how many they are. more: whether there are longer
 * endings that begin with it.
 */
unsigned short CAnalysis::SearchKatuGobi(unsigned char (*gobi)[KATUGOBI_SIZE], int *more, const unsigned char *src,
    unsigned short len)
{
	unsigned char str[FUZO_YOMI_SIZE];
	int low;
	int high;
	int mid;
	const unsigned char *rec;
	int recLen;
	short result;
	unsigned short num = 0;
	const int kosu = fuzoTable->katuGobiKosu;
	const int size = KATUGOBI_SIZE;

	low = 0;
	high = kosu - 1;
	*more = 0;
	copynum(len, src, str);
	str[len] = 0;
	high++;
	while (low < high) {
		mid = (low + high) / 2;
		rec = fuzoTable->katuGobi[mid];
		result = CompareFuzo(str, rec, &recLen);
		if (result > 0)
			low = mid + 1;
		else if (result < 0)
			high = mid;
		else
			break;
	}
	if (result == 0) {
		num = rec[recLen] & FUZOREC_KOSU_MASK;
		copynum(num * size, recLen + 1 + rec, gobi);
		high = mid + 1;
	}
	if (high < kosu && CompareFuzoHead(str, fuzoTable->katuGobi[high]) == 0)
		*more = 1;
	return num;
}

/* The same for an attached word. */
unsigned short CAnalysis::SearchFuzokugo(FUZODATA *fuzo, int *more, const unsigned char *src, unsigned short len)
{
	unsigned char str[FUZO_YOMI_SIZE];
	int low;
	int high;
	int mid;
	const unsigned char *rec;
	int recLen;
	short result;
	unsigned int num = 0;
	const int kosu = fuzoTable->fuzoKosu;
	const int size = FUZODATA_SIZE + 2;

	low = fuzoTable->fuzoIndex[src[0] - ' '];
	high = fuzoTable->fuzoIndex[src[0] - ' ' + 1];
	if (high == low && high < kosu - 1) {
		*more = 0;
		return 0;
	}
	copynum(len, src, str);
	str[len] = 0;
	high++;
	while (low < high) {
		mid = (low + high) / 2;
		rec = fuzoTable->fuzo[mid];
		result = CompareFuzo(str, rec, &recLen);
		if (result > 0)
			low = mid + 1;
		else if (result < 0)
			high = mid;
		else
			break;
	}
	if (result == 0) {
		unsigned short i;
		unsigned short j;

		rec += recLen;
		num = rec[0] & FUZOREC_KOSU_MASK;
		rec++;
		for (i = 0; i < num; i++, rec += size) {
			fuzo[i].no = rec[0] + (rec[1] << 8);
			for (j = 0; j < sizeof(fuzo[i].data); j++)
				fuzo[i].data[j] = rec[j + 2];
		}
		high = mid + 1;
	}
	*more = 0;
	if (high < kosu && CompareFuzoHead(str, fuzoTable->fuzo[high]) == 0)
		*more = 1;
	return num;
}

/* Compares a reading with one in the tables: 1, -1, or 0 = they are the same, and len is their length. */
static int CompareFuzo(const unsigned char *str, const unsigned char *rec, int *len)
{
	unsigned short i = 0;

	for (i = 0;; i++) {
		const unsigned char c = FUZO_CHAR(rec, i);
		if (str[i] > c) {
			return 1;
		} else if (str[i] < c) {
			return -1;
		} else if (c == 0) {
			*len = i;
			return 0;
		}
	}
}

/*
 * Returns 0 if the one in the tables is longer and begins with str, 1 if they are the same, -1 if they are different.
 */
static int CompareFuzoHead(const unsigned char *str, const unsigned char *rec)
{
	unsigned short i = 0;

	for (i = 0;; i++) {
		const unsigned char c = FUZO_CHAR(rec, i);
		if (str[i] > c) {
			return -1;
		} else if (str[i] < c) {
			if (str[i] == 0)
				return 0;
			else
				return -1;
		} else if (c == 0) {
			return 1;
		}
	}
}
