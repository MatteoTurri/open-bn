/*
 * stWindowManager, a manager that looks like a window: a title with a button at each side, a line under it, a
 * background and its shadows. The title drags the window.
 */

#include "stLabel.h"
#include "stYasP.h"
#include "stYasSimpleLine.h"

#define NUM_WINDOW_MANAGER_CALLBACKS 2 /* from item0SelectCallback on */
#define NUM_ITEMS 2

#define ITEM_DISTANCE (1 << 4) /* from the item to the sides of the window */
#define ITEM_SPACE (4 << 4)    /* how much smaller than the height of the title an item is */
#define TITLE_DISTANCE (1 << 4) /* from the space of the items to the title */

typedef struct {
	/* 0x000 */ stTcoreClassPart core;
	/* 0x120 */ stTcompositeClassPart composite;
	/* 0x13C */ stTemptyClassPart manager;
	/* 0x144 */ stTemptyClassPart windowManager;
} stTwindowManagerClassRec; /* size = 0x14C */

typedef struct {
	/* 0x790 */ stWidget line; /* the parts: under the title */
	/* 0x794 */ stWidget background;
	/* 0x798 */ stWidget innerShadow;
	/* 0x79C */ stWidget outerShadow;
	/* 0x7A0 */ stWidget title;
	/* 0x7A4 */ stWidget items[NUM_ITEMS]; /* the buttons at the sides of the title */
	/* 0x7AC */ int pad_7AC[9]; /* unused, but part of the layout */
	/* 0x7D0 */ int edgeWidth;
	/* 0x7D4 */ int margin;
	/* 0x7D8 */ int isDragged;
	/* 0x7DC */ int dragX; /* where the mouse holds the widget */
	/* 0x7E0 */ int dragY;
	/* 0x7E4 */ stwCallbackList *item0SelectCallback;
	/* 0x7E8 */ stwCallbackList *item1SelectCallback;
	/* 0x7EC */ int shadowThickness;
} stTwindowManagerPart; /* size = 0x60 */

typedef struct {
	/* 0x000 */ stTcorePart core;
	/* 0x5E0 */ stTcompositePart composite;
	/* 0x770 */ stTmanagerPart manager;
	/* 0x790 */ stTwindowManagerPart windowManager;
} stTwindowManagerRec, *stWindowManagerWidget; /* size = 0x7F0 */

static int isThereOmission(stWindowManagerWidget windowManager);
static void classInitialize(void);
static void classPartInitialize(stWidgetClass widgetClass);
static void preInitialize(stWidget widget, stWidget parent, stTarg *args, int numArgs);
static void initialize(stWidget widget, stWidget parent, stTarg *args, int numArgs);
static void destroy(stWidget widget, stWidget topLevelShell);
static void draw(stWidget widget);
static void noDraw(stWidget widget);
static void updatePacket(stWidget widget);
static int eventProc(stWidget widget, stTevent *event, int offsetX16, int offsetY16);
static void moveParts(stWindowManagerWidget windowManager);
static void resizeParts(stWindowManagerWidget windowManager);
static int setValues(stWidget widget, stWidget updated, stWidget old, stTarg *args, int numArgs);
static void drawParts(stWidget widget, long long clientData, void *callData);
static void setMetaAlphaValue(stWidget widget, int alpha);
static void resetMetaFader(stWidget widget, int mode);
static void dumpResources(stWidget widget, stWidgetClass widgetClass);
static void item0Selected(stWidget widget, long long clientData, void *callData);
static void item1Selected(stWidget widget, long long clientData, void *callData);
static void callItemCallback(stWindowManagerWidget windowManager, int item);

