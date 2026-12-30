// /opt0/bn/script/mailer/mailseditrecept.bnx: Small 2.1.0, sc -d0 -t0 -\ -C+ -P+ -;+ -iinclude
// The receiving settings of the mailer: the check for new mail, its sound and the size limit

#include <core>
#include <bn>

#pragma dynamic 3000

#include "mailer.inc"

#include "tag.inc"

#include <float>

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

// dest stays packed or unpacked; maxlen is in cells
append_string(dest[], src[], maxlen)
{
	new dest_len;
	new src_len;
	new i;
	new room;

	dest_len = strlen(dest);
	src_len = strlen(src);
	if(is_packed(dest)) {
		room = maxlen * 4 - dest_len - 1;
		if(is_packed(src)) {
			for(i = 0; i < src_len && i < room; i++) {
				dest{dest_len + i} = src{i};
			}
		} else {
			for(i = 0; i < src_len && i < room; i++) {
				dest{dest_len + i} = src[i];
			}
		}
		new pad = 4 - (dest_len + i) % 4; // ends the last cell with zeros
		for(new j; j < pad; j++) {
			dest{dest_len + i + j} = 0;
		}
	} else {
		room = maxlen - dest_len - 1;
		if(is_packed(src)) {
			for(i = 0; i < src_len && i < room; i++) {
				dest[dest_len + i] = src{i};
			}
		} else {
			for(i = 0; i < src_len && i < room; i++) {
				dest[dest_len + i] = src[i];
			}
		}
		dest[dest_len + i] = 0;
	}

	return;
}

#include "text.inc"

