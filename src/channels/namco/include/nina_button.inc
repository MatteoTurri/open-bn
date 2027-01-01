// The buttons, which turn and grow until they are the page

#if defined _nina_button_included
	#endinput
#endif
#define _nina_button_included

const BUTTON_MAX = 16;

// The buttons under the pages
const BUTTON_PREV = 0;
const BUTTON_NEXT = 1;
const BUTTON_QUIT = 2; // in the last page, in place of BUTTON_NEXT
const PAGE_BUTTON_MAX = 3;

const LINE_H = 32; // of the images with a text

new g_button_count;
new g_buttons[BUTTON_MAX];
new g_button_backs[BUTTON_MAX]; // the other side, that becomes the picture of the page
new g_button_new[BUTTON_MAX]; // "new", next to the button
new Float:g_light; // of the button with the focus
new Float:g_light_step = 0.03;

// A mesh of 4x4 points: the borders are slopes, and the text is there twice, the second time for the light
/* @line 21 */
stock create_button(tex, Float:x, Float:y, Float:w, Float:h, is_new)
{
	new Float:half_w = w / 2.0;
	new Float:half_h = h / 2.0;
	new Float:point_x;
	new Float:point_y;
	new Float:point_z;


	new index = g_button_count++;

	g_buttons[index] = CreateMesh(g_page);
	SetPos(g_buttons[index], x, y, 0.0, 0);
	SetTexture(g_buttons[index], tex, 0, -1);
	SetColor(g_buttons[index], 0.75, 0.75, 0.75, 0.0);
	SetOptionF(g_buttons[index], TAG("ZOFS"), 10.0);
	SetOptionF(g_buttons[index], TAG("DIVU"), 1.0);
	SetOptionF(g_buttons[index], TAG("DIVV"), 1.0);
	SetOptionI(g_buttons[index], TAG("TYPE"), MESH_BILINEAR);
	SetOptionI(g_buttons[index], TAG("PNUM"), 4, 4);
	SetOptionI(g_buttons[index], TAG("NUM"), 6);
	SetOptionI(g_buttons[index], TAG("FACE"), FACE_FRONT);
	SetOptionI(g_buttons[index], TAG("ANTI"), 1);

	SetOptionI(g_buttons[index], TAG("PIXW"), 31);
	SetOptionI(g_buttons[index], TAG("LIT"), 1);
	// The corners outside, then those of the text
	for(new i; i < 4 * 4; i++) {
		switch(i) {
			case 0, 1, 4: { point_x = -(5 + half_w); point_y = 5 + half_h; point_z = 0.0; }
			case 2, 3, 7: { point_x = 5 + half_w; point_y = 5 + half_h; point_z = 0.0; }
			case 8, 12, 13: { point_x = -(5 + half_w); point_y = -(5 + half_h); point_z = 0.0; }
			case 11, 14, 15: { point_x = 5 + half_w; point_y = -(5 + half_h); point_z = 0.0; }

			case 5: { point_x = -half_w; point_y = half_h; point_z = 5.0; }
			case 6: { point_x = half_w; point_y = half_h; point_z = 5.0; }
			case 9: { point_x = -half_w; point_y = -half_h; point_z = 5.0; }
			case 10: { point_x = half_w; point_y = -half_h; point_z = 5.0; }
		}

		SetOptionI(g_buttons[index], TAG("PIDX"), i);
		SetOptionF(g_buttons[index], TAG("PPOS"), point_x, point_y, point_z);
	}
	// Up, down, left, right and twice the middle
	SetItemOptionF(g_buttons[index], 0, TAG("CLIP"), 1.0, 0, 1.0, 1.0);
	SetItemOptionF(g_buttons[index], 1, TAG("CLIP"), 1.0, 2.0, 1.0, 1.0);
	SetItemOptionF(g_buttons[index], 2, TAG("CLIP"), 0.0, 1.0, 1.0, 1.0);
	SetItemOptionF(g_buttons[index], 3, TAG("CLIP"), 2.0, 1.0, 1.0, 1.0);
	SetItemOptionF(g_buttons[index], 4, TAG("CLIP"), 1.0, 1.0, 1.0, 1.0);
	SetItemOptionF(g_buttons[index], 5, TAG("CLIP"), 1.0, 1.0, 1.0, 1.0);
	// Half an image for the text, half for the light
	SetItemOptionF(g_buttons[index], 0, TAG("CROP"), 0.0, 0, 0, 0);
	SetItemOptionF(g_buttons[index], 1, TAG("CROP"), 0.0, 0, 0, 0);
	SetItemOptionF(g_buttons[index], 2, TAG("CROP"), 0.0, 0, 0, 0);
	SetItemOptionF(g_buttons[index], 3, TAG("CROP"), 0.0, 0, 0, 0);
	SetItemOptionF(g_buttons[index], 4, TAG("CROP"), 0.0, 0, 0.5, 1.0);
	SetItemOptionF(g_buttons[index], 5, TAG("CROP"), 0.5, 0, 0.5, 1.0);

	SetItemOptionI(g_buttons[index], 5, TAG("ALPH"), BLEND_ADD);
	SetItemOptionF(g_buttons[index], 5, TAG("DIFF"), 1.0, 1.0, 1.0, 0);

	// The back is flat
	g_button_backs[index] = CreateMesh(g_buttons[index]);
	SetPos(g_button_backs[index], 0.0, 0.0, 0.0, 0);
	SetRot(g_button_backs[index], g_pi, 0.0, g_pi, 0, 0);
	SetColor(g_button_backs[index], 0.75, 0.75, 0.75, 0.0);
	SetOptionF(g_button_backs[index], TAG("ZOFS"), 10.0);
	SetOptionI(g_button_backs[index], TAG("TYPE"), MESH_BILINEAR);
	SetOptionI(g_button_backs[index], TAG("PNUM"), 2, 2);
	SetOptionI(g_button_backs[index], TAG("FACE"), FACE_FRONT);
	SetOptionI(g_button_backs[index], TAG("ANTI"), 1);

	SetOptionI(g_button_backs[index], TAG("PIXW"), 31);

	for(new i; i < 4; i++) {
		switch(i) {
			case 0: { point_x = -(5.0 + half_w); point_y = 5.0 + half_h; point_z = 0.0; }
			case 1: { point_x = 5.0 + half_w; point_y = 5.0 + half_h; point_z = 0.0; }
			case 2: { point_x = -(5.0 + half_w); point_y = -(5.0 + half_h); point_z = 0.0; }
			case 3: { point_x = 5.0 + half_w; point_y = -(5.0 + half_h); point_z = 0.0; }
		}

		SetOptionI(g_button_backs[index], TAG("PIDX"), i);
		SetOptionF(g_button_backs[index], TAG("PPOS"), point_x, point_y, point_z);
	}


	if(is_new) {
		if(get_tag_attr("IMG", "button_new", "src", g_text, 256)) {
			imgDecStart(g_text, 0, 0, -1, 100, 0);
			wait_image_decode();

			g_button_new[index] = CreatePlane(g_page);
			SetTexture(g_button_new[index], imgTexID(), 0, -1);
			SetPos(g_button_new[index], x - half_w - 30.0, y, 0.0, 0);
			SetScale(g_button_new[index], 40.0, 20.0, 1.0);
			SetColor(g_button_new[index], 0.75, 0.75, 0.75, 0.0);
			SetOptionF(g_button_new[index], TAG("ZOFS"), 10.0);
		}
	} else {
		g_button_new[index] = CreateNull(g_page);
	}
}

