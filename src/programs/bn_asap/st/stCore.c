/*
 * stCore, the class of all the widgets: position and size, border and background, events, fading; and the functions
 * that call the methods of a widget.
 */

#include <math.h>
#include "stLabel.h"
#include "stP.h"

/* The help label of a widget is created but never drawn. */
#define DRAW_HELP_MESSAGE 0

static void initSinTable(void);
static void repeatSelect(stWidget shell, long long clientData, void *callData);
static void endMultiClick(stWidget shell, long long clientData, void *callData);
static int handleMouseEvent(stWidget owner, stTevent *event, int offsetX16, int offsetY16, stWidget part,
    int isThereGrabber, int *isInside, int *hasLeft);
static int handleKeyboardEvent(stWidget owner, stTevent *event, int offsetX16, int offsetY16, stWidget part);
static void updatePacketIfChanged(stWidget widget);

static void initPackets(stWidget widget);
static void initBorderPacket(stWidget widget);
static void initBackgroundPacket(stWidget widget);
static void updateSemiTrans(stWidget widget);
static void updateColors(stWidget widget);
static void updateBorderColor(stWidget widget);
static void updateBackgroundColor(stWidget widget);
static void updatePositions(stWidget widget);
static void updateBorderPosition(stWidget widget);
static void updateBackgroundPosition(stWidget widget);
static void updateHelpPosition(stWidget widget);
static void sizeChanged(stWidget widget);
static void positionChanged(stWidget widget);

static void classInitialize(void);
static void classPartInitialize(stWidgetClass widgetClass);
static void preInitialize(stWidget widget, stWidget parent, stTarg *volatile args, volatile int numArgs);
static void postInitialize(stWidget widget, stWidget parent, stTarg *volatile args, volatile int numArgs);
static void initialize(stWidget widget, stWidget parent, stTarg *volatile args, volatile int numArgs);
static void destroy(stWidget widget, stWidget topLevelShell);
static void draw(stWidget widget);
static void noDraw(stWidget widget);
static void noDrawParts(stWidget widget);
static void updatePacket(stWidget widget);
static void deleteChild(stWidget widget, stWidget child);
static void addChild(stWidget widget, stWidget child);
static void setFocus(stWidget widget, int hasFocus);
static void grab(stWidget widget);
static void unGrab(stWidget widget);
static void setMetaAlphaValue(stWidget widget, int alpha);
static void getMetaAlphaValue(stWidget widget, int *alpha);
static void resetMetaFader(stWidget widget, int mode);
static void stepMetaFader(stWidget widget);
static void startConvenienceAnimation(stWidget widget);
static void stopConvenienceAnimation(stWidget widget);
static void stepConvenienceAnimation(stWidget widget);
static void setPosition16(stWidget widget, int x16, int y16);
static void getPosition16(stWidget widget, int *x16, int *y16);
static void setSize16(stWidget widget, int width16, int height16);
static void getSize16(stWidget widget, int *width16, int *height16);
static void setOffset16(stWidget widget, int x16, int y16);
static void getOffset16(stWidget widget, int *x16, int *y16);
static void getAbsolutePosition16(stWidget widget, int *x16, int *y16);
static void getOuterSize16(stWidget widget, int *width16, int *height16);
static void setBorderWidth16(stWidget widget, int width16);
static void getBorderWidth16(stWidget widget, int *width16);
static void setBackgroundColor(stWidget widget, stTcolor4 *color);
static void getBackgroundColor(stWidget widget, stTcolor4 *color);
static void setBorderColor(stWidget widget, stTcolor1 *color);
static void getBorderColor(stWidget widget, stTcolor1 *color);
static int eventProc(stWidget widget, stTevent *event, int offsetX16, int offsetY16);
static int setValues(stWidget widget, stWidget updated, stWidget old, stTarg *args, int numArgs);
static int getValues(stWidget widget, stTarg *args, int numArgs);
static int checkVisible(stWidget widget);
static void calcSensitiveRegion(stWidget widget);
static int isInside(stWidget widget, int offsetX16, int offsetY16, int x16, int y16);
static void reservedMethod(stWidget widget);
static void dumpResources(stWidget widget, stWidgetClass widgetClass);

/* The default values of the resources. */
static const int defaultDummy = 0; /* unused, but part of the layout */
static const int defaultDebug = 0;
static const int defaultMouseButtonPressCallback = 0;
static const int defaultMouseButtonReleaseCallback = 0;
static const int defaultMouseWheelRotateCallback = 0;
static const int defaultMousePointerMotionCallback = 0;
static const int defaultMouseButtonMotionCallback = 0;
static const int defaultSelectCallback = 0;
static const int defaultGrabCallback = 0;
static const int defaultUnGrabCallback = 0;
static const int defaultCreateCallback = 0;
static const int defaultDestroyCallback = 0;
static const int defaultDrawCallback = 0;
static const int defaultNoDrawCallback = 0;
static const int defaultFocusInCallback = 0;
static const int defaultFocusOutCallback = 0;
static const int defaultX = 0;
static const int defaultY = 0;
static const u_int defaultZ = 0xFFFFFFFF;
static const int defaultWidth = 0x40;
static const int defaultHeight = 0x40;
static const stTcolor4 defaultBackgroundColor = {
	{
	    { 0x60, 0x60, 0x60, 0x6E },
	    { 0x60, 0x60, 0x60, 0x6E },
	    { 0x20, 0x20, 0x20, 0x6E },
	    { 0x20, 0x20, 0x20, 0x6E },
	},
};
static const int defaultHasBackground = 1;
static const stTcolor4 defaultBorderColor = {
	{
	    { 0x20, 0x20, 0x20, 0x6E },
	    { 0x20, 0x20, 0x20, 0x6E },
	    { 0x20, 0x20, 0x20, 0x6E },
	    { 0x20, 0x20, 0x20, 0x6E },
	},
};
static const int defaultBorderWidth = 0x20;
static const unsigned long long defaultTimeOut = 0;
static const int defaultSensitive = 1;
static const int defaultBackgroundShadeType = 0; /* unused, but part of the layout */
static const int defaultBackgroundSemiTrans = 1;
static const int defaultNumUserDataList = 0;
static const int defaultUserDataList = 0;
static const int defaultUserDrawProc = 0;
static const int defaultSticky = 0;
static const int defaultMetaAlphaValue = ST_META_ALPHA_MAX;
static const int defaultConvenienceAnimation = 0;
static const int defaultHaveHelpMessage = 0;
static const u_int defaultInitialDelay = 0;
static const u_int defaultRepeatDelay = 20;
static const u_int defaultMultiClickDelay = 20;
static const u_int defaultMultiClickMaximumCount = 2;
static const unsigned long long defaultEventMask = ST_EVENT_MASK_ALL;
static const int defaultHelpMessage = 0; /* unused, but part of the layout */

static const stTcolor4 *defaultBackgroundColor_p = &defaultBackgroundColor;
static const stTcolor4 *defaultBorderColor_p = &defaultBorderColor;

