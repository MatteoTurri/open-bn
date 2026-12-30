// /opt0/bn/script/edclient/birthday_set.bnx: Small 2.1.0, sc -d0 -t0 -\ -C+ -P+ -;+ -iinclude
// A date of a form, YYYYMMDD, edited a field at a time

#include <core>
#include <bn>
#include <float>

#pragma dynamic 1280

#include "edpage.inc"

#include "tag.inc"

// Values of g_iMode
enum
{
	MODE_NAVIGATE, // the focus is on the date
	MODE_EDIT,     // the focus is on a field
};

// The values of g_iField and the indexes of the arrays
enum
{
	FIELD_YEAR,
	FIELD_MONTH,
	FIELD_DAY,
};

// The indexes of g_objArrows and g_iArrowBlinks
const ARROW_UP = 0;
const ARROW_DOWN = 1;

// g_iArrowBlinks: an arrow blinks when the value moves its way
enum
{
	BLINK_NONE,
	BLINK_FADE_IN,
	BLINK_FADE_OUT,
};

new Float:g_flPi = 3.141592;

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

send_focus2(obj, target, z_offset, Float:sharp, Float:extra_w, Float:extra_h, Float:move_time, smoothing, blinking)
{
	if(!obj) {
		return;
	}
	SendMessage(obj, TAG("FOC0"), target, TAG(""), z_offset, sharp); // TAG(""): no class
	SendMessage(obj, TAG("FOC1"), extra_w, extra_h, move_time, smoothing);
	SendMessage(obj, TAG("FOC2"), blinking, 0, 0, 0);
}

#include "misc.inc"

#include "dom.inc"

#include "background.inc"

public g_objManager; // the page, told "CHNG", "PUSH", "FOCS" and "GTXT"
public g_objFocus;
public g_tagParts; // the element, with a param for each field
public g_iPadHelp = PADHELP_CIRCLE | PADHELP_CROSS;
new g_bActive;
new g_iMode;
new g_iField;
new Float:g_flSpeed = 200.0; // ms of a fade
new g_iFontSize = 15;
new g_objDate; // as large as the date, for the focus
new g_objFields[3];
new g_iValues[3];
new g_iOldValues[3]; // put back on cross
new g_iMins[3];
new g_iMaxs[3];
new g_iDigits[3]; // padded with zeros
new g_szText[64]; // YYYYMMDD, from the argument "text"
new g_szFields[3][16];
new g_iArrowBlinks[2]; // BLINK_*
new g_objArrows[2]; // above and below the field
new g_iRepeated;
new g_iPressed;

main()
{
	Init();
	for(;;) {
		Update();
		sleep;
	}
}

