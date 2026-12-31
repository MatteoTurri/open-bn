/* libkernl 2430: what its objects share. */

#ifndef LIBKERNL_INTERNAL_H
#define LIBKERNL_INTERNAL_H

#include <eetypes.h>
#include <eekernel.h>
#include <kmode.h>

/* the same memory, not through the cache */
#define UNCACHED(p) ((void *)((u_int)(p) | 0x20000000))

/* the busy wait between the tries to bind a server */
#define SIF_RETRY_DELAY 0x100000

/* SIF_CMDC_INIT_CMD options */
#define SIF_INIT_CMD 0
#define SIF_INIT_RPC 1

#define PACKET_F_ALLOC  0x01    /* in rec_id of a packet of the RPC: the packet is in use */

/* the instruction that calls addr */
#define JAL(addr)       (0x0c000000 | (((addr) >> 2) & 0x3ffffff))

/* Makes a system call with the arguments of the function it is in. */
#define SYSCALL(num) __asm__ volatile("addiu $3, $0, %0; syscall" : : "i"(num))

/*
 * The calls with which the library changes the kernel: SYS_SETUP sets an entry of the table of the system calls, the
 * others are entries it takes for functions of its own.
 */
#define SYS_COPY        0x5a    /* RFU090: copies code into the kernel */
#define SYS_LOOKUP      0x5b    /* RFU091: returns the entry of a call in the code just copied */
#define SYS_SETUP       0x74    /* RFU116 */
#define SYS_FIND        0x83    /* finds a word in the memory of the kernel */

struct syscall_ent {
	int num;
	void *func;
};

/*
 * The code for the kernel, from the directories tlb, execps2 and alarm: where it goes, and its size. It begins with
 * its GetEntryAddress(), the function of SYS_LOOKUP.
 */
#define EXECPS2_PATCH_ADDR  0x80074000
#define EXECPS2_PATCH_SIZE  0x7a8
#define TLB_PATCH_ADDR      0x80075000
#define TLB_PATCH_SIZE      0x328
#define ALARM_PATCH_ADDR    0x80076000
#define ALARM_PATCH_SIZE    0x740
extern u_int execps2_srcfile[EXECPS2_PATCH_SIZE / sizeof(u_int)];
extern u_int tlb_srcfile[TLB_PATCH_SIZE / sizeof(u_int)];
extern u_int alarm_srcfile[ALARM_PATCH_SIZE / sizeof(u_int)];

/* the entries whose code is in alarm/ */
#define ALARM_RETURN    0x08
#define ALARM_SET       0xfc
#define ALARM_RELEASE   0xfd
#define ALARM_ISET      0xfe
#define ALARM_IRELEASE  0xff
#define ALARM_INTERRUPT 0x12c   /* the handler of timer 3 */

/* where the handlers of the alarms are called from, in user mode */
#define EENULL_ADDR     0x82000

/* the return from the handler of a TLB exception (_TLBReturn), and the entries whose code is in tlb/ */
#define TLB_RETURN      0x54
#define TLB_PUT         0x55
#define TLB_SET         0x56
#define TLB_GET         0x57
#define TLB_PROBE       0x58
#define TLB_EXPAND      0x59

/*
 * The entries whose code is in execps2/. The last is no system call: it lies before the table, where the code of the
 * kernel calls its own ExecPS2. It is the only one InitExecPS2() replaces.
 */
#define OSD_SETCONFIG   0x4a
#define OSD_GETCONFIG   0x4b
#define OSD_SETCONFIG2  0x6e
#define OSD_GETCONFIG2  0x6f
#define EXECPS2_CALL    0xffffc402

void SetVTLBRefillHandler(int code, void *handler);
void SetVCommonHandler(int code, void *handler);

/* exception.s: the entries of the exceptions, and the function of TLB_RETURN */
void _TLBException(void);
void _DebugException(void);
void _TLBReturn(void);

int _InitTLB(void);             /* the one of the kernel, for any size of memory but 32 MB */

/* the system calls under the functions of exit.c */
int _ExecPS2(void *entry, void *gp, int argc, char **argv);
void _LoadExecPS2(char *filename, int argc, char **argv);
void _Exit(int status);
void _ExecOSD(int argc, char **argv);

void InitAlarm(void);
void InitTLBFunctions(void);
int InitTLB(void);
int InitTLB32MB(void);
u_int *InitSystemCallTableAddress(void);
void InitExecPS2(void);
void TerminateLibrary(void);

void sceResetttyinit(void);

extern char _gp[];              /* from the linker */

#endif /* LIBKERNL_INTERNAL_H */
