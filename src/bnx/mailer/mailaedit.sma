// /opt0/bn/script/mailer/mailaedit.bnx: Small 2.1.0, sc -d0 -t0 -\ -C+ -P+ -;+ -iinclude
// The editor of an entry of the address book: its name and its address

#include <core>
#include <bn>

#pragma dynamic 1280

#include "mailer.inc"

#include "tag.inc"

#include <float>

// The fields of an entry
const FIELD_NAME = 0;
const FIELD_ADDRESS = 1;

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

#include "text.inc"

// The color of the texts
new Float:g_flTextRed = 0.7843;
new Float:g_flTextGreen = 0.7843;
new Float:g_flTextBlue = 0.7843;

// The color of the title
new Float:g_flTitleRed = 0.902;
new Float:g_flTitleGreen = 0.902;
new Float:g_flTitleBlue = 0.215;
new Float:g_flLabelRed = 0.215;
new Float:g_flLabelGreen = 0.708;
new Float:g_flLabelBlue = 0.999;
new Float:g_flDimAlpha = 0.2;
new Float:g_flBlinkTime = 1200.0; // a step of the blink, in ms
new Float:g_flCursorFadeTime = 600.0;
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

public g_manager; // the mailer page: holds the textures, gets "ACWT"
public g_focus; // not read
public g_active; // reads the pad
public g_blink;
public g_select; // the entry edited, -1 for a new one
public g_line; // the field of the cursor
public g_overwrite; // entry found by "ACHK"
new g_objKeyboard; // while a field is edited
new g_objTitle;
new g_objCursor; // the frame on the field
new g_objGrids[2];
new g_objLabels[2];
new g_objTexts[2];
new g_szValues[2][32]; // the name and the address
new g_bBrighten; // the blink goes up

