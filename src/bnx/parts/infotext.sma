// /opt0/bn/script/parts/infotext.bnx: Small 2.1.0, sc -d0 -t0 -\ -C+ -P+ -;+ -iinclude
// A text box with its argument "text", which follows width, height and "FADE"

#include <core>
#include <bn>

#pragma dynamic 1280

#include "tag.inc"

#include <float>

public manager; // not read
public focus; // not read
new g_textbox;
public Float:width = 200.0;
public Float:height = 200.0;
public Float:meta_alpha = 1.0; // set by "FADE"
new g_laying_out; // hidden until it is laid out

public main()
{
	g_textbox = CreateTextbox(Self());
	SetColor(g_textbox, 1.0, 1.0, 1.0, 0.0);
	SetOptionI(g_textbox, TAG("ZSRT"), ZSORT_BACKGROUND);
	SetOptionI(g_textbox, TAG("HALN"), ALIGN_LEFT);
	SetOptionI(g_textbox, TAG("VALN"), 0); // no effect on a textbox
	SetOptionI(g_textbox, TAG("FSIZ"), 15);
	SetOptionI(g_textbox, TAG("TW64"), floatround(64.0 * width, 0));
	SetOptionI(g_textbox, TAG("TH64"), floatround(64.0 * height, 0));
	SetOptionI(g_textbox, TAG("LS64"), 4 * 64);
	{
		new text[1024];
		GetArg("text", text, 1024);
		SetOptionS(g_textbox, TAG("UTF8"), text);
		g_laying_out = 1;
	}

	new Float:shown_width = width;
	new Float:shown_height = height;
	for(;;) {
		new msg;
		new Float:alpha;
		new Float:duration;
		while(RecvMessage(msg, alpha, duration)) {
			if(msg == TAG("FADE")) {
				meta_alpha = alpha;
				fade(duration, 0.0);
			}
		}

		// Fade in once the text is laid out
		if(g_laying_out) {
			new rect[5];
			GetOptionP(g_textbox, TAG("RECT"), rect, 5);
			if(rect[0]) {
				g_laying_out = 0;
				fade(100.0, 0.0);
			}
		}

		// The size has changed
		if(shown_width != width || shown_height != height) {
			SetOptionI(g_textbox, TAG("TW64"), floatround(64.0 * width, 0));
			SetOptionI(g_textbox, TAG("TH64"), floatround(64.0 * height, 0));
		}
		shown_width = width;
		shown_height = height;
		sleep;
	}
}

fade(Float:duration, Float:delay)
{
	if(!g_laying_out) {
		AnimColor(g_textbox, 1.0, 1.0, 1.0, meta_alpha, duration, delay, ANIM_FUNC_LINEAR);
	}
}