/* The default values of the resources. */
static const int defaultItem0SelectCallback = 0;
static const int defaultItem1SelectCallback = 0;
static const int defaultDrawBackgroundAndBorder = 0;
static const int defaultEdgeWidth = 4 << 4;
static const int defaultBorderWidth = 1 << 4;
static const int defaultMarginWidth = 4 << 4;
static const int defaultMarginHeight = 0;
static const int defaultMarginLeft = 0;
static const int defaultMarginRight = 0;
static const int defaultMarginTop = 20 << 4;
static const int defaultMarginBottom = 4 << 4;
static const int defaultMargin = 16 << 4;
static const int defaultEventPropagation = 1;
static const int defaultShadowThickness = 2 << 4;

static const int mouseCursorType = stdCursorGrab;

static stwResource resources[] = {
	STW_RESOURCE(stNitem0SelectCallback, callback, stTwindowManagerRec, windowManager.item0SelectCallback,
	    &defaultItem0SelectCallback),
	STW_RESOURCE(stNitem1SelectCallback, callback, stTwindowManagerRec, windowManager.item1SelectCallback,
	    &defaultItem1SelectCallback),
	STW_RESOURCE(stNedgeWidth, pvalue, stTwindowManagerRec, windowManager.edgeWidth, &defaultEdgeWidth),
	STW_RESOURCE(stNedgeWidth16, pvalue16, stTwindowManagerRec, windowManager.edgeWidth, &defaultEdgeWidth),
	STW_RESOURCE(stNdrawBackgroundAndBorder, bool, stTwindowManagerRec, composite.drawBackgroundAndBorder,
	    &defaultDrawBackgroundAndBorder),
	STW_RESOURCE(stNborderWidth, pvalue, stTwindowManagerRec, core.borderWidth, &defaultBorderWidth),
	STW_RESOURCE(stNborderWidth16, pvalue16, stTwindowManagerRec, core.borderWidth, &defaultBorderWidth),
	STW_RESOURCE(stNmargin, pvalue, stTwindowManagerRec, windowManager.margin, &defaultMargin),
	STW_RESOURCE(stNmargin16, pvalue16, stTwindowManagerRec, windowManager.margin, &defaultMargin),
	STW_RESOURCE(stNmarginWidth, pvalue, stTwindowManagerRec, manager.marginWidth, &defaultMarginWidth),
	STW_RESOURCE(stNmarginWidth16, pvalue16, stTwindowManagerRec, manager.marginWidth, &defaultMarginWidth),
	STW_RESOURCE(stNmarginHeight, pvalue, stTwindowManagerRec, manager.marginHeight, &defaultMarginHeight),
	STW_RESOURCE(stNmarginHeight16, pvalue16, stTwindowManagerRec, manager.marginHeight, &defaultMarginHeight),
	STW_RESOURCE(stNmarginLeft, pvalue, stTwindowManagerRec, manager.marginLeft, &defaultMarginLeft),
	STW_RESOURCE(stNmarginLeft16, pvalue16, stTwindowManagerRec, manager.marginLeft, &defaultMarginLeft),
	STW_RESOURCE(stNmarginRight, pvalue, stTwindowManagerRec, manager.marginRight, &defaultMarginRight),
	STW_RESOURCE(stNmarginRight16, pvalue16, stTwindowManagerRec, manager.marginRight, &defaultMarginRight),
	STW_RESOURCE(stNmarginTop, pvalue, stTwindowManagerRec, manager.marginTop, &defaultMarginTop),
	STW_RESOURCE(stNmarginTop16, pvalue16, stTwindowManagerRec, manager.marginTop, &defaultMarginTop),
	STW_RESOURCE(stNmarginBottom, pvalue, stTwindowManagerRec, manager.marginBottom, &defaultMarginBottom),
	STW_RESOURCE(stNmarginBottom16, pvalue16, stTwindowManagerRec, manager.marginBottom, &defaultMarginBottom),
	STW_RESOURCE(stNeventPropagation, bool, stTwindowManagerRec, composite.eventPropagation,
	    &defaultEventPropagation),
	STW_RESOURCE(stNshadowThickness, pvalue, stTwindowManagerRec, windowManager.shadowThickness,
	    &defaultShadowThickness),
	STW_RESOURCE(stNshadowThickness16, pvalue16, stTwindowManagerRec, windowManager.shadowThickness,
	    &defaultShadowThickness),
};

