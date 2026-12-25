/*
 * CDicHinsi: the parts of speech (hinsi) of a word. They have three forms: the one of the dictionary, the one of the
 * analysis (HINANL_*: a bit for each) and the numbers HINSI_* (constword.h).
 *
 * The form of the dictionary is the byte info, the kind (HINKIND_*), then the parts that info has, in the order of the
 * members: sub, deleted, attr1, attr2, attr3, extra and autoKind.
 */

#ifndef ATOK12ENGINE_DICHINSI_H
#define ATOK12ENGINE_DICHINSI_H

#include "constword.h"
#include "consttango.h"
#include "hinsianl.h"

/* The bit of attr3[1] of a word that is not proposed. */
#define HINSI_INVISIBLE 0x10

/* single: without the parts of speech that DeleteHinsiNo() took away. */
class CDicHinsi {
	friend class CTangoInfoEdit;

public:
	CDicHinsi();
	~CDicHinsi();
	int Init();
	int SetHinsiDic(const unsigned char *dic, unsigned long size);
	int SetHinsiAnl(const unsigned char *anl);
	int SetHinsiNo(unsigned long no);
	int GetHinsiDic(unsigned char *dic, unsigned long size);
	int GetHinsiDicSub(unsigned char *dic, unsigned long size);
	int GetHinsiAnl(unsigned char *anl, int single);
	unsigned long GetHinsiNo(unsigned long n, int single) const;
	unsigned long GetHinsiCtr(int single) const;
	unsigned long GetLen();
	unsigned long GetLenSub();
	int ChgAutoKind(unsigned long newKind);
	unsigned long GetAutoKind();
	int Compare(const CDicHinsi &other, int single) const;
	int IsIncluded(const CDicHinsi &other, int single);
	int DeleteHinsiNo(unsigned long no);
	int IsInvisible();
	void SetVisible();
	unsigned long GetLastError() const { return error; }

private:
	/* The size of the form of the dictionary. */
	unsigned long len;
	/* The parts that there are (HININFO_*). */
	unsigned char info;
	unsigned char kind;
	unsigned char sub;
	/* The bits of sub, or of kind if that is HINKIND_MEISHI_FUKUSHI, that are deleted. */
	unsigned char deleted;
	/*
	 * The bytes of the form of the analysis that are not a part of speech:
	 *   attr1: the bits 0x0F of byte 0 and 0x70 of byte 4; byte 3
	 *   attr2: the bits HINSI0_FB_MASK of byte 0; byte 1; byte 2
	 *   attr3: the bits 0xF0 of byte 5 and HINSI4_NOT_MEISHI of byte 4, moved to 0x08; byte 6; 0
	 */
	unsigned char attr1[HININFO_ATTR1_SIZE];
	unsigned char attr2[HININFO_ATTR2_SIZE];
	unsigned char attr3[HININFO_ATTR3_SIZE];
	unsigned char extra; /* the byte HINANL_POS_GODAN of a word that is not HINKIND_GODAN */
	unsigned char autoKind; /* AUTOKIND_* */
	unsigned long error;
};

#endif
