/*
 * stPrimitive, the superclass of the widgets without children: colors and shadows for the subclasses, and a frame
 * around the widget that has the focus.
 */

#include "stP.h"

static void initPackets(stWidget widget);
static void initHighlightPacket(stWidget widget);
static void updateColors(stWidget widget);
static void updateHighlightColor(stWidget widget);
static void updatePositions(stWidget widget);
static void updateHighlightPosition(stWidget widget);

static void classInitialize(void);
static void classPartInitialize(stWidgetClass widgetClass);
static void initialize(stWidget widget, stWidget parent, stTarg *args, int numArgs);
static void destroy(stWidget widget, stWidget topLevelShell);
static void draw(stWidget widget);
static void updatePacket(stWidget widget);
static int setValues(stWidget widget, stWidget updated, stWidget old, stTarg *args, int numArgs);

/* The default values of the resources. */
static const stTcolor1 defaultHighlightColor = { 0xC0, 0xC0, 0xC0, 0x80 };
static const int defaultHighlightThickness = 2 << 4;
static const int defaultHighlightOnEnter = 1;
static const stTcolor1 defaultForegroundColor = { 0x80, 0x80, 0x80, 0x80 };
static const int defaultShadowThickness = 2 << 4;
static const stTcolor4 defaultShadowColor = {
	{
	    { 0x10, 0x10, 0x10, 0x80 },
	    { 0x10, 0x10, 0x10, 0x80 },
	    { 0x10, 0x10, 0x10, 0x80 },
	    { 0x10, 0x10, 0x10, 0x80 },
	},
};
static const int defaultTopShadowValue = 0x30;
static const int defaultBottomShadowValue = 0x30;
static const int defaultShadowShadeType = 0;
static const int defaultUserData = 0;
static const u_int defaultFocusAnimationStep = 10;
static const unsigned long long defaultEventMask = ST_EVENT_MASK_ALL & ~ST_EVENT_MASK(stEventMouseWheelRotate);
static const int defaultCallback = 0; /* unused, but part of the layout */

static const stTcolor1 *defaultHighlightColor_p = &defaultHighlightColor;
static const stTcolor1 *defaultForegroundColor_p = &defaultForegroundColor;
static const stTcolor4 *defaultShadowColor_p = &defaultShadowColor;

static stwResource resources[] = {
	STW_RESOURCE(stNhighlightColor, color1, stTprimitiveRec, primitive.highlightColor, &defaultHighlightColor_p),
	STW_RESOURCE(stNhighlightThickness, pvalue, stTprimitiveRec, primitive.highlightThickness,
	    &defaultHighlightThickness),
	STW_RESOURCE(stNhighlightThickness16, pvalue16, stTprimitiveRec, primitive.highlightThickness,
	    &defaultHighlightThickness),
	STW_RESOURCE(stNhightlightOnEnter, bool, stTprimitiveRec, primitive.highlightOnEnter, &defaultHighlightOnEnter),
	STW_RESOURCE_SIZE(stNforegroundColor, color1, sizeof(stTcolor4), stTprimitiveRec, primitive.foregroundColor,
	    &defaultForegroundColor_p),
	STW_RESOURCE(stNshadowThickness, pvalue, stTprimitiveRec, primitive.shadowThickness, &defaultShadowThickness),
	STW_RESOURCE(stNshadowThickness16, pvalue16, stTprimitiveRec, primitive.shadowThickness,
	    &defaultShadowThickness),
	STW_RESOURCE_SIZE(stNshadowColor, color1, sizeof(stTcolor4), stTprimitiveRec, primitive.shadowColor,
	    &defaultShadowColor_p),
	STW_RESOURCE(stNtopShadowValue, cvalue, stTprimitiveRec, primitive.topShadowValue, &defaultTopShadowValue),
	STW_RESOURCE(stNbottomShadowValue, cvalue, stTprimitiveRec, primitive.bottomShadowValue,
	    &defaultBottomShadowValue),
	STW_RESOURCE(stNshadowShadeType, switch, stTprimitiveRec, primitive.shadowShadeType, &defaultShadowShadeType),
	STW_RESOURCE(stNuserData, pointer, stTprimitiveRec, primitive.userData, &defaultUserData),
	STW_RESOURCE(stNfocusAnimationStep, uivalue, stTprimitiveRec, primitive.focusAnimationStep,
	    &defaultFocusAnimationStep),
	STW_RESOURCE(stNeventMask, ulvalue, stTprimitiveRec, core.eventMask, &defaultEventMask),
};

