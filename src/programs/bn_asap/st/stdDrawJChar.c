/*
 * Strings of characters of the Japanese font.
 *
 * The packet of every character of the font is built at the start; a string is a chain of references to them, each
 * after a reference to a packet that sets the drawing offset.
 */

#include <stdio.h>
#include "std.h"
#include "stdDrawJChar.h"
#include "stdLineStrip.h"
#include "stll.h"

#define NUM_JCHARS (94 * STD_JIS_ROW_SIZE)

#define SJIS_DAKUTEN 0xDE
#define SJIS_HANDAKUTEN 0xDF

#define FORMAT_4BPP 0 /* the format of a font */
#define NO_CHAR (-2) /* the index for a byte without a character */

/* The font data: a header, then a table with the offsets of the images, then the images. */
typedef struct {
	/* 0x00 */ char magic[4]; /* "FBJ2" */
	/* 0x04 */ u_char reserved_04[5]; /* unused, but part of the layout */
	/* 0x09 */ u_char format; /* FORMAT_* */
	/* 0x0A */ u_char reserved_0A[2]; /* unused, but part of the layout */
	/* 0x0C */ int tableOffset; /* of the JFontTable */
} JFontHeader; /* size = 0x10 */

typedef struct {
	/* 0x00 */ int numChars;
	/* 0x04 */ int size; /* bytes of the table and of the images */
	/* 0x08 */ int offsets[1]; /* from the start of the table, numChars of them */
} JFontTable;

typedef struct {
	/* 0x00 */ stllGifTag *packet;
	/* 0x04 */ int qwc;
	/* 0x08 */ int width16;
	/* 0x0C */ int height16;
	/* 0x10 */ int exists;
	/* 0x14 */ int leftSpace16;
	/* 0x18 */ int rightSpace16;
} JChar; /* size = 0x1C */

/* A color of the font. */
typedef struct {
	/* 0x00 */ int coverage;
	/* 0x04 */ int shade;
} JPixel; /* size = 0x8 */

static int charWidth = 24; /* pixels, and height */
static int border = 1;     /* pixels, on every side of a character */
static int halfWidthBase = 8366; /* index of the first of the one byte characters */
static int flipped = 1;
static stllGifTag *charPackets = NULL; /* the packets of all the characters */

/* The shade and the coverage of the 16 values of a pixel; the pixels are drawn with the coverage only. */
/* clang-format off */
static u_char shadeTable[16] = {
	0x00, 0x19, 0x33, 0x4C, 0x66, 0x33, 0x4C, 0x66, 0x80, 0x4C, 0x66, 0x80, 0x66, 0x80, 0x80, 0x80,
};
static u_char coverageTable[16] = {
	0x00, 0x00, 0x00, 0x00, 0x00, 0x33, 0x33, 0x33, 0x33, 0x66, 0x66, 0x66, 0x99, 0x99, 0xCC, 0xFF,
};
/* clang-format on */

static int *indexes = NULL; /* of the string being drawn */
static int maxIndexes = 0;

/* The indexes, from halfWidthBase, of the characters of one byte, and of the ones that a dakuten or a handakuten
 * follows; -1 when there is none. A row for each high digit of the byte. */