static stwResource resources[] = {
	STW_RESOURCE(stNdebug, bool, stTcoreRec, core.debug, &defaultDebug),
	STW_RESOURCE(stNmouseButtonPressCallback, callback, stTcoreRec, core.mouseButtonPressCallback,
	    &defaultMouseButtonPressCallback),
	STW_RESOURCE(stNmouseButtonReleaseCallback, callback, stTcoreRec, core.mouseButtonReleaseCallback,
	    &defaultMouseButtonReleaseCallback),
	STW_RESOURCE(stNmouseWheelRotateCallback, callback, stTcoreRec, core.mouseWheelRotateCallback,
	    &defaultMouseWheelRotateCallback),
	STW_RESOURCE(stNmousePointerMotionCallback, callback, stTcoreRec, core.mousePointerMotionCallback,
	    &defaultMousePointerMotionCallback),
	STW_RESOURCE(stNmouseButtonMotionCallback, callback, stTcoreRec, core.mouseButtonMotionCallback,
	    &defaultMouseButtonMotionCallback),
	STW_RESOURCE(stNselectCallback, callback, stTcoreRec, core.selectCallback, &defaultSelectCallback),
	STW_RESOURCE(stNgrabCallback, callback, stTcoreRec, core.grabCallback, &defaultGrabCallback),
	STW_RESOURCE(stNunGrabCallback, callback, stTcoreRec, core.unGrabCallback, &defaultUnGrabCallback),
	STW_RESOURCE(stNcreateCallback, callback, stTcoreRec, core.createCallback, &defaultCreateCallback),
	STW_RESOURCE(stNdestroyCallback, callback, stTcoreRec, core.destroyCallback, &defaultDestroyCallback),
	STW_RESOURCE(stNdrawCallback, callback, stTcoreRec, core.drawCallback, &defaultDrawCallback),
	STW_RESOURCE(stNnoDrawCallback, callback, stTcoreRec, core.noDrawCallback, &defaultNoDrawCallback),
	STW_RESOURCE(stNfocusInCallback, callback, stTcoreRec, core.focusInCallback, &defaultFocusInCallback),
	STW_RESOURCE(stNfocusOutCallback, callback, stTcoreRec, core.focusOutCallback, &defaultFocusOutCallback),
	STW_RESOURCE(stNx, pvalue, stTcoreRec, core.x, &defaultX),
	STW_RESOURCE(stNx16, pvalue16, stTcoreRec, core.x, &defaultX),
	STW_RESOURCE(stNy, pvalue, stTcoreRec, core.y, &defaultY),
	STW_RESOURCE(stNy16, pvalue16, stTcoreRec, core.y, &defaultY),
	STW_RESOURCE(stNwidth, pvalue, stTcoreRec, core.width, &defaultWidth),
	STW_RESOURCE(stNwidth16, pvalue16, stTcoreRec, core.width, &defaultWidth),
	STW_RESOURCE(stNheight, pvalue, stTcoreRec, core.height, &defaultHeight),
	STW_RESOURCE(stNheight16, pvalue16, stTcoreRec, core.height, &defaultHeight),
	STW_RESOURCE(stNz, uivalue, stTcoreRec, core.z, &defaultZ),
	STW_RESOURCE(stNbackgroundColor, color4, stTcoreRec, core.backgroundColor, &defaultBackgroundColor_p),
	STW_RESOURCE(stNhasBackground, bool, stTcoreRec, core.hasBackground, &defaultHasBackground),
	STW_RESOURCE(stNborderColor, color1, stTcoreRec, core.borderColor, &defaultBorderColor_p),
	STW_RESOURCE(stNborderWidth, pvalue, stTcoreRec, core.borderWidth, &defaultBorderWidth),
	STW_RESOURCE(stNborderWidth16, pvalue16, stTcoreRec, core.borderWidth, &defaultBorderWidth),
	STW_RESOURCE(stNbackgroundSemiTrans, bool, stTcoreRec, core.backgroundSemiTrans, &defaultBackgroundSemiTrans),
	STW_RESOURCE(stNtimeOut, ulvalue, stTcoreRec, core.timeOut, &defaultTimeOut),
	STW_RESOURCE(stNsensitive, bool, stTcoreRec, core.sensitive, &defaultSensitive),
	STW_RESOURCE(stNnumUserDataList, ivalue, stTcoreRec, core.numUserDataList, &defaultNumUserDataList),
	STW_RESOURCE(stNuserDataList, pointer, stTcoreRec, core.userDataList, &defaultUserDataList),
	STW_RESOURCE(stNuserDrawProc, pointer, stTcoreRec, core.userDrawProc, &defaultUserDrawProc),
	STW_RESOURCE(stNsticky, bool, stTcoreRec, core.sticky, &defaultSticky),
	STW_RESOURCE(stNmetaAlphaValue, ivalue, stTcoreRec, core.metaAlphaValue, &defaultMetaAlphaValue),
	STW_RESOURCE(stNconvenienceAnimation, bool, stTcoreRec, core.convenienceAnimation,
	    &defaultConvenienceAnimation),
	STW_RESOURCE(stNhaveHelpMessage, bool, stTcoreRec, core.haveHelpMessage, &defaultHaveHelpMessage),
	STW_RESOURCE(stNinitialDelay, uivalue, stTcoreRec, core.initialDelay, &defaultInitialDelay),
	STW_RESOURCE(stNrepeatDelay, uivalue, stTcoreRec, core.repeatDelay, &defaultRepeatDelay),
	STW_RESOURCE(stNmultiClickDelay, uivalue, stTcoreRec, core.multiClickDelay, &defaultMultiClickDelay),
	STW_RESOURCE(stNmultiClickMaximumCount, uivalue, stTcoreRec, core.multiClickMaximumCount,
	    &defaultMultiClickMaximumCount),
	STW_RESOURCE(stNeventMask, ulvalue, stTcoreRec, core.eventMask, &defaultEventMask),
};

static int isSinTableReady = 0;

stTcoreClassRec st_coreClassRec = {
	{
	    NULL,
	    "stCore",
	    sizeof(stTcoreRec),
	    classInitialize,
	    classPartInitialize,
	    0,
	    preInitialize,
	    postInitialize,
	    initialize,
	    destroy,
	    resources,
	    sizeof(resources) / sizeof(resources[0]),
	    0,
	    0,
	    {
	        draw,
	        noDraw,
	        noDrawParts,
	        updatePacket,
	        setPosition16,
	        getPosition16,
	        setSize16,
	        getSize16,
	        setOffset16,
	        getOffset16,
	        getAbsolutePosition16,
	        getOuterSize16,
	        setBorderWidth16,
	        getBorderWidth16,
	        setBackgroundColor,
	        getBackgroundColor,
	        setBorderColor,
	        getBorderColor,
	        eventProc,
	        addChild,
	        deleteChild,
	        setValues,
	        getValues,
	        NULL,
	        NULL,
	        isInside,
	        checkVisible,
	        calcSensitiveRegion,
	        reservedMethod,
	        dumpResources,
	        NULL,
	        NULL,
	        setFocus,
	        grab,
	        unGrab,
	        setMetaAlphaValue,
	        getMetaAlphaValue,
	        resetMetaFader,
	        stepMetaFader,
	        startConvenienceAnimation,
	        stopConvenienceAnimation,
	        stepConvenienceAnimation,
	        ST_END_OF_METHODS,
	    },
	},
};

stWidgetClass st_coreClass = (stWidgetClass)&st_coreClassRec;

static int dumpDepth = 0;

#define FULL_TURN 0x10000

/* Sine of the first quarter of a turn. */
#define SIN_TABLE_SIZE (FULL_TURN / 4 + 1)
static float sinTable[SIN_TABLE_SIZE];

stWidget stCreateCore(stWidget parent, const char *name, stTarg *args, int numArgs)
{
	return _stCreateWidget(st_coreClass, parent, name, args, numArgs);
}

/* Shows the shape of the mouse cursor that belongs to the widget. */
void _stCore__SetMouseCursorType(stWidget widget)
{
	stApplicationShellWidget shell = (stApplicationShellWidget)stGetAncestor(widget);

	if (shell != NULL)
		APPLICATION_SHELL_METHODS(shell).changeMouseCursor((stWidget)shell, widget->core.mouseCursorType);
}

void _stCore__SetMouseCursorType_forParts(stWidget part, stWidget owner)
{
	stApplicationShellWidget shell = (stApplicationShellWidget)stGetAncestor(owner);

	if (shell != NULL)
		APPLICATION_SHELL_METHODS(shell).changeMouseCursor((stWidget)shell, part->core.mouseCursorType);
}

/* Sine and cosine from a table; the angle is in 1/65536 of a turn. */
float _stGetTableSin(int angle)
{
	int isNegative = angle < 0;
	int index;
	float value;

	if (isNegative)
		index = -angle % FULL_TURN;
	else
		index = angle % FULL_TURN;
	if (index >= FULL_TURN / 2) {
		isNegative = !isNegative;
		index -= FULL_TURN / 2;
	}
	if (index >= FULL_TURN / 4)
		index = FULL_TURN / 2 - index;
	value = sinTable[index];
	if (isNegative)
		value = -value;
	return value;
}

