// gui/logodsp.bnx: Small 1.8.4, sc -d1 -t0 -\ -C+ -P+ -;+ KIT=5
// An image, argument name, as large as wid and hei allow; index does not use it

#include <bn>
#pragma dynamic 2000
#include "common.inc"

public manager; // the script that started this one
public Float:width = 120.0;
public Float:height = 30.0;
public Float:meta_alpha = 1.0; // of all of it
public silent = 1; // no buttons for the manager
public Float:pos_x; // always 0, as the next two
public Float:pos_y;
public Float:pos_z;
public rot_y; // degrees, always 0
new g_root;
new g_plane;
new g_width = 120; // of the texture
new g_height = 30;
new g_org_width; // of the image
new g_org_height;

/* @line 35 */
public main()
{
	new name[256];
	new Float:angle;
	new text[256];
	new size;

	GetArg("name", name, 256);
	GetArg("wid", text, 256); size = atoi(text); // as large as the page wants
	if(size >= 10) {
		g_width = size;
		width = 1.0 * size;
	}
	GetArg("hei", text, 256); size = atoi(text);
	if(size >= 10) {
		g_height = size;
		height = 1.0 * size;
	}


	g_root = CreateNull(Self());
	SetPos(g_root, pos_x, pos_y, pos_z, 0);

	g_plane = CreatePlane(g_root);
	Hide(g_plane);

	load_texture(g_plane, name, 0, g_width, g_height, PSMCT32);

	g_org_width = imgTexOrgWidth();
	g_org_height = imgTexOrgHeight();
	new Float:w, Float:h;
	new Float:fit_w_w, Float:fit_w_h;
	new Float:fit_h_w, Float:fit_h_h;
	new Float:ratio_w, Float:ratio_h;
	// As wide as that
	ratio_w = width / (1.0 * g_org_width);
	fit_w_w = 1.0 * g_org_width * ratio_w;
	fit_w_h = 1.0 * g_org_height * ratio_w;
	// As high as that
	ratio_h = height / (1.0 * g_org_height);
	fit_h_w = 1.0 * g_org_width * ratio_h;
	fit_h_h = 1.0 * g_org_height * ratio_h;
	// The one that fits
	if(fit_w_w <= width && fit_w_h <= height) {
		w = fit_w_w;
		h = fit_w_h;
	}
	else if(fit_h_w <= width && fit_h_h <= height) {
		w = fit_h_w;
		h = fit_h_h;
	}
	else {
		w = width;
		h = height;
	}
	SetLocalScale(g_plane, w, h, 1.0);
	SetColor(g_plane, 0.0, 0.0, 0.0, 0.0);
	SetOptionI(g_plane, TAG("ZSRT"), 1); // as ZSORT_NONE
	SetOptionF(g_plane, TAG("ZOFS"), 2.0);
	SetOptionI(g_plane, TAG("ALPH"), BLEND_ALPHA);
	angle = rot_y * g_pi / 180.0;
	if(rot_y % 360 == 180) { angle = 0.001 + g_pi; } // at half a turn it is not quite flat
	SetRot(g_plane, 0.0, angle, 0.0, 0, 0);

	for(;;) {
		new msg, Float:a, Float:b, c;
		while(RecvMessage(msg, a, b, c)) {
			if(msg == TAG("FRST")) {
				Show(g_plane);
				fade(200.0);
			}
			else if(msg == TAG("FADE")) {
				meta_alpha = a;
				fade(b);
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

/* @line 183 */
fade(Float:duration)
{
	AnimColor(g_plane, 1.0, 1.0, 1.0, meta_alpha, duration, 0.0, ANIM_FUNC_LINEAR);
}
