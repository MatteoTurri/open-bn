/*
 * CKugiriInfo: how a word is divided into two parts (kugiri), as the dictionaries keep it: the size of what follows, in
 * one byte or in two (KUGIRI_SIZE_LONG), kugiriPos, then for each part the length of the reading, the reading, hyokiLen
 * and the bytes of the parts of speech from HINSI_ANL_MASK on. What follows them is in ext.
 */

#ifndef ATOK12ENGINE_KUGIRIINFO_H
#define ATOK12ENGINE_KUGIRIINFO_H

#include "kgrinf.h"

/* The size of the data without the two readings and what may follow. */
const int KUGIRI_FIXED_SIZE = 0x11;
/* The flag of the first byte of a size that takes two bytes, as TANGO_SIZE_LONG. */
#define KUGIRI_SIZE_LONG 0x80

class CKugiriInfo {
public:
	CKugiriInfo();
	~CKugiriInfo();
	int Init();
	int Copy(const CKugiriInfo &src);
	int SetKugiriInfo(const tagKGRINF *info);
	int GetKugiriInfo(tagKGRINF *info);
	int SetKugiriData(const unsigned char *data, unsigned short &pos);
	int GetKugiriData(unsigned char *data, unsigned short &pos);
	unsigned short GetSize();
	/* The second part. */
	const unsigned char *GetBackYomi() const { return yomi2; }
	unsigned char GetBackHyokiLen() const { return hyokiLen2; }
	const unsigned char *GetBackHinsi() const { return hinsi2; }
	unsigned short GetKugiriInfoSize() const { return size; }
	unsigned long GetLastError() const { return error; }

private:
	unsigned short size;
	unsigned char kugiriPos;
	unsigned char yomiLen1;
	unsigned char yomi1[33];
	unsigned char hyokiLen1;
	unsigned char hinsi1[15];
	unsigned char yomiLen2;
	unsigned char yomi2[33];
	unsigned char hyokiLen2;
	unsigned char hinsi2[15];
	unsigned char *ext; /* what the record has after these parts: only kept */
	unsigned long error;
};

#endif
