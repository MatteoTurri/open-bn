// The frame of the focus: the script focus

#if defined _focus_included
	#endinput
#endif
#define _focus_included

// The frame, with its script
/* @line 8 */
stock create_focus(script[])
{
	new frame = CreatePlane3x3(Scene(0));
	SetTexture(frame, imgGetResource(RES_FOCUS), 0);
	SetOptionI(frame, TAG("ALPH"), BLEND_ADD);
	AttachScript(frame, _, script);

	return frame;
}

#if KIT >= 3
// Moves the frame onto the text of a label, 0 for none
/* @line 53 */
stock set_label_focus(frame, target, zoffs, Float:sharpness, Float:offs_width, Float:offs_height, smooth)
{
	if(!frame) { return; }

	SetPubVar(frame, "focused", target);
	SetPubVar(frame, "class", TAG("LABL"));
	SetPubVar(frame, "zoffs", zoffs);
	SetPubVar(frame, "sharpness", sharpness);
	SetPubVar(frame, "offs_width", offs_width);
	SetPubVar(frame, "offs_height", offs_height);
	SetPubVar(frame, "smooth", smooth);
}

#else
// The same, with two variables that the script does not have
/* @line 60 */
stock set_label_focus(frame, target, zoffs, Float:sharpness, Float:offs_width, Float:offs_height,
		Float:move_time, smooth, blink)
{
	if(!frame) { return; }

	SetPubVar(frame, "focused", target);
	SetPubVar(frame, "class", TAG("LABL"));
	SetPubVar(frame, "zoffs", zoffs);
	SetPubVar(frame, "sharpness", sharpness);
	SetPubVar(frame, "offs_width", offs_width);
	SetPubVar(frame, "offs_height", offs_height);
	SetPubVar(frame, "move_time", move_time);
	SetPubVar(frame, "smooth", smooth);
	SetPubVar(frame, "blink", blink);
}
#endif
