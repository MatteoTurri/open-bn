/*
 * CDicCode: the codes that the trie of the readings (CDicBc) uses for the characters.
 */

#ifndef ATOK12ENGINE_DICCODE_H
#define ATOK12ENGINE_DICCODE_H

#include "dictable.h"

class CDicCode : public CDicTable {
public:
	CDicCode();
	virtual ~CDicCode();
	virtual int Read(CAtokFile &file, unsigned long pos, unsigned long len);
	virtual int Write(CAtokFile &file, unsigned long pos, unsigned long len);
	int SetDicCode(const short *src);
	virtual unsigned char *GetData();
	void SetData();
	/* 0: no reading has the character `c`. */
	virtual short GetDicCode(short c) { return code[c]; }

private:
	short *code;
};

#endif
