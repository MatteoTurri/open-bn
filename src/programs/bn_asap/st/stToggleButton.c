/*
 * A button that a click turns on and off. It only keeps its state: a subclass or the callback draws it.
 */

#include "stLabel.h"
#include "stP.h"
#include "stToggleButton.h"

#define TOGGLE_BUTTON_METHODS(widget) (((stTtoggleButtonClassRec *)(widget)->core.widgetClass)->toggleButton)

#define NUM_CALLBACKS 2 /* from changeButtonStateCallback on */

typedef struct {
	/* 0x128 */ void (*setState)(stWidget widget, int state);
	/* 0x12C */ void *end;
} stTtoggleButtonClassPart; /* size = 0x8 */

typedef struct {
	/* 0x000 */ stTcoreClassPart core;
	/* 0x120 */ stTemptyClassPart primitive;
	/* 0x128 */ stTtoggleButtonClassPart toggleButton;
} stTtoggleButtonClassRec; /* size = 0x130 */

typedef struct {
	/* 0x890 */ char *string; /* copies of the resources */
	/* 0x894 */ char *omissionString;
	/* 0x898 */ int state;
	/* 0x89C */ stwCallbackList *changeButtonStateCallback;
	/* 0x8A0 */ stwCallbackList *unusedCallback; /* no resource sets it */
	/* 0x8A4 */ char *string_p;
	/* 0x8A8 */ char *omissionString_p;
	/* 0x8AC */ int indicatorType; /* stIndicator* */
	/* 0x8B0 */ int marginLeft;
	/* 0x8B4 */ int marginRight;
	/* 0x8B8 */ int marginTop;
	/* 0x8BC */ int marginBottom;
	/* 0x8C0 */ int marginWidth;
	/* 0x8C4 */ int marginHeight;
	/* 0x8C8 */ int alignment;
	/* 0x8CC */ int verticalAlignment;
	/* 0x8D0 */ int asciiCharPitch;
	/* 0x8D4 */ int kanjiCharPitch;
	/* 0x8D8 */ int geometryDecidePolicy;
	/* 0x8DC */ float labelScale;
	/* 0x8E0 */ stTcolor4 labelColor;
	/* 0x8F0 */ int labelOmission;
} stTtoggleButtonPart; /* size = 0x70 */

typedef struct {
	/* 0x000 */ stTcorePart core;
	/* 0x5E0 */ stTprimitivePart primitive;
	/* 0x890 */ stTtoggleButtonPart toggleButton;
} stTtoggleButtonRec, *stToggleButtonWidget; /* size = 0x900 */

static void classInitialize(void);
static void classPartInitialize(stWidgetClass widgetClass);
static void preInitialize(stWidget widget, stWidget parent, stTarg *volatile args, volatile int numArgs);
static void initialize(stWidget widget, stWidget parent, stTarg *args, int numArgs);
static void destroy(stWidget widget, stWidget topLevelShell);
static int setValues(stWidget widget, stWidget updated, stWidget old, stTarg *args, int numArgs);
static int eventProc(stWidget widget, stTevent *event, int offsetX16, int offsetY16);
static void setState(stWidget widget, int state);

/* The default values of the resources. */
static const int defaultChangeButtonStateCallback = 0;
static const int defaultIndicatorType = stIndicatorToggle;
static const int defaultToggleButtonState = 0;
static const int defaultMarginWidth = 0;
static const int defaultMarginHeight = 0;
static const int defaultMarginLeft = 0;
static const int defaultMarginRight = 0;
static const int defaultMarginTop = 0;
static const int defaultMarginBottom = 0;
static const int defaultAlignment = stAlignmentLeft;
static const int defaultVerticalAlignment = stAlignmentCenter;
static const int defaultGeometryDecidePolicy = stGeometryFromLabel;
static const int defaultSensitive = 1;
static const int defaultHasBackground = 0;
static const int defaultAsciiCharPitch = -(3 << 4);
static const int defaultKanjiCharPitch = 0;
static const float defaultLabelScale = 0.5f;
static const stTcolor4 defaultLabelColor = {
	{
	    { 0x90, 0x90, 0x90, 0x80 },
	    { 0x90, 0x90, 0x90, 0x80 },
	    { 0x2C, 0x2C, 0x2C, 0x80 },
	    { 0x2C, 0x2C, 0x2C, 0x80 },
	},
};
static const int defaultLabelOmission = 1;
static const int defaultString_p = 0;

