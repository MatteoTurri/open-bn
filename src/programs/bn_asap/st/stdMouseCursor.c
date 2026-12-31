/*
 * The mouse cursor: its shapes, and the types that show one of them or an animation.
 */

#include <stdio.h>
#include "std.h"
#include "stdLineStrip.h"
#include "stdMouseCursor.h"
#include "stll.h"

#define MAX_FRAMES 10
#define NUM_OFFSET_PACKETS 2 /* one before the shape, one after it */

/* A rectangle of the image of the cursors. */
typedef struct {
	/* 0x00 */ int left16;
	/* 0x04 */ int top16;
	/* 0x08 */ int right16;
	/* 0x0C */ int bottom16;
	/* 0x10 */ int hotSpotX16;
	/* 0x14 */ int hotSpotY16;
	/* 0x18 */ int qwc;
	/* 0x1C */ stllGifTag *packet;
} CursorShape; /* size = 0x20 */

typedef struct {
	/* 0x00 */ int numFrames;
	/* 0x04 */ int frames[MAX_FRAMES]; /* indexes in shapes */
	/* 0x2C */ int interval; /* frames of the screen for each, less one */
} CursorType; /* size = 0x30 */

struct stdMouseCursor {
	/* 0x00 */ int type; /* stdCursor* */
	/* 0x04 */ int timer; /* frames of the screen since the last change */
	/* 0x08 */ int frame; /* of the animation */
	/* 0x0C */ int reserved_0C; /* unused, but part of the layout */
	/* 0x10 */ int shape; /* index in shapes */
	/* 0x14 */ int previousShape;
	/* 0x18 */ int reserved_18[2]; /* unused, but part of the layout */
	/* 0x20 */ void *packetMemory;
	/* 0x24 */ stllOffsetPacket *packets[STLL_NUM_FRAME_BUFFERS]; /* for each frame buffer, NUM_OFFSET_PACKETS */
	/* 0x2C */ int reserved_2C; /* unused, but part of the layout */
}; /* size = 0x30 */

/* The answers of stdMouseCursor__GetInfo; nothing sets them. */
static int infoA = 0;
static int infoB = 0;
static int infoC = 0;
static int infoD = 0;

static CursorShape shapes[] = {
	{ 0, 0, 256, 256, 16, 16 }, /* 0: arrow */
	{ 256, 0, 512, 256, 16, 16 }, /* 1: arrow with a cross */
	{ 512, 0, 768, 256, 16, 16 }, /* 2: arrow with a small arrow */
	{ 768, 0, 1024, 256, 16, 16 }, /* 3: arrow with a menu */
	{ 1024, 0, 1280, 256, 128, 128 }, /* 4 to 11: a watch, the hand turns */
	{ 1280, 0, 1536, 256, 128, 128 },
	{ 1536, 0, 1792, 256, 128, 128 },
	{ 1792, 0, 2048, 256, 128, 128 },
	{ 2048, 0, 2304, 256, 128, 128 },
	{ 2304, 0, 2560, 256, 128, 128 },
	{ 2560, 0, 2816, 256, 128, 128 },
	{ 2816, 0, 3072, 256, 128, 128 },
	{ 3072, 0, 3328, 256, 96, 96 }, /* 12: magnifying glass */
	{ 3328, 0, 3584, 256, 128, 128 }, /* 13: to move a vertical edge */
	{ 3584, 0, 3840, 256, 128, 128 }, /* 14: to the left only */
	{ 3840, 0, 4096, 256, 128, 128 }, /* 15: to the right only */
	{ 0, 256, 256, 512, 128, 128 }, /* 16: to move a horizontal edge */
	{ 256, 256, 512, 512, 128, 128 }, /* 17: up only */
	{ 512, 256, 768, 512, 128, 128 }, /* 18: down only */
	{ 768, 256, 1024, 512, 128, 144 }, /* 19: open hand */
	{ 1024, 256, 1280, 512, 128, 144 }, /* 20: closed hand */
	{ 1280, 256, 1536, 512, 112, 16 }, /* 21: hand that points up */
	{ 1536, 256, 1792, 512, 16, 96 }, /* 22: hand that points left */
	{ 1792, 256, 2048, 512, 16, 224 }, /* 23: dropper */
};

/* Indexed by stdCursor*. */
static CursorType types[] = {
	{ 1, { 0 }, 0 },
	{ 8, { 4, 5, 6, 7, 8, 9, 10, 11 }, 10 },
	{ 1, { 21 }, 0 },
	{ 1, { 22 }, 0 },
	{ 2, { 19, 20 }, 10 },
};

static stllGifTag *shapePackets = NULL;

static int currentBuffer;

static int MakeShapePacket(void *packet, stdPixel *image, int imageWidth, CursorShape *shape);
static void SetShape(stdMouseCursor *cursor, u_int shape);

void stdMouseCursor__GetInfo(int *a, int *b, int *c, int *d)
{
	*a = infoA;
	*b = infoB;
	*c = infoC;
	*d = infoD;
}

void stdMouseCursor__Init(void)
{
	stllGifTag *p;
	int total = 0;
	int i;

	for (i = 0; i < sizeof(shapes) / sizeof(shapes[0]); i++)
		total += MakeShapePacket(NULL, stMouseCursorImage.image, stMouseCursorImage.width, &shapes[i]);

	shapePackets = _stdMalloc(total * 16);
	p = shapePackets;
	printf("PacketDataQSize=%d\n", total);
	if (p == NULL)
		printf("stdMouseCursor__Init:CAN NOT ALLOC MEMORY\n");

	for (i = 0; i < sizeof(shapes) / sizeof(shapes[0]); i++) {
		int qwc = MakeShapePacket(p, stMouseCursorImage.image, stMouseCursorImage.width, &shapes[i]);

		stdLineStrip__MakeDmaTag(p, qwc);
		shapes[i].qwc = qwc;
		shapes[i].packet = p;
		p += qwc;
	}
	printf("stDrawChar: MOUSE PACKET_QSIZE (minimum) = %d\n", p - shapePackets);
}