main()
{
	new value[16];
	new Float:pos[3];
	new Float:grid_w;
	new Float:grid_h;
	new Float:line_h;
	new mode; // AEDIT_*

	if(GetArg("mode", value, 16)) {
		mode = atoi(value);
	}

	// The title
	get_group_tag_attr2("AEDIT", "HEAD", 0, "folder_x", value, 16);
	pos[0] = atof(value);
	get_group_tag_attr2("AEDIT", "HEAD", 0, "folder_y", value, 16);
	pos[1] = atof(value);
	get_group_tag_attr2("AEDIT", "HEAD", 0, "folder_z", value, 16);
	pos[2] = atof(value);
	get_tag_attr("TEXT", "msgmailer_addredit_title", "value", value, 16);
	g_objTitle = CreateLabel(Self());
	SetPos(g_objTitle, pos[0], pos[1], pos[2], 0);
	SetColor(g_objTitle, g_flTitleRed, g_flTitleGreen, g_flTitleBlue, 0.0);
	SetOptionI(g_objTitle, TAG("HALN"), ALIGN_CENTER);
	SetOptionI(g_objTitle, TAG("VALN"), ALIGN_CENTER);
	SetOptionI(g_objTitle, TAG("FSIZ"), 17);
	SetOptionI(g_objTitle, TAG("ZSRT"), ZSORT_OVERLAY);
	SetOptionS(g_objTitle, TAG("UTF8"), value);
	new grid_tex = GetPubVar(g_manager, "g_txAddrEditGrid");

	// The backgrounds of the fields
	get_group_tag_attr2("AEDIT", "HEAD", 0, "bg_x", value, 16);
	pos[0] = atof(value);
	get_group_tag_attr2("AEDIT", "HEAD", 0, "bg_y", value, 16);
	pos[1] = atof(value);
	get_group_tag_attr2("AEDIT", "HEAD", 0, "bg_z", value, 16);
	pos[2] = atof(value);
	get_group_tag_attr2("AEDIT", "HEAD", 0, "line_height", value, 16);
	line_h = atof(value);
	grid_w = GetPubVar(g_manager, "g_AddrEdGridWidth");
	grid_h = GetPubVar(g_manager, "g_AddrEdGridHeight");
	for(new i; i < 2; i++) {
		g_objGrids[i] = CreatePlane(Self());
		SetPos(g_objGrids[i], pos[0], pos[1] + line_h * i, pos[2], 0);
		SetScale(g_objGrids[i], grid_w, grid_h, 0.0);
		SetColor(g_objGrids[i], 1.0, 1.0, 1.0, 0.0);
		SetTexture(g_objGrids[i], grid_tex, 0, -1);
		SetOptionI(g_objGrids[i], TAG("ZSRT"), ZSORT_OVERLAY);
		SetOptionI(g_objGrids[i], TAG("ALPH"), BLEND_ADD);
	}

	new frame_tex = GetPubVar(g_manager, "g_txAddrEdit");

	// The cursor
	g_objCursor = CreatePlane3x3(Self());
	SetPos(g_objCursor, 60.0 + pos[0], 0.0, 0.0, 0);
	SetColor(g_objCursor, 1.0, 1.0, 1.0, 0.0);
	SetTexture(g_objCursor, frame_tex, 0, -1);
	SetOptionI(g_objCursor, TAG("ZSRT"), ZSORT_OVERLAY);
	SetOptionF(g_objCursor, TAG("ZOFS"), -1.0);
	SetOptionI(g_objCursor, TAG("ALPH"), BLEND_ADD);
	grid_w = GetPubVar(g_manager, "g_AddrEditWidth");
	grid_h = GetPubVar(g_manager, "g_AddrEditHeight");
	SetScale(g_objCursor, 405.0, 32.0, 0.0);
	{
		new Float:margins[4]; // corners of 5 pixels
		margins[0] = 5.0 / grid_w;
		margins[1] = 5.0 / grid_w;
		margins[2] = 5.0 / grid_h;
		margins[3] = 5.0 / grid_h;
		SetOptionP(g_objCursor, TAG("MGNT"), margins, 4);
		margins[0] = 5.0 / 405.0;
		margins[1] = 5.0 / 405.0;
		margins[2] = 5.0 / 32.0;
		margins[3] = 5.0 / 32.0;
		SetOptionP(g_objCursor, TAG("MGN"), margins, 4);
	}

	// The names of the fields
	get_group_tag_attr2("AEDIT", "HEAD", 0, "index_x", value, 16);
	pos[0] = atof(value);
	get_group_tag_attr2("AEDIT", "HEAD", 0, "index_y", value, 16);
	pos[1] = atof(value);
	get_group_tag_attr2("AEDIT", "HEAD", 0, "index_z", value, 16);
	pos[2] = atof(value);
	for(new i; i < 2; i++) {
		if(FIELD_NAME == i) {
			get_tag_attr("TEXT", "msgmailer_addredit_item_name", "value", value, 16);
		} else {
			get_tag_attr("TEXT", "msgmailer_addredit_item_addr", "value", value, 16);
		}
		g_objLabels[i] = CreateLabel(Self());
		SetPos(g_objLabels[i], pos[0], pos[1] + line_h * i, pos[2], 0);
		SetColor(g_objLabels[i], g_flLabelRed, g_flLabelGreen, g_flLabelBlue, 0.0);
		SetOptionS(g_objLabels[i], TAG("UTF8"), value);
		SetOptionI(g_objLabels[i], TAG("HALN"), ALIGN_CENTER);
		SetOptionI(g_objLabels[i], TAG("VALN"), ALIGN_CENTER);
		SetOptionI(g_objLabels[i], TAG("FSIZ"), 15);
		SetOptionI(g_objLabels[i], TAG("ZSRT"), ZSORT_OVERLAY);
	}

	// The texts of the fields
	get_group_tag_attr2("AEDIT", "HEAD", 0, "text_x", value, 16);
	pos[0] = atof(value);
	get_group_tag_attr2("AEDIT", "HEAD", 0, "text_y", value, 16);
	pos[1] = atof(value);
	get_group_tag_attr2("AEDIT", "HEAD", 0, "text_z", value, 16);
	pos[2] = atof(value);
	for(new i; i < 2; i++) {
		g_objTexts[i] = CreateLabel(Self());
		SetPos(g_objTexts[i], pos[0], pos[1] + line_h * i, pos[2], 0);
		SetColor(g_objTexts[i], g_flTextRed, g_flTextGreen, g_flTextBlue, 0.0);
		SetOptionI(g_objTexts[i], TAG("HALN"), ALIGN_LEFT);
		SetOptionI(g_objTexts[i], TAG("VALN"), ALIGN_CENTER);
		SetOptionI(g_objTexts[i], TAG("FSIZ"), 15);
		SetOptionI(g_objTexts[i], TAG("ZSRT"), ZSORT_OVERLAY);
		SetOptionI(g_objTexts[i], TAG("W64 "), floatround(405.0 - 16.0, 0) * 64);
	}

	if(AEDIT_NEW != mode) {
		LoadEntry();
	}
	MoveCursor(FIELD_NAME);
	g_line = FIELD_NAME;
	sleep;

	// Fade in and take the focus
	SendMessage(Self(), TAG("FADE"), TAG("IN"), 0, 0, 0);
	SendMessage(Self(), TAG("FOCS"), TAG("IN"), 0, 0, 0);
	SendMessage(g_manager, TAG("SHWT"), 0, 0, 0, 0);
	for(;;) {
		new held;
		new pressed;
		new released;
		new repeated;
		if(g_active) {
			PadState(held, pressed, released, repeated, -1);
		}
		if(repeated & PAD_UP && g_line == FIELD_ADDRESS) {
			sndSePlay(SE_CURSOR);
			g_line = FIELD_NAME;
			MoveCursor(g_line);
			SetBlink(1);
		} else if(repeated & PAD_DOWN && FIELD_NAME == g_line) {
			sndSePlay(SE_CURSOR);
			g_line = FIELD_ADDRESS;
			MoveCursor(g_line);
			SetBlink(1);
		} else if(pressed & PAD_CIRCLE) {
			EditLine(g_line);
		}
		new msg;
		new what;
		new arg;
		new extra;

		// From main: "FOCS", "BLNK", "FADE" and "ACT"
		while(RecvMessage(msg, what, arg, extra)) {
			if(msg == TAG("FOCS")) {
				if(what == TAG("IN")) {
					SetActive(1);
				} else if(what == TAG("OUT")) {
					SetActive(0);
				}
			} else if(msg == TAG("BLNK")) {
				if(what == TAG("IN")) {
					SetBlink(1);
				} else if(what == TAG("OUT")) {
					SetBlink(0);
				}
			} else if(msg == TAG("FADE")) {
				if(what == TAG("IN")) {
					FadeIn();
				} else if(what == TAG("OUT")) {
					FadeOut();
				} else if(what == TAG("DIM")) {
					FadeDim();
				}
			} else if(msg == TAG("ACT")) {
				if(what == TAG("ACHK")) { // checks the entry, gives AEDIT_CHECK_*
					new result;
					if(!strlen(g_szValues[FIELD_NAME]) && !strlen(g_szValues[FIELD_ADDRESS]) && mode == AEDIT_NEW) {
						result = AEDIT_CHECK_EMPTY; // nothing to save
					} else if(!strlen(g_szValues[FIELD_ADDRESS])) {
						result = AEDIT_CHECK_NOADDR;
					} else {
						if((g_overwrite = mx_CheckAddr(g_select, g_szValues[FIELD_ADDRESS])) >= 0) {
							result = AEDIT_CHECK_EXISTS; // another entry has the address
						}
					}
					SendMessage(g_manager, TAG("ACWT"), result, 0, 0, 0);
				} else if(what == TAG("AEDT")) { // stores the entry
					mx_SetAddr2(g_select, g_szValues[FIELD_NAME], g_szValues[FIELD_ADDRESS]);
					SendMessage(g_manager, TAG("ACWT"), 0, 0, 0, 0);
				} else if(what == TAG("ANEW")) { // adds it
					mx_SetAddr2(-1, g_szValues[FIELD_NAME], g_szValues[FIELD_ADDRESS]);
					SendMessage(g_manager, TAG("ACWT"), 0, 0, 0, 0);
				} else if(what == TAG("AORW")) { // replaces the one found by "ACHK"
					mx_SetAddr2(g_overwrite, g_szValues[FIELD_NAME], g_szValues[FIELD_ADDRESS]);
					if(g_select >= 0) {
						mx_RemoveAddr(g_select); // the old entry goes
						if(g_overwrite > 0 && g_overwrite > g_select) {
							g_overwrite--; // it has moved up by one
						}
					}
					SendMessage(g_manager, TAG("ACWT"), g_overwrite, 0, 0, 0);
				}
			}
		}

		new text[32];

		// From mailaddrskb, with the text
		while(RecvMessageStr(msg, text, 32)) {
			if(msg == TAG("FNIS")) { // confirmed
				FinishEdit(g_line, text, 1);
			} else if(msg == TAG("FNIB")) { // cancelled
				FinishEdit(g_line, text, 0);
			}
		}

		// The blink of the cursor
		if(g_blink) {
			if(ANIM_DONE == AnimGetState(g_objCursor, ANIM_COLOR)) {
				new Float:color[4];
				new Float:alpha = 1.0;
				if(!g_bBrighten) {
					alpha = 0.5;
				}
				GetColor(g_objCursor, color[0], color[1], color[2], color[3]);
				AnimColor(g_objCursor, color[0], color[1], color[2], alpha, g_flBlinkTime, 0.0, ANIM_FUNC_LINEAR);
				g_bBrighten = g_bBrighten ^ 1;
			}
		}

		sleep;
	}

	return;
}