float _stGetTableCos(int angle)
{
	return _stGetTableSin(angle + FULL_TURN / 4);
}

/* Once in every frame, for the widgets without parent by the program: stDraw or, to keep one hidden, stNoDraw. */
void stDraw(stWidget widget)
{
	if (widget->core.isDestroying) {
		if (widget->core.destroyFailed == 1) {
			if (widget->core.destroyPhase == 0)
				widget->core.destroyPhase = 1;
			else
				_stDestroyWidget(widget, NULL);
		}
		return;
	}
	if (METHODS(widget).stepConvenienceAnimation != NULL && widget->core.convenienceAnimation)
		METHODS(widget).stepConvenienceAnimation(widget);
	if (METHODS(widget).stepMetaFader != NULL)
		METHODS(widget).stepMetaFader(widget);
	updatePacketIfChanged(widget);
	if (METHODS(widget).draw != NULL)
		METHODS(widget).draw(widget);
}

void stNoDraw(stWidget widget)
{
	if (widget->core.isDestroying) {
		if (widget->core.destroyFailed == 1) {
			if (widget->core.destroyPhase == 0)
				widget->core.destroyPhase = 1;
			else
				_stDestroyWidget(widget, NULL);
		}
		return;
	}
	if (METHODS(widget).stepConvenienceAnimation != NULL && widget->core.convenienceAnimation)
		METHODS(widget).stepConvenienceAnimation(widget);
	if (METHODS(widget).stepMetaFader != NULL)
		METHODS(widget).stepMetaFader(widget);
	updatePacketIfChanged(widget);
	if (METHODS(widget).noDraw != NULL)
		METHODS(widget).noDraw(widget);
	if (METHODS(widget).noDrawParts != NULL)
		METHODS(widget).noDrawParts(widget);
}

static void updatePacketIfChanged(stWidget widget)
{
	if (widget->core.updateCount != 0 && METHODS(widget).updatePacket != NULL)
		METHODS(widget).updatePacket(widget);
}

/* Changes the resources of a widget; returns 1 when something has changed. */
int stSetValues(stWidget widget, stTarg *args, int numArgs)
{
	int isChanged;
	stWidget updated, old;
	void *records = _stdMalloc((widget->core.widgetClass->core.widgetSize + 7) / 8 * 16); /* for two of them */

	if (records == NULL) {
		printf("st: CAN NOT ALLOC MEMORY!\n");
		return 0;
	}
	updated = records;
	old = (stWidget)((char *)records + widget->core.widgetClass->core.widgetSize);
	memcpy(updated, widget, widget->core.widgetClass->core.widgetSize);
	memcpy(old, widget, widget->core.widgetClass->core.widgetSize);
	_stStoreResource(widget->core.widgetClass, updated, args, numArgs);
	isChanged = METHODS(widget).setValues(widget, updated, old, args, numArgs);
	if (!isChanged)
		__ST_DEBUG_NoEffectSetValuesCount++;
	_stdFree(records);
	return isChanged;
}

int stGetValues(stWidget widget, stTarg *args, int numArgs)
{
	return METHODS(widget).getValues(widget, args, numArgs);
}

/* Returns 0 when the widget has no such list. */
int stAddCallback(stWidget widget, int id, stTcallbackProc proc, long long clientData)
{
	stWidgetClass widgetClass = widget->core.widgetClass;
	stwCallbackList **list;

	do {
		list = stwResourceConv__GetCallbackListResource(id, widget, widgetClass->core.resources,
		    widgetClass->core.numResources);
		if (list != NULL)
			break;
		widgetClass = widgetClass->core.superclass;
	} while (widgetClass != NULL);
	if (list == NULL)
		return 0;
	*list = stwCallbackList__new(*list, proc, clientData, stwResourceConv__GetResourceNameString(id));
	return 1;
}

void stSetPosition(stWidget widget, int x, int y)
{
	stSetPosition16(widget, x << 4, y << 4);
}

void stSetPosition16(stWidget widget, int x16, int y16)
{
	METHODS(widget).setPosition16(widget, x16, y16);
}

void stGetPosition(stWidget widget, int *x, int *y)
{
	stGetPosition16(widget, x, y);
	*x >>= 4;
	*y >>= 4;
}

void stGetPosition16(stWidget widget, int *x16, int *y16)
{
	METHODS(widget).getPosition16(widget, x16, y16);
}

void stSetSize(stWidget widget, int width, int height)
{
	stSetSize16(widget, width << 4, height << 4);
}

void stSetSize16(stWidget widget, int width16, int height16)
{
	METHODS(widget).setSize16(widget, width16, height16);
}

void stGetSize(stWidget widget, int *width, int *height)
{
	stGetSize16(widget, width, height);
	*width >>= 4;
	*height >>= 4;
}

void stGetSize16(stWidget widget, int *width16, int *height16)
{
	METHODS(widget).getSize16(widget, width16, height16);
}

void stSetOffset(stWidget widget, int x, int y)
{
	stSetOffset16(widget, x << 4, y << 4);
}

void stSetOffset16(stWidget widget, int x16, int y16)
{
	METHODS(widget).setOffset16(widget, x16, y16);
}

void stGetOffset(stWidget widget, int *x, int *y)
{
	stGetOffset16(widget, x, y);
	*x >>= 4;
	*y >>= 4;
}

void stGetOffset16(stWidget widget, int *x16, int *y16)
{
	METHODS(widget).getOffset16(widget, x16, y16);
}

void stGetAbsolutePosition(stWidget widget, int *x, int *y)
{
	stGetAbsolutePosition16(widget, x, y);
	*x >>= 4;
	*y >>= 4;
}

void stGetAbsolutePosition16(stWidget widget, int *x16, int *y16)
{
	METHODS(widget).getAbsolutePosition16(widget, x16, y16);
}

void stGetOuterSize(stWidget widget, int *width, int *height)
{
	stGetOuterSize16(widget, width, height);
	/* NOTE: bug: multiplied by 16 instead of divided. */
	*width <<= 4;
	*height <<= 4;
}

void stGetOuterSize16(stWidget widget, int *width16, int *height16)
{
	METHODS(widget).getOuterSize16(widget, width16, height16);
}

void stSetBorderWidth(stWidget widget, int width)
{
	stSetBorderWidth16(widget, width << 4);
}

void stSetBorderWidth16(stWidget widget, int width16)
{
	METHODS(widget).setBorderWidth16(widget, width16);
}

void stGetBorderWidth(stWidget widget, int *width)
{
	stGetBorderWidth16(widget, width);
	*width >>= 4;
}

void stGetBorderWidth16(stWidget widget, int *width16)
{
	METHODS(widget).getBorderWidth16(widget, width16);
}

void stSetBackgroundColor(stWidget widget, stTcolor4 *color)
{
	METHODS(widget).setBackgroundColor(widget, color);
}

void stGetBackgroundColor(stWidget widget, stTcolor4 *color)
{
	METHODS(widget).getBackgroundColor(widget, color);
}

void stSetBorderColor(stWidget widget, stTcolor1 *color)
{
	METHODS(widget).setBorderColor(widget, color);
}

void stGetBorderColor(stWidget widget, stTcolor1 *color)
{
	METHODS(widget).getBorderColor(widget, color);
}

void stShow(stWidget widget)
{
	if (widget->core.isShown != 1) {
		widget->core.isShown = 1;
		_stMakePseudoEvent(widget);
	}
}

void stHide(stWidget widget)
{
	if (widget->core.isShown != 0) {
		widget->core.isShown = 0;
		_stMakePseudoEvent(widget);
	}
}

/* The composite widget at the root of the tree of the widget; NULL when there is none. */
stWidget stGetAncestor(stWidget widget)
{
	if (widget->core.ancestor != NULL)
		return widget->core.ancestor;
	if (widget->core.parent == NULL)
		return stIsSubclass(widget, st_compositeClass) ? widget : NULL;
	return widget->core.ancestor = stGetAncestor(widget->core.parent);
}

