/*
 * CBunsetuData: a phrase that CSiji can take for the antecedent of a pointing word. Its strings belong to someone else.
 */

#ifndef ATOK12ENGINE_BUNSETUDATA_H
#define ATOK12ENGINE_BUNSETUDATA_H

#include "puchar.h"
#include "ringshort.h"
#include "tangoinf.h"

struct HTBL2;

class CBunsetuData {
public:
	void GetTangoInfo(TANGO_INF &tango);
	void SetData(const CPUChar &yomi, const CPUChar &attr, const CPUChar &hyoki, const HTBL2 &info);
	/* A noun, or a word that is one without "suru" (taigen = what has no inflection). */
	int IsTaigen();

	CBunsetuData() {}
	CPUChar GetCucYomi() const { return CPUChar(yomi, yomiLen); }
	CPUChar GetCucAtr() const { return CPUChar(attr, yomiLen); }
	CPUChar GetCucHyoki() const { return CPUChar(hyoki, hyokiLen); }
	/* Only the word, without what is attached to it (jiritu = that stands alone). */
	CPUChar GetCucJirituYomi() const { return CPUChar(yomi, jirituYomiLen); }
	CPUChar GetCucJirituAtr() const { return CPUChar(attr, jirituYomiLen); }
	CPUChar GetCucJirituHyoki() const { return CPUChar(hyoki, jirituHyokiLen); }

	unsigned char *yomi;
	unsigned char *attr; /* YOMI_* of each character of yomi */
	unsigned char *hyoki; /* UCS-2 */
	/* In bytes. */
	unsigned char yomiLen;
	unsigned char jirituYomiLen;
	unsigned char hyokiLen;
	unsigned char jirituHyokiLen;
	/* As in HTBL2. */
	unsigned long hyokiNo;
	IMI_INF imi;
	BUN_INF bunya;
	unsigned char hinsi[16];
	unsigned char route;
	unsigned char kakari;
	CRingShort bunNo; /* the sentence (bun) of the phrase */
};

#endif
