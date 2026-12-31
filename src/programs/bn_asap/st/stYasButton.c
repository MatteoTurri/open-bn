/*
 * A button with the YAS look: a pane with a label on it, whose colors change gradually when the button
 * is pressed and released.
 */

#include "stLabel.h"
#include "stYasP.h"

/* stSetArg for a resource whose value is a float. */
#define SET_FLOAT_ARG(args, n, resource, v) \
	{ \
		(args)[n].id = (resource); \
		*(float *)&(args)[n].value = (v); \
		(n)++; \
	}

#define NUM_CALLBACKS 1

static void classInitialize(void);
static void classPartInitialize(stWidgetClass widgetClass);
static void preInitialize(stWidget widget, stWidget parent, stTarg *volatile args, volatile int numArgs);
static void initialize(stYasButtonWidget button, stWidget parent, stTarg *args, int numArgs);
static void destroy(stWidget widget, stWidget topLevelShell);
static void draw(stWidget widget);
static void noDraw(stWidget widget);
static void updatePacket(stWidget widget);
static int setValues(stWidget widget, stWidget updated, stWidget old, stTarg *args, int numArgs);
static void calcSensitiveRegion(stWidget widget);
static int eventProc(stWidget widget, stTevent *event, int offsetX16, int offsetY16);
static void moveParts(stYasButtonWidget button);
static void resizeParts(stYasButtonWidget button);
static void unGrab(stWidget widget);
static void setMetaAlphaValue(stWidget widget, int alpha);
static void resetMetaFader(stWidget widget, int mode);
static void dumpResources(stWidget widget, stWidgetClass widgetClass);

/* The default values of the resources. */
static const int defaultYasButtonState = stYasButtonNormal;
static const int defaultMarginLeft = 10 << 4;
static const int defaultMarginRight = 10 << 4;
static const int defaultMarginTop = 10 << 4;
static const int defaultMarginBottom = 10 << 4;
static const int defaultTopLeftCornerType = stYasCornerRound;
static const int defaultTopRightCornerType = stYasCornerRound;
static const int defaultBottomLeftCornerType = stYasCornerRound;
static const int defaultBottomRightCornerType = stYasCornerRound;
static const stTcolor4 defaultActivatedBackgroundColor = {
	{
	    { 0xC4, 0xC4, 0xC4, 0x6E },
	    { 0xC4, 0xC4, 0xC4, 0x6E },
	    { 0x40, 0x40, 0x40, 0x6E },
	    { 0x40, 0x40, 0x40, 0x6E },
	},
};
static const stTcolor4 defaultActivatedEdgeColor = {
	{
	    { 0xFF, 0xFF, 0xFF, 0 },
	    { 0xFF, 0xFF, 0xFF, 0x80 },
	    { 0xFF, 0xFF, 0xFF, 0x80 },
	    { 0xFF, 0xFF, 0xFF, 0 },
	},
};
static const int defaultActivatedEdgeWidth = 8 << 4;
static const stTcolor4 defaultNormalBackgroundColor = {
	{
	    { 0x60, 0x60, 0x60, 0x6E },
	    { 0x60, 0x60, 0x60, 0x6E },
	    { 0x20, 0x20, 0x20, 0x6E },
	    { 0x20, 0x20, 0x20, 0x6E },
	},
};
static const stTcolor4 defaultNormalEdgeColor = {
	{
	    { 0x90, 0x90, 0x90, 0 },
	    { 0x90, 0x90, 0x90, 0x80 },
	    { 0x90, 0x90, 0x90, 0x80 },
	    { 0x90, 0x90, 0x90, 0 },
	},
};
static const int defaultNormalEdgeWidth = 4 << 4;
static const int defaultEdgeSemiTrans = 1;
static const int defaultNoEdgeColor = 0;
static const float defaultLabelScale = 0.5f;
static const int defaultAlignment = stAlignmentLeft;
static const int defaultVerticalAlignment = stAlignmentCenter;
static const int defaultMarginWidth = 5 << 4;
static const int defaultMarginHeight = 5 << 4;
static const int defaultTopEdge = 1;
static const int defaultBottomEdge = 1;
static const int defaultLeftEdge = 1;
static const int defaultRightEdge = 1;
static const stTcolor4 defaultNormalLabelColor = {
	{
	    { 0xFF, 0xFF, 0xFF, 0x80 },
	    { 0xFF, 0xFF, 0xFF, 0x80 },
	    { 0x2C, 0x2C, 0x2C, 0x80 },
	    { 0x2C, 0x2C, 0x2C, 0x80 },
	},
};
static const stTcolor4 defaultActivatedLabelColor = {
	{
	    { 0xFF, 0xFF, 0xFF, 0x80 },
	    { 0xFF, 0xFF, 0xFF, 0x80 },
	    { 0xFF, 0xFF, 0xFF, 0x80 },
	    { 0xFF, 0xFF, 0xFF, 0x80 },
	},
};
static const int defaultAsciiCharPitch = -(3 << 4);
static const int defaultKanjiCharPitch = 0;
static const int defaultLabelString_p = 0;

