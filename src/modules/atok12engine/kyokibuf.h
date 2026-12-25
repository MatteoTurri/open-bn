/*
 * CKyokiBuf: the words that must not be offered together (kyoki) any more, as the user dictionary keeps them.
 */

#ifndef ATOK12ENGINE_KYOKIBUF_H
#define ATOK12ENGINE_KYOKIBUF_H

#include "dictable.h"

const int KYOKIBUF_SIZE = 0x400;
const int KYOKIBUF_01 = 0; /* nothing uses it */
/* The bytes before the words, and the first of them. */
const int KYOKIBUF_HEADER_SIZE = 2;
const int KYOKIBUF_ID = 100;
/* The flags of a pair, for each of the two kinds: the key was the second word (BACK), or the first one (FRONT). */
const unsigned short KYOKIBUF_BACK_1 = 0x80;
const unsigned short KYOKIBUF_FRONT_1 = 0x40;
const unsigned short KYOKIBUF_BACK_2 = 0x20;
const unsigned short KYOKIBUF_FRONT_2 = 0x10;

/*
 * A pair: its size without this number, the smaller of the two words, a zero, the other word, the flags. The size and
 * the flags have two bytes, the low one first; the characters are UCS-2, the high byte first.
 */
class CKyokiBuf : public CDicTable {
public:
	CKyokiBuf();
	virtual ~CKyokiBuf();
	virtual int Init();
	virtual int Read(CAtokFile &file, unsigned long pos, unsigned long len);
	virtual int Write(CAtokFile &file, unsigned long pos, unsigned long len);
	/*
	 * kind: CATSET_KYOKI or CATSET_KYOKI_TMP; what is set for the first is set for the other too. info: the place
	 * of the flags of the pair; without it the flag of the kind must be there.
	 */
	int SearchCatLrn(const unsigned short *key, const unsigned short *hyoki, unsigned char kind,
	    unsigned char **info);
	int SetCatLrn(const unsigned short *key, const unsigned short *hyoki, unsigned char kind);
	int SetCatLrnAll(const unsigned short *key, const unsigned short *hyoki);
	int ReviveCatLrn(const unsigned short *key, const unsigned short *hyoki, unsigned char kind);
	void NewCatLrn(const unsigned short *key, const unsigned short *hyoki, unsigned short flags);

private:
	unsigned char *pairs;
	unsigned long pairsSize;
};

#endif
