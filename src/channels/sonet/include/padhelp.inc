// The help of the buttons

#if defined _padhelp_included
	#endinput
#endif
#define _padhelp_included

#include <bn>

public padhelp; // PADHELP_* shown with the others, always 0

// PADHELP_* bits, with those of padhelp
stock set_pad_help(help)
{
	new shown = padhelp;
	shown = shown | help;
	SetSystemParam(SYS_PADHELP, shown);
}
