// The frame of the focus: the script focus

#if defined _focus_included
	#endinput
#endif
#define _focus_included

// The frame, with its script
/* @line 9 */
stock create_focus(script[], image[], Float:size)
{
	new frame = CreatePlane3x3(Scene(0));
	imgDecStart(image, 0, 0, -1, 100, 0);
	SetColor(frame, 1.0, 1.0, 1.0, 0.0);
	SetScale(frame, size, size, 1.0);
	SetOptionI(frame, TAG("ALPH"), BLEND_ADD);
	AttachScript(frame, _, script);
	if(wait_image_decode() == IMG_DONE) {
		SetTexture(frame, imgTexID(), 0);
	} else {
		SetTexture(frame, imgGetResource(RES_FOCUS), 0);
	}
	return frame;
}

// It fades out, then it is destroyed
/* @line 26 */
stock kill_focus(frame)
{
	SendMessage(frame, TAG("KILL"), 0, 0, 0, 0);
}

/* @line 31 */
stock is_animating(obj)
{
	return ANIM_DONE != AnimGetState(obj, ANIM_MOVE);
}

// Moves the frame onto target, 0 for none
/* @line 42 */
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
