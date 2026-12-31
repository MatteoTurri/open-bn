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

// Moves the frame onto target, 0 for none
/* @line 23 */
stock move_focus(frame, target, zoffs, Float:sharpness, Float:offs_width, Float:offs_height)
{
	if(!frame) { return; }

	SetPubVar(frame, "focused", target);
	SetPubVar(frame, "class", TAG("")); // not a label
	SetPubVar(frame, "zoffs", zoffs);
	SetPubVar(frame, "sharpness", sharpness);
	SetPubVar(frame, "offs_width", offs_width);
	SetPubVar(frame, "offs_height", offs_height);
}