stTwindowManagerClassRec st_windowManagerClassRec = {
	{
	    (stWidgetClass)&st_managerClassRec,
	    "stWindowManager",
	    sizeof(stTwindowManagerRec),
	    classInitialize,
	    classPartInitialize,
	    0,
	    preInitialize,
	    NULL,
	    initialize,
	    destroy,
	    resources,
	    sizeof(resources) / sizeof(resources[0]),
	    1,
	    1,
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
	        eventProc,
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
	        dumpResources,
	        stInherit,
	        stInherit,
	        stInherit,
	        stInherit,
	        stInherit,
	        setMetaAlphaValue,
	        stInherit,
	        resetMetaFader,
	        stInherit,
	        stInherit,
	        stInherit,
	        stInherit,
	        ST_END_OF_METHODS,
	    },
	},
	{
	    stInherit,
	    stInherit,
	    stInherit,
	    stInherit,
	    stInherit,
	    stInherit,
	    ST_END_OF_METHODS,
	},
	{
	    ST_END_OF_METHODS,
	},
	{
	    ST_END_OF_METHODS,
	},
};

stWidgetClass st_windowManagerClass = (stWidgetClass)&st_windowManagerClassRec;

stWidget stCreateWindowManager(stWidget parent, const char *name, stTarg *args, int numArgs)
{
	return _stCreateWidget(st_windowManagerClass, parent, name, args, numArgs);
}

static int isThereOmission(stWindowManagerWidget windowManager)
{
	return stLabel__IsThereOmission(windowManager->windowManager.title);
}

static void classInitialize(void)
{}

static void classPartInitialize(stWidgetClass widgetClass)
{
	stTwindowManagerClassRec *windowManagerClass = (stTwindowManagerClassRec *)widgetClass;

	_stInitVirtualFunction(widgetClass, (void **)&windowManagerClass->windowManager, ST_NUM_EMPTY_METHODS);
}

static void preInitialize(stWidget widget, stWidget parent, stTarg *args, int numArgs)
{
	stwCallbackList__ClearAll(&((stWindowManagerWidget)widget)->windowManager.item0SelectCallback,
	    NUM_WINDOW_MANAGER_CALLBACKS);
}

