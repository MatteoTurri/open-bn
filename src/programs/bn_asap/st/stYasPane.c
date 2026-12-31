/*
 * The panes with the YAS look: a background with round corners and an edge around it, which
 * fades towards the inside and the outside. The sides, the corners and the background can be left out one by one.
 */

#include "stYasP.h"

#define NUM_BODY_VERTICES 14
#define NUM_FAN_VERTICES 12
#define NUM_BAND_VERTICES 18
#define NUM_EDGE_VERTICES 8

#define QUARTER_TURN 0x4000 /* for _stGetTableSin and _stGetTableCos */

/* The points of a curve, from 0 to a quarter of a turn. */
#define NUM_CURVE_POINTS 8
#define CURVE_ANGLE(i) ((i) * QUARTER_TURN / (NUM_CURVE_POINTS - 1))

/* The sizes of the packets, in quadwords. */
#define BODY_PACKET_QWC (sizeof(stTyasPaneBodyPacket) / 16)
#define CORNER_PACKET_QWC (sizeof(stTyasPaneCornerPacket) / 16)
#define EDGE_PACKET_QWC (sizeof(stTyasPaneEdgePacket) / 16)

enum {
	TOP_LEFT,
	TOP_RIGHT,
	BOTTOM_LEFT,
	BOTTOM_RIGHT
};

enum {
	TOP_SIDE,
	BOTTOM_SIDE,
	LEFT_SIDE,
	RIGHT_SIDE
};

static void classInitialize(void);
static void classPartInitialize(stWidgetClass widgetClass);
static void initialize(stWidget widget, stWidget parent, stTarg *args, int numArgs);
static void draw(stWidget widget);
static void updatePacket(stWidget widget);
static void calcSensitiveRegion(stWidget widget);
static int setValues(stWidget widget, stWidget updated, stWidget old, stTarg *args, int numArgs);

static void initPackets(stWidget widget);
static void initBodyPacket(stWidget widget);
static void initFanPackets(stWidget widget);
static void initCornerPackets(stWidget widget);
static void initEdgePackets(stWidget widget);
static void updateSemiTrans(stWidget widget);
static void updateBodySemiTrans(stWidget widget);
static void updateFanSemiTrans(stWidget widget);
static void updateCornerSemiTrans(stWidget widget);
static void updateEdgeSemiTrans(stWidget widget);
static void updateColors(stWidget widget);
static void updateBodyColors(stWidget widget);
static void updateCornerColors(stWidget widget);
static void updateCornerAlpha(stWidget widget);
static void updateEdgeColors(stWidget widget);
static void updateEdgeAlpha(stWidget widget);
static void updatePositions(stWidget widget);
static void updateBodyPositions(stWidget widget);
static void calcGeometry(stWidget widget, int *marginLeft, int *marginRight, int *marginTop, int *marginBottom,
    int *centerX, int *centerY, int *halfWidth, int *halfHeight);
static void updateFanColors(stWidget widget);
static void setSquareFanColors(stWidget widget, int corner, int x, int y, int marginX, int marginY, stllVertex *vertex);
static void setRoundFanColors(stWidget widget, int corner, int x, int y, int marginX, int marginY, stllVertex *vertex);
static void setFlareXFanColors(stWidget widget, int corner, int x, int y, int marginX, int marginY, stllVertex *vertex);
static void setFlareYFanColors(stWidget widget, int corner, int x, int y, int marginX, int marginY, stllVertex *vertex);
static void updateFanPositions(stWidget widget);
static void setSquareFanPositions(stWidget widget, int corner, int x, int y, int marginX, int marginY,
    stllVertex *vertex);
static void setRoundFanPositions(stWidget widget, int corner, int x, int y, int marginX, int marginY,
    stllVertex *vertex);
static void setFlareXFanPositions(stWidget widget, int corner, int x, int y, int marginX, int marginY,
    stllVertex *vertex);
static void setFlareYFanPositions(stWidget widget, int corner, int x, int y, int marginX, int marginY,
    stllVertex *vertex);
static void updateCornerPositions(stWidget widget);
static void setSquareCornerPositions(stWidget widget, int corner, int x, int y, int marginX, int marginY, int edgeWidth,
    stllVertex *band0, stllVertex *band1, stllVertex *band2);
static void setRoundCornerPositions(stWidget widget, int corner, int x, int y, int marginX, int marginY, int edgeWidth,
    stllVertex *band0, stllVertex *band1, stllVertex *band2);
static void setFlareXCornerPositions(stWidget widget, int corner, int x, int y, int marginX, int marginY, int edgeWidth,
    stllVertex *band0, stllVertex *band1, stllVertex *band2);
static void setFlareYCornerPositions(stWidget widget, int corner, int x, int y, int marginX, int marginY, int edgeWidth,
    stllVertex *band0, stllVertex *band1, stllVertex *band2);
static void updateEdgePositions(stWidget widget);
static void setEdgePositions(stWidget widget, int side, int x, int y, int length, int edgeWidth, stllVertex *vertex);

/* The default values of the resources. */
static const int defaultMarginLeft = 10 << 4;
static const int defaultMarginRight = 10 << 4;
static const int defaultMarginTop = 10 << 4;
static const int defaultMarginBottom = 10 << 4;
static const int defaultTopLeftCornerType = stYasCornerRound;
static const int defaultTopRightCornerType = stYasCornerRound;
static const int defaultBottomLeftCornerType = stYasCornerRound;
static const int defaultBottomRightCornerType = stYasCornerRound;
static const int defaultEdgeWidth = 4 << 4;
static const int defaultNoEdgeColor = 0;
static const int defaultTopEdge = 1;
static const int defaultBottomEdge = 1;
static const int defaultLeftEdge = 1;
static const int defaultRightEdge = 1;
static const int defaultTopLeftCorner = 1;
static const int defaultTopRightCorner = 1;
static const int defaultBottomLeftCorner = 1;
static const int defaultBottomRightCorner = 1;
static const int defaultPaneBody = 1;
static const stTcolor4 defaultEdgeColor = {
	{
	    { 0x90, 0x90, 0x90, 0 },
	    { 0x90, 0x90, 0x90, 0x80 },
	    { 0x90, 0x90, 0x90, 0x80 },
	    { 0x90, 0x90, 0x90, 0 },
	},
};
static const int defaultEdgeSemiTrans = 1;
static const int defaultSensitive = 0;

static const int mouseCursorType = stdCursorArrow;

static const stTcolor4 *defaultEdgeColor_p = &defaultEdgeColor;

static stwResource resources[] = {
	STW_RESOURCE(stNsensitive, bool, stTyasPaneRec, core.sensitive, &defaultSensitive),
	STW_RESOURCE(stNedgeColor, color4, stTyasPaneRec, yasPane.edgeColor, &defaultEdgeColor_p),
	STW_RESOURCE(stNmarginLeft, pvalue, stTyasPaneRec, yasPane.marginLeft, &defaultMarginLeft),
	STW_RESOURCE(stNmarginLeft16, pvalue16, stTyasPaneRec, yasPane.marginLeft, &defaultMarginLeft),
	STW_RESOURCE(stNmarginRight, pvalue, stTyasPaneRec, yasPane.marginRight, &defaultMarginRight),
	STW_RESOURCE(stNmarginRight16, pvalue16, stTyasPaneRec, yasPane.marginRight, &defaultMarginRight),
	STW_RESOURCE(stNmarginTop, pvalue, stTyasPaneRec, yasPane.marginTop, &defaultMarginTop),
	STW_RESOURCE(stNmarginTop16, pvalue16, stTyasPaneRec, yasPane.marginTop, &defaultMarginTop),
	STW_RESOURCE(stNmarginBottom, pvalue, stTyasPaneRec, yasPane.marginBottom, &defaultMarginBottom),
	STW_RESOURCE(stNmarginBottom16, pvalue16, stTyasPaneRec, yasPane.marginBottom, &defaultMarginBottom),
	STW_RESOURCE(stNtopLeftCornerType, switch, stTyasPaneRec, yasPane.topLeftCornerType, &defaultTopLeftCornerType),
	STW_RESOURCE(stNtopRightCornerType, switch, stTyasPaneRec, yasPane.topRightCornerType,
	    &defaultTopRightCornerType),
	STW_RESOURCE(stNbottomLeftCornerType, switch, stTyasPaneRec, yasPane.bottomLeftCornerType,
	    &defaultBottomLeftCornerType),
	STW_RESOURCE(stNbottomRightCornerType, switch, stTyasPaneRec, yasPane.bottomRightCornerType,
	    &defaultBottomRightCornerType),
	STW_RESOURCE(stNedgeWidth, pvalue, stTyasPaneRec, yasPane.edgeWidth, &defaultEdgeWidth),
	STW_RESOURCE(stNedgeWidth16, pvalue16, stTyasPaneRec, yasPane.edgeWidth, &defaultEdgeWidth),
	STW_RESOURCE(stNedgeSemiTrans, bool, stTyasPaneRec, yasPane.edgeSemiTrans, &defaultEdgeSemiTrans),
	STW_RESOURCE(stNnoEdgeColor, bool, stTyasPaneRec, yasPane.noEdgeColor, &defaultNoEdgeColor),
	STW_RESOURCE(stNtopEdge, bool, stTyasPaneRec, yasPane.topEdge, &defaultTopEdge),
	STW_RESOURCE(stNbottomEdge, bool, stTyasPaneRec, yasPane.bottomEdge, &defaultBottomEdge),
	STW_RESOURCE(stNleftEdge, bool, stTyasPaneRec, yasPane.leftEdge, &defaultLeftEdge),
	STW_RESOURCE(stNrightEdge, bool, stTyasPaneRec, yasPane.rightEdge, &defaultRightEdge),
	STW_RESOURCE(stNtopLeftCorner, bool, stTyasPaneRec, yasPane.topLeftCorner, &defaultTopLeftCorner),
	STW_RESOURCE(stNtopRightCorner, bool, stTyasPaneRec, yasPane.topRightCorner, &defaultTopRightCorner),
	STW_RESOURCE(stNbottomLeftCorner, bool, stTyasPaneRec, yasPane.bottomLeftCorner, &defaultBottomLeftCorner),
	STW_RESOURCE(stNbottomRightCorner, bool, stTyasPaneRec, yasPane.bottomRightCorner, &defaultBottomRightCorner),
	STW_RESOURCE(stNpaneBody, bool, stTyasPaneRec, yasPane.paneBody, &defaultPaneBody),
};

