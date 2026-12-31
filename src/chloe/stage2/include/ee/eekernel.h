/* EE kernel calls and libkernl services. */

#ifndef SCE_EEKERNEL_H
#define SCE_EEKERNEL_H

#include <eetypes.h>

#define MAX_THREADS     256
#define MAX_PRIORITY    128

/* FlushCache() */
#define WRITEBACK_DCACHE    0
#define INVALIDATE_DCACHE   1
#define INVALIDATE_ICACHE   2
#define INVALIDATE_CACHE    3

struct SemaParam {
	int currentCount;
	int maxCount;
	int initCount;
	int numWaitThreads;
	u_int attr;
	u_int option;
};

struct ThreadParam {
	int status;
	void (*entry)(void *);
	void *stack;
	int stackSize;
	void *gpReg;
	int initPriority;
	int currentPriority;
	u_int attr;
	u_int option;
	int waitType;
	int waitId;
	int wakeupCount;
};

/* GetOsdConfigParam(): the settings kept by the OSD */
typedef struct {
	u_int spdifMode : 1;
	u_int screenType : 2;
	u_int videoOutput : 1;
	u_int japLanguage : 1;
	u_int ps1drvConfig : 8;
	u_int version : 3;            /* 0: an early console, only the fields above */
	u_int language : 5;
	int timezoneOffset : 11;      /* minutes from GMT */
} sceOsdConfigParam;

typedef struct {
	u_int data;
	u_int addr;
	u_int size;
	u_int mode;
} sceSifDmaData;

/* the causes of INTC: bits of INTC_STAT and INTC_MASK */
#define INTC_GS         0
#define INTC_SBUS       1
#define INTC_VBLANK_S   2
#define INTC_VBLANK_E   3
#define INTC_VIF0       4
#define INTC_VIF1       5
#define INTC_VU0        6
#define INTC_VU1        7
#define INTC_IPU        8
#define INTC_TIM0       9
#define INTC_TIM1       10
#define INTC_TIM2       11
#define INTC_TIM3       12
#define INTC_SFIFO      13
#define INTC_VU0WD      14

/* Leaves an interrupt handler: the handlers run with interrupts disabled. */
#define ExitHandler()   __asm__ volatile("sync.l; ei")

void Exit(int status);
int GetMemorySize(void);
void SetOsdConfigParam(sceOsdConfigParam *config);
void GetOsdConfigParam(sceOsdConfigParam *config);
int GetOsdConfigParam2(void *config, int size, int offset);
void SetGsCrt(short interlace, short omode, short ffmode);
int AddIntcHandler(int cause, int (*handler)(int), int next);
int RemoveIntcHandler(int cause, int hid);
int EnableIntc(int cause);
int DisableIntc(int cause);
int _EnableIntc(int cause);
int _DisableIntc(int cause);
int _iEnableIntc(int cause);
int _iDisableIntc(int cause);
int SetAlarm(u_short time, void (*handler)(int, u_short, void *), void *arg);
int ReleaseAlarm(int id);

int CreateThread(struct ThreadParam *param);
int StartThread(int tid, void *arg);
void ExitThread(void);
int TerminateThread(int tid);
int InitThread(void);
int ChangeThreadPriority(int tid, int prio);
int DeleteThread(int tid);
int GetThreadId(void);
int SleepThread(void);
int WakeupThread(int tid);
int iWakeupThread(int tid);
int ReferThreadStatus(int tid, struct ThreadParam *info);
void ExitDeleteThread(void);
int SuspendThread(int tid);
int RotateThreadReadyQueue(int prio);
int _iWakeupThread(int tid);
int _iSuspendThread(int tid);

int CreateSema(struct SemaParam *sema);
int DeleteSema(int sid);
int SignalSema(int sid);
int iSignalSema(int sid);
int WaitSema(int sid);
int PollSema(int sid);

int AddDmacHandler(int ch, int (*handler)(int), int next);
int RemoveDmacHandler(int ch, int hid);
int EnableDmac(int ch);
int DisableDmac(int ch);
int _EnableDmac(int ch);
int _DisableDmac(int ch);
int _iEnableDmac(int ch);
int _iDisableDmac(int ch);

int ExecPS2(void *entry, void *gp, int argc, char **argv);
void ExecOSD(int argc, char **argv);

void FlushCache(int operation);
void *EndOfHeap(void);
u_long GsPutIMR(u_long imr);
void SetVSyncFlag(int *flag, u_long *count);
int Deci2Call(int func, u_int *param);
void sceSifStopDma(void);
int sceSifDmaStat(u_int id);
int isceSifDmaStat(u_int id);
u_int sceSifSetDma(sceSifDmaData *sdd, int len);
u_int isceSifSetDma(sceSifDmaData *sdd, int len);
int sceSifSetDChain(void);
int isceSifSetDChain(void);
int sceSifSetReg(u_int reg, u_int value);
int sceSifGetReg(u_int reg);
void SyncDCache(void *start, void *end);
void sceSifWriteBackDCache(void *ptr, int size);

int DIntr(void);
int EIntr(void);
#define DI  DIntr
#define EI  EIntr

void kprintf(const char *fmt, ...);
void scePrintf(const char *fmt, ...);

#endif /* SCE_EEKERNEL_H */