static const stTcolor4 *defaultLabelColor_p = &defaultLabelColor;
static const char *defaultOmissionString_p = "...";

/* stNkanjiCharPitch, in pixels, is stored like stNkanjiCharPitch16; the value is not used. */
static stwResource resources[] = {
	STW_RESOURCE(stNchangeButtonStateCallback, callback, stTtoggleButtonRec, toggleButton.changeButtonStateCallback,
	    &defaultChangeButtonStateCallback),
	STW_RESOURCE(stNindicatorType, switch, stTtoggleButtonRec, toggleButton.indicatorType, &defaultIndicatorType),
	STW_RESOURCE(stNtoggleButtonState, switch, stTtoggleButtonRec, toggleButton.state, &defaultToggleButtonState),
	STW_RESOURCE(stNstring_p, string_p, stTtoggleButtonRec, toggleButton.string_p, &defaultString_p),
	STW_RESOURCE(stNlabelOmissionString_p, string_p, stTtoggleButtonRec, toggleButton.omissionString_p,
	    &defaultOmissionString_p),
	STW_RESOURCE(stNmarginWidth, pvalue, stTtoggleButtonRec, toggleButton.marginWidth, &defaultMarginWidth),
	STW_RESOURCE(stNmarginWidth16, pvalue16, stTtoggleButtonRec, toggleButton.marginWidth, &defaultMarginWidth),
	STW_RESOURCE(stNmarginHeight, pvalue, stTtoggleButtonRec, toggleButton.marginHeight, &defaultMarginHeight),
	STW_RESOURCE(stNmarginHeight16, pvalue16, stTtoggleButtonRec, toggleButton.marginHeight, &defaultMarginHeight),
	STW_RESOURCE(stNmarginLeft, pvalue, stTtoggleButtonRec, toggleButton.marginLeft, &defaultMarginLeft),
	STW_RESOURCE(stNmarginLeft16, pvalue16, stTtoggleButtonRec, toggleButton.marginLeft, &defaultMarginLeft),
	STW_RESOURCE(stNmarginRight, pvalue, stTtoggleButtonRec, toggleButton.marginRight, &defaultMarginRight),
	STW_RESOURCE(stNmarginRight16, pvalue16, stTtoggleButtonRec, toggleButton.marginRight, &defaultMarginRight),
	STW_RESOURCE(stNmarginTop, pvalue, stTtoggleButtonRec, toggleButton.marginTop, &defaultMarginTop),
	STW_RESOURCE(stNmarginTop16, pvalue16, stTtoggleButtonRec, toggleButton.marginTop, &defaultMarginTop),
	STW_RESOURCE(stNmarginBottom, pvalue, stTtoggleButtonRec, toggleButton.marginBottom, &defaultMarginBottom),
	STW_RESOURCE(stNmarginBottom16, pvalue16, stTtoggleButtonRec, toggleButton.marginBottom, &defaultMarginBottom),
	STW_RESOURCE(stNalignment, switch, stTtoggleButtonRec, toggleButton.alignment, &defaultAlignment),
	STW_RESOURCE(stNverticalAlignment, switch, stTtoggleButtonRec, toggleButton.verticalAlignment,
	    &defaultVerticalAlignment),
	STW_RESOURCE(stNasciiCharPitch, pvalue, stTtoggleButtonRec, toggleButton.asciiCharPitch,
	    &defaultAsciiCharPitch),
	STW_RESOURCE(stNasciiCharPitch16, pvalue16, stTtoggleButtonRec, toggleButton.asciiCharPitch,
	    &defaultAsciiCharPitch),
	STW_RESOURCE(stNkanjiCharPitch, pvalue16, stTtoggleButtonRec, toggleButton.kanjiCharPitch,
	    &defaultKanjiCharPitch),
	STW_RESOURCE(stNkanjiCharPitch16, pvalue16, stTtoggleButtonRec, toggleButton.kanjiCharPitch,
	    &defaultKanjiCharPitch),
	STW_RESOURCE(stNgeometryDecidePolicy, switch, stTtoggleButtonRec, toggleButton.geometryDecidePolicy,
	    &defaultGeometryDecidePolicy),
	STW_RESOURCE(stNlabelScale, float, stTtoggleButtonRec, toggleButton.labelScale, &defaultLabelScale),
	STW_RESOURCE(stNsensitive, bool, stTcoreRec, core.sensitive, &defaultSensitive),
	STW_RESOURCE(stNhasBackground, bool, stTcoreRec, core.hasBackground, &defaultHasBackground),
	STW_RESOURCE(stNlabelColor, color4, stTtoggleButtonRec, toggleButton.labelColor, &defaultLabelColor_p),
	STW_RESOURCE(stNlabelOmission, bool, stTtoggleButtonRec, toggleButton.labelOmission, &defaultLabelOmission),
};

