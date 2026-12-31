/*
 * stw, the parts ST builds its widgets with: callback lists, events and timers, the grab, the conversion of the
 * resources, the lists of children.
 */

#ifndef STW_H
#define STW_H

#include "st.h"

#ifdef __cplusplus
extern "C" {
#endif

/* stwCallbackList.c */

typedef struct _stwCallbackList stwCallbackList;

struct _stwCallbackList {
	/* 0x00 */ stwCallbackList *next;
	/* 0x08 */ long long clientData;
	/* 0x10 */ stTcallbackProc proc;
	/* 0x14 */ char *resourceName; /* of the callback, for debugging; NULL when set as a resource */
}; /* size = 0x18 */

stwCallbackList *stwCallbackList__new(stwCallbackList *next, stTcallbackProc proc, long long clientData,
    char *resourceName);
void stwCallbackList__ClearAll(stwCallbackList **lists, u_int num);
void stwCallbackList__DeleteAll(stwCallbackList **lists, u_int num);
void stwCallbackList__CallThem(stwCallbackList *list, stWidget widget, void *callData);

/* stwEvent.c */

extern char *stEventTypeName[stNumEvents];

/* A call that waits for its time. */
typedef struct _stwTimer stwTimer;

struct _stwTimer {
	/* 0x00 */ long long time; /* frames that are left */
	/* 0x08 */ int reserved; /* unused, but part of the layout */
	/* 0x0C */ stWidget shell;
	/* 0x10 */ long long clientData;
	/* 0x18 */ stTtimeOutProc proc;
	/* 0x1C */ stwTimer *next;
}; /* size = 0x20 */

#define STW_MAX_EVENTS 100

/* The events of a shell that wait to be handled, and its timers. */
typedef struct {
	/* 0x000 */ stTevent events[STW_MAX_EVENTS];
	/* 0xFA0 */ stwTimer timers; /* head of the list, only next is used */
	/* 0xFC0 */ long long lastTime; /* frame of the last pass on the timers */
	/* 0xFC8 */ int readIndex;
	/* 0xFCC */ int writeIndex;
	/* 0xFD0 */ int numEvents;
	/* 0xFD4 */ int x; /* state of the mouse after the last event */
	/* 0xFD8 */ int y;
	/* 0xFDC */ int z;
	/* 0xFE0 */ int buttons;
	/* 0xFE4 */ int wheel;
} stwEvent; /* size = 0xFE8 */

void stwEvent__Init(stwEvent *queue);
void stwEvent__AddEvent_MouseMotion(stwEvent *queue, int x, int y, int z);
void stwEvent__AddEvent_PseudoMouseMotion(stwEvent *queue);
void stwEvent__AddEvent_MouseButtonPress(stwEvent *queue, int x, int y, int z, int buttons);
void stwEvent__AddEvent_MouseButtonRelease(stwEvent *queue, int x, int y, int z, int buttons);
void stwEvent__AddEvent_MouseWheelRotate(stwEvent *queue, int x, int y, int z, int wheel);
void stwEvent__AddEvent_FocusIn(stwEvent *queue, stWidget widget);
void stwEvent__AddEvent_FocusOut(stwEvent *queue, stWidget widget);
void stwEvent__AddEvent_KeyboardPress(stwEvent *queue, int key, int modifiers);
void stwEvent__AddEvent_KeyboardRelease(stwEvent *queue, int key, int modifiers);
void stwEvent__AddEvent_KeyboardTraversal(stwEvent *queue, int direction);
void stwEvent__AddEvent_SpecialMessage(stwEvent *queue, int message, int param);
stTtimeOutID stwEvent__AddEvent_TimeOut(stwEvent *queue, unsigned long long delay, stWidget shell, long long clientData,
    stTtimeOutProc proc);
void stwEvent__DeleteEvent_TimeOut(stwEvent *queue, stTtimeOutID id);

void stwEvent__FlushTimerEvent(stwEvent *queue);

stTevent *stwEvent__GetNextEvent(stwEvent *queue);

int stwEvent__IsThisMouseEvent(stTevent *event);
int stwEvent__IsThisButtonMotionEvent(stTevent *event);

/* The direction of a stEventKeyboardTraversal. */
enum {
	stTraversalUp,
	stTraversalDown,
	stTraversalLeft,
	stTraversalRight,
	stTraversalNext,
	stTraversalPrevious
};

int stwEvent__IsThisArrowTraversalEvent(stTevent *event);
int stwEvent__IsThisTabTraversalEvent(stTevent *event);
int stwEvent__IsThisSpecialMessageEvent(stTevent *event);
void stwEvent__MakeEvent_MouseButton1Press(stwEvent *queue, stTevent *event, long long time, int x, int y);
void stwEvent__MakeEvent_MouseButton1Release(stwEvent *queue, stTevent *event, long long time, int x, int y);
void stwEvent__MakeEvent_SpecialMessage(stwEvent *queue, stTevent *event, long long time, int message, int param);

/* stwGrab.c: while a widget holds the grab it alone gets the events of the mouse. A part of a widget is not in
 * the tree, so its functions take the owner too. They return 0 when the widget is not in an application shell. */

void _stGrabInit(stWidget widget);
int _stIsThisGrabber(stWidget widget);
int _stIsThisGrabber_forParts(stWidget part, stWidget owner);
int _stIsThereGrabber(stWidget widget);
int _stIsThereGrabber_forParts(stWidget part, stWidget owner);
stWidget _stGetGrabber(stWidget widget);
int _stGrab(stWidget widget);
int _stGrab_forParts(stWidget part, stWidget owner);
int _stUnGrab(stWidget widget);
int _stUnGrab_forParts(stWidget part, stWidget owner);

void _stMakePseudoEvent(stWidget widget);

/* stwResourceConv.c */

/* Copies the value of a resource to its field; value points to a value of its type, in a stTarg or a default. */
typedef void (*stwResourceProc)(void *field, void *value);

typedef struct {
	/* 0x00 */ int id;     /* stN* */
	/* 0x04 */ u_int size; /* of the field; never used */
	/* 0x08 */ stwResourceProc proc;
	/* 0x0C */ u_int offset; /* of the field in the widget */
	/* 0x10 */ void *defaultValue;
} stwResource; /* size = 0x14 */

void stwResourceConv__SortResourceTable(stwResource *resources, int num);
void stwResourceConv__SetDefaultValue(stWidget widget, stwResource *resources, int num);
stwCallbackList **stwResourceConv__GetCallbackListResource(int id, stWidget widget, stwResource *resources, int num);
void stwResourceConv__Store(stWidget widget, stwResource *resources, int num, stTarg *args, int numArgs);
char *stwResourceConv__GetResourceNameString(int id);
void stwResourceConv__Dump(stWidget widget, stwResource *resources, int num);

/* The types of the resources. The value of a color is a pointer to it. */
void stwResourceConv__F_bool(void *field, void *value);
void stwResourceConv__F_ivalue(void *field, void *value);
void stwResourceConv__F_uivalue(void *field, void *value);
void stwResourceConv__F_cvalue(void *field, void *value);
void stwResourceConv__F_pvalue(void *field, void *value); /* pixels, stored in 1/16 pixel */
void stwResourceConv__F_pvalue16(void *field, void *value);
void stwResourceConv__F_lvalue(void *field, void *value);
void stwResourceConv__F_ulvalue(void *field, void *value);
void stwResourceConv__F_switch(void *field, void *value);
void stwResourceConv__F_color1(void *field, void *value);
void stwResourceConv__F_color4(void *field, void *value);
void stwResourceConv__F_string_p(void *field, void *value);
void stwResourceConv__F_widget(void *field, void *value);
void stwResourceConv__F_proc(void *field, void *value);
void stwResourceConv__F_callback(void *field, void *value);
void stwResourceConv__F_pointer(void *field, void *value);
void stwResourceConv__F_float(void *field, void *value);

/* A row of a resource table. type is the end of the name of a function above, record the widget record; the default
 * of a color is the address of a pointer to it. */
#define STW_RESOURCE(id, type, record, field, defaultValue) \
	STW_RESOURCE_SIZE(id, type, sizeof(((record *)0)->field), record, field, defaultValue)

/* The same, with a size that is not the one of the field. */
#define STW_RESOURCE_SIZE(id, type, size, record, field, defaultValue) \
	{ \
		id, size, stwResourceConv__F_##type, (u_int) & ((record *)0)->field, (void *)(defaultValue) \
	}

/* stwWidgetElement.c */

/* An element of the list of children of a composite widget: a ring whose head is in the widget. The last child is
 * drawn last, on top of the others. */
typedef struct _stwWidgetElement stwWidgetElement;

struct _stwWidgetElement {
	/* 0x00 */ int isWidget; /* 0 in the head */
	/* 0x04 */ int pad_04; /* unused, but part of the layout */
	/* 0x08 */ stwWidgetElement *next;
	/* 0x0C */ stwWidgetElement *prev;
	/* 0x10 */ stWidget widget;
}; /* size = 0x14 */

void stwWidgetElement__Init(stwWidgetElement *head);

stwWidgetElement *stwWidgetElement__new(stWidget widget, stwWidgetElement *next);
void stwWidgetElement__delete(stwWidgetElement *element);
void stwWidgetElement__move_to_tail(stwWidgetElement *head, stwWidgetElement *element);
void stwWidgetElement__move_to_head(stwWidgetElement *head, stwWidgetElement *element);

#ifdef __cplusplus
}
#endif

#endif