static const stTcolor4 *defaultActivatedBackgroundColor_p = &defaultActivatedBackgroundColor;
static const stTcolor4 *defaultActivatedEdgeColor_p = &defaultActivatedEdgeColor;
static const stTcolor4 *defaultNormalBackgroundColor_p = &defaultNormalBackgroundColor;
static const stTcolor4 *defaultNormalEdgeColor_p = &defaultNormalEdgeColor;
static const stTcolor4 *defaultNormalLabelColor_p = &defaultNormalLabelColor;
static const stTcolor4 *defaultActivatedLabelColor_p = &defaultActivatedLabelColor;
static const char *defaultLabelOmissionString_p = "...";
static const int mouseCursorType = stdCursorPointUp;

/* stNkanjiCharPitch, in pixels, is stored like stNkanjiCharPitch16; the label does not use it. */
static stwResource resources[] = {
	STW_RESOURCE(stNyasButtonState, switch, stTyasButtonRec, yasButton.state, &defaultYasButtonState),
	STW_RESOURCE(stNmarginLeft, pvalue, stTyasButtonRec, yasButton.marginLeft, &defaultMarginLeft),
	STW_RESOURCE(stNmarginLeft16, pvalue16, stTyasButtonRec, yasButton.marginLeft, &defaultMarginLeft),
	STW_RESOURCE(stNmarginRight, pvalue, stTyasButtonRec, yasButton.marginRight, &defaultMarginRight),
	STW_RESOURCE(stNmarginRight16, pvalue16, stTyasButtonRec, yasButton.marginRight, &defaultMarginRight),
	STW_RESOURCE(stNmarginTop, pvalue, stTyasButtonRec, yasButton.marginTop, &defaultMarginTop),
	STW_RESOURCE(stNmarginTop16, pvalue16, stTyasButtonRec, yasButton.marginTop, &defaultMarginTop),
	STW_RESOURCE(stNmarginBottom, pvalue, stTyasButtonRec, yasButton.marginBottom, &defaultMarginBottom),
	STW_RESOURCE(stNmarginBottom16, pvalue16, stTyasButtonRec, yasButton.marginBottom, &defaultMarginBottom),
	STW_RESOURCE(stNtopLeftCornerType, switch, stTyasButtonRec, yasButton.topLeftCornerType,
	    &defaultTopLeftCornerType),
	STW_RESOURCE(stNtopRightCornerType, switch, stTyasButtonRec, yasButton.topRightCornerType,
	    &defaultTopRightCornerType),
	STW_RESOURCE(stNbottomLeftCornerType, switch, stTyasButtonRec, yasButton.bottomLeftCornerType,
	    &defaultBottomLeftCornerType),
	STW_RESOURCE(stNbottomRightCornerType, switch, stTyasButtonRec, yasButton.bottomRightCornerType,
	    &defaultBottomRightCornerType),
	STW_RESOURCE(stNactivatedBackgroundColor, color4, stTyasButtonRec, yasButton.activatedBackgroundColor,
	    &defaultActivatedBackgroundColor_p),
	STW_RESOURCE(stNactivatedEdgeColor, color4, stTyasButtonRec, yasButton.activatedEdgeColor,
	    &defaultActivatedEdgeColor_p),
	STW_RESOURCE(stNactivatedEdgeWidth, pvalue, stTyasButtonRec, yasButton.activatedEdgeWidth,
	    &defaultActivatedEdgeWidth),
	STW_RESOURCE(stNactivatedEdgeWidth16, pvalue16, stTyasButtonRec, yasButton.activatedEdgeWidth,
	    &defaultActivatedEdgeWidth),
	STW_RESOURCE(stNnormalBackgroundColor, color4, stTyasButtonRec, yasButton.normalBackgroundColor,
	    &defaultNormalBackgroundColor_p),
	STW_RESOURCE(stNnormalEdgeColor, color4, stTyasButtonRec, yasButton.normalEdgeColor, &defaultNormalEdgeColor_p),
	STW_RESOURCE(stNnormalEdgeWidth, pvalue, stTyasButtonRec, yasButton.normalEdgeWidth, &defaultNormalEdgeWidth),
	STW_RESOURCE(stNnormalEdgeWidth16, pvalue16, stTyasButtonRec, yasButton.normalEdgeWidth,
	    &defaultNormalEdgeWidth),
	STW_RESOURCE(stNedgeSemiTrans, bool, stTyasButtonRec, yasButton.edgeSemiTrans, &defaultEdgeSemiTrans),
	STW_RESOURCE(stNnoEdgeColor, bool, stTyasButtonRec, yasButton.noEdgeColor, &defaultNoEdgeColor),
	STW_RESOURCE(stNlabelString_p, string_p, stTyasButtonRec, yasButton.labelString_p, &defaultLabelString_p),
	STW_RESOURCE(stNlabelOmissionString_p, string_p, stTyasButtonRec, yasButton.labelOmissionString_p,
	    &defaultLabelOmissionString_p),
	STW_RESOURCE(stNlabelScale, float, stTyasButtonRec, yasButton.labelScale, &defaultLabelScale),
	STW_RESOURCE(stNalignment, switch, stTyasButtonRec, yasButton.alignment, &defaultAlignment),
	STW_RESOURCE(stNverticalAlignment, switch, stTyasButtonRec, yasButton.verticalAlignment,
	    &defaultVerticalAlignment),
	STW_RESOURCE(stNmarginWidth, pvalue, stTyasButtonRec, yasButton.marginWidth, &defaultMarginWidth),
	STW_RESOURCE(stNmarginWidth16, pvalue16, stTyasButtonRec, yasButton.marginWidth, &defaultMarginWidth),
	STW_RESOURCE(stNmarginHeight, pvalue, stTyasButtonRec, yasButton.marginHeight, &defaultMarginHeight),
	STW_RESOURCE(stNmarginHeight16, pvalue16, stTyasButtonRec, yasButton.marginHeight, &defaultMarginHeight),
	STW_RESOURCE(stNtopEdge, bool, stTyasButtonRec, yasButton.topEdge, &defaultTopEdge),
	STW_RESOURCE(stNbottomEdge, bool, stTyasButtonRec, yasButton.bottomEdge, &defaultBottomEdge),
	STW_RESOURCE(stNleftEdge, bool, stTyasButtonRec, yasButton.leftEdge, &defaultLeftEdge),
	STW_RESOURCE(stNrightEdge, bool, stTyasButtonRec, yasButton.rightEdge, &defaultRightEdge),
	STW_RESOURCE(stNnormalLabelColor, color4, stTyasButtonRec, yasButton.normalLabelColor,
	    &defaultNormalLabelColor_p),
	STW_RESOURCE(stNactivatedLabelColor, color4, stTyasButtonRec, yasButton.activatedLabelColor,
	    &defaultActivatedLabelColor_p),
	STW_RESOURCE(stNasciiCharPitch, pvalue, stTyasButtonRec, yasButton.asciiCharPitch, &defaultAsciiCharPitch),
	STW_RESOURCE(stNasciiCharPitch16, pvalue16, stTyasButtonRec, yasButton.asciiCharPitch, &defaultAsciiCharPitch),
	STW_RESOURCE(stNkanjiCharPitch, pvalue16, stTyasButtonRec, yasButton.kanjiCharPitch, &defaultKanjiCharPitch),
	STW_RESOURCE(stNkanjiCharPitch16, pvalue16, stTyasButtonRec, yasButton.kanjiCharPitch, &defaultKanjiCharPitch),
};