/* @line 128 */
stock destroy_buttons()
{
	for(new i; i < g_button_count; i++) {
		Destroy(g_buttons[i]);
		Destroy(g_button_new[i]);
	}

	g_button_count = 0;
}

/* @line 139 */
stock show_button(index, Float:time, Float:delay)
{
	AnimColor(g_buttons[index], 0.75, 0.75, 0.75, 1.0, time, delay, ANIM_FUNC_LINEAR);
	AnimColor(g_button_backs[index], 0.75, 0.75, 0.75, 1.0, time, delay, ANIM_FUNC_LINEAR);
	AnimColor(g_button_new[index], 0.75, 0.75, 0.75, 1.0, time, delay, ANIM_FUNC_LINEAR);
}

/* @line 147 */
stock hide_button(index, Float:time, Float:delay)
{
	AnimColor(g_buttons[index], 0.75, 0.75, 0.75, 0.0, time, delay, ANIM_FUNC_LINEAR);
	AnimColor(g_button_backs[index], 0.75, 0.75, 0.75, 0.0, time, delay, ANIM_FUNC_LINEAR);
	AnimColor(g_button_new[index], 0.75, 0.75, 0.75, 0.0, time, delay, ANIM_FUNC_LINEAR);
}

/* @line 155 */
stock wait_button(index)
{
	while(AnimGetState(g_buttons[index], ANIM_COLOR)) { sleep; }
}