/* clang-format off */
static int oneByteTable[256] = {
	   -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
	   -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
	   -1, 0x000, 0x001, 0x002, 0x003, 0x004, 0x005, 0x006, 0x007, 0x008, 0x009, 0x00A, 0x00B, 0x00C, 0x00D, 0x00E,
	0x00F, 0x010, 0x011, 0x012, 0x013, 0x014, 0x015, 0x016, 0x017, 0x018, 0x019, 0x01A, 0x01B, 0x01C, 0x01D, 0x01E,
	0x01F, 0x020, 0x021, 0x022, 0x023, 0x024, 0x025, 0x026, 0x027, 0x028, 0x029, 0x02A, 0x02B, 0x02C, 0x02D, 0x02E,
	0x02F, 0x030, 0x031, 0x032, 0x033, 0x034, 0x035, 0x036, 0x037, 0x038, 0x039, 0x03A, 0x03B, 0x03C, 0x03D, 0x03E,
	0x03F, 0x040, 0x041, 0x042, 0x043, 0x044, 0x045, 0x046, 0x047, 0x048, 0x049, 0x04A, 0x04B, 0x04C, 0x04D, 0x04E,
	0x04F, 0x050, 0x051, 0x052, 0x053, 0x054, 0x055, 0x056, 0x057, 0x058, 0x059, 0x05A, 0x05B, 0x05C, 0x05D,    -1,
	   -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
	   -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
	   -1, 0x0BE, 0x0F1, 0x0F2, 0x0BD, 0x0C1, 0x1C9, 0x178, 0x17A, 0x17C, 0x17E, 0x180, 0x1BA, 0x1BC, 0x1BE, 0x19A,
	0x0D7, 0x179, 0x17B, 0x17D, 0x17F, 0x181, 0x182, 0x184, 0x186, 0x188, 0x18A, 0x18C, 0x18E, 0x190, 0x192, 0x194,
	0x196, 0x198, 0x19B, 0x19D, 0x19F, 0x1A1, 0x1A2, 0x1A3, 0x1A4, 0x1A5, 0x1A6, 0x1A9, 0x1AC, 0x1AF, 0x1B2, 0x1B5,
	0x1B6, 0x1B7, 0x1B8, 0x1B9, 0x1BB, 0x1BD, 0x1BF, 0x1C0, 0x1C1, 0x1C2, 0x1C3, 0x1C4, 0x1C6, 0x1CA, 0x0C6, 0x0C7,
	   -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
	   -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
};
static int dakutenTable[256] = {
	   -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
	   -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
	   -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
	   -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
	   -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
	   -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
	   -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
	   -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
	   -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
	   -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
	   -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
	   -1,    -1,    -1, 0x1CB,    -1,    -1, 0x183, 0x185, 0x187, 0x189, 0x18B, 0x18D, 0x18F, 0x191, 0x193, 0x195,
	0x197, 0x199, 0x19C, 0x19E, 0x1A0,    -1,    -1,    -1,    -1,    -1, 0x1A7, 0x1AA, 0x1AD, 0x1B0, 0x1B3,    -1,
	   -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
	   -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
	   -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
};
static int handakutenTable[256] = {
	   -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
	   -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
	   -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
	   -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
	   -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
	   -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
	   -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
	   -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
	   -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
	   -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
	   -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
	   -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
	   -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1, 0x1A8, 0x1AB, 0x1AE, 0x1B1, 0x1B4,    -1,
	   -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
	   -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
	   -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
};
/* clang-format on */

static int currentBuffer;
static JChar jChars[NUM_JCHARS];
static void *offsetPacketMemory;
static stllOffsetPacket *offsetPackets[STLL_NUM_FRAME_BUFFERS];
static int numDrawn; /* offset packets used in this frame */

static int MakeCharPacket(void *packet, u_char *image, int width, int border);
static void DrawChars(int x16, int y16, u_char *s);
static void DrawChar(int x16, int y16, int index);
static int SjisToIndex(int sjis, int *part);
static int SjisToJis(int sjis);
static int *StringToIndexes(u_char *s, int *numTwoBytes, int *numOneByte);

void stdDrawJChar__Init(void)
{
	JFontHeader *font = (JFontHeader *)stdFontDataJ;
	JFontTable *table;
	int *offsets;
	stllGifTag *p;
	int total = 0;
	int i;

	numDrawn = 0;
	currentBuffer = 0;
	flipped = 1;

	table = (JFontTable *)((u_char *)font + font->tableOffset);
	offsets = table->offsets;
	for (i = 0; i < table->numChars; i++) {
		if (font->format == FORMAT_4BPP)
			total += MakeCharPacket(NULL, (u_char *)table + offsets[i], charWidth, border);
	}
	printf("PacketDataQSize=%d\n", total);

	charPackets = _stdMalloc(total * 16);
	p = charPackets;
	if (p == NULL)
		printf("stdDrawJChar__Init:CAN NOT ALLOC MEMORY\n");

	for (i = 0; i < table->numChars; i++) {
		if (font->format == FORMAT_4BPP) {
			int qwc = MakeCharPacket(p, (u_char *)table + offsets[i], charWidth, border);

			jChars[i].exists = 0;
			stdLineStrip__MakeDmaTag(p, qwc);
			jChars[i].qwc = qwc;
			jChars[i].packet = p;
			p += qwc;
			jChars[i].exists = 1;
			jChars[i].width16 = (charWidth + border * 2) * 16;
			jChars[i].height16 = (charWidth + border * 2) * 16;
			jChars[i].leftSpace16 = 0;
			jChars[i].rightSpace16 = 0;
		}
	}
	printf("stDrawChar(KANJI): PACKET_QSIZE (minimum) = %d\n", p - charPackets);

	for (; i < sizeof(jChars) / sizeof(jChars[0]); i++)
		jChars[i].exists = 0;

	offsetPacketMemory = _stdMalloc(STLL_NUM_FRAME_BUFFERS * STD_MAX_CHARS_PER_FRAME * sizeof(stllOffsetPacket));
	offsetPackets[0] = offsetPacketMemory;
	offsetPackets[1] = offsetPackets[0] + STD_MAX_CHARS_PER_FRAME;
	stdLineStrip__InitXYOffsetPacket(&offsetPackets[0][0]);
	offsetPackets[1][0] = offsetPackets[0][0];
	for (i = 1; i < STD_MAX_CHARS_PER_FRAME; i++)
		offsetPackets[0][i] = offsetPackets[1][i] = offsetPackets[0][0];
}

