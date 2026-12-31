/*
 * The event queue of a shell and its timers.
 */

#include "stP.h"

char *stEventTypeName[stNumEvents] = {
	"no event",
	"MouseMotion",
	"MouseButton1Motion",
	"MouseButton2Motion",
	"MouseButton3Motion",
	"MouseButton1Press",
	"MouseButton2Press",
	"MouseButton3Press",
	"MouseButton1Release",
	"MouseButton2Release",
	"MouseButton3Release",
	"MouseWheelRotate",
	"KeyboardPress",
	"KeyboardRelease",
	"FocusIn",
	"FocusOut",
	"TimeOut",
	"KeyboardTraversal",
	"SpecialMessag",
};

static stTevent *stwEvent__AddEvent(stwEvent *queue, int type);
static stwTimer *stwTimer__new(stwTimer *next, long long time, stWidget shell, long long clientData,
    stTtimeOutProc proc);
static void stwTimer__delete(stwTimer *this);

/* Remembers the position of the pointer, in the queue and in the event. */
#define SET_POSITION(queue, event, x_, y_, z_) \
	{ \
		(event)->x = (queue)->x = (x_); \
		(event)->y = (queue)->y = (y_); \
		(event)->z = (queue)->z = (z_); \
	}

void stwEvent__Init(stwEvent *queue)
{
	queue->lastTime = 0;
	queue->numEvents = 0;
	queue->writeIndex = 0;
	queue->readIndex = 0;
	queue->timers.next = NULL;
	queue->x = 0;
	queue->y = 0;
	queue->z = 0;
	queue->buttons = 0;
	queue->wheel = 0;
}

void stwEvent__AddEvent_MouseMotion(stwEvent *queue, int x, int y, int z)
{
	stTevent *event;

	if (queue->buttons == 0) {
		event = stwEvent__AddEvent(queue, stEventMouseMotion);
		if (event == NULL)
			return;
		SET_POSITION(queue, event, x, y, z);
	} else {
		if (queue->buttons & ST_BUTTON1) {
			event = stwEvent__AddEvent(queue, stEventMouseButton1Motion);
			if (event == NULL)
				return;
			SET_POSITION(queue, event, x, y, z);
		}
		if (queue->buttons & ST_BUTTON2) {
			event = stwEvent__AddEvent(queue, stEventMouseButton2Motion);
			if (event == NULL)
				return;
			SET_POSITION(queue, event, x, y, z);
		}
		if (queue->buttons & ST_BUTTON3) {
			event = stwEvent__AddEvent(queue, stEventMouseButton3Motion);
			if (event == NULL)
				return;
			SET_POSITION(queue, event, x, y, z);
		}
	}
}

/* A motion to where the pointer already is. */
void stwEvent__AddEvent_PseudoMouseMotion(stwEvent *queue)
{
	stTevent *event = stwEvent__AddEvent(queue, stEventMouseMotion);

	if (event == NULL)
		return;
	__ST_DEBUG_EventCount_PseudoMouseMotion++;
	event->pseudo = 1;
	event->x = queue->x;
	event->y = queue->y;
	event->z = queue->z;
}

void stwEvent__AddEvent_MouseButtonPress(stwEvent *queue, int x, int y, int z, int buttons)
{
	stTevent *event = NULL;

	if (buttons & ST_BUTTON1) {
		event = stwEvent__AddEvent(queue, stEventMouseButton1Press);
		if (event == NULL)
			return;
	}
	if (buttons & ST_BUTTON2) {
		event = stwEvent__AddEvent(queue, stEventMouseButton2Press);
		if (event == NULL)
			return;
	}
	if (buttons & ST_BUTTON3) {
		event = stwEvent__AddEvent(queue, stEventMouseButton3Press);
		if (event == NULL)
			return;
	}
	if (event == NULL)
		return;
	/* NOTE: bug: of the buttons pressed together only the last one gets a position. */
	SET_POSITION(queue, event, x, y, z);
	event->detail = buttons;
	queue->buttons |= buttons;
}

