/*
 * Strings of the characters 0 to 255, each drawn by a packet of its own that is prepared at the start.
 */

#include <stdio.h>
#include "std.h"
#include "stdLineStrip.h"
#include "stll.h"

#define MAX_PACKET_QWC 247u /* a character that needs more is cut */

typedef struct {
	/* 0x00 */ stllGifTag *packet;
	/* 0x04 */ int qwc;
	/* 0x08 */ int width16;
	/* 0x0C */ int height16;
	/* 0x10 */ int hasImage;
	/* 0x14 */ int leftSpace16;
	/* 0x18 */ int rightSpace16;
} Char; /* size = 0x1C */

static int colorR = 255;
static int colorG = 255;
static int colorB = 255;
static stllGifTag *charPackets = NULL; /* the packets of all the characters */
static stdCharGeometry *geometryTable = aGeometryTable_Bold;
static stdFontImage *font = &stBoldFont;

static int currentBuffer;
static int flipped;
static Char chars[STD_NUM_CHARS];
static void *offsetPacketMemory;
static stllOffsetPacket *offsetPackets[STLL_NUM_FRAME_BUFFERS];
static int numDrawn; /* offset packets used in this frame */

static int MakeCharPacket(void *packet, stdFontImage *font, stdCharGeometry *geometry);
static void DrawChars(int x16, int y16, const u_char *s);
static void DrawChar(int x16, int y16, u_char c);

void stdDrawChar__SetColor(int r, int g, int b)
{
	colorR = r;
	colorG = g;
	colorB = b;
}

void stdDrawChar__SetFont(int newFont)
{
	if (newFont == stdFontBold) {
		geometryTable = aGeometryTable_Bold;
		font = &stBoldFont;
	} else {
		geometryTable = aGeometryTable_Normal;
		font = &stNormalFont;
	}
}

void stdDrawChar__Init(void)
{
	stllGifTag *p;
	int total = 0;
	int i;

	numDrawn = 0;
	currentBuffer = 0;
	flipped = 1;

	for (i = 0; i < STD_NUM_CHARS; i++) {
		if (geometryTable[i].hasImage)
			total += MakeCharPacket(NULL, font, &geometryTable[i]);
	}
	printf("PacketDataQSize=%d\n", total);

	charPackets = _stdMalloc(total * 16);
	p = charPackets;
	if (p == NULL)
		printf("stdDrawChar__Init:CAN NOT ALLOC MEMORY\n");

	for (i = 0; i < STD_NUM_CHARS; i++) {
		if (geometryTable[i].hasImage) {
			int qwc = MakeCharPacket(p, font, &geometryTable[i]);

			stdLineStrip__MakeDmaTag(p, qwc);
			chars[i].packet = p;
			p += qwc;
			chars[i].qwc = qwc;
		}
		chars[i].hasImage = geometryTable[i].hasImage;
		chars[i].width16 = geometryTable[i].width;
		chars[i].height16 = geometryTable[i].height;
		chars[i].leftSpace16 = geometryTable[i].leftSpace;
		chars[i].rightSpace16 = geometryTable[i].rightSpace;
	}
	printf("stDrawChar: PACKET_QSIZE (minimum) = %d\n", p - charPackets);

	offsetPacketMemory = _stdMalloc(STLL_NUM_FRAME_BUFFERS * STD_MAX_CHARS_PER_FRAME * sizeof(stllOffsetPacket));
	offsetPackets[0] = offsetPacketMemory;
	offsetPackets[1] = offsetPackets[0] + STD_MAX_CHARS_PER_FRAME;
	stdLineStrip__InitXYOffsetPacket(&offsetPackets[0][0]);
	offsetPackets[1][0] = offsetPackets[0][0];
	for (i = 1; i < STD_MAX_CHARS_PER_FRAME; i++)
		offsetPackets[0][i] = offsetPackets[1][i] = offsetPackets[0][0];
}

void stdDrawChar__Terminate(void)
{
	if (charPackets) {
		_stdFree(charPackets);
		charPackets = NULL;
	}
	_stdFree(offsetPacketMemory);
}

void stdDrawChar__Flip(void)
{
	if (flipped == 0) {
		flipped = 1;
		numDrawn = 0;
		currentBuffer ^= 1;
	}
}

