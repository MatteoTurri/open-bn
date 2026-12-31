/*
 * A straight line with the YAS look: a strip with the four colors of the edge across it.
 */

#include "stYasP.h"
#include "stYasSimpleLine.h"

#define YAS_DECORATION_METHODS st_yasDecorationClassRec.core.methods

#define NUM_LINE_VERTICES 8
#define NUM_CALLBACKS 1

/* stNlineDirection. */
enum {
	LINE_VERTICAL,
	LINE_HORIZONTAL
};

typedef struct {
	/* 0x000 */ stTcoreClassPart core;
	/* 0x120 */ stTemptyClassPart primitive;
	/* 0x128 */ stTemptyClassPart decoration;
	/* 0x130 */ stTemptyClassPart yasDecoration;
	/* 0x138 */ stTemptyClassPart yasSimpleLine;
} stTyasSimpleLineClassRec; /* size = 0x140 */

/* The packet that draws the line. */
typedef struct {
	/* 0x000 */ stllGifTag tag;
	/* 0x010 */ stllAD_TEST test;
	/* 0x020 */ stllAD_CLAMP clamp;
	/* 0x030 */ stllAD_ALPHA alpha;
	/* 0x040 */ stllAD_PABE pabe;
	/* 0x050 */ stllAD_PRIM prim;
	/* 0x060 */ stllVertex vertex[NUM_LINE_VERTICES];
} stTyasSimpleLinePacket; /* size = 0x160 */

typedef struct {
	/* 0x8F0 */ stTyasSimpleLinePacket packet[STLL_NUM_FRAME_BUFFERS];
	/* 0xBB0 */ stwCallbackList *unusedCallback;  /* no resource sets it */
	/* 0xBB4 */ int lineLength;
	/* 0xBB8 */ int lineDirection; /* LINE_* */
} stTyasSimpleLinePart; /* size = 0x2CC */

typedef struct {
	/* 0x000 */ stTcorePart core;
	/* 0x5E0 */ stTprimitivePart primitive;
	/* 0x890 */ stTdecorationPart decoration;
	/* 0x8A0 */ stTyasDecorationPart yasDecoration;
	/* 0x8F0 */ stTyasSimpleLinePart yasSimpleLine;
} stTyasSimpleLineRec, *stYasSimpleLineWidget; /* size = 0xBC0 */

static void classInitialize(void);
static void classPartInitialize(stWidgetClass widgetClass);
static void preInitialize(stWidget widget, stWidget parent, stTarg *volatile args, volatile int numArgs);
static void initialize(stWidget widget, stWidget parent, stTarg *args, int numArgs);
static void destroy(stWidget widget, stWidget topLevelShell);
static void draw(stWidget widget);
static void noDraw(stWidget widget);
static void updatePacket(stWidget widget);
static int setValues(stWidget widget, stWidget updated, stWidget old, stTarg *args, int numArgs);
static void updateSize(stYasSimpleLineWidget line);
static void initPackets(stYasSimpleLineWidget line);
static void initLinePacket(stYasSimpleLineWidget line);
static void updatePositions(stYasSimpleLineWidget line);
static void updateLinePositions(stYasSimpleLineWidget line);
static void updateColors(stYasSimpleLineWidget line);
static void updateLineColors(stYasSimpleLineWidget line);

/* The default values of the resources. */
static const int defaultLineDirection = LINE_HORIZONTAL;
static const int defaultLineLength = 100 << 4;
static const int defaultCallback = 0; /* unused, but part of the layout */

static stwResource resources[] = {
	STW_RESOURCE(stNlineDirection, switch, stTyasSimpleLineRec, yasSimpleLine.lineDirection, &defaultLineDirection),
	STW_RESOURCE(stNlineLength, pvalue, stTyasSimpleLineRec, yasSimpleLine.lineLength, &defaultLineLength),
	STW_RESOURCE(stNlineLength16, pvalue16, stTyasSimpleLineRec, yasSimpleLine.lineLength, &defaultLineLength),
};

stTyasSimpleLineClassRec st_yasSimpleLineClassRec = {
	{
	    (stWidgetClass)&st_yasDecorationClassRec,
	    "stYasSimpleLine",
	    sizeof(stTyasSimpleLineRec),
	    classInitialize,
	    classPartInitialize,
	    0,
	    preInitialize,
	    NULL,
	    initialize,
	    destroy,
	    resources,
	    sizeof(resources) / sizeof(resources[0]),
	    0,
	    0,
	    {
	        draw,
	        noDraw,
	        stInherit,
	        updatePacket,
	        stInherit,
	        stInherit,
	        stInherit,
	        stInherit,
	        stInherit,
	        stInherit,
	        stInherit,
	        stInherit,
	        stInherit,
	        stInherit,
	        stInherit,
	        stInherit,
	        stInherit,
	        stInherit,
	        stInherit,
	        stInherit,
	        stInherit,
	        setValues,
	        stInherit,
	        stInherit,
	        stInherit,
	        stInherit,
	        stInherit,
	        stInherit,
	        stInherit,
	        stInherit,
	        stInherit,
	        stInherit,
	        stInherit,
	        stInherit,
	        stInherit,
	        stInherit,
	        stInherit,
	        stInherit,
	        stInherit,
	        stInherit,
	        stInherit,
	        stInherit,
	        ST_END_OF_METHODS,
	    },
	},
	{
	    ST_END_OF_METHODS,
	},
	{
	    ST_END_OF_METHODS,
	},
	{
	    ST_END_OF_METHODS,
	},
	{
	    ST_END_OF_METHODS,
	},
};

