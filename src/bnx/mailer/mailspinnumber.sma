// /opt0/bn/script/mailer/mailspinnumber.bnx: Small 2.1.0, sc -d0 -t0 -\ -C+ -P+ -;+ -iinclude
// A number of the mailer settings, changed with up and down

#include <core>
#include <bn>
#include <float>

#pragma dynamic 1280

#include "wait.inc"

#include "tag.inc"

new Float:g_flPi = 3.141592;

// The arrows
const ARROW_UP = 0;   // above the number
const ARROW_DOWN = 1; // below the number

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

#include "text.inc"

send_focus(obj, target, z_offset, Float:sharp, Float:extra_w, Float:extra_h, Float:move_time, smoothing, blinking)
{
	if(!obj) {
		return;
	}
	SendMessage(obj, TAG("FOC0"), target, TAG(""), z_offset, sharp); // TAG(""): no class
	SendMessage(obj, TAG("FOC1"), extra_w, extra_h, move_time, smoothing);
	SendMessage(obj, TAG("FOC2"), blinking, 0, 0, 0);
}

#include "misc.inc"

// The color of the title
new Float:g_flTitleRed = 0.902;
new Float:g_flTitleGreen = 0.902;
new Float:g_flTitleBlue = 0.215;
new Float:g_flLabelRed = 0.215;
new Float:g_flLabelGreen = 0.708;
new Float:g_flLabelBlue = 0.999;
new Float:g_flDimAlpha = 0.2;
new g_iSizeSteps[7] = {8, 16, 32, 64, 128, 256, 512}; // in KB
new g_iItemCount;
new g_szItemId[64];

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

public g_manager; // the mailer page: gets "SHWT"
public g_focus; // the focus plane, moved onto the number
public g_active; // reads the pad
public g_select; // the value chosen, read by main
public g_cursor; // the number shown, or its index
new g_iMaxValue;
new g_iMinValue;
new g_objTitle;
new g_objPrefix;
new g_objNumber;
new g_objSuffix;
new g_objArrows[2];
new g_iArrowBlinks[2]; // frames left of the blink
new g_bUseSteps; // the number is an index of g_iSizeSteps