FadeItems(Float:alpha, Float:duration, Float:delay)
{
	new Float:color[4];

	for(new i; i < 2; i++) {
		// The backgrounds are half as bright
		GetColor(g_objGrids[i], color[0], color[1], color[2], color[3]);
		AnimColor(g_objGrids[i], color[0], color[1], color[2], 0.5 * alpha, duration, delay, ANIM_FUNC_LINEAR);
		GetColor(g_objLabels[i], color[0], color[1], color[2], color[3]);
		AnimColor(g_objLabels[i], color[0], color[1], color[2], alpha, duration, delay, ANIM_FUNC_LINEAR);
		GetColor(g_objTexts[i], color[0], color[1], color[2], color[3]);
		AnimColor(g_objTexts[i], color[0], color[1], color[2], alpha, duration, delay, ANIM_FUNC_LINEAR);
	}
	GetColor(g_objTitle, color[0], color[1], color[2], color[3]);
	AnimColor(g_objTitle, color[0], color[1], color[2], alpha, duration, delay, ANIM_FUNC_LINEAR);
}

FadeIn()
{
	FadeItems(1.0, float(400), 0.0);
}

FadeOut()
{
	FadeItems(0.0, float(400), 0.0);
}

FadeDim()
{
	FadeItems(g_flDimAlpha, float(400), 0.0);
}