stWidgetClass st_yasSimpleLineClass = (stWidgetClass)&st_yasSimpleLineClassRec;

stWidget stCreateYasSimpleLine(stWidget parent, const char *name, stTarg *args, int numArgs)
{
	return _stCreateWidget(st_yasSimpleLineClass, parent, name, args, numArgs);
}

void stYasSimpleLine__SetLineLength(stWidget widget, int length)
{
	stYasSimpleLine__SetLineLength16(widget, length << 4);
}

void stYasSimpleLine__SetLineLength16(stWidget widget, int length16)
{
	((stYasSimpleLineWidget)widget)->yasSimpleLine.lineLength = length16;
	widget->core.updateCount = STLL_NUM_FRAME_BUFFERS;
}

static void classInitialize(void)
{}

static void classPartInitialize(stWidgetClass widgetClass)
{
	stTyasSimpleLineClassRec *yasSimpleLineClass = (stTyasSimpleLineClassRec *)widgetClass;

	_stInitVirtualFunction(widgetClass, (void **)&yasSimpleLineClass->yasSimpleLine, ST_NUM_EMPTY_METHODS);
}

static void preInitialize(stWidget widget, stWidget parent, stTarg *volatile args, volatile int numArgs)
{
	stwCallbackList__ClearAll(&((stYasSimpleLineWidget)widget)->yasSimpleLine.unusedCallback, NUM_CALLBACKS);
}

static void initialize(stWidget widget, stWidget parent, stTarg *args, int numArgs)
{
	updateSize((stYasSimpleLineWidget)widget);
	initPackets((stYasSimpleLineWidget)widget);
}

static void destroy(stWidget widget, stWidget topLevelShell)
{
	stwCallbackList__DeleteAll(&((stYasSimpleLineWidget)widget)->yasSimpleLine.unusedCallback, NUM_CALLBACKS);
}

static void draw(stWidget widget)
{
	stYasSimpleLineWidget line = (stYasSimpleLineWidget)widget;

	YAS_DECORATION_METHODS.noDraw(widget);
	stllDma__AddRefGifData(&line->yasSimpleLine.packet[line->core.packetIndex ^ 1],
	    sizeof(stTyasSimpleLinePacket) / 16);
}

static void noDraw(stWidget widget)
{
	YAS_DECORATION_METHODS.noDraw(widget);
}

static void updatePacket(stWidget widget)
{
	YAS_DECORATION_METHODS.updatePacket(widget);
	updateColors((stYasSimpleLineWidget)widget);
	updatePositions((stYasSimpleLineWidget)widget);
}

static int setValues(stWidget widget, stWidget updated, stWidget old, stTarg *args, int numArgs)
{
	stYasSimpleLineWidget line = (stYasSimpleLineWidget)widget;
	stYasSimpleLineWidget updatedLine = (stYasSimpleLineWidget)updated;
	stYasSimpleLineWidget oldLine = (stYasSimpleLineWidget)old;
	int isChanged = YAS_DECORATION_METHODS.setValues(widget, updated, old, args, numArgs);

	if (updatedLine->core.width != oldLine->core.width || updatedLine->core.height != oldLine->core.height) {
		updateSize(line);
		isChanged = 1;
	}
	if (updatedLine->yasSimpleLine.lineLength != oldLine->yasSimpleLine.lineLength) {
		line->yasSimpleLine.lineLength = updatedLine->yasSimpleLine.lineLength;
		line->core.updateCount = STLL_NUM_FRAME_BUFFERS;
		isChanged = 1;
	}
	return isChanged;
}

/* The size of the widget is the one of the line. */
static void updateSize(stYasSimpleLineWidget line)
{
	if (line->yasSimpleLine.lineDirection == LINE_VERTICAL)
		YAS_DECORATION_METHODS.setSize16((stWidget)line, line->yasDecoration.edgeWidth,
		    line->yasSimpleLine.lineLength);
	else
		YAS_DECORATION_METHODS.setSize16((stWidget)line, line->yasSimpleLine.lineLength,
		    line->yasDecoration.edgeWidth);
}

static void initPackets(stYasSimpleLineWidget line)
{
	initLinePacket(line);
	line->yasSimpleLine.packet[1] = line->yasSimpleLine.packet[0];
}

