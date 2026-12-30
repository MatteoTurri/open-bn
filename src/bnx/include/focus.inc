// The focus plane, a button sized to its label, passwords and "KILL"

stock create_focus_plane2(script[])
{
	new plane = CreatePlane3x3(Scene(0));
	SetTexture(plane, imgGetResource(RES_FOCUS), 0, -1);
	SetOptionI(plane, TAG("ALPH"), BLEND_ADD);
	AttachScript(plane, _, script); // the default function
	return plane;
}

#if !defined g_button_label
new g_button_label;
#endif
stock fit_button_to_label(&Float:button_w, &Float:button_h)
{
	for(new rect[5];;) {
		GetOptionP(g_button_label, TAG("RECT"), rect, 5);
		if(rect[0]) { // the text is laid out
			new Float:extent = float(rect[3] >> 6) + float(30); // 15 pixels on each side
			if(button_w < extent) {
				button_w = extent;
			}
			extent = 20.0 + float(rect[4] >> 6); // 10 above and below
			if(button_h < extent) {
				button_h = extent;
			}
			break;
		}
		sleep;
	}
}

stock mask_password(dest[], src[])
{
	sprintf(dest, src); // NOTE: bug: src is the format: the copy ends at a %
	for(new i; src{i}; i++) {
		dest{i} = '*';
	}
}

stock kill_object(obj)
{
	SendMessage(obj, TAG("KILL"), 0, 0, 0, 0);
}
