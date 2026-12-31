/*
 * Chloe library: property setters.
 */

#include "chloe.h"

int ChloePeach(ChloeObj *p, int argCount, int args)
{
	p->argCount = argCount;
	p->args = args;
	p->hash += 0x8CD2434;
	return 0;
}

int ChloeCocoa(ChloeObj *p, int program, int programSize)
{
	p->program = program;
	p->programSize = programSize;
	p->hash <<= 3;
	return 0;
}