static void initLinePacket(stYasSimpleLineWidget line)
{
	stTyasSimpleLinePacket *packet = &line->yasSimpleLine.packet[0];
	u_int i;

	stllGif__MakeGifPacketHeader_PACKED_AD(&packet->tag, 5 + 2 * NUM_LINE_VERTICES);
	STLL_SET_TEST(&packet->test);
	STLL_SET_CLAMP(&packet->clamp);
	STLL_SET_ALPHA(&packet->alpha);
	STLL_SET_PABE(&packet->pabe);
	STLL_SET_PRIM(&packet->prim, PS2_GS_PRIM_PRIM_TRISTRIP, PS2_GS_PRIM_IIP_GOURAUD,
	    line->yasDecoration.edgeSemiTrans, PS2_GS_PRIM_FIX_NOFIXDDA);
	for (i = 0; i < NUM_LINE_VERTICES; i++) {
		stllGs__RegisterAddrAndParameters(&packet->vertex[i].color, PS2_GS_RGBAQ, stllGsEnd);
		stllGs__RegisterAddrAndParameters(&packet->vertex[i].position, PS2_GS_XYZ2, stllGsEnd);
	}
}

static void updatePositions(stYasSimpleLineWidget line)
{
	updateLinePositions(line);
}

/* A pair of vertices, one for each end of the line, for each of the colors. */
static void updateLinePositions(stYasSimpleLineWidget line)
{
	stTyasSimpleLinePart *part = &line->yasSimpleLine;
	stTyasSimpleLinePacket *packet;
	stllVertex *vertex;
	int x0 = line->core.x + line->core.borderWidth;
	int y0 = line->core.y + line->core.borderWidth;
	int length = part->lineLength;
	int width = line->yasDecoration.edgeWidth;
	int x1, x2, x3, x4, x5, x6, x7;
	int y1, y2, y3, y4, y5, y6, y7;

	if (line->yasSimpleLine.lineDirection == LINE_VERTICAL) {
		x1 = x0;
		x2 = x3 = x0 + width / 4;
		x4 = x5 = x0 + width * 3 / 4;
		x6 = x7 = x0 + width;
		y1 = y3 = y5 = y7 = y0 + length;
		y2 = y4 = y6 = y0;
	} else {
		x1 = x3 = x5 = x7 = x0 + length;
		x2 = x4 = x6 = x0;
		y1 = y0;
		y2 = y3 = y0 + width / 4;
		y4 = y5 = y0 + width * 3 / 4;
		y6 = y7 = y0 + width;
	}
	packet = &part->packet[line->core.packetIndex];
	vertex = &packet->vertex[0];
	vertex->position.d.X = line->core.offsetX + x0;
	vertex->position.d.Y = line->core.offsetY + y0;
	vertex = &packet->vertex[1];
	vertex->position.d.X = line->core.offsetX + x1;
	vertex->position.d.Y = line->core.offsetY + y1;
	vertex = &packet->vertex[2];
	vertex->position.d.X = line->core.offsetX + x2;
	vertex->position.d.Y = line->core.offsetY + y2;
	vertex = &packet->vertex[3];
	vertex->position.d.X = line->core.offsetX + x3;
	vertex->position.d.Y = line->core.offsetY + y3;
	vertex = &packet->vertex[4];
	vertex->position.d.X = line->core.offsetX + x4;
	vertex->position.d.Y = line->core.offsetY + y4;
	vertex = &packet->vertex[5];
	vertex->position.d.X = line->core.offsetX + x5;
	vertex->position.d.Y = line->core.offsetY + y5;
	vertex = &packet->vertex[6];
	vertex->position.d.X = line->core.offsetX + x6;
	vertex->position.d.Y = line->core.offsetY + y6;
	vertex = &packet->vertex[7];
	vertex->position.d.X = line->core.offsetX + x7;
	vertex->position.d.Y = line->core.offsetY + y7;
}

static void updateColors(stYasSimpleLineWidget line)
{
	updateLineColors(line);
}

static void updateLineColors(stYasSimpleLineWidget line)
{
	stTyasSimpleLinePart *part = &line->yasSimpleLine;
	stTyasSimpleLinePacket *packet = &part->packet[line->core.packetIndex];
	int colorIndex[NUM_LINE_VERTICES] = { 0, 0, 1, 1, 2, 2, 3, 3 };
	u_int i;

	for (i = 0; i < NUM_LINE_VERTICES; i++) {
		packet->vertex[i].color.d.R = line->yasDecoration.drawColor.c[colorIndex[i]].r;
		packet->vertex[i].color.d.G = line->yasDecoration.drawColor.c[colorIndex[i]].g;
		packet->vertex[i].color.d.B = line->yasDecoration.drawColor.c[colorIndex[i]].b;
		packet->vertex[i].color.d.A =
		    line->core.metaAlphaValue * line->yasDecoration.drawColor.c[colorIndex[i]].a / ST_META_ALPHA_MAX;
	}
}
