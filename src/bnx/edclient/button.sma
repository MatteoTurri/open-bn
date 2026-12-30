// /opt0/bn/script/edclient/button.bnx: Small 2.1.0, sc -d0 -t0 -\ -C+ -P+ -;+ -iinclude
// A row of push buttons, one for each data child of its element

#include <core>
#include <bn>

#pragma dynamic 1280

#include "edpage.inc"

#include "wait.inc"

#include "tag.inc"

#include <float>

// Returns the length of the attribute, 0 without the element
get_tag_attr(tag[], id[], attr[], value[], maxlen)
{
	if(0 == tag[0] || 0 == id[0]) {
		return 0;
	}
	new node = domFindTag(domRoot(), tag, id, 0);
	if(node) {
		new len = domGetData(node, attr, value, maxlen);
		if(0 == strcmp(attr, "src") || 0 == strcmp(attr, "href")) { // made full paths
			xmlMakeFullPath(value, maxlen);
		}
		return len;
	}
	return 0;
}

send_focus(obj, target, z_offset, Float:sharp, Float:extra_w, Float:extra_h, Float:move_time, smoothing, blinking)
{
	if(!obj) {
		return;
	}
	SendMessage(obj, TAG("FOC0"), target, TAG(""), z_offset, sharp); // TAG(""): no class
	SendMessage(obj, TAG("FOC1"), extra_w, extra_h, move_time, smoothing);
	SendMessage(obj, TAG("FOC2"), blinking, 0, 0, 0);
}

#include "background.inc"

public g_objManager; // the page, told "CUSR", "PUSH" and "FOCS"
public g_objFocus;
public g_tagParts; // the element, with a data child for each button
new g_bActive;
new g_iFontSize = 15;
new Float:g_flSpacing = 16.0; // between two buttons
new g_iCurrent;
new g_iCount;
new g_objLabels[10];
new g_objPlanes[10];
new g_objPushed; // lit, over the button pressed

main()
{
	Init();
	for(;;) {
		Update();
		sleep;
	}
}

