/* libkernl 2430: whether an interrupt handler is running. */

#include <eekernel.h>
#include "libkernl_internal.h"

int QueryIntrContext(void)
{
	int status;

	READ_STATUS(status);
	/* IE is off while the interrupt handlers run */
	return !(status & STATUS_IE);
}