stTyasButtonClassRec st_yasButtonClassRec = {
	{
	    (stWidgetClass)&st_primitiveClassRec,
	    "stYasButton",
	    sizeof(stTyasButtonRec),
	    classInitialize,
	    classPartInitialize,
	    0,
	    preInitialize,
	    NULL,
	    (stTinitProc)initialize,
	    destroy,
	    resources,
	    sizeof(resources) / sizeof(resources[0]),
	    0,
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
	        calcSensitiveRegion,
	        stInherit,
	        dumpResources,
	        stInherit,
	        stInherit,
	        stInherit,
	        stInherit,
	        unGrab,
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
	    ST_END_OF_METHODS,
	},
	{
	    ST_END_OF_METHODS,
	},
};

stWidgetClass st_yasButtonClass = (stWidgetClass)&st_yasButtonClassRec;

stWidget stCreateYasButton(stWidget parent, const char *name, stTarg *args, int numArgs)
{
	return _stCreateWidget(st_yasButtonClass, parent, name, args, numArgs);
}

/* Returns 1 when the label does not fit and ends with the omission string. */
int stYasButton__IsThereOmission(stWidget button)
{
	return stLabel__IsThereOmission(((stYasButtonWidget)button)->yasButton.label);
}

static void classInitialize(void)
{}

