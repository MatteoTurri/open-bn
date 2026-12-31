/*
 * The functions of ST for all the widgets: creation and destruction, the chains of the class methods, colors.
 */

#include <stdarg.h>
#include "stP.h"

char *__ST_DEBUG_pInstanceName = "NONE";
char *__ST_DEBUG_pClassName = "NONE";
int __ST_DEBUG_EventX = 0;
int __ST_DEBUG_EventY = 0;
int __ST_DEBUG_Number = 0;
char *__ST_DEBUG_EventTypeName = "NONE";
int __ST_DEBUG_DrewWidgetCount = 0;
int __ST_DEBUG_CreatedWidgetCount = 0;
int __ST_DEBUG_DestroyQueueedWidgetCount = 0;
int __ST_DEBUG_DestroyFailedWidgetCount = 0;
int __ST_DEBUG_DumpResourcesFD = -1; /* stdout */
int __ST_DEBUG_CalledCallbackCount = 0;
int __ST_DEBUG_EventCount = 0;
int __ST_DEBUG_EventCount_PseudoMouseMotion = 0;
int __ST_DEBUG_EventCount_FocusIn = 0;
int __ST_DEBUG_EventCount_FocusOut = 0;
int __ST_DEBUG_NoEffectSetValuesCount = 0;

static void destroyChain(stWidgetClass widgetClass, stWidget widget, stWidget topLevelShell);
static void initializeClass(stWidgetClass widgetClass);
static void initializeClassParts(stWidgetClass widgetClass, stWidgetClass partClass);
static void setParent(stWidget widget, stWidget parent);
static void preInitializeChain(stWidgetClass widgetClass, stWidget widget, stWidget parent, stTarg *args, int numArgs);
static void initializeChain(stWidgetClass widgetClass, stWidget widget, stWidget parent, stTarg *args, int numArgs);
static void postInitializeChain(stWidgetClass widgetClass, stWidget widget, stWidget parent, stTarg *args, int numArgs);
static void setDefaults(stWidgetClass widgetClass, stWidget widget);
static void storeResources(stWidgetClass widgetClass, stWidget widget, stTarg *args, int numArgs);

/* Whether the widget is of the class or of a subclass of it. */
int stIsSubclass(stWidget widget, stWidgetClass widgetClass)
{
	stWidgetClass c = widget->core.widgetClass;

	if (c == widgetClass)
		return 1;
	c = c->core.superclass;
	for (;;) {
		if (c == NULL)
			return 0;
		if (c == widgetClass)
			return 1;
		c = c->core.superclass;
	}
}

/* The next four change the order of a widget among its siblings; the top is drawn last. */
stWidget stSendToTop(stWidget widget)
{
	if (widget->core.parent != NULL)
		stComposite__SendToTop(widget->core.parent, widget);
	return widget;
}

stWidget stSendToBottom(stWidget widget)
{
	if (widget->core.parent != NULL)
		stComposite__SendToBottom(widget->core.parent, widget);
	return widget;
}

stWidget stSendToFront(stWidget widget, stWidget sibling)
{
	if (widget->core.parent != NULL)
		stComposite__SendToFront(widget->core.parent, widget, sibling);
	return widget;
}

stWidget stSendToBack(stWidget widget, stWidget sibling)
{
	if (widget->core.parent != NULL)
		stComposite__SendToBack(widget->core.parent, widget, sibling);
	return widget;
}

/* Fills the methods of a class part that are stInherit with the ones of the superclass. */
void _stInitVirtualFunction(stWidgetClass widgetClass, void **methods, int num)
{
	void **inherited = (void **)widgetClass->core.superclass;
	int i;

	if (inherited == NULL)
		return;
	if (methods[num - 1] != ST_END_OF_METHODS) {
		printf("_stInitVirtualFunction: Error in virtual function table.\n  class: %s\n",
		    widgetClass->core.className);
		return;
	}
	inherited = (void **)((char *)inherited + ((char *)methods - (char *)widgetClass));
	for (i = 0; i < num - 1; i++) {
		if (*methods == stInherit)
			*methods = inherited[i];
		methods++;
	}
}