Init()
{
	new value[64];
	new found;

	SystemCommand(SYSCMD_WIPE_ON_FREE); // personal data: wiped at the end
	found = GetArg("text", value, 64);
	if(found == 1) {
		copy_string(g_szText, value, 64);
	}

	// The fields, YYYY MM DD
	copy_substring(g_szFields[FIELD_YEAR], 0, g_szText, 0, 4, 16);
	copy_substring(g_szFields[FIELD_MONTH], 0, g_szText, 4, 2, 16);
	copy_substring(g_szFields[FIELD_DAY], 0, g_szText, 6, 2, 16);
	new Float:x;
	new Float:y;
	new Float:box_w;
	new Float:box_h;
	new param;

	// The object for the focus
	x = 0.0;
	y = 0.0;
	box_w = float(g_iFontSize);
	box_h = float(g_iFontSize);
	found = domGetData(g_tagParts, "w", value, 64);
	if(found == 1) {
		box_w = atof(value);
	}
	found = domGetData(g_tagParts, "h", value, 64);
	if(found == 1) {
		box_h = atof(value);
	}
	x = x + 0.5 * box_w;
	g_objDate = CreateNull(Self());
	SetPos(g_objDate, x, y, 0.0, 0);
	SetLocalScale(g_objDate, box_w, box_h, 1.0);

	// The year
	param = find_child_tag(g_tagParts, "param", "type", "year");
	x = 0.0;
	y = 0.0;
	found = domGetData(param, "x", value, 64);
	if(found == 1) {
		x = atof(value);
	}
	found = domGetData(param, "y", value, 64);
	if(found == 1) {
		y = atof(value);
	}
	found = domGetData(param, "min", value, 64);
	if(found == 1) {
		g_iMins[FIELD_YEAR] = atoi(value);
	}
	found = domGetData(param, "max", value, 64);
	if(found == 1) {
		g_iMaxs[FIELD_YEAR] = atoi(value);
	}
	g_objFields[FIELD_YEAR] = CreateFieldLabel(Self(), x, y, g_szFields[FIELD_YEAR]);
	AnimColor(g_objFields[FIELD_YEAR], 0.215, 0.708, 0.999, 1.0, g_flSpeed, 0.0, ANIM_FUNC_LINEAR);

	// The month
	param = find_child_tag(g_tagParts, "param", "type", "month");
	x = 0.0;
	y = 0.0;
	found = domGetData(param, "x", value, 64);
	if(found == 1) {
		x = atof(value);
	}
	found = domGetData(param, "y", value, 64);
	if(found == 1) {
		y = atof(value);
	}
	found = domGetData(param, "min", value, 64);
	if(found == 1) {
		g_iMins[FIELD_MONTH] = atoi(value);
	}
	found = domGetData(param, "max", value, 64);
	if(found == 1) {
		g_iMaxs[FIELD_MONTH] = atoi(value);
	}
	g_objFields[FIELD_MONTH] = CreateFieldLabel(Self(), x, y, g_szFields[FIELD_MONTH]);
	AnimColor(g_objFields[FIELD_MONTH], 0.215, 0.708, 0.999, 1.0, g_flSpeed, 0.0, ANIM_FUNC_LINEAR);

	// The day
	param = find_child_tag(g_tagParts, "param", "type", "day");
	x = 0.0;
	y = 0.0;
	found = domGetData(param, "x", value, 64);
	if(found == 1) {
		x = atof(value);
	}
	found = domGetData(param, "y", value, 64);
	if(found == 1) {
		y = atof(value);
	}
	found = domGetData(param, "min", value, 64);
	if(found == 1) {
		g_iMins[FIELD_DAY] = atoi(value);
	}
	found = domGetData(param, "max", value, 64);
	if(found == 1) {
		g_iMaxs[FIELD_DAY] = atoi(value);
	}
	g_objFields[FIELD_DAY] = CreateFieldLabel(Self(), x, y, g_szFields[FIELD_DAY]);
	AnimColor(g_objFields[FIELD_DAY], 0.215, 0.708, 0.999, 1.0, g_flSpeed, 0.0, ANIM_FUNC_LINEAR);

	// The numbers and their digits
	g_iValues[FIELD_YEAR] = atoi(g_szFields[FIELD_YEAR]);
	g_iValues[FIELD_MONTH] = atoi(g_szFields[FIELD_MONTH]);
	g_iValues[FIELD_DAY] = atoi(g_szFields[FIELD_DAY]);
	g_iDigits[FIELD_YEAR] = 4;
	g_iDigits[FIELD_MONTH] = 2;
	g_iDigits[FIELD_DAY] = 2;

	// The arrows, hidden until the edit
	g_objArrows[ARROW_UP] = CreatePlane(Self());
	SetPos(g_objArrows[ARROW_UP], -2.0, -1.0 * (2.0 + 0.5 * (8.0 + float(g_iFontSize))), 0.0, 0);
	SetScale(g_objArrows[ARROW_UP], 17.0, 8.0, 1.0);
	SetColor(g_objArrows[ARROW_UP], 1.0, 1.0, 1.0, 0.0);
	SetRot(g_objArrows[ARROW_UP], 0.0, 0.0, g_flPi, 0, 0);
	SetTexture(g_objArrows[ARROW_UP], imgGetResource(RES_SPIN), 0, -1);
	g_objArrows[ARROW_DOWN] = CreatePlane(Self());
	SetPos(g_objArrows[ARROW_DOWN], -2.0, 2.0 + 0.5 * (8.0 + float(g_iFontSize)), 0.0, 0);
	SetScale(g_objArrows[ARROW_DOWN], 17.0, 8.0, 1.0);
	SetColor(g_objArrows[ARROW_DOWN], 1.0, 1.0, 1.0, 0.0);
	SetTexture(g_objArrows[ARROW_DOWN], imgGetResource(RES_SPIN), 0, -1);
}

Update()
{
	ProcessMessages();
	UpdateArrowBlinks();
	if(0 == g_bActive) {
		return;
	}
	PadState(_, g_iPressed, _, g_iRepeated, -1);
	switch(g_iMode) {
		case MODE_NAVIGATE: {
			UpdateNavigate();
		}
		case MODE_EDIT: {
			UpdateEdit();
		}
		default: {
		}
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
			for(new i; i < 3; i++) {
				AnimColor(g_objFields[i], 0.215, 0.708, 0.999, 1.0 * alpha, duration, 0.0, ANIM_FUNC_LINEAR);
			}
		} else if(msg == TAG("PUSH")) { // the page gives the pad back
			g_bActive = 1;
		} else if(msg == TAG("CHNG")) {
			g_bActive = 1;
		} else if(msg == TAG("GTXT")) { // the page asks for the text
			SendMessageStr(g_objManager, TAG("GTXT"), g_szText);
		}
	}
}