stTprimitiveClassRec st_primitiveClassRec = {
	{
	    (stWidgetClass)&st_coreClassRec,
	    "stPrimitive",
	    sizeof(stTprimitiveRec),
	    classInitialize,
	    classPartInitialize,
	    0,
	    NULL,
	    NULL,
	    initialize,
	    destroy,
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
};

stWidgetClass st_primitiveClass = (stWidgetClass)&st_primitiveClassRec;

stWidget stCreatePrimitive(stWidget parent, const char *name, stTarg *args, int numArgs)
{
	return _stCreateWidget(st_primitiveClass, parent, name, args, numArgs);
}

static void classInitialize(void)
{}

static void classPartInitialize(stWidgetClass widgetClass)
{
	stTprimitiveClassRec *primitiveClass = (stTprimitiveClassRec *)widgetClass;

	_stInitVirtualFunction(widgetClass, (void **)&primitiveClass->primitive, ST_NUM_EMPTY_METHODS);
}

static void initialize(stWidget widget, stWidget parent, stTarg *args, int numArgs)
{
	stPrimitiveWidget primitive = (stPrimitiveWidget)widget;

	initPackets(widget);
	stwInterpolation__Init(&primitive->primitive.focusAnimator);
	stwInterpolation__Reset(&primitive->primitive.focusAnimator);
	stwInterpolation__SetStep(&primitive->primitive.focusAnimator, primitive->primitive.focusAnimationStep);
	primitive->primitive.isFocusAnimating = 0;
	primitive->primitive.noFocusColor = primitive->primitive.highlightColor;
	primitive->primitive.noFocusColor.a = 0;
	primitive->primitive.drawColor = primitive->primitive.noFocusColor;
}

static void destroy(stWidget widget, stWidget topLevelShell)
{}

static void draw(stWidget widget)
{
	stPrimitiveWidget primitive = (stPrimitiveWidget)widget;
	stTcolor1 *from, *to;

	if (primitive->core.hadFocus != primitive->core.hasFocus) {
		stwInterpolation__Reset(&primitive->primitive.focusAnimator);
		primitive->primitive.isFocusAnimating = 1;
	}
	CORE_METHODS.draw(widget);
	if (primitive->primitive.isFocusAnimating) {
		if (primitive->core.sensitive && primitive->core.hasFocus) {
			from = &primitive->primitive.noFocusColor;
			to = &primitive->primitive.highlightColor;
		} else {
			from = &primitive->primitive.highlightColor;
			to = &primitive->primitive.noFocusColor;
		}
		stwInterpolation__GetValue_stTcolor1(&primitive->primitive.focusAnimator,
		    &primitive->primitive.drawColor, from, to);
		updateHighlightColor(widget);
		if (primitive->primitive.isFocusAnimating
		    && stwInterpolation__Next(&primitive->primitive.focusAnimator))
			primitive->primitive.isFocusAnimating = 0;
	}
	if (primitive->primitive.isFocusAnimating || (primitive->core.sensitive && primitive->core.hasFocus))
		stllDma__AddRefGifData(&primitive->primitive.packet[primitive->core.packetIndex ^ 1],
		    sizeof(stThighlightPacket) / 16);
}

static void updatePacket(stWidget widget)
{
	CORE_METHODS.updatePacket(widget);
	updateColors(widget);
	updatePositions(widget);
}

static int setValues(stWidget widget, stWidget updated, stWidget old, stTarg *args, int numArgs)
{
	stPrimitiveWidget primitive = (stPrimitiveWidget)widget;
	stPrimitiveWidget updatedPrimitive = (stPrimitiveWidget)updated;
	stPrimitiveWidget oldPrimitive = (stPrimitiveWidget)old;
	int isChanged = CORE_METHODS.setValues(widget, updated, old, args, numArgs);

	if (!_stIsEqual_Color1(&updatedPrimitive->primitive.highlightColor, &oldPrimitive->primitive.highlightColor)) {
		primitive->primitive.highlightColor = updatedPrimitive->primitive.highlightColor;
		primitive->primitive.noFocusColor = primitive->primitive.highlightColor;
		primitive->primitive.drawColor = primitive->primitive.noFocusColor;
		primitive->primitive.noFocusColor.a = 0;
		primitive->core.updateCount = STLL_NUM_FRAME_BUFFERS;
		isChanged = 1;
	}
	if (updatedPrimitive->primitive.highlightThickness != oldPrimitive->primitive.highlightThickness) {
		primitive->primitive.highlightThickness = updatedPrimitive->primitive.highlightThickness;
		primitive->core.updateCount = STLL_NUM_FRAME_BUFFERS;
		isChanged = 1;
	}
	return isChanged;
}

static void initPackets(stWidget widget)
{
	stPrimitiveWidget primitive = (stPrimitiveWidget)widget;

	initHighlightPacket(widget);
	primitive->primitive.packet[1] = primitive->primitive.packet[0];
}

static void initHighlightPacket(stWidget widget)
{
	stTprimitivePart *part = &((stPrimitiveWidget)widget)->primitive;
	stThighlightPacket *packet = &part->packet[widget->core.packetIndex];
	u_int i;

	stllGif__MakeGifPacketHeader_PACKED_AD(&packet->tag, 6 + ST_NUM_FRAME_VERTICES);
	STLL_SET_TEST(&packet->test);
	STLL_SET_CLAMP(&packet->clamp);
	STLL_SET_ALPHA(&packet->alpha);
	STLL_SET_PABE(&packet->pabe);
	STLL_SET_PRIM(&packet->prim, PS2_GS_PRIM_PRIM_TRISTRIP, PS2_GS_PRIM_IIP_FLAT, PS2_GS_PRIM_ABE_ON,
	    PS2_GS_PRIM_FIX_NOFIXDDA);
	stllGs__RegisterAddrAndParameters(&packet->color, PS2_GS_RGBAQ, stllGsP_R, part->highlightColor.r, stllGsP_G,
	    part->highlightColor.g, stllGsP_B, part->highlightColor.b, stllGsP_A, part->highlightColor.a, stllGsEnd);
	for (i = 0; i < ST_NUM_FRAME_VERTICES; i++)
		stllGs__RegisterAddrAndParameters(&packet->vertex[i], PS2_GS_XYZ2, stllGsEnd);
}

static void updateColors(stWidget widget)
{
	updateHighlightColor(widget);
}

static void updateHighlightColor(stWidget widget)
{
	stTprimitivePart *part = &((stPrimitiveWidget)widget)->primitive;
	stThighlightPacket *packet = &part->packet[widget->core.packetIndex];

	packet->color.d.R = part->drawColor.r;
	packet->color.d.G = part->drawColor.g;
	packet->color.d.B = part->drawColor.b;
	packet->color.d.A = widget->core.metaAlphaValue * part->drawColor.a / ST_META_ALPHA_MAX;
}

static void updatePositions(stWidget widget)
{
	updateHighlightPosition(widget);
}

static void updateHighlightPosition(stWidget widget)
{
	stTprimitivePart *part = &((stPrimitiveWidget)widget)->primitive;
	stThighlightPacket *packet = &part->packet[widget->core.packetIndex];
	stllAD_XYZ *vertex = packet->vertex;
	int x0 = widget->core.offsetX + widget->core.x + widget->core.borderWidth;
	int y0 = widget->core.offsetY + widget->core.drawY + widget->core.borderWidth;
	int x1 = x0 + widget->core.width;
	int y1 = y0 + widget->core.drawHeight;
	int thickness = part->highlightThickness;

	vertex[0].d.X = x0;
	vertex[0].d.Y = y1;
	vertex[1].d.X = x0 + thickness;
	vertex[1].d.Y = y1 - thickness;
	vertex[2].d.X = x0;
	vertex[2].d.Y = y0;
	vertex[3].d.X = x0 + thickness;
	vertex[3].d.Y = y0 + thickness;
	vertex[4].d.X = x1;
	vertex[4].d.Y = y0;
	vertex[5].d.X = x1 - thickness;
	vertex[5].d.Y = y0 + thickness;
	vertex[6].d.X = x1;
	vertex[6].d.Y = y1;
	vertex[7].d.X = x1 - thickness;
	vertex[7].d.Y = y1 - thickness;
	vertex[8].d.X = x0;
	vertex[8].d.Y = y1;
	vertex[9].d.X = x0 + thickness;
	vertex[9].d.Y = y1 - thickness;
}
