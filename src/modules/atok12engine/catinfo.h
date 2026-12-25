/*
 * CCatInfo: the words that go together (kyoki) with a word.
 *
 * The part of the system is only kept as it is. That of the user begins with a byte that says which lists follow,
 * CAT_APPEND and CAT_LEARN in this order; a list is the number of its words and the words:
 *
 *   the part of speech (HINSI_*) that the word with the list has; before a learnt word, CAT_LEARN_MARK
 *   the reading, after its size; the written form in UCS-2 with the high byte first, after its size in bytes
 *   its part of speech: HINSI_*, or for a learnt word 4 or 6 bytes (CAT_HINSI_SIZE)
 *   the particles that there can be between the two words, twice: the three high bytes of CATJOSI_*
 */

#ifndef ATOK12ENGINE_CATINFO_H
#define ATOK12ENGINE_CATINFO_H

#include "catget.h"

/* The two lists of the user part: words registered by the user and words learnt. */
const int CAT_APPEND = 0x80;
const int CAT_LEARN = 0x40;
const int CAT_NUM_MAX = 0xFF;
const int CAT_MASK_SIZE = 3;
/* The kinds of the lists and the number of words of the first one. */
const int CAT_HEADER_SIZE = 2;
/* The form of the analysis from HINSI_ANL_MASK on, the longer one with the two bytes HINANL_POS_GODAN. */
const int CAT_HINSI_SIZE = 4;
const int CAT_HINSI_LONG_SIZE = 6;
const int CAT_MAX_SIZE = 0x1000;
const int CAT_BUF_SIZE = 0x800;
/* The size of a list of one word, without its reading and written form and the longest one; not all are used. */
const int CAT_APPEND_SIZE = 0xC;
const int CAT_APPEND_MAX_SIZE = 0xAC;
const int CAT_LEARN_SIZE = 0x11;
const int CAT_LEARN_MAX_SIZE = 0xB1;

/* Nothing looks at it. */
#define CAT_LEARN_MARK 0x80

struct tagGAKINF;
struct tagGAKTGT;
struct tagTANGO;

class CCatInfo {
	friend class CTangoInfoEdit;

public:
	CCatInfo();
	~CCatInfo();
	int Init(unsigned long size);
	int Expand(unsigned long size);
	int Copy(const CCatInfo &info, int withSystem);
	int SetInfo(const tagCATGET *info, unsigned long kind);
	void GetInfo(tagCATGET *info) const;
	int SetData(const unsigned char *p, unsigned short &pos, unsigned char kind);
	unsigned char *GetData(unsigned char *p, unsigned short &pos, unsigned char kind);
	int Merge(const CCatInfo &info, unsigned long kind, int withSystem);
	int Merge(const tagCATGET *info, unsigned long kind, int copyMask);
	unsigned long GetSize() const;
	static int GetAddCatPos(const tagCATGET *info, unsigned long kind, unsigned long &size, unsigned long &pos);
	int GetCatTblPos(unsigned long kind, unsigned long &pos);
	void CheckCatDup(unsigned long &size, unsigned long &count, unsigned char *out, unsigned long pos,
	    const unsigned char *add, unsigned long num, unsigned long addNum, unsigned long kind, int copyMask);
	static unsigned long GetCatSize(const unsigned char *p, unsigned long kind);
	int CompareCatHinsi(const unsigned char *a, const unsigned char *b);
	int Merge(const tagGAKTGT *tgt, const tagGAKINF *inf);
	int CheckCatLrnDup(unsigned long pos, const tagGAKTGT *tgt, const tagGAKINF *inf);
	void DeleteSysKyoki();
	int Delete(const tagTANGO *key, const tagTANGO *target, const unsigned char *frontMask,
	    const unsigned char *backMask);
	static int CnvUtCatToCatGet(tagCATGET *info, const tagTANGO *key, const tagTANGO *target,
	    const unsigned char *frontMask, const unsigned char *backMask);
	static int CnvCatGetToUtCat(const tagCATGET *info, int &no, tagTANGO *key, tagTANGO *target,
	    unsigned char *frontMask, unsigned char *backMask, int shortMask);
	static void GetKeyTango(tagTANGO **a, tagTANGO **b, unsigned char *aMask, unsigned char *bMask);
	static int CnvOldCatToNewCat(unsigned char *out, unsigned long &pos, const unsigned char *in,
	    unsigned long size);
	unsigned long GetLastError() { return error; }
	unsigned long GetUserSize() const { return userSize; }
	unsigned long GetSystemSize() const { return systemSize; }

private:
	unsigned long allocSize;
	unsigned long systemSize;
	unsigned long userSize;
	unsigned char *data;
	unsigned long error;
};

#endif
