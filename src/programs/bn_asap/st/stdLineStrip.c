/*
 * Packets of runs of pixels drawn as horizontal lines.
 */

#include "programs/bn_asap/fw/fw.h"
#include "std.h"
#include "stdLineStrip.h"
#include "stll.h"

/* The start of a packet; the points follow. */
typedef struct {
	/* 0x00 */ stllGifTag tag;
	/* 0x10 */ stllAD_TEST test;
	/* 0x20 */ stllAD_CLAMP clamp;
	/* 0x30 */ stllAD_ALPHA alpha;
	/* 0x40 */ stllAD_PABE pabe;
	/* 0x50 */ stllAD_PRIM prim;
} LineStripHeader; /* size = 0x60 */

/* Color and position of a point given in screen pixels; the middle of the screen is at the middle of the GS space. */
#define PUT_POINT(vertex, r, g, b, a, x, y) \
	{ \
		int left, top, px, py; \
 \
		stllGs__RegisterAddrAndParameters(&((stllVertex *)(vertex))->color, PS2_GS_RGBAQ, stllGsP_R, r, \
		    stllGsP_G, g, stllGsP_B, b, stllGsP_A, a, stllGsEnd); \
		left = FW_GS_ORIGIN - (stllScreenWidth >> 1); \
		top = FW_GS_ORIGIN - (stllScreenHeight >> 1); \
		px = x; \
		py = y; \
		stllGs__RegisterAddrAndParameters(&((stllVertex *)(vertex))->position, PS2_GS_XYZ2, stllGsP_X, \
		    (px + left) * 16, stllGsP_Y, (py + top) * 16, stllGsEnd); \
	}

static LineStripHeader *start; /* of the packet being built */

int stdLineStrip__Start(void **p)
{
	int qwc = 0;

	if (p) {
		start = *p;
		STLL_SET_TEST(&start->test);
		STLL_SET_CLAMP(&start->clamp);
		STLL_SET_ALPHA(&start->alpha);
		STLL_SET_PABE(&start->pabe);
	}
	qwc += 5; /* the tag too */
	if (p)
		STLL_SET_PRIM(&start->prim, PS2_GS_PRIM_PRIM_LINESTRIP, PS2_GS_PRIM_IIP_FLAT, PS2_GS_PRIM_ABE_ON,
		    PS2_GS_PRIM_FIX_FIXDDA);
	qwc++;
	if (p)
		*p = (u_char *)*p + qwc * 16;

	return qwc;
}

int stdLineStrip__Begin(void **p, int r, int g, int b, int a, int x, int y)
{
	int qwc = 0;

	if (p)
		PUT_POINT(*p, r, g, b, a, x, y);
	qwc += 2;
	if (p)
		*p = (u_char *)*p + qwc * 16;

	return qwc;
}

int stdLineStrip__LineTo(void **p, int r, int g, int b, int a, int x, int y)
{
	int qwc = 0;

	if (p)
		PUT_POINT(*p, r, g, b, a, x, y);
	qwc += 2;
	if (p)
		*p = (u_char *)*p + qwc * 16;

	return qwc;
}

/* Goes to the start of the next line, transparent. */
int stdLineStrip__End(void **p, int y)
{
	int qwc = 0;

	if (p)
		PUT_POINT(*p, 0, 0, 0, 0, 0, y + 1);
	qwc += 2;
	if (p)
		*p = (u_char *)*p + qwc * 16;

	return qwc;
}

int stdLineStrip__Stop(void **p, int qwc)
{
	if (p)
		stllGif__MakeGifPacketHeader_PACKED_AD(start, qwc - 1);

	return 0;
}

void stdLineStrip__MakeDmaTag(void *packet, int qwc)
{}

void stdLineStrip__InitXYOffsetPacket(void *packet)
{
	stllOffsetPacket *offsetPacket = packet;

	stllGif__MakeGifPacketHeader_PACKED_AD(&offsetPacket->tag, 1);
	stllGs__RegisterAddrAndParameters(&offsetPacket->xyoffset, stllGsXYOFFSET, stllGsP_OFX, 0, stllGsP_OFY, 0,
	    stllGsEnd);
}
