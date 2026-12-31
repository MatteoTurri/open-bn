/*
 * Chloe library: ChloeMelon.
 */

#include <crypt.h>
#include "chloe.h"

int ChloeMelon(ChloeObj *p)
{
	p->sbiosAddr = (int)crypt((const char *)p->program, (const char *)p->programSize);
	return 0;
}