main()
{
	new value[256];
	new Float:pos[3];

	GetArg("max", value, 256);
	g_iMaxValue = atoi(value);
	GetArg("min", value, 256);
	g_iMinValue = atoi(value);
	GetArg("sel", value, 256);
	g_select = g_cursor = atoi(value);
	g_bUseSteps = 0;
	if(GetArg("flg", value, 256)) {
		g_select = g_iSizeSteps[g_cursor];
		g_bUseSteps = 1;
	}

	// The title
	get_group_tag_attr2("SEDIT", "HEAD", 0, "folder_x", value, 256);
	pos[0] = atof(value);
	get_group_tag_attr2("SEDIT", "HEAD", 0, "folder_y", value, 256);
	pos[1] = atof(value);
	get_group_tag_attr2("SEDIT", "HEAD", 0, "folder_z", value, 256);
	pos[2] = atof(value);
	g_objTitle = CreateLabel(Self());
	SetPos(g_objTitle, pos[0], pos[1], pos[2], Disp2D(0));
	SetColor(g_objTitle, g_flTitleRed, g_flTitleGreen, g_flTitleBlue, 0.0);
	SetOptionI(g_objTitle, TAG("HALN"), ALIGN_CENTER);
	SetOptionI(g_objTitle, TAG("VALN"), ALIGN_CENTER);
	SetOptionI(g_objTitle, TAG("FSIZ"), 17);
	SetOptionI(g_objTitle, TAG("ZSRT"), ZSORT_OVERLAY);
	if(GetArg("label", value, 256)) {
		SetOptionS(g_objTitle, TAG("UTF8"), value);
	}

	// The text before the number
	get_group_tag_attr2("SEDIT", "HEAD", 0, "spin_x", value, 256);
	pos[0] = atof(value);
	get_group_tag_attr2("SEDIT", "HEAD", 0, "spin_y", value, 256);
	pos[1] = atof(value);
	get_group_tag_attr2("SEDIT", "HEAD", 0, "spin_z", value, 256);
	pos[2] = atof(value);
	g_objPrefix = CreateLabel(Self());
	SetPos(g_objPrefix, pos[0] - 38.0, pos[1], pos[2], 0);
	SetColor(g_objPrefix, g_flLabelRed, g_flLabelGreen, g_flLabelBlue, 0.0);
	SetOptionI(g_objPrefix, TAG("HALN"), ALIGN_RIGHT);
	SetOptionI(g_objPrefix, TAG("VALN"), ALIGN_CENTER);
	SetOptionI(g_objPrefix, TAG("FSIZ"), 15);
	SetOptionI(g_objPrefix, TAG("ZSRT"), ZSORT_OVERLAY);
	if(GetArg("top", value, 256)) {
		SetOptionS(g_objPrefix, TAG("UTF8"), value);
	}

	// The number
	g_objNumber = CreateLabel(Self());
	SetPos(g_objNumber, pos[0], pos[1], pos[2], 0);
	SetColor(g_objNumber, g_flLabelRed, g_flLabelGreen, g_flLabelBlue, 0.0);
	SetOptionI(g_objNumber, TAG("HALN"), ALIGN_RIGHT);
	SetOptionI(g_objNumber, TAG("VALN"), ALIGN_CENTER);
	SetOptionI(g_objNumber, TAG("FSIZ"), 15);
	SetOptionI(g_objNumber, TAG("ZSRT"), ZSORT_OVERLAY);

	// The text after it
	g_objSuffix = CreateLabel(Self());
	SetPos(g_objSuffix, pos[0], pos[1], pos[2], 0);
	SetColor(g_objSuffix, g_flLabelRed, g_flLabelGreen, g_flLabelBlue, 0.0);
	SetOptionI(g_objSuffix, TAG("HALN"), 4); // not a horizontal one: to the left
	SetOptionI(g_objSuffix, TAG("VALN"), ALIGN_CENTER);
	SetOptionI(g_objSuffix, TAG("FSIZ"), 15);
	SetOptionI(g_objSuffix, TAG("ZSRT"), ZSORT_OVERLAY);
	if(GetArg("end", value, 256)) {
		SetOptionS(g_objSuffix, TAG("UTF8"), value);
	}
	ShowValue();
	ShowArrows();
	sleep;

	// Fade in and take the focus
	SendMessage(Self(), TAG("FADE"), TAG("IN"), 0, 0, 0);
	SendMessage(Self(), TAG("FOCS"), TAG("IN"), 0, 0, 0);
	SendMessage(Self(), TAG("BLNK"), TAG("IN"), 0, 0, 0);
	SendMessage(g_manager, TAG("SHWT"), 0, 0, 0, 0);
	for(;;) {
		new held;
		new pressed;
		new repeated;
		if(g_active) {
			PadState(held, pressed, _, repeated, -1);
		}

		static refocus;
		static last_held; // the buttons of the last frame
		static held_count; // grows while they stay the same
		if(last_held == held) {
			copy_string(value, "", 256);
			GetArg("spd", value, 256);
			held_count = held_count + atoi(value);
		} else {
			held_count = 0;
		}
		last_held = held;
		new step = held_count / FrameRate() + 1; // "spd" more every second
		if(repeated & PAD_UP) {
			if(IncreaseValue(step)) {
				BlinkArrow(ARROW_UP);
			}
			refocus = 1;
		} else if(repeated & PAD_DOWN) {
			if(DecreaseValue(step)) {
				BlinkArrow(ARROW_DOWN);
			}
			refocus = 1;
		}

		if(g_active && refocus) {
			send_label_focus2(g_focus, g_objNumber, 0, 0.5, 60.0, 60.0, 70.0, 1, 1);
			refocus = 0;
		}
		new msg;
		new what;
		new arg;

		// From main: "FOCS" and "FADE"
		while(RecvMessage(msg, what, arg)) {
			if(msg == TAG("FOCS")) {
				if(what == TAG("IN")) {
					SetSystemParam(SYS_PADHELP, PADHELP_CIRCLE | PADHELP_CROSS);
					g_active = 1;
					refocus = 1;
				} else if(what == TAG("OUT")) {
					g_active = 0;
					send_focus(g_focus, 0, 0, 0.5, 60.0, 60.0, 150.0, 1, 1);
				}
			} else if(msg == TAG("BLNK")) {
				if(what == TAG("IN")) {
				} else if(what == TAG("OUT")) {
				}
			} else if(msg == TAG("FADE")) {
				if(what == TAG("IN")) {
					FadeIn();
				} else if(what == TAG("OUT")) {
					FadeOut();
				} else if(what == TAG("DIM")) {
					FadeDim();
				}
			}
		}

		UpdateArrowBlinks();
		sleep;
	}

	return;
}

FadeLabels(Float:alpha, Float:duration, Float:delay)
{
	new Float:color[4];

	GetColor(g_objNumber, color[0], color[1], color[2], color[3]);
	AnimColor(g_objNumber, color[0], color[1], color[2], alpha, duration, delay, ANIM_FUNC_LINEAR);
	GetColor(g_objPrefix, color[0], color[1], color[2], color[3]);
	AnimColor(g_objPrefix, color[0], color[1], color[2], alpha, duration, delay, ANIM_FUNC_LINEAR);
	GetColor(g_objSuffix, color[0], color[1], color[2], color[3]);
	AnimColor(g_objSuffix, color[0], color[1], color[2], alpha, duration, delay, ANIM_FUNC_LINEAR);
	GetColor(g_objTitle, color[0], color[1], color[2], color[3]);
	AnimColor(g_objTitle, color[0], color[1], color[2], alpha, duration, delay, ANIM_FUNC_LINEAR);
}