stTtoggleButtonClassRec st_toggleButtonClassRec = {
	{
	    (stWidgetClass)&st_primitiveClassRec,
	    "stToggleButton",
	    sizeof(stTtoggleButtonRec),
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
	        stInherit,
	        NULL,
	        NULL,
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
	    setState,
	    ST_END_OF_METHODS,
	},
};

stWidgetClass st_toggleButtonClass = (stWidgetClass)&st_toggleButtonClassRec;

stWidget stCreateToggleButton(stWidget parent, const char *name, stTarg *args, int numArgs)
{
	return _stCreateWidget(st_toggleButtonClass, parent, name, args, numArgs);
}

void stToggleButton_SetIndicatorType(stWidget widget, int type)
{
	stToggleButtonWidget toggleButton = (stToggleButtonWidget)widget;

	if (toggleButton->toggleButton.indicatorType != type)
		toggleButton->toggleButton.indicatorType = type;
}

int stToggleButton_GetIndicatorType(stWidget widget)
{
	return ((stToggleButtonWidget)widget)->toggleButton.indicatorType;
}

void stToggleButton_SetState(stWidget widget, int state)
{
	stToggleButtonWidget toggleButton = (stToggleButtonWidget)widget;

	if (toggleButton->toggleButton.state != state && TOGGLE_BUTTON_METHODS(widget).setState != NULL)
		TOGGLE_BUTTON_METHODS(widget).setState(widget, state);
}

int stToggleButton_GetState(stWidget widget)
{
	return ((stToggleButtonWidget)widget)->toggleButton.state;
}

static void classInitialize(void)
{}

static void classPartInitialize(stWidgetClass widgetClass)
{
	stTtoggleButtonClassRec *toggleButtonClass = (stTtoggleButtonClassRec *)widgetClass;

	_stInitVirtualFunction(widgetClass, (void **)&toggleButtonClass->toggleButton,
	    ST_NUM_METHODS(stTtoggleButtonClassPart));
}

static void preInitialize(stWidget widget, stWidget parent, stTarg *volatile args, volatile int numArgs)
{
	stwCallbackList__ClearAll(&((stToggleButtonWidget)widget)->toggleButton.changeButtonStateCallback,
	    NUM_CALLBACKS);
}

