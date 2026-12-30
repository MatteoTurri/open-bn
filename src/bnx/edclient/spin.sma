// /opt0/bn/script/edclient/spin.bnx: Small 2.1.0, sc -d0 -t0 -\ -C+ -P+ -;+ -iinclude
// A number from g_iMin to g_iMax, changed with up and down between two arrows

#include <core>
#include <bn>
#include <float>

#pragma dynamic 1280

#include "edpage.inc"

#include "tag.inc"

// Values of g_iMode
enum
{
	MODE_NAVIGATE, // the focus is on the number
	MODE_EDIT,     // up and down change it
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

#include "misc.inc"

#include "background.inc"

public g_objManager; // the page, told "CHNG", "PUSH", "FOCS" and "GTXT"
public g_objFocus;
public g_iFontSize = 15;
public Float:g_flSpeed = 200.0; // ms of a fade
public g_iPadHelp; // the buttons shown with the focus, besides circle
public g_iFigure; // digits, padded with zeros; 0: as needed
public g_iMin;
public g_iMax;
new g_bActive;
new g_iMode;
new g_szText[64]; // from the argument "text" at first
new g_objLabel;
new g_iValue;
new g_iOldValue; // put back on cross
new g_iArrowBlinks[2];
new g_objArrows[2];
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
	new text[64];
	new found;

	found = GetArg("text", text, 64);
	if(found == 1) {
		copy_string(g_szText, text, 64);
	}
	if(strlen(g_szText) > 0) {
		g_iValue = atoi(g_szText);
	} else { // no argument
		g_iValue = g_iMin;
		FormatValue();
	}
	g_objLabel = CreateValueLabel(Self(), 0.0, 0.0, g_szText);
	AnimColor(g_objLabel, 0.215, 0.708, 0.999, 1.0, g_flSpeed, 0.0, ANIM_FUNC_LINEAR);

	// The arrows, hidden until the edit
	g_objArrows[ARROW_UP] = CreatePlane(Self());
	SetPos(g_objArrows[ARROW_UP], 0.0, -1.0 * (2.0 + 0.5 * (8.0 + float(g_iFontSize))), 0.0, 0);
	SetScale(g_objArrows[ARROW_UP], 17.0, 8.0, 1.0);
	SetColor(g_objArrows[ARROW_UP], 1.0, 1.0, 1.0, 0.0);
	SetRot(g_objArrows[ARROW_UP], 0.0, 0.0, g_flPi, 0, 0);
	SetTexture(g_objArrows[ARROW_UP], imgGetResource(RES_SPIN), 0, -1);
	g_objArrows[ARROW_DOWN] = CreatePlane(Self());
	SetPos(g_objArrows[ARROW_DOWN], 0.0, 2.0 + 0.5 * (8.0 + float(g_iFontSize)), 0.0, 0);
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
			AnimColor(g_objLabel, 0.215, 0.708, 0.999, 1.0 * alpha, duration, 0.0, ANIM_FUNC_LINEAR);
		} else if(msg == TAG("PUSH")) {
			g_bActive = 1;
		} else if(msg == TAG("CHNG")) {
			g_bActive = 1;
		} else if(msg == TAG("GTXT")) {
			SendMessageStr(g_objManager, TAG("GTXT"), g_szText);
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
	send_label_focus2(g_objFocus, g_objLabel, 0, 0.5, 60.0, 60.0, 150.0, 1, 1);
	ShowPadHelp();
	g_bActive = 1;
}

// Circle starts the edit, the others go to the page
UpdateNavigate()
{
	if(g_iPressed & PAD_CIRCLE) {
		SendMessage(g_objManager, TAG("PUSH"), 0, TAG("RRGT"), 0, 0);
		g_bActive = 0;
		g_iMode = MODE_EDIT;
		g_iOldValue = g_iValue;
		if(g_iValue != g_iMax) {
			AnimColor(g_objArrows[ARROW_UP], 1.0, 1.0, 1.0, 1.0, g_flSpeed, 0.0, ANIM_FUNC_LINEAR);
		}
		if(g_iValue != g_iMin) {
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

// Up and down change the number, circle confirms, cross gives up
UpdateEdit()
{
	if(g_iPressed & PAD_CIRCLE) {
		g_iMode = MODE_NAVIGATE;
		for(new i; i < 2; i++) {
			g_iArrowBlinks[i] = BLINK_NONE;
			AnimColor(g_objArrows[i], 1.0, 1.0, 1.0, 0.0, g_flSpeed, 0.0, ANIM_FUNC_LINEAR);
		}
		SendMessage(g_objManager, TAG("CHNG"), 0, 0, 0, 0); // the page asks for the number
		g_bActive = 0;
		play_se(ED_SE_DECIDE);
	} else if(g_iPressed & PAD_CROSS) {
		g_iMode = MODE_NAVIGATE;
		g_iValue = g_iOldValue;
		FormatValue();
		SetOptionS(g_objLabel, TAG("UTF8"), g_szText);
		for(new i; i < 2; i++) {
			g_iArrowBlinks[i] = BLINK_NONE;
			AnimColor(g_objArrows[i], 1.0, 1.0, 1.0, 0.0, g_flSpeed, 0.0, ANIM_FUNC_LINEAR);
		}
		play_se(ED_SE_CANCEL);
	} else if(g_iRepeated & PAD_UP) {
		if(g_iValue < g_iMax) {
			g_iValue++;
			FormatValue();
			SetOptionS(g_objLabel, TAG("UTF8"), g_szText);
			if(g_iValue == g_iMax) { // the end of the range
				g_iArrowBlinks[ARROW_UP] = BLINK_NONE;
				AnimColor(g_objArrows[ARROW_UP], 1.0, 1.0, 1.0, 0.0, g_flSpeed, 0.0, ANIM_FUNC_LINEAR);
			} else {
				BlinkArrow(ARROW_UP);
			}
			AnimColor(g_objArrows[ARROW_DOWN], 1.0, 1.0, 1.0, 1.0, g_flSpeed, 0.0, ANIM_FUNC_LINEAR);
			play_se(ED_SE_CURSOR);
		}
	} else if(g_iRepeated & PAD_DOWN) {
		if(g_iValue > g_iMin) {
			g_iValue--;
			FormatValue();
			SetOptionS(g_objLabel, TAG("UTF8"), g_szText);
			if(g_iValue == g_iMin) {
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

CreateValueLabel(parent, Float:x, Float:y, text[])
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

FormatValue()
{
	new format[64];

	if(0 == g_iFigure) {
		copy_string(format, "%d", 64);
	} else {
		sprintf(format, "%%0%dd", g_iFigure);
	}
	sprintf(g_szText, format, g_iValue);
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

ShowPadHelp()
{
	SetSystemParam(SYS_PADHELP, g_iPadHelp | PADHELP_CIRCLE);
}