stWidget _stCreateWidget(stWidgetClass widgetClass, stWidget parent, const char *name, stTarg *args, int numArgs)
{
	stWidget this;

	__ST_DEBUG_CreatedWidgetCount++;
	initializeClass(widgetClass);
	this = STD_MALLOC(widgetClass->core.widgetSize);
	if (this == NULL) {
		printf("st: CAN NOT ALLOC MEMORY!\n");
		return NULL;
	}
	this->core.widgetClass = widgetClass;
	strncpy(this->core.instanceName, name != NULL ? name : "", sizeof(this->core.instanceName) - 1);
	this->core.instanceName[sizeof(this->core.instanceName) - 1] = '\0';
	preInitializeChain(widgetClass, this, parent, args, numArgs);
	initializeChain(widgetClass, this, parent, args, numArgs);
	setParent(this, parent);
	postInitializeChain(widgetClass, this, parent, args, numArgs);
	return this;
}

/* Puts a widget and its children in the delete list of their shell, which frees them in the second frame from now. */
void stDestroyWidget(stWidget widget)
{
	stWidget shell = stGetAncestor(widget);

	if (widget->core.isDestroying)
		return;
	__ST_DEBUG_DestroyQueueedWidgetCount++;
	if (stIsSubclass(widget, st_compositeClass)) {
		stwWidgetElement *head = &((stCompositeWidget)widget)->composite.children;
		stwWidgetElement *element = head;

		while (element->next != head) {
			element = element->next;
			stDestroyWidget(element->widget);
		}
	}
	widget->core.isDestroying = 1;
	widget->core.destroyPhase = 0;
	if (shell == NULL || !stIsSubclass(shell, st_applicationShellClass)) {
		widget->core.destroyFailed = 1;
		__ST_DEBUG_DestroyFailedWidgetCount++;
		return;
	}
	if (widget == shell) {
		widget->core.destroyFailed = 1;
	} else {
		widget->core.destroyFailed = 0;
		stApplicationShell__AddDestroy(shell, widget);
	}
	if (_stIsThisGrabber(widget))
		_stUnGrab(widget);
	printf("stDestroyWidget> Send \"%s::%s\" to delete list\n", widget->core.widgetClass->core.className,
	    widget->core.instanceName);
}

void stDestroyWidget_forParts(stWidget part, stWidget topLevelShell)
{
	__ST_DEBUG_DestroyQueueedWidgetCount++;
	if (topLevelShell == NULL)
		return;
	part->core.isDestroying = 1;
	part->core.destroyPhase = 0;
	if (!stIsSubclass(topLevelShell, st_applicationShellClass)) {
		part->core.destroyFailed = 1;
		__ST_DEBUG_DestroyFailedWidgetCount++;
		return;
	}
	part->core.destroyFailed = 0;
	stApplicationShell__AddDestroy(topLevelShell, part);
}

/* From a position on the screen to one relative to the widget. */
void _stScreenToWidget16(stWidget widget, int x16, int y16, int *widgetX16, int *widgetY16)
{
	METHODS(widget).getAbsolutePosition16(widget, widgetX16, widgetY16);
	*widgetX16 = x16 - *widgetX16;
	*widgetY16 = y16 - *widgetY16;
}

/* Destroys the widget at once. */
void _stDestroyWidget(stWidget widget, stWidget topLevelShell)
{
	stWidget parent;

	__ST_DEBUG_DestroyQueueedWidgetCount--;
	__ST_DEBUG_CreatedWidgetCount--;
	destroyChain(widget->core.widgetClass, widget, topLevelShell);
	parent = widget->core.parent;
	if (parent != NULL && METHODS(parent).deleteChild != NULL)
		METHODS(parent).deleteChild(parent, widget);
	printf("_stDestroyWidget> Delete \"%s::%s\" (...%s)\n", widget->core.widgetClass->core.className,
	    widget->core.instanceName, widget->core.parent != NULL ? "as a CHILD" : "as a PARTS");
	_stdFree(widget);
}

void __stGrab(stWidget widget)
{
	METHODS(widget).grab(widget);
}

void __stUnGrab(stWidget widget)
{
	METHODS(widget).unGrab(widget);
}

