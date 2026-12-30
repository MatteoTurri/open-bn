// /opt0/bn/script/mailer/mailset.bnx: Small 2.1.0, sc -d0 -t0 -\ -C+ -P+ -;+ -iinclude
// The menu of the mailer settings: four groups, which main opens

#include <core>
#include <bn>

#pragma dynamic 1280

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
new Float:g_flDimAlpha = 0.2;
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
public g_focus; // the focus plane, moved onto the item
public g_active; // reads the pad
public g_blink; // not used
public g_iSetMenu; // the selected group
new g_objTitle;
new g_objItems[4];

main()
{
	new Float:pos[3];
	new Float:line_h;
	new text[32];

	// The title
	get_group_tag_attr2("SET", "HEAD", 0, "folder_x", text, 32);
	pos[0] = atof(text);
	get_group_tag_attr2("SET", "HEAD", 0, "folder_y", text, 32);
	pos[1] = atof(text);
	get_group_tag_attr2("SET", "HEAD", 0, "folder_z", text, 32);
	pos[2] = atof(text);
	get_tag_attr("TEXT", "msgmailer_set_title", "value", text, 32);
	g_objTitle = CreateLabel(Self());
	SetColor(g_objTitle, g_flTitleRed, g_flTitleGreen, g_flTitleBlue, 0.0);
	SetPos(g_objTitle, pos[0], pos[1], pos[2], 0);
	SetOptionS(g_objTitle, TAG("UTF8"), text);
	SetOptionI(g_objTitle, TAG("HALN"), ALIGN_CENTER);
	SetOptionI(g_objTitle, TAG("VALN"), ALIGN_CENTER);
	SetOptionI(g_objTitle, TAG("FSIZ"), 17);
	SetOptionI(g_objTitle, TAG("ZSRT"), ZSORT_OVERLAY);
	new item_ids[4][16];
	GetItemIds("SET_ITEM", item_ids);

	// The items
	get_group_tag_attr2("SET", "HEAD", 0, "item_x", text, 32);
	pos[0] = atof(text);
	get_group_tag_attr2("SET", "HEAD", 0, "item_y", text, 32);
	pos[1] = atof(text);
	get_group_tag_attr2("SET", "HEAD", 0, "item_z", text, 32);
	pos[2] = atof(text);
	get_group_tag_attr2("SET", "HEAD", 0, "line_height", text, 32);
	line_h = atof(text);
	for(new i; i < 4; i++) {
		if(!strcmp(item_ids[i], "MAILER_SET_FOUND")) {
			get_tag_attr("TEXT", "msgmailer_set_item_basic", "value", text, 32);
		} else if(!strcmp(item_ids[i], "MAILER_SET_RECEPT")) {
			get_tag_attr("TEXT", "msgmailer_set_item_recv", "value", text, 32);
		} else if(!strcmp(item_ids[i], "MAILER_SET_DETAIL")) {
			get_tag_attr("TEXT", "msgmailer_set_item_detail", "value", text, 32);
		} else if(!strcmp(item_ids[i], "MAILER_SET_CREATE")) {
			get_tag_attr("TEXT", "msgmailer_set_item_write", "value", text, 32);
		} else if(!strcmp(item_ids[i], "MAILER_SET_REPLY")) {
			get_tag_attr("TEXT", "msgmailer_set_item_reply", "value", text, 32);
		}
		g_objItems[i] = CreateLabel(Self());
		SetColor(g_objItems[i], 0.215, 0.708, 0.999, 0.0);
		SetPos(g_objItems[i], pos[0], pos[1] + line_h * i, pos[2], 0);
		SetOptionS(g_objItems[i], TAG("UTF8"), text);
		SetOptionI(g_objItems[i], TAG("HALN"), ALIGN_CENTER);
		SetOptionI(g_objItems[i], TAG("VALN"), ALIGN_CENTER);
		SetOptionI(g_objItems[i], TAG("FSIZ"), 15);
		SetOptionI(g_objItems[i], TAG("ZSRT"), ZSORT_OVERLAY);
	}

	SetOptionI(g_focus, TAG("ZSRT"), ZSORT_OVERLAY);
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
			if(g_iSetMenu - 1 >= 0) {
				g_iSetMenu--;
				sndSePlay(SE_CURSOR);
				refocus = 1;
			}
		} else if(pressed & PAD_DOWN || (repeated & PAD_DOWN && tickcount() - last_repeat > 70)) {
			last_repeat = tickcount();
			if(g_iSetMenu + 1 < 4) {
				g_iSetMenu++;
				sndSePlay(SE_CURSOR);
				refocus = 1;
			}
		}

		if(g_active && refocus) {
			send_label_focus2(g_focus, g_objItems[g_iSetMenu], 0, 0.5, 60.0, 60.0, 70.0, 1, 1);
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

		sleep;
	}

	return;
}

FadeItems(Float:alpha, Float:duration, Float:delay)
{
	new Float:color[4];

	GetColor(g_objTitle, color[0], color[1], color[2], color[3]);
	AnimColor(g_objTitle, color[0], color[1], color[2], alpha, duration, delay, ANIM_FUNC_LINEAR);
	for(new i; i < 4; i++) {
		GetColor(g_objItems[i], color[0], color[1], color[2], color[3]);
		AnimColor(g_objItems[i], color[0], color[1], color[2], alpha, duration, delay, ANIM_FUNC_LINEAR);
	}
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
