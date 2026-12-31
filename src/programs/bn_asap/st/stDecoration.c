/*
 * stDecoration, the class of the widgets that only decorate: they do not take events.
 */

#include "stP.h"

static void classInitialize(void);
static void classPartInitialize(stWidgetClass widgetClass);
static void initialize(stWidget widget, stWidget parent, stTarg *args, int numArgs);

/* The default values of the resources. */
static const int defaultSensitive = 0;

static stwResource resources[] = {
	STW_RESOURCE(stNsensitive, bool, stTcoreRec, core.sensitive, &defaultSensitive),
};

stTdecorationClassRec st_decorationClassRec = {
	{
	    (stWidgetClass)&st_primitiveClassRec,
	    "stDecoration",
	    sizeof(stTdecorationRec),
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

stWidgetClass st_decorationClass = (stWidgetClass)&st_decorationClassRec;

stWidget stCreateDecoration(stWidget parent, const char *name, stTarg *args, int numArgs)
{
	return _stCreateWidget(st_decorationClass, parent, name, args, numArgs);
}

static void classInitialize(void)
{}

static void classPartInitialize(stWidgetClass widgetClass)
{
	stTdecorationClassRec *decorationClass = (stTdecorationClassRec *)widgetClass;

	_stInitVirtualFunction(widgetClass, (void **)&decorationClass->decoration, ST_NUM_EMPTY_METHODS);
}

static void initialize(stWidget widget, stWidget parent, stTarg *args, int numArgs)
{
	widget->core.mouseCursorType = stdCursorArrow;
}