static void classPartInitialize(stWidgetClass widgetClass)
{
	stTyasButtonClassRec *yasButtonClass = (stTyasButtonClassRec *)widgetClass;

	_stInitVirtualFunction(widgetClass, (void **)&yasButtonClass->yasButton, ST_NUM_EMPTY_METHODS);
}

static void preInitialize(stWidget widget, stWidget parent, stTarg *volatile args, volatile int numArgs)
{
	stwCallbackList__ClearAll(&((stYasButtonWidget)widget)->yasButton.unusedCallback, NUM_CALLBACKS);
}

static void initialize(stYasButtonWidget button, stWidget parent, stTarg *args, int numArgs)
{
	stTarg partArgs[ST_MAX_ARGS];
	int n;
	stTcolor4 *edgeColor, *backgroundColor;

	button->core.mouseCursorType = mouseCursorType;
	button->yasButton.isAnimating = 0;
	stwInterpolation__Init(&button->yasButton.animator);

	n = 0;
	stSetArg(partArgs, n, stNx16, button->core.x + button->core.borderWidth);
	stSetArg(partArgs, n, stNy16, button->core.y + button->core.borderWidth);
	stSetArg(partArgs, n, stNborderWidth16, 0);
	stSetArg(partArgs, n, stNnoEdgeColor, button->yasButton.noEdgeColor);
	stSetArg(partArgs, n, stNwidth16, button->core.width);
	stSetArg(partArgs, n, stNheight16, button->core.height);
	stSetArg(partArgs, n, stNbackgroundSemiTrans, button->core.backgroundSemiTrans);
	stSetArg(partArgs, n, stNedgeSemiTrans, button->yasButton.edgeSemiTrans);
	stSetArg(partArgs, n, stNedgeWidth16, button->yasButton.normalEdgeWidth);
	stSetArg(partArgs, n, stNtopLeftCornerType, button->yasButton.topLeftCornerType);
	stSetArg(partArgs, n, stNtopRightCornerType, button->yasButton.topRightCornerType);
	stSetArg(partArgs, n, stNbottomLeftCornerType, button->yasButton.bottomLeftCornerType);
	stSetArg(partArgs, n, stNbottomRightCornerType, button->yasButton.bottomRightCornerType);
	stSetArg(partArgs, n, stNmarginLeft16, button->yasButton.marginLeft);
	stSetArg(partArgs, n, stNmarginRight16, button->yasButton.marginRight);
	stSetArg(partArgs, n, stNmarginTop16, button->yasButton.marginTop);
	stSetArg(partArgs, n, stNmarginBottom16, button->yasButton.marginBottom);
	stSetArg(partArgs, n, stNtopEdge, button->yasButton.topEdge);
	stSetArg(partArgs, n, stNbottomEdge, button->yasButton.bottomEdge);
	stSetArg(partArgs, n, stNleftEdge, button->yasButton.leftEdge);
	stSetArg(partArgs, n, stNrightEdge, button->yasButton.rightEdge);
	if (button->yasButton.state == stYasButtonNormal) {
		edgeColor = &button->yasButton.normalEdgeColor;
		backgroundColor = &button->yasButton.normalBackgroundColor;
	} else {
		edgeColor = &button->yasButton.activatedEdgeColor;
		backgroundColor = &button->yasButton.activatedBackgroundColor;
	}
	stSetArg(partArgs, n, stNedgeColor, (u_int)edgeColor);
	stSetArg(partArgs, n, stNbackgroundColor, (u_int)backgroundColor);
	button->yasButton.pane = stCreateYasPane(NULL, button->core.instanceName, partArgs, n);

	n = 0;
	if (button->yasButton.labelString_p == NULL) {
		stSetArg(partArgs, n, stNstring_p, (int)button->core.instanceName);
	} else {
		stSetArg(partArgs, n, stNstring_p, (int)button->yasButton.labelString_p);
	}
	stSetArg(partArgs, n, stNlabelOmissionString_p, (int)button->yasButton.labelOmissionString_p);
	stSetArg(partArgs, n, stNx16, 0);
	stSetArg(partArgs, n, stNy16, 0);
	stSetArg(partArgs, n, stNwidth16, 0);
	stSetArg(partArgs, n, stNheight16, 0);
	stSetArg(partArgs, n, stNhighlightThickness, 0);
	stSetArg(partArgs, n, stNhasBackground, 0);
	stSetArg(partArgs, n, stNgeometryDecidePolicy, stGeometryFromWidget);
	stSetArg(partArgs, n, stNmarginLeft16, button->yasButton.marginLeft);
	stSetArg(partArgs, n, stNmarginRight16, button->yasButton.marginRight);
	stSetArg(partArgs, n, stNmarginWidth16, button->yasButton.marginWidth);
	stSetArg(partArgs, n, stNmarginHeight16, button->yasButton.marginHeight);
	stSetArg(partArgs, n, stNmarginTop16, 0);
	stSetArg(partArgs, n, stNmarginBottom16, 0);
	SET_FLOAT_ARG(partArgs, n, stNlabelScale, button->yasButton.labelScale);
	stSetArg(partArgs, n, stNalignment, button->yasButton.alignment);
	stSetArg(partArgs, n, stNverticalAlignment, button->yasButton.verticalAlignment);
	stSetArg(partArgs, n, stNasciiCharPitch16, button->yasButton.asciiCharPitch);
	stSetArg(partArgs, n, stNkanjiCharPitch16, button->yasButton.kanjiCharPitch);
	stSetArg(partArgs, n, stNlabelColor,
	    (u_int)(button->yasButton.state == stYasButtonNormal ? &button->yasButton.normalLabelColor
	                                                         : &button->yasButton.activatedLabelColor));
	button->yasButton.label = stCreateLabel(NULL, button->core.instanceName, partArgs, n);

	button->yasButton.labelString_p = NULL;
	button->yasButton.labelOmissionString_p = NULL;
}