void stwEvent__AddEvent_MouseButtonRelease(stwEvent *queue, int x, int y, int z, int buttons)
{
	stTevent *event = NULL;

	if (buttons & ST_BUTTON1) {
		event = stwEvent__AddEvent(queue, stEventMouseButton1Release);
		if (event == NULL)
			return;
	}
	if (buttons & ST_BUTTON2) {
		event = stwEvent__AddEvent(queue, stEventMouseButton2Release);
		if (event == NULL)
			return;
	}
	if (buttons & ST_BUTTON3) {
		event = stwEvent__AddEvent(queue, stEventMouseButton3Release);
		if (event == NULL)
			return;
	}
	if (event == NULL)
		return;
	/* NOTE: bug: of the buttons released together only the last one gets a position. */
	SET_POSITION(queue, event, x, y, z);
	event->detail = buttons;
	queue->buttons &= ~buttons;
}

void stwEvent__AddEvent_MouseWheelRotate(stwEvent *queue, int x, int y, int z, int wheel)
{
	stTevent *event = stwEvent__AddEvent(queue, stEventMouseWheelRotate);

	if (event == NULL)
		return;
	SET_POSITION(queue, event, x, y, z);
	event->detail = queue->wheel = wheel;
}

void stwEvent__AddEvent_FocusIn(stwEvent *queue, stWidget widget)
{
	stTevent *event = stwEvent__AddEvent(queue, stEventFocusIn);

	if (event == NULL)
		return;
	__ST_DEBUG_EventCount_FocusIn++;
	event->pseudo = 1;
	event->x = queue->x;
	event->y = queue->y;
	event->z = queue->z;
	event->detail = (int)widget;
}

void stwEvent__AddEvent_FocusOut(stwEvent *queue, stWidget widget)
{
	stTevent *event = stwEvent__AddEvent(queue, stEventFocusOut);

	if (event == NULL)
		return;
	__ST_DEBUG_EventCount_FocusOut++;
	event->pseudo = 1;
	event->x = queue->x;
	event->y = queue->y;
	event->z = queue->z;
	event->detail = (int)widget;
}

void stwEvent__AddEvent_KeyboardPress(stwEvent *queue, int key, int modifiers)
{
	stTevent *event = stwEvent__AddEvent(queue, stEventKeyboardPress);

	if (event == NULL)
		return;
	event->x = key;
	event->y = modifiers;
}

void stwEvent__AddEvent_KeyboardRelease(stwEvent *queue, int key, int modifiers)
{
	stTevent *event = stwEvent__AddEvent(queue, stEventKeyboardRelease);

	if (event == NULL)
		return;
	event->x = key;
	event->y = modifiers;
}

void stwEvent__AddEvent_KeyboardTraversal(stwEvent *queue, int direction)
{
	stTevent *event = stwEvent__AddEvent(queue, stEventKeyboardTraversal);

	if (event == NULL)
		return;
	event->x = direction;
}

void stwEvent__AddEvent_SpecialMessage(stwEvent *queue, int message, int param)
{
	stTevent *event = stwEvent__AddEvent(queue, stEventSpecialMessage);

	if (event == NULL)
		return;
	event->x = message;
	event->y = param;
}

stTtimeOutID stwEvent__AddEvent_TimeOut(stwEvent *queue, unsigned long long delay, stWidget shell, long long clientData,
    stTtimeOutProc proc)
{
	stwTimer *last = &queue->timers;
	unsigned long long elapsed = stllFrameCount - queue->lastTime;

	if (delay <= elapsed)
		delay = elapsed + 1;
	while (last->next != NULL)
		last = last->next;
	return last->next = stwTimer__new(last->next, delay, shell, clientData, proc);
}

void stwEvent__DeleteEvent_TimeOut(stwEvent *queue, stTtimeOutID id)
{
	stwTimer *timer = queue->timers.next;
	stwTimer *prev = &queue->timers;

	if (id == NULL)
		return;
	while (timer != NULL) {
		if (timer == id) {
			stwTimer *next = timer->next;

			prev->next = next;
			stwTimer__delete(timer);
			timer = next;
		} else {
			prev = timer;
			timer = timer->next;
		}
	}
}

/* Calls and deletes the timers whose time has come. */
void stwEvent__FlushTimerEvent(stwEvent *queue)
{
	stwTimer *timer;
	stwTimer *prev;

	if (stllFrameCount == queue->lastTime)
		return;
	timer = queue->timers.next;
	prev = &queue->timers;
	while (timer != NULL) {
		timer->time -= stllFrameCount - queue->lastTime;
		if (timer->time <= 0) {
			stwTimer expired;
			stwTimer *next;

			expired.shell = timer->shell;
			expired.proc = timer->proc;
			expired.clientData = timer->clientData;
			next = timer->next;
			prev->next = next;
			stwTimer__delete(timer);
			expired.proc(expired.shell, expired.clientData, NULL);
			timer = next;
		} else {
			prev = timer;
			timer = timer->next;
		}
	}
	queue->lastTime = stllFrameCount;
}