MoveCursor(line)
{
	new Float:grid_pos[3];
	GetPos(g_objGrids[line], grid_pos[0], grid_pos[1], grid_pos[2], 0);
	new Float:pos[3];
	GetPos(g_objCursor, pos[0], pos[1], pos[2], 0);
	SetPos(g_objCursor, pos[0], grid_pos[1], pos[2], 0);
}

SetBlink(on)
{
	Hide(g_objCursor);
	if(on) {
		g_blink = 1;
		g_bBrighten = 0;
		Show(g_objCursor);
		new Float:color[4];
		GetColor(g_objCursor, color[0], color[1], color[2], color[3]);
		if(color[3]) {
			SetColor(g_objCursor, color[0], color[1], color[2], 0.5); // the low end of the blink
		}
		AnimColor(g_objCursor, color[0], color[1], color[2], 1.0, g_flCursorFadeTime, 0.0, ANIM_FUNC_SLOWER);
	} else {
		g_blink = 0;
	}
}

SetActive(active)
{
	if(active) {
		SetSystemParam(SYS_PADHELP, PADHELP_CIRCLE | PADHELP_CROSS);
		g_active = 1;
	} else {
		g_active = 0;
	}
}

// Opens the software keyboard on the field
EditLine(line)
{
	SetActive(0);
	SetBlink(0);
	new args[32];
	g_objKeyboard = CreateNull(Self());
	if(FIELD_NAME == line) {
		sprintf(args, "mode=%d;input=%d;opt=%d;type=%d;limit=%d;line=%d;", SKB_KEYBOARD_HIRAGANA, SKB_INPUT_DEFAULT, 0,
				SKB_LENGTH_BYTES, 128, line);
	} else { // no kana in an address
		sprintf(args, "mode=%d;input=%d;opt=%d;type=%d;limit=%d;line=%d;", SKB_KEYBOARD_ALPHANUMERIC, SKB_INPUT_DIRECT,
				SKB_LOCK_INPUT_MODE | SKB_HALF_WIDTH, SKB_LENGTH_BYTES, 128, line);
	}
	AttachScript(g_objKeyboard, _, "mailaddrskb", args);
	SetPubVar(g_objKeyboard, "g_manager", Self());
	SetPubVar(g_objKeyboard, "g_manager2", g_manager);
	SetOptionI(g_objKeyboard, TAG("ZSRT"), ZSORT_OVERLAY);
	SendMessageStr(g_objKeyboard, TAG("INIT"), g_szValues[line]);
}

// Keeps text on ok; gives the pad back
FinishEdit(line, text[], ok)
{
	if(ok) {
		SetOptionS(g_objTexts[line], TAG("UTF8"), text);
		copy_string(g_szValues[line], text, 32);
	}
	SetColor(g_objCursor, 1.0, 1.0, 1.0, 0.5);
	Destroy(g_objKeyboard);
	SetActive(1);
	SetBlink(1);
}

LoadEntry()
{
	copy_string(g_szValues[FIELD_NAME], "", 128);
	copy_string(g_szValues[FIELD_ADDRESS], "", 128);
	if(mx_CountAddr()) {
		new text[32];
		mx_GetAddrName(g_select, text, 128);
		SetOptionS(g_objTexts[FIELD_NAME], TAG("UTF8"), text);
		copy_string(g_szValues[FIELD_NAME], text, 32);
		mx_GetAddrAddr(g_select, text, 128);
		SetOptionS(g_objTexts[FIELD_ADDRESS], TAG("UTF8"), text);
		copy_string(g_szValues[FIELD_ADDRESS], text, 32);
	}
}

#include "mailsync.inc"