void stdDrawJChar__Terminate(void)
{
	if (charPackets) {
		_stdFree(charPackets);
		charPackets = NULL;
	}
	_stdFree(offsetPacketMemory);
}

void stdDrawJChar__Flip(void)
{
	if (flipped == 0) {
		flipped = 1;
		numDrawn = 0;
		currentBuffer ^= 1;
	}
}

void stdDrawJChar__DrawString(int x16, int y16, char *s)
{
	if (numDrawn < STD_MAX_CHARS_PER_FRAME - 2) {
		x16 = (x16 >> 4) << 4;
		y16 = (y16 >> 4) << 4;
		flipped = 0;
		DrawChars(stllXOffset16 - x16, stllYOffset16 - y16, (u_char *)s);

		/* Back to the offset of the screen */
		offsetPackets[currentBuffer][numDrawn].xyoffset.d.OFX = stllXOffset16;
		offsetPackets[currentBuffer][numDrawn].xyoffset.d.OFY = stllYOffset16;
		stllDma__AddRefGifData(&offsetPackets[currentBuffer][numDrawn], sizeof(stllOffsetPacket) / 16);
		numDrawn++;
	}
}

/* All the characters have the same size. */
void stdDrawJChar__GetCharInfo(int code, int *width16, int *height16)
{
	*width16 = jChars[1].width16 + jChars[1].leftSpace16 + jChars[1].rightSpace16;
	*height16 = jChars[1].height16;
}

/* Builds the packet of a character, or counts its quadwords when packet is NULL. Each line of the image is a strip
 * with a point where the color changes. */
static int MakeCharPacket(void *packet, u_char *image, int width, int border)
{
	int size = width + border * 2;
	int qwc;
	int x, y;

	qwc = stdLineStrip__Start(STD_LINE_STRIP_POINTER(packet));
	for (y = 0; y < size; y++) {
		JPixel color;
		int pixel;
		int lastPoint = 0;

		pixel = *image >> 4;
		color.coverage = coverageTable[pixel];
		color.shade = shadeTable[pixel];
		qwc += stdLineStrip__Begin(STD_LINE_STRIP_POINTER(packet), 255, 255, 255, color.coverage >> 1, 0, y);
		for (x = 1; x < size; x++) {
			JPixel newColor;

			if (x & 1)
				pixel = *image++ & 0xF;
			else
				pixel = *image >> 4;
			newColor.coverage = coverageTable[pixel];
			newColor.shade = shadeTable[pixel];
			if (color.coverage != newColor.coverage || color.shade != newColor.shade) {
				qwc += stdLineStrip__LineTo(STD_LINE_STRIP_POINTER(packet), 255, 255, 255,
				    color.coverage >> 1, x, y);
				color = newColor;
				lastPoint = x;
			}
		}
		if (lastPoint != size) /* redundant as written */
			qwc += stdLineStrip__LineTo(STD_LINE_STRIP_POINTER(packet), 255, 255, 255, color.coverage >> 1,
			    x, y);
		if (y < size - 1)
			qwc += stdLineStrip__End(STD_LINE_STRIP_POINTER(packet), y);
	}

	/* NOTE: bug: counting writes a tag too, over the one of the last packet built, a character of stdDrawChar. */
	return qwc + stdLineStrip__Stop(&packet, qwc);
}

