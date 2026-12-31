// gui/button.bnx: Small 1.8.4, sc -d1 -t0 -\ -C+ -P+ -;+ KIT=5
// A button with a text, the argument "text"

#include <bn>
#pragma dynamic 2000
#include "common.inc"
#include "focus.inc"

public manager; // the script that started this one
public focus; // the frame of the focus
new g_label;
new g_frame;
new g_text[256];
public Float:width = 120.0;
public Float:height = 32.0;
public Float:meta_alpha = 1.0;
public Float:margin_x = 10.0; // around the text
public Float:margin_y = 10.0;
public pos_x; // not used, as the next two
public pos_y;
public pos_z;
public active; // it has the focus
public padhelp; // not used
public centering; // in the middle of the screen, always 0
public Float:col_r; // of the text: DATA elements
public Float:col_g;
public Float:col_b;

/* @line 44 */
public main()
{
	assert manager;


	new value[256];
	get_tag_attr("DATA", "btn_r", "value", value, 256);
	col_r = atof(value);
	get_tag_attr("DATA", "btn_g", "value", value, 256);
	col_g = atof(value);
	get_tag_attr("DATA", "btn_b", "value", value, 256);
	col_b = atof(value);


	GetArg("text", g_text, 256);

	g_label = CreateLabel(Self());
	SetColor(g_label, col_r, col_g, col_b, 0.0);
	SetOptionS(g_label, TAG("UTF8"), g_text);
	SetOptionI(g_label, TAG("HALN"), ALIGN_CENTER);
	SetOptionI(g_label, TAG("VALN"), ALIGN_CENTER);
	SetOptionI(g_label, TAG("FSIZ"), 15);


	new rect[5]; // the size of the text is known
	for(;;) {
		GetOptionP(g_label, TAG("RECT"), rect, 5);
		if(rect[0]) { break; }
		sleep;
	}
	width = rect[3] / 64.0 + 2.0 * margin_x; // 1/64 pixel
	height = rect[4] / 64.0 + 2.0 * margin_y;
	new Float:scale[3];
	new Float:pos[3];
	if(centering) { // in the middle of the screen
		GetScale(Self(), scale[0], scale[1], scale[2]);
		GetPos(Self(), pos[0], pos[1], pos[2], 0);
		SetPos(Self(), 320.0 - width * scale[0] / 2, pos[1], pos[2], 0);
	}
	// The edge, a system texture
	g_frame = CreatePlane3x3(Self());
	SetScale(g_frame, width, height, 1.0);
	SetColor(g_frame, 1.0, 1.0, 1.0, 0.0);
	SetTexture(g_frame, imgGetResource(RES_BUTTON0), 0);
	SetOptionI(g_frame, TAG("ALPH"), BLEND_ADD);
	SetOptionI(g_frame, TAG("ZSRT"), ZSORT_BACKGROUND);
	new Float:tex_margins[4] = {0.5, 0.5, 0.5, 0.5};
	SetOptionP(g_frame, TAG("MGNT"), tex_margins);
	new Float:size[3];
	GetScale(g_frame, size[0], size[1], size[2]);
	new Float:margins[4]; // round corners
	if(size[0] > size[1]) {
		margins[0] = margins[1] = 0.5 * size[1] / size[0];
		margins[2] = margins[3] = 0.5;
	} else {
		margins[2] = margins[3] = 0.5 * size[0] / size[1];
		margins[0] = margins[1] = 0.5;
	}
	SetOptionP(g_frame, TAG("MGN"), margins);
	// The page is ready
	read_until(TAG("FRST"));
	fade(200.0, 0.0);
	wait_ms(200);

	new pushed; // waits for the manager

	for(;;) {
		new msg, a, Float:b;
		while(RecvMessage(msg, a, b)) {
			if(msg == TAG("FOCS")) {
				take_focus(a);
			}
			else if(msg == TAG("GTXT")) { // the manager asks for the text; never sent
				SendMessageStr(manager, TAG("GTXT"), g_text);
			}
			else if(msg == TAG("FADE")) {
				meta_alpha = a;
				fade(b, 0.0);
			}
			else if(msg == TAG("PUSH")) { // it can be pushed again; never sent
				pushed = 0;
			}
		}

		if(active && !pushed) {
			new pressed;
			PadState(_, pressed);
			// The focus goes to another one
			if(pressed & PAD_LEFT) {
				SendMessage(manager, TAG("FOCS"), TAG("LEFT"), 0, 0, 0);
				lose_focus();
				goto next_frame;
			}
			if(pressed & PAD_RIGHT) {
				SendMessage(manager, TAG("FOCS"), TAG("RIGT"), 0, 0, 0);
				lose_focus();
				goto next_frame;
			}
			if(pressed & PAD_UP) {
				SendMessage(manager, TAG("FOCS"), TAG("UP"), 0, 0, 0);
				lose_focus();
				goto next_frame;
			}
			if(pressed & PAD_DOWN) {
				SendMessage(manager, TAG("FOCS"), TAG("DOWN"), 0, 0, 0);
				lose_focus();
				goto next_frame;
			}
			// Pushed: the manager acts
			if(pressed & PAD_CIRCLE) {
				SendMessage(manager, TAG("PUSH"), TAG("RRGT"), 0, 0, 0);
				sndSePlay(SE_DECIDE);
				pushed = 1;
				goto next_frame;
			}
			if(pressed & PAD_CROSS) {
				SendMessage(manager, TAG("PUSH"), TAG("RDWN"), 0, 0, 0);
				pushed = 1;
				goto next_frame;
			}
			if(pressed & PAD_TRIANGLE) {
				SendMessage(manager, TAG("PUSH"), TAG("RUP"), 0, 0, 0);
				pushed = 1;
				goto next_frame;
			}
			if(pressed & PAD_SQUARE) {
				SendMessage(manager, TAG("PUSH"), TAG("RLFT"), 0, 0, 0);
				pushed = 1;
				goto next_frame;
			}
			if(pressed & PAD_SELECT) {
				SendMessage(manager, TAG("PUSH"), TAG("SLCT"), 0, 0, 0);
				pushed = 1;
				goto next_frame;
			}
			if(pressed & PAD_START) {
				SendMessage(manager, TAG("PUSH"), TAG("STRT"), 0, 0, 0);
				pushed = 1;
				goto next_frame;
			}
		}
		next_frame:
		sleep;
	}
}

