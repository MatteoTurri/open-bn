// The light over the item with the focus

#if defined _yumeria_focus_included
	#endinput
#endif
#define _yumeria_focus_included

public focusObject;
public focused; // its plane

// A light over a plane; url can be empty
/* @line 15 */
stock create_focus(plane, url[], Float:x, Float:y, Float:z, Float:w, Float:h, Float:depth, Float:r, Float:g, Float:b,
		Float:a)
{
	focusObject = CreatePlane(plane);
	if(strlen(url) > 0) {
		imgDecStart(url, 0, 0, -1, 100, 0);
		wait_image_decode();
		SetTexture(plane, imgTexID(), 0);
	}

	SetScale(focusObject, w, h, depth);
	SetPos(focusObject, x, y, z, 0);
	SetColor(focusObject, r, g, b, a);
	SetOptionI(focusObject, TAG("ALPH"), BLEND_ALPHA);
	SetOptionF(focusObject, TAG("ZOFS"), 0.0);
	SetOptionI(focusObject, TAG("ZSRT"), ZSORT_NONE);

	focused = plane;
	return focusObject;
}

/* @line 58 */
stock get_focus()
{
	return focusObject;
}
