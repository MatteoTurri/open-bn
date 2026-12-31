// The frame of the focus

#if defined _focus_included
	#endinput
#endif
#define _focus_included

#include <bn>

// Moves the frame onto target, 0 for none
/* @line 34 */
stock set_focus(frame, target, zoffs, Float:sharpness, Float:offs_width, Float:offs_height, smooth)
{
	if(!frame) { return; }

	SetPubVar(frame, "focused", target);
	SetPubVar(frame, "class", TAG("")); // not a label
	SetPubVar(frame, "zoffs", zoffs);
	SetPubVar(frame, "sharpness", sharpness);
	SetPubVar(frame, "offs_width", offs_width);
	SetPubVar(frame, "offs_height", offs_height);
	SetPubVar(frame, "smooth", smooth);
}