static void destroy(stWidget widget, stWidget topLevelShell)
{
	stYasButtonWidget button = (stYasButtonWidget)widget;

	stwCallbackList__DeleteAll(&button->yasButton.unusedCallback, NUM_CALLBACKS);
	stDestroyWidget_forParts(button->yasButton.pane, topLevelShell);
	stDestroyWidget_forParts(button->yasButton.label, topLevelShell);
}

static void draw(stWidget widget)
{
	stYasButtonWidget button = (stYasButtonWidget)widget;
	stTarg paneArgs[ST_MAX_ARGS], labelArgs[ST_MAX_ARGS];
	int numPaneArgs = 0;
	int numLabelArgs = 0;
	stTcolor4 backgroundColor, edgeColor, labelColor;
	int edgeWidth;
	stTcolor4 *fromBackground, *toBackground, *fromEdge, *toEdge, *fromLabel, *toLabel;
	int fromEdgeWidth, toEdgeWidth;

	if (button->yasButton.isAnimating) {
		if (button->yasButton.state == stYasButtonNormal) {
			fromBackground = &button->yasButton.activatedBackgroundColor;
			toBackground = &button->yasButton.normalBackgroundColor;
			fromEdge = &button->yasButton.activatedEdgeColor;
			toEdge = &button->yasButton.normalEdgeColor;
			fromLabel = &button->yasButton.activatedLabelColor;
			toLabel = &button->yasButton.normalLabelColor;
			fromEdgeWidth = button->yasButton.activatedEdgeWidth;
			toEdgeWidth = button->yasButton.normalEdgeWidth;
		} else {
			toBackground = &button->yasButton.activatedBackgroundColor;
			fromBackground = &button->yasButton.normalBackgroundColor;
			toEdge = &button->yasButton.activatedEdgeColor;
			fromEdge = &button->yasButton.normalEdgeColor;
			toLabel = &button->yasButton.activatedLabelColor;
			fromLabel = &button->yasButton.normalLabelColor;
			toEdgeWidth = button->yasButton.activatedEdgeWidth;
			fromEdgeWidth = button->yasButton.normalEdgeWidth;
		}
		if (stwInterpolation__Next(&button->yasButton.animator)) {
			button->yasButton.isAnimating = 0;
		} else {
			stwInterpolation__GetValue_stTcolor4(&button->yasButton.animator, &backgroundColor,
			    fromBackground, toBackground);
			stSetArg(paneArgs, numPaneArgs, stNbackgroundColor, (u_int)&backgroundColor);
			stwInterpolation__GetValue_stTcolor4(&button->yasButton.animator, &edgeColor, fromEdge, toEdge);
			stSetArg(paneArgs, numPaneArgs, stNedgeColor, (u_int)&edgeColor);
			edgeWidth = stwInterpolation__GetValue(&button->yasButton.animator, fromEdgeWidth, toEdgeWidth);
			stSetArg(paneArgs, numPaneArgs, stNedgeWidth16, edgeWidth);
			stwInterpolation__GetValue_stTcolor4(&button->yasButton.animator, &labelColor, fromLabel,
			    toLabel);
			stSetArg(labelArgs, numLabelArgs, stNlabelColor, (u_int)&labelColor);
			stSetValues(button->yasButton.pane, paneArgs, numPaneArgs);
			stSetValues(button->yasButton.label, labelArgs, numLabelArgs);
		}
	}
	PRIMITIVE_METHODS.noDraw(widget);
	stDraw(button->yasButton.pane);
	stDraw(button->yasButton.label);
}