/* Never called: its address stands for the method of the superclass. */
void _stInherit(void)
{}

/* Sets the resources of a class and of its superclasses. */
void _stStoreResource(stWidgetClass widgetClass, stWidget widget, stTarg *args, int numArgs)
{
	if (widgetClass->core.superclass != NULL)
		_stStoreResource(widgetClass->core.superclass, widget, args, numArgs);
	storeResources(widgetClass, widget, args, numArgs);
}

int _stIsEqual_Color1(stTcolor1 *a, stTcolor1 *b)
{
	return memcmp(a, b, sizeof(stTcolor)) == 0;
}

int _stIsEqual_Color2(void *a, void *b)
{
	return memcmp(a, b, 2 * sizeof(stTcolor)) == 0;
}

int _stIsEqual_Color4(stTcolor4 *a, stTcolor4 *b)
{
	return memcmp(a, b, sizeof(stTcolor4)) == 0;
}

#define SWAP(a, b) \
	{ \
		int tmp = (a); \
		(a) = (b); \
		(b) = tmp; \
	}

/* Limits the rectangle (*x2, *y2)-(*x3, *y3) to (x0, y0)-(x1, y1). */
void _stBoxAndBox(int x0, int y0, int x1, int y1, int *x2, int *y2, int *x3, int *y3)
{
	if (x1 < x0)
		SWAP(x0, x1);
	if (y1 < y0)
		SWAP(y0, y1);
	if (*x3 < *x2)
		SWAP(*x2, *x3);
	if (*y3 < *y2)
		SWAP(*y2, *y3);
	if (*x2 < x0)
		*x2 = x0;
	if (*y2 < y0)
		*y2 = y0;
	if (*x3 > x1)
		*x3 = x1;
	if (*y3 > y1)
		*y3 = y1;
}

/* The color at x between c0, at x0, and c1, at x1. */
static void interpolateRgba(int *r, int *g, int *b, int *a, stTcolor *c0, stTcolor *c1, int x, int x0, int x1)
{
	if (x1 == x0) {
		*r = (c0->r + c1->r) / 2;
		*g = (c0->g + c1->g) / 2;
		*b = (c0->b + c1->b) / 2;
		*a = (c0->a + c1->a) / 2;
	} else {
		*r = (c1->r * (x - x0) + c0->r * (x1 - x)) / (x1 - x0);
		*g = (c1->g * (x - x0) + c0->g * (x1 - x)) / (x1 - x0);
		*b = (c1->b * (x - x0) + c0->b * (x1 - x)) / (x1 - x0);
		*a = (c1->a * (x - x0) + c0->a * (x1 - x)) / (x1 - x0);
	}
}

static void interpolateRgb(int *r, int *g, int *b, stTcolor *c0, stTcolor *c1, int x, int x0, int x1)
{
	if (x1 == x0) {
		*r = (c0->r + c1->r) / 2;
		*g = (c0->g + c1->g) / 2;
		*b = (c0->b + c1->b) / 2;
	} else {
		*r = (c1->r * (x - x0) + c0->r * (x1 - x)) / (x1 - x0);
		*g = (c1->g * (x - x0) + c0->g * (x1 - x)) / (x1 - x0);
		*b = (c1->b * (x - x0) + c0->b * (x1 - x)) / (x1 - x0);
	}
}

/* Gives the color at (x, y) in a rectangle of that size with a color for each corner. So do the next three. */
void _stColorInterP4(int width, int height, stTcolor4 *color, int x, int y, stTcolor *out)
{
	int r, g, b, a;
	int r1, g1, b1, a1;
	stTcolor top, bottom;

	interpolateRgba(&r, &g, &b, &a, &color->c[0], &color->c[1], x, 0, width);
	interpolateRgba(&r1, &g1, &b1, &a1, &color->c[2], &color->c[3], x, 0, width);
	top.r = r;
	top.g = g;
	top.b = b;
	top.a = a;
	bottom.r = r1;
	bottom.g = g1;
	bottom.b = b1;
	bottom.a = a1;
	interpolateRgba(&r, &g, &b, &a, &top, &bottom, y, 0, height);
	out->r = r;
	out->g = g;
	out->b = b;
	out->a = a;
}