void stdDrawChar__DrawString(int x16, int y16, const char *s)
{
	if (s != NULL && numDrawn < STD_MAX_CHARS_PER_FRAME - 2) {
		x16 = (x16 >> 4) << 4;
		y16 = (y16 >> 4) << 4;
		flipped = 0;
		DrawChars(stllXOffset16 - x16, stllYOffset16 - y16, (const u_char *)s);

		/* Back to the offset of the screen */
		offsetPackets[currentBuffer][numDrawn].xyoffset.d.OFX = stllXOffset16;
		offsetPackets[currentBuffer][numDrawn].xyoffset.d.OFY = stllYOffset16;
		stllDma__AddRefGifData(&offsetPackets[currentBuffer][numDrawn], sizeof(stllOffsetPacket) / 16);
		numDrawn++;
	}
}

void stdDrawChar__GetCharInfo(int c, int *x16, int *y16, int *width16, int *height16, int *descent16)
{
	*width16 = chars[c].width16 + chars[c].leftSpace16 + chars[c].rightSpace16;
	*height16 = chars[c].height16;
	*descent16 = 0;
	*y16 = 0;
	*x16 = 0;
}

/* The rectangle of a string from the start of its base line. */
void stdDrawChar__GetTextRect(int *x16, int *y16, int *width16, int *height16, const char *s)
{
	*x16 = 0;
	*height16 = 0;
	*width16 = 0;
	if (s != NULL) {
		while (*s != '\0') {
			int c = *(const u_char *)s++;

			*width16 += chars[c].width16 + chars[c].leftSpace16 + chars[c].rightSpace16;
			if (*height16 < chars[c].height16)
				*height16 = chars[c].height16;
		}
	}
	*y16 = -*height16;
}

/* Builds the packet of a character, or counts its quadwords when packet is NULL. Each line of the image is a strip
 * with a point where the level changes. */
static int MakeCharPacket(void *packet, stdFontImage *font, stdCharGeometry *geometry)
{
	stdPixel *image = &font->image[(geometry->y >> 4) * font->width + (geometry->x >> 4)];
	int qwc;
	int x, y;

	qwc = stdLineStrip__Start(STD_LINE_STRIP_POINTER(packet));
	for (y = 0; y < geometry->height >> 4; y++) {
		stdPixel pixel;
		int lastPoint = 0;

		pixel = *image++;
		qwc +=
		    stdLineStrip__Begin(STD_LINE_STRIP_POINTER(packet), colorR, colorG, colorB, pixel.level >> 1, 0, y);
		for (x = 1; x < geometry->width >> 4; x++) {
			if (pixel.level != image->level) {
				lastPoint = x;
				qwc += stdLineStrip__LineTo(STD_LINE_STRIP_POINTER(packet), colorR, colorG, colorB,
				    pixel.level >> 1, x, y);
				pixel = *image;
			}
			image++;
		}
		if (qwc >= MAX_PACKET_QWC)
			return qwc + stdLineStrip__Stop(STD_LINE_STRIP_POINTER(packet), qwc);
		if (lastPoint != geometry->width >> 4) /* redundant as written */
			qwc += stdLineStrip__LineTo(STD_LINE_STRIP_POINTER(packet), colorR, colorG, colorB,
			    pixel.level >> 1, x, y);
		if (y < (geometry->height >> 4) - 1) {
			qwc += stdLineStrip__End(STD_LINE_STRIP_POINTER(packet), y);
			image += font->width - (geometry->width >> 4);
		}
	}
	qwc += stdLineStrip__Stop(STD_LINE_STRIP_POINTER(packet), qwc);
	printf("QSize=%d\n", qwc);

	return qwc;
}

static void DrawChars(int x16, int y16, const u_char *s)
{
	while (*s != '\0') {
		u_char c = *s;

		if (chars[c].height16 != 0)
			DrawChar(x16, y16, c);
		x16 -= chars[c].width16 + chars[c].leftSpace16 + chars[c].rightSpace16;
		s++;
	}
}

static void DrawChar(int x16, int y16, u_char c)
{
	if (numDrawn < STD_MAX_CHARS_PER_FRAME - 1) {
		offsetPackets[currentBuffer][numDrawn].xyoffset.d.OFX = x16;
		offsetPackets[currentBuffer][numDrawn].xyoffset.d.OFY = y16;
		stllDma__AddRefGifData(&offsetPackets[currentBuffer][numDrawn], sizeof(stllOffsetPacket) / 16);
		stllDma__AddRefGifData(chars[c].packet, chars[c].qwc);
		numDrawn++;
	}
}
