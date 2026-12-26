/*
 * The last error of the program, packed into one number.
 */

#include "ps2cpnc.h"

#define ERROR_MAX 0x7ff /* larger errors are recorded as this one */

int g_errcode; /* the part in bits 24 and up, the operation in bits 12 and up, the error in the lower bits */

void init_errinfo(void)
{
	g_errcode = 0;
}

/* Unused: the error code never leaves the program. */
int get_errcode(void)
{
	return g_errcode;
}

/* The error may have either sign. */
void set_errcode(int part, int operation, int error)
{
	if (error < 0)
		error = -error;
	if (error > ERROR_MAX)
		error = ERROR_MAX;
	g_errcode = (part << 24) | (operation << 12) | error;
}
