/*
 * stManager, a composite widget with margins around its children. It can also make its toggle buttons exclude each
 * other, as radio buttons.
 */

#include "stP.h"
#include "stToggleButton.h"

#define NUM_CALLBACKS 1

static void classInitialize(void);
static void classPartInitialize(stWidgetClass widgetClass);
static void preInitialize(stWidget widget, stWidget parent, stTarg *args, int numArgs);
static void initialize(stWidget widget, stWidget parent, stTarg *args, int numArgs);
static void destroy(stWidget widget, stWidget topLevelShell);
static void draw(stWidget widget);
static void noDraw(stWidget widget);
static int eventProc(stWidget widget, stTevent *event, int offsetX16, int offsetY16);
static void getAbsolutePosition16(stWidget widget, int *x16, int *y16);
static void setChildClipRegion(stWidget widget, stWidget child);
static void calcOffset(stWidget widget);
static void calcClipRegion(stWidget widget);
static void calcChildrenDrawableRect(stWidget widget, int *x, int *y, int *width, int *height);
static void addChild(stWidget widget, stWidget child);
static void deleteChild(stWidget widget, stWidget child);

/* The default values of the resources. */
static const int defaultRadioButtonOperation = 0;
static const int defaultMarginWidth = 0;
static const int defaultMarginHeight = 0;
static const int defaultMarginLeft = 0;
static const int defaultMarginRight = 0;
static const int defaultMarginTop = 0;
static const int defaultMarginBottom = 0;

static stwResource resources[] = {
	STW_RESOURCE(stNradioButtonOperation, bool, stTmanagerRec, manager.radioButtonOperation,
	    &defaultRadioButtonOperation),
	STW_RESOURCE(stNmarginWidth, pvalue, stTmanagerRec, manager.marginWidth, &defaultMarginWidth),
	STW_RESOURCE(stNmarginWidth16, pvalue16, stTmanagerRec, manager.marginWidth, &defaultMarginWidth),
	STW_RESOURCE(stNmarginHeight, pvalue, stTmanagerRec, manager.marginHeight, &defaultMarginHeight),
	STW_RESOURCE(stNmarginHeight16, pvalue16, stTmanagerRec, manager.marginHeight, &defaultMarginHeight),
	STW_RESOURCE(stNmarginLeft, pvalue, stTmanagerRec, manager.marginLeft, &defaultMarginLeft),
	STW_RESOURCE(stNmarginLeft16, pvalue16, stTmanagerRec, manager.marginLeft, &defaultMarginLeft),
	STW_RESOURCE(stNmarginRight, pvalue, stTmanagerRec, manager.marginRight, &defaultMarginRight),
	STW_RESOURCE(stNmarginRight16, pvalue16, stTmanagerRec, manager.marginRight, &defaultMarginRight),
	STW_RESOURCE(stNmarginTop, pvalue, stTmanagerRec, manager.marginTop, &defaultMarginTop),
	STW_RESOURCE(stNmarginTop16, pvalue16, stTmanagerRec, manager.marginTop, &defaultMarginTop),
	STW_RESOURCE(stNmarginBottom, pvalue, stTmanagerRec, manager.marginBottom, &defaultMarginBottom),
	STW_RESOURCE(stNmarginBottom16, pvalue16, stTmanagerRec, manager.marginBottom, &defaultMarginBottom),
};

stTmanagerClassRec st_managerClassRec = {
	{
	    (stWidgetClass)&st_compositeClassRec,
	    "stManager",
	    sizeof(stTmanagerRec),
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
	        stInherit,
	        stInherit,
	        stInherit,
	        stInherit,
	        stInherit,
	        stInherit,
	        stInherit,
	        getAbsolutePosition16,
	        stInherit,
	        stInherit,
	        stInherit,
	        stInherit,
	        stInherit,
	        stInherit,
	        stInherit,
	        eventProc,
	        addChild,
	        deleteChild,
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
	    setChildClipRegion,
	    calcOffset,
	    calcClipRegion,
	    calcChildrenDrawableRect,
	    ST_END_OF_METHODS,
	},
	{
	    ST_END_OF_METHODS,
	},
};