/* Takes an event out of the queue, NULL when it is empty. The event is valid until its place is used again. */
stTevent *stwEvent__GetNextEvent(stwEvent *queue)
{
	stTevent *event;

	if (queue->numEvents == 0)
		return NULL;
	queue->numEvents--;
	event = &queue->events[queue->readIndex];
	queue->readIndex = (queue->readIndex + 1) % STW_MAX_EVENTS;
	return event;
}

int stwEvent__IsThisMouseEvent(stTevent *event)
{
	switch (event->type) {
	case stEventMouseMotion:
	case stEventMouseButton1Motion:
	case stEventMouseButton2Motion:
	case stEventMouseButton3Motion:
	case stEventMouseButton1Press:
	case stEventMouseButton2Press:
	case stEventMouseButton3Press:
	case stEventMouseButton1Release:
	case stEventMouseButton2Release:
	case stEventMouseButton3Release:
	case stEventMouseWheelRotate:
	case stEventFocusIn:
	case stEventFocusOut:
		return 1;
	}
	return 0;
}

int stwEvent__IsThisButtonMotionEvent(stTevent *event)
{
	switch (event->type) {
	case stEventMouseButton1Motion:
	case stEventMouseButton2Motion:
	case stEventMouseButton3Motion:
		return 1;
	}
	return 0;
}

int stwEvent__IsThisArrowTraversalEvent(stTevent *event)
{
	if (event->type != stEventKeyboardTraversal)
		return 0;
	switch (event->x) {
	case stTraversalUp:
	case stTraversalDown:
	case stTraversalLeft:
	case stTraversalRight:
		return 1;
	}
	return 0;
}

int stwEvent__IsThisTabTraversalEvent(stTevent *event)
{
	if (event->type != stEventKeyboardTraversal)
		return 0;
	switch (event->x) {
	case stTraversalNext:
	case stTraversalPrevious:
		return 1;
	}
	return 0;
}

int stwEvent__IsThisSpecialMessageEvent(stTevent *event)
{
	return event->type == stEventSpecialMessage;
}

void stwEvent__MakeEvent_MouseButton1Press(stwEvent *queue, stTevent *event, long long time, int x, int y)
{
	event->type = stEventMouseButton1Press;
	event->time = time;
	event->x = x;
	event->y = y;
	event->z = 0;
	event->detail = ST_BUTTON1;
}

void stwEvent__MakeEvent_MouseButton1Release(stwEvent *queue, stTevent *event, long long time, int x, int y)
{
	event->type = stEventMouseButton1Release;
	event->time = time;
	event->x = x;
	event->y = y;
	event->z = 0;
	event->detail = ST_BUTTON1;
}

void stwEvent__MakeEvent_SpecialMessage(stwEvent *queue, stTevent *event, long long time, int message, int param)
{
	event->type = stEventSpecialMessage;
	event->time = time;
	event->x = message;
	event->y = param;
}

static stwTimer *stwTimer__new(stwTimer *next, long long time, stWidget shell, long long clientData,
    stTtimeOutProc proc)
{
	stwTimer *this = STD_MALLOC(sizeof(stwTimer));

	if (this == NULL) {
		printf("stwEvent: CAN NOT ALLOC MEMORY!\n");
		return NULL;
	}
	this->next = next;
	this->time = time;
	this->reserved = 0;
	this->shell = shell;
	this->clientData = clientData;
	this->proc = proc;
	__ST_DEBUG_EventCount++;
	return this;
}

static void stwTimer__delete(stwTimer *this)
{
	if (this != NULL)
		_stdFree(this);
}

/* Adds an event with the time and the type; NULL when the queue is full. */
static stTevent *stwEvent__AddEvent(stwEvent *queue, int type)
{
	stTevent *event;

	if (queue->numEvents >= STW_MAX_EVENTS) {
		printf("Event queue full. Lost \"%s\" event.\n", stEventTypeName[type]);
		return NULL;
	}
	event = &queue->events[queue->writeIndex];
	event->type = type;
	event->time = stllFrameCount;
	event->pseudo = 0;
	queue->numEvents++;
	queue->writeIndex = (queue->writeIndex + 1) % STW_MAX_EVENTS;
	__ST_DEBUG_EventCount++;
	return event;
}