/* Outside the rectangle the result can be negative. */
#define NOT_NEGATIVE(v) ((v) < 0 ? 0 : (v))

void _stColorInterP4_GsRgbaq(int width, int height, stTcolor4 *color, int x, int y, stTcolor *out)
{
	int r, g, b, a;
	int r1, g1, b1, a1;
	stTcolor top, bottom;

	interpolateRgba(&r, &g, &b, &a, &color->c[0], &color->c[1], x, 0, width);
	interpolateRgba(&r1, &g1, &b1, &a1, &color->c[2], &color->c[3], x, 0, width);
	top.r = NOT_NEGATIVE(r);
	top.g = NOT_NEGATIVE(g);
	top.b = NOT_NEGATIVE(b);
	top.a = NOT_NEGATIVE(a);
	bottom.r = NOT_NEGATIVE(r1);
	bottom.g = NOT_NEGATIVE(g1);
	bottom.b = NOT_NEGATIVE(b1);
	bottom.a = NOT_NEGATIVE(a1);
	interpolateRgba(&r, &g, &b, &a, &top, &bottom, y, 0, height);
	out->r = r;
	out->g = g;
	out->b = b;
	out->a = a;
}

void _stColorInterP4_GsRgbaq_WithMetaAlpha(int width, int height, stTcolor4 *color, int metaAlpha, int x, int y,
    ps2_gsreg_rgbaq *out)
{
	int r, g, b, a;
	int r1, g1, b1, a1;
	stTcolor top, bottom;

	interpolateRgba(&r, &g, &b, &a, &color->c[0], &color->c[1], x, 0, width);
	interpolateRgba(&r1, &g1, &b1, &a1, &color->c[2], &color->c[3], x, 0, width);
	top.r = NOT_NEGATIVE(r);
	top.g = NOT_NEGATIVE(g);
	top.b = NOT_NEGATIVE(b);
	top.a = NOT_NEGATIVE(a);
	bottom.r = NOT_NEGATIVE(r1);
	bottom.g = NOT_NEGATIVE(g1);
	bottom.b = NOT_NEGATIVE(b1);
	bottom.a = NOT_NEGATIVE(a1);
	interpolateRgba(&r, &g, &b, &a, &top, &bottom, y, 0, height);
	out->R = r;
	out->G = g;
	out->B = b;
	out->A = metaAlpha * a / ST_META_ALPHA_MAX;
}

void _stColorInterP4_GsRgb(int width, int height, stTcolor4 *color, int x, int y, ps2_gsreg_rgbaq *out)
{
	int r, g, b;
	int r1, g1, b1;
	stTcolor top, bottom;

	interpolateRgb(&r, &g, &b, &color->c[0], &color->c[1], x, 0, width);
	interpolateRgb(&r1, &g1, &b1, &color->c[2], &color->c[3], x, 0, width);
	top.r = NOT_NEGATIVE(r);
	top.g = NOT_NEGATIVE(g);
	top.b = NOT_NEGATIVE(b);
	bottom.r = NOT_NEGATIVE(r1);
	bottom.g = NOT_NEGATIVE(g1);
	bottom.b = NOT_NEGATIVE(b1);
	interpolateRgb(&r, &g, &b, &top, &bottom, y, 0, height);
	out->R = r;
	out->G = g;
	out->B = b;
}

/* From Shift_JIS to JIS; -1 for an invalid code. */
static int sjisToJis(int sjis)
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

/* Returns the number of a Shift_JIS character, STD_INVALID_CHAR for an invalid code; font receives its stdJis*. */
int _stSjisToCharNumber(int sjis, int *font)
{
	int number = sjisToJis(sjis);
	int rowStart, column;

	if (number == -1) {
		*font = stdJisInvalid;
		return STD_INVALID_CHAR;
	}
	if (number < 0x2121) /* redundant as written */
		return number;
	rowStart = ((number >> 8) - 0x21) * STD_JIS_ROW_SIZE;
	column = (number & 0xFF) - 0x21;
	number = rowStart + column;
	if (number < STD_JIS_FIRST_KANJI_ROW * STD_JIS_ROW_SIZE)
		*font = stdJisSymbols;
	else if (number < STD_JIS_FIRST_LEVEL2_ROW * STD_JIS_ROW_SIZE)
		*font = stdJisLevel1;
	else
		*font = stdJisLevel2;
	return number;
}