static void initialize(stWidget widget, stWidget parent, stTarg *args, int numArgs)
{
	stWindowManagerWidget windowManager = (stWindowManagerWidget)widget;
	stTarg partArgs[ST_MAX_ARGS];
	int n;
	int parentWidth; /* set but never used */

	windowManager->core.mouseCursorType = mouseCursorType;
	windowManager->windowManager.isDragged = 0;
	if (windowManager->windowManager.edgeWidth < windowManager->windowManager.shadowThickness)
		windowManager->windowManager.shadowThickness = windowManager->windowManager.edgeWidth;

	n = 0;
	stSetArg(partArgs, n, stNborderWidth16, 1 << 4);
	stSetArg(partArgs, n, stNbackgroundSemiTrans, windowManager->core.backgroundSemiTrans);
	stSetArg(partArgs, n, stNbackgroundColor, (u_int)&windowManager->core.backgroundColor);
	stSetArg(partArgs, n, stNedgeWidth16, windowManager->windowManager.edgeWidth >> 1);
	windowManager->windowManager.line = stCreateYasSimpleLine(NULL, windowManager->core.instanceName, partArgs, n);

	n = 0;
	stSetArg(partArgs, n, stNbackgroundSemiTrans, windowManager->core.backgroundSemiTrans);
	stSetArg(partArgs, n, stNborderWidth16, 0);
	/* redundant as written */
	stSetArg(partArgs, n, stNbackgroundSemiTrans, windowManager->core.backgroundSemiTrans);
	stSetArg(partArgs, n, stNbackgroundColor, (u_int)&windowManager->core.backgroundColor);
	stSetArg(partArgs, n, stNmarginLeft16, windowManager->windowManager.margin);
	stSetArg(partArgs, n, stNmarginRight16, windowManager->windowManager.margin);
	stSetArg(partArgs, n, stNmarginTop16, windowManager->windowManager.margin);
	stSetArg(partArgs, n, stNmarginBottom16, windowManager->windowManager.margin);
	stSetArg(partArgs, n, stNtopLeftCornerType, stYasCornerSquare);
	stSetArg(partArgs, n, stNtopRightCornerType, stYasCornerSquare);
	stSetArg(partArgs, n, stNbottomLeftCornerType, stYasCornerRound);
	stSetArg(partArgs, n, stNbottomRightCornerType, stYasCornerRound);
	stSetArg(partArgs, n, stNedgeWidth16, windowManager->windowManager.edgeWidth);
	windowManager->windowManager.background = stCreateYasPane(NULL, windowManager->core.instanceName, partArgs, n);

	stSetArg(partArgs, n, stNpaneBody, 0);
	stSetArg(partArgs, n, stNedgeWidth16, windowManager->windowManager.shadowThickness);
	{
		stTcolor4 innerShadowColor;
		int m = n;

		memset(&innerShadowColor, 0, sizeof(innerShadowColor));
		innerShadowColor.c[1].a = 0x80;
		innerShadowColor.c[2].a = 0x80;
		stSetArg(partArgs, m, stNrightEdge, 0);
		stSetArg(partArgs, m, stNbottomEdge, 0);
		stSetArg(partArgs, m, stNbottomRightCorner, 0);
		stSetArg(partArgs, m, stNedgeColor, (u_int)&innerShadowColor);
		windowManager->windowManager.innerShadow =
		    stCreateYasPane(NULL, windowManager->core.instanceName, partArgs, m);
	}
	{
		static stTcolor4 outerShadowColor = {
			{
			    { 0xFF, 0xFF, 0xFF, 0 },
			    { 0xFF, 0xFF, 0xFF, 0x80 },
			    { 0xFF, 0xFF, 0xFF, 0x80 },
			    { 0xFF, 0xFF, 0xFF, 0 },
			},
		};
		int m = n;

		stSetArg(partArgs, m, stNleftEdge, 0);
		stSetArg(partArgs, m, stNtopEdge, 0);
		stSetArg(partArgs, m, stNtopLeftCorner, 0);
		stSetArg(partArgs, m, stNedgeColor, (u_int)&outerShadowColor);
		windowManager->windowManager.outerShadow =
		    stCreateYasPane(NULL, windowManager->core.instanceName, partArgs, m);
	}

	n = 0;
	stSetArg(partArgs, n, stNstring_p, (int)windowManager->core.instanceName);
	stSetArg(partArgs, n, stNgeometryDecidePolicy, stGeometryFromWidget);
	stSetArg(partArgs, n, stNalignment, stAlignmentLeft);
	stSetArg(partArgs, n, stNsensitive, 1);
	if (parent != NULL)
		parentWidth = parent->core.width;
	windowManager->windowManager.title = stCreateLabel(NULL, windowManager->core.instanceName, partArgs, n);
	stAddCallback((stWidget)windowManager, stNdrawChildrenCallback, drawParts, (u_int)windowManager);

	{
		static stTcolor4 item0Color = {
			{
			    { 0xC8, 0x90, 0x20, 0x80 },
			    { 0xC8, 0x90, 0x20, 0x80 },
			    { 0xC8, 0x90, 0x20, 0x80 },
			    { 0xC8, 0x90, 0x20, 0x80 },
			},
		};

		n = 0;
		stSetArg(partArgs, n, stNborderWidth16, 0);
		stSetArg(partArgs, n, stNcoreColor, (int)&item0Color);
		stSetArg(partArgs, n, stNlabelString_p, (int)"");
		stSetArg(partArgs, n, stNlabelOmissionString_p, (int)"");
		stSetArg(partArgs, n, stNtopLeftCornerType, stYasCornerSquare);
		stSetArg(partArgs, n, stNtopRightCornerType, stYasCornerSquare);
		stSetArg(partArgs, n, stNbottomLeftCornerType, stYasCornerSquare);
		stSetArg(partArgs, n, stNbottomRightCornerType, stYasCornerRound);
		stSetArg(partArgs, n, stNactivatedEdgeWidth, 2);
		windowManager->windowManager.items[0] =
		    stCreateYasButton(NULL, windowManager->core.instanceName, partArgs, n);
		stAddCallback(windowManager->windowManager.items[0], stNselectCallback, item0Selected,
		    (u_int)windowManager);
	}
	{
		static stTcolor4 item1Color = {
			{
			    { 0x90, 0xC8, 0x20, 0x80 },
			    { 0x90, 0xC8, 0x20, 0x80 },
			    { 0x90, 0xC8, 0x20, 0x80 },
			    { 0x90, 0xC8, 0x20, 0x80 },
			},
		};

		n = 0;
		stSetArg(partArgs, n, stNborderWidth16, 0);
		stSetArg(partArgs, n, stNcoreColor, (int)&item1Color);
		stSetArg(partArgs, n, stNlabelString_p, (int)"");
		stSetArg(partArgs, n, stNlabelOmissionString_p, (int)"");
		stSetArg(partArgs, n, stNtopLeftCornerType, stYasCornerSquare);
		stSetArg(partArgs, n, stNtopRightCornerType, stYasCornerSquare);
		stSetArg(partArgs, n, stNbottomLeftCornerType, stYasCornerRound);
		stSetArg(partArgs, n, stNbottomRightCornerType, stYasCornerSquare);
		stSetArg(partArgs, n, stNactivatedEdgeWidth, 2);
		windowManager->windowManager.items[1] =
		    stCreateYasButton(NULL, windowManager->core.instanceName, partArgs, n);
		stAddCallback(windowManager->windowManager.items[1], stNselectCallback, item1Selected,
		    (u_int)windowManager);
	}
}

