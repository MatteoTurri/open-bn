/*
 * The division of a word into two parts (kugiri): how it is read from the dictionary, kept, and written back.
 */

#include "constatok.h"
#include "constdic.h"
#include "kugiriinfo.h"
#include "atokerror.h"
#include "hinsianl.h"
#include "memutil.h"

CKugiriInfo::CKugiriInfo()
{
	ext = 0;
}

CKugiriInfo::~CKugiriInfo()
{
	if (ext)
		delete[] ext;
}

int CKugiriInfo::Init()
{
	kugiriPos = yomiLen1 = hyokiLen1 = yomiLen2 = hyokiLen2 = size = 0;
	dZeroMemory(hinsi1, sizeof(hinsi1));
	dZeroMemory(hinsi2, sizeof(hinsi2));
	yomi1[0] = yomi2[0] = 0;
	if (ext) {
		delete[] ext;
		ext = 0;
	}
	return 1;
}

int CKugiriInfo::Copy(const CKugiriInfo &src)
{
	unsigned short n;

	Init();
	size = src.size;
	kugiriPos = src.kugiriPos;
	yomiLen1 = src.yomiLen1;
	if (yomiLen1)
		dStrCopy(yomi1, src.yomi1);
	hyokiLen1 = src.hyokiLen1;
	dCopyMemory(hinsi1, src.hinsi1, sizeof(hinsi1));
	yomiLen2 = src.yomiLen2;
	if (yomiLen2)
		dStrCopy(yomi2, src.yomi2);
	hyokiLen2 = src.hyokiLen2;
	dCopyMemory(hinsi2, src.hinsi2, sizeof(hinsi2));
	n = yomiLen1 + yomiLen2 + KUGIRI_FIXED_SIZE;
	if (size > n) {
		ext = new unsigned char[size - n];
		if (!ext) {
			error = ATOKERR_NO_MEMORY;
			return 0;
		}
		dCopyMemory(ext, src.ext, size - n);
	}
	return 1;
}

int CKugiriInfo::SetKugiriInfo(const tagKGRINF *info)
{
	kugiriPos = info->kugiriPos;
	yomiLen1 = info->yomiLen1;
	dStrCopy(yomi1, info->yomi1);
	hyokiLen1 = info->hyokiLen1;
	dCopyMemory(hinsi1, info->hinsi1, sizeof(hinsi1));
	yomiLen2 = info->yomiLen2;
	dStrCopy(yomi2, info->yomi2);
	hyokiLen2 = info->hyokiLen2;
	dCopyMemory(hinsi2, info->hinsi2, sizeof(hinsi2));
	size = info->yomiLen2 + info->yomiLen1 + KUGIRI_FIXED_SIZE;
	return 1;
}

int CKugiriInfo::GetKugiriInfo(tagKGRINF *info)
{
	info->kugiriPos = kugiriPos;
	info->yomiLen1 = yomiLen1;
	info->hyokiLen1 = hyokiLen1;
	info->yomiLen2 = yomiLen2;
	info->hyokiLen2 = hyokiLen2;
	dStrCopy(info->yomi1, yomi1);
	dStrCopy(info->yomi2, yomi2);
	dCopyMemory(info->hinsi1, hinsi1, sizeof(hinsi1));
	dCopyMemory(info->hinsi2, hinsi2, sizeof(hinsi2));
	return 1;
}

/* The data of the dictionary; pos: how many bytes they take. */
int CKugiriInfo::SetKugiriData(const unsigned char *data, unsigned short &pos)
{
	unsigned short n;

	if (data[0] & KUGIRI_SIZE_LONG) {
		n = data[1];
		size = n * 0x80 + (data[0] & 0x7F);
		pos = 2;
	} else {
		size = data[0] & 0x7F;
		pos = 1;
	}
	kugiriPos = data[pos++];
	yomiLen1 = data[pos++];
	dCopyMemory(yomi1, data + pos, yomiLen1);
	yomi1[yomiLen1] = 0;
	pos += yomiLen1;
	hyokiLen1 = data[pos++];
	dZeroMemory(hinsi1, sizeof(hinsi1));
	dCopyMemory(hinsi1 + HINSI_ANL_MASK, data + pos, HINSI_ANL_MASK_SIZE);
	pos += HINSI_ANL_MASK_SIZE;
	/* The second part, in the same way. */
	yomiLen2 = data[pos++];
	dCopyMemory(yomi2, data + pos, yomiLen2);
	yomi2[yomiLen2] = 0;
	pos += yomiLen2;
	hyokiLen2 = data[pos++];
	dZeroMemory(hinsi2, sizeof(hinsi2));
	dCopyMemory(hinsi2 + HINSI_ANL_MASK, data + pos, HINSI_ANL_MASK_SIZE);
	pos += HINSI_ANL_MASK_SIZE;
	n = yomiLen1 + yomiLen2 + KUGIRI_FIXED_SIZE;
	if (size > n) {
		ext = new unsigned char[size - n];
		if (!ext) {
			error = ATOKERR_NO_MEMORY;
			return 0;
		}
		dCopyMemory(ext, data + pos, size - n);
		pos += size - n;
	}
	return 1;
}

int CKugiriInfo::GetKugiriData(unsigned char *data, unsigned short &pos)
{
	unsigned short n;

	if (size < KUGIRI_SIZE_LONG) {
		data[0] = size;
		pos = 1;
	} else {
		data[0] = (size & 0x7F) | KUGIRI_SIZE_LONG;
		data[1] = size / 0x80;
		pos = 2;
	}
	data[pos] = kugiriPos;
	pos++;
	data[pos] = yomiLen1;
	pos++;
	dCopyMemory(data + pos, yomi1, yomiLen1);
	pos += yomiLen1;
	data[pos] = hyokiLen1;
	pos++;
	dCopyMemory(data + pos, hinsi1 + HINSI_ANL_MASK, HINSI_ANL_MASK_SIZE);
	pos += HINSI_ANL_MASK_SIZE;
	data[pos] = yomiLen2;
	pos++;
	dCopyMemory(data + pos, yomi2, yomiLen2);
	pos += yomiLen2;
	data[pos] = hyokiLen2;
	pos++;
	dCopyMemory(data + pos, hinsi2 + HINSI_ANL_MASK, HINSI_ANL_MASK_SIZE);
	pos += HINSI_ANL_MASK_SIZE;
	n = yomiLen1 + yomiLen2 + KUGIRI_FIXED_SIZE;
	if (size > n) {
		dCopyMemory(data + pos, ext, size - n);
		pos += size - n;
	}
	return 1;
}

/* Returns the size in the word, with the bytes that say it; 0 if there is no division. */
unsigned short CKugiriInfo::GetSize()
{
	unsigned short n = 0;

	if (size)
		n += size >= KUGIRI_SIZE_LONG ? size + 2 : size + 1;
	return n;
}