// All the buttons are as large as the largest label needs
Init()
{
	new i;
	new text[64];
	new node;
	new len;

	len = domGetData(g_tagParts, "current", text, 64);
	if(len == 1) {
		g_iCurrent = atoi(text);
	}
	g_iCount = 0;

	// A plane and a label for each button
	for(node = domFirstChild(g_tagParts, ""); node; node = domNext(node, "")) {
		domGetTagName(node, text, 64);
		if(0 != strcmp("data", text)) {
			continue;
		}
		len = domGetData(node, "text_id", text, 64);
		if(0 == len) {
			continue;
		}
		get_tag_attr("TEXT", text, "value", text, 64);
		new Float:tex_margins[4] = {0.5, 0.5, 0.5, 0.5};
		new obj;
		obj = CreatePlane(Self());
		SetColor(obj, 0.0, 0.54, 0.78, 0.0);
		SetOptionI(obj, TAG("ALPH"), BLEND_ADD);
		SetOptionI(obj, TAG("ZSRT"), ZSORT_OVERLAY);
		SetOptionF(obj, TAG("ZOFS"), 1.0);
		SetOptionP(obj, TAG("MGNT"), tex_margins, 4);
		SetTexture(obj, imgGetResource(RES_BUTTON0), 0, -1);
		g_objPlanes[g_iCount] = obj;
		obj = CreateLabel(Self());
		SetPos(obj, 0.0, 0.0, 0.0, 0);
		SetColor(obj, 0.215, 0.708, 0.999, 0.0);
		SetOptionI(obj, TAG("ALPH"), BLEND_ADD);
		SetOptionI(obj, TAG("HALN"), ALIGN_CENTER);
		SetOptionI(obj, TAG("VALN"), ALIGN_CENTER);
		SetOptionI(obj, TAG("FSIZ"), g_iFontSize);
		SetOptionI(obj, TAG("AP64"), 1 * 64); // 64ths of a pixel
		SetOptionI(obj, TAG("KP64"), 1 * 64);
		SetOptionI(obj, TAG("ZSRT"), ZSORT_OVERLAY);
		SetOptionS(obj, TAG("UTF8"), text);
		g_objLabels[g_iCount] = obj;
		g_iCount++;
	}

	g_iCurrent = clamp(g_iCurrent, 0, g_iCount); // NOTE: bug: the last button is g_iCount - 1

	// The largest label, once they are laid out
	new button_w;
	new button_h;
	for(i = 0; i < g_iCount; i++) {
		for(;;) {
			new rect[5];
			GetOptionP(g_objLabels[i], TAG("RECT"), rect, 5);
			if(rect[0]) {
				new label_w = rect[3] >> 6;
				new label_h = rect[4] >> 6;
				button_w = button_w < label_w ? label_w : button_w;
				button_h = button_h < label_h ? label_h : button_h;
				break;
			}
			sleep;
		}
	}

	button_w = button_w + g_iFontSize * 2; // a font size on each side
	button_h = button_h + g_iFontSize;

	// The row, centered
	new Float:row_w;
	row_w = (float(button_w) + g_flSpacing) * float(g_iCount) - g_flSpacing;
	new Float:x;
	x = 0.5 * (-1.0 * row_w) + 0.5 * float(button_w);
	for(i = 0; i < g_iCount; i++) {
		SetPos(g_objLabels[i], x, 0.0, 0.0, 0);
		SetPos(g_objPlanes[i], x, 0.0, 0.0, 0);
		new Float:margins[4]; // square corners, half the short side
		if(float(button_w) > float(button_h)) {
			margins[0] = margins[1] = 0.5 * float(button_h) / float(button_w);
			margins[2] = margins[3] = 0.5;
		} else {
			margins[2] = margins[3] = 0.5 * float(button_w) / float(button_h);
			margins[0] = margins[1] = 0.5;
		}
		SetOptionP(g_objPlanes[i], TAG("MGN"), margins, 4);
		SetScale(g_objPlanes[i], float(button_w), float(button_h), 1.0);
		x = x + (float(button_w) + g_flSpacing);
	}

	for(i = 0; i < g_iCount; i++) {
		AnimColor(g_objLabels[i], 0.215, 0.708, 0.999, 1.0, 200.0, 0.0, ANIM_FUNC_LINEAR);
		AnimColor(g_objPlanes[i], 0.0, 0.54, 0.78, 1.0, 200.0, 0.0, ANIM_FUNC_LINEAR);
	}
	{
		// The lit plane, hidden
		new Float:tex_margins[4] = {0.5, 0.5, 0.5, 0.5};
		new plane;
		plane = CreatePlane(Self());
		SetColor(plane, 0.0, 0.54, 0.78, 0.0);
		SetOptionI(plane, TAG("ALPH"), BLEND_ADD);
		SetOptionI(plane, TAG("ZSRT"), ZSORT_OVERLAY);
		SetOptionF(plane, TAG("ZOFS"), 1.0);
		SetOptionP(plane, TAG("MGNT"), tex_margins, 4);
		new Float:margins[4];
		if(float(button_w) > float(button_h)) {
			margins[0] = margins[1] = 0.5 * float(button_h) / float(button_w);
			margins[2] = margins[3] = 0.5;
		} else {
			margins[2] = margins[3] = 0.5 * float(button_w) / float(button_h);
			margins[0] = margins[1] = 0.5;
		}
		SetOptionP(plane, TAG("MGN"), margins, 4);
		SetScale(plane, float(button_w), float(button_h), 1.0);
		SetTexture(plane, imgGetResource(RES_BUTTON1), 0, -1);
		g_objPushed = plane;
	}
}

