// /opt0/bn/script/game/progress_window.bnx: Small 2.1.0, sc -d0 -t0 -\ -C+ -P+ -;+ -iinclude
// A progress bar with a message, a percentage and a cancel button, as parts/progress_window

#include <core>
#include <bn>

#pragma dynamic 1280

#include "wait.inc"

#include "tag.inc"

#include <float>

send_focus(obj, target, z_offset, Float:sharp, Float:extra_w, Float:extra_h, Float:move_time, smoothing, blinking)
{
	if(!obj) {
		return;
	}
	SendMessage(obj, TAG("FOC0"), target, TAG(""), z_offset, sharp); // TAG(""): no class
	SendMessage(obj, TAG("FOC1"), extra_w, extra_h, move_time, smoothing);
	SendMessage(obj, TAG("FOC2"), blinking, 0, 0, 0);
}

public manager; // not read
public focus;
public progress; // 0 to 100
public progress2; // another value for the percent format
public Float:width = 400.0;
public Float:height = 260.0;
public Float:red;
public Float:green = 0.2353;
public Float:blue = 0.3922;
new g_defocus;
new g_base;
new g_window;
new g_glow;
new g_progress_bar;
new g_message;
new g_cancel_button;
new g_cancel_label;
new g_percent;
new g_has_cancel = 1;
new g_has_percent = 1;

#include "string.inc"

#include "misc.inc"

