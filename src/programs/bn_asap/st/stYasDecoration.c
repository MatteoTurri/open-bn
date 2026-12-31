/*
 * The class of the lines and shapes with the YAS look: it has the color of the edge, which the
 * convenience animation changes gradually.
 */

#include "stYasP.h"

static void classInitialize(void);
static void classPartInitialize(stWidgetClass widgetClass);
static void initialize(stWidget widget, stWidget parent, stTarg *args, int numArgs);
static int setValues(stWidget widget, stWidget updated, stWidget old, stTarg *args, int numArgs);
static void stopConvenienceAnimation(stWidget widget);
static void stepConvenienceAnimation(stWidget widget);

/* The default values of the resources. */
static const int defaultBorderWidth = 0;
static const int defaultEdgeWidth = 4 << 4;
static const stTcolor4 defaultEdgeColor = {
	{
	    { 0x90, 0x90, 0x90, 0 },
	    { 0x90, 0x90, 0x90, 0x80 },
	    { 0x90, 0x90, 0x90, 0x80 },
	    { 0x90, 0x90, 0x90, 0 },
	},
};
static const int defaultEdgeSemiTrans = 1;

static const stTcolor4 *defaultEdgeColor_p = &defaultEdgeColor;

static stwResource resources[] = {
	STW_RESOURCE(stNborderWidth, pvalue, stTyasDecorationRec, core.borderWidth, &defaultBorderWidth),
	STW_RESOURCE(stNborderWidth16, pvalue16, stTyasDecorationRec, core.borderWidth, &defaultBorderWidth),
	STW_RESOURCE(stNedgeWidth, pvalue, stTyasDecorationRec, yasDecoration.edgeWidth, &defaultEdgeWidth),
	STW_RESOURCE(stNedgeWidth16, pvalue16, stTyasDecorationRec, yasDecoration.edgeWidth, &defaultEdgeWidth),
	STW_RESOURCE(stNedgeColor, color4, stTyasDecorationRec, yasDecoration.edgeColor, &defaultEdgeColor_p),
	STW_RESOURCE(stNedgeSemiTrans, bool, stTyasDecorationRec, yasDecoration.edgeSemiTrans, &defaultEdgeSemiTrans),
};

stTyasDecorationClassRec st_yasDecorationClassRec = {
	{
	    (stWidgetClass)&st_decorationClassRec,
	    "stYasDecoration",
	    sizeof(stTyasDecorationRec),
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
	        stopConvenienceAnimation,
	        stepConvenienceAnimation,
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
};

stWidgetClass st_yasDecorationClass = (stWidgetClass)&st_yasDecorationClassRec;

stWidget stCreateYasDecoration(stWidget parent, const char *name, stTarg *args, int numArgs)
{
	return _stCreateWidget(st_yasDecorationClass, parent, name, args, numArgs);
}

static void classInitialize(void)
{}

static void classPartInitialize(stWidgetClass widgetClass)
{
	stTyasDecorationClassRec *yasDecorationClass = (stTyasDecorationClassRec *)widgetClass;

	_stInitVirtualFunction(widgetClass, (void **)&yasDecorationClass->yasDecoration, ST_NUM_EMPTY_METHODS);
}

static void initialize(stWidget widget, stWidget parent, stTarg *args, int numArgs)
{
	stYasDecorationWidget decoration = (stYasDecorationWidget)widget;

	if (widget->core.convenienceAnimation)
		METHODS(widget).startConvenienceAnimation(widget);
	else
		decoration->yasDecoration.drawColor = decoration->yasDecoration.edgeColor;
}

static int setValues(stWidget widget, stWidget updated, stWidget old, stTarg *args, int numArgs)
{
	stYasDecorationWidget decoration = (stYasDecorationWidget)widget;
	stYasDecorationWidget updatedDecoration = (stYasDecorationWidget)updated;
	stYasDecorationWidget oldDecoration = (stYasDecorationWidget)old;
	int isChanged = DECORATION_METHODS.setValues(widget, updated, old, args, numArgs);

	if (updatedDecoration->yasDecoration.edgeWidth != oldDecoration->yasDecoration.edgeWidth) {
		decoration->yasDecoration.edgeWidth = updatedDecoration->yasDecoration.edgeWidth;
		widget->core.updateCount = STLL_NUM_FRAME_BUFFERS;
		isChanged = 1;
	}
	if (!_stIsEqual_Color4(&updatedDecoration->yasDecoration.edgeColor, &oldDecoration->yasDecoration.edgeColor)) {
		decoration->yasDecoration.oldEdgeColor = decoration->yasDecoration.edgeColor;
		decoration->yasDecoration.edgeColor = updatedDecoration->yasDecoration.edgeColor;
		if (widget->core.convenienceAnimation)
			METHODS(widget).startConvenienceAnimation(widget);
		else
			decoration->yasDecoration.drawColor = decoration->yasDecoration.edgeColor;
		widget->core.updateCount = STLL_NUM_FRAME_BUFFERS;
		isChanged = 1;
	}
	return isChanged;
}

static void stopConvenienceAnimation(stWidget widget)
{
	stYasDecorationWidget decoration = (stYasDecorationWidget)widget;

	DECORATION_METHODS.stopConvenienceAnimation(widget);
	decoration->yasDecoration.drawColor = decoration->yasDecoration.oldEdgeColor =
	    decoration->yasDecoration.edgeColor;
	widget->core.updateCount = STLL_NUM_FRAME_BUFFERS;
}

static void stepConvenienceAnimation(stWidget widget)
{
	stYasDecorationWidget decoration = (stYasDecorationWidget)widget;
	int isAnimating = widget->core.convenienceAnimation && widget->core.isConvenienceAnimating;

	DECORATION_METHODS.stepConvenienceAnimation(widget);
	if (isAnimating)
		stwInterpolation__GetValue_stTcolor4(&widget->core.convenienceAnimator,
		    &decoration->yasDecoration.drawColor, &decoration->yasDecoration.oldEdgeColor,
		    &decoration->yasDecoration.edgeColor);
}