/* Prints for stDumpResources. */
int _stFPrintf(const char *format, ...)
{
	char buffer[256];
	va_list ap;
	int len;

	va_start(ap, format);
	vsprintf(buffer, format, ap);
	va_end(ap);
	len = strlen(buffer); /* redundant as written */
	if (__ST_DEBUG_DumpResourcesFD == -1)
		printf(buffer);
	return 0;
}

static void destroyChain(stWidgetClass widgetClass, stWidget widget, stWidget topLevelShell)
{
	if (widgetClass->core.destroy != NULL)
		widgetClass->core.destroy(widget, topLevelShell);
	if (widgetClass->core.superclass != NULL)
		destroyChain(widgetClass->core.superclass, widget, topLevelShell);
}

static void initializeClass(stWidgetClass widgetClass)
{
	if (widgetClass == NULL)
		return;
	if (widgetClass->core.classInited)
		return;
	initializeClass(widgetClass->core.superclass);
	if (widgetClass->core.classInitialize != NULL)
		widgetClass->core.classInitialize();
	initializeClassParts(widgetClass, widgetClass);
	stwResourceConv__SortResourceTable(widgetClass->core.resources, widgetClass->core.numResources);
	widgetClass->core.classInited = 1;
}

static void initializeClassParts(stWidgetClass widgetClass, stWidgetClass partClass)
{
	if (widgetClass->core.classInited)
		return;
	if (partClass->core.superclass != NULL)
		initializeClassParts(widgetClass, partClass->core.superclass);
	if (partClass->core.classPartInitialize != NULL)
		partClass->core.classPartInitialize(widgetClass);
}

static void setParent(stWidget widget, stWidget parent)
{
	/* Never true: a widget gets its parent once. The method should be the one of the class of the old parent. */
	if (widget->core.parent != NULL && METHODS(widget).deleteChild != NULL)
		METHODS(widget).deleteChild(widget->core.parent, widget);
	widget->core.parent = parent;
	if (parent != NULL && METHODS(parent).addChild != NULL)
		METHODS(parent).addChild(parent, widget);
}

static void preInitializeChain(stWidgetClass widgetClass, stWidget widget, stWidget parent, stTarg *args, int numArgs)
{
	if (widgetClass->core.superclass != NULL)
		preInitializeChain(widgetClass->core.superclass, widget, parent, args, numArgs);
	if (widgetClass->core.preInitialize != NULL)
		widgetClass->core.preInitialize(widget, parent, args, numArgs);
	setDefaults(widgetClass, widget);
	storeResources(widgetClass, widget, args, numArgs);
}

static void initializeChain(stWidgetClass widgetClass, stWidget widget, stWidget parent, stTarg *args, int numArgs)
{
	if (widgetClass->core.superclass != NULL)
		initializeChain(widgetClass->core.superclass, widget, parent, args, numArgs);
	if (widgetClass->core.initialize != NULL)
		widgetClass->core.initialize(widget, parent, args, numArgs);
}

static void postInitializeChain(stWidgetClass widgetClass, stWidget widget, stWidget parent, stTarg *args, int numArgs)
{
	if (widgetClass->core.superclass != NULL)
		postInitializeChain(widgetClass->core.superclass, widget, parent, args, numArgs);
	if (widgetClass->core.postInitialize != NULL)
		widgetClass->core.postInitialize(widget, parent, args, numArgs);
}

static void setDefaults(stWidgetClass widgetClass, stWidget widget)
{
	stwResourceConv__SetDefaultValue(widget, widgetClass->core.resources, widgetClass->core.numResources);
}

static void storeResources(stWidgetClass widgetClass, stWidget widget, stTarg *args, int numArgs)
{
	stwResourceConv__Store(widget, widgetClass->core.resources, widgetClass->core.numResources, args, numArgs);
}
