// /opt0/bn/script/mailer/maildlgnobtn.bnx: Small 2.1.0, sc -d0 -t0 -\ -C+ -P+ -;+ -iinclude
// A mailer message box without buttons, which the cross button closes

#include <core>
#include <bn>

#pragma dynamic 1280

#include "wait.inc"

#include "tag.inc"

#include <float>

// The color of the texts
new Float:g_flTextRed = 0.7843;
new Float:g_flTextGreen = 0.7843;
new Float:g_flTextBlue = 0.7843;
new g_iItemCount;
new g_szItemId[64];

is_packed(str[])
{
	return str[0] <= 0 || str[0] > 255; // a packed string has more in a cell
}

// maxlen is in cells
copy_string(dest[], src[], maxlen)
{
	new len = strlen(src) + 1;

	if(is_packed(src)) {
		len = (len + 3) / 4; // four characters in a cell
	}
	len = min(len, maxlen);
	for(new i; i < len; i++) {
		dest[i] = src[i];
	}
}

// Appends the ids of the leaves without a text to ids; not used
CollectItemIds(node, ids[][])
{
	new tag_name[16];

	domGetTagName(node, tag_name, 16); // not read
	g_szItemId[0] = 0;
	domGetData(node, "id", g_szItemId, 64);
	static text[256];
	text[0] = 0;
	domGetData(node, _, text, 256);
	if(0 == domFirstChild(node)) {
		if(0 == strlen(text)) {
			sprintf(ids[g_iItemCount++], "%s", g_szItemId);
		}
	} else {
		for(new child = domFirstChild(node); child; child = domNext(child)) {
			CollectItemIds(child, ids);
		}
	}
}

new g_iItemIndex; // not read
new g_szFindId[64];

// Sets g_iItemIndex to the place of id among those leaves; not used
FindItemIndex(node, id[])
{
	new tag_name[16];

	domGetTagName(node, tag_name, 16); // not read
	g_szFindId[0] = 0;
	domGetData(node, "id", g_szFindId, 64);
	static text[256];
	text[0] = 0;
	domGetData(node, _, text, 256);
	if(0 == domFirstChild(node)) {
		if(0 == strlen(text)) {
			if(!strcmp(g_szFindId, id)) {
				g_iItemIndex = g_iItemCount;
			}
			g_iItemCount++;
		}
	} else {
		for(new child = domFirstChild(node); child; child = domNext(child)) {
			FindItemIndex(child, id);
		}
	}
}

public manager; // the mailer page, told when it is ready
public focus; // the focus plane, which the glow follows
public Float:width = 400.0; // size of the window, in pixels
public Float:height = 260.0;
public Float:red;
public Float:green = 0.2353;
public Float:blue = 0.3922;
new g_objBase;
new g_objWindow;
new g_objGlow;
new g_objMessage;
new g_bMessageShown;
public dlg_active; // cleared by the cross button
public dlg_enable; // 1 while it is shown
public pad_active; // set by "FOCS"

#include "misc.inc"