Update()
{
	ProcessMessages();
	if(0 == g_bActive) {
		return;
	}
	new pressed;
	PadState(_, pressed, _, _, -1);
	if(pressed & PAD_CIRCLE) {
		new Float:x;
		new Float:y;
		new Float:z;
		play_se(ED_SE_DECIDE);
		GetPos(g_objPlanes[g_iCurrent], x, y, z, 0);

		// The lit plane flashes over the button
		SetPos(g_objPushed, x, y, z, 0);
		AnimColor(g_objPlanes[g_iCurrent], 0.0, 0.54, 0.78, 1.0 * 0.0, 100.0, 0.0, ANIM_FUNC_LINEAR);
		AnimColor(g_objPushed, 0.0, 0.54, 0.78, 1.0 * 1.0, 100.0, 0.0, ANIM_FUNC_LINEAR);
		wait_ms(floatround(100.0, 0));
		AnimColor(g_objPlanes[g_iCurrent], 0.0, 0.54, 0.78, 1.0 * 1.0, 100.0, 0.0, ANIM_FUNC_LINEAR);
		AnimColor(g_objPushed, 0.0, 0.54, 0.78, 1.0 * 0.0, 100.0, 0.0, ANIM_FUNC_LINEAR);
		wait_ms(floatround(100.0, 0));
		SendMessage(g_objManager, TAG("CUSR"), g_iCurrent, 0, 0, 0);
		SendMessage(g_objManager, TAG("PUSH"), 0, TAG("RRGT"), 0, 0);
		g_bActive = 0;
	} else if(pressed & PAD_CROSS) {
		SendMessage(g_objManager, TAG("PUSH"), 0, TAG("RDWN"), 0, 0);
		g_bActive = 0;
	} else if(pressed & PAD_RIGHT) {
		if(g_iCurrent < g_iCount - 1) {
			g_iCurrent = g_iCurrent < g_iCount - 1 ? ++g_iCurrent : g_iCurrent; // redundant as written
			send_focus(g_objFocus, g_objPlanes[g_iCurrent], 0, 0.5, 60.0, 60.0, 150.0, 1, 1);
			play_se(ED_SE_CURSOR);
		} else { // the last one: the focus leaves
			SendMessage(g_objManager, TAG("FOCS"), TAG("RIGT"), 0, 0, 0);
			g_bActive = 0;
		}
	} else if(pressed & PAD_LEFT) {
		if(g_iCurrent > 0) {
			g_iCurrent = g_iCurrent > 0 ? --g_iCurrent : g_iCurrent; // redundant as written
			send_focus(g_objFocus, g_objPlanes[g_iCurrent], 0, 0.5, 60.0, 60.0, 150.0, 1, 1);
			play_se(ED_SE_CURSOR);
		} else { // the first one: the focus leaves
			SendMessage(g_objManager, TAG("FOCS"), TAG("LEFT"), 0, 0, 0);
			g_bActive = 0;
		}
	} else if(pressed & PAD_UP) {
		SendMessage(g_objManager, TAG("FOCS"), TAG("UP"), 0, 0, 0);
		g_bActive = 0;
	} else if(pressed & PAD_DOWN) {
		SendMessage(g_objManager, TAG("FOCS"), TAG("DOWN"), 0, 0, 0);
		g_bActive = 0;
	}
}

ProcessMessages()
{
	new msg;
	new a;
	new Float:b;

	// "FOCS" direction; "FADE" alpha, duration
	while(RecvMessage(msg, a, b)) {
		if(msg == TAG("FOCS")) {
			HandleFocus(a);
		} else if(msg == TAG("FADE")) {
			new Float:alpha = a;
			new Float:duration = b;
			for(new i; i < g_iCount; i++) {
				AnimColor(g_objLabels[i], 0.215, 0.708, 0.999, 1.0 * alpha, duration, 0.0, ANIM_FUNC_LINEAR);
				AnimColor(g_objPlanes[i], 0.0, 0.54, 0.78, 1.0 * alpha, duration, 0.0, ANIM_FUNC_LINEAR);
			}
		} else if(msg == TAG("PUSH")) {
			g_bActive = 1;
		} else if(msg == TAG("CHNG")) {
			g_bActive = 1;
		}
	}
}

HandleFocus(dir)
{
	if(dir == TAG("FOUT")) {
		g_bActive = 0;
		return;
	}
	if(dir == TAG("FRST")) {
	} else if(dir == TAG("RTRN")) {
	}
	send_focus(g_objFocus, g_objPlanes[g_iCurrent], 0, 0.5, 60.0, 60.0, 150.0, 1, 1);
	g_bActive = 1;
}