stWidget stGetParent(stWidget widget)
{
	return widget->core.parent;
}

int stIsInside(stWidget widget, int offsetX16, int offsetY16, int x16, int y16)
{
	if (METHODS(widget).isInside != NULL)
		return METHODS(widget).isInside(widget, offsetX16, offsetY16, x16, y16);
	return 0;
}

void stSetMetaAlphaValue(stWidget widget, int alpha)
{
	METHODS(widget).setMetaAlphaValue(widget, alpha);
}

void stGetMetaAlphaValue(stWidget widget, int *alpha)
{
	METHODS(widget).getMetaAlphaValue(widget, alpha);
}

void stResetMetaFader(stWidget widget, int mode)
{
	METHODS(widget).resetMetaFader(widget, mode);
}

void stStartConvenienceAnimation(stWidget widget)
{
	METHODS(widget).startConvenienceAnimation(widget);
}

void stStopConvenienceAnimation(stWidget widget)
{
	METHODS(widget).stopConvenienceAnimation(widget);
}

void stSetUserDataList(stWidget widget, int num, void *list)
{
	widget->core.numUserDataList = num;
	widget->core.userDataList = list;
}

void stGetUserDataList(stWidget widget, int *num, void **list)
{
	*num = widget->core.numUserDataList;
	*list = widget->core.userDataList;
}

char *stGetInstanceName(stWidget widget)
{
	return widget->core.instanceName;
}

char *stGetClassName(stWidget widget)
{
	return widget->core.widgetClass->core.className;
}

/* Prints the resources of the widget, and of its children when it is a composite. */
stWidget stDumpResources(stWidget widget)
{
	int depth = dumpDepth++;

	if (METHODS(widget).dumpResources != NULL) {
		char *name = stGetInstanceName(widget);

		_stFPrintf("==== \"%s\" : %s ====\n", name, stGetClassName(widget));
		_stFPrintf("  this: <0x%8.8x>\n", widget);
		_stFPrintf("  parent: <0x%8.8x>\n", widget->core.parent);
		METHODS(widget).dumpResources(widget, widget->core.widgetClass);
		_stFPrintf("^^^^^^^^\n\n");
	}
	if (--dumpDepth == 0)
		__ST_DEBUG_DumpResourcesFD = -1;
	return widget;
}

void _stCalcSensitiveRegion(stWidget widget)
{
	if (METHODS(widget).calcSensitiveRegion != NULL)
		METHODS(widget).calcSensitiveRegion(widget);
}

/* Tell a widget that a child of it has changed. */
void _stChildResized(stWidget widget, stWidget child)
{
	if (METHODS(widget).childResized != NULL)
		METHODS(widget).childResized(widget, child);
}

void _stChildMoved(stWidget widget, stWidget child)
{
	if (METHODS(widget).childMoved != NULL)
		METHODS(widget).childMoved(widget, child);
}

void _stSetFocus(stWidget widget, int hasFocus)
{
	METHODS(widget).setFocus(widget, hasFocus);
}

void _stCheckVisible(stWidget widget)
{
	if (METHODS(widget).checkVisible != NULL)
		METHODS(widget).checkVisible(widget);
}

/* Passes an event to a part of a widget; returns 1 when the part takes it. */
int _stEventProc_forParts(stWidget owner, stTevent *event, int offsetX16, int offsetY16, stWidget part)
{
	int isMouseEvent = stwEvent__IsThisMouseEvent(event);
	int isThereGrabber = _stIsThereGrabber(owner);
	int isInside, hasLeft;

	if (!part->core.isShown || !part->core.sensitive || part->core.isDestroying)
		return 0;
	if (isMouseEvent) {
		if (handleMouseEvent(owner, event, offsetX16, offsetY16, part, isThereGrabber, &isInside, &hasLeft))
			return 1;
	} else {
		if (handleKeyboardEvent(owner, event, offsetX16, offsetY16, part))
			return 1;
	}
	return 0;
}

void stSetDebug(stWidget widget, int debug)
{
	widget->core.debug = debug;
}

int stGetDebug(stWidget widget)
{
	return widget->core.debug;
}

static void classInitialize(void)
{
	initSinTable();
}

static void classPartInitialize(stWidgetClass widgetClass)
{
	_stInitVirtualFunction(widgetClass, (void **)&widgetClass->core.methods, ST_NUM_METHODS(stTcoreMethods));
}

static void preInitialize(stWidget widget, stWidget parent, stTarg *volatile args, volatile int numArgs)
{
	stwCallbackList__ClearAll(&widget->core.createCallback, ST_NUM_CORE_CALLBACKS);
}

static void postInitialize(stWidget widget, stWidget parent, stTarg *volatile args, volatile int numArgs)
{
	stTanyCallbackData data;

	if (widget->core.createCallback != NULL) {
		data.reason = stCR_CREATE;
		stwCallbackList__CallThem(widget->core.createCallback, widget, &data);
	}
}

static void initialize(stWidget widget, stWidget parent, stTarg *volatile args, volatile int numArgs)
{
	stTarg helpArgs[ST_MAX_ARGS];
	int n = 0;
	int screenWidth = stllScreenWidth;
	int screenHeight = stllScreenHeight;

	widget->core.isShown = 1;
	widget->core.parent = NULL;
	widget->core.ancestor = NULL;
	widget->core.isDestroying = 0;
	widget->core.destroyPhase = 0;
	widget->core.mouseCursorType = stdCursorArrow;
	widget->core.hasFocus = 0;
	widget->core.hadFocus = 0;
	widget->core.metaFaderFrom = 0;
	widget->core.metaFaderTo = ST_META_ALPHA_MAX;
	widget->core.reserved_4D4 = 0;
	widget->core.metaFaderMode = stMetaFaderNone;
	widget->core.metaFaderHide = 0;
	widget->core.offsetX = ST_CENTER_OFFSET16(screenWidth);
	widget->core.offsetY = ST_CENTER_OFFSET16(screenHeight);
	widget->core.screenWidth = screenWidth;
	widget->core.screenHeight = screenHeight;
	widget->core.drawY = widget->core.y;
	widget->core.drawHeight = widget->core.height;
	stwInterpolation__Init(&widget->core.metaFader);
	widget->core.isConvenienceAnimating = 0;
	stwInterpolation__Init(&widget->core.convenienceAnimator);
	widget->core.multiClickTimer = NULL;
	widget->core.multiClickCount = 0;
	initPackets(widget);
	widget->core.updateCount = STLL_NUM_FRAME_BUFFERS;
	if (widget->core.haveHelpMessage) {
		stSetArg(helpArgs, n, stNhaveHelpMessage, 0);
		stSetArg(helpArgs, n, stNx16, 0);
		stSetArg(helpArgs, n, stNy16, 0);
		stSetArg(helpArgs, n, stNwidth16, 0);
		stSetArg(helpArgs, n, stNheight16, 0);
		stSetArg(helpArgs, n, stNborderWidth, 1);
		stSetArg(helpArgs, n, stNstring_p, widget->core.instanceName);
		stSetArg(helpArgs, n, stNgeometryDecidePolicy, stGeometryFromLabel);
		stSetArg(helpArgs, n, stNhasBackground, 1);
		widget->core.helpLabel = stCreateLabel(NULL, widget->core.instanceName, helpArgs, n);
	} else {
		widget->core.helpLabel = NULL;
	}
}

static void destroy(stWidget widget, stWidget topLevelShell)
{
	stTanyCallbackData data;

	if (widget->core.repeatTimer != NULL)
		stApplicationShell__RemoveTimeOut(stGetAncestor(widget), widget->core.repeatTimer);
	if (widget->core.multiClickTimer != NULL)
		stApplicationShell__RemoveTimeOut(stGetAncestor(widget), widget->core.multiClickTimer);
	if (widget->core.destroyCallback != NULL) {
		data.reason = stCR_DESTROY;
		stwCallbackList__CallThem(widget->core.destroyCallback, widget, &data);
	}
	stwCallbackList__DeleteAll(&widget->core.createCallback, ST_NUM_CORE_CALLBACKS);
	if (widget->core.haveHelpMessage)
		stDestroyWidget_forParts(widget->core.helpLabel, topLevelShell);
}

