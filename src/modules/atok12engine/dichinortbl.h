/*
 * CDicHinOrTbl: the sets of parts of speech (hinsi) of the dictionary. The records name a set by its number.
 */

#ifndef ATOK12ENGINE_DICHINORTBL_H
#define ATOK12ENGINE_DICHINORTBL_H

#include "dictable.h"

/* The table grows by so many sets at a time. */
const int DICHINOR_KOSU_STEP = 0x100;

class CDicHinOrTbl : public CDicTable {
public:
	CDicHinOrTbl();
	CDicHinOrTbl(unsigned long len, unsigned long kosu);
	virtual ~CDicHinOrTbl();
	virtual int Read(CAtokFile &file, unsigned long pos, unsigned long len);
	virtual int Write(CAtokFile &file, unsigned long pos, unsigned long len);
	int GetHinOr(unsigned long no, unsigned char *hinOr);
	/* no: the number of the set, the old one if the table has it already. */
	int AddHinOr(unsigned long *no, unsigned char *hinOr);
	int GetHinOrNo(unsigned long *no, unsigned char *hinOr);
	/* Keeps the sets already in the table. */
	virtual int AllocData(unsigned long len);
	unsigned long GetHinOrKosu() const { return hinOrKosu; }
	void SetHinOrKosu(unsigned long kosu) { hinOrKosu = kosu; }
	unsigned long GetHinOrLen() const { return hinOrLen; }
	void SetHinOrLen(unsigned long len) { hinOrLen = len; }

private:
	unsigned long hinOrLen;
	unsigned long hinOrKosu;
};

#endif