static void noDraw(stWidget widget)
{
	PRIMITIVE_METHODS.noDraw(widget);
}

static void updatePacket(stWidget widget)
{
	PRIMITIVE_METHODS.updatePacket(widget);
	moveParts((stYasButtonWidget)widget);
	resizeParts((stYasButtonWidget)widget);
}

static int setValues(stWidget widget, stWidget updated, stWidget old, stTarg *args, int numArgs)
{
	stYasButtonWidget button = (stYasButtonWidget)widget;
	stYasButtonWidget updatedButton = (stYasButtonWidget)updated;
	stYasButtonWidget oldButton = (stYasButtonWidget)old;
	int isMoved = 0;
	int isResized = 0;
	int numPaneArgs = 0;
	int numLabelArgs = 0;
	stTarg paneArgs[ST_MAX_ARGS], labelArgs[ST_MAX_ARGS];
	int isChanged = PRIMITIVE_METHODS.setValues(widget, updated, old, args, numArgs);

	if (updatedButton->yasButton.state != oldButton->yasButton.state) {
		button->yasButton.state = updatedButton->yasButton.state;
		button->yasButton.isAnimating = 1;
		stwInterpolation__Reset(&button->yasButton.animator);
		_stCalcSensitiveRegion(widget);
		isChanged = 1;
	}
	if (updated->core.x != old->core.x || updated->core.y != old->core.y) {
		isMoved = 1;
		isChanged = 1;
	}
	if (updated->core.width != old->core.width || updated->core.height != old->core.height) {
		isResized = 1;
		isChanged = 1;
	}
	if (!_stIsEqual_Color4(&updatedButton->yasButton.normalBackgroundColor,
	        &oldButton->yasButton.normalBackgroundColor)) {
		button->yasButton.normalBackgroundColor = updatedButton->yasButton.normalBackgroundColor;
		if (!button->yasButton.isAnimating) {
			switch (button->yasButton.state) {
			case stYasButtonNormal:
				stSetArg(paneArgs, numPaneArgs, stNbackgroundColor,
				    (int)&button->yasButton.normalBackgroundColor);
				break;
			}
		}
		isChanged = 1;
	}
	if (!_stIsEqual_Color4(&updatedButton->yasButton.activatedBackgroundColor,
	        &oldButton->yasButton.activatedBackgroundColor)) {
		button->yasButton.activatedBackgroundColor = updatedButton->yasButton.activatedBackgroundColor;
		if (!button->yasButton.isAnimating) {
			switch (button->yasButton.state) {
			case stYasButtonActivated:
			case stYasButtonActivated2:
				stSetArg(paneArgs, numPaneArgs, stNbackgroundColor,
				    (int)&button->yasButton.activatedBackgroundColor);
				break;
			}
		}
		isChanged = 1;
	}
	if (!_stIsEqual_Color4(&updatedButton->yasButton.normalEdgeColor, &oldButton->yasButton.normalEdgeColor)) {
		button->yasButton.normalEdgeColor = updatedButton->yasButton.normalEdgeColor;
		if (!button->yasButton.isAnimating) {
			switch (button->yasButton.state) {
			case stYasButtonNormal:
				stSetArg(paneArgs, numPaneArgs, stNedgeColor, (int)&button->yasButton.normalEdgeColor);
				break;
			}
		}
		isChanged = 1;
	}
	if (!_stIsEqual_Color4(&updatedButton->yasButton.activatedEdgeColor,
	        &oldButton->yasButton.activatedEdgeColor)) {
		button->yasButton.activatedEdgeColor = updatedButton->yasButton.activatedEdgeColor;
		if (!button->yasButton.isAnimating) {
			switch (button->yasButton.state) {
			case stYasButtonActivated:
			case stYasButtonActivated2:
				stSetArg(paneArgs, numPaneArgs, stNedgeColor,
				    (int)&button->yasButton.activatedEdgeColor);
				break;
			}
		}
		isChanged = 1;
	}
	if (!_stIsEqual_Color4(&updatedButton->yasButton.normalLabelColor, &oldButton->yasButton.normalLabelColor)) {
		button->yasButton.normalLabelColor = updatedButton->yasButton.normalLabelColor;
		if (!button->yasButton.isAnimating) {
			switch (button->yasButton.state) {
			case stYasButtonNormal:
				/* NOTE: bug: the index should be numLabelArgs; the color can be lost. */
				labelArgs[numPaneArgs].id = stNlabelColor;
				labelArgs[numPaneArgs].value = (int)&button->yasButton.normalLabelColor;
				numLabelArgs++;
				break;
			}
		}
		isChanged = 1;
	}
	if (!_stIsEqual_Color4(&updatedButton->yasButton.activatedLabelColor,
	        &oldButton->yasButton.activatedLabelColor)) {
		button->yasButton.activatedLabelColor = updatedButton->yasButton.activatedLabelColor;
		if (!button->yasButton.isAnimating) {
			switch (button->yasButton.state) {
			case stYasButtonActivated:
			case stYasButtonActivated2:
				labelArgs[numPaneArgs].id = stNlabelColor;
				labelArgs[numPaneArgs].value = (int)&button->yasButton.activatedLabelColor;
				numLabelArgs++;
				break;
			}
		}
		isChanged = 1;
	}
	if (updatedButton->yasButton.marginLeft != oldButton->yasButton.marginLeft) {
		button->yasButton.marginLeft = updatedButton->yasButton.marginLeft;
		stSetArg(paneArgs, numPaneArgs, stNmarginLeft16, button->yasButton.marginLeft);
		isChanged = 1;
	}
	if (updatedButton->yasButton.marginRight != oldButton->yasButton.marginRight) {
		button->yasButton.marginRight = updatedButton->yasButton.marginRight;
		stSetArg(paneArgs, numPaneArgs, stNmarginRight16, button->yasButton.marginRight);
		isChanged = 1;
	}
	if (updatedButton->yasButton.marginTop != oldButton->yasButton.marginTop) {
		button->yasButton.marginTop = updatedButton->yasButton.marginTop;
		stSetArg(paneArgs, numPaneArgs, stNmarginTop16, button->yasButton.marginTop);
		isChanged = 1;
	}
	if (updatedButton->yasButton.marginBottom != oldButton->yasButton.marginBottom) {
		button->yasButton.marginBottom = updatedButton->yasButton.marginBottom;
		stSetArg(paneArgs, numPaneArgs, stNmarginBottom16, button->yasButton.marginBottom);
		isChanged = 1;
	}
	if (updatedButton->yasButton.labelString_p != oldButton->yasButton.labelString_p) {
		if (updatedButton->yasButton.labelString_p != NULL) {
			stSetArg(labelArgs, numLabelArgs, stNstring_p, (int)updatedButton->yasButton.labelString_p);
			isChanged = 1;
		}
	}
	if (updatedButton->yasButton.asciiCharPitch != oldButton->yasButton.asciiCharPitch) {
		button->yasButton.asciiCharPitch = updatedButton->yasButton.asciiCharPitch;
		stSetArg(labelArgs, numLabelArgs, stNasciiCharPitch16, updatedButton->yasButton.asciiCharPitch);
		isChanged = 1;
	}
	if (updatedButton->yasButton.kanjiCharPitch != oldButton->yasButton.kanjiCharPitch) {
		button->yasButton.kanjiCharPitch = updatedButton->yasButton.kanjiCharPitch;
		stSetArg(labelArgs, numLabelArgs, stNkanjiCharPitch16, updatedButton->yasButton.kanjiCharPitch);
		isChanged = 1;
	}
	if (numPaneArgs != 0) {
		stSetValues(button->yasButton.pane, paneArgs, numPaneArgs);
		_stCalcSensitiveRegion(widget);
	}
	if (numLabelArgs != 0)
		stSetValues(button->yasButton.label, labelArgs, numLabelArgs);
	if (isMoved)
		moveParts(button);
	if (isResized)
		resizeParts(button);
	return isChanged;
}