static void draw(stWidget widget)
{
	stTanyCallbackData data;

	__ST_DEBUG_DrewWidgetCount++;
	if (widget->core.updateCount != 0 && METHODS(widget).calcSensitiveRegion != NULL)
		METHODS(widget).calcSensitiveRegion(widget);
	if (widget->core.drawCallback != NULL) {
		data.reason = stCR_DRAW;
		stwCallbackList__CallThem(widget->core.drawCallback, widget, &data);
	}
	if (widget->core.hasBackground)
		stllDma__AddRefGifData(&widget->core.packet[widget->core.packetIndex], sizeof(stTcorePacket) / 16);
	if (widget->core.userDrawProc != NULL)
		widget->core.userDrawProc(widget, widget->core.x, widget->core.y, widget->core.userDataList,
		    widget->core.numUserDataList, 0);
	widget->core.packetIndex ^= 1;
	widget->core.hadFocus = widget->core.hasFocus;
}

static void noDraw(stWidget widget)
{
	stTanyCallbackData data;

	__ST_DEBUG_DrewWidgetCount++;
	if (widget->core.updateCount != 0 && METHODS(widget).calcSensitiveRegion != NULL)
		METHODS(widget).calcSensitiveRegion(widget);
	if (widget->core.noDrawCallback != NULL) {
		data.reason = stCR_NO_DRAW;
		stwCallbackList__CallThem(widget->core.noDrawCallback, widget, &data);
	}
	widget->core.packetIndex ^= 1;
	widget->core.hadFocus = widget->core.hasFocus;
}

static void updatePacket(stWidget widget)
{
	widget->core.updateCount--;
	updateColors(widget);
	updatePositions(widget);
	updateSemiTrans(widget);
}

static void noDrawParts(stWidget widget)
{
	if (DRAW_HELP_MESSAGE && widget->core.haveHelpMessage)
		stNoDraw(widget->core.helpLabel);
}

/* Only a composite widget has children. */
static void deleteChild(stWidget widget, stWidget child)
{}

static void addChild(stWidget widget, stWidget child)
{}

static void setFocus(stWidget widget, int hasFocus)
{
	widget->core.hasFocus = hasFocus;
}

static void grab(stWidget widget)
{
	stTanyCallbackData data;

	data.reason = stCR_GRAB;
	stwCallbackList__CallThem(widget->core.grabCallback, widget, &data);
}

static void unGrab(stWidget widget)
{
	stTanyCallbackData data;

	stApplicationShell__RemoveTimeOut(stGetAncestor(widget), widget->core.repeatTimer);
	widget->core.repeatTimer = NULL;
	data.reason = stCR_UNGRAB;
	stwCallbackList__CallThem(widget->core.unGrabCallback, widget, &data);
}

static void setMetaAlphaValue(stWidget widget, int alpha)
{
	widget->core.metaAlphaValue = alpha;
	widget->core.updateCount = STLL_NUM_FRAME_BUFFERS;
}

static void getMetaAlphaValue(stWidget widget, int *alpha)
{
	*alpha = widget->core.metaAlphaValue;
}

static void resetMetaFader(stWidget widget, int mode)
{
	widget->core.metaFaderMode = mode;
	switch (mode) {
	case stMetaFaderFadeIn:
		widget->core.metaFaderFrom = 0;
		widget->core.metaFaderTo = ST_META_ALPHA_MAX;
		stwInterpolation__Reset(&widget->core.metaFader);
		widget->core.metaFaderHide = 0;
		break;
	case stMetaFaderFadeOut:
	case stMetaFaderFadeOutAndHide:
		widget->core.metaFaderFrom = ST_META_ALPHA_MAX;
		widget->core.metaFaderTo = 0;
		stwInterpolation__Reset(&widget->core.metaFader);
		if (mode == stMetaFaderFadeOutAndHide)
			widget->core.metaFaderHide = 1;
		else
			widget->core.metaFaderHide = 0;
		break;
	case stMetaFaderNone:
	default:
		if (widget->core.metaFaderHide)
			stHide(widget);
		break;
	}
}

static void stepMetaFader(stWidget widget)
{
	if (widget->core.metaFaderMode == stMetaFaderNone)
		return;
	/* NOTE: bug: the mode is cleared without resetMetaFader, so stMetaFaderFadeOutAndHide does not hide. */
	if (stwInterpolation__Next(&widget->core.metaFader))
		widget->core.metaFaderMode = stMetaFaderNone;
	widget->core.metaAlphaValue =
	    stwInterpolation__GetValue(&widget->core.metaFader, widget->core.metaFaderFrom, widget->core.metaFaderTo);
	widget->core.updateCount = STLL_NUM_FRAME_BUFFERS;
}

static void startConvenienceAnimation(stWidget widget)
{
	stwInterpolation__Reset(&widget->core.convenienceAnimator);
	widget->core.isConvenienceAnimating = 1;
}

static void stopConvenienceAnimation(stWidget widget)
{
	stwInterpolation__Reset(&widget->core.convenienceAnimator);
	widget->core.isConvenienceAnimating = 0;
}

static void stepConvenienceAnimation(stWidget widget)
{
	if (!widget->core.isConvenienceAnimating)
		return;
	if (stwInterpolation__Next(&widget->core.convenienceAnimator))
		widget->core.isConvenienceAnimating = 0;
}

static void initPackets(stWidget widget)
{
	widget->core.packetIndex = 0;
	initBorderPacket(widget);
	initBackgroundPacket(widget);
	widget->core.packet[1] = widget->core.packet[0];
}

static void initBorderPacket(stWidget widget)
{
	stTcorePacket *packet = &widget->core.packet[widget->core.packetIndex];
	u_int i;

	stllGif__MakeGifPacketHeader_PACKED_AD(&packet->border.tag, 6 + ST_NUM_FRAME_VERTICES);
	STLL_SET_TEST(&packet->border.test);
	STLL_SET_CLAMP(&packet->border.clamp);
	STLL_SET_ALPHA(&packet->border.alpha);
	STLL_SET_PABE(&packet->border.pabe);
	STLL_SET_PRIM(&packet->border.prim, PS2_GS_PRIM_PRIM_TRISTRIP, PS2_GS_PRIM_IIP_FLAT,
	    widget->core.backgroundSemiTrans, PS2_GS_PRIM_FIX_FIXDDA);
	stllGs__RegisterAddrAndParameters(&packet->border.color, PS2_GS_RGBAQ, stllGsEnd);
	for (i = 0; i < ST_NUM_FRAME_VERTICES; i++)
		stllGs__RegisterAddrAndParameters(&packet->border.vertex[i], PS2_GS_XYZ2, stllGsEnd);
}

static void initBackgroundPacket(stWidget widget)
{
	stTcorePacket *packet = &widget->core.packet[widget->core.packetIndex];

	stllGif__MakeGifPacketHeader_PACKED_AD(&packet->background.tag, 4 + 4 * 2);
	STLL_SET_TEST(&packet->background.test);
	STLL_SET_ALPHA(&packet->background.alpha);
	STLL_SET_PABE(&packet->background.pabe);
	STLL_SET_PRIM(&packet->background.prim, PS2_GS_PRIM_PRIM_TRISTRIP, PS2_GS_PRIM_IIP_GOURAUD,
	    widget->core.backgroundSemiTrans, PS2_GS_PRIM_FIX_NOFIXDDA);
	stllGs__RegisterAddrAndParameters(&packet->background.corner[0].color, PS2_GS_RGBAQ, stllGsEnd);
	stllGs__RegisterAddrAndParameters(&packet->background.corner[0].position, PS2_GS_XYZ2, stllGsEnd);
	stllGs__RegisterAddrAndParameters(&packet->background.corner[1].color, PS2_GS_RGBAQ, stllGsEnd);
	stllGs__RegisterAddrAndParameters(&packet->background.corner[1].position, PS2_GS_XYZ2, stllGsEnd);
	stllGs__RegisterAddrAndParameters(&packet->background.corner[2].color, PS2_GS_RGBAQ, stllGsEnd);
	stllGs__RegisterAddrAndParameters(&packet->background.corner[2].position, PS2_GS_XYZ2, stllGsEnd);
	stllGs__RegisterAddrAndParameters(&packet->background.corner[3].color, PS2_GS_RGBAQ, stllGsEnd);
	stllGs__RegisterAddrAndParameters(&packet->background.corner[3].position, PS2_GS_XYZ2, stllGsEnd);
}

