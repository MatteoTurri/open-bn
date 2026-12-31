/*
 * The replacement of EELOAD on the consoles of ROM 1.00 and 1.01: an image with
 * it is copied into kernel memory, and the kernel is made to search that image
 * for EELOAD instead of the ROM.
 */

#include <eekernel.h>
#include <kmode.h>
#include "eeload.h"
#include "images.h"

/* where the image goes, in the memory the kernel leaves free */
#define EELOAD_ADDR     0x80030000

/* the upper halves of the bounds of the ROM, in the two instructions with which the kernel loads them */
#define KERNEL_ROM_START_HI (*(volatile short *)0x80005670)
#define KERNEL_ROM_END_HI   (*(volatile short *)0x80005674)

int install_eeload100(void)
{
	u_int *src, *dst, *end;
	u_int status;

	src = eeload100;
	dst = (u_int *)EELOAD_ADDR;
	end = dst + ((u_int)eeload100_end - (u_int)eeload100) / sizeof(u_int);
	ENTER_KERNEL_MODE(status);
	for (; dst < end; dst++, src++) {
		*dst = *src;
	}
	KERNEL_ROM_START_HI = EELOAD_ADDR >> 16;
	KERNEL_ROM_END_HI = (EELOAD_ADDR >> 16) + 1;
	LEAVE_KERNEL_MODE(status);
	FlushCache(WRITEBACK_DCACHE);
	FlushCache(INVALIDATE_ICACHE);
	__asm__ volatile("ei");
	return 0;
}

int install_eeload101(void)
{
	u_int *src, *dst, *end;
	u_int status;

	src = eeload101;
	dst = (u_int *)EELOAD_ADDR;
	end = dst + ((u_int)eeload101_end - (u_int)eeload101) / sizeof(u_int);
	ENTER_KERNEL_MODE(status);
	for (; dst < end; dst++, src++) {
		*dst = *src;
	}
	KERNEL_ROM_START_HI = EELOAD_ADDR >> 16;
	KERNEL_ROM_END_HI = (EELOAD_ADDR >> 16) + 1;
	LEAVE_KERNEL_MODE(status);
	FlushCache(WRITEBACK_DCACHE);
	FlushCache(INVALIDATE_ICACHE);
	__asm__ volatile("ei");
	return 0;
}
