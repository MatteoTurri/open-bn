// gui/winhelp.bnx: Small 1.8.4, sc -d1 -t0 -\ -C+ -P+ -;+ KIT=5
// The line of help at the bottom of the window

#include <bn>
#pragma dynamic 2000

public manager; // the script that started this one, not read
new g_root;
new g_plane;
new g_textbox;
public Float:width = 320.0;
public Float:height = 32.0;
public Float:meta_alpha = 1.0; // of all of it
public Float:pos_x = 320.0; // in the middle, at the bottom
public Float:pos_y = 370.0;
public Float:pos_z; // always 0
new g_text[512];
new Float:g_red = 1.0;
new Float:g_green = 1.0;
new Float:g_blue = 1.0;
new Float:g_text_width;
new g_changed; // a new text, not laid out
new g_shown;

#include "common.inc"

/* @line 41 */
public main()
{
	new url[256];
	new rect[5];
	new found;
	new Float:pos[3];

	// Parent of the bar, not seen
	g_root = CreatePlane(Self());
	SetPos(g_root, pos_x, pos_y, pos_z, 0);
	SetLocalScale(g_root, width, height, 1.0);
	SetColor(g_root, 0.0, 0.0, 0.0, 0.0);
	SetOptionI(g_root, TAG("ALPH"), BLEND_SUB);
	SetOptionI(g_root, TAG("ZSRT"), 2); // as ZSORT_NONE
	SetOptionF(g_root, TAG("ZOFS"), 0.0);
	SetOptionI(g_root, TAG("FDEG"), 1);

	g_plane = CreatePlane(g_root);
	Hide(g_plane);
	found = get_tag_attr("IMG", "win_help", "src", url, 256);
	assert found;
	// The bar
	load_texture(g_plane, url, 0, 320, 32, PSMCT32);
	SetPos(g_plane, 0.0, 0.0, 0.0, 0);
	SetLocalScale(g_plane, 2.0 * width, 1.0 * height, 1.0);
	SetColor(g_plane, 0.0, 0.0, 0.0, 0.0);
	SetOptionI(g_plane, TAG("ZSRT"), ZSORT_NONE);
	SetOptionF(g_plane, TAG("ZOFS"), 75.0);
	SetOptionI(g_plane, TAG("ALPH"), BLEND_ALPHA);

	GetArg("text", g_text, 512);
	g_textbox = CreateTextbox(g_plane); // the text
	SetColor(g_textbox, g_red, g_green, g_blue, 0.0);
	SetPos(g_textbox, 0.0, 6.0, 0.0, 0);
	SetOptionI(g_textbox, TAG("ZSRT"), ZSORT_OVERLAY);
	SetOptionF(g_textbox, TAG("ZOFS"), 100.0);
	SetOptionI(g_textbox, TAG("HALN"), ALIGN_CENTER);
	SetOptionI(g_textbox, TAG("VALN"), ALIGN_BASELINE);
	SetOptionI(g_textbox, TAG("TW64"), floatround(640.0 * 64.0, 0));
	SetOptionI(g_textbox, TAG("TH64"), floatround(48.0 * 64.0, 0));
	SetOptionI(g_textbox, TAG("LS64"), 4 * 64);
	SetOptionI(g_textbox, TAG("FSIZ"), 15);
	SetOptionS(g_textbox, TAG("UTF8"), g_text);

	for(;;) {
		GetOptionP(g_textbox, TAG("RECT"), rect, 5);
		if(rect[0]) { break; }
		sleep;
	}


	g_changed = 1;
	g_shown = 0;

	for(;;)
	{
		new msg, Float:a, Float:b, Float:c;
		while(RecvMessage(msg, a, b, c)) {
			if(msg == TAG("FRST")) {
				Show(g_plane);
				g_shown = 1;
				meta_alpha = 1.0;
				fade(60.0, 1);
			}
			else if(msg == TAG("FADE")) { // never sent
				meta_alpha = a;
				fade(b, 1);
			}
			else if(msg == TAG("TCOL")) { // color of the text; never sent
				g_red = a;
				g_green = b;
				g_blue = c;
				fade(100.0, 0);
			}
		}
		new text[256];
		while(RecvMessageStr(msg, text, 256)) {
			if(msg == TAG("MSGC")) { // another text
				SetOptionS(g_textbox, TAG("UTF8"), text);
				meta_alpha = 0.0;
				fade(2.0, 0); // goes at once
				g_changed = 1;
			}
		}
		// When it is laid out, in the middle
		if(g_changed) {
			GetOptionP(g_textbox, TAG("RECT"), rect, 5);
			if(rect[0]) {
				if(g_shown) {
					g_text_width = 2.0 + rect[3] / 64.0;
					GetPos(g_textbox, pos[0], pos[1], pos[2], 0);
					SetPos(g_textbox, (0.0 - g_text_width) / 2, pos[1], pos[2], 0);
					g_changed = 0;
					meta_alpha = 1.0;
					fade(100.0, 0);
				}
			}
		}
		sleep;
	}
}

/* @line 145 */
fade(Float:duration, with_plane)
{
	if(with_plane) {
		AnimColor(g_plane, 1.0, 1.0, 1.0, meta_alpha, duration, 0.0, ANIM_FUNC_LINEAR);
	}





	AnimColor(g_textbox, g_red, g_green, g_blue, meta_alpha, duration, 0.0, ANIM_FUNC_LINEAR);
}
