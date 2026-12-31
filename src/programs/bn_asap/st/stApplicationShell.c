/*
 * stApplicationShell, the class of the root of a tree of widgets: it collects the input of the mouse, passes the
 * events to the tree once in a frame, keeps the timers and destroys the widgets.
 */

#include "stP.h"

#define NUM_APPLICATION_SHELL_CALLBACKS 2 /* from changeMouseCursorCallback on */

/* The debug information window: a line is 15 pixels high. */
#define DEBUG_WINDOW_WIDTH 560
#define DEBUG_WINDOW_HEIGHT 260
#define DEBUG_LINE_X (16 << 4)
#define DEBUG_LINE_HEIGHT (15 << 4)

static void drawDebugInformation(stWidget widget, long long clientData, void *callData);

static void classInitialize(void);
static void classPartInitialize(stWidgetClass widgetClass);
static void preInitialize(stWidget widget, stWidget parent, stTarg *volatile args, volatile int numArgs);
static void initialize(stWidget widget, stWidget parent, stTarg *args, int numArgs);
static void destroy(stWidget widget, stWidget topLevelShell);
static void draw(stWidget widget);
static void noDraw(stWidget widget);
static void inputMouse(stWidget widget, stTmouseInput *input);
static void changeMouseCursor(stWidget widget, int type);

static void destroyWidgets(stApplicationShellWidget shell);
static void handleEvents(stApplicationShellWidget shell);
static void makeMouseEvents(stApplicationShellWidget shell);
static void initDitherPacket(stApplicationShellWidget shell);
static void initDitherPackets(stApplicationShellWidget shell);

/* The default values of the resources. */
static const int defaultChangeMouseCursorCallback = 0;
static const int defaultDrawMouseCursorCallback = 0;
static const int defaultEnableDitherControl = 0;
static const unsigned long long defaultDitherMatrix = 0x2435607135247160ULL;
static const int defaultEnableDebugInformationWindow = 1;

static stwResource resources[] = {
	STW_RESOURCE(stNchangeMouseCursorCallback, callback, stTapplicationShellRec,
	    applicationShell.changeMouseCursorCallback, &defaultChangeMouseCursorCallback),
	STW_RESOURCE(stNdrawMouseCursorCallback, callback, stTapplicationShellRec,
	    applicationShell.drawMouseCursorCallback, &defaultDrawMouseCursorCallback),
	STW_RESOURCE(stNenableDitherControl, bool, stTapplicationShellRec, applicationShell.enableDitherControl,
	    &defaultEnableDitherControl),
	STW_RESOURCE(stNditherMatrix, ulvalue, stTapplicationShellRec, applicationShell.ditherMatrix,
	    &defaultDitherMatrix),
	STW_RESOURCE(stNenableDebugInformationWindow, bool, stTapplicationShellRec,
	    applicationShell.enableDebugInformationWindow, &defaultEnableDebugInformationWindow),
};

