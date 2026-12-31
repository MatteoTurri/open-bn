/*
 * GIF tags and the packets that start with them.
 */

#include <stdarg.h>
#include <stdio.h>
#include <linux/ps2/ee.h>
#include "stll.h"

typedef union {
	struct {
		unsigned long long NLOOP : 15;
		unsigned long long EOP : 1;
		unsigned long long pad0 : 16;
		unsigned long long id : 14;
		unsigned long long PRE : 1;
		unsigned long long PRIM : 11;
		unsigned long long FLG : 2;
		unsigned long long NREGS : 4;
		unsigned long long registers;
	} field;
	u_int word[4];
	unsigned long long dword[2];
} GifTag; /* size = 0x10 */

static int GetNumRegisters(GifTag *tag);
static void SetNumRegisters(GifTag *tag, int nregs);
static void ClearTag(GifTag *tag);
static GifTag *AddRegister(GifTag *tag, int reg);
static GifTag *SetEndOfPacket(GifTag *tag);
static GifTag *SetFormat(GifTag *tag, int flg);
static GifTag *SetNumLoops(GifTag *tag, int nloop);

void stllGif__MakeGifTag(void *tag, int nloop, int eop, int pre, unsigned long long prim, u_int flg, int nregs, ...)
{
	va_list ap;
	int i;
	unsigned long long *p = tag;

	p[1] = 0;
	va_start(ap, nregs);
	p[0] = nloop | (eop << 15) | ((unsigned long long)pre << 46) | (prim << 47) | ((unsigned long long)flg << 58)
	    | ((unsigned long long)nregs << 60);

	for (i = 0; i < nregs; i++)
		p[1] |= (unsigned long long)va_arg(ap, u_int) << (i * 4);
	va_end(ap);
}

void stllGif__MakeGifPacketHeader_PACKED_AD(void *tag, int nloop)
{
	ClearTag(tag);
	SetFormat(tag, PS2_GIFTAG_FLG_PACKED);
	SetEndOfPacket(tag);
	AddRegister(tag, PS2_GIFTAG_REGS_AD);
	SetNumLoops(tag, nloop);
}

void stllGif__MakeGifPacketHeader_IMAGE(void *tag, int nloop)
{
	ClearTag(tag);
	SetFormat(tag, PS2_GIFTAG_FLG_IMAGE);
	SetEndOfPacket(tag);
	SetNumLoops(tag, nloop);
}

void stllGif__MakeGifPacket_PACKED_AD(void *packet, int num, ...)
{
	va_list ap;
	u_int *data;
	int i;

	ClearTag(packet);
	SetFormat(packet, PS2_GIFTAG_FLG_PACKED);
	SetEndOfPacket(packet);
	AddRegister(packet, PS2_GIFTAG_REGS_AD);
	SetNumLoops(packet, num);

	data = (u_int *)packet + 4;
	va_start(ap, num);
	for (i = 0; i < num; i++) {
		int reg = va_arg(ap, int);

		STLL_SELECT_CONTEXT(reg);
		data[2] = reg;
		*(unsigned long long *)data = va_arg(ap, unsigned long long);
		data[3] = 0;
		data += 4;
	}
	va_end(ap);
}

void stllGif__MakeGifPacketHeader_REGLIST(void *tag, int num, ...)
{
	va_list ap;
	int i;

	ClearTag(tag);
	SetFormat(tag, PS2_GIFTAG_FLG_REGLIST);
	SetEndOfPacket(tag);
	SetNumLoops(tag, 1);

	va_start(ap, num);
	for (i = 0; i < num; i++) {
		int reg = va_arg(ap, int);

		STLL_SELECT_CONTEXT(reg);
		AddRegister(tag, reg);
	}
	va_end(ap);
}

void stllGif__MakeGifPacket_REGLIST(void *packet, int num, ...)
{
	va_list ap;
	unsigned long long *data;
	int i;

	ClearTag(packet);
	SetFormat(packet, PS2_GIFTAG_FLG_REGLIST);
	SetEndOfPacket(packet);
	SetNumLoops(packet, 1);

	data = (unsigned long long *)packet + 2;
	va_start(ap, num);
	for (i = 0; i < num; i++) {
		int reg = va_arg(ap, int);

		STLL_SELECT_CONTEXT(reg);
		AddRegister(packet, reg);
		*data++ = va_arg(ap, unsigned long long);
	}
	va_end(ap);
}

void stllGif__PrintGifPacket_PACKED(void *packet)
{
	GifTag *tag = packet;
	u_int *data = (u_int *)(tag + 1);
	int i;

	printf("NLOOP=%d, EOP=%d, pad0=%d, id=%d, PRE=%d, PRIM=%d, FLG=%d, NREGS=%d, registers=0x%8.8x %8.8x\n",
	    (int)tag->field.NLOOP, (int)tag->field.EOP, (int)tag->field.pad0, (int)tag->field.id, (int)tag->field.PRE,
	    (int)tag->field.PRIM, (int)tag->field.FLG, (int)tag->field.NREGS, (int)(tag->field.registers >> 32),
	    (int)tag->field.registers);
	for (i = 0; i < (int)tag->field.NREGS * (int)tag->field.NLOOP; i++) {
		printf("%2d: 0x%8.8x 0x%8.8x 0x%8.8x 0x%8.8x\n", i, data[3], data[2], data[1], data[0]);
		data += 4;
	}
}

void stllGif__PrintGifPacket_REGLIST(void *packet)
{
	GifTag *tag = packet;
	u_int *data = (u_int *)(tag + 1);
	int i;

	printf("NLOOP=%d, EOP=%d, pad0=%d, id=%d, PRE=%d, PRIM=%d, FLG=%d, NREGS=%d, registers=0x%8.8x %8.8x\n",
	    (int)tag->field.NLOOP, (int)tag->field.EOP, (int)tag->field.pad0, (int)tag->field.id, (int)tag->field.PRE,
	    (int)tag->field.PRIM, (int)tag->field.FLG, (int)tag->field.NREGS, (int)(tag->field.registers >> 32),
	    (int)tag->field.registers);
	for (i = 0; i < (int)tag->field.NREGS; i++) {
		printf("%2d: 0x%8.8x 0x%8.8x\n", i, data[1], data[0]);
		data += 2;
	}
}

static int GetNumRegisters(GifTag *tag)
{
	return tag->word[1] >> 28;
}

static void SetNumRegisters(GifTag *tag, int nregs)
{
	tag->word[1] = (tag->word[1] & 0x0FFFFFFF) | (nregs << 28);
}

static void ClearTag(GifTag *tag)
{
	tag->dword[1] = 0;
	tag->word[1] = 0;
	tag->word[0] = 0;
}

static GifTag *AddRegister(GifTag *tag, int reg)
{
	int nregs = GetNumRegisters(tag);

	STLL_SELECT_CONTEXT(reg);
	tag->dword[1] |= (unsigned long long)(u_int)reg << (nregs * 4);
	SetNumRegisters(tag, nregs + 1);

	return tag;
}

static GifTag *SetEndOfPacket(GifTag *tag)
{
	tag->word[0] |= 0x8000;

	return tag;
}

static GifTag *SetFormat(GifTag *tag, int flg)
{
	tag->word[1] = (tag->word[1] & 0xF3FFFFFF) | (flg << 26);

	return tag;
}

static GifTag *SetNumLoops(GifTag *tag, int nloop)
{
	tag->word[0] = (tag->word[0] & ~0x7FFF) | nloop;

	return tag;
}