HandleFocus(dir)
{
	if(dir == TAG("FOUT")) { // the focus leaves
		g_bActive = 0;
		return;
	}
	if(dir == TAG("FRST")) {
	} else if(dir == TAG("RTRN")) {
	}
	send_focus2(g_objFocus, g_objDate, 0, 0.5, 60.0, 60.0, 150.0, 1, 1);
	ShowPadHelp();
	g_bActive = 1;
}

ShowPadHelp()
{
	SetSystemParam(SYS_PADHELP, g_iPadHelp);
}

// Circle starts the edit, the others go to the page
UpdateNavigate()
{
	if(g_iPressed & PAD_CIRCLE) {
		g_iMode = MODE_EDIT;
		send_label_focus2(g_objFocus, g_objFields[g_iField], 0, 0.5, 60.0, 60.0, 150.0, 1, 1);
		for(new i; i < 3; i++) {
			g_iOldValues[i] = g_iValues[i];
		}

		// The arrows go above and below the field
		new Float:x;
		GetPos(g_objFields[g_iField], x, _, _, 0);
		SetPos(g_objArrows[ARROW_UP], -2.0 + x, -1.0 * (2.0 + 0.5 * (8.0 + float(g_iFontSize))), 0.0, 0);
		SetPos(g_objArrows[ARROW_DOWN], -2.0 + x, 2.0 + 0.5 * (8.0 + float(g_iFontSize)), 0.0, 0);
		if(g_iValues[g_iField] == g_iMaxs[g_iField]) {
			AnimColor(g_objArrows[ARROW_UP], 1.0, 1.0, 1.0, 0.0, g_flSpeed, 0.0, ANIM_FUNC_LINEAR);
		} else {
			AnimColor(g_objArrows[ARROW_UP], 1.0, 1.0, 1.0, 1.0, g_flSpeed, 0.0, ANIM_FUNC_LINEAR);
		}
		if(g_iValues[g_iField] == g_iMins[g_iField]) {
			AnimColor(g_objArrows[ARROW_DOWN], 1.0, 1.0, 1.0, 0.0, g_flSpeed, 0.0, ANIM_FUNC_LINEAR);
		} else {
			AnimColor(g_objArrows[ARROW_DOWN], 1.0, 1.0, 1.0, 1.0, g_flSpeed, 0.0, ANIM_FUNC_LINEAR);
		}
		play_se(ED_SE_DECIDE);
	} else if(g_iPressed & PAD_CROSS) {
		SendMessage(g_objManager, TAG("PUSH"), 0, TAG("RDWN"), 0, 0);
		g_bActive = 0;
	} else if(g_iPressed & PAD_RIGHT) {
		SendMessage(g_objManager, TAG("FOCS"), TAG("RIGT"), 0, 0, 0);
		g_bActive = 0;
	} else if(g_iPressed & PAD_LEFT) {
		SendMessage(g_objManager, TAG("FOCS"), TAG("LEFT"), 0, 0, 0);
		g_bActive = 0;
	} else if(g_iPressed & PAD_UP) {
		SendMessage(g_objManager, TAG("FOCS"), TAG("UP"), 0, 0, 0);
		g_bActive = 0;
	} else if(g_iPressed & PAD_DOWN) {
		SendMessage(g_objManager, TAG("FOCS"), TAG("DOWN"), 0, 0, 0);
		g_bActive = 0;
	}
}