stTapplicationShellClassRec st_applicationShellClassRec = {
	{
	    (stWidgetClass)&st_shellClassRec,
	    "stApplicationShell",
	    sizeof(stTapplicationShellRec),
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
	{
	    inputMouse,
	    changeMouseCursor,
	    ST_END_OF_METHODS,
	},
};

stWidgetClass st_applicationShellClass = (stWidgetClass)&st_applicationShellClassRec;

static int drewWidgetCount; /* of the last frame */

stWidget stCreateApplicationShell(stWidget parent, const char *name, stTarg *args, int numArgs)
{
	stApplicationShellWidget shell =
	    (stApplicationShellWidget)_stCreateWidget(st_applicationShellClass, parent, name, args, numArgs);
	stTarg windowArgs[ST_MAX_ARGS];
	stTcolor4 color = {
		{
		    { 0x40, 0x40, 0x60, 0x40 },
		    { 0x80, 0x80, 0x80, 0x40 },
		    { 0x40, 0x40, 0x60, 0x40 },
		    { 0x80, 0x80, 0x90, 0x40 },
		},
	};
	int n = 0;
	int width, height;
	stWidget contents;

	stSetArg(windowArgs, n, stNx16, shell->core.width - ((DEBUG_WINDOW_WIDTH + 6) << 4));
	stSetArg(windowArgs, n, stNy16, shell->core.height - (12 << 4));
	stSetArg(windowArgs, n, stNwidth, DEBUG_WINDOW_WIDTH);
	stSetArg(windowArgs, n, stNheight, DEBUG_WINDOW_HEIGHT);
	stSetArg(windowArgs, n, stNborderWidth, 1);
	stSetArg(windowArgs, n, stNbackgroundSemiTrans, 1);
	stSetArg(windowArgs, n, stNbackgroundColor, (int)&color);
	shell->applicationShell.debugInformationWindow =
	    stCreateWindowManager((stWidget)shell, "DEBUG INFORMATION", windowArgs, n);

	/* The last value of a resource is the one that counts. */
	stSetArg(windowArgs, n, stNx, 0);
	stSetArg(windowArgs, n, stNy, 0);
	stSetArg(windowArgs, n, stNborderWidth, 0);
	stSetArg(windowArgs, n, stNsensitive, 0);
	width = stllScreenWidth << 4;
	height = stllScreenHeight << 4;
	if (width < shell->core.width)
		width = shell->core.width;
	if (height < shell->core.height)
		height = shell->core.height;
	stSetArg(windowArgs, n, stNwidth16, width);
	/* NOTE: bug: height is in 1/16 pixel, so the contents are 16 times as high as they should be. */
	stSetArg(windowArgs, n, stNheight, height);
	contents = stCreateCore(shell->applicationShell.debugInformationWindow, "", windowArgs, n);
	stAddCallback(contents, stNdrawCallback, drawDebugInformation, (u_int)shell);
	if (shell->applicationShell.enableDebugInformationWindow)
		stShow(shell->applicationShell.debugInformationWindow);
	else
		stHide(shell->applicationShell.debugInformationWindow);
	return (stWidget)shell;
}

stWidget stApplicationShell__GetDebugInformationWindow(stWidget shell)
{
	return ((stApplicationShellWidget)shell)->applicationShell.debugInformationWindow;
}

void stApplicationShell__InputMouse(stWidget shell, stTmouseInput *input)
{
	if (APPLICATION_SHELL_METHODS(shell).inputMouse != NULL)
		APPLICATION_SHELL_METHODS(shell).inputMouse(shell, input);
}

/* Calls proc once, after delay frames. */
stTtimeOutID stApplicationShell__AddTimeOut(stWidget shell, unsigned long long delay, long long clientData,
    stTtimeOutProc proc)
{
	if (shell == NULL)
		return NULL;
	if (!stIsSubclass(shell, st_applicationShellClass))
		return NULL;
	return stwEvent__AddEvent_TimeOut(&((stApplicationShellWidget)shell)->applicationShell.event, delay, shell,
	    clientData, proc);
}

void stApplicationShell__RemoveTimeOut(stWidget shell, stTtimeOutID id)
{
	if (shell != NULL && stIsSubclass(shell, st_applicationShellClass))
		stwEvent__DeleteEvent_TimeOut(&((stApplicationShellWidget)shell)->applicationShell.event, id);
}

void stApplicationShell__AddDestroy(stWidget shell, stWidget widget)
{
	stTdestroyElement *element, *next, *prev;

	if (shell == NULL) {
		printf("Illeal \"stApplicationShell__AddDestroy()\" call\n\"this\" pointer is NULL POINTER!\n");
		return;
	}
	element = STD_MALLOC(sizeof(stTdestroyElement));
	if (element == NULL) {
		printf("stApplicationShell__AddDestroy: CAN NOT ALLOC MEMORY!\n");
		return;
	}
	next = &((stApplicationShellWidget)shell)->applicationShell.destroyList;
	prev = next->prev;
	element->next = next;
	element->prev = prev;
	prev->next = element;
	next->prev = element;
	element->widget = widget;
}

int stApplicationShell__IsThereDestroy(stWidget shell)
{
	stTdestroyElement *head = &((stApplicationShellWidget)shell)->applicationShell.destroyList;

	return head->next != head;
}

void stApplicationShell__MoveFocus(stWidget shell, stWidget from, stWidget to)
{
	if (from == to)
		return;
	if (from != NULL)
		stwEvent__AddEvent_FocusOut(&((stApplicationShellWidget)shell)->applicationShell.event, from);
	if (to != NULL)
		stwEvent__AddEvent_FocusIn(&((stApplicationShellWidget)shell)->applicationShell.event, to);
}

void stApplicationShell__FocusOut(stWidget shell, stWidget widget)
{
	if (widget != NULL)
		stwEvent__AddEvent_FocusOut(&((stApplicationShellWidget)shell)->applicationShell.event, widget);
}

void stApplicationShell__FocusIn(stWidget shell, stWidget widget)
{
	if (widget != NULL)
		stwEvent__AddEvent_FocusIn(&((stApplicationShellWidget)shell)->applicationShell.event, widget);
}

/* Destroys the shell and all that is in it, now. */
void stApplicationShell__DestroyTopLevelShell(stWidget widget)
{
	stApplicationShellWidget shell = (stApplicationShellWidget)widget;
	stwWidgetElement *child;
	stTdestroyElement *element;
	stWidget destroyed;

	printf("stApplicationShell__DestroyTopLevelShell> Send all children and posterity to delete list.\n");
	for (child = &shell->composite.children; child->next != &shell->composite.children;) {
		child = child->next;
		stDestroyWidget(child->widget);
	}
	while (shell->applicationShell.destroyList.next != &shell->applicationShell.destroyList) {
		element = shell->applicationShell.destroyList.next;
		while (element != &shell->applicationShell.destroyList) {
			stTdestroyElement *next = element->next;

			destroyed = element->widget;
			element->next->prev = element->prev;
			element->prev->next = element->next;
			_stdFree(element);
			element = next;
			_stDestroyWidget(destroyed, widget);
		}
	}
	_stDestroyWidget(widget, NULL);
}

void stApplicationShell__GetMouseCursorPosition(stWidget shell, stTpointerCallbackData *data)
{
	stApplicationShell__GetMouseCursorPosition16(shell, data);
	data->x >>= 4;
	data->y >>= 4;
}

void stApplicationShell__GetMouseCursorPosition16(stWidget widget, stTpointerCallbackData *data)
{
	stApplicationShellWidget shell = (stApplicationShellWidget)widget;

	data->x = shell->core.x + shell->core.borderWidth + shell->applicationShell.mouseX;
	data->y = shell->core.y + shell->core.borderWidth + shell->applicationShell.mouseY;
	data->reason = stCR_DRAW_MOUSE_CURSOR;
}

/* matrix is a value for the DIMX register. */
int stApplicationShell__SetDitherMatrix(stWidget widget, unsigned long long matrix)
{
	stApplicationShellWidget shell = (stApplicationShellWidget)widget;

	shell->applicationShell.ditherMatrix = matrix;
	shell->applicationShell.ditherUpdateCount = STLL_NUM_FRAME_BUFFERS;
	shell->applicationShell.ditherChanged = 1;
	return 1;
}

int stApplicationShell__EnableDitherControl(stWidget widget, int enable)
{
	stApplicationShellWidget shell = (stApplicationShellWidget)widget;

	shell->applicationShell.enableDitherControl = enable;
	shell->applicationShell.ditherChanged = 1;
	return 1;
}

static void classInitialize(void)
{}

static void classPartInitialize(stWidgetClass widgetClass)
{
	stTapplicationShellClassRec *shellClass = (stTapplicationShellClassRec *)widgetClass;

	_stInitVirtualFunction(widgetClass, (void **)&shellClass->applicationShell,
	    ST_NUM_METHODS(stTapplicationShellClassPart));
}

static void preInitialize(stWidget widget, stWidget parent, stTarg *volatile args, volatile int numArgs)
{
	stApplicationShellWidget shell = (stApplicationShellWidget)widget;

	/* The number is the one of stCore, so this clears some of the next fields too, before they are set. */
	stwCallbackList__ClearAll(&shell->applicationShell.changeMouseCursorCallback, ST_NUM_CORE_CALLBACKS);
}

static void initialize(stWidget widget, stWidget parent, stTarg *args, int numArgs)
{
	stApplicationShellWidget shell = (stApplicationShellWidget)widget;

	shell->applicationShell.input.wheel = 0;
	shell->applicationShell.input.dy = 0;
	shell->applicationShell.input.dx = 0;
	shell->applicationShell.input.buttons = 0;
	shell->applicationShell.mouseX = 0;
	shell->applicationShell.mouseY = 0;
	shell->applicationShell.mouseButtons = 0;
	shell->applicationShell.mouseWheel = 0;
	stwEvent__Init(&shell->applicationShell.event);
	_stGrabInit(widget);
	initDitherPackets(shell);
	shell->applicationShell.ditherChanged = 1;
	shell->applicationShell.ditherUpdateCount = STLL_NUM_FRAME_BUFFERS;
	shell->applicationShell.destroyList.next = shell->applicationShell.destroyList.prev =
	    &shell->applicationShell.destroyList;
	shell->applicationShell.destroyList.widget = NULL;
}

static void destroy(stWidget widget, stWidget topLevelShell)
{
	stApplicationShellWidget shell = (stApplicationShellWidget)widget;

	stwCallbackList__DeleteAll(&shell->applicationShell.changeMouseCursorCallback, NUM_APPLICATION_SHELL_CALLBACKS);
}

static void draw(stWidget widget)
{
	stApplicationShellWidget shell = (stApplicationShellWidget)widget;
	stTpointerCallbackData data;

	drewWidgetCount = __ST_DEBUG_DrewWidgetCount;
	__ST_DEBUG_DrewWidgetCount = 0;
	destroyWidgets(shell);
	handleEvents(shell);
	if (shell->core.isShown) {
		if (shell->applicationShell.ditherUpdateCount != 0) {
			shell->applicationShell.ditherUpdateCount--;
			if (shell->applicationShell.ditherChanged) {
				stTditherPacket *packet =
				    &shell->applicationShell.ditherPacket[shell->core.packetIndex];

				packet->dimx.d = shell->applicationShell.ditherMatrix;
			}
		} else {
			shell->applicationShell.ditherChanged = 0;
		}
		if (shell->applicationShell.enableDitherControl)
			stllDma__AddRefGifData(&shell->applicationShell.ditherPacket[shell->core.packetIndex],
			    sizeof(stTditherPacket) / 16);
		SHELL_METHODS.draw(widget);
	}
	if (shell->applicationShell.drawMouseCursorCallback != NULL) {
		data.reason = stCR_DRAW_MOUSE_CURSOR;
		data.x = shell->core.x + shell->core.borderWidth + shell->applicationShell.mouseX;
		data.y = shell->core.y + shell->core.borderWidth + shell->applicationShell.mouseY;
		stwCallbackList__CallThem(shell->applicationShell.drawMouseCursorCallback, widget, &data);
	}
}

static void noDraw(stWidget widget)
{
	stApplicationShellWidget shell = (stApplicationShellWidget)widget;
	stTpointerCallbackData data;

	destroyWidgets(shell);
	handleEvents(shell);
	SHELL_METHODS.noDraw(widget);
	if (shell->applicationShell.drawMouseCursorCallback != NULL) {
		data.reason = stCR_DRAW_MOUSE_CURSOR;
		/* NOTE: bug: the position of the shell is left out, unlike in draw. */
		data.x = shell->core.borderWidth + shell->applicationShell.mouseX;
		data.y = shell->core.borderWidth + shell->applicationShell.mouseY;
		stwCallbackList__CallThem(shell->applicationShell.drawMouseCursorCallback, widget, &data);
	}
}

static void changeMouseCursor(stWidget widget, int type)
{
	stApplicationShellWidget shell = (stApplicationShellWidget)widget;
	stTmouseCursorCallbackData data;

	if (shell->applicationShell.changeMouseCursorCallback != NULL) {
		data.reason = stCR_CHANGE_MOUSE_CURSOR;
		data.type = type;
		stwCallbackList__CallThem(shell->applicationShell.changeMouseCursorCallback, widget, &data);
	}
}

static void inputMouse(stWidget widget, stTmouseInput *input)
{
	stApplicationShellWidget shell = (stApplicationShellWidget)widget;

	shell->applicationShell.input.dx += input->dx;
	shell->applicationShell.input.dy += input->dy;
	shell->applicationShell.input.wheel += input->wheel;
	shell->applicationShell.input.buttons = input->buttons;
}

/* Frees the widgets of the delete list, the second time they are found there. */
static void destroyWidgets(stApplicationShellWidget shell)
{
	stTdestroyElement *element = shell->applicationShell.destroyList.next;

	while (element != &shell->applicationShell.destroyList) {
		stWidget widget = element->widget;

		if (widget->core.isDestroying && !widget->core.destroyFailed) {
			if (widget->core.destroyPhase != 0) {
				stTdestroyElement *next = element->next;

				element->next->prev = element->prev;
				element->prev->next = element->next;
				_stdFree(element);
				element = next;
				_stDestroyWidget(widget, (stWidget)shell);
			} else {
				widget->core.destroyPhase = 1;
				element = element->next;
			}
		} else {
			element = element->next;
		}
	}
}

static void handleEvents(stApplicationShellWidget shell)
{
	stTevent *event;
	int type;
	stTfocusCallbackData data;

	makeMouseEvents(shell);
	stwEvent__FlushTimerEvent(&shell->applicationShell.event);
	if (!shell->core.sensitive) {
		_stCore__SetMouseCursorType((stWidget)shell);
		return;
	}
	while ((event = stwEvent__GetNextEvent(&shell->applicationShell.event)) != NULL) {
		type = event->type;
		switch (type) {
		case stEventNone:
			break;
		case stEventFocusIn:
			data.reason = stCR_FOCUS_IN;
			data.widget = (stWidget)event->detail;
			/* NOTE: bug: the callbacks do not get the data, here and in the next case. */
			stwCallbackList__CallThem(((stWidget)event->detail)->core.focusInCallback,
			    (stWidget)event->detail, NULL);
			break;
		case stEventFocusOut:
			stApplicationShell__RemoveTimeOut((stWidget)shell, ((stWidget)event->detail)->core.repeatTimer);
			((stWidget)event->detail)->core.repeatTimer = NULL;
			data.reason = stCR_FOCUS_OUT;
			data.widget = (stWidget)event->detail;
			stwCallbackList__CallThem(((stWidget)event->detail)->core.focusOutCallback,
			    (stWidget)event->detail, NULL);
			break;
		default:
			if (!METHODS(shell).eventProc((stWidget)shell, event,
			        -(shell->core.x + shell->core.borderWidth), -(shell->core.y + shell->core.borderWidth)))
				_stCore__SetMouseCursorType((stWidget)shell);
			break;
		}
	}
}

/* Makes the events for what the mouse did since the last frame. */
static void makeMouseEvents(stApplicationShellWidget shell)
{
	int buttons;

	if (shell->applicationShell.input.dx != 0 || shell->applicationShell.input.dy != 0) {
		shell->applicationShell.mouseX += shell->applicationShell.input.dx;
		shell->applicationShell.mouseY += shell->applicationShell.input.dy;
		if (shell->applicationShell.mouseX < 0)
			shell->applicationShell.mouseX = 0;
		else if (shell->applicationShell.mouseX >= shell->core.width)
			shell->applicationShell.mouseX = shell->core.width - 1;
		if (shell->applicationShell.mouseY < 0)
			shell->applicationShell.mouseY = 0;
		else if (shell->applicationShell.mouseY >= shell->core.height)
			shell->applicationShell.mouseY = shell->core.height - 1;
		stwEvent__AddEvent_MouseMotion(&shell->applicationShell.event, shell->applicationShell.mouseX,
		    shell->applicationShell.mouseY, 0);
	}
	buttons = (shell->applicationShell.mouseButtons ^ shell->applicationShell.input.buttons)
	    & shell->applicationShell.input.buttons;
	if (buttons != 0)
		stwEvent__AddEvent_MouseButtonPress(&shell->applicationShell.event, shell->applicationShell.mouseX,
		    shell->applicationShell.mouseY, 0, buttons);
	buttons = (shell->applicationShell.mouseButtons ^ shell->applicationShell.input.buttons)
	    & shell->applicationShell.mouseButtons;
	if (buttons != 0)
		stwEvent__AddEvent_MouseButtonRelease(&shell->applicationShell.event, shell->applicationShell.mouseX,
		    shell->applicationShell.mouseY, 0, buttons);
	/* NOTE: bug: input.wheel starts from 0 in every frame, so the same rotation twice in a row is lost. */
	if (shell->applicationShell.mouseWheel != shell->applicationShell.input.wheel) {
		stwEvent__AddEvent_MouseWheelRotate(&shell->applicationShell.event, shell->applicationShell.mouseX,
		    shell->applicationShell.mouseY, 0, shell->applicationShell.input.wheel);
		shell->applicationShell.mouseWheel = shell->applicationShell.input.wheel;
	}
	shell->applicationShell.input.wheel = 0;
	shell->applicationShell.input.dy = 0;
	shell->applicationShell.input.dx = 0;
	shell->applicationShell.mouseButtons = shell->applicationShell.input.buttons;
}

static void initDitherPacket(stApplicationShellWidget shell)
{
	stTditherPacket *packet = shell->applicationShell.ditherPacket;

	stllGif__MakeGifPacketHeader_PACKED_AD(&packet->tag, 2);
	stllGs__RegisterAddrAndParameters(&packet->dthe, PS2_GS_DTHE, stllGsP_DTHE, PS2_GS_DTHE_ON, stllGsEnd);
	stllGs__RegisterAddrAndParameters(&packet->dimx, PS2_GS_DIMX, stllGsEnd);
}

static void initDitherPackets(stApplicationShellWidget shell)
{
	initDitherPacket(shell);
	shell->applicationShell.ditherPacket[1] = shell->applicationShell.ditherPacket[0];
}

/* The draw callback of the debug information window. */
static void drawDebugInformation(stWidget widget, long long clientData, void *callData)
{
	stApplicationShellWidget shell = (stApplicationShellWidget)(int)clientData;
	char line[128];
	int y;

	sprintf(line, "Work on %s. %s V-Resolution", "\"REAL\" framework", "\"FULL\"");
	y = DEBUG_LINE_HEIGHT;
	stdDrawChar__DrawString(DEBUG_LINE_X, y, line);
	sprintf(line, "Event: %s(%d, %d)", _stIsThereGrabber((stWidget)shell) ? "[Grabbing] " : "", __ST_DEBUG_EventX,
	    __ST_DEBUG_EventY);
	y += DEBUG_LINE_HEIGHT;
	stdDrawChar__DrawString(DEBUG_LINE_X, y, line);
	if (_stIsThereGrabber((stWidget)shell)) {
		sprintf(line, "    Grabber: %s", shell->applicationShell.grabber->core.instanceName);
		y += DEBUG_LINE_HEIGHT;
		stdDrawChar__DrawString(DEBUG_LINE_X, y, line);
	}
	sprintf(line, "    Event count: %d (PMM=%d, FI=%d, FO=%d)", __ST_DEBUG_EventCount,
	    __ST_DEBUG_EventCount_PseudoMouseMotion, __ST_DEBUG_EventCount_FocusIn, __ST_DEBUG_EventCount_FocusOut);
	y += DEBUG_LINE_HEIGHT;
	stdDrawChar__DrawString(DEBUG_LINE_X, y, line);
	sprintf(line, "    Last event: %s", __ST_DEBUG_EventTypeName);
	y += DEBUG_LINE_HEIGHT;
	stdDrawChar__DrawString(DEBUG_LINE_X, y, line);
	sprintf(line, "    Class: %s", __ST_DEBUG_pClassName);
	y += DEBUG_LINE_HEIGHT;
	stdDrawChar__DrawString(DEBUG_LINE_X, y, line);
	sprintf(line, "    Instance: \"%s\"", __ST_DEBUG_pInstanceName);
	y += DEBUG_LINE_HEIGHT;
	stdDrawChar__DrawString(DEBUG_LINE_X, y, line);
	sprintf(line, "Created widget count (include with parts-W): %d", __ST_DEBUG_CreatedWidgetCount);
	y += DEBUG_LINE_HEIGHT;
	stdDrawChar__DrawString(DEBUG_LINE_X, y, line);
	sprintf(line, "Destroy queueed widget count (include with parts-W): %d", __ST_DEBUG_DestroyQueueedWidgetCount);
	y += DEBUG_LINE_HEIGHT;
	stdDrawChar__DrawString(DEBUG_LINE_X, y, line);
	sprintf(line, "Destroy failed widget count (include with parts-W): %d", __ST_DEBUG_DestroyFailedWidgetCount);
	y += DEBUG_LINE_HEIGHT;
	stdDrawChar__DrawString(DEBUG_LINE_X, y, line);
	sprintf(line, "Drew widget count: %d", drewWidgetCount);
	y += DEBUG_LINE_HEIGHT;
	stdDrawChar__DrawString(DEBUG_LINE_X, y, line);
	sprintf(line, "Called callback count: %d", __ST_DEBUG_CalledCallbackCount);
	y += DEBUG_LINE_HEIGHT;
	stdDrawChar__DrawString(DEBUG_LINE_X, y, line);
	sprintf(line, "No effect stSetValues count: %d", __ST_DEBUG_NoEffectSetValuesCount);
	y += DEBUG_LINE_HEIGHT;
	stdDrawChar__DrawString(DEBUG_LINE_X, y, line);
	__ST_DEBUG_CalledCallbackCount = 0;
}