/* @line 163 */
stock blink_button(index)
{
	g_light = g_light + g_light_step;
	if(g_light >= 1.0) { g_light = 1.0; g_light_step = -g_light_step; }
	if(g_light <= 0.0) { g_light = 0.0; g_light_step = -g_light_step; }
	SetItemOptionF(g_buttons[index], 5, TAG("DIFF"), 1.0, 1.0, 1.0, g_light);
}

/* @line 171 */
stock unlight_button(index)
{
	SetItemOptionF(g_buttons[index], 5, TAG("DIFF"), 1.0, 1.0, 1.0, 0);
}

/* @line 176 */
stock reset_light()
{
	g_light = 1.0;
	g_light_step = -0.03;
}

// The button turns and grows until its back is the picture of the page
/* @line 186 */
stock open_button(index, tex)
{
	new Float:x;
	new Float:y;
	new Float:w;
	new Float:h;
	new depth;

	new Float:to_x = 320.0;
	new Float:to_y = 224.0;
	new Float:to_w = 640.0;
	new Float:to_h = 328.0;

	new frames = 60;




	GetPos(g_buttons[index], x, y, _, 0);
	SetOptionI(g_buttons[index], TAG("PIDX"), 6); // a corner of the text, for the size
	GetOptionF(g_buttons[index], TAG("PPOS"), w, h, depth);
	w = 10.0 + 2.0 * w;
	h = 10.0 + 2.0 * h;




	SetTexture(g_button_backs[index], tex, 0, -1);
	SetOptionF(g_buttons[index], TAG("ZOFS"), 100.0);
	SetOptionF(g_button_backs[index], TAG("ZOFS"), 100.0);




	for(new i; i <= frames; i++) {
		new Float:pos_x = x + (to_x - x) * i / frames;
		new Float:pos_y = y + (to_y - y) * i / frames;
		new Float:pos_z;
		new Float:scale_x = (w + (to_w - w) * i / frames) / w;
		new Float:scale_y = (h + (to_h - h) * i / frames) / h;
		new Float:scale_z = scale_y;
		new Float:rot_x = 180.0 * i / frames * g_pi / 180.0;
		new Float:rot_y;
		new Float:rot_z = 180.0 * i / frames * g_pi / 180.0;

		SetPos(g_buttons[index], pos_x, pos_y, pos_z, 0);
		SetRot(g_buttons[index], rot_x, rot_y, rot_z, 0, 0);
		SetScale(g_buttons[index], scale_x, scale_y, scale_z);
		sleep;
	}

	SetTexture(g_picture, g_picture_tex = tex, 0, -1);
}

// The picture becomes the button again, over the picture of the page before
/* @line 244 */
stock close_button(index, tex)
{
	new Float:x;
	new Float:y;
	new Float:w;
	new Float:h;
	new depth;

	new Float:to_x = 320.0;
	new Float:to_y = 224.0;
	new Float:to_w = 640.0;
	new Float:to_h = 328.0;

	new frames = 40;




	GetPos(g_buttons[index], x, y, _, 0);
	SetOptionI(g_buttons[index], TAG("PIDX"), 6); // a corner of the text, for the size
	GetOptionF(g_buttons[index], TAG("PPOS"), w, h, depth);
	w = 10.0 + 2.0 * w;
	h = 10.0 + 2.0 * h;




	new Float:pos_x = to_x;
	new Float:pos_y = to_y;
	new Float:pos_z;
	new Float:scale_x = to_w / w;
	new Float:scale_y = to_h / h;
	new Float:scale_z = scale_x;
	new Float:rot_x = 180.0 * g_pi / 180.0;
	new Float:rot_y;
	new Float:rot_z = 180.0 * g_pi / 180.0;

	SetTexture(g_button_backs[index], g_picture_tex, 0, -1);
	SetOptionF(g_buttons[index], TAG("ZOFS"), 100.0);
	SetOptionF(g_button_backs[index], TAG("ZOFS"), 100.0);
	SetPos(g_buttons[index], pos_x, pos_y, pos_z, 0);
	SetRot(g_buttons[index], rot_x, rot_y, rot_z, 0, 0);
	SetScale(g_buttons[index], scale_x, scale_y, scale_z);
	// The others are there from the beginning
	for(new i; i < g_button_count; i++) {
		SetColor(g_buttons[i], 0.75, 0.75, 0.75, 1.0);
		SetColor(g_button_backs[i], 0.75, 0.75, 0.75, 1.0);
		SetColor(g_button_new[i], 0.75, 0.75, 0.75, 1.0);
	}

	SetTexture(g_picture, g_picture_tex = tex, 0, -1);




	for(new i = frames; i >= 0; i--) {
		new Float:pos_x = x + (to_x - x) * i / frames;
		new Float:pos_y = y + (to_y - y) * i / frames;
		new Float:pos_z;
		new Float:scale_x = (w + (to_w - w) * i / frames) / w;
		new Float:scale_y = (h + (to_h - h) * i / frames) / h;
		new Float:scale_z = scale_y;
		new Float:rot_x = 180.0 * i / frames * g_pi / 180.0;
		new Float:rot_y;
		new Float:rot_z = 180.0 * i / frames * g_pi / 180.0;

		SetPos(g_buttons[index], pos_x, pos_y, pos_z, 0);
		SetRot(g_buttons[index], rot_x, rot_y, rot_z, 0, 0);
		SetScale(g_buttons[index], scale_x, scale_y, scale_z);
		sleep;
	}




	SetOptionF(g_buttons[index], TAG("ZOFS"), 10.0);
	SetOptionF(g_button_backs[index], TAG("ZOFS"), 10.0);
}