main()
{
	new message[64];

	GetArg("msg", message, 64);
	new cancel_label[8];
	GetArg("cancel", cancel_label, 8);
	new percent_format[8];
	GetArg("percent", percent_format, 8);
	if(!strcmp(cancel_label, "")) { // no label: no button
		g_has_cancel = 0;
	}
	if(!strcmp(percent_format, "")) { // no format: no percentage
		g_has_percent = 0;
	}

	// Blur and darken the page
	g_defocus = CreateDefocus(Self());
	SetColor(g_defocus, 1.0, 1.0, 1.0, 0.0);
	SetOptionI(g_defocus, TAG("LEVL"), 3);
	SetOptionI(g_defocus, TAG("ZSRT"), ZSORT_OVERLAY);
	SetOptionF(g_defocus, TAG("ZOFS"), -3.0);
	g_base = CreatePlane(g_defocus);
	SetLocalScale(g_base, 2.0 * width, 2.0 * height, 1.0);
	SetColor(g_base, 1.0, 1.0, 1.0, 0.0);
	SetOptionI(g_base, TAG("ZSRT"), ZSORT_OVERLAY);
	SetOptionF(g_base, TAG("ZOFS"), -2.0);
	SetOptionI(g_base, TAG("ALPH"), BLEND_KEEP);

	// The window
	g_window = CreatePlane3x3(g_base);
	SetScale(g_window, width, height, 1.0);
	SetColor(g_window, red, green, blue, 0.0);
	SetTexture(g_window, imgGetResource(RES_WINDOW1), 0, -1);
	SetOptionI(g_window, TAG("ZSRT"), ZSORT_OVERLAY);
	SetOptionF(g_window, TAG("ZOFS"), -1.0);
	SetOptionI(g_window, TAG("ALPH"), BLEND_ADD);
	{
		new Float:tex_margins[4] = {0.5, 0.5, 0.5, 0.5};
		SetOptionP(g_window, TAG("MGNT"), tex_margins, 4);
		new Float:margins[4];

		// Corners of 64 pixels
		margins[0] = margins[1] = 0.5 * 128.0 / width;
		margins[2] = margins[3] = 0.5 * 128.0 / height;
		SetOptionP(g_window, TAG("MGN"), margins, 4);
	}

	// The glow of the focus on the window
	g_glow = CreatePlane(g_window);
	SetPos(g_glow, 0.3, -0.2, 0.0, 0);
	SetScale(g_glow, 2.0, 2.0, 1.0);
	SetColor(g_glow, 0.0, 0.0, 0.0, 0.0);
	SetTexture(g_glow, imgGetResource(RES_DOT), 0, -1);
	SetOptionI(g_glow, TAG("ZSRT"), ZSORT_OVERLAY);
	SetOptionI(g_glow, TAG("ALPH"), BLEND_ADD | BLEND_DEST_ALPHA);

	// The message
	g_message = create_button_label(g_defocus, 0.0, -30.0);
	SetColor(g_message, 1.0, 1.0, 1.0, 0.0);
	SetOptionS(g_message, TAG("UTF8"), message);

	// Wait until it is laid out
	for(new rect[5];;) {
		GetOptionP(g_message, TAG("RECT"), rect, 5);
		if(rect[0]) {
			break;
		}
		sleep;
	}

	// The progress bar
	g_progress_bar = CreateNull(g_defocus);
	SetOptionI(g_progress_bar, TAG("ZSRT"), ZSORT_OVERLAY);
	AttachScript(g_progress_bar, _, "progress_bar");
	SetPubVar(g_progress_bar, "manager", Self());
	SetPubVar(g_progress_bar, "progress", 0);

	// The cancel button
	if(g_has_cancel) {
		g_cancel_button = create_button_textured(g_defocus, 0.0, 90.0);
		g_cancel_label = create_button_label(g_defocus, 0.0, 90.0);
		SetColor(g_cancel_label, 0.215, 0.708, 0.999, 0.0);
		SetOptionS(g_cancel_label, TAG("UTF8"), cancel_label);
		SetOptionI(g_cancel_label, TAG("ALPH"), BLEND_ADD);
	}

	// The percentage
	if(g_has_percent) {
		new percent_text[8];
		sprintf(percent_text, percent_format, 0, 0);
		g_percent = create_button_label(g_defocus, 0.0, 30.0);
		SetColor(g_percent, 1.0, 1.0, 1.0, 0.0);
		SetOptionS(g_percent, TAG("UTF8"), percent_text);
	}

	// Fade in
	sndSePlay(SE_DIALOG_OPEN);
	fade_window(1.0, 300.0);
	AnimColor(g_defocus, 0.35, 0.35, 0.35, 1.0, 300.0, 0.0, ANIM_FUNC_LINEAR);
	wait_ms(300);
	hide_pad_help();
	if(g_has_cancel) {
		send_focus(focus, g_cancel_button, 0, 0.5, 60.0, 60.0, 150.0, 1, 1);
	}
	for(;;) {
		if(g_has_cancel) {
			new pressed;
			PadState(_, pressed, _, _, -1);
			if(pressed & PAD_CIRCLE) { // cancelled
				sndSePlay(SE_DECIDE);
				SetPubVar(g_progress_bar, "progress", progress);
				break;
			}
		}

		// The glow mirrors the focus
		if(focus) {
			new Float:focus_pos[3];
			GetPos(focus, focus_pos[0], focus_pos[1], focus_pos[2], g_window);
			SetPos(g_glow, -focus_pos[0], focus_pos[1], 0.0, 0);
			new Float:focus_alpha;
			GetColor(focus, _, _, _, focus_alpha);
			AnimColor(g_glow, 0.5 * focus_alpha, 0.5 * focus_alpha, 0.5 * focus_alpha, 1.0, 100.0, 0.0,
					ANIM_FUNC_LINEAR);
		}

		if(g_has_percent) {
			new percent_text[8];
			sprintf(percent_text, percent_format, progress, progress2);
			SetOptionS(g_percent, TAG("UTF8"), percent_text);
		}

		SetPubVar(g_progress_bar, "progress", progress);
		if(progress >= 100) { // done
			break;
		}
		sleep;
	}

	// Fade out
	send_focus(focus, 0, 0, 0.5, 60.0, 60.0, 150.0, 1, 1);
	fade_window(0.0, 300.0);
	AnimColor(g_defocus, 1.0, 1.0, 1.0, 0.0, 300.0, 0.0, ANIM_FUNC_LINEAR);
	wait_ms(300);
	return;
}

fade_window(Float:alpha, Float:duration)
{
	AnimColor(g_window, red, green, blue, alpha, duration, 0.0, ANIM_FUNC_LINEAR);
	AnimColor(g_message, 1.0, 1.0, 1.0, alpha, duration, 0.0, ANIM_FUNC_LINEAR);
	if(g_has_cancel) {
		AnimColor(g_cancel_button, 1.0, 1.0, 1.0, alpha, duration, 0.0, ANIM_FUNC_LINEAR);
	}
	if(g_has_cancel) {
		AnimColor(g_cancel_label, 1.0, 1.0, 1.0, alpha, duration, 0.0, ANIM_FUNC_LINEAR);
	}
	if(g_has_percent) {
		AnimColor(g_percent, 1.0, 1.0, 1.0, alpha, duration, 0.0, ANIM_FUNC_LINEAR);
	}
}

hide_pad_help()
{
	SetSystemParam(SYS_PADHELP, 0);
}