// Left and right choose the field, up and down change it
UpdateEdit()
{
	new text[64];

	if(g_iPressed & PAD_CIRCLE) {
		g_iMode = MODE_NAVIGATE;
		for(new i; i < 2; i++) {
			g_iArrowBlinks[i] = BLINK_NONE;
			AnimColor(g_objArrows[i], 1.0, 1.0, 1.0, 0.0, g_flSpeed, 0.0, ANIM_FUNC_LINEAR);
		}
		send_focus2(g_objFocus, g_objDate, 0, 0.5, 60.0, 60.0, 150.0, 1, 1);

		// g_iValues is its first cell, the year
		sprintf(g_szText, "%04d%02d%02d", g_iValues, g_iValues[FIELD_MONTH], g_iValues[FIELD_DAY]);
		SendMessage(g_objManager, TAG("CHNG"), 0, 0, 0, 0); // the page asks for the date
		g_bActive = 0;
		play_se(ED_SE_DECIDE);
	} else if(g_iPressed & PAD_CROSS) {
		g_iMode = MODE_NAVIGATE;
		for(new i; i < 2; i++) {
			g_iArrowBlinks[i] = BLINK_NONE;
			AnimColor(g_objArrows[i], 1.0, 1.0, 1.0, 0.0, g_flSpeed, 0.0, ANIM_FUNC_LINEAR);
		}
		for(new i; i < 3; i++) {
			g_iValues[i] = g_iOldValues[i];
			if(0 == g_iDigits[i]) { // never reached: the digits are 4 or 2
				copy_string(text, "%d", 64);
			} else {
				sprintf(text, "%%0%dd", g_iDigits[i]);
			}
			sprintf(text, text, g_iValues[i]);
			SetOptionS(g_objFields[i], TAG("UTF8"), text);
		}

		send_focus2(g_objFocus, g_objDate, 0, 0.5, 60.0, 60.0, 150.0, 1, 1);
		play_se(ED_SE_CANCEL);
	} else if(g_iRepeated & PAD_RIGHT) {
		if(g_iField < FIELD_DAY) {
			// NOTE: bug: a blinking arrow comes back even at the end
			g_iField++;
			send_label_focus2(g_objFocus, g_objFields[g_iField], 0, 0.5, 60.0, 60.0, 150.0, 1, 1);
			new Float:x;
			GetPos(g_objFields[g_iField], x, _, _, 0);

			// The arrows follow in 100 ms
			AnimMoveLine(g_objArrows[ARROW_UP], -2.0 + x, -1.0 * (2.0 + 0.5 * (8.0 + float(g_iFontSize))), 0.0, 100.0,
					0.0, ANIM_FUNC_LINEAR);
			AnimMoveLine(g_objArrows[ARROW_DOWN], -2.0 + x, 2.0 + 0.5 * (8.0 + float(g_iFontSize)), 0.0, 100.0, 0.0,
					ANIM_FUNC_LINEAR);
			if(g_iValues[g_iField] == g_iMaxs[g_iField]) {
				AnimColor(g_objArrows[ARROW_UP], 1.0, 1.0, 1.0, 0.0, g_flSpeed, 0.0, ANIM_FUNC_LINEAR);
			} else {
				AnimColor(g_objArrows[ARROW_UP], 1.0, 1.0, 1.0, 1.0, g_flSpeed, 0.0, ANIM_FUNC_LINEAR);
			}
			if(g_iValues[g_iField] == g_iMins[g_iField]) {
				AnimColor(g_objArrows[ARROW_DOWN], 1.0, 1.0, 1.0, 0.0, g_flSpeed, 0.0, ANIM_FUNC_LINEAR);
			} else {
				AnimColor(g_objArrows[ARROW_DOWN], 1.0, 1.0, 1.0, 1.0, g_flSpeed, 0.0, ANIM_FUNC_LINEAR);
			}
			play_se(ED_SE_CURSOR);
		}
	} else if(g_iRepeated & PAD_LEFT) {
		if(g_iField > FIELD_YEAR) {
			g_iField--;
			send_label_focus2(g_objFocus, g_objFields[g_iField], 0, 0.5, 60.0, 60.0, 150.0, 1, 1);
			new Float:x;
			GetPos(g_objFields[g_iField], x, _, _, 0);
			AnimMoveLine(g_objArrows[ARROW_UP], -2.0 + x, -1.0 * (2.0 + 0.5 * (8.0 + float(g_iFontSize))), 0.0, 100.0,
					0.0, ANIM_FUNC_LINEAR);
			AnimMoveLine(g_objArrows[ARROW_DOWN], -2.0 + x, 2.0 + 0.5 * (8.0 + float(g_iFontSize)), 0.0, 100.0, 0.0,
					ANIM_FUNC_LINEAR);
			if(g_iValues[g_iField] == g_iMaxs[g_iField]) {
				AnimColor(g_objArrows[ARROW_UP], 1.0, 1.0, 1.0, 0.0, g_flSpeed, 0.0, ANIM_FUNC_LINEAR);
			} else {
				AnimColor(g_objArrows[ARROW_UP], 1.0, 1.0, 1.0, 1.0, g_flSpeed, 0.0, ANIM_FUNC_LINEAR);
			}
			if(g_iValues[g_iField] == g_iMins[g_iField]) {
				AnimColor(g_objArrows[ARROW_DOWN], 1.0, 1.0, 1.0, 0.0, g_flSpeed, 0.0, ANIM_FUNC_LINEAR);
			} else {
				AnimColor(g_objArrows[ARROW_DOWN], 1.0, 1.0, 1.0, 1.0, g_flSpeed, 0.0, ANIM_FUNC_LINEAR);
			}
			play_se(ED_SE_CURSOR);
		}
	} else if(g_iRepeated & PAD_UP) {
		if(g_iValues[g_iField] < g_iMaxs[g_iField]) {
			g_iValues[g_iField]++;
			if(0 == g_iDigits[g_iField]) { // never reached
				copy_string(text, "%d", 64);
			} else {
				sprintf(text, "%%0%dd", g_iDigits[g_iField]);
			}
			sprintf(text, text, g_iValues[g_iField]);
			SetOptionS(g_objFields[g_iField], TAG("UTF8"), text);
			if(g_iValues[g_iField] == g_iMaxs[g_iField]) { // the end of the range
				g_iArrowBlinks[ARROW_UP] = BLINK_NONE;
				AnimColor(g_objArrows[ARROW_UP], 1.0, 1.0, 1.0, 0.0, g_flSpeed, 0.0, ANIM_FUNC_LINEAR);
			} else {
				BlinkArrow(ARROW_UP);
			}
			AnimColor(g_objArrows[ARROW_DOWN], 1.0, 1.0, 1.0, 1.0, g_flSpeed, 0.0, ANIM_FUNC_LINEAR);
			play_se(ED_SE_CURSOR);
		}
	} else if(g_iRepeated & PAD_DOWN) {
		if(g_iValues[g_iField] > g_iMins[g_iField]) {
			g_iValues[g_iField]--;
			if(0 == g_iDigits[g_iField]) { // never reached
				copy_string(text, "%d", 64);
			} else {
				sprintf(text, "%%0%dd", g_iDigits[g_iField]);
			}
			sprintf(text, text, g_iValues[g_iField]);
			SetOptionS(g_objFields[g_iField], TAG("UTF8"), text);
			if(g_iValues[g_iField] == g_iMins[g_iField]) {
				g_iArrowBlinks[ARROW_DOWN] = BLINK_NONE;
				AnimColor(g_objArrows[ARROW_DOWN], 1.0, 1.0, 1.0, 0.0, g_flSpeed, 0.0, ANIM_FUNC_LINEAR);
			} else {
				BlinkArrow(ARROW_DOWN);
			}
			AnimColor(g_objArrows[ARROW_UP], 1.0, 1.0, 1.0, 1.0, g_flSpeed, 0.0, ANIM_FUNC_LINEAR);
			play_se(ED_SE_CURSOR);
		}
	}
}