static void destroy(stWidget widget, stWidget topLevelShell)
{
	stWindowManagerWidget windowManager = (stWindowManagerWidget)widget;

	stwCallbackList__DeleteAll(&windowManager->windowManager.item0SelectCallback, NUM_WINDOW_MANAGER_CALLBACKS);
	stDestroyWidget_forParts(windowManager->windowManager.outerShadow, topLevelShell);
	stDestroyWidget_forParts(windowManager->windowManager.innerShadow, topLevelShell);
	stDestroyWidget_forParts(windowManager->windowManager.background, topLevelShell);
	stDestroyWidget_forParts(windowManager->windowManager.line, topLevelShell);
	stDestroyWidget_forParts(windowManager->windowManager.title, topLevelShell);
	stDestroyWidget_forParts(windowManager->windowManager.items[0], topLevelShell);
	stDestroyWidget_forParts(windowManager->windowManager.items[1], topLevelShell);
}

static void draw(stWidget widget)
{
	MANAGER_METHODS.draw(widget);
}

static void noDraw(stWidget widget)
{
	MANAGER_METHODS.noDraw(widget);
}

static void updatePacket(stWidget widget)
{
	MANAGER_METHODS.updatePacket(widget);
	moveParts((stWindowManagerWidget)widget);
	resizeParts((stWindowManagerWidget)widget);
}

