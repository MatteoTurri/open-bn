/*
 * stShell, the class of the widgets at the root of a tree; it adds nothing to stComposite.
 */

#include "stP.h"

static void classInitialize(void);
static void classPartInitialize(stWidgetClass widgetClass);

/* The default values of the resources. */
static const int defaultDummy = 0;

static stwResource resources[] = {
	STW_RESOURCE(stNdummy, pvalue, stTshellRec, shell.dummy, &defaultDummy),
};

stTshellClassRec st_shellClassRec = {
	{
	    (stWidgetClass)&st_compositeClassRec,
	    "stShell",
	    sizeof(stTshellRec),
	    classInitialize,
	    classPartInitialize,
	    0,
	    NULL,
	    NULL,
	    NULL,
	    NULL,
	    resources,
	    sizeof(resources) / sizeof(resources[0]),
	    1,
	    1,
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
};

stWidgetClass st_shellClass = (stWidgetClass)&st_shellClassRec;

stWidget stCreateShell(stWidget parent, const char *name, stTarg *args, int numArgs)
{
	return _stCreateWidget(st_shellClass, parent, name, args, numArgs);
}

static void classInitialize(void)
{}

static void classPartInitialize(stWidgetClass widgetClass)
{
	stTshellClassRec *shellClass = (stTshellClassRec *)widgetClass;

	_stInitVirtualFunction(widgetClass, (void **)&shellClass->shell, ST_NUM_EMPTY_METHODS);
}
