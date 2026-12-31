/*
 * ST, a widget toolkit after the model of Xt and Motif: what a program that uses the widgets needs.
 * Coordinates and sizes are in 1/16 pixel where a name ends in 16, in pixels elsewhere.
 */

#ifndef ST_H
#define ST_H

#include <sys/types.h>
#include "stColor.h"
#include "stResource.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct _stWidgetRec *stWidget;
typedef struct _stClassRec *stWidgetClass;

/* A resource and its value: an integer, or a pointer to a string, a color, a function. */
typedef struct {
	/* 0x00 */ int id; /* stN* */
	/* 0x08 */ long long value;
} stTarg; /* size = 0x10 */

/* Appends a resource to a list. */
#define stSetArg(args, n, resource, v) \
	{ \
		(args)[n].id = (resource); \
		(args)[n].value = (long long)(v); \
		(n)++; \
	}

#define ST_MAX_ARGS 64 /* enough for any widget */

/* The type of an event. */
enum {
	stEventNone,
	stEventMouseMotion,
	stEventMouseButton1Motion,
	stEventMouseButton2Motion,
	stEventMouseButton3Motion,
	stEventMouseButton1Press,
	stEventMouseButton2Press,
	stEventMouseButton3Press,
	stEventMouseButton1Release,
	stEventMouseButton2Release,
	stEventMouseButton3Release,
	stEventMouseWheelRotate,
	stEventKeyboardPress,
	stEventKeyboardRelease,
	stEventFocusIn,
	stEventFocusOut,
	stEventTimeOut,
	stEventKeyboardTraversal,
	stEventSpecialMessage,
	stNumEvents
};

/* The bit of an event in stNeventMask. */
#define ST_EVENT_MASK(type) (1 << ((type) - 1))
#define ST_EVENT_MASK_ALL ((1 << (stNumEvents - 1)) - 1)

/* The bits of the mouse buttons. */
#define ST_BUTTON1 1
#define ST_BUTTON2 2
#define ST_BUTTON3 4

typedef struct {
	/* 0x00 */ u_short type;
	/* 0x08 */ long long time; /* frame counter */
	/* 0x10 */ int pseudo;     /* 1: made by the toolkit, not by a device */
	/* 0x14 */ int x; /* of the pointer; for the keyboard, traversal and message events the two arguments */
	/* 0x18 */ int y;
	/* 0x1C */ int z;
	/* 0x20 */ int detail; /* buttons (ST_BUTTON*), rotation of the wheel, or the widget of a focus event */
} stTevent; /* size = 0x28 */

/* Why a callback is called. */
enum {
	stCR_CREATE = 0,
	stCR_DESTROY = 1,
	stCR_DRAW = 2,
	stCR_NO_DRAW = 3,
	stCR_DRAW_MOUSE_CURSOR = 4,
	stCR_CHANGE_MOUSE_CURSOR = 5,
	stCR_MOUSE_POINTER_MOTION = 6,
	stCR_MOUSE_BUTTON_MOTION = 7,
	stCR_MOUSE_BUTTON_PRESS = 8,
	stCR_REPEAT = 9,
	stCR_MOUSE_BUTTON_RELEASE = 10,
	stCR_MOUSE_WHEEL_ROTATE = 11,
	stCR_SELECT = 12,
	stCR_FOCUS_IN = 14,
	stCR_FOCUS_OUT = 15,
	stCR_GRAB = 16,
	stCR_UNGRAB = 17,
	stCR_DRAW_CHILDREN = 24
};

/* What a callback receives; the first field of the longer ones too. */
typedef struct {
	/* 0x00 */ int reason; /* stCR_* */
} stTanyCallbackData; /* size = 0x4 */

/* stNmousePointerMotionCallback, stNselectCallback of a repeat, stNdrawMouseCursorCallback. */
typedef struct {
	/* 0x00 */ int reason;
	/* 0x04 */ int x;
	/* 0x08 */ int y;
} stTpointerCallbackData; /* size = 0xC */