/* What the children do not take goes to the items, then to the title, which moves the window. */
static int eventProc(stWidget widget, stTevent *event, int offsetX16, int offsetY16)
{
	stWindowManagerWidget windowManager = (stWindowManagerWidget)widget;
	u_int i;

	__ST_DEBUG_pInstanceName = widget->core.instanceName;
	__ST_DEBUG_pClassName = widget->core.widgetClass->core.className;
	__ST_DEBUG_EventX = (event->x - offsetX16) >> 4;
	__ST_DEBUG_EventY = (event->y - offsetY16) >> 4;
	__ST_DEBUG_Number = 0;
	__ST_DEBUG_EventTypeName = stEventTypeName[event->type];
	if (MANAGER_METHODS.eventProc(widget, event, offsetX16, offsetY16))
		return 1;
	_stCore__SetMouseCursorType(widget);
	if (!stwEvent__IsThisMouseEvent(event))
		return 0;

	if (!windowManager->windowManager.isDragged) {
		for (i = 0; i < NUM_ITEMS; i++) {
			if (_stEventProc_forParts(widget, event, offsetX16, offsetY16,
			        windowManager->windowManager.items[i]))
				return 1;
		}
		if (!METHODS(windowManager->windowManager.title)
		        .isInside(windowManager->windowManager.title, offsetX16, offsetY16, event->x, event->y))
			return MANAGER_METHODS.eventProc(widget, event, offsetX16, offsetY16);
		switch (event->type) {
		case stEventMouseMotion:
		case stEventMouseButton1Motion:
		case stEventMouseButton2Motion:
		case stEventMouseButton3Motion:
			break;
		case stEventMouseButton1Press:
		case stEventMouseButton2Press:
		case stEventMouseButton3Press:
			if (!_stGrab(widget))
				return 0;
			stSendToTop(widget);
			windowManager->windowManager.isDragged = 1;
			windowManager->windowManager.dragX = event->x - widget->core.x;
			windowManager->windowManager.dragY = event->y - widget->core.y;
			break;
		case stEventMouseButton1Release:
		case stEventMouseButton2Release:
		case stEventMouseButton3Release:
			break;
		}
	} else {
		switch (event->type) {
		case stEventMouseButton1Press:
		case stEventMouseButton2Press:
		case stEventMouseButton3Press:
			break;
		case stEventMouseButton1Release:
		case stEventMouseButton2Release:
		case stEventMouseButton3Release:
			windowManager->windowManager.isDragged = 0;
			if (!_stUnGrab(widget))
				return 0;
			break;
		case stEventMouseMotion:
		case stEventMouseButton1Motion:
		case stEventMouseButton2Motion:
		case stEventMouseButton3Motion:
			stSetPosition16(widget, event->x - windowManager->windowManager.dragX,
			    event->y - windowManager->windowManager.dragY);
			break;
		}
	}
	if (!_stIsThisGrabber(widget) && _stIsThereGrabber(widget))
		return 0;
	return 1;
}

static void moveParts(stWindowManagerWidget windowManager)
{
	stSetPosition16(windowManager->windowManager.background,
	    windowManager->core.x + windowManager->core.borderWidth - windowManager->windowManager.margin,
	    windowManager->core.y + windowManager->core.borderWidth - windowManager->windowManager.margin);
	stSetPosition16(windowManager->windowManager.innerShadow,
	    windowManager->windowManager.shadowThickness * 3 / 4 + windowManager->core.x
	        + windowManager->core.borderWidth - windowManager->windowManager.margin,
	    windowManager->windowManager.shadowThickness * 3 / 4 + windowManager->core.y
	        + windowManager->core.borderWidth - windowManager->windowManager.margin);
	stSetPosition16(windowManager->windowManager.outerShadow,
	    windowManager->core.x + windowManager->core.borderWidth - windowManager->windowManager.margin,
	    windowManager->core.y + windowManager->core.borderWidth - windowManager->windowManager.margin);
	stSetPosition16(windowManager->windowManager.line, windowManager->core.x + windowManager->core.borderWidth,
	    windowManager->core.y + windowManager->core.borderWidth + windowManager->manager.marginTop
	        - windowManager->windowManager.edgeWidth);
	stSetPosition16(windowManager->windowManager.title,
	    windowManager->core.x + windowManager->core.borderWidth + windowManager->manager.marginTop + TITLE_DISTANCE,
	    windowManager->core.y + windowManager->core.borderWidth);
	stSetPosition16(windowManager->windowManager.items[0],
	    windowManager->core.x + windowManager->core.borderWidth + ITEM_DISTANCE,
	    windowManager->core.y + windowManager->core.borderWidth + ITEM_DISTANCE);
	stSetPosition16(windowManager->windowManager.items[1],
	    windowManager->core.x + windowManager->core.borderWidth + windowManager->core.width
	        - windowManager->manager.marginTop - ITEM_DISTANCE,
	    windowManager->core.y + windowManager->core.borderWidth + ITEM_DISTANCE);
}