static void initialize(stWidget widget, stWidget parent, stTarg *args, int numArgs)
{
	stToggleButtonWidget toggleButton = (stToggleButtonWidget)widget;

	if (toggleButton->toggleButton.string_p != NULL)
		toggleButton->toggleButton.string = _stdStrdup(toggleButton->toggleButton.string_p);
	else
		toggleButton->toggleButton.string = NULL;
	toggleButton->toggleButton.string_p = NULL;
	if (toggleButton->toggleButton.omissionString_p != NULL)
		toggleButton->toggleButton.omissionString = _stdStrdup(toggleButton->toggleButton.omissionString_p);
	else
		toggleButton->toggleButton.omissionString = NULL;
	toggleButton->toggleButton.omissionString_p = NULL;
	toggleButton->core.mouseCursorType = stdCursorArrow;
}

static void destroy(stWidget widget, stWidget topLevelShell)
{
	stToggleButtonWidget toggleButton = (stToggleButtonWidget)widget;

	stwCallbackList__DeleteAll(&toggleButton->toggleButton.changeButtonStateCallback, NUM_CALLBACKS);
	if (toggleButton->toggleButton.string != NULL)
		_stdFree(toggleButton->toggleButton.string);
	if (toggleButton->toggleButton.omissionString != NULL)
		_stdFree(toggleButton->toggleButton.omissionString);
}

static int setValues(stWidget widget, stWidget updated, stWidget old, stTarg *args, int numArgs)
{
	stToggleButtonWidget toggleButton = (stToggleButtonWidget)widget;
	int isChanged, state;

	isChanged = PRIMITIVE_METHODS.setValues(widget, updated, old, args, numArgs);
	state = ((stToggleButtonWidget)updated)->toggleButton.state;
	if (state != ((stToggleButtonWidget)old)->toggleButton.state) {
		if (TOGGLE_BUTTON_METHODS(widget).setState != NULL)
			TOGGLE_BUTTON_METHODS(widget).setState(widget, state);
		else
			toggleButton->toggleButton.state = state;
		_stCalcSensitiveRegion(widget);
		isChanged = 1;
	}
	return isChanged;
}

static int eventProc(stWidget widget, stTevent *event, int offsetX16, int offsetY16)
{
	stToggleButtonWidget toggleButton = (stToggleButtonWidget)widget;
	int isHandled, state;

	__ST_DEBUG_pInstanceName = widget->core.instanceName;
	__ST_DEBUG_pClassName = widget->core.widgetClass->core.className;
	__ST_DEBUG_EventX = (event->x - offsetX16) >> 4;
	__ST_DEBUG_EventY = (event->y - offsetY16) >> 4;
	__ST_DEBUG_Number = 0;
	__ST_DEBUG_EventTypeName = stEventTypeName[event->type];
	isHandled = PRIMITIVE_METHODS.eventProc(widget, event, offsetX16, offsetY16);
	switch (event->type) {
	case stEventMouseButton1Press:
	case stEventMouseButton2Press:
	case stEventMouseButton3Press:
		state = !toggleButton->toggleButton.state;
		if (TOGGLE_BUTTON_METHODS(widget).setState != NULL)
			TOGGLE_BUTTON_METHODS(widget).setState(widget, state);
		break;
	case stEventMouseButton1Release:
	case stEventMouseButton2Release:
	case stEventMouseButton3Release:
		break;
	}
	return isHandled;
}

static void setState(stWidget widget, int state)
{
	stToggleButtonWidget toggleButton = (stToggleButtonWidget)widget;

	if (toggleButton->toggleButton.state == state)
		return;
	toggleButton->toggleButton.state = state;
	if (toggleButton->toggleButton.changeButtonStateCallback != NULL)
		stwCallbackList__CallThem(toggleButton->toggleButton.changeButtonStateCallback, widget, NULL);
	if (toggleButton->toggleButton.indicatorType == stIndicatorRadio) {
		switch (state) {
		case 0:
			break;
		case 1:
			if (toggleButton->core.parent != NULL
			    && stIsSubclass(toggleButton->core.parent, st_managerClass))
				stIsManager_RadioButtonOperation(toggleButton->core.parent, widget, 0);
			break;
		}
	}
}
