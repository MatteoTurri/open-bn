/*
 * TANGO_INF: a word (tango) with what the dictionary says about it, as the analysis keeps it for the phrases of the
 * answer and for the words found by their categories.
 */

#ifndef ATOK12ENGINE_TANGOINF_H
#define ATOK12ENGINE_TANGOINF_H

#include "bunconv.h"

#define IMI_SIZE_MAX 12

/* The first byte of the meaning of a proper noun. */
#define IMI_HUMAN 0x10
#define IMI_CHIMEI 0x11
#define IMI_SOSHIKI 0x12
#define IMI_SHOHIN 0x13

/* The meanings (imi) of a word, two bytes each. */
struct IMI_INF {
	unsigned long size; /* in bytes */
	unsigned char imi[IMI_SIZE_MAX];
};

struct TANGO_INF {
	unsigned long hyokiNo;
	unsigned short hyoki[81];
	IMI_INF imi;
	BUN_INF bunya;
};

#endif