static void resizeParts(stWindowManagerWidget windowManager)
{
	stSetSize16(windowManager->windowManager.background,
	    windowManager->core.width + (windowManager->windowManager.margin << 1),
	    windowManager->core.height + (windowManager->windowManager.margin << 1));
	stSetSize16(windowManager->windowManager.innerShadow,
	    windowManager->windowManager.shadowThickness * -3 / 4 + windowManager->core.width
	        + (windowManager->windowManager.margin << 1),
	    windowManager->windowManager.shadowThickness * -3 / 4 + windowManager->core.height
	        + (windowManager->windowManager.margin << 1));
	stSetSize16(windowManager->windowManager.outerShadow,
	    windowManager->windowManager.shadowThickness * -3 / 4 + windowManager->core.width
	        + (windowManager->windowManager.margin << 1),
	    windowManager->windowManager.shadowThickness * -3 / 4 + windowManager->core.height
	        + (windowManager->windowManager.margin << 1));
	stYasSimpleLine__SetLineLength16(windowManager->windowManager.line, windowManager->core.width);
	stSetSize16(windowManager->windowManager.title,
	    windowManager->core.width - (windowManager->manager.marginTop << 1) - 2 * TITLE_DISTANCE,
	    windowManager->windowManager.margin);
	stSetSize16(windowManager->windowManager.items[0], windowManager->manager.marginTop - ITEM_SPACE,
	    windowManager->manager.marginTop - ITEM_SPACE);
	stSetSize16(windowManager->windowManager.items[1], windowManager->manager.marginTop - ITEM_SPACE,
	    windowManager->manager.marginTop - ITEM_SPACE);
}

static int setValues(stWidget widget, stWidget updated, stWidget old, stTarg *args, int numArgs)
{
	stWindowManagerWidget windowManager = (stWindowManagerWidget)widget;
	stTarg partArgs[ST_MAX_ARGS];
	int n;
	int isChanged = MANAGER_METHODS.setValues(widget, updated, old, args, numArgs);

	if (!_stIsEqual_Color4(&updated->core.backgroundColor, &old->core.backgroundColor)) {
		n = 0;
		stSetArg(partArgs, n, stNbackgroundColor, (u_int)&updated->core.backgroundColor);
		stSetValues(windowManager->windowManager.background, partArgs, n);
		isChanged = 1;
	}
	return isChanged;
}

/* Draws the parts, before the children. They are relative to the parent of the window, so its drawing offset is set. */
static void drawParts(stWidget widget, long long clientData, void *callData)
{
	stWindowManagerWidget windowManager = (stWindowManagerWidget)widget;
	stCompositeWidget parent = (stCompositeWidget)windowManager->core.parent;
	stTclipPacket *clipPacket; /* selected before three of the parts, but never sent */
	int savedXOffset16 = 0;
	int savedYOffset16 = 0;

	if (parent != NULL) {
		stTclipPacket *packet = ST_FIELD_CLIP_PACKET(parent, parent->core.packetIndex);

		savedXOffset16 = stllXOffset16;
		savedYOffset16 = stllYOffset16;
		setDrawingOffset16(packet->offset.d.OFX, packet->offset.d.OFY);
	}
	stDraw(windowManager->windowManager.outerShadow);
	if (parent != NULL)
		clipPacket = ST_FIELD_CLIP_PACKET(parent, windowManager->core.packetIndex ^ 1);
	stDraw(windowManager->windowManager.innerShadow);
	if (parent != NULL)
		clipPacket = ST_FIELD_CLIP_PACKET(parent, windowManager->core.packetIndex ^ 1);
	stDraw(windowManager->windowManager.background);
	if (parent != NULL)
		clipPacket = ST_FIELD_CLIP_PACKET(parent, windowManager->core.packetIndex ^ 1);
	stDraw(windowManager->windowManager.line);
	if (parent != NULL)
		stllDma__AddRefGifData(ST_FIELD_CLIP_PACKET(parent, windowManager->core.packetIndex ^ 1),
		    sizeof(stTclipPacket) / 16);
	stDraw(windowManager->windowManager.title);
	if (parent != NULL)
		stllDma__AddRefGifData(ST_FIELD_CLIP_PACKET(parent, windowManager->core.packetIndex ^ 1),
		    sizeof(stTclipPacket) / 16);
	stDraw(windowManager->windowManager.items[0]);
	stDraw(windowManager->windowManager.items[1]);
	if (parent != NULL) {
		stllXOffset16 = savedXOffset16;
		stllYOffset16 = savedYOffset16;
	}
}