static void updateSemiTrans(stWidget widget)
{
	stTcorePacket *packet = &widget->core.packet[widget->core.packetIndex];

	packet->background.prim.d.ABE = packet->border.prim.d.ABE = widget->core.backgroundSemiTrans;
}

static void updateColors(stWidget widget)
{
	updateBorderColor(widget);
	updateBackgroundColor(widget);
}

static void updateBorderColor(stWidget widget)
{
	stTcorePacket *packet = &widget->core.packet[widget->core.packetIndex];

	packet->border.color.d.R = widget->core.borderColor.r;
	packet->border.color.d.G = widget->core.borderColor.g;
	packet->border.color.d.B = widget->core.borderColor.b;
	packet->border.color.d.A = widget->core.metaAlphaValue * widget->core.borderColor.a / ST_META_ALPHA_MAX;
}

static void updateBackgroundColor(stWidget widget)
{
	stTcorePacket *packet = &widget->core.packet[widget->core.packetIndex];

	packet->background.corner[0].color.d.R = widget->core.backgroundColor.c[0].r;
	packet->background.corner[0].color.d.G = widget->core.backgroundColor.c[0].g;
	packet->background.corner[0].color.d.B = widget->core.backgroundColor.c[0].b;
	packet->background.corner[0].color.d.A =
	    widget->core.metaAlphaValue * widget->core.backgroundColor.c[0].a / ST_META_ALPHA_MAX;
	packet->background.corner[1].color.d.R = widget->core.backgroundColor.c[1].r;
	packet->background.corner[1].color.d.G = widget->core.backgroundColor.c[1].g;
	packet->background.corner[1].color.d.B = widget->core.backgroundColor.c[1].b;
	packet->background.corner[1].color.d.A =
	    widget->core.metaAlphaValue * widget->core.backgroundColor.c[1].a / ST_META_ALPHA_MAX;
	packet->background.corner[2].color.d.R = widget->core.backgroundColor.c[2].r;
	packet->background.corner[2].color.d.G = widget->core.backgroundColor.c[2].g;
	packet->background.corner[2].color.d.B = widget->core.backgroundColor.c[2].b;
	packet->background.corner[2].color.d.A =
	    widget->core.metaAlphaValue * widget->core.backgroundColor.c[2].a / ST_META_ALPHA_MAX;
	packet->background.corner[3].color.d.R = widget->core.backgroundColor.c[3].r;
	packet->background.corner[3].color.d.G = widget->core.backgroundColor.c[3].g;
	packet->background.corner[3].color.d.B = widget->core.backgroundColor.c[3].b;
	packet->background.corner[3].color.d.A =
	    widget->core.metaAlphaValue * widget->core.backgroundColor.c[3].a / ST_META_ALPHA_MAX;
}

static void updatePositions(stWidget widget)
{
	updateBorderPosition(widget);
	updateBackgroundPosition(widget);
	updateHelpPosition(widget);
}

static void updateBorderPosition(stWidget widget)
{
	stTcorePacket *packet = &widget->core.packet[widget->core.packetIndex];
	stllAD_XYZ *vertex = packet->border.vertex;
	int x0 = widget->core.offsetX + widget->core.x;
	int y0 = widget->core.offsetY + widget->core.drawY;
	int borderWidth = widget->core.borderWidth;
	int x1 = x0 + (widget->core.width + 2 * borderWidth);
	int y1 = y0 + (widget->core.drawHeight + 2 * borderWidth);

	vertex[0].d.X = x0;
	vertex[0].d.Y = y1;
	vertex[1].d.X = x0 + borderWidth;
	vertex[1].d.Y = y1 - borderWidth;
	vertex[2].d.X = x0;
	vertex[2].d.Y = y0;
	vertex[3].d.X = x0 + borderWidth;
	vertex[3].d.Y = y0 + borderWidth;
	vertex[4].d.X = x1;
	vertex[4].d.Y = y0;
	vertex[5].d.X = x1 - borderWidth;
	vertex[5].d.Y = y0 + borderWidth;
	vertex[6].d.X = x1;
	vertex[6].d.Y = y1;
	vertex[7].d.X = x1 - borderWidth;
	vertex[7].d.Y = y1 - borderWidth;
	vertex[8].d.X = x0;
	vertex[8].d.Y = y1;
	vertex[9].d.X = x0 + borderWidth;
	vertex[9].d.Y = y1 - borderWidth;
}

static void updateBackgroundPosition(stWidget widget)
{
	stTbackgroundPacket *packet = &widget->core.packet[widget->core.packetIndex].background;

	packet->corner[0].position.d.X = widget->core.offsetX + widget->core.x + widget->core.borderWidth;
	packet->corner[0].position.d.Y = widget->core.offsetY + widget->core.drawY + widget->core.borderWidth;
	packet->corner[1].position.d.X =
	    widget->core.offsetX + widget->core.x + widget->core.borderWidth + widget->core.width;
	packet->corner[1].position.d.Y = widget->core.offsetY + widget->core.drawY + widget->core.borderWidth;
	packet->corner[2].position.d.X = widget->core.offsetX + widget->core.x + widget->core.borderWidth;
	packet->corner[2].position.d.Y =
	    widget->core.offsetY + widget->core.drawY + widget->core.borderWidth + widget->core.drawHeight;
	packet->corner[3].position.d.X =
	    widget->core.offsetX + widget->core.x + widget->core.borderWidth + widget->core.width;
	packet->corner[3].position.d.Y =
	    widget->core.offsetY + widget->core.drawY + widget->core.borderWidth + widget->core.drawHeight;
}

static void updateHelpPosition(stWidget widget)
{
	if (widget->core.haveHelpMessage)
		stSetPosition16(widget->core.helpLabel, widget->core.x + (40 << 4), widget->core.y + (40 << 4));
}

static void setPosition16(stWidget widget, int x16, int y16)
{
	if (x16 == widget->core.x && y16 == widget->core.y)
		return;
	widget->core.x = x16;
	widget->core.y = y16;
	widget->core.drawY = y16;
	positionChanged(widget);
	if (widget->core.parent != NULL)
		_stChildMoved(widget->core.parent, widget);
	_stMakePseudoEvent(widget);
}

static void getPosition16(stWidget widget, int *x16, int *y16)
{
	*x16 = widget->core.x;
	*y16 = widget->core.y;
}

static void setSize16(stWidget widget, int width16, int height16)
{
	if (width16 == widget->core.width && height16 == widget->core.height)
		return;
	if (width16 < 0)
		width16 = 0;
	if (height16 < 0)
		height16 = 0;
	widget->core.width = width16;
	widget->core.height = height16;
	widget->core.drawHeight = height16;
	sizeChanged(widget);
	if (widget->core.parent != NULL)
		_stChildResized(widget->core.parent, widget);
	_stMakePseudoEvent(widget);
}

static void getSize16(stWidget widget, int *width16, int *height16)
{
	*width16 = widget->core.width;
	*height16 = widget->core.height;
}

static void setOffset16(stWidget widget, int x16, int y16)
{
	widget->core.offsetX = x16;
	widget->core.offsetY = y16;
	widget->core.updateCount = STLL_NUM_FRAME_BUFFERS;
}