stWidgetClass st_managerClass = (stWidgetClass)&st_managerClassRec;

stWidget stCreateManager(stWidget parent, const char *name, stTarg *args, int numArgs)
{
	return _stCreateWidget(st_managerClass, parent, name, args, numArgs);
}

/* Sets the state of all the toggle buttons in the widget but one. */
void stIsManager_RadioButtonOperation(stWidget widget, stWidget toggleButton, int state)
{
	static int isRunning = 0; /* a button that changes calls this function again */
	stManagerWidget manager = (stManagerWidget)widget;
	stwWidgetElement *head, *element;

	if (isRunning)
		return;
	isRunning = 1;
	head = &manager->composite.children;
	element = head;
	if (manager->composite.numChildren != 0) {
		while (element->next != head) {
			element = element->next;
			if (toggleButton != element->widget && element->isWidget
			    && stIsSubclass(element->widget, st_toggleButtonClass))
				stToggleButton_SetState(element->widget, state);
		}
	}
	isRunning = 0;
}

static void classInitialize(void)
{}

static void classPartInitialize(stWidgetClass widgetClass)
{
	stTmanagerClassRec *managerClass = (stTmanagerClassRec *)widgetClass;

	_stInitVirtualFunction(widgetClass, (void **)&managerClass->manager, ST_NUM_EMPTY_METHODS);
}

static void preInitialize(stWidget widget, stWidget parent, stTarg *args, int numArgs)
{
	stwCallbackList__ClearAll(&((stManagerWidget)widget)->manager.unusedCallback, NUM_CALLBACKS);
}

static void initialize(stWidget widget, stWidget parent, stTarg *args, int numArgs)
{
	widget->core.mouseCursorType = stdCursorArrow;
}

static void destroy(stWidget widget, stWidget topLevelShell)
{
	stwCallbackList__DeleteAll(&((stManagerWidget)widget)->manager.unusedCallback, NUM_CALLBACKS);
}

static void draw(stWidget widget)
{
	COMPOSITE_CORE_METHODS.draw(widget);
}

static void noDraw(stWidget widget)
{
	COMPOSITE_CORE_METHODS.noDraw(widget);
}

static int eventProc(stWidget widget, stTevent *event, int offsetX16, int offsetY16)
{
	stManagerWidget manager = (stManagerWidget)widget;

	__ST_DEBUG_pInstanceName = widget->core.instanceName;
	__ST_DEBUG_pClassName = widget->core.widgetClass->core.className;
	__ST_DEBUG_EventX = (event->x - offsetX16) >> 4;
	__ST_DEBUG_EventY = (event->y - offsetY16) >> 4;
	__ST_DEBUG_Number = 0;
	__ST_DEBUG_EventTypeName = stEventTypeName[event->type];
	return COMPOSITE_CORE_METHODS.eventProc(widget, event,
	    offsetX16 + manager->manager.marginWidth + manager->manager.marginLeft,
	    offsetY16 + manager->manager.marginHeight + manager->manager.marginTop);
}

/* The position of the origin of the children. */
static void getAbsolutePosition16(stWidget widget, int *x16, int *y16)
{
	stManagerWidget manager = (stManagerWidget)widget;

	if (manager->core.parent != NULL && METHODS(manager->core.parent).getAbsolutePosition16 != NULL)
		METHODS(manager->core.parent).getAbsolutePosition16(manager->core.parent, x16, y16);
	else
		*x16 = *y16 = 0;
	*x16 +=
	    manager->core.x + manager->core.borderWidth + manager->manager.marginLeft + manager->manager.marginWidth;
	*y16 +=
	    manager->core.y + manager->core.borderWidth + manager->manager.marginTop + manager->manager.marginHeight;
}