stTyasPaneClassRec st_yasPaneClassRec = {
	{
	    (stWidgetClass)&st_primitiveClassRec,
	    "stYasPane",
	    sizeof(stTyasPaneRec),
	    classInitialize,
	    classPartInitialize,
	    0,
	    NULL,
	    NULL,
	    initialize,
	    NULL,
	    resources,
	    sizeof(resources) / sizeof(resources[0]),
	    0,
	    0,
	    {
	        draw,
	        stInherit,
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
	        calcSensitiveRegion,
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
};

stWidgetClass st_yasPaneClass = (stWidgetClass)&st_yasPaneClassRec;

/* Two opposite margins cannot take more than half of the widget. */
#define FIT_MARGINS(part, margin0, margin1, size) \
	{ \
		if (size < ((part)->margin0 + (part)->margin1) * 2) { \
			margin0 = (part)->margin0 * size / (((part)->margin0 + (part)->margin1) * 2); \
			margin1 = (part)->margin1 * size / (((part)->margin0 + (part)->margin1) * 2); \
		} \
	}

/* The background color at a point of the widget. */
#define SET_COLOR(widget, vertex, x, y) \
	_stColorInterP4_GsRgbaq_WithMetaAlpha((widget)->core.width, (widget)->core.height, \
	    &(widget)->core.backgroundColor, (widget)->core.metaAlphaValue, x, y, &(vertex)->color.d)

#define SET_POSITION(widget, vertex, x, y) \
	((vertex)->position.d.X = (widget)->core.offsetX + (x), \
	    (vertex)->position.d.Y = (widget)->core.offsetY + (y))

stWidget stCreateYasPane(stWidget parent, const char *name, stTarg *args, int numArgs)
{
	return _stCreateWidget(st_yasPaneClass, parent, name, args, numArgs);
}

static void classInitialize(void)
{}

static void classPartInitialize(stWidgetClass widgetClass)
{
	stTyasPaneClassRec *yasPaneClass = (stTyasPaneClassRec *)widgetClass;

	_stInitVirtualFunction(widgetClass, (void **)&yasPaneClass->yasPane, ST_NUM_METHODS(stTyasPaneClassPart));
}

static void initialize(stWidget widget, stWidget parent, stTarg *args, int numArgs)
{
	widget->core.mouseCursorType = mouseCursorType;
	initPackets(widget);
}

static void draw(stWidget widget)
{
	stYasPaneWidget pane = (stYasPaneWidget)widget;

	PRIMITIVE_METHODS.noDraw(widget);
	if (pane->yasPane.paneBody)
		stllDma__AddRefGifData(&pane->yasPane.bodyPacket[widget->core.packetIndex ^ 1], BODY_PACKET_QWC);
	if (pane->yasPane.topLeftCorner)
		stllDma__AddRefGifData(&pane->yasPane.topLeftPacket[widget->core.packetIndex ^ 1], CORNER_PACKET_QWC);
	if (pane->yasPane.topRightCorner)
		stllDma__AddRefGifData(&pane->yasPane.topRightPacket[widget->core.packetIndex ^ 1], CORNER_PACKET_QWC);
	if (pane->yasPane.bottomLeftCorner)
		stllDma__AddRefGifData(&pane->yasPane.bottomLeftPacket[widget->core.packetIndex ^ 1],
		    CORNER_PACKET_QWC);
	if (pane->yasPane.bottomRightCorner)
		stllDma__AddRefGifData(&pane->yasPane.bottomRightPacket[widget->core.packetIndex ^ 1],
		    CORNER_PACKET_QWC);
	if (pane->yasPane.topEdge)
		stllDma__AddRefGifData(&pane->yasPane.topEdgePacket[widget->core.packetIndex ^ 1], EDGE_PACKET_QWC);
	if (pane->yasPane.bottomEdge)
		stllDma__AddRefGifData(&pane->yasPane.bottomEdgePacket[widget->core.packetIndex ^ 1], EDGE_PACKET_QWC);
	if (pane->yasPane.leftEdge)
		stllDma__AddRefGifData(&pane->yasPane.leftEdgePacket[widget->core.packetIndex ^ 1], EDGE_PACKET_QWC);
	if (pane->yasPane.rightEdge)
		stllDma__AddRefGifData(&pane->yasPane.rightEdgePacket[widget->core.packetIndex ^ 1], EDGE_PACKET_QWC);
}

static void updatePacket(stWidget widget)
{
	PRIMITIVE_METHODS.updatePacket(widget);
	updateColors(widget);
	updatePositions(widget);
	updateSemiTrans(widget);
}

static void calcSensitiveRegion(stWidget widget)
{
	stYasPaneWidget pane = (stYasPaneWidget)widget;
	int width, height, edgeWidth;
	int marginLeft, marginRight, marginTop, marginBottom;
	int x, y;

	marginLeft = pane->yasPane.marginLeft;
	marginRight = pane->yasPane.marginRight;
	marginTop = pane->yasPane.marginTop;
	marginBottom = pane->yasPane.marginBottom;
	width = widget->core.width;
	height = widget->core.height;
	edgeWidth = pane->yasPane.edgeWidth * 3 / 4;
	FIT_MARGINS(&pane->yasPane, marginLeft, marginRight, width);
	FIT_MARGINS(&pane->yasPane, marginTop, marginBottom, height);
	x = widget->core.x + widget->core.borderWidth;
	y = widget->core.y + widget->core.borderWidth;
	widget->core.sensitiveX0 = x + marginLeft - edgeWidth;
	widget->core.sensitiveY0 = y + marginTop - edgeWidth;
	widget->core.sensitiveX1 = x + width - marginRight + edgeWidth;
	widget->core.sensitiveY1 = y + height - marginBottom + edgeWidth;
}

static int setValues(stWidget widget, stWidget updated, stWidget old, stTarg *args, int numArgs)
{
	stYasPaneWidget pane = (stYasPaneWidget)widget;
	stYasPaneWidget updatedPane = (stYasPaneWidget)updated;
	stYasPaneWidget oldPane = (stYasPaneWidget)old;
	int isChanged = PRIMITIVE_METHODS.setValues(widget, updated, old, args, numArgs);

	if (!_stIsEqual_Color4(&updated->core.backgroundColor, &old->core.backgroundColor)) {
		widget->core.updateCount = STLL_NUM_FRAME_BUFFERS;
		isChanged = 1;
	}
	if (updatedPane->yasPane.edgeWidth != oldPane->yasPane.edgeWidth) {
		pane->yasPane.edgeWidth = updatedPane->yasPane.edgeWidth;
		widget->core.updateCount = STLL_NUM_FRAME_BUFFERS;
		isChanged = 1;
	}
	if (updatedPane->yasPane.marginLeft != oldPane->yasPane.marginLeft) {
		pane->yasPane.marginLeft = updatedPane->yasPane.marginLeft;
		widget->core.updateCount = STLL_NUM_FRAME_BUFFERS;
		isChanged = 1;
	}
	if (updatedPane->yasPane.marginRight != oldPane->yasPane.marginRight) {
		pane->yasPane.marginRight = updatedPane->yasPane.marginRight;
		widget->core.updateCount = STLL_NUM_FRAME_BUFFERS;
		isChanged = 1;
	}
	if (updatedPane->yasPane.marginTop != oldPane->yasPane.marginTop) {
		pane->yasPane.marginTop = updatedPane->yasPane.marginTop;
		widget->core.updateCount = STLL_NUM_FRAME_BUFFERS;
		isChanged = 1;
	}
	if (updatedPane->yasPane.marginBottom != oldPane->yasPane.marginBottom) {
		pane->yasPane.marginBottom = updatedPane->yasPane.marginBottom;
		widget->core.updateCount = STLL_NUM_FRAME_BUFFERS;
		isChanged = 1;
	}
	if (!_stIsEqual_Color4(&updatedPane->yasPane.edgeColor, &oldPane->yasPane.edgeColor)) {
		pane->yasPane.edgeColor = updatedPane->yasPane.edgeColor;
		widget->core.updateCount = STLL_NUM_FRAME_BUFFERS;
		isChanged = 1;
	}
	if (updatedPane->yasPane.edgeSemiTrans != oldPane->yasPane.edgeSemiTrans) {
		pane->yasPane.edgeSemiTrans = updatedPane->yasPane.edgeSemiTrans;
		widget->core.updateCount = STLL_NUM_FRAME_BUFFERS;
		isChanged = 1;
	}
	return isChanged;
}

static void initPackets(stWidget widget)
{
	stYasPaneWidget pane = (stYasPaneWidget)widget;

	initBodyPacket(widget);
	initFanPackets(widget);
	pane->yasPane.bodyPacket[1] = pane->yasPane.bodyPacket[0];
	initCornerPackets(widget);
	pane->yasPane.topLeftPacket[1] = pane->yasPane.topLeftPacket[0];
	pane->yasPane.topRightPacket[0] = pane->yasPane.topRightPacket[1] = pane->yasPane.bottomLeftPacket[0] =
	    pane->yasPane.bottomLeftPacket[1] = pane->yasPane.bottomRightPacket[0] =
	        pane->yasPane.bottomRightPacket[1] = pane->yasPane.topLeftPacket[0];
	initEdgePackets(widget);
	pane->yasPane.topEdgePacket[1] = pane->yasPane.topEdgePacket[0];
	pane->yasPane.bottomEdgePacket[0] = pane->yasPane.bottomEdgePacket[1] = pane->yasPane.leftEdgePacket[0] =
	    pane->yasPane.leftEdgePacket[1] = pane->yasPane.rightEdgePacket[0] = pane->yasPane.rightEdgePacket[1] =
	        pane->yasPane.topEdgePacket[0];
}

static void initBodyPacket(stWidget widget)
{
	stYasPaneWidget pane = (stYasPaneWidget)widget;
	stTyasPaneBodyPacket *packet = &pane->yasPane.bodyPacket[0];
	u_int i;

	stllGif__MakeGifPacketHeader_PACKED_AD(&packet->tag, 5 + 2 * NUM_BODY_VERTICES);
	STLL_SET_TEST(&packet->test);
	STLL_SET_CLAMP(&packet->clamp);
	STLL_SET_ALPHA(&packet->alpha);
	STLL_SET_PABE(&packet->pabe);
	STLL_SET_PRIM(&packet->prim, PS2_GS_PRIM_PRIM_TRIFAN, PS2_GS_PRIM_IIP_GOURAUD, widget->core.backgroundSemiTrans,
	    PS2_GS_PRIM_FIX_NOFIXDDA);
	for (i = 0; i < NUM_BODY_VERTICES; i++) {
		stllGs__RegisterAddrAndParameters(&packet->vertex[i].color, PS2_GS_RGBAQ, stllGsEnd);
		stllGs__RegisterAddrAndParameters(&packet->vertex[i].position, PS2_GS_XYZ2, stllGsEnd);
	}
}

static void initFanPackets(stWidget widget)
{
	stYasPaneWidget pane = (stYasPaneWidget)widget;
	stTyasPaneBodyPacket *packet = &pane->yasPane.bodyPacket[0];
	u_int i;

	stllGif__MakeGifPacketHeader_PACKED_AD(&packet->topLeft.tag, 1 + 2 * NUM_FAN_VERTICES);
	STLL_SET_PRIM(&packet->topLeft.prim, PS2_GS_PRIM_PRIM_TRIFAN, PS2_GS_PRIM_IIP_GOURAUD,
	    widget->core.backgroundSemiTrans, PS2_GS_PRIM_FIX_NOFIXDDA);
	for (i = 0; i < NUM_FAN_VERTICES; i++) {
		stllGs__RegisterAddrAndParameters(&packet->topLeft.vertex[i].color, PS2_GS_RGBAQ, stllGsEnd);
		stllGs__RegisterAddrAndParameters(&packet->topLeft.vertex[i].position, PS2_GS_XYZ2, stllGsEnd);
	}
	packet->topRight = packet->bottomLeft = packet->bottomRight = packet->topLeft;
}

static void initCornerPackets(stWidget widget)
{
	stTyasPanePart *part = &((stYasPaneWidget)widget)->yasPane;
	stTyasPaneBand *band0 = &part->topLeftPacket[0].band[0];
	stTyasPaneBand *band1 = &part->topLeftPacket[0].band[1];
	stTyasPaneBand *band2 = &part->topLeftPacket[0].band[2];
	u_int i;

	stllGif__MakeGifPacketHeader_PACKED_AD(&band0->tag, 1 + 2 * NUM_BAND_VERTICES);
	STLL_SET_PRIM(&band0->prim, PS2_GS_PRIM_PRIM_TRISTRIP, PS2_GS_PRIM_IIP_GOURAUD, part->edgeSemiTrans,
	    PS2_GS_PRIM_FIX_NOFIXDDA);
	for (i = 0; i < NUM_BAND_VERTICES; i++) {
		stllGs__RegisterAddrAndParameters(&band0->vertex[i].color, PS2_GS_RGBAQ, stllGsEnd);
		stllGs__RegisterAddrAndParameters(&band0->vertex[i].position, PS2_GS_XYZ2, stllGsEnd);
	}
	*band1 = *band0;
	*band2 = *band1;
	part->topRightPacket[0] = part->bottomLeftPacket[0] = part->bottomRightPacket[0] = part->topLeftPacket[0];
}

static void initEdgePackets(stWidget widget)
{
	stTyasPanePart *part = &((stYasPaneWidget)widget)->yasPane;
	stTyasPaneEdgePacket *packet = &part->topEdgePacket[0];

	stllGif__MakeGifPacketHeader_PACKED_AD(&packet->tag, 1 + 2 * NUM_EDGE_VERTICES);
	STLL_SET_PRIM(&packet->prim, PS2_GS_PRIM_PRIM_TRISTRIP, PS2_GS_PRIM_IIP_GOURAUD, part->edgeSemiTrans,
	    PS2_GS_PRIM_FIX_NOFIXDDA);
	{
		int colors[6] = { 0, 0, 1, 1, 2, 2 }; /* unused, but part of the layout */
		u_int i;

		for (i = 0; i < NUM_EDGE_VERTICES; i++) {
			stllGs__RegisterAddrAndParameters(&packet->vertex[i].color, PS2_GS_RGBAQ, stllGsEnd);
			stllGs__RegisterAddrAndParameters(&packet->vertex[i].position, PS2_GS_XYZ2, stllGsEnd);
		}
	}
	part->rightEdgePacket[0] = part->leftEdgePacket[0] = part->bottomEdgePacket[0] = part->topEdgePacket[0];
}

static void updateSemiTrans(stWidget widget)
{
	updateBodySemiTrans(widget);
	updateFanSemiTrans(widget);
	updateCornerSemiTrans(widget);
	updateEdgeSemiTrans(widget);
}

static void updateBodySemiTrans(stWidget widget)
{
	stTyasPanePart *part = &((stYasPaneWidget)widget)->yasPane;
	stTyasPaneBodyPacket *packet = &part->bodyPacket[widget->core.packetIndex];

	packet->prim.d.ABE = widget->core.backgroundSemiTrans;
}

static void updateFanSemiTrans(stWidget widget)
{
	stTyasPanePart *part = &((stYasPaneWidget)widget)->yasPane;
	stTyasPaneBodyPacket *packet = &part->bodyPacket[widget->core.packetIndex];

	/* NOTE: bug: the bottom right corner is set twice, and the bottom left keeps its first transparency. */
	packet->topLeft.prim.d.ABE = packet->topRight.prim.d.ABE = packet->bottomRight.prim.d.ABE =
	    packet->bottomRight.prim.d.ABE = widget->core.backgroundSemiTrans;
}

static void updateCornerSemiTrans(stWidget widget)
{
	stTyasPanePart *part = &((stYasPaneWidget)widget)->yasPane;
	int i = widget->core.packetIndex;

	part->topLeftPacket[i].band[0].prim.d.ABE = part->topLeftPacket[i].band[1].prim.d.ABE =
	    part->topLeftPacket[i].band[2].prim.d.ABE = part->topRightPacket[i].band[0].prim.d.ABE =
	        part->topRightPacket[i].band[1].prim.d.ABE = part->topRightPacket[i].band[2].prim.d.ABE =
	            part->bottomLeftPacket[i].band[0].prim.d.ABE = part->bottomLeftPacket[i].band[1].prim.d.ABE =
	                part->bottomLeftPacket[i].band[2].prim.d.ABE = part->bottomRightPacket[i].band[0].prim.d.ABE =
	                    part->bottomRightPacket[i].band[1].prim.d.ABE =
	                        part->bottomRightPacket[i].band[2].prim.d.ABE = part->edgeSemiTrans;
}

static void updateEdgeSemiTrans(stWidget widget)
{
	stTyasPanePart *part = &((stYasPaneWidget)widget)->yasPane;
	int i = widget->core.packetIndex;

	part->topEdgePacket[i].prim.d.ABE = part->bottomEdgePacket[i].prim.d.ABE = part->leftEdgePacket[i].prim.d.ABE =
	    part->rightEdgePacket[i].prim.d.ABE = part->edgeSemiTrans;
}

static void updateColors(stWidget widget)
{
	stYasPaneWidget pane = (stYasPaneWidget)widget;

	updateBodyColors(widget);
	updateFanColors(widget);
	if (pane->yasPane.noEdgeColor) {
		updateCornerAlpha(widget);
		updateEdgeAlpha(widget);
	} else {
		updateCornerColors(widget);
		updateEdgeColors(widget);
	}
}

static void updateBodyColors(stWidget widget)
{
	stYasPaneWidget pane = (stYasPaneWidget)widget;
	stTyasPanePart *part = &pane->yasPane;
	stTyasPaneBodyPacket *packet = &part->bodyPacket[widget->core.packetIndex];
	stllVertex *vertex = packet->vertex;
	int marginLeft = part->marginLeft; /* redundant as written */
	int marginRight = part->marginRight; /* redundant as written */
	int marginTop = part->marginTop; /* redundant as written */
	int marginBottom = part->marginBottom; /* redundant as written */
	int centerX, centerY, halfWidth, halfHeight;
	/* Without the edge of a side, the background reaches the middle of where it would be. */
	int extraRight = 0;
	int extraLeft = 0;
	int extraBottom = 0;
	int extraTop = 0;

	if (!pane->yasPane.topEdge)
		extraTop = pane->yasPane.edgeWidth / 4;
	if (!pane->yasPane.bottomEdge)
		extraBottom = pane->yasPane.edgeWidth / 4;
	if (!pane->yasPane.leftEdge)
		extraLeft = pane->yasPane.edgeWidth / 4;
	if (!pane->yasPane.rightEdge)
		extraRight = pane->yasPane.edgeWidth / 4;
	calcGeometry(widget, &marginLeft, &marginRight, &marginTop, &marginBottom, &centerX, &centerY, &halfWidth,
	    &halfHeight);
	SET_COLOR(widget, vertex, centerX, centerY);
	vertex++;
	SET_COLOR(widget, vertex, centerX + halfWidth, centerY - halfHeight - marginTop - extraTop);
	vertex++;
	SET_COLOR(widget, vertex, centerX + halfWidth, centerY - halfHeight);
	vertex++;
	SET_COLOR(widget, vertex, centerX + halfWidth + marginRight + extraRight, centerY - halfHeight);
	vertex++;
	SET_COLOR(widget, vertex, centerX + halfWidth + marginRight + extraRight, centerY + halfHeight);
	vertex++;
	SET_COLOR(widget, vertex, centerX + halfWidth, centerY + halfHeight);
	vertex++;
	SET_COLOR(widget, vertex, centerX + halfWidth, centerY + halfHeight + marginBottom + extraBottom);
	vertex++;
	SET_COLOR(widget, vertex, centerX - halfWidth, centerY + halfHeight + marginBottom + extraBottom);
	vertex++;
	SET_COLOR(widget, vertex, centerX - halfWidth, centerY + halfHeight);
	vertex++;
	SET_COLOR(widget, vertex, centerX - halfWidth - marginLeft - extraLeft, centerY + halfHeight);
	vertex++;
	SET_COLOR(widget, vertex, centerX - halfWidth - marginLeft - extraLeft, centerY - halfHeight);
	vertex++;
	SET_COLOR(widget, vertex, centerX - halfWidth, centerY - halfHeight);
	vertex++;
	SET_COLOR(widget, vertex, centerX - halfWidth, centerY - halfHeight - marginTop - extraTop);
	vertex++;
	SET_COLOR(widget, vertex, centerX + halfWidth, centerY - halfHeight - marginTop - extraTop);
}

static void updateCornerColors(stWidget widget)
{
	stYasPaneWidget pane = (stYasPaneWidget)widget;
	stTyasPanePart *part = &pane->yasPane;
	stTyasPaneBand *band0 = &part->topLeftPacket[pane->core.packetIndex].band[0];
	stTyasPaneBand *band1 = &part->topLeftPacket[pane->core.packetIndex].band[1];
	stTyasPaneBand *band2 = &part->topLeftPacket[pane->core.packetIndex].band[2];
	int colorNumber;
	int i;

/* The vertices of a band alternate between two colors. The other corners get the ones of the top left. */
#define SET_BAND_COLOR(tlBand, n) \
	{ \
		colorNumber = i % 2 + (n); \
		(tlBand)->vertex[i].color.d.R = part->edgeColor.c[colorNumber].r; \
		(tlBand)->vertex[i].color.d.G = part->edgeColor.c[colorNumber].g; \
		(tlBand)->vertex[i].color.d.B = part->edgeColor.c[colorNumber].b; \
		(tlBand)->vertex[i].color.d.A = \
		    pane->core.metaAlphaValue * part->edgeColor.c[colorNumber].a / ST_META_ALPHA_MAX; \
		part->topRightPacket[pane->core.packetIndex].band[n].vertex[i].color.d = \
		    part->bottomLeftPacket[pane->core.packetIndex].band[n].vertex[i].color.d = \
		        part->bottomRightPacket[pane->core.packetIndex].band[n].vertex[i].color.d = \
		            (tlBand)->vertex[i].color.d; \
	}

	for (i = 0; i < sizeof(band0->vertex) / sizeof(band0->vertex[0]); i++) {
		SET_BAND_COLOR(band0, 0);
		SET_BAND_COLOR(band1, 1);
		SET_BAND_COLOR(band2, 2);
	}
}

/* Sets the positions of the edge in a corner. */
#define SET_CORNER_POSITIONS(widget, type, corner, x, y, marginX, marginY, edgeWidth, band0, band1, band2) \
	switch (type) { \
	case stYasCornerSquare: \
		setSquareCornerPositions(widget, corner, x, y, marginX, marginY, edgeWidth, band0, band1, band2); \
		break; \
	case stYasCornerRound: \
		setRoundCornerPositions(widget, corner, x, y, marginX, marginY, edgeWidth, band0, band1, band2); \
		break; \
	case stYasCornerFlareX: \
		setFlareXCornerPositions(widget, corner, x, y, marginX, marginY, edgeWidth, band0, band1, band2); \
		break; \
	case stYasCornerFlareY: \
		setFlareYCornerPositions(widget, corner, x, y, marginX, marginY, edgeWidth, band0, band1, band2); \
		break; \
	}

/* Gives a vertex of the edge the background color of its position, with the alpha of the color of the edge. */
#define SET_EDGE_ALPHA(vertex, point, colorNumber) \
	{ \
		stllVertex *source = point; \
		_stColorInterP4_GsRgb(width, height, &widget->core.backgroundColor, \
		    (__u64)source->position.d.X - widget->core.offsetX, source->position.d.Y - widget->core.offsetY, \
		    &(vertex)->color.d); \
		(vertex)->color.d.A = widget->core.metaAlphaValue * edgeColor->c[colorNumber].a / ST_META_ALPHA_MAX; \
	}

/* Colors the corners of an edge without a color of its own: the positions come first, to find the background. */
static void updateCornerAlpha(stWidget widget)
{
	stYasPaneWidget pane = (stYasPaneWidget)widget;
	stTyasPanePart *part = &pane->yasPane;
	stllVertex points0[NUM_BAND_VERTICES];
	stllVertex points1[NUM_BAND_VERTICES];
	stllVertex points2[NUM_BAND_VERTICES];
	int width, height, edgeWidth;
	int marginLeft, marginRight, marginTop, marginBottom;
	stTcolor4 *edgeColor = &part->edgeColor;
	stllVertex *band0, *band1, *band2;
	int cornerX, cornerY;
	int i;

	marginLeft = part->marginLeft;
	marginRight = part->marginRight;
	marginTop = part->marginTop;
	marginBottom = part->marginBottom;
	width = widget->core.width;
	height = widget->core.height;
	edgeWidth = part->edgeWidth;
	if (width < (marginLeft + marginRight) * 2) {
		marginLeft = marginLeft * width / ((marginLeft + marginRight) * 2);
		marginRight = marginRight * width / ((part->marginLeft + marginRight) * 2);
	}
	if (height < (marginTop + marginBottom) * 2) {
		marginTop = marginTop * height / ((marginTop + marginBottom) * 2);
		marginBottom = marginBottom * height / ((part->marginTop + marginBottom) * 2);
	}

	cornerX = marginLeft * 2;
	cornerY = marginTop * 2;
	SET_CORNER_POSITIONS(widget, pane->yasPane.topLeftCornerType, TOP_LEFT, cornerX, cornerY, marginLeft, marginTop,
	    edgeWidth, points0, points1, points2);
	band0 = part->topLeftPacket[widget->core.packetIndex].band[0].vertex;
	band1 = part->topLeftPacket[widget->core.packetIndex].band[1].vertex;
	band2 = part->topLeftPacket[widget->core.packetIndex].band[2].vertex;
	for (i = 0; i < sizeof(points0) / sizeof(points0[0]); i++) {
		SET_EDGE_ALPHA(band0, &points0[i], i % 2);
		SET_EDGE_ALPHA(band1, &points1[i], i % 2 + 1);
		SET_EDGE_ALPHA(band2, &points2[i], i % 2 + 2);
		band0++;
		band1++;
		band2++;
	}

	cornerX = width - marginRight * 2;
	cornerY = marginTop * 2;
	SET_CORNER_POSITIONS(widget, pane->yasPane.topRightCornerType, TOP_RIGHT, cornerX, cornerY, marginRight,
	    marginTop, edgeWidth, points0, points1, points2);
	band0 = part->topRightPacket[widget->core.packetIndex].band[0].vertex;
	band1 = part->topRightPacket[widget->core.packetIndex].band[1].vertex;
	band2 = part->topRightPacket[widget->core.packetIndex].band[2].vertex;
	for (i = 0; i < sizeof(points0) / sizeof(points0[0]); i++) {
		SET_EDGE_ALPHA(band0, &points0[i], i % 2);
		SET_EDGE_ALPHA(band1, &points1[i], i % 2 + 1);
		SET_EDGE_ALPHA(band2, &points2[i], i % 2 + 2);
		band0++;
		band1++;
		band2++;
	}

	cornerX = marginLeft * 2;
	cornerY = height - marginBottom * 2;
	SET_CORNER_POSITIONS(widget, pane->yasPane.bottomLeftCornerType, BOTTOM_LEFT, cornerX, cornerY, marginLeft,
	    marginBottom, edgeWidth, points0, points1, points2);
	band0 = part->bottomLeftPacket[widget->core.packetIndex].band[0].vertex;
	band1 = part->bottomLeftPacket[widget->core.packetIndex].band[1].vertex;
	band2 = part->bottomLeftPacket[widget->core.packetIndex].band[2].vertex;
	for (i = 0; i < sizeof(points0) / sizeof(points0[0]); i++) {
		SET_EDGE_ALPHA(band0, &points0[i], i % 2);
		SET_EDGE_ALPHA(band1, &points1[i], i % 2 + 1);
		SET_EDGE_ALPHA(band2, &points2[i], i % 2 + 2);
		band0++;
		band1++;
		band2++;
	}

	cornerX = width - marginRight * 2;
	cornerY = height - marginBottom * 2;
	SET_CORNER_POSITIONS(widget, pane->yasPane.bottomRightCornerType, BOTTOM_RIGHT, cornerX, cornerY, marginRight,
	    marginBottom, edgeWidth, points0, points1, points2);
	band0 = part->bottomRightPacket[widget->core.packetIndex].band[0].vertex;
	band1 = part->bottomRightPacket[widget->core.packetIndex].band[1].vertex;
	band2 = part->bottomRightPacket[widget->core.packetIndex].band[2].vertex;
	for (i = 0; i < sizeof(points0) / sizeof(points0[0]); i++) {
		SET_EDGE_ALPHA(band0, &points0[i], i % 2);
		SET_EDGE_ALPHA(band1, &points1[i], i % 2 + 1);
		SET_EDGE_ALPHA(band2, &points2[i], i % 2 + 2);
		band0++;
		band1++;
		band2++;
	}
}

static void updateEdgeColors(stWidget widget)
{
	stTyasPanePart *part = &((stYasPaneWidget)widget)->yasPane;
	stTyasPaneEdgePacket *packet = &part->topEdgePacket[widget->core.packetIndex];
	int colors[NUM_EDGE_VERTICES] = { 0, 0, 1, 1, 2, 2, 3, 3 };
	int i;

	for (i = 0; i < sizeof(packet->vertex) / sizeof(packet->vertex[0]); i++) {
		packet->vertex[i].color.d.R = part->edgeColor.c[colors[i]].r;
		packet->vertex[i].color.d.G = part->edgeColor.c[colors[i]].g;
		packet->vertex[i].color.d.B = part->edgeColor.c[colors[i]].b;
		packet->vertex[i].color.d.A =
		    widget->core.metaAlphaValue * part->edgeColor.c[colors[i]].a / ST_META_ALPHA_MAX;
		part->bottomEdgePacket[widget->core.packetIndex].vertex[i].color.d =
		    part->leftEdgePacket[widget->core.packetIndex].vertex[i].color.d =
		        part->rightEdgePacket[widget->core.packetIndex].vertex[i].color.d =
		            part->topEdgePacket[widget->core.packetIndex].vertex[i].color.d;
	}
}

static void updateEdgeAlpha(stWidget widget)
{
	stTyasPanePart *part = &((stYasPaneWidget)widget)->yasPane;
	int width, height, edgeWidth;
	int marginLeft = part->marginLeft;
	int marginRight = part->marginRight;
	int marginTop = part->marginTop;
	int marginBottom = part->marginBottom;
	stTcolor4 *edgeColor = &part->edgeColor;
	int colors[NUM_EDGE_VERTICES] = { 0, 0, 1, 1, 2, 2, 3, 3 };
	stllVertex points[NUM_EDGE_VERTICES];
	stllVertex *vertex;
	int i;

	width = widget->core.width;
	height = widget->core.height;
	edgeWidth = part->edgeWidth;
	if (width < (marginLeft + marginRight) * 2) {
		marginLeft = marginLeft * width / ((marginLeft + marginRight) * 2);
		marginRight = marginRight * width / ((part->marginLeft + marginRight) * 2);
	}
	if (height < (marginTop + marginBottom) * 2) {
		marginTop = marginTop * height / ((marginTop + marginBottom) * 2);
		marginBottom = marginBottom * height / ((part->marginTop + marginBottom) * 2);
	}

	setEdgePositions(widget, TOP_SIDE, width - marginRight * 2, marginTop, width - marginLeft * 2 - marginRight * 2,
	    edgeWidth, points);
	vertex = part->topEdgePacket[widget->core.packetIndex].vertex;
	for (i = 0; i < sizeof(points) / sizeof(points[0]); i++)
		SET_EDGE_ALPHA(&vertex[i], &points[i], colors[i]);

	setEdgePositions(widget, BOTTOM_SIDE, marginLeft * 2, height - marginBottom,
	    width - marginLeft * 2 - marginRight * 2, edgeWidth, points);
	vertex = part->bottomEdgePacket[widget->core.packetIndex].vertex;
	for (i = 0; i < sizeof(points) / sizeof(points[0]); i++)
		SET_EDGE_ALPHA(&vertex[i], &points[i], colors[i]);

	setEdgePositions(widget, LEFT_SIDE, marginLeft, marginTop * 2, height - marginTop * 2 - marginBottom * 2,
	    edgeWidth, points);
	vertex = part->leftEdgePacket[widget->core.packetIndex].vertex;
	for (i = 0; i < sizeof(points) / sizeof(points[0]); i++)
		SET_EDGE_ALPHA(&vertex[i], &points[i], colors[i]);

	setEdgePositions(widget, RIGHT_SIDE, width - marginRight, height - marginBottom * 2,
	    height - marginTop * 2 - marginBottom * 2, edgeWidth, points);
	vertex = part->rightEdgePacket[widget->core.packetIndex].vertex;
	for (i = 0; i < sizeof(points) / sizeof(points[0]); i++)
		SET_EDGE_ALPHA(&vertex[i], &points[i], colors[i]);
}

static void updatePositions(stWidget widget)
{
	updateBodyPositions(widget);
	updateFanPositions(widget);
	updateCornerPositions(widget);
	updateEdgePositions(widget);
}

static void updateBodyPositions(stWidget widget)
{
	stYasPaneWidget pane = (stYasPaneWidget)widget;
	stTyasPanePart *part = &pane->yasPane;
	stllVertex *vertex = part->bodyPacket[widget->core.packetIndex].vertex;
	int x = widget->core.x + widget->core.borderWidth;
	int y = widget->core.y + widget->core.borderWidth;
	int marginLeft, marginRight, marginTop, marginBottom;
	int centerX, centerY, halfWidth, halfHeight;
	int extraRight = 0;
	int extraLeft = 0;
	int extraBottom = 0;
	int extraTop = 0;

	if (!pane->yasPane.topEdge)
		extraTop = pane->yasPane.edgeWidth / 4;
	if (!pane->yasPane.bottomEdge)
		extraBottom = pane->yasPane.edgeWidth / 4;
	if (!pane->yasPane.leftEdge)
		extraLeft = pane->yasPane.edgeWidth / 4;
	if (!pane->yasPane.rightEdge)
		extraRight = pane->yasPane.edgeWidth / 4;
	calcGeometry(widget, &marginLeft, &marginRight, &marginTop, &marginBottom, &centerX, &centerY, &halfWidth,
	    &halfHeight);
	centerX = centerX + x + widget->core.offsetX;
	centerY = widget->core.offsetY + (centerY + y);
	vertex[0].position.d.X = centerX;
	vertex[0].position.d.Y = centerY;
	vertex[1].position.d.X = centerX + halfWidth;
	vertex[1].position.d.Y = centerY - halfHeight - marginTop - extraTop;
	vertex[2].position.d.X = centerX + halfWidth;
	vertex[2].position.d.Y = centerY - halfHeight;
	vertex[3].position.d.X = centerX + halfWidth + marginRight + extraRight;
	vertex[3].position.d.Y = centerY - halfHeight;
	vertex[4].position.d.X = centerX + halfWidth + marginRight + extraRight;
	vertex[4].position.d.Y = centerY + halfHeight;
	vertex[5].position.d.X = centerX + halfWidth;
	vertex[5].position.d.Y = centerY + halfHeight;
	vertex[6].position.d.X = centerX + halfWidth;
	vertex[6].position.d.Y = centerY + halfHeight + marginBottom + extraBottom;
	vertex[7].position.d.X = centerX - halfWidth;
	vertex[7].position.d.Y = centerY + halfHeight + marginBottom + extraBottom;
	vertex[8].position.d.X = centerX - halfWidth;
	vertex[8].position.d.Y = centerY + halfHeight;
	vertex[9].position.d.X = centerX - halfWidth - marginLeft - extraLeft;
	vertex[9].position.d.Y = centerY + halfHeight;
	vertex[10].position.d.X = centerX - halfWidth - marginLeft - extraLeft;
	vertex[10].position.d.Y = centerY - halfHeight;
	vertex[11].position.d.X = centerX - halfWidth;
	vertex[11].position.d.Y = centerY - halfHeight;
	vertex[12].position.d.X = centerX - halfWidth;
	vertex[12].position.d.Y = centerY - halfHeight - marginTop - extraTop;
	vertex[13].position.d.X = centerX + halfWidth;
	vertex[13].position.d.Y = centerY - halfHeight - marginTop - extraTop;
}

/* Gives the margins and the rectangle inside the four corners. */
static void calcGeometry(stWidget widget, int *marginLeft, int *marginRight, int *marginTop, int *marginBottom,
    int *centerX, int *centerY, int *halfWidth, int *halfHeight)
{
	stTyasPanePart *part = &((stYasPaneWidget)widget)->yasPane;

	*marginLeft = part->marginLeft;
	*marginRight = part->marginRight;
	*marginTop = part->marginTop;
	*marginBottom = part->marginBottom;
	if (widget->core.width < (part->marginLeft + part->marginRight) * 2) {
		*marginLeft = part->marginLeft * widget->core.width / ((part->marginLeft + part->marginRight) * 2);
		*marginRight = part->marginRight * widget->core.width / ((part->marginLeft + part->marginRight) * 2);
	}
	if (widget->core.height < (part->marginTop + part->marginBottom) * 2) {
		*marginTop = part->marginTop * widget->core.height / ((part->marginTop + part->marginBottom) * 2);
		*marginBottom = part->marginBottom * widget->core.height / ((part->marginTop + part->marginBottom) * 2);
	}
	*centerX = *marginLeft - *marginRight + (widget->core.width >> 1);
	*centerY = *marginTop - *marginBottom + (widget->core.height >> 1);
	*halfWidth = (widget->core.width - (*marginLeft + *marginRight) * 2) >> 1;
	*halfHeight = (widget->core.height - (*marginTop + *marginBottom) * 2) >> 1;
}

static __inline__ void setFanColors(stWidget widget, int type, int corner, int x, int y, int marginX, int marginY,
    stllVertex *vertex)
{
	switch (type) {
	case stYasCornerSquare:
		setSquareFanColors(widget, corner, x, y, marginX, marginY, vertex);
		break;
	case stYasCornerRound:
		setRoundFanColors(widget, corner, x, y, marginX, marginY, vertex);
		break;
	case stYasCornerFlareX:
		setFlareXFanColors(widget, corner, x, y, marginX, marginY, vertex);
		break;
	case stYasCornerFlareY:
		setFlareYFanColors(widget, corner, x, y, marginX, marginY, vertex);
		break;
	}
}

static void updateFanColors(stWidget widget)
{
	stYasPaneWidget pane = (stYasPaneWidget)widget;
	stTyasPanePart *part = &pane->yasPane;
	stllVertex *vertex;
	int width = widget->core.width;
	int height = widget->core.height;
	int marginLeft, marginRight, marginTop, marginBottom;
	int centerX, centerY, halfWidth, halfHeight; /* not needed here */

	calcGeometry(widget, &marginLeft, &marginRight, &marginTop, &marginBottom, &centerX, &centerY, &halfWidth,
	    &halfHeight);
	vertex = part->bodyPacket[widget->core.packetIndex].topLeft.vertex;
	setFanColors(widget, pane->yasPane.topLeftCornerType, TOP_LEFT, marginLeft * 2, marginTop * 2, marginLeft,
	    marginTop, vertex);
	vertex = part->bodyPacket[widget->core.packetIndex].topRight.vertex;
	setFanColors(widget, pane->yasPane.topRightCornerType, TOP_RIGHT, width - marginRight * 2, marginTop * 2,
	    marginRight, marginTop, vertex);
	vertex = part->bodyPacket[widget->core.packetIndex].bottomLeft.vertex;
	setFanColors(widget, pane->yasPane.bottomLeftCornerType, BOTTOM_LEFT, marginLeft * 2, height - marginBottom * 2,
	    marginLeft, marginBottom, vertex);
	vertex = part->bodyPacket[widget->core.packetIndex].bottomRight.vertex;
	setFanColors(widget, pane->yasPane.bottomRightCornerType, BOTTOM_RIGHT, width - marginRight * 2,
	    height - marginBottom * 2, marginRight, marginBottom, vertex);
}

static void setSquareFanColors(stWidget widget, int corner, int x, int y, int marginX, int marginY, stllVertex *vertex)
{
	int signX, signY;
	int i;

	switch (corner) {
	case TOP_RIGHT:
		signX = 1;
		signY = -1;
		break;
	case BOTTOM_RIGHT:
		signX = 1;
		signY = 1;
		break;
	case BOTTOM_LEFT:
		signX = -1;
		signY = 1;
		break;
	default:
	case TOP_LEFT:
		signX = -1;
		signY = -1;
		break;
	}
	SET_COLOR(widget, vertex, x, y);
	vertex++;
	for (i = 0; i < NUM_FAN_VERTICES - 4; i++) {
		vertex->color.d = vertex[-1].color.d;
		vertex++;
	}
	SET_COLOR(widget, vertex, x, y + signY * marginY);
	vertex++;
	SET_COLOR(widget, vertex, x + signX * marginX, y + signY * marginY);
	vertex++;
	SET_COLOR(widget, vertex, x + signX * marginX, y);
}

static void setRoundFanColors(stWidget widget, int corner, int x, int y, int marginX, int marginY, stllVertex *vertex)
{
	int startAngle;
	int i;

	switch (corner) {
	case TOP_RIGHT:
		startAngle = -QUARTER_TURN;
		break;
	case BOTTOM_RIGHT:
		startAngle = 0;
		break;
	case BOTTOM_LEFT:
		startAngle = QUARTER_TURN;
		break;
	default:
	case TOP_LEFT:
		startAngle = 2 * QUARTER_TURN;
		break;
	}
	SET_COLOR(widget, vertex, x, y);
	vertex++;
	vertex->color.d = vertex[-1].color.d;
	vertex++;
	vertex->color.d = vertex[-1].color.d;
	vertex++;
	vertex->color.d = vertex[-1].color.d;
	vertex++;
	for (i = 0; i < NUM_CURVE_POINTS; i++) {
		int angle = startAngle + CURVE_ANGLE(i);

		SET_COLOR(widget, vertex, x + (int)(marginX * _stGetTableCos(angle)),
		    y + (int)(marginY * _stGetTableSin(angle)));
		vertex++;
	}
}

static void setFlareXFanColors(stWidget widget, int corner, int x, int y, int marginX, int marginY, stllVertex *vertex)
{
	stYasPaneWidget pane = (stYasPaneWidget)widget;
	int signX, signY;
	int extra;
	int sideY;
	int numPoints = NUM_CURVE_POINTS;
	int i;

	switch (corner) {
	case TOP_RIGHT:
		signX = 1;
		signY = -1;
		if (!pane->yasPane.topEdge)
			extra = 1;
		else
			extra = 0;
		break;
	case BOTTOM_RIGHT:
		signX = 1;
		signY = 1;
		if (!pane->yasPane.bottomEdge)
			extra = 1;
		else
			extra = 0;
		break;
	case BOTTOM_LEFT:
		signX = -1;
		signY = 1;
		if (!pane->yasPane.bottomEdge)
			extra = 1;
		else
			extra = 0;
		break;
	default:
	case TOP_LEFT:
		signX = -1;
		signY = -1;
		if (!pane->yasPane.topEdge)
			extra = 1;
		else
			extra = 0;
		break;
	}
	if (extra)
		extra = pane->yasPane.edgeWidth / 4;
	sideY = marginY + extra;
	SET_COLOR(widget, vertex, x + signX * marginX, y + signY * sideY);
	vertex++;
	SET_COLOR(widget, vertex, x, y + signY * sideY);
	vertex++;
	SET_COLOR(widget, vertex, x, y);
	vertex++;
	x += signX * (marginX << 1);
	i = 0;
	do {
		SET_COLOR(widget, vertex,
		    x - signX * (int)(marginX * _stGetTableCos(i * QUARTER_TURN / (numPoints - 1))),
		    y + signY * (int)(marginY * _stGetTableSin(i * QUARTER_TURN / (numPoints - 1))));
		vertex++;
	} while (++i < numPoints);
	SET_COLOR(widget, vertex, x, y + signY * sideY);
}

static void setFlareYFanColors(stWidget widget, int corner, int x, int y, int marginX, int marginY, stllVertex *vertex)
{
	stYasPaneWidget pane = (stYasPaneWidget)widget;
	int signX, signY;
	int extra;
	int sideX;
	int numPoints = NUM_CURVE_POINTS;
	int i;

	switch (corner) {
	case TOP_RIGHT:
		signX = 1;
		signY = -1;
		if (!pane->yasPane.rightEdge)
			extra = 1;
		else
			extra = 0;
		break;
	case BOTTOM_RIGHT:
		signX = 1;
		signY = 1;
		if (!pane->yasPane.rightEdge)
			extra = 1;
		else
			extra = 0;
		break;
	case BOTTOM_LEFT:
		signX = -1;
		signY = 1;
		if (!pane->yasPane.leftEdge)
			extra = 1;
		else
			extra = 0;
		break;
	default:
	case TOP_LEFT:
		signX = -1;
		signY = -1;
		if (!pane->yasPane.leftEdge)
			extra = 1;
		else
			extra = 0;
		break;
	}
	if (extra)
		extra = pane->yasPane.edgeWidth / 4;
	sideX = marginX + extra;
	SET_COLOR(widget, vertex, x + signX * sideX, y + signY * marginY);
	vertex++;
	SET_COLOR(widget, vertex, x + signX * sideX, y);
	vertex++;
	SET_COLOR(widget, vertex, x, y);
	vertex++;
	y += signY * (marginY << 1);
	i = 0;
	do {
		SET_COLOR(widget, vertex,
		    x + signX * (int)(marginX * _stGetTableCos(i * QUARTER_TURN / (numPoints - 1) - QUARTER_TURN)),
		    y + signY * (int)(marginY * _stGetTableSin(i * QUARTER_TURN / (numPoints - 1) - QUARTER_TURN)));
		vertex++;
	} while (++i < numPoints);
	SET_COLOR(widget, vertex, x + signX * sideX, y);
}

static __inline__ void setFanPositions(stWidget widget, int type, int corner, int x, int y, int marginX, int marginY,
    stllVertex *vertex)
{
	switch (type) {
	case stYasCornerSquare:
		setSquareFanPositions(widget, corner, x, y, marginX, marginY, vertex);
		break;
	case stYasCornerRound:
		setRoundFanPositions(widget, corner, x, y, marginX, marginY, vertex);
		break;
	case stYasCornerFlareX:
		setFlareXFanPositions(widget, corner, x, y, marginX, marginY, vertex);
		break;
	case stYasCornerFlareY:
		setFlareYFanPositions(widget, corner, x, y, marginX, marginY, vertex);
		break;
	}
}

static void updateFanPositions(stWidget widget)
{
	stYasPaneWidget pane = (stYasPaneWidget)widget;
	stTyasPanePart *part = &pane->yasPane;
	stllVertex *vertex;
	int cornerX, cornerY;
	int x, y, width, height;
	int marginLeft, marginRight, marginTop, marginBottom;

	marginLeft = part->marginLeft;
	marginRight = part->marginRight;
	marginTop = part->marginTop;
	marginBottom = part->marginBottom;
	x = widget->core.x + widget->core.borderWidth;
	y = widget->core.y + widget->core.borderWidth;
	width = widget->core.width;
	height = widget->core.height;
	FIT_MARGINS(part, marginLeft, marginRight, width);
	FIT_MARGINS(part, marginTop, marginBottom, height);

	cornerX = x + marginLeft * 2;
	cornerY = y + marginTop * 2;
	vertex = part->bodyPacket[widget->core.packetIndex].topLeft.vertex;
	setFanPositions(widget, pane->yasPane.topLeftCornerType, TOP_LEFT, cornerX, cornerY, marginLeft, marginTop,
	    vertex);

	cornerX = x + width - marginRight * 2;
	cornerY = y + marginTop * 2;
	vertex = part->bodyPacket[widget->core.packetIndex].topRight.vertex;
	setFanPositions(widget, pane->yasPane.topRightCornerType, TOP_RIGHT, cornerX, cornerY, marginRight, marginTop,
	    vertex);

	cornerX = x + marginLeft * 2;
	cornerY = y + height - marginBottom * 2;
	vertex = part->bodyPacket[widget->core.packetIndex].bottomLeft.vertex;
	setFanPositions(widget, pane->yasPane.bottomLeftCornerType, BOTTOM_LEFT, cornerX, cornerY, marginLeft,
	    marginBottom, vertex);

	cornerX = x + width - marginRight * 2;
	cornerY = y + height - marginBottom * 2;
	vertex = part->bodyPacket[widget->core.packetIndex].bottomRight.vertex;
	setFanPositions(widget, pane->yasPane.bottomRightCornerType, BOTTOM_RIGHT, cornerX, cornerY, marginRight,
	    marginBottom, vertex);
}

static void setSquareFanPositions(stWidget widget, int corner, int x, int y, int marginX, int marginY,
    stllVertex *vertex)
{
	int signX, signY;
	int i;

	switch (corner) {
	case TOP_RIGHT:
		signX = 1;
		signY = -1;
		break;
	case BOTTOM_RIGHT:
		signX = 1;
		signY = 1;
		break;
	case BOTTOM_LEFT:
		signX = -1;
		signY = 1;
		break;
	default:
	case TOP_LEFT:
		signX = -1;
		signY = -1;
		break;
	}
	SET_POSITION(widget, vertex, x, y);
	vertex++;
	for (i = 0; i < NUM_FAN_VERTICES - 4; i++) {
		vertex->position.d = vertex[-1].position.d;
		vertex++;
	}
	SET_POSITION(widget, vertex, x, y + signY * marginY);
	vertex++;
	SET_POSITION(widget, vertex, x + signX * marginX, y + signY * marginY);
	vertex++;
	SET_POSITION(widget, vertex, x + signX * marginX, y);
}

static void setRoundFanPositions(stWidget widget, int corner, int x, int y, int marginX, int marginY,
    stllVertex *vertex)
{
	int startAngle;
	int i;

	switch (corner) {
	case TOP_RIGHT:
		startAngle = -QUARTER_TURN;
		break;
	case BOTTOM_RIGHT:
		startAngle = 0;
		break;
	case BOTTOM_LEFT:
		startAngle = QUARTER_TURN;
		break;
	default:
	case TOP_LEFT:
		startAngle = 2 * QUARTER_TURN;
		break;
	}
	SET_POSITION(widget, vertex, x, y);
	vertex++;
	vertex->position.d = vertex[-1].position.d;
	vertex++;
	vertex->position.d = vertex[-1].position.d;
	vertex++;
	vertex->position.d = vertex[-1].position.d;
	vertex++;
	for (i = 0; i < NUM_CURVE_POINTS; i++) {
		int angle = startAngle + CURVE_ANGLE(i);

		SET_POSITION(widget, vertex, x + (int)(marginX * _stGetTableCos(angle)),
		    y + (int)(marginY * _stGetTableSin(angle)));
		vertex++;
	}
}

static void setFlareXFanPositions(stWidget widget, int corner, int x, int y, int marginX, int marginY,
    stllVertex *vertex)
{
	stYasPaneWidget pane = (stYasPaneWidget)widget;
	int signX, signY;
	int extra;
	int sideY;
	int numPoints = NUM_CURVE_POINTS;
	int i;

	switch (corner) {
	case TOP_RIGHT:
		signX = 1;
		signY = -1;
		if (!pane->yasPane.topEdge)
			extra = 1;
		else
			extra = 0;
		break;
	case BOTTOM_RIGHT:
		signX = 1;
		signY = 1;
		if (!pane->yasPane.bottomEdge)
			extra = 1;
		else
			extra = 0;
		break;
	case BOTTOM_LEFT:
		signX = -1;
		signY = 1;
		if (!pane->yasPane.bottomEdge)
			extra = 1;
		else
			extra = 0;
		break;
	default:
	case TOP_LEFT:
		signX = -1;
		signY = -1;
		if (!pane->yasPane.topEdge)
			extra = 1;
		else
			extra = 0;
		break;
	}
	if (extra)
		extra = pane->yasPane.edgeWidth / 4;
	sideY = marginY + extra;
	SET_POSITION(widget, vertex, x + signX * marginX, y + signY * sideY);
	vertex++;
	SET_POSITION(widget, vertex, x, y + signY * sideY);
	vertex++;
	SET_POSITION(widget, vertex, x, y);
	vertex++;
	x += signX * (marginX << 1);
	i = 0;
	do {
		SET_POSITION(widget, vertex,
		    x - signX * (int)(marginX * _stGetTableCos(i * QUARTER_TURN / (numPoints - 1))),
		    y + signY * (int)(marginY * _stGetTableSin(i * QUARTER_TURN / (numPoints - 1))));
		vertex++;
	} while (++i < numPoints);
	vertex->position.d.X = vertex[-1].position.d.X;
	vertex->position.d.Y = widget->core.offsetY + (y + signY * sideY);
}

static void setFlareYFanPositions(stWidget widget, int corner, int x, int y, int marginX, int marginY,
    stllVertex *vertex)
{
	stYasPaneWidget pane = (stYasPaneWidget)widget;
	int signX, signY;
	int extra;
	int sideX;
	int numPoints = NUM_CURVE_POINTS;
	int i;

	switch (corner) {
	case TOP_RIGHT:
		signX = 1;
		signY = -1;
		if (!pane->yasPane.rightEdge)
			extra = 1;
		else
			extra = 0;
		break;
	case BOTTOM_RIGHT:
		signX = 1;
		signY = 1;
		if (!pane->yasPane.rightEdge)
			extra = 1;
		else
			extra = 0;
		break;
	case BOTTOM_LEFT:
		signX = -1;
		signY = 1;
		if (!pane->yasPane.leftEdge)
			extra = 1;
		else
			extra = 0;
		break;
	default:
	case TOP_LEFT:
		signX = -1;
		signY = -1;
		if (!pane->yasPane.leftEdge)
			extra = 1;
		else
			extra = 0;
		break;
	}
	if (extra)
		extra = pane->yasPane.edgeWidth / 4;
	sideX = marginX + extra;
	SET_POSITION(widget, vertex, x + signX * sideX, y + signY * marginY);
	vertex++;
	SET_POSITION(widget, vertex, x + signX * sideX, y);
	vertex++;
	SET_POSITION(widget, vertex, x, y);
	vertex++;
	y += signY * (marginY << 1);
	i = 0;
	do {
		SET_POSITION(widget, vertex,
		    x + signX * (int)(marginX * _stGetTableCos(i * QUARTER_TURN / (numPoints - 1) - QUARTER_TURN)),
		    y + signY * (int)(marginY * _stGetTableSin(i * QUARTER_TURN / (numPoints - 1) - QUARTER_TURN)));
		vertex++;
	} while (++i < numPoints);
	vertex->position.d.X = widget->core.offsetX + (x + signX * sideX);
	vertex->position.d.Y = vertex[-1].position.d.Y;
}

static void updateCornerPositions(stWidget widget)
{
	stYasPaneWidget pane = (stYasPaneWidget)widget;
	stTyasPanePart *part = &pane->yasPane;
	stllVertex *band0, *band1, *band2;
	int cornerX, cornerY;
	int x, y, width, height, edgeWidth;
	int marginLeft, marginRight, marginTop, marginBottom;

	marginLeft = part->marginLeft;
	marginRight = part->marginRight;
	marginTop = part->marginTop;
	marginBottom = part->marginBottom;
	x = widget->core.x + widget->core.borderWidth;
	y = widget->core.y + widget->core.borderWidth;
	width = widget->core.width;
	height = widget->core.height;
	edgeWidth = part->edgeWidth;
	FIT_MARGINS(part, marginLeft, marginRight, width);
	FIT_MARGINS(part, marginTop, marginBottom, height);
	band0 = part->topLeftPacket[widget->core.packetIndex].band[0].vertex;
	band1 = part->topLeftPacket[widget->core.packetIndex].band[1].vertex;
	band2 = part->topLeftPacket[widget->core.packetIndex].band[2].vertex;
	cornerX = x + marginLeft * 2;
	cornerY = y + marginTop * 2;
	SET_CORNER_POSITIONS(widget, pane->yasPane.topLeftCornerType, TOP_LEFT, cornerX, cornerY, marginLeft, marginTop,
	    edgeWidth, band0, band1, band2);
	band0 = part->topRightPacket[widget->core.packetIndex].band[0].vertex;
	band1 = part->topRightPacket[widget->core.packetIndex].band[1].vertex;
	band2 = part->topRightPacket[widget->core.packetIndex].band[2].vertex;
	cornerX = x + width - marginRight * 2;
	cornerY = y + marginTop * 2;
	SET_CORNER_POSITIONS(widget, pane->yasPane.topRightCornerType, TOP_RIGHT, cornerX, cornerY, marginRight,
	    marginTop, edgeWidth, band0, band1, band2);
	band0 = part->bottomLeftPacket[widget->core.packetIndex].band[0].vertex;
	band1 = part->bottomLeftPacket[widget->core.packetIndex].band[1].vertex;
	band2 = part->bottomLeftPacket[widget->core.packetIndex].band[2].vertex;
	cornerX = x + marginLeft * 2;
	cornerY = y + height - marginBottom * 2;
	SET_CORNER_POSITIONS(widget, pane->yasPane.bottomLeftCornerType, BOTTOM_LEFT, cornerX, cornerY, marginLeft,
	    marginBottom, edgeWidth, band0, band1, band2);
	band0 = part->bottomRightPacket[widget->core.packetIndex].band[0].vertex;
	band1 = part->bottomRightPacket[widget->core.packetIndex].band[1].vertex;
	band2 = part->bottomRightPacket[widget->core.packetIndex].band[2].vertex;
	cornerX = x + width - marginRight * 2;
	cornerY = y + height - marginBottom * 2;
	SET_CORNER_POSITIONS(widget, pane->yasPane.bottomRightCornerType, BOTTOM_RIGHT, cornerX, cornerY, marginRight,
	    marginBottom, edgeWidth, band0, band1, band2);
}

/* Adds a vertex to each side of the three bands: the four lines of the edge. */
#define ADD_CORNER_POINTS(x0, y0, x1, y1, x2, y2, x3, y3) \
	{ \
		SET_POSITION(widget, band0, x0, y0); \
		band0++; \
		SET_POSITION(widget, band0, x1, y1); \
		*band1++ = *band0++; \
		SET_POSITION(widget, band1, x2, y2); \
		*band2++ = *band1++; \
		SET_POSITION(widget, band2, x3, y3); \
		band2++; \
	}

/* Repeats the last vertices, up to the size of the packet. */
#define FILL_CORNER_POINTS(count) \
	{ \
		stllVertex *last0 = band0 - 1; \
		stllVertex *last1 = band1 - 1; \
		stllVertex *last2 = band2 - 1; \
		int i; \
\
		for (i = 0; i < (count); i++) { \
			*band0++ = *last0; \
			*band1++ = *last1; \
			*band2++ = *last2; \
		} \
	}

static void setSquareCornerPositions(stWidget widget, int corner, int x, int y, int marginX, int marginY, int edgeWidth,
    stllVertex *band0, stllVertex *band1, stllVertex *band2)
{
	int signX, signY;

	switch (corner) {
	case TOP_RIGHT:
		signX = 1;
		signY = -1;
		break;
	case BOTTOM_RIGHT:
		signX = 1;
		signY = 1;
		break;
	case BOTTOM_LEFT:
		signX = -1;
		signY = 1;
		break;
	default:
	case TOP_LEFT:
		signX = -1;
		signY = -1;
		break;
	}
	ADD_CORNER_POINTS(x, y + signY * (marginY - edgeWidth / 4), x, y + signY * marginY, x,
	    y + signY * (marginY + edgeWidth / 2), x, y + signY * (marginY + (edgeWidth - edgeWidth / 4)));
	ADD_CORNER_POINTS(x + signX * (marginX - edgeWidth / 4), y + signY * (marginY - edgeWidth / 4),
	    x + signX * marginX, y + signY * marginY, x + signX * (marginX + edgeWidth / 2),
	    y + signY * (marginY + edgeWidth / 2), x + signX * (marginX + (edgeWidth - edgeWidth / 4)),
	    y + signY * (marginY + (edgeWidth - edgeWidth / 4)));
	ADD_CORNER_POINTS(x + signX * (marginX - edgeWidth / 4), y, x + signX * marginX, y,
	    x + signX * (marginX + edgeWidth / 2), y, x + signX * (marginX + (edgeWidth - edgeWidth / 4)), y);
	FILL_CORNER_POINTS(NUM_BAND_VERTICES - 6);
}

static void setRoundCornerPositions(stWidget widget, int corner, int x, int y, int marginX, int marginY, int edgeWidth,
    stllVertex *band0, stllVertex *band1, stllVertex *band2)
{
	int startAngle;
	int innerX, middleX, outerX;
	int innerY, middleY, outerY;
	int i;

	switch (corner) {
	case TOP_RIGHT:
		startAngle = -QUARTER_TURN;
		break;
	case BOTTOM_RIGHT:
		startAngle = 0;
		break;
	case BOTTOM_LEFT:
		startAngle = QUARTER_TURN;
		break;
	default:
	case TOP_LEFT:
		startAngle = 2 * QUARTER_TURN;
		break;
	}
	innerX = marginX - edgeWidth / 4;
	middleX = marginX + edgeWidth / 2;
	outerX = marginX + (edgeWidth - edgeWidth / 4);
	innerY = marginY - edgeWidth / 4;
	middleY = marginY + edgeWidth / 2;
	outerY = marginY + (edgeWidth - edgeWidth / 4);
	for (i = 0; i < NUM_CURVE_POINTS; i++) {
		int angle = startAngle + CURVE_ANGLE(i);

		ADD_CORNER_POINTS(x + (int)(innerX * _stGetTableCos(angle)), y + (int)(innerY * _stGetTableSin(angle)),
		    x + (int)(marginX * _stGetTableCos(angle)), y + (int)(marginY * _stGetTableSin(angle)),
		    x + (int)(middleX * _stGetTableCos(angle)), y + (int)(middleY * _stGetTableSin(angle)),
		    x + (int)(outerX * _stGetTableCos(angle)), y + (int)(outerY * _stGetTableSin(angle)));
	}
	FILL_CORNER_POINTS(NUM_BAND_VERTICES - 2 * NUM_CURVE_POINTS);
}

static void setFlareXCornerPositions(stWidget widget, int corner, int x, int y, int marginX, int marginY, int edgeWidth,
    stllVertex *band0, stllVertex *band1, stllVertex *band2)
{
	int signX, signY;
	int innerX, middleX, outerX;
	int innerY, middleY, outerY;
	int i;

	switch (corner) {
	case TOP_RIGHT:
		signX = 1;
		signY = -1;
		break;
	case BOTTOM_RIGHT:
		signX = 1;
		signY = 1;
		break;
	case BOTTOM_LEFT:
		signX = -1;
		signY = 1;
		break;
	default:
	case TOP_LEFT:
		signX = -1;
		signY = -1;
		break;
	}
	outerX = marginX + edgeWidth / 4;
	middleX = marginX - edgeWidth / 2;
	innerX = marginX - (edgeWidth - edgeWidth / 4);
	outerY = marginY + edgeWidth / 4;
	middleY = marginY - edgeWidth / 2;
	innerY = marginY - (edgeWidth - edgeWidth / 4);
	x += signX * (marginX << 1);
	for (i = 0; i < NUM_CURVE_POINTS; i++) {
		int angle = CURVE_ANGLE(i);

		ADD_CORNER_POINTS(x - signX * (int)(outerX * _stGetTableCos(angle)),
		    y + signY * (int)(outerY * _stGetTableSin(angle)),
		    x - signX * (int)(marginX * _stGetTableCos(angle)),
		    y + signY * (int)(marginY * _stGetTableSin(angle)),
		    x - signX * (int)(middleX * _stGetTableCos(angle)),
		    y + signY * (int)(middleY * _stGetTableSin(angle)),
		    x - signX * (int)(innerX * _stGetTableCos(angle)),
		    y + signY * (int)(innerY * _stGetTableSin(angle)));
	}
	FILL_CORNER_POINTS(NUM_BAND_VERTICES - 2 * NUM_CURVE_POINTS);
}

static void setFlareYCornerPositions(stWidget widget, int corner, int x, int y, int marginX, int marginY, int edgeWidth,
    stllVertex *band0, stllVertex *band1, stllVertex *band2)
{
	int signX, signY;
	int innerX, middleX, outerX;
	int innerY, middleY, outerY;
	int i;

	switch (corner) {
	case TOP_RIGHT:
		signX = 1;
		signY = -1;
		break;
	case BOTTOM_RIGHT:
		signX = 1;
		signY = 1;
		break;
	case BOTTOM_LEFT:
		signX = -1;
		signY = 1;
		break;
	default:
	case TOP_LEFT:
		signX = -1;
		signY = -1;
		break;
	}
	outerX = marginX + edgeWidth / 4;
	middleX = marginX - edgeWidth / 2;
	innerX = marginX - (edgeWidth - edgeWidth / 4);
	outerY = marginY + edgeWidth / 4;
	middleY = marginY - edgeWidth / 2;
	innerY = marginY - (edgeWidth - edgeWidth / 4);
	y += signY * (marginY << 1);
	for (i = 0; i < NUM_CURVE_POINTS; i++) {
		int angle = CURVE_ANGLE(i) - QUARTER_TURN;

		ADD_CORNER_POINTS(x + signX * (int)(outerX * _stGetTableCos(angle)),
		    y + signY * (int)(outerY * _stGetTableSin(angle)),
		    x + signX * (int)(marginX * _stGetTableCos(angle)),
		    y + signY * (int)(marginY * _stGetTableSin(angle)),
		    x + signX * (int)(middleX * _stGetTableCos(angle)),
		    y + signY * (int)(middleY * _stGetTableSin(angle)),
		    x + signX * (int)(innerX * _stGetTableCos(angle)),
		    y + signY * (int)(innerY * _stGetTableSin(angle)));
	}
	FILL_CORNER_POINTS(NUM_BAND_VERTICES - 2 * NUM_CURVE_POINTS);
}

static void updateEdgePositions(stWidget widget)
{
	stTyasPanePart *part = &((stYasPaneWidget)widget)->yasPane;
	int x, y, width, height, edgeWidth;
	int marginLeft, marginRight, marginTop, marginBottom;

	marginLeft = part->marginLeft;
	marginRight = part->marginRight;
	marginTop = part->marginTop;
	marginBottom = part->marginBottom;
	x = widget->core.x + widget->core.borderWidth;
	y = widget->core.y + widget->core.borderWidth;
	width = widget->core.width;
	height = widget->core.height;
	edgeWidth = part->edgeWidth;
	FIT_MARGINS(part, marginLeft, marginRight, width);
	FIT_MARGINS(part, marginTop, marginBottom, height);
	setEdgePositions(widget, TOP_SIDE, x + width - marginRight * 2, y + marginTop,
	    width - marginLeft * 2 - marginRight * 2, edgeWidth, part->topEdgePacket[widget->core.packetIndex].vertex);
	setEdgePositions(widget, BOTTOM_SIDE, x + marginLeft * 2, y + height - marginBottom,
	    width - marginLeft * 2 - marginRight * 2, edgeWidth,
	    part->bottomEdgePacket[widget->core.packetIndex].vertex);
	setEdgePositions(widget, LEFT_SIDE, x + marginLeft, y + marginTop * 2,
	    height - marginTop * 2 - marginBottom * 2, edgeWidth,
	    part->leftEdgePacket[widget->core.packetIndex].vertex);
	setEdgePositions(widget, RIGHT_SIDE, x + width - marginRight, y + height - marginBottom * 2,
	    height - marginTop * 2 - marginBottom * 2, edgeWidth,
	    part->rightEdgePacket[widget->core.packetIndex].vertex);
}

/* Sets the positions of the edge along a side, from the inside out; (x, y) is the end of the side going clockwise. */
static void setEdgePositions(stWidget widget, int side, int x, int y, int length, int edgeWidth, stllVertex *vertex)
{
	int x0, x1, x2, x3, x4, x5, x6, x7;
	int y0, y1, y2, y3, y4, y5, y6, y7;

	switch (side) {
	case TOP_SIDE:
		x1 = x3 = x5 = x7 = x - length;
		x0 = x2 = x4 = x6 = x;
		y0 = y1 = y + edgeWidth / 4;
		y2 = y3 = y;
		y4 = y5 = y - edgeWidth / 2;
		y6 = y7 = y - (edgeWidth - edgeWidth / 4);
		break;
	case BOTTOM_SIDE:
		x1 = x3 = x5 = x7 = x + length;
		x0 = x2 = x4 = x6 = x;
		y0 = y1 = y - edgeWidth / 4;
		y2 = y3 = y;
		y4 = y5 = y + edgeWidth / 2;
		y6 = y7 = y + (edgeWidth - edgeWidth / 4);
		break;
	case LEFT_SIDE:
		y1 = y3 = y5 = y7 = y + length;
		y0 = y2 = y4 = y6 = y;
		x0 = x1 = x + edgeWidth / 4;
		x2 = x3 = x;
		x4 = x5 = x - edgeWidth / 2;
		x6 = x7 = x - (edgeWidth - edgeWidth / 4);
		break;
	default:
	case RIGHT_SIDE:
		y1 = y3 = y5 = y7 = y - length;
		y0 = y2 = y4 = y6 = y;
		x0 = x1 = x - edgeWidth / 4;
		x2 = x3 = x;
		x4 = x5 = x + edgeWidth / 2;
		x6 = x7 = x + (edgeWidth - edgeWidth / 4);
		break;
	}
	SET_POSITION(widget, vertex, x0, y0);
	vertex++;
	SET_POSITION(widget, vertex, x1, y1);
	vertex++;
	SET_POSITION(widget, vertex, x2, y2);
	vertex++;
	SET_POSITION(widget, vertex, x3, y3);
	vertex++;
	SET_POSITION(widget, vertex, x4, y4);
	vertex++;
	SET_POSITION(widget, vertex, x5, y5);
	vertex++;
	SET_POSITION(widget, vertex, x6, y6);
	vertex++;
	SET_POSITION(widget, vertex, x7, y7);
}