FadeIn()
{
	FadeLabels(1.0, float(400), 0.0);
}

// Also removes the arrows
FadeOut()
{
	FadeLabels(0.0, float(400), 0.0);
	for(new i; i < 2; i++) {
		Destroy(g_objArrows[i]);
		g_objArrows[i] = 0;
	}
}

FadeDim()
{
	FadeLabels(g_flDimAlpha, float(400), 0.0);
}

ShowValue()
{
	new text[8];

	if(g_bUseSteps) {
		sprintf(text, "%d", g_iSizeSteps[g_cursor]);
	} else {
		sprintf(text, "%d", g_cursor);
	}
	SetOptionS(g_objNumber, TAG("UTF8"), text);
}

new Float:g_flArrowYs[2] = {-14.0, 14.0}; // from the number

// Returns 0 if the step went past the maximum
IncreaseValue(step)
{
	new moved = 1;

	g_cursor = g_cursor + step;
	if(g_cursor > g_iMaxValue) {
		g_cursor = g_iMaxValue;
		moved = 0;
	} else {
		sndSePlay(SE_CURSOR);
	}
	if(g_bUseSteps) {
		g_select = g_iSizeSteps[g_cursor];
	} else {
		g_select = g_cursor;
	}
	ShowValue();
	return moved;
}

// Returns 0 if the step went past the minimum
DecreaseValue(step)
{
	new moved = 1;

	g_cursor = g_cursor - step;
	if(g_cursor < g_iMinValue) {
		g_cursor = g_iMinValue;
		moved = 0;
	} else {
		sndSePlay(SE_CURSOR);
	}
	if(g_bUseSteps) {
		g_select = g_iSizeSteps[g_cursor];
	} else {
		g_select = g_cursor;
	}
	ShowValue();
	return moved;
}

// Creates them the first time
ShowArrows()
{
	if(!g_objArrows[ARROW_UP]) {
		g_objArrows[ARROW_UP] = CreatePlane(Self());
		SetPos(g_objArrows[ARROW_UP], -10.0, g_flArrowYs[ARROW_UP], 0.0, g_objNumber);
		SetScale(g_objArrows[ARROW_UP], 17.0, 8.0, 1.0);
		SetColor(g_objArrows[ARROW_UP], 1.0, 1.0, 1.0, 0.0);
		SetRot(g_objArrows[ARROW_UP], 0.0, 0.0, g_flPi, 0, 0); // the same texture, turned
		SetTexture(g_objArrows[ARROW_UP], imgGetResource(RES_SPIN), 0, -1);
	}

	if(!g_objArrows[ARROW_DOWN]) {
		g_objArrows[ARROW_DOWN] = CreatePlane(Self());
		SetPos(g_objArrows[ARROW_DOWN], -10.0, g_flArrowYs[ARROW_DOWN], 0.0, g_objNumber);
		SetScale(g_objArrows[ARROW_DOWN], 17.0, 8.0, 1.0);
		SetColor(g_objArrows[ARROW_DOWN], 1.0, 1.0, 1.0, 0.0);
		SetTexture(g_objArrows[ARROW_DOWN], imgGetResource(RES_SPIN), 0, -1);
	}

	AnimColor(g_objArrows[ARROW_UP], 1.0, 1.0, 1.0, 1.0, float(400), 0.0, ANIM_FUNC_LINEAR);
	AnimColor(g_objArrows[ARROW_DOWN], 1.0, 1.0, 1.0, 1.0, float(400), 0.0, ANIM_FUNC_LINEAR);
}

BlinkArrow(index)
{
	if(!g_iArrowBlinks[index]) { // not blinking yet
		index = clamp(index, 0, 1);
		g_iArrowBlinks[index] = ms_to_frames(100) * 2; // out and in, 100 ms each
		AnimColor(g_objArrows[index], 1.0, 1.0, 1.0, 0.0, float(100), 0.0, ANIM_FUNC_LINEAR);
	}
}

UpdateArrowBlinks()
{
	for(new i; i < 2; i++) {
		if(g_objArrows[i] && g_iArrowBlinks[i]) {
			g_iArrowBlinks[i]--;
			if(g_iArrowBlinks[i] == ms_to_frames(100)) { // half way: in again
				AnimColor(g_objArrows[i], 1.0, 1.0, 1.0, 1.0, float(100), 0.0, ANIM_FUNC_LINEAR);
			}
		}
	}
}
