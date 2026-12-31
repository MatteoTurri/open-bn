/*
 * libkernl 2430: the calls on the alarms, which InitAlarm copies into the kernel.
 * The alarms are sorted by the count of timer 3 at which they go off; the compare
 * interrupt is set for the first and serves all those of the same count.
 */

#include <stddef.h>
#include <eekernel.h>
#include <eeregs.h>
#include <kseg.h>
#include "../libkernl_internal.h"

/* The values of T3_MODE: all count the H-blanks. */
#define T3_MODE_STOP    (T_MODE_CLKS_M | T_MODE_CUE_M)      /* compare interrupt off */
#define T3_MODE_DONE    (T3_MODE_STOP | T_MODE_EQUF_M)      /* the same, equal flag cleared */
#define T3_MODE_RUN     (T3_MODE_DONE | T_MODE_CMPE_M)      /* compare interrupt on, equal flag cleared */

#define T3_PERIOD   0x10000
#define MAX_ALARMS  64

typedef void (*AlarmHandlerFunc)(int id, u_short count, void *arg);

struct alarm {
	u_short target;     /* the count at which it goes off */
	u_short start;      /* the count when it was set */
	int id;
	AlarmHandlerFunc handler;
	void *arg;
	u_int gp;           /* the $gp of the caller of SetAlarm(), for the handler */
};

void AlarmHandler(void);
void CallHandler(void *entry, AlarmHandlerFunc handler, int id, u_short target, void *arg);
void ReturnFromHandler(void);

static int AlarmCount = 0;
static u_long AlarmStatus = 0;  /* one bit for each id in use */
static struct alarm Alarms[MAX_ALARMS];

static struct syscall_ent Entries[] = {
	{ ALARM_SET, SetAlarm },
	{ ALARM_ISET, SetAlarm },
	{ ALARM_RELEASE, ReleaseAlarm },
	{ ALARM_IRELEASE, ReleaseAlarm },
	{ ALARM_INTERRUPT, AlarmHandler },
	{ ALARM_RETURN, ReturnFromHandler },
};

static int CountFrom(int start, int count);
static int InsertAlarm(int now, int target);
static int _SetAlarm(u_short time, AlarmHandlerFunc handler, void *arg);
static void SetCompare(u_int target);

/* Takes the lowest free id, or returns -1. */
static inline int NewId(void)
{
	int i;

	for (i = 0; i < MAX_ALARMS; i++) {
		if (((AlarmStatus >> i) & 1) == 0) {
			AlarmStatus |= (u_long)1 << i;
			return i;
		}
	}
	return -1;
}

/* Returns the function of an entry of the table of the system calls. */
void *GetEntryAddress(int num)
{
	u_int i;

	for (i = 0; i < sizeof(Entries) / sizeof(Entries[0]); i++) {
		if (num == Entries[i].num) {
			return Entries[i].func;
		}
	}
	return NULL;
}

/* Returns a count of timer 3 after start, beyond T3_PERIOD if the timer wraps in between. */
static int CountFrom(int start, int count)
{
	if (count < start) {
		return count | T3_PERIOD;
	}
	return count;
}

/*
 * Makes room in the list for an alarm going off at target, set at count now,
 * and returns its place.
 */
static int InsertAlarm(int now, int target)
{
	int pos;
	int i;

	for (pos = 0; pos < AlarmCount; pos++) {
		if (target < CountFrom(now, Alarms[pos].target)) {
			for (i = AlarmCount - 1; i >= pos; i--) {
				Alarms[i + 1] = Alarms[i];
			}
			break;
		}
	}
	return pos;
}

static int _SetAlarm(u_short time, AlarmHandlerFunc handler, void *arg)
{
	u_int gp;
	u_int now;
	u_int target = time;
	int id;
	int pos;

	now = KSEG1_REG(T3_COUNT);
	target += now;
	if (AlarmCount >= MAX_ALARMS) {
		return -1;
	}
	id = NewId();
	if (id < 0) {
		return id;
	}
	__asm__ volatile("move %0, $gp" : "=r"(gp));
	pos = InsertAlarm(now, target);
	Alarms[pos].target = target;
	Alarms[pos].start = now;
	Alarms[pos].id = id;
	Alarms[pos].handler = handler;
	Alarms[pos].arg = arg;
	Alarms[pos].gp = gp;
	AlarmCount++;
	SetCompare(Alarms[0].target);
	return Alarms[pos].id;
}

/*
 * Takes an alarm out of the list and returns the count of timer 3 since it
 * was set, or -1 if there is none with that id or it is going off.
 */
int ReleaseAlarm(int id)
{
	int ret;
	int i;
	int j;
	u_short start;

	ret = -1;
	if (AlarmCount > 0) {     /* redundant as written */
		for (i = 0; i < AlarmCount; i++) {
			if (id == Alarms[i].id) {
				/* The alarm is going off: the interrupt is pending. */
				if (Alarms[i].target == KSEG1_REG(T3_COMP) && (*INTC_STAT & (1 << INTC_TIM3))) {
					return -1;
				}
				start = Alarms[i].start;
				for (j = i; j < AlarmCount - 1; j++) {
					Alarms[j] = Alarms[j + 1];
				}
				AlarmCount--;
				AlarmStatus &= ~((u_long)1 << id);
				if (i == 0) {
					SetCompare(Alarms[0].target);
				}
				if (AlarmCount == 0) {
					KSEG1_REG(T3_MODE) = T3_MODE_STOP;
				}
				ret = CountFrom(start, KSEG1_REG(T3_COUNT)) - start;
				break;
			}
		}
	}
	__asm__ volatile("sync");
	return ret;
}

/* Has the handler called after time H-blanks; returns the id of the alarm, or -1. */
int SetAlarm(u_short time, AlarmHandlerFunc handler, void *arg)
{
	int ret;

	ret = _SetAlarm(time, handler, arg);
	__asm__ volatile("sync");
	return ret;
}

static void SetCompare(u_int target)
{
	KSEG1_REG(T3_COMP) = target;
	__asm__ volatile("sync");
	KSEG1_REG(T3_MODE) = T3_MODE_RUN;
}

/* The handler of the interrupt: runs those of the alarms of the first count, in user mode. */
void AlarmHandler(void)
{
	struct alarm alarm;
	u_int gp;
	int i;

	/* Sets the interrupt for the next count before going to user mode. */
	for (i = 0; i < AlarmCount; i++) {
		if (Alarms[0].target != Alarms[i].target) {
			SetCompare(Alarms[i].target);
			break;
		}
	}
	do {
		alarm = Alarms[0];
		AlarmCount--;
		for (i = 0; i < AlarmCount; i++) {
			Alarms[i] = Alarms[i + 1];
		}
		__asm__ volatile("move %0, $gp; move $gp, %1" : "=&r"(gp) : "r"(alarm.gp));
		AlarmStatus &= ~((u_long)1 << alarm.id);
		CallHandler((void *)EENULL_ADDR, alarm.handler, alarm.id, alarm.target, alarm.arg);
		__asm__ volatile("move $gp, %0" : : "r"(gp));
	} while (AlarmCount > 0 && alarm.target == Alarms[0].target);
	if (AlarmCount > 0) {
		SetCompare(Alarms[0].target);
	} else {
		KSEG1_REG(T3_MODE) = T3_MODE_DONE;
	}
	ExitHandler();
}