// Copies src with every from replaced by to
replace_all(dest[], src[], from[], to[], maxlen)
{
	new count; // always 0
	new from_len = strlen(from);
	new to_len = strlen(to);
	new src_pos;
	new dest_pos;

	for(;;) {
		new found = find_substring(src, from, src_pos);
		if(found < 0) { // the rest of the text
			copy_substring(dest, dest_pos, src, src_pos, -1, maxlen);
			return count;
		}
		copy_substring(dest, dest_pos, src, src_pos, found - src_pos, maxlen);
		dest_pos = dest_pos + (found - src_pos);
		append_string(dest, to, maxlen);
		dest_pos = dest_pos + to_len;
		src_pos = found + from_len;
	}

	return 0;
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

// As get_tag_attr, for one element of a group
get_group_tag_attr3(tag[], group[], index, attr[], value[], maxlen)
{
	new count;
	new dom_root = domRoot();

	for(new node = domFirstChild(dom_root, tag); node; node = domNext(node, tag)) {
		new name[64];
		domGetData(node, "group", name, 64);
		if(0 == strcmp(name, group)) {
			if(count == index) { // the one of index
				new len = domGetData(node, attr, value, maxlen);
				if(0 == strcmp(attr, "src") || 0 == strcmp(attr, "href")) { // made full paths
					xmlMakeFullPath(value, maxlen);
				}
				return len;
			}
			count++;
		}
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

#include "misc.inc"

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
new Float:g_flDisabledAlpha = 0.35; // of a disabled item
new g_iSizeSteps[7] = {8, 16, 32, 64, 128, 256, 512}; // in KB
new g_iCheckOrder[3] = {2, 1}; // from CHECK to its choice, and back
new g_iItemCount;
new g_szAnyId[1]; // empty: the first element with the tag
new g_szItemId[64];

// Gets the ids of the items under tag; returns their number
GetItemIds(tag[], ids[][])
{
	g_iItemCount = 0;
	new node = domFindTag(domRoot(), tag, g_szAnyId, 0);
	CollectItemIds(node, ids);
	return g_iItemCount;
}

// Appends the ids of the leaves without a text to ids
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

new g_iItemIndex;
new g_szFindId[64];

// The place of item id under tag, 0 without it
GetItemIndex(tag[], id[])
{
	g_iItemCount = 0;
	g_iItemIndex = 0;
	new node = domFindTag(domRoot(), tag, g_szAnyId, 0);
	FindItemIndex(node, id);
	return g_iItemIndex;
}

// Sets g_iItemIndex to the place of id among those leaves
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

public g_manager; // the mailer page: gets "SHWT" and "ACWT"
public g_focus; // the focus plane, moved onto the item
public g_active; // reads the pad
public g_iSetMenu; // the selected item
public g_chkskb; // 0: main opens the editors
new g_objTitle;
new g_objLabels[3];
new g_objValues[3];
new g_szItemIds[3][16];
new g_iCheck; // the preference CHECK
new g_iInterval[1]; // in minutes, 3 to 60
new g_iSound; // 0 is on
new g_iSizeLimit; // in KB
new g_bEnabled[3]; // can be selected

main()
{
	new Float:label_pos[3];
	new Float:value_pos[3];
	new Float:line_h;
	new last_item;
	new text[64];

	g_chkskb = 0;

	// The title
	get_group_tag_attr3("SEDIT_RECEPT", "HEAD", 0, "folder_x", text, 64);
	label_pos[0] = atof(text);
	get_group_tag_attr3("SEDIT_RECEPT", "HEAD", 0, "folder_y", text, 64);
	label_pos[1] = atof(text);
	get_group_tag_attr3("SEDIT_RECEPT", "HEAD", 0, "folder_z", text, 64);
	label_pos[2] = atof(text);
	GetArg("top", text, 64);
	g_objTitle = CreateLabel(Self());
	SetColor(g_objTitle, g_flTitleRed, g_flTitleGreen, g_flTitleBlue, 0.0);
	SetPos(g_objTitle, label_pos[0], label_pos[1], label_pos[2], 0);
	SetOptionS(g_objTitle, TAG("UTF8"), text);
	SetOptionI(g_objTitle, TAG("HALN"), ALIGN_CENTER);
	SetOptionI(g_objTitle, TAG("VALN"), ALIGN_CENTER);
	SetOptionI(g_objTitle, TAG("FSIZ"), 17);
	SetOptionI(g_objTitle, TAG("ZSRT"), ZSORT_OVERLAY);
	GetItemIds("SEDIT_RECEPT_ITEM", g_szItemIds);

	// The items
	get_group_tag_attr3("SEDIT_RECEPT", "HEAD", 0, "item_x", text, 64);
	label_pos[0] = atof(text);
	get_group_tag_attr3("SEDIT_RECEPT", "HEAD", 0, "item_y", text, 64);
	label_pos[1] = atof(text);
	get_group_tag_attr3("SEDIT_RECEPT", "HEAD", 0, "item_z", text, 64);
	label_pos[2] = atof(text);
	get_group_tag_attr3("SEDIT_RECEPT", "HEAD", 0, "info_x", text, 64);
	value_pos[0] = atof(text);
	get_group_tag_attr3("SEDIT_RECEPT", "HEAD", 0, "info_y", text, 64);
	value_pos[1] = atof(text);
	get_group_tag_attr3("SEDIT_RECEPT", "HEAD", 0, "info_z", text, 64);
	value_pos[2] = atof(text);
	get_group_tag_attr3("SEDIT_RECEPT", "HEAD", 0, "line_height", text, 64);
	line_h = atof(text);
	for(new i; i < 3; i++) {
		g_bEnabled[i] = 1;
		last_item = i;
		if(!strcmp(g_szItemIds[i], "MAILER_SEDIT_RECEPT_CHECK")) {
			if(GetArg("edit", text, 64) && i == atoi(text)) { // back from its editor
				GetArg("parts", text, 64);
				g_iCheck = g_iCheckOrder[atoi(text)];
				mx_SetPref("CHECK", g_iCheck);
				mx_Restart(); // saves the preferences
			} else {
				mx_GetPref("CHECK", g_iCheck);
			}
			mx_GetPref("INTERVAL", g_iInterval);
		} else if(!strcmp(g_szItemIds[i], "MAILER_SEDIT_RECEPT_SOUND")) {
			if(GetArg("edit", text, 64) && i == atoi(text)) {
				GetArg("parts", text, 64);
				g_iSound = atoi(text);
				mx_SetPref("SOUND", g_iSound ^ 1); // the choice 0 is yes
				mx_Restart();
			} else {
				mx_GetPref("SOUND", g_iSound);
				g_iSound = g_iSound ^ 1;
			}
		} else if(!strcmp(g_szItemIds[i], "MAILER_SEDIT_RECEPT_SIZE")) {
			if(GetArg("edit", text, 64) && i == atoi(text)) { // back from its editor
				GetArg("parts", text, 64);
				g_iSizeLimit = atoi(text);
				mx_SetPref("SIZE", g_iSizeLimit);
				mx_Restart(); // saves the preferences
			} else {
				mx_GetPref("SIZE", g_iSizeLimit);
			}
		}

		new label[64];
		new value[64];
		GetItemTexts(i, label, value);
		g_objLabels[i] = CreateLabel(Self());
		SetPos(g_objLabels[i], label_pos[0], label_pos[1] + i * line_h, label_pos[2], 0);
		SetColor(g_objLabels[i], g_flLabelRed, g_flLabelGreen, g_flLabelBlue, 0.0);
		SetOptionS(g_objLabels[i], TAG("UTF8"), label);
		SetOptionI(g_objLabels[i], TAG("HALN"), ALIGN_RIGHT);
		SetOptionI(g_objLabels[i], TAG("VALN"), ALIGN_CENTER);
		SetOptionI(g_objLabels[i], TAG("FSIZ"), 15);
		SetOptionI(g_objLabels[i], TAG("ZSRT"), ZSORT_OVERLAY);
		g_objValues[i] = CreateLabel(Self());
		SetPos(g_objValues[i], value_pos[0], value_pos[1] + i * line_h, value_pos[2], 0);
		SetColor(g_objValues[i], g_flTextRed, g_flTextGreen, g_flTextBlue, 0.0);
		SetOptionS(g_objValues[i], TAG("UTF8"), value);
		SetOptionI(g_objValues[i], TAG("HALN"), ALIGN_LEFT);
		SetOptionI(g_objValues[i], TAG("VALN"), ALIGN_CENTER);
		SetOptionI(g_objValues[i], TAG("FSIZ"), 15);
		SetOptionI(g_objValues[i], TAG("ZSRT"), ZSORT_OVERLAY);
	}

	UpdateSoundItem();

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

		static refocus;
		static last_repeat;
		if(pressed & PAD_UP || (repeated & PAD_UP && tickcount() - last_repeat > 70)) {
			last_repeat = tickcount();
			new item = g_iSetMenu;
			while(item > 0) {
				if(g_bEnabled[--item]) { // the disabled ones are skipped
					g_iSetMenu = item;
					sndSePlay(SE_CURSOR);
					refocus = 1;
					break;
				}
			}
		} else if(pressed & PAD_DOWN || (repeated & PAD_DOWN && tickcount() - last_repeat > 70)) {
			last_repeat = tickcount();
			new item = g_iSetMenu;
			while(item < last_item) {
				if(g_bEnabled[++item]) {
					g_iSetMenu = item;
					sndSePlay(SE_CURSOR);
					refocus = 1;
					break;
				}
			}
		}

		if(g_active && refocus) {
			send_label_focus2(g_focus, g_objLabels[g_iSetMenu], 0, 0.5, 60.0, 60.0, 70.0, 1, 1);
			refocus = 0;
		}
		new msg;
		new what;
		new arg;

		// From main: "FOCS", "FADE" and "ACT"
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
			} else if(msg == TAG("ACT")) {
				if(what == TAG("PART")) {
					if(!strcmp(g_szItemIds[g_iSetMenu], "MAILER_SEDIT_RECEPT_CHECK")) {
						GetCheckArgs(text);
					} else if(!strcmp(g_szItemIds[g_iSetMenu], "MAILER_SEDIT_RECEPT_SOUND")) {
						GetSoundArgs(text);
					} else if(!strcmp(g_szItemIds[g_iSetMenu], "MAILER_SEDIT_RECEPT_SIZE")) {
						new unit[16];
						get_tag_attr("TEXT", "msgmailer_set_item_recv_size_kb", "value", text, 64);
						replace_all(unit, text, "%MAILSIZE", "", 16); // only the unit
						GetSizeArgs(text, 4, unit);
					}
					SendMessageStr(g_manager, TAG("ACWT"), text);
				}
			}
		}

		sleep;
	}

	return;
}