main()
{
	new message[128];

	GetArg("msg", message, 128);
	new ok_label[8]; // not read
	if(!GetArg("ok", ok_label, 8)) {
		copy_string(ok_label, "OK", 8);
	}

	// The base, which draws nothing
	g_objBase = CreatePlane(Self());
	SetLocalScale(g_objBase, 2.0 * width, 2.0 * height, 1.0);
	SetColor(g_objBase, 1.0, 1.0, 1.0, 0.0);
	SetOptionI(g_objBase, TAG("ZSRT"), ZSORT_OVERLAY);
	SetOptionF(g_objBase, TAG("ZOFS"), -2.0);
	SetOptionI(g_objBase, TAG("ALPH"), BLEND_KEEP);
	Hide(g_objBase);

	// The window
	g_objWindow = CreatePlane3x3(g_objBase);
	SetScale(g_objWindow, width, height, 1.0);
	SetColor(g_objWindow, red, green, blue, 0.0);
	SetTexture(g_objWindow, imgGetResource(RES_WINDOW1), 0, -1);
	SetOptionI(g_objWindow, TAG("ZSRT"), ZSORT_OVERLAY);
	SetOptionF(g_objWindow, TAG("ZOFS"), -1.0);
	SetOptionI(g_objWindow, TAG("ALPH"), BLEND_ADD);
	{
		new Float:tex_margins[4] = {0.5, 0.5, 0.5, 0.5};
		SetOptionP(g_objWindow, TAG("MGNT"), tex_margins, 4);
		new Float:margins[4];

		// Corners of 64 pixels
		margins[0] = margins[1] = 0.5 * 128.0 / width;
		margins[2] = margins[3] = 0.5 * 128.0 / height;
		SetOptionP(g_objWindow, TAG("MGN"), margins, 4);
		Hide(g_objWindow);
	}

	// The glow of the focus on the window
	g_objGlow = CreatePlane(g_objWindow);
	SetPos(g_objGlow, 0.3, -0.2, 0.0, 0);
	SetScale(g_objGlow, 2.0, 2.0, 1.0);
	SetColor(g_objGlow, 0.0, 0.0, 0.0, 0.0);
	SetTexture(g_objGlow, imgGetResource(RES_DOT), 0, -1);
	SetOptionI(g_objGlow, TAG("ZSRT"), ZSORT_OVERLAY);
	SetOptionI(g_objGlow, TAG("ALPH"), BLEND_ADD | BLEND_DEST_ALPHA);
	Hide(g_objGlow);

	// The message, hidden until it is laid out
	g_objMessage = create_message_text(Self(), floatround(width - 64.0, 0), floatround(height - 48.0, 0));
	SetOptionS(g_objMessage, TAG("UTF8"), message);
	SetColor(g_objMessage, g_flTextRed, g_flTextGreen, g_flTextBlue, 0.0);
	Hide(g_objMessage);
	sleep;
	SendMessage(manager, TAG("DGWT"), 0, 0, 0, 0); // ready
	sndSePlay(SE_DIALOG_OPEN);
	pad_active = dlg_enable = 0;
	for(;;) {
		new msg;
		new what;
		new Float:duration;

		// "FADE" (IN, IN2 or OUT, ms); "FOCS" (IN or OUT)
		while(RecvMessage(msg, what, duration)) {
			if(msg == TAG("FADE")) {
				new Float:fade_time = duration;
				if(what == TAG("IN")) {
					ShowPadHelp();
					Show(g_objBase);
					Show(g_objWindow);
					Show(g_objGlow);
					Show(g_objMessage);
					FadeWindow(1.0, fade_time);
					wait_ms(floatround(fade_time, 0));
					dlg_enable = 1;
				} else if(what == TAG("IN2")) { // without the pad help
					SetSystemParam(SYS_PADHELP, 0);
					Show(g_objBase);
					Show(g_objWindow);
					Show(g_objGlow);
					Show(g_objMessage);
					FadeWindow(1.0, fade_time);
					wait_ms(floatround(fade_time, 0));
					dlg_enable = 1;
				} else if(what == TAG("OUT")) {
					FadeWindow(0.0, fade_time);
					AnimColor(g_objMessage, g_flTextRed, g_flTextGreen, g_flTextBlue, 0.0, fade_time, 0.0,
							ANIM_FUNC_LINEAR);
					wait_ms(floatround(fade_time, 0));
					dlg_enable = 0;
				}
			} else if(msg == TAG("FOCS")) {
				if(what == TAG("IN")) {
					pad_active = 1; // the cross can close it
				} else if(what == TAG("OUT")) {
					pad_active = 0;
				}
			}
		}

		if(dlg_enable) {
			{
				new pressed;
				if(pad_active) { // else pressed stays 0
					PadState(_, pressed, _, _, -1);
				}
				if(pressed & PAD_CROSS) {
					sndSePlay(SE_CANCEL);
					dlg_active = 0;
				}
			}

			// The glow mirrors the focus
			if(focus) {
				new Float:focus_pos[3];
				GetPos(focus, focus_pos[0], focus_pos[1], focus_pos[2], g_objWindow);
				SetPos(g_objGlow, -focus_pos[0], focus_pos[1], 0.0, 0);
				new Float:focus_alpha;
				GetColor(focus, _, _, _, focus_alpha);
				AnimColor(g_objGlow, 0.5 * focus_alpha, 0.5 * focus_alpha, 0.5 * focus_alpha, 1.0, 100.0, 0.0,
						ANIM_FUNC_LINEAR);
			}

			// Center the message once it is laid out
			if(!g_bMessageShown) {
				new rect[5]; // flag, x, y, width, height
				GetOptionP(g_objMessage, TAG("RECT"), rect, 5);
				if(rect[0]) {
					g_bMessageShown = 1;
					SetPos(g_objMessage, 0.5 * -float(rect[3] >> 6), -8.0 - 0.5 * float(rect[4] >> 6), 0.0, 0);
					AnimColor(g_objMessage, g_flTextRed, g_flTextGreen, g_flTextBlue, 1.0, 100.0, 0.0,
							ANIM_FUNC_LINEAR);
				}
			}
		}

		sleep;
	}

	return;
}

FadeWindow(Float:alpha, Float:duration)
{
	AnimColor(g_objWindow, red, green, blue, alpha, duration, 0.0, ANIM_FUNC_LINEAR);
}

ShowPadHelp()
{
	SetSystemParam(SYS_PADHELP, PADHELP_CROSS);
}