/* stNmouseButton*Callback. */
typedef struct {
	/* 0x00 */ int reason;
	/* 0x04 */ int x;
	/* 0x08 */ int y;
	/* 0x0C */ int button; /* 1 to 3 */
} stTbuttonCallbackData; /* size = 0x10 */

/* stNmouseWheelRotateCallback. */
typedef struct {
	/* 0x00 */ int reason;
	/* 0x04 */ int x;
	/* 0x08 */ int y;
	/* 0x0C */ int rotation;
} stTwheelCallbackData; /* size = 0x10 */

/* stNfocusInCallback, stNfocusOutCallback. */
typedef struct {
	/* 0x00 */ int reason;
	/* 0x04 */ stWidget widget;
} stTfocusCallbackData; /* size = 0x8 */

/* stNchangeMouseCursorCallback. */
typedef struct {
	/* 0x00 */ int reason;
	/* 0x04 */ int type;
} stTmouseCursorCallbackData; /* size = 0x8 */

typedef void (*stTcallbackProc)(stWidget widget, long long clientData, void *callData);
typedef void (*stTtimeOutProc)(stWidget shell, long long clientData, void *callData);
typedef struct _stwTimer *stTtimeOutID;

/* stNuserDrawProc. */
typedef void (*stTuserDrawProc)(stWidget widget, int x, int y, void *userDataList, int numUserDataList, int zero);

/* What the mouse did since the last frame. */
typedef struct {
	/* 0x00 */ int dx;
	/* 0x04 */ int dy;
	/* 0x08 */ int wheel;
	/* 0x0C */ int buttons; /* ST_BUTTON*, the ones that are down */
} stTmouseInput; /* size = 0x10 */

/* How stResetMetaFader starts to change the transparency of a widget. */
enum {
	stMetaFaderNone = 0,
	stMetaFaderFadeIn = 1,
	stMetaFaderFadeOut = 2,
	stMetaFaderFadeOutAndHide = 3
};

/* st.c */
int stIsSubclass(stWidget widget, stWidgetClass widgetClass);
stWidget stSendToTop(stWidget widget);
stWidget stSendToBottom(stWidget widget);
stWidget stSendToFront(stWidget widget, stWidget sibling);
stWidget stSendToBack(stWidget widget, stWidget sibling);
void stDestroyWidget(stWidget widget);

/* stCore.c */
stWidget stCreateCore(stWidget parent, const char *name, stTarg *args, int numArgs);
void stDraw(stWidget widget);
void stNoDraw(stWidget widget);
int stSetValues(stWidget widget, stTarg *args, int numArgs);
int stGetValues(stWidget widget, stTarg *args, int numArgs);
int stAddCallback(stWidget widget, int id, stTcallbackProc proc, long long clientData);
void stSetPosition(stWidget widget, int x, int y);
void stSetPosition16(stWidget widget, int x16, int y16);
void stGetPosition(stWidget widget, int *x, int *y);
void stGetPosition16(stWidget widget, int *x16, int *y16);
void stSetSize(stWidget widget, int width, int height);
void stSetSize16(stWidget widget, int width16, int height16);
void stGetSize(stWidget widget, int *width, int *height);
void stGetSize16(stWidget widget, int *width16, int *height16);
void stSetOffset(stWidget widget, int x, int y);
void stSetOffset16(stWidget widget, int x16, int y16);
void stGetOffset(stWidget widget, int *x, int *y);
void stGetOffset16(stWidget widget, int *x16, int *y16);
void stGetAbsolutePosition(stWidget widget, int *x, int *y);
void stGetAbsolutePosition16(stWidget widget, int *x16, int *y16);
void stGetOuterSize(stWidget widget, int *width, int *height);
void stGetOuterSize16(stWidget widget, int *width16, int *height16);
void stSetBorderWidth(stWidget widget, int width);
void stSetBorderWidth16(stWidget widget, int width16);
void stGetBorderWidth(stWidget widget, int *width);
void stGetBorderWidth16(stWidget widget, int *width16);
void stSetBackgroundColor(stWidget widget, stTcolor4 *color);
void stGetBackgroundColor(stWidget widget, stTcolor4 *color);
void stSetBorderColor(stWidget widget, stTcolor1 *color);
void stGetBorderColor(stWidget widget, stTcolor1 *color);
void stShow(stWidget widget);
void stHide(stWidget widget);
stWidget stGetAncestor(stWidget widget);
stWidget stGetParent(stWidget widget);
int stIsInside(stWidget widget, int offsetX16, int offsetY16, int x16, int y16);
void stSetMetaAlphaValue(stWidget widget, int alpha);
void stGetMetaAlphaValue(stWidget widget, int *alpha);
void stResetMetaFader(stWidget widget, int mode);
void stStartConvenienceAnimation(stWidget widget);
void stStopConvenienceAnimation(stWidget widget);
void stSetUserDataList(stWidget widget, int num, void *list);
void stGetUserDataList(stWidget widget, int *num, void **list);
char *stGetInstanceName(stWidget widget);
char *stGetClassName(stWidget widget);
stWidget stDumpResources(stWidget widget);
void stSetDebug(stWidget widget, int debug);
int stGetDebug(stWidget widget);