static void setChildClipRegion(stWidget widget, stWidget child)
{
	stManagerWidget manager = (stManagerWidget)widget;

	COMPOSITE_METHODS(manager).setParentClipRegion(child,
	    manager->composite.originX + manager->core.x + manager->core.borderWidth + manager->manager.marginWidth
	        + manager->manager.marginLeft,
	    manager->composite.originY + manager->core.y + manager->core.borderWidth + manager->manager.marginHeight
	        + manager->manager.marginTop,
	    &manager->composite.clip);
}

static void calcOffset(stWidget widget)
{
	stManagerWidget manager = (stManagerWidget)widget;

	manager->composite.clip.offsetX = manager->composite.originX + manager->core.x + manager->core.borderWidth
	    + manager->manager.marginWidth + manager->manager.marginLeft;
	manager->composite.clip.offsetY = manager->composite.originY + manager->core.y + manager->core.borderWidth
	    + manager->manager.marginHeight + manager->manager.marginTop;
}

static void calcClipRegion(stWidget widget)
{
	stManagerWidget manager = (stManagerWidget)widget;

	manager->composite.clip.x0 = manager->composite.originX + manager->core.x + manager->core.borderWidth
	    + manager->manager.marginWidth + manager->manager.marginLeft;
	manager->composite.clip.y0 = manager->composite.originY + manager->core.y + manager->core.borderWidth
	    + manager->manager.marginHeight + manager->manager.marginTop;
	manager->composite.clip.x1 = manager->composite.originX + manager->core.x + manager->core.borderWidth
	    + manager->core.width - manager->manager.marginWidth - manager->manager.marginRight;
	manager->composite.clip.y1 = manager->composite.originY + manager->core.y + manager->core.borderWidth
	    + manager->core.height - manager->manager.marginHeight - manager->manager.marginBottom;
	_stBoxAndBox(manager->composite.clip.parentX0, manager->composite.clip.parentY0,
	    manager->composite.clip.parentX1, manager->composite.clip.parentY1, &manager->composite.clip.x0,
	    &manager->composite.clip.y0, &manager->composite.clip.x1, &manager->composite.clip.y1);
	if (manager->composite.clip.x1 <= manager->composite.clip.x0
	    || manager->composite.clip.y1 <= manager->composite.clip.y0)
		manager->composite.isDrawable = 0;
	else
		manager->composite.isDrawable = 1;
}

static void calcChildrenDrawableRect(stWidget widget, int *x, int *y, int *width, int *height)
{
	stManagerWidget manager = (stManagerWidget)widget;

	*x = manager->core.x + manager->core.borderWidth + manager->manager.marginWidth + manager->manager.marginLeft;
	*y = manager->core.y + manager->core.borderWidth + manager->manager.marginHeight + manager->manager.marginTop;
	*width = manager->core.width - (manager->manager.marginWidth << 1) - manager->manager.marginLeft
	    - manager->manager.marginRight;
	if (*width < 0)
		*width = 0;
	*height = manager->core.height - (manager->manager.marginHeight << 1) - manager->manager.marginTop
	    - manager->manager.marginBottom;
	if (*height < 0)
		*height = 0;
}

static void addChild(stWidget widget, stWidget child)
{
	stManagerWidget manager = (stManagerWidget)widget;

	COMPOSITE_CORE_METHODS.addChild(widget, child);
	if (stIsSubclass(child, st_toggleButtonClass)) {
		if (manager->manager.radioButtonOperation) {
			stToggleButton_SetIndicatorType(child, stIndicatorRadio);
			if (stToggleButton_GetState(child))
				stIsManager_RadioButtonOperation(widget, child, 0);
		} else {
			stToggleButton_SetIndicatorType(child, stIndicatorToggle);
		}
	}
}

static void deleteChild(stWidget widget, stWidget child)
{
	COMPOSITE_CORE_METHODS.deleteChild(widget, child);
}
