// The help of the buttons, at the bottom of the screen

#if defined _pad_util_included
	#endinput
#endif
#define _pad_util_included

#include <bn>

// Shows the help of some buttons (PAD_*)
/* @line 16 */
stock set_pad_help(buttons)
{
	new shown; // PADHELP_*

	if(buttons & PAD_TRIANGLE) {
		shown = shown | PADHELP_TRIANGLE;
	}
	if(buttons & PAD_SQUARE) {
		shown = shown | PADHELP_SQUARE;
	}
	if(buttons & PAD_CIRCLE) {
		shown = shown | PADHELP_CIRCLE;
	}
	if(buttons & PAD_CROSS) {
		shown = shown | PADHELP_CROSS;
	}
	if(buttons & PAD_L1) {
		shown = shown | PADHELP_L1;
	}
	if(buttons & PAD_R1) {
		shown = shown | PADHELP_R1;
	}

	// All at once
	SetSystemParam(SYS_PADHELP, shown);
}
