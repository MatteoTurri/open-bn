/*
 * Stubs for what the program leaves out: the constructors, the TTY of the
 * libraries and their messages.
 */

void __main()
{}

int printf()
{}

void sceResetttyinit()
{}

int sceTtyInit()
{
	return 1;
}

int sceTtyWrite()
{
	return 0;
}

int sceTtyRead()
{
	return 0;
}

void kprintf()
{}

void scePrintf()
{}

void Kprintf()
{}