static void DrawChars(int x16, int y16, u_char *s)
{
	int numTwoBytes, numOneByte;
	int *stringIndexes;
	int num;
	int i;

	stringIndexes = StringToIndexes(s, &numTwoBytes, &numOneByte);
	num = numTwoBytes + numOneByte;
	for (i = 0; i < num; i++) {
		int index = stringIndexes[i]; /* not checked: STD_INVALID_CHAR and NO_CHAR read before the table */

		if (jChars[index].exists) {
			DrawChar(x16, y16, index);
			x16 -= jChars[index].width16 + jChars[index].leftSpace16 + jChars[index].rightSpace16;
		}
	}
}

static void DrawChar(int x16, int y16, int index)
{
	if (numDrawn < STD_MAX_CHARS_PER_FRAME - 1) {
		offsetPackets[currentBuffer][numDrawn].xyoffset.d.OFX = x16;
		offsetPackets[currentBuffer][numDrawn].xyoffset.d.OFY = y16;
		stllDma__AddRefGifData(&offsetPackets[currentBuffer][numDrawn], sizeof(stllOffsetPacket) / 16);
		stllDma__AddRefGifData(jChars[index].packet, jChars[index].qwc);
		numDrawn++;
	}
}

/* Gives the part of JIS X 0208 (stdJis*) too. */
static int SjisToIndex(int sjis, int *part)
{
	int code = SjisToJis(sjis);
	int row, column;

	if (code == -1) {
		*part = stdJisInvalid;
		return STD_INVALID_CHAR;
	}
	if (code >= 0x2121) { /* redundant as written */
		row = ((code >> 8) - 0x21) * STD_JIS_ROW_SIZE;
		column = (code & 0xFF) - 0x21;
		code = row + column;
		if (code < STD_JIS_FIRST_KANJI_ROW * STD_JIS_ROW_SIZE)
			*part = stdJisSymbols;
		else if (code < STD_JIS_FIRST_LEVEL2_ROW * STD_JIS_ROW_SIZE)
			*part = stdJisLevel1;
		else
			*part = stdJisLevel2;
	}

	return code;
}

/* Returns -1 for a code that is not valid. */
static int SjisToJis(int sjis)
{
	int high = sjis >> 8;
	int low = sjis & 0xFF;

	if (high >= 0x81 && high <= 0x9F)
		high -= 0x81;
	else if (high >= 0xE0 && high <= 0xEF)
		high -= 0xC1;
	else
		return -1;

	high *= 2;
	if (low >= 0x40 && low <= 0x7E) {
		low -= 0x40;
	} else if (low >= 0x80 && low <= 0x9E) {
		low -= 0x41;
	} else if (low >= 0x9F && low <= 0xFC) {
		low -= 0x9F;
		high++;
	} else {
		return -1;
	}

	return ((high + 1) << 8) + low + 0x2021;
}

/* Returns the indexes of the characters of a string, valid until the next call. */
static int *StringToIndexes(u_char *s, int *numTwoBytes, int *numOneByte)
{
	u_char *p;
	int num = 0;
	int i;

	for (p = s; *p != '\0'; num++) {
		if (STD_IS_SJIS_LEAD(*p))
			p += 2;
		else if (dakutenTable[*p] >= 0 && p[1] == SJIS_DAKUTEN)
			p += 2;
		else if (handakutenTable[*p] >= 0 && p[1] == SJIS_HANDAKUTEN)
			p += 2;
		else
			p++;
	}
	if (num > maxIndexes) {
		if (indexes)
			_stdFree(indexes);
		indexes = STD_MALLOC(num * sizeof(int));
		if (indexes == NULL)
			printf("==== CAN NOT ALLOC MEMORY! (%d) ====\n", num * sizeof(int));
		maxIndexes = num;
	}

	*numOneByte = 0;
	*numTwoBytes = 0;
	for (i = 0, p = s; *p != '\0'; i++) {
		if (STD_IS_SJIS_LEAD(*p)) {
			int part; /* not needed here */

			indexes[i] = SjisToIndex((p[0] << 8) | p[1], &part);
			p += 2;
			(*numTwoBytes)++;
		} else {
			int index;

			(*numOneByte)++;
			if ((index = dakutenTable[*p]) >= 0 && p[1] == SJIS_DAKUTEN) {
				p += 2;
				indexes[i] = halfWidthBase + index;
			} else if ((index = handakutenTable[*p]) >= 0 && p[1] == SJIS_HANDAKUTEN) {
				p += 2;
				indexes[i] = halfWidthBase + index;
			} else {
				index = oneByteTable[*p++];
				if (index >= 0)
					indexes[i] = halfWidthBase + index;
				else
					indexes[i] = NO_CHAR;
			}
		}
	}

	return indexes;
}