// A raised frame around a picture: a mesh of 6x6 points
/* @line 328 */
stock create_frame(parent, tex, Float:x, Float:y, Float:w, Float:h, Float:border)
{
	new frame;
	new Float:half_w = w / 2.0;
	new Float:half_h = h / 2.0;

	frame = CreateMesh(parent);
	SetPos(frame, x, y, 0.0, 0);
	SetColor(frame, 0.75, 0.75, 0.75, 0.0);
	SetTexture(frame, tex, 0, -1);
	SetOptionF(frame, TAG("ZOFS"), 3.0);
	SetOptionF(frame, TAG("DIVU"), 1.0);
	SetOptionF(frame, TAG("DIVV"), 1.0);
	SetOptionF(frame, TAG("CLIP"), 0.0, 0, 5.0, 5.0);
	SetOptionI(frame, TAG("TYPE"), MESH_BILINEAR);
	SetOptionI(frame, TAG("PNUM"), 6, 6);
	SetOptionI(frame, TAG("FACE"), FACE_FRONT);
	SetOptionI(frame, TAG("ANTI"), 1);
	SetOptionI(frame, TAG("PIXT"), 101);
	SetOptionI(frame, TAG("PIXW"), 31);
	SetOptionI(frame, TAG("LIT"), 1);

	for(new i; i < 6 * 6; i++) {
		SetOptionI(frame, TAG("PIDX"), i);
		switch(i) {
			case 0 .. 2, 6, 12: { SetOptionF(frame, TAG("PPOS"), -(half_w + 2 * border), half_h + 2 * border, 0); }
			case 3 .. 5, 11, 17: { SetOptionF(frame, TAG("PPOS"), half_w + 2 * border, half_h + 2 * border, 0); }
			case 7, 8, 13: { SetOptionF(frame, TAG("PPOS"), -(half_w + border), half_h + border, border); }
			case 9, 10, 16: { SetOptionF(frame, TAG("PPOS"), half_w + border, half_h + border, border); }
			case 14: { SetOptionF(frame, TAG("PPOS"), -half_w, half_h, 0); }
			case 15: { SetOptionF(frame, TAG("PPOS"), half_w, half_h, 0); }
			case 20: { SetOptionF(frame, TAG("PPOS"), -half_w, -half_h, 0); }
			case 21: { SetOptionF(frame, TAG("PPOS"), half_w, -half_h, 0); }
			case 19, 25, 26: { SetOptionF(frame, TAG("PPOS"), -(half_w + border), -(half_h + border), border); }
			case 22, 27, 28: { SetOptionF(frame, TAG("PPOS"), half_w + border, -(half_h + border), border); }
			case 18, 24, 30 .. 32: { SetOptionF(frame, TAG("PPOS"), -(half_w + 2 * border), -(half_h + 2 * border), 0); }
			case 23, 29, 33 .. 35: { SetOptionF(frame, TAG("PPOS"), half_w + 2 * border, -(half_h + 2 * border), 0); }
		}

	}
	return frame;
}