CreateFieldLabel(parent, Float:x, Float:y, text[])
{
	new label;

	label = CreateLabel(parent);
	SetPos(label, x, y, 0.0, 0);
	SetColor(label, 0.215, 0.708, 0.999, 0.0);
	SetOptionI(label, TAG("ALPH"), BLEND_ADD);
	SetOptionI(label, TAG("HALN"), ALIGN_CENTER);
	SetOptionI(label, TAG("VALN"), ALIGN_CENTER);
	SetOptionI(label, TAG("FSIZ"), g_iFontSize);
	SetOptionS(label, TAG("UTF8"), text);
	return label;
}

// Fades the arrow out, and UpdateArrowBlinks back in
BlinkArrow(index)
{
	if(BLINK_NONE != g_iArrowBlinks[index]) {
		return;
	}
	g_iArrowBlinks[index] = BLINK_FADE_OUT;
	AnimColor(g_objArrows[index], 1.0, 1.0, 1.0, 0.0, 100.0, 0.0, ANIM_FUNC_LINEAR);
}

UpdateArrowBlinks()
{
	for(new i; i < 2; i++) {
		if(BLINK_NONE == g_iArrowBlinks[i]) {
			continue;
		}
		if(ANIM_DONE == AnimGetState(g_objArrows[i], ANIM_COLOR)) {
			if(g_iArrowBlinks[i] == BLINK_FADE_OUT) {
				g_iArrowBlinks[i] = BLINK_FADE_IN;
				AnimColor(g_objArrows[i], 1.0, 1.0, 1.0, 1.0, 100.0, 0.0, ANIM_FUNC_LINEAR);
			} else if(g_iArrowBlinks[i] == BLINK_FADE_IN) { // the blink is over
				g_iArrowBlinks[i] = BLINK_NONE;
			}
		}
	}
}
