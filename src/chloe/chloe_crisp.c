/*
 * Chloe library: ChloeCrisp.
 */

#include "chloe.h"

/* Records the ChloeKnife..ChloeFork blob size, then installs the device B table. */
int ChloeCrisp(ChloeObj *p)
{
	p->stage2Size = (int)ChloeFork - (int)ChloeKnife;
	return ChloeYogurt(p);
}