/* stApplicationShell.c */
stWidget stCreateApplicationShell(stWidget parent, const char *name, stTarg *args, int numArgs);
stWidget stApplicationShell__GetDebugInformationWindow(stWidget shell);
void stApplicationShell__InputMouse(stWidget shell, stTmouseInput *input);
stTtimeOutID stApplicationShell__AddTimeOut(stWidget shell, unsigned long long delay, long long clientData,
    stTtimeOutProc proc);
void stApplicationShell__RemoveTimeOut(stWidget shell, stTtimeOutID id);
int stApplicationShell__IsThereDestroy(stWidget shell);
void stApplicationShell__DestroyTopLevelShell(stWidget widget);
void stApplicationShell__GetMouseCursorPosition(stWidget shell, stTpointerCallbackData *data);
void stApplicationShell__GetMouseCursorPosition16(stWidget widget, stTpointerCallbackData *data);
int stApplicationShell__SetDitherMatrix(stWidget widget, unsigned long long matrix);
int stApplicationShell__EnableDitherControl(stWidget widget, int enable);

/* stComposite.c, stDecoration.c, stShell.c, stPrimitive.c */
stWidget stCreateComposite(stWidget parent, const char *name, stTarg *args, int numArgs);
void stComposite__GetScrollPosition16(stWidget widget, int *x16, int *y16);
int stComposite__GetNumChildren(stWidget composite);
stWidget stCreateDecoration(stWidget parent, const char *name, stTarg *args, int numArgs);
stWidget stCreateShell(stWidget parent, const char *name, stTarg *args, int numArgs);
stWidget stCreatePrimitive(stWidget parent, const char *name, stTarg *args, int numArgs);

/* The other widgets, each in the file of its name. */
stWidget stCreateLabel(stWidget parent, const char *name, stTarg *args, int numArgs);
int stLabel__IsThereOmission(stWidget widget);
void stLabel__SetString(stWidget widget, char *string);
stWidget stCreateManager(stWidget parent, const char *name, stTarg *args, int numArgs);
stWidget stCreateToggleButton(stWidget parent, const char *name, stTarg *args, int numArgs);
stWidget stCreateYasButton(stWidget parent, const char *name, stTarg *args, int numArgs);
int stYasButton__IsThereOmission(stWidget button);
stWidget stCreateYasDecoration(stWidget parent, const char *name, stTarg *args, int numArgs);
stWidget stCreateYasPane(stWidget parent, const char *name, stTarg *args, int numArgs);
stWidget stCreateYasSimpleLine(stWidget parent, const char *name, stTarg *args, int numArgs);
stWidget stCreateWindowManager(stWidget parent, const char *name, stTarg *args, int numArgs);

#ifdef __cplusplus
}
#endif

#endif