static void setMetaAlphaValue(stWidget widget, int alpha)
{
	stWindowManagerWidget windowManager = (stWindowManagerWidget)widget;

	MANAGER_METHODS.setMetaAlphaValue(widget, alpha);
	stSetMetaAlphaValue(windowManager->windowManager.outerShadow, alpha);
	stSetMetaAlphaValue(windowManager->windowManager.innerShadow, alpha);
	stSetMetaAlphaValue(windowManager->windowManager.background, alpha);
	stSetMetaAlphaValue(windowManager->windowManager.line, alpha);
	stSetMetaAlphaValue(windowManager->windowManager.title, alpha);
	stSetMetaAlphaValue(windowManager->windowManager.items[0], alpha);
	stSetMetaAlphaValue(windowManager->windowManager.items[1], alpha);
}

static void resetMetaFader(stWidget widget, int mode)
{
	stWindowManagerWidget windowManager = (stWindowManagerWidget)widget;

	MANAGER_METHODS.resetMetaFader(widget, mode);
	stResetMetaFader(windowManager->windowManager.outerShadow, mode);
	stResetMetaFader(windowManager->windowManager.innerShadow, mode);
	stResetMetaFader(windowManager->windowManager.background, mode);
	stResetMetaFader(windowManager->windowManager.line, mode);
	stResetMetaFader(windowManager->windowManager.title, mode);
	stResetMetaFader(windowManager->windowManager.items[0], mode);
	stResetMetaFader(windowManager->windowManager.items[1], mode);
}

static void dumpResources(stWidget widget, stWidgetClass widgetClass)
{
	stWindowManagerWidget windowManager = (stWindowManagerWidget)widget;

	_stFPrintf("  **** parts <0x%8.8x> ****\n", widget);
	stDumpResources(windowManager->windowManager.background);
	stDumpResources(windowManager->windowManager.outerShadow);
	stDumpResources(windowManager->windowManager.innerShadow);
	stDumpResources(windowManager->windowManager.line);
	stDumpResources(windowManager->windowManager.title);
	_stFPrintf("  **** end of parts <0x%8.8x> ****\n", widget);
	MANAGER_METHODS.dumpResources(widget, widgetClass);
}

static void item0Selected(stWidget widget, long long clientData, void *callData)
{
	callItemCallback((stWindowManagerWidget)(int)clientData, 0);
}

static void item1Selected(stWidget widget, long long clientData, void *callData)
{
	/* NOTE: bug: this is the number of the other item, so item1SelectCallback is never called. */
	callItemCallback((stWindowManagerWidget)(int)clientData, 0);
}

static void callItemCallback(stWindowManagerWidget windowManager, int item)
{
	stTanyCallbackData data;

	data.reason = stCR_SELECT;
	switch (item) {
	case 0:
		stwCallbackList__CallThem(windowManager->windowManager.item0SelectCallback, (stWidget)windowManager,
		    &data);
		break;
	case 1:
		stwCallbackList__CallThem(windowManager->windowManager.item1SelectCallback, (stWidget)windowManager,
		    &data);
		break;
	}
}