void stdMouseCursor__Terminate(void)
{
	if (shapePackets) {
		_stdFree(shapePackets);
		shapePackets = NULL;
	}
}

void stdMouseCursor__Flip(void)
{
	currentBuffer ^= 1;
}

stdMouseCursor *stdMouseCursor__Create(void)
{
	stdMouseCursor *cursor = _stdMalloc(sizeof(stdMouseCursor));
	int i;

	if (cursor == NULL)
		return NULL;

	cursor->packetMemory = _stdMalloc(STLL_NUM_FRAME_BUFFERS * NUM_OFFSET_PACKETS * sizeof(stllOffsetPacket));
	cursor->packets[0] = cursor->packetMemory;
	cursor->packets[1] = cursor->packets[0] + NUM_OFFSET_PACKETS;
	stdLineStrip__InitXYOffsetPacket(&cursor->packets[0][0]);
	cursor->packets[1][0] = cursor->packets[0][0];
	for (i = 1; i < NUM_OFFSET_PACKETS; i++)
		cursor->packets[0][i] = cursor->packets[1][i] = cursor->packets[0][0];
	stdMouseCursor__SetType(cursor, stdCursorArrow);

	return cursor;
}

void stdMouseCursor__Destroy(stdMouseCursor *cursor)
{
	_stdFree(cursor->packetMemory);
	_stdFree(cursor);
}

void stdMouseCursor__Draw(stdMouseCursor *cursor, int x16, int y16)
{
	int offsetX, offsetY;

	if (1 << types[cursor->type].numFrames) { /* redundant as written */
		if (++cursor->timer > types[cursor->type].interval) {
			cursor->frame = (cursor->frame + 1) % types[cursor->type].numFrames;
			cursor->timer = 0;
			SetShape(cursor, types[cursor->type].frames[cursor->frame]);
		}
	}

	offsetX = stllXOffset16 - x16;
	offsetY = stllYOffset16 - y16;
	cursor->packets[currentBuffer][0].xyoffset.d.OFX = offsetX;
	cursor->packets[currentBuffer][0].xyoffset.d.OFY = offsetY;
	stllDma__AddRefGifData(&cursor->packets[currentBuffer][0], sizeof(stllOffsetPacket) / 16);
	stllDma__AddRefGifData(shapes[cursor->shape % (sizeof(shapes) / sizeof(shapes[0]))].packet,
	    shapes[cursor->shape % (sizeof(shapes) / sizeof(shapes[0]))].qwc);

	/* Back to the offset of the screen */
	cursor->packets[currentBuffer][1].xyoffset.d.OFX = stllXOffset16;
	cursor->packets[currentBuffer][1].xyoffset.d.OFY = stllYOffset16;
	stllDma__AddRefGifData(&cursor->packets[currentBuffer][1], sizeof(stllOffsetPacket) / 16);
}

void stdMouseCursor__SetType(stdMouseCursor *cursor, int type)
{
	if (cursor->type != type) {
		cursor->previousShape = -1;
		cursor->type = type;
		cursor->timer = 0;
		cursor->frame = 0;
		SetShape(cursor, types[type].frames[0]);
	}
}

int stdMouseCursor__GetType(stdMouseCursor *cursor)
{
	return cursor->type;
}

/* Builds the packet of a shape, or counts its quadwords when packet is NULL. */
static int MakeShapePacket(void *packet, stdPixel *image, int imageWidth, CursorShape *shape)
{
	static stdPixel blank = { 0, 0 };
	int qwc;
	int hotSpotX, hotSpotY;
	int x, y;

	image += (shape->top16 >> 4) * imageWidth + (shape->left16 >> 4);
	hotSpotX = shape->hotSpotX16 >> 4;
	hotSpotY = shape->hotSpotY16 >> 4;

	qwc = stdLineStrip__Start(STD_LINE_STRIP_POINTER(packet));
	for (y = 0; y < (shape->bottom16 - shape->top16) >> 4; y++) {
		stdPixel pixel = blank; /* redundant as written */

		pixel = *image++;
		qwc += stdLineStrip__Begin(STD_LINE_STRIP_POINTER(packet), pixel.level, pixel.level, pixel.level,
		    pixel.alpha, -hotSpotX, y - hotSpotY);
		for (x = 1; x < (shape->right16 - shape->left16) >> 4; x++) {
			if (pixel.level != image->level || pixel.alpha != image->alpha) {
				qwc += stdLineStrip__LineTo(STD_LINE_STRIP_POINTER(packet), pixel.level, pixel.level,
				    pixel.level, pixel.alpha, x - hotSpotX, y - hotSpotY);
				pixel = *image;
			}
			image++;
		}
		if (y < ((shape->bottom16 - shape->top16) >> 4) - 1) {
			qwc += stdLineStrip__End(STD_LINE_STRIP_POINTER(packet), y - hotSpotY);
			image += imageWidth - ((shape->right16 - shape->left16) >> 4);
		}
	}

	return qwc + stdLineStrip__Stop(STD_LINE_STRIP_POINTER(packet), qwc);
}

static void SetShape(stdMouseCursor *cursor, u_int shape)
{
	if (shape >= sizeof(shapes) / sizeof(shapes[0]))
		shape = 0;
	if (cursor->previousShape != shape) {
		cursor->previousShape = cursor->shape;
		cursor->shape = shape;
	}
}
