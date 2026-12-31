// gui/gwindow.bnx: Small 1.8.4, sc -d1 -t0 -\ -C+ -P+ -;+ KIT=5
// A frame with a title, arguments name, title, wid and hei; index does not use it

#include <bn>
#pragma dynamic 2000
#include "common.inc"

public manager; // the script that started this one
new g_root;
new g_window;
new g_frame;
new g_title;
public Float:width = 300.0;
public Float:height = 300.0;
public Float:meta_alpha = 1.0; // of all of it
public silent = 1; // no buttons for the manager
public Float:pos_x; // always 0, as the next two
public Float:pos_y;
public Float:pos_z;
public rot_y; // degrees, always 0
new g_has_title;
new g_defocus; // blurs what is behind

/* @line 38 */
public main()
{
	new name[256];
	new title[256];
	new text[256];
	new Float:value, Float:angle;

	GetArg("defocus", text, 256);
	if(strlen(text) > 0) { // any value
		g_defocus = 1;
	}
	GetArg("name", name, 256);
	GetArg("title", title, 256);
	if(strlen(title) > 0)
	{
		g_has_title = 1;
	}
	GetArg("wid", text, 256); value = atof(text);
	if(value > 10.0) { // else as the page sets it
		width = value;
	}
	GetArg("hei", text, 256); value = atof(text);
	if(value > 10.0) {
		height = value;
	}

	g_root = CreateNull(Self());
	SetPos(g_root, pos_x, pos_y, pos_z, 0);

	if(!g_defocus) {
		g_window = CreateNull(g_root);
	} else {
		g_window = CreateDefocus(g_root); // blurs what is behind
		Hide(g_window);
		SetOptionI(g_window, TAG("ZSRT"), 2); // as ZSORT_NONE
		SetOptionI(g_window, TAG("LEVL"), 5);
		SetOptionF(g_window, TAG("ZOFS"), -2.0);
	}
	SetPos(g_window, 0.0, 0.0, 0.0, 0);
	angle = rot_y * g_pi / 180.0;
	if(rot_y % 360 == 180) { angle = 0.001 + g_pi; } // at half a turn it is not quite flat
	SetRot(g_window, 0.0, angle, 0.0, 0, 0);

	g_frame = CreatePlane3x3(g_window);
	Hide(g_frame);

	load_texture(g_frame, name, 0, 256, 256, PSMCT32);
	SetLocalScale(g_frame, width, height, 1.0);
	SetPos(g_frame, 0.0, 0.0, 0.0, 0);
	SetColor(g_frame, 0.0, 0.0, 0.0, 0.0);
	SetOptionI(g_frame, TAG("ZSRT"), 2); // as ZSORT_NONE
	SetOptionF(g_frame, TAG("ZOFS"), -1.0);
	SetOptionI(g_frame, TAG("ALPH"), BLEND_ALPHA);


	new Float:tex_margins[4] = {0.25, 0.25, 0.25, 0.25};
	SetOptionP(g_frame, TAG("MGNT"), tex_margins);
	new Float:margins[4]; // corners of 64 pixels
	value = 64.0 / width;
	margins[0] = value;
	margins[1] = value;
	value = 64.0 / height;
	margins[2] = value;
	margins[3] = value;
	SetOptionP(g_frame, TAG("MGN"), margins);
	// At the top left
	if(g_has_title) {
		g_title = CreatePlane(g_window);
		Hide(g_title);

		load_texture(g_title, title, 0, 128, 8, PSMCT32);
		SetLocalScale(g_title, 256.0, 16.0, 1.0);
		SetPos(g_title, 10.0 + (-(width / 2.0) + 256.0 / 2.0), 10.0 + (-(height / 2.0) + 16.0 / 2.0), 0.0, 0);




		SetColor(g_title, 0.0, 0.0, 0.0, 0.0);
		SetOptionI(g_title, TAG("ZSRT"), 1); // as ZSORT_NONE
		SetOptionF(g_title, TAG("ZOFS"), 2.0);
		SetOptionI(g_title, TAG("ALPH"), BLEND_ALPHA);
	}

	for(;;) {
		new msg, Float:a, Float:b, c;
		while(RecvMessage(msg, a, b, c)) {
			if(msg == TAG("FRST")) { // appears
				Show(g_frame);
				if(g_has_title) {
					Show(g_title);
				}
				fade(500.0);
				SendMessage(manager, TAG("FSOK"), 0, 0, 0, 0); // shown
			}
			else if(msg == TAG("FADE")) { // its alpha
				meta_alpha = a;
				fade(b);
				if(g_defocus) {
					if(meta_alpha > 0.0) { // no blur without the frame
						Show(g_window);
					} else {
						Hide(g_window);
					}
				}
			}
		}
		// The buttons go to the manager
		if(!silent) {
			new pressed, repeated, sticks;
			PadState(_, pressed, _, repeated);
			read_sticks(sticks);
			repeated = repeated | sticks;
			// The focus
			if(repeated & PAD_LEFT) {
				SendMessage(manager, TAG("FOCS"), TAG("LEFT"), 0, 0, 0);
				goto next_frame;
			}
			if(repeated & PAD_RIGHT) {
				SendMessage(manager, TAG("FOCS"), TAG("RIGT"), 0, 0, 0);
				goto next_frame;
			}
			if(repeated & PAD_UP) {
				SendMessage(manager, TAG("FOCS"), TAG("UP"), 0, 0, 0);
				goto next_frame;
			}
			if(repeated & PAD_DOWN) {
				SendMessage(manager, TAG("FOCS"), TAG("DOWN"), 0, 0, 0);
				goto next_frame;
			}
			// The buttons
			if(pressed & PAD_CIRCLE) {
				SendMessage(manager, TAG("PUSH"), TAG("RRGT"), 0, 0, 0);
				goto next_frame;
			}
			if(pressed & PAD_CROSS) {
				SendMessage(manager, TAG("PUSH"), TAG("RDWN"), 0, 0, 0);
				goto next_frame;
			}
			if(pressed & PAD_TRIANGLE) {
				SendMessage(manager, TAG("PUSH"), TAG("RUP"), 0, 0, 0);
				goto next_frame;
			}
			if(pressed & PAD_SQUARE) {
				SendMessage(manager, TAG("PUSH"), TAG("RLFT"), 0, 0, 0);
				goto next_frame;
			}
			if(pressed & PAD_L1) {
				SendMessage(manager, TAG("PUSH"), TAG("PDL1"), 0, 0, 0);
				goto next_frame;
			}
			if(pressed & PAD_L2) {
				SendMessage(manager, TAG("PUSH"), TAG("PDL2"), 0, 0, 0);
				goto next_frame;
			}
			if(pressed & PAD_R1) {
				SendMessage(manager, TAG("PUSH"), TAG("PDR1"), 0, 0, 0);
				goto next_frame;
			}
			if(pressed & PAD_R2) {
				SendMessage(manager, TAG("PUSH"), TAG("PDR2"), 0, 0, 0);
				goto next_frame;
			}
			if(pressed & PAD_SELECT) {
				SendMessage(manager, TAG("PUSH"), TAG("SLCT"), 0, 0, 0);
				goto next_frame;
			}
			if(pressed & PAD_START) {
				SendMessage(manager, TAG("PUSH"), TAG("STRT"), 0, 0, 0);
				goto next_frame;
			}
		}
		next_frame:

		sleep;
	}
}

/* @line 216 */
fade(Float:duration)
{
	AnimColor(g_frame, 1.0, 1.0, 1.0, meta_alpha, duration, 0.0, ANIM_FUNC_LINEAR);




	if(g_has_title) {
		AnimColor(g_title, 1.0, 1.0, 1.0, meta_alpha, duration, 0.0, ANIM_FUNC_LINEAR);
	}
}