static void getOffset16(stWidget widget, int *x16, int *y16)
{
	*x16 = widget->core.offsetX;
	*y16 = widget->core.offsetY;
}

/* The position of the inside of the widget in its shell. */
static void getAbsolutePosition16(stWidget widget, int *x16, int *y16)
{
	if (widget->core.parent != NULL) {
		if (METHODS(widget->core.parent).getAbsolutePosition16 != NULL) {
			METHODS(widget->core.parent).getAbsolutePosition16(widget->core.parent, x16, y16);
			*x16 += widget->core.x + widget->core.borderWidth;
			*y16 += widget->core.y + widget->core.borderWidth;
		}
	} else {
		*x16 = 0;
		*y16 = 0;
	}
}

static void getOuterSize16(stWidget widget, int *width16, int *height16)
{
	*width16 = widget->core.width + 2 * widget->core.borderWidth;
	*height16 = widget->core.height + 2 * widget->core.borderWidth;
}

static void setBorderWidth16(stWidget widget, int width16)
{
	widget->core.borderWidth = width16;
	sizeChanged(widget);
	if (widget->core.parent != NULL)
		_stChildResized(widget->core.parent, widget);
}

static void getBorderWidth16(stWidget widget, int *width16)
{
	*width16 = widget->core.borderWidth;
}

static void setBackgroundColor(stWidget widget, stTcolor4 *color)
{
	widget->core.backgroundColor = *color;
	widget->core.updateCount = STLL_NUM_FRAME_BUFFERS;
}

static void getBackgroundColor(stWidget widget, stTcolor4 *color)
{
	*color = widget->core.backgroundColor;
}

static void setBorderColor(stWidget widget, stTcolor1 *color)
{
	widget->core.borderColor = *color;
	widget->core.updateCount = STLL_NUM_FRAME_BUFFERS;
}

static void getBorderColor(stWidget widget, stTcolor1 *color)
{
	*color = widget->core.borderColor;
}

/* Returns 1 when the event has been handled. */
static int eventProc(stWidget widget, stTevent *event, int offsetX16, int offsetY16)
{
	__ST_DEBUG_pInstanceName = widget->core.instanceName;
	__ST_DEBUG_pClassName = widget->core.widgetClass->core.className;
	__ST_DEBUG_EventX = (event->x - offsetX16) >> 4;
	__ST_DEBUG_EventY = (event->y - offsetY16) >> 4;
	__ST_DEBUG_Number = 0;
	__ST_DEBUG_EventTypeName = stEventTypeName[event->type];
	widget->core.lastEventType = event->type;

	switch (event->type) {
	case stEventMouseMotion:
		if (widget->core.mousePointerMotionCallback != NULL) {
			stTpointerCallbackData data;

			data.reason = stCR_MOUSE_POINTER_MOTION;
			data.x = event->x;
			data.y = event->y;
			stwCallbackList__CallThem(widget->core.mousePointerMotionCallback, widget, &data);
		}
		widget->core.pointerX = event->x - offsetX16 - widget->core.x;
		widget->core.pointerY = event->y - offsetY16 - widget->core.y;
		return 1;

	case stEventMouseButton1Motion:
	case stEventMouseButton2Motion:
	case stEventMouseButton3Motion:
		if (widget->core.mouseButtonMotionCallback != NULL) {
			stTbuttonCallbackData data;

			data.reason = stCR_MOUSE_BUTTON_MOTION;
			data.x = event->x;
			data.y = event->y;
			switch (event->type) {
			case stEventMouseButton1Motion:
				data.button = 1;
				break;
			case stEventMouseButton2Motion:
				data.button = 2;
				break;
			case stEventMouseButton3Motion:
			default:
				data.button = 3;
				break;
			}
			stwCallbackList__CallThem(widget->core.mouseButtonMotionCallback, widget, &data);
		}
		widget->core.pointerX = event->x - offsetX16 - widget->core.x;
		widget->core.pointerY = event->y - offsetY16 - widget->core.y;
		widget->core.buttonX = event->x;
		widget->core.buttonY = event->y;
		return 1;

	case stEventMouseButton1Press:
	case stEventMouseButton2Press:
	case stEventMouseButton3Press:
		if (widget->core.repeatTimer != NULL)
			stApplicationShell__RemoveTimeOut(stGetAncestor(widget), widget->core.repeatTimer);
		if (widget->core.initialDelay != 0)
			widget->core.repeatTimer = stApplicationShell__AddTimeOut(stGetAncestor(widget),
			    widget->core.initialDelay, (long long)(int)widget, repeatSelect);
		if (widget->core.multiClickDelay != 0)
			widget->core.multiClickCount =
			    widget->core.multiClickCount % widget->core.multiClickMaximumCount + 1;
		if (widget->core.multiClickTimer != NULL)
			stApplicationShell__RemoveTimeOut(stGetAncestor(widget), widget->core.multiClickTimer);
		widget->core.multiClickTimer = stApplicationShell__AddTimeOut(stGetAncestor(widget),
		    widget->core.multiClickDelay, (long long)(int)widget, endMultiClick);
		if (widget->core.mouseButtonPressCallback != NULL) {
			stTbuttonCallbackData data;

			data.reason = stCR_MOUSE_BUTTON_PRESS;
			data.x = event->x;
			data.y = event->y;
			switch (event->type) {
			case stEventMouseButton1Press:
				data.button = 1;
				break;
			case stEventMouseButton2Press:
				data.button = 2;
				break;
			case stEventMouseButton3Press:
			default:
				data.button = 3;
				break;
			}
			stwCallbackList__CallThem(widget->core.mouseButtonPressCallback, widget, &data);
		}
		widget->core.pointerX = event->x - offsetX16 - widget->core.x;
		widget->core.pointerY = event->y - offsetY16 - widget->core.y;
		widget->core.buttonX = event->x;
		widget->core.buttonY = event->y;
		return 1;

	case stEventMouseButton1Release:
	case stEventMouseButton2Release:
	case stEventMouseButton3Release:
		stApplicationShell__RemoveTimeOut(stGetAncestor(widget), widget->core.repeatTimer);
		widget->core.repeatTimer = NULL;
		if (widget->core.mouseButtonReleaseCallback != NULL) {
			stTbuttonCallbackData data;

			data.reason = stCR_MOUSE_BUTTON_RELEASE;
			data.x = event->x;
			data.y = event->y;
			switch (event->type) {
			case stEventMouseButton1Release:
				data.button = 1;
				break;
			case stEventMouseButton2Release:
				data.button = 2;
				break;
			case stEventMouseButton3Release:
			default:
				data.button = 3;
				break;
			}
			stwCallbackList__CallThem(widget->core.mouseButtonReleaseCallback, widget, &data);
		}
		widget->core.pointerX = event->x - offsetX16 - widget->core.x;
		widget->core.pointerY = event->y - offsetY16 - widget->core.y;
		if (METHODS(widget).isInside(widget, offsetX16, offsetY16, event->x, event->y)) {
			if (widget->core.selectCallback != NULL) {
				stTanyCallbackData data;

				data.reason = stCR_SELECT;
				stwCallbackList__CallThem(widget->core.selectCallback, widget, &data);
			}
		}
		return 1;

	case stEventMouseWheelRotate:
		if (widget->core.mouseWheelRotateCallback != NULL) {
			stTwheelCallbackData data;

			data.reason = stCR_MOUSE_WHEEL_ROTATE;
			data.x = event->x;
			data.y = event->y;
			data.rotation = event->detail;
			stwCallbackList__CallThem(widget->core.mouseWheelRotateCallback, widget, &data);
		}
		return 1;
	}
	return 0;
}