/* The region of the pane, up to the outside of its edge. */
static void calcSensitiveRegion(stWidget widget)
{
	stYasButtonWidget button = (stYasButtonWidget)widget;

	if (METHODS(button->yasButton.pane).calcSensitiveRegion != NULL) {
		METHODS(button->yasButton.pane).calcSensitiveRegion(button->yasButton.pane);
		widget->core.sensitiveX0 = button->yasButton.pane->core.sensitiveX0;
		widget->core.sensitiveY0 = button->yasButton.pane->core.sensitiveY0;
		widget->core.sensitiveX1 = button->yasButton.pane->core.sensitiveX1;
		widget->core.sensitiveY1 = button->yasButton.pane->core.sensitiveY1;
	}
}

static int eventProc(stWidget widget, stTevent *event, int offsetX16, int offsetY16)
{
	stYasButtonWidget button = (stYasButtonWidget)widget;
	int isHandled;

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
		button->yasButton.state = stYasButtonActivated;
		button->yasButton.isAnimating = 1;
		stwInterpolation__Reset(&button->yasButton.animator);
		break;
	case stEventMouseButton1Release:
	case stEventMouseButton2Release:
	case stEventMouseButton3Release:
		button->yasButton.state = stYasButtonNormal;
		button->yasButton.isAnimating = 1;
		stwInterpolation__Reset(&button->yasButton.animator);
		break;
	}
	return isHandled;
}

