/* The Status register of CP0, and the passage of a program in user mode to kernel mode and back. */

#ifndef KMODE_H
#define KMODE_H

#include <cp0.h>

#define READ_STATUS(var)    __asm__ volatile("mfc0 %0, $12" : "=r"(var))
#define WRITE_STATUS(var)   __asm__ volatile("mtc0 %0, $12; sync.p" : : "r"(var))

/* The interrupts stay off until the caller turns them on, after LEAVE_KERNEL_MODE(). */
#define ENTER_KERNEL_MODE(status) { \
	__asm__ volatile("di"); \
	READ_STATUS(status); \
	(status) &= ~STATUS_KSU_M; \
	WRITE_STATUS(status); \
}

#define LEAVE_KERNEL_MODE(status) { \
	READ_STATUS(status); \
	(status) |= STATUS_KSU_USER; \
	WRITE_STATUS(status); \
}

#endif /* KMODE_H */
