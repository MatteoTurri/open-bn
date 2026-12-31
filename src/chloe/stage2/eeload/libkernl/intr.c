/*
 * libkernl: the calls that enable and disable the interrupts of DMAC, for threads: they
 * turn the interrupts off meanwhile.
 */

#include <eekernel.h>
#include "libkernl_internal.h"

int DisableDmac(int ch)
{
	int eie;
	int ret;

	READ_STATUS(eie);
	eie &= STATUS_EIE;
	if (eie) {
		DISABLE_INTERRUPTS();
	}
	ret = _DisableDmac(ch);
	__asm__ volatile("sync");
	if (eie) {
		ENABLE_INTERRUPTS();
	}
	return ret;
}

int EnableDmac(int ch)
{
	int eie;
	int ret;

	READ_STATUS(eie);
	eie &= STATUS_EIE;
	if (eie) {
		DISABLE_INTERRUPTS();
	}
	ret = _EnableDmac(ch);
	__asm__ volatile("sync");
	if (eie) {
		ENABLE_INTERRUPTS();
	}
	return ret;
}