static void moveParts(stYasButtonWidget button)
{
	stSetPosition16(button->yasButton.pane, button->core.x + button->core.borderWidth,
	    button->core.y + button->core.borderWidth);
	stSetPosition16(button->yasButton.label, button->core.x + button->core.borderWidth,
	    button->core.y + button->core.borderWidth);
}

static void resizeParts(stYasButtonWidget button)
{
	stSetSize16(button->yasButton.pane, button->core.width, button->core.height);
	stSetSize16(button->yasButton.label, button->core.width, button->core.height);
}

static void unGrab(stWidget widget)
{
	stYasButtonWidget button = (stYasButtonWidget)widget;

	PRIMITIVE_METHODS.unGrab(widget);
	button->yasButton.state = stYasButtonNormal;
	button->yasButton.isAnimating = 1;
	stwInterpolation__Reset(&button->yasButton.animator);
}

static void setMetaAlphaValue(stWidget widget, int alpha)
{
	stYasButtonWidget button = (stYasButtonWidget)widget;

	PRIMITIVE_METHODS.setMetaAlphaValue(widget, alpha);
	stSetMetaAlphaValue(button->yasButton.pane, alpha);
	stSetMetaAlphaValue(button->yasButton.label, alpha);
}

static void resetMetaFader(stWidget widget, int mode)
{
	stYasButtonWidget button = (stYasButtonWidget)widget;

	PRIMITIVE_METHODS.resetMetaFader(widget, mode);
	stResetMetaFader(button->yasButton.pane, mode);
	stResetMetaFader(button->yasButton.label, mode);
}

static void dumpResources(stWidget widget, stWidgetClass widgetClass)
{
	stYasButtonWidget button = (stYasButtonWidget)widget;

	_stFPrintf("  **** parts <0x%8.8x> ****\n", widget);
	stDumpResources(button->yasButton.pane);
	stDumpResources(button->yasButton.label);
	_stFPrintf("  **** end of parts <0x%8.8x> ****\n", widget);
	PRIMITIVE_METHODS.dumpResources(widget, widgetClass);
}