/* @line 192 */
fade(Float:duration, Float:delay)
{
	new Float:dim = 0.5;
	if(active) { dim = 1.0; } // brighter with the focus

	AnimColor(g_label, col_r, col_g, col_b, dim * meta_alpha, duration, delay, ANIM_FUNC_LINEAR);



	AnimColor(g_frame, 1.0, 1.0, 1.0, 0.5 * meta_alpha, duration, delay, ANIM_FUNC_LINEAR);
}

// from: the direction it comes from
/* @line 205 */
take_focus(from)
{
	active = 1;
	// It goes away
	if(from == TAG("FOUT")) {
		lose_focus();
		return;
	}
	if(from == TAG("LEFT")) {
		sndSePlay(SE_CURSOR);
	}
	else if(from == TAG("RIGT")) {
		sndSePlay(SE_CURSOR);
	}
	else if(from == TAG("UP")) {
		sndSePlay(SE_CURSOR);
	}
	else if(from == TAG("DOWN")) {
		sndSePlay(SE_CURSOR);
	}
	else if(from == TAG("SLCT")) {
		sndSePlay(SE_CURSOR);
	}
	else if(from == TAG("FRST")) // no sound at the start
	{
	}
	move_focus(focus, g_frame, 0, 0.5, 60.0, 60.0);
	fade(100.0, 0.0);
}

/* @line 237 */
lose_focus()
{
	active = 0;
	fade(100.0, 30.0);
}