static int setValues(stWidget widget, stWidget updated, stWidget old, stTarg *args, int numArgs)
{
	int isChanged = 0;
	int isBorderColorChanged = 0;
	int isBackgroundColorChanged = 0;
	int isSemiTransChanged = 0;
	int isVisibilityChanged = 0;
	int isGeometryChanged = 0;

	if (updated->core.x != old->core.x || updated->core.y != old->core.y) {
		stSetPosition16(widget, updated->core.x, updated->core.y);
		isGeometryChanged++;
		isVisibilityChanged++;
		isChanged = 1;
	}
	if (updated->core.width != old->core.width || updated->core.height != old->core.height) {
		stSetSize16(widget, updated->core.width, updated->core.height);
		isGeometryChanged++;
		isVisibilityChanged++;
		isChanged = 1;
	}
	if (updated->core.borderWidth != old->core.borderWidth) {
		stSetBorderWidth16(widget, updated->core.borderWidth);
		isVisibilityChanged++;
		isChanged = 1;
	}
	if (!_stIsEqual_Color1(&updated->core.borderColor, &old->core.borderColor)) {
		widget->core.borderColor = updated->core.borderColor;
		isBorderColorChanged = 1;
		isChanged = 1;
	}
	if (!_stIsEqual_Color4(&updated->core.backgroundColor, &old->core.backgroundColor)) {
		widget->core.backgroundColor = updated->core.backgroundColor;
		isBackgroundColorChanged = 1;
		isChanged = 1;
	}
	if (updated->core.backgroundTexture_p != old->core.backgroundTexture_p)
		isChanged = 1;
	if (updated->core.backgroundSemiTrans != old->core.backgroundSemiTrans) {
		widget->core.backgroundSemiTrans = updated->core.backgroundSemiTrans;
		isSemiTransChanged = 1;
		isChanged = 1;
	}
	if (updated->core.sensitive != old->core.sensitive) {
		widget->core.sensitive = updated->core.sensitive;
		isChanged = 1;
	}
	if (isBorderColorChanged || isBackgroundColorChanged || isSemiTransChanged || isGeometryChanged)
		widget->core.updateCount = STLL_NUM_FRAME_BUFFERS;
	if (isVisibilityChanged && METHODS(widget).checkVisible != NULL)
		METHODS(widget).checkVisible(widget);
	return isChanged;
}

static int getValues(stWidget widget, stTarg *args, int numArgs)
{
	return 1;
}

/* Clips the widget with all its parents. */
static int checkVisible(stWidget widget)
{
	stWidget parent;
	int x, y, width, height;
	int x0, y0, x1, y1;

	if (widget->core.sticky)
		return widget->core.isVisible = 1;
	if (widget->core.parent == NULL)
		return widget->core.isVisible = 0;
	parent = widget->core.parent;
	x0 = widget->core.x;
	y0 = widget->core.y;
	x1 = x0 + widget->core.width + 2 * widget->core.borderWidth;
	y1 = y0 + widget->core.height + 2 * widget->core.borderWidth;
	do {
		stComposite__CalcChildrenDrawableRect(parent, &x, &y, &width, &height);
		_stBoxAndBox(0, 0, width, height, &x0, &y0, &x1, &y1);
		if (x0 >= x1 || y0 >= y1)
			return widget->core.isVisible = 0;
		x0 += x;
		x1 += x;
		y0 += y;
		y1 += y;
		parent = parent->core.parent;
	} while (parent != NULL);
	return widget->core.isVisible = 1;
}

static void calcSensitiveRegion(stWidget widget)
{
	widget->core.sensitiveX0 = widget->core.x;
	widget->core.sensitiveY0 = widget->core.y;
	widget->core.sensitiveX1 = widget->core.x + 2 * widget->core.borderWidth + widget->core.width;
	widget->core.sensitiveY1 = widget->core.y + 2 * widget->core.borderWidth + widget->core.height;
}

static int isInside(stWidget widget, int offsetX16, int offsetY16, int x16, int y16)
{
	if (widget->core.sticky)
		return 1;
	x16 -= offsetX16;
	y16 -= offsetY16;
	if (x16 >= widget->core.sensitiveX0 && x16 < widget->core.sensitiveX1 && y16 >= widget->core.sensitiveY0
	    && y16 < widget->core.sensitiveY1)
		return 1;
	return 0;
}

static void reservedMethod(stWidget widget)
{}

static void dumpResources(stWidget widget, stWidgetClass widgetClass)
{
	if (widgetClass->core.superclass != NULL)
		dumpResources(widget, widgetClass->core.superclass);
	_stFPrintf("  ---- %s part resources ----\n", widgetClass->core.className);
	stwResourceConv__Dump(widget, widgetClass->core.resources, widgetClass->core.numResources);
}

static void sizeChanged(stWidget widget)
{
	widget->core.updateCount = STLL_NUM_FRAME_BUFFERS;
}

static void positionChanged(stWidget widget)
{
	widget->core.updateCount = STLL_NUM_FRAME_BUFFERS;
}

/* An event of the mouse goes to a part when the pointer is on it, or when it is the grabber. */
static int handleMouseEvent(stWidget owner, stTevent *event, int offsetX16, int offsetY16, stWidget part,
    int isThereGrabber, int *isInside, int *hasLeft)
{
	int canHandle = 0;
	int isGrabber = 0;
	int inside;

	*hasLeft = 0;
	inside = *isInside = METHODS(part).isInside(part, offsetX16, offsetY16, event->x, event->y);
	if (isThereGrabber) {
		if (_stIsThisGrabber_forParts(part, owner)) {
			canHandle = 1;
			isGrabber = 1;
		}
	} else {
		canHandle = 1;
	}
	if (!canHandle)
		return 0;
	if (!isGrabber && !inside)
		return 0;

	switch (event->type) {
	case stEventMouseButton1Press:
	case stEventMouseButton2Press:
	case stEventMouseButton3Press:
		if (!_stGrab_forParts(part, owner))
			return 0;
		_stCore__SetMouseCursorType_forParts(part, owner);
		break;
	case stEventMouseButton1Release:
	case stEventMouseButton2Release:
	case stEventMouseButton3Release:
		if (!_stUnGrab_forParts(part, owner))
			return 1;
		_stMakePseudoEvent(owner);
		if (!inside)
			*hasLeft = 1;
		break;
	case stEventMouseMotion:
	case stEventMouseButton1Motion:
	case stEventMouseButton2Motion:
	case stEventMouseButton3Motion:
		if (inside)
			_stCore__SetMouseCursorType_forParts(part, owner);
		else if (isGrabber)
			_stCore__SetMouseCursorType_forParts(part, owner);
		break;
	}
	return METHODS(part).eventProc(part, event, offsetX16, offsetY16);
}

static int handleKeyboardEvent(stWidget owner, stTevent *event, int offsetX16, int offsetY16, stWidget part)
{
	if (!part->core.hasFocus)
		return 0;
	return METHODS(part).eventProc(part, event, offsetX16, offsetY16);
}

static void initSinTable(void)
{
	int i;

	if (isSinTableReady)
		return;
	for (i = 0; i < SIN_TABLE_SIZE; i++)
		sinTable[i] = sin((float)i * (M_PI / 2) / SIN_TABLE_SIZE);
	isSinTableReady = 1;
}

/* Calls the select callbacks again while the button is held down. */
static void repeatSelect(stWidget shell, long long clientData, void *callData)
{
	stWidget widget = (stWidget)(int)clientData;

	if (widget->core.repeatTimer != NULL)
		stApplicationShell__RemoveTimeOut(stGetAncestor(widget), widget->core.repeatTimer);
	widget->core.repeatTimer = stApplicationShell__AddTimeOut(stGetAncestor(widget), widget->core.repeatDelay,
	    (long long)(int)widget, repeatSelect);
	if (widget->core.selectCallback != NULL) {
		stTpointerCallbackData data;

		data.x = widget->core.buttonX;
		data.y = widget->core.buttonY;
		data.reason = stCR_REPEAT;
		stwCallbackList__CallThem(widget->core.selectCallback, widget, &data);
	}
}

static void endMultiClick(stWidget shell, long long clientData, void *callData)
{
	stWidget widget = (stWidget)(int)clientData;

	widget->core.multiClickCount = 0;
	widget->core.multiClickTimer = NULL;
}