// The disabled items are dimmer
FadeItems(Float:alpha, Float:duration, Float:delay)
{
	new Float:color[4];

	for(new i; i < 3; i++) {
		new Float:item_alpha = alpha;
		if(!g_bEnabled[i]) {
			item_alpha = item_alpha * g_flDisabledAlpha;
		}
		GetColor(g_objLabels[i], color[0], color[1], color[2], color[3]);
		AnimColor(g_objLabels[i], color[0], color[1], color[2], item_alpha, duration, delay, ANIM_FUNC_LINEAR);
		GetColor(g_objValues[i], color[0], color[1], color[2], color[3]);
		AnimColor(g_objValues[i], color[0], color[1], color[2], item_alpha, duration, delay, ANIM_FUNC_LINEAR);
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

// Off when the mail is never checked
UpdateSoundItem()
{
	new check_ids[3][16];

	GetItemIds("SEDIT_RECEPT_CHECK_ITEM", check_ids);
	new sound_item = GetItemIndex("SEDIT_RECEPT_ITEM", "MAILER_SEDIT_RECEPT_SOUND");
	if(!strcmp(check_ids[g_iCheckOrder[g_iCheck]], "MAILER_SEDIT_RECEPT_NONE")) {
		g_bEnabled[sound_item] = 0;
	} else {
		g_bEnabled[sound_item] = 1;
	}
}

// The name of item index and the text of its value
GetItemTexts(index, label[], value[])
{
	new label_text[64];
	new value_text[64];
	new yes_no_ids[2][16];

	GetItemIds("SEDIT_COMMON_ITEM", yes_no_ids);
	if(!strcmp(g_szItemIds[index], "MAILER_SEDIT_RECEPT_CHECK")) {
		get_tag_attr("TEXT", "msgmailer_set_item_recv_check", "value", label_text, 64);
		new check_ids[3][16];
		GetItemIds("SEDIT_RECEPT_CHECK_ITEM", check_ids);
		if(!strcmp(check_ids[g_iCheckOrder[g_iCheck]], "MAILER_SEDIT_RECEPT_INTERVAL")) {
			new interval_label[8];
			new interval_format[8];
			new format[8];
			new interval_text[8];
			get_tag_attr("TEXT", "msgmailer_set_item_recv_check_interval", "value", interval_label, 8);
			get_tag_attr("TEXT", "msgmailer_set_item_recv_check_interval_2", "value", interval_format, 8);
			replace_all(format, interval_format, "%CHKINTV", "%d", 8);
			sprintf(interval_text, format, g_iInterval);
			sprintf(value_text, "%s %s", interval_label, interval_text);
		} else if(!strcmp(check_ids[g_iCheckOrder[g_iCheck]], "MAILER_SEDIT_RECEPT_START")) {
			get_tag_attr("TEXT", "msgmailer_set_item_recv_check_start", "value", value_text, 64);
		} else if(!strcmp(check_ids[g_iCheckOrder[g_iCheck]], "MAILER_SEDIT_RECEPT_NONE")) {
			get_tag_attr("TEXT", "msgmailer_set_item_recv_check_none", "value", value_text, 64);
		}
	} else if(!strcmp(g_szItemIds[index], "MAILER_SEDIT_RECEPT_SOUND")) {
		get_tag_attr("TEXT", "msgmailer_set_item_recv_check_sound", "value", label_text, 64);
		if(!strcmp(yes_no_ids[g_iSound], "MAILER_SEDIT_YES")) {
			get_tag_attr("TEXT", "msgmailer_set_item_recv_check_sound_yes", "value", value_text, 64);
		} else if(!strcmp(yes_no_ids[g_iSound], "MAILER_SEDIT_NO")) {
			get_tag_attr("TEXT", "msgmailer_set_item_recv_check_sound_no", "value", value_text, 64);
		}
	} else if(!strcmp(g_szItemIds[index], "MAILER_SEDIT_RECEPT_SIZE")) {
		get_tag_attr("TEXT", "msgmailer_set_item_recv_size", "value", label_text, 64);
		new size_format[16];
		new format[16];
		get_tag_attr("TEXT", "msgmailer_set_item_recv_size_kb", "value", size_format, 16);
		replace_all(format, size_format, "%MAILSIZE", "%d", 16);
		sprintf(value_text, format, g_iSizeLimit);
	}

	copy_string(label, label_text, 256);
	copy_string(value, value_text, 256);
}

// The arguments of mailradiobutton for the check
GetCheckArgs(args[])
{
	new label[32];
	new choices[3][32];
	new item = GetItemIndex("SEDIT_RECEPT_ITEM", "MAILER_SEDIT_RECEPT_CHECK");
	new interval_index = GetItemIndex("SEDIT_RECEPT_CHECK_ITEM", "MAILER_SEDIT_RECEPT_INTERVAL");
	{
		// The text of every choice
		new saved = g_iCheck;
		g_iCheck = 0;
		for(new i; i < 3; i++) {
			GetItemTexts(item, label, choices[g_iCheckOrder[i]]);
			g_iCheck++;
		}
		g_iCheck = saved;
	}

	sprintf(args, "btn0=%s;btn1=%s;btn2=%s;label=%s;sel=%d;next=%d", choices[0], choices[1], choices[2], label,
			g_iCheckOrder[g_iCheck], interval_index);
}

// The arguments of mailradiobutton for the sound
GetSoundArgs(args[])
{
	new label[32];
	new choices[10][32];
	new item = GetItemIndex("SEDIT_RECEPT_ITEM", "MAILER_SEDIT_RECEPT_SOUND");
	{
		// The text of every choice
		new saved = g_iSound;
		g_iSound = 0;
		for(new i; i < 2; i++) {
			GetItemTexts(item, label, choices[i]);
			g_iSound++;
		}
		g_iSound = saved;
	}
	sprintf(args, "btn0=%s;btn1=%s;label=%s;sel=%d;", choices[0], choices[1], label, g_iSound);
}

// The arguments of mailspinnumber for the size limit
GetSizeArgs(args[], speed, suffix[])
{
	new label[64];
	new value[64];
	new sel; // an index of g_iSizeSteps
	new item = GetItemIndex("SEDIT_RECEPT_ITEM", "MAILER_SEDIT_RECEPT_SIZE");

	GetItemTexts(item, label, value);
	for(new i; i < 7; i++) {
		if(g_iSizeSteps[i] == g_iSizeLimit) {
			sel = i;
			break;
		}
	}
	sprintf(args, "max=%d;min=%d;spd=%d;label=%s;end=%s;sel=%d;flg=%d;", 6, 0, speed, label, suffix, sel, 1);
}

#include "mailsync.inc"
#include "mailline.inc"
