// /opt0/bn/script/mailer/mailseditdetail.bnx: Small 2.1.0, sc -d0 -t0 -\ -C+ -P+ -;+ -iinclude
// The detailed settings of the mailer: ports, authentication, mail kept on the server, and the defaults button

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

#include "focus.inc"

public g_manager; // the mailer page: gets "SHWT", "DLG" and "ACWT"
public g_focus; // the focus plane, moved onto the item
public g_active; // reads the pad
public g_iSetMenu; // the selected item
public g_chkskb; // 1: circle is taken here
new g_objTitle;
new g_objLabels[9];
new g_objValues[9];
new g_objKeyboard; // while a text is edited
new g_objButton;
new g_objButtonBase; // draws nothing, twice the button
new g_objButtonWindow;
new g_objButtonGlow;
new g_objFadeTimer; // times the fade of the list
new g_szItemIds[9][16];
new g_iChoices[9]; // a choice or a port number
new g_szAuthUser[32];
new g_szAuthPass[30];
new g_bEnabled[9]; // can be selected
new g_iDefaultItem; // the button of the defaults

#include "pfs.inc"

// As fit_button_to_label, for the default item
FitDefaultButtonToLabel(&Float:button_w, &Float:button_h)
{
	for(new rect[5];;) {
		GetOptionP(g_objLabels[g_iDefaultItem], TAG("RECT"), rect, 5);
		if(rect[0]) { // the text is laid out
			new Float:extent = float(rect[3] >> 6) + float(30); // 15 pixels on each side
			if(button_w < extent) {
				button_w = extent;
			}
			extent = 20.0 + float(rect[4] >> 6); // 10 above and below
			if(button_h < extent) {
				button_h = extent;
			}
			break;
		}
		sleep;
	}
}

main()
{
	new Float:label_pos[3];
	new Float:value_pos[3];
	new Float:line_h;
	new last_item;
	new text[32];

	g_iDefaultItem = GetItemIndex("SEDIT_DETAIL_ITEM", "MAILER_SEDIT_DETAIL_DEFAULT");
	copy_string(g_szAuthUser, "", 128);
	copy_string(g_szAuthPass, "", 120);

	// The title
	get_group_tag_attr2("SEDIT_DETAIL", "HEAD", 0, "folder_x", text, 32);
	label_pos[0] = atof(text);
	get_group_tag_attr2("SEDIT_DETAIL", "HEAD", 0, "folder_y", text, 32);
	label_pos[1] = atof(text);
	get_group_tag_attr2("SEDIT_DETAIL", "HEAD", 0, "folder_z", text, 32);
	label_pos[2] = atof(text);
	GetArg("top", text, 32);
	g_objTitle = CreateLabel(Self());
	SetColor(g_objTitle, g_flTitleRed, g_flTitleGreen, g_flTitleBlue, 0.0);
	SetPos(g_objTitle, label_pos[0], label_pos[1], label_pos[2], 0);
	SetOptionS(g_objTitle, TAG("UTF8"), text);
	SetOptionI(g_objTitle, TAG("HALN"), ALIGN_CENTER);
	SetOptionI(g_objTitle, TAG("VALN"), ALIGN_CENTER);
	SetOptionI(g_objTitle, TAG("FSIZ"), 17);
	SetOptionI(g_objTitle, TAG("ZSRT"), ZSORT_OVERLAY);
	GetItemIds("SEDIT_DETAIL_ITEM", g_szItemIds);

	// The items
	get_group_tag_attr2("SEDIT_DETAIL", "HEAD", 0, "item_x", text, 32);
	label_pos[0] = atof(text);
	get_group_tag_attr2("SEDIT_DETAIL", "HEAD", 0, "item_y", text, 32);
	label_pos[1] = atof(text);
	get_group_tag_attr2("SEDIT_DETAIL", "HEAD", 0, "item_z", text, 32);
	label_pos[2] = atof(text);
	get_group_tag_attr2("SEDIT_DETAIL", "HEAD", 0, "info_x", text, 32);
	value_pos[0] = atof(text);
	get_group_tag_attr2("SEDIT_DETAIL", "HEAD", 0, "info_y", text, 32);
	value_pos[1] = atof(text);
	get_group_tag_attr2("SEDIT_DETAIL", "HEAD", 0, "info_z", text, 32);
	value_pos[2] = atof(text);
	get_group_tag_attr2("SEDIT_DETAIL", "HEAD", 0, "line_height", text, 32);
	line_h = atof(text);
	for(new i; i < 9; i++) {
		g_bEnabled[i] = 1;
		last_item = i;
		if(!strcmp(g_szItemIds[i], "MAILER_SEDIT_DETAIL_CERTIFY")) {
			if(GetArg("edit", text, 32) && i == atoi(text)) { // back from its editor
				GetArg("parts", text, 32);
				g_iChoices[i] = atoi(text);
				mx_SetPref("CERTIFY", g_iChoices[i]);
				mx_Restart(); // saves the preferences
			} else {
				mx_GetPref("CERTIFY", g_iChoices[i]);
			}
		} else if(!strcmp(g_szItemIds[i], "MAILER_SEDIT_DETAIL_MAIL")) {
			if(GetArg("edit", text, 32) && i == atoi(text)) {
				GetArg("parts", text, 32);
				g_iChoices[i] = atoi(text);
				mx_SetPref("RMMAIL", g_iChoices[i]);
				mx_Restart();
			} else {
				mx_GetPref("RMMAIL", g_iChoices[i]);
			}
		} else if(!strcmp(g_szItemIds[i], "MAILER_SEDIT_DETAIL_SMTP")) {
			if(GetArg("edit", text, 32) && i == atoi(text)) {
				GetArg("parts", text, 32);
				g_iChoices[i] = atoi(text);
				mx_SetPref("SMTP_PORT", g_iChoices[i]);
				mx_Restart();
			} else {
				mx_GetPref("SMTP_PORT", g_iChoices[i]);
			}
		} else if(!strcmp(g_szItemIds[i], "MAILER_SEDIT_DETAIL_POP3")) {
			if(GetArg("edit", text, 32) && i == atoi(text)) {
				GetArg("parts", text, 32);
				g_iChoices[i] = atoi(text);
				mx_SetPref("POP3_PORT", g_iChoices[i]);
				mx_Restart();
			} else {
				mx_GetPref("POP3_PORT", g_iChoices[i]);
			}
		} else if(!strcmp(g_szItemIds[i], "MAILER_SEDIT_DETAIL_POPSMTP")) {
			if(GetArg("edit", text, 32) && i == atoi(text)) {
				GetArg("parts", text, 32);
				g_iChoices[i] = atoi(text);
				mx_SetPref("POPSMTP", g_iChoices[i] ^ 1); // the choice 0 is yes
				mx_Restart();
			} else {
				mx_GetPref("POPSMTP", g_iChoices[i]);
				g_iChoices[i] ^= 1;
			}
		} else if(!strcmp(g_szItemIds[i], "MAILER_SEDIT_DETAIL_SMTPAUTH")) {
			if(GetArg("edit", text, 32) && i == atoi(text)) {
				GetArg("parts", text, 32);
				g_iChoices[i] = atoi(text);
				mx_SetPref("SMTPAUTH", g_iChoices[i] ^ 1);
				mx_Restart();
			} else {
				mx_GetPref("SMTPAUTH", g_iChoices[i]);
				g_iChoices[i] ^= 1;
			}
		} else if(!strcmp(g_szItemIds[i], "MAILER_SEDIT_DETAIL_SMTPAUTH_USER")) {
			mx_GetPrefStr("SMTPAUTH_USER", g_szAuthUser, 128);
		} else if(!strcmp(g_szItemIds[i], "MAILER_SEDIT_DETAIL_SMTPAUTH_PASS")) {
			mx_GetPrefStr("SMTPAUTH_PASS", g_szAuthPass, 120);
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
		SetOptionI(g_objValues[i], TAG("W64 "), 200 * 64);
		SetOptionI(g_objValues[i], TAG("ZSRT"), ZSORT_OVERLAY);
		if(i == g_iDefaultItem) { // the label of the button
			SetOptionI(g_objLabels[i], TAG("HALN"), ALIGN_CENTER);
			GetPos(g_objLabels[i], label_pos[0], label_pos[1], label_pos[2], 0);
			get_group_tag_attr2("SEDIT_DETAIL", "HEAD", 0, "def_x", text, 32);
			label_pos[0] = atof(text);
			get_group_tag_attr2("SEDIT_DETAIL", "HEAD", 0, "def_y", text, 32);
			label_pos[1] = atof(text);
			SetPos(g_objLabels[i], label_pos[0], label_pos[1], label_pos[2], 0);
		}
	}

	// The button of the defaults
	GetPos(g_objLabels[g_iDefaultItem], label_pos[0], label_pos[1], label_pos[2], 0);
	g_objButton = create_button_white(Self(), 0.0, 78.0);
	SetTexture(g_objButton, imgGetResource(RES_BUTTON0), 0, -1);
	SetPos(g_objButton, label_pos[0], label_pos[1], label_pos[2], 0);
	g_objButtonBase = CreatePlane(Self());
	SetPos(g_objButtonBase, label_pos[0], label_pos[1], label_pos[2], 0);
	SetColor(g_objButtonBase, 1.0, 1.0, 1.0, 0.0);
	SetOptionI(g_objButtonBase, TAG("ZSRT"), ZSORT_OVERLAY);
	SetOptionF(g_objButtonBase, TAG("ZOFS"), -2.0);
	SetOptionI(g_objButtonBase, TAG("ALPH"), BLEND_KEEP);

	// Its window
	g_objButtonWindow = CreatePlane3x3(g_objButtonBase);
	SetColor(g_objButtonWindow, 0.0, 0.2353, 0.3922, 0.0);
	SetTexture(g_objButtonWindow, imgGetResource(RES_WINDOW1), 0, -1);
	SetOptionI(g_objButtonWindow, TAG("ZSRT"), ZSORT_OVERLAY);
	SetOptionF(g_objButtonWindow, TAG("ZOFS"), -1.0);
	SetOptionI(g_objButtonWindow, TAG("ALPH"), BLEND_ADD);
	{
		new Float:tex_margins[4] = {0.5, 0.5, 0.5, 0.5};
		SetOptionP(g_objButtonWindow, TAG("MGNT"), tex_margins, 4);
		new Float:margins[4];

		// The margins of a dialog of 400 x 260
		margins[0] = margins[1] = 0.5 * 128.0 / 400.0;
		margins[2] = margins[3] = 0.5 * 128.0 / 260.0;
		SetOptionP(g_objButtonWindow, TAG("MGN"), margins, 4);

		// Its glow
		g_objButtonGlow = CreatePlane(g_objButtonWindow);
		SetPos(g_objButtonGlow, 0.3, -0.2, 0.0, 0);
		SetScale(g_objButtonGlow, 2.0, 2.0, 1.0);
		SetColor(g_objButtonGlow, 0.0, 0.0, 0.0, 0.0);
		SetTexture(g_objButtonGlow, imgGetResource(RES_DOT), 0, -1);
		SetOptionI(g_objButtonGlow, TAG("ZSRT"), ZSORT_OVERLAY);
		SetOptionI(g_objButtonGlow, TAG("ALPH"), BLEND_ADD | BLEND_DEST_ALPHA);
	}

	{
		new Float:button_w;
		new Float:button_h;
		FitDefaultButtonToLabel(button_w, button_h); // waits for the layout of the label
		SetScale(g_objButton, button_w, button_h, 1.0);
		SetLocalScale(g_objButtonBase, 2.0 * button_w, 2.0 * button_h, 1.0);
		SetScale(g_objButtonWindow, button_w - 5.0, button_h - 5.0, 1.0);
	}

	g_objFadeTimer = CreateNull(Self());
	UpdateAuthItems();
	SelectItem(g_iSetMenu);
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
					SelectItem(g_iSetMenu);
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
					SelectItem(g_iSetMenu);
					sndSePlay(SE_CURSOR);
					refocus = 1;
					break;
				}
			}
		} else if(pressed & PAD_CIRCLE) {
			if(!strcmp(g_szItemIds[g_iSetMenu], "MAILER_SEDIT_DETAIL_SMTPAUTH_USER")) {
				new title[16];
				get_tag_attr("TEXT", "msgmailer_set_item_detail_smtpauth_user", "value", title, 16);
				EditText(g_szAuthUser, 0, title);
			} else if(!strcmp(g_szItemIds[g_iSetMenu], "MAILER_SEDIT_DETAIL_SMTPAUTH_PASS")) {
				new title[16];
				get_tag_attr("TEXT", "msgmailer_set_item_detail_smtpauth_pass", "value", title, 16);
				EditText(g_szAuthPass, 1, title);
			} else if(!strcmp(g_szItemIds[g_iSetMenu], "MAILER_SEDIT_DETAIL_DEFAULT")) {
				SendMessage(g_manager, TAG("DLG"), TAG("DDEF"), 0, 0, 0); // main asks, then sends "DEFT"
			}
		}

		if(g_active && refocus) {
			if(g_iSetMenu == g_iDefaultItem) {
				send_focus(g_focus, g_objButton, 0, 0.5, 60.0, 60.0, 70.0, 1, 1);
			} else {
				send_label_focus2(g_focus, g_objLabels[g_iSetMenu], 0, 0.5, 60.0, 60.0, 70.0, 1, 1);
			}
			refocus = 0;
		}

		new msg;
		new what;
		new arg;

		// From main: "FOCS", "FADE" and "ACT"
		while(RecvMessage(msg, what, arg)) {
			if(msg == TAG("FOCS")) {
				if(what == TAG("IN")) {
					SetActive(1);
					refocus = 1;
				} else if(what == TAG("OUT")) {
					SetActive(0);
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
					new item;
					if(!strcmp(g_szItemIds[g_iSetMenu], "MAILER_SEDIT_DETAIL_CERTIFY")) {
						item = GetItemIndex("SEDIT_DETAIL_ITEM", "MAILER_SEDIT_DETAIL_CERTIFY");
						GetChoiceArgs(text, item);
					} else if(!strcmp(g_szItemIds[g_iSetMenu], "MAILER_SEDIT_DETAIL_MAIL")) {
						item = GetItemIndex("SEDIT_DETAIL_ITEM", "MAILER_SEDIT_DETAIL_MAIL");
						GetChoiceArgs(text, item);
					} else if(!strcmp(g_szItemIds[g_iSetMenu], "MAILER_SEDIT_DETAIL_SMTP")) {
						item = GetItemIndex("SEDIT_DETAIL_ITEM", "MAILER_SEDIT_DETAIL_SMTP");
						GetSpinArgs(text, item, 65535, 0, 4, "");
					} else if(!strcmp(g_szItemIds[g_iSetMenu], "MAILER_SEDIT_DETAIL_POP3")) {
						item = GetItemIndex("SEDIT_DETAIL_ITEM", "MAILER_SEDIT_DETAIL_POP3");
						GetSpinArgs(text, item, 65535, 0, 4, "");
					} else if(!strcmp(g_szItemIds[g_iSetMenu], "MAILER_SEDIT_DETAIL_POPSMTP")) {
						item = GetItemIndex("SEDIT_DETAIL_ITEM", "MAILER_SEDIT_DETAIL_POPSMTP");
						GetChoiceArgs(text, item);
					} else if(!strcmp(g_szItemIds[g_iSetMenu], "MAILER_SEDIT_DETAIL_SMTPAUTH")) {
						item = GetItemIndex("SEDIT_DETAIL_ITEM", "MAILER_SEDIT_DETAIL_SMTPAUTH");
						GetChoiceArgs(text, item);
					}
					SendMessageStr(g_manager, TAG("ACWT"), text);
				} else if(what == TAG("DEFT")) { // yes to the question of "DDEF"
					RestoreDefaults();
					SendMessage(g_manager, TAG("ACWT"), 0, 0, 0, 0);
				}
			}
		}

		// From mailsetskb, with the text
		while(RecvMessageStr(msg, text, 32)) {
			if(msg == TAG("FNIS")) { // confirmed
				FinishEdit(text, 1);
				refocus = 1;
			} else if(msg == TAG("FNIB")) { // cancelled
				FinishEdit(text, 0);
				refocus = 1;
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

	for(new i; i < 9; i++) {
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
	GetColor(g_objButton, color[0], color[1], color[2], color[3]);
	AnimColor(g_objButton, color[0], color[1], color[2], alpha, duration, delay, ANIM_FUNC_LINEAR);
	GetColor(g_objButtonBase, color[0], color[1], color[2], color[3]);
	AnimColor(g_objButtonBase, color[0], color[1], color[2], alpha, duration, delay, ANIM_FUNC_LINEAR);
	GetColor(g_objButtonWindow, color[0], color[1], color[2], color[3]);
	AnimColor(g_objButtonWindow, color[0], color[1], color[2], alpha, duration, delay, ANIM_FUNC_LINEAR);
	GetColor(g_objButtonGlow, color[0], color[1], color[2], color[3]);
	AnimColor(g_objButtonGlow, color[0], color[1], color[2], alpha, duration, delay, ANIM_FUNC_LINEAR);
	AnimTimerManager(g_objFadeTimer, duration, 0.0, ANIM_FUNC_LINEAR); // read by SelectItem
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

SetActive(active)
{
	if(active) {
		SetSystemParam(SYS_PADHELP, PADHELP_CIRCLE | PADHELP_CROSS);
		g_active = 1;
	} else {
		send_focus(g_focus, 0, 0, 0.5, 60.0, 60.0, 150.0, 1, 1);
		g_active = 0;
	}
}

// Also sets g_chkskb and lights the label of the button
SelectItem(index)
{
	new Float:color[4];

	if(index == g_iDefaultItem) {
		g_chkskb = 1;
		if(ANIM_DONE != AnimGetState(g_objFadeTimer, ANIM_TIMER)) {
			new Float:fade_time = float(400) * (1.0 - AnimDoTimer(g_objFadeTimer, ANIM_TIMER, 1.0)); // the time left
			AnimColor(g_objLabels[g_iDefaultItem], g_flTextRed, g_flTextGreen, g_flTextBlue, 1.0, fade_time, 0.0,
					ANIM_FUNC_LINEAR);
		} else {
			GetColor(g_objLabels[g_iDefaultItem], color[0], color[1], color[2], color[3]);
			SetColor(g_objLabels[g_iDefaultItem], g_flTextRed, g_flTextGreen, g_flTextBlue, color[3]);
		}
	} else {
		if(!strcmp(g_szItemIds[g_iSetMenu], "MAILER_SEDIT_DETAIL_SMTPAUTH_USER")
				|| !strcmp(g_szItemIds[g_iSetMenu], "MAILER_SEDIT_DETAIL_SMTPAUTH_PASS")) {
			g_chkskb = 1; // edited here
		} else {
			g_chkskb = 0; // main opens its editor
		}
		if(ANIM_DONE != AnimGetState(g_objFadeTimer, ANIM_TIMER)) {
			new Float:fade_time = float(400) * (1.0 - AnimDoTimer(g_objFadeTimer, ANIM_TIMER, 1.0));
			AnimColor(g_objLabels[g_iDefaultItem], g_flLabelRed, g_flLabelGreen, g_flLabelBlue, 1.0, fade_time, 0.0,
					ANIM_FUNC_LINEAR);
		} else {
			GetColor(g_objLabels[g_iDefaultItem], color[0], color[1], color[2], color[3]);
			SetColor(g_objLabels[g_iDefaultItem], g_flLabelRed, g_flLabelGreen, g_flLabelBlue, color[3]);
		}
	}
}

// The user and the password are on only with SMTP authentication
UpdateAuthItems()
{
	new item;

	item = GetItemIndex("SEDIT_DETAIL_ITEM", "MAILER_SEDIT_DETAIL_SMTPAUTH");
	new enabled = g_iChoices[item] ^ 1; // the choice 0 is yes
	item = GetItemIndex("SEDIT_DETAIL_ITEM", "MAILER_SEDIT_DETAIL_SMTPAUTH_USER");
	g_bEnabled[item] = enabled;
	item = GetItemIndex("SEDIT_DETAIL_ITEM", "MAILER_SEDIT_DETAIL_SMTPAUTH_PASS");
	g_bEnabled[item] = enabled;
}

// The name of item index and the text of its value
GetItemTexts(index, label[], value[])
{
	new label_text[64];
	new value_text[64];
	new item;
	new yes_no_ids[2][16];

	GetItemIds("SEDIT_COMMON_ITEM", yes_no_ids);
	if(!strcmp(g_szItemIds[index], "MAILER_SEDIT_DETAIL_CERTIFY")) {
		get_tag_attr("TEXT", "msgmailer_set_item_detail_cert", "value", label_text, 64);
		new certify_ids[2][16];
		GetItemIds("SEDIT_DETAIL_CERTIFY_ITEM", certify_ids);
		item = GetItemIndex("SEDIT_DETAIL_ITEM", "MAILER_SEDIT_DETAIL_CERTIFY");
		if(!strcmp(certify_ids[g_iChoices[item]], "MAILER_SEDIT_DETAIL_NORMAL")) {
			get_tag_attr("TEXT", "msgmailer_set_item_detail_cert_std", "value", value_text, 64);
		} else if(!strcmp(certify_ids[g_iChoices[item]], "MAILER_SEDIT_DETAIL_APOP")) {
			get_tag_attr("TEXT", "msgmailer_set_item_detail_cert_apop", "value", value_text, 64);
		}
	} else if(!strcmp(g_szItemIds[index], "MAILER_SEDIT_DETAIL_MAIL")) {
		get_tag_attr("TEXT", "msgmailer_set_item_detail_keep", "value", label_text, 64);
		item = GetItemIndex("SEDIT_DETAIL_ITEM", "MAILER_SEDIT_DETAIL_MAIL");
		if(!strcmp(yes_no_ids[g_iChoices[item]], "MAILER_SEDIT_YES")) {
			get_tag_attr("TEXT", "msgmailer_set_item_detail_keep_yes", "value", value_text, 64);
		} else if(!strcmp(yes_no_ids[g_iChoices[item]], "MAILER_SEDIT_NO")) {
			get_tag_attr("TEXT", "msgmailer_set_item_detail_keep_no", "value", value_text, 64);
		}
	} else if(!strcmp(g_szItemIds[index], "MAILER_SEDIT_DETAIL_SMTP")) {
		get_tag_attr("TEXT", "msgmailer_set_item_detail_smtpport", "value", label_text, 64);
		item = GetItemIndex("SEDIT_DETAIL_ITEM", "MAILER_SEDIT_DETAIL_SMTP");
		sprintf(value_text, "%d", g_iChoices[item]);
	} else if(!strcmp(g_szItemIds[index], "MAILER_SEDIT_DETAIL_POP3")) {
		get_tag_attr("TEXT", "msgmailer_set_item_detail_pop3port", "value", label_text, 64);
		item = GetItemIndex("SEDIT_DETAIL_ITEM", "MAILER_SEDIT_DETAIL_POP3");
		sprintf(value_text, "%d", g_iChoices[item]);
	} else if(!strcmp(g_szItemIds[index], "MAILER_SEDIT_DETAIL_POPSMTP")) {
		get_tag_attr("TEXT", "msgmailer_set_item_detail_popsmtp", "value", label_text, 64);
		item = GetItemIndex("SEDIT_DETAIL_ITEM", "MAILER_SEDIT_DETAIL_POPSMTP");
		if(!strcmp(yes_no_ids[g_iChoices[item]], "MAILER_SEDIT_YES")) {
			get_tag_attr("TEXT", "msgmailer_set_item_detail_popsmtp_yes", "value", value_text, 64);
		} else if(!strcmp(yes_no_ids[g_iChoices[item]], "MAILER_SEDIT_NO")) {
			get_tag_attr("TEXT", "msgmailer_set_item_detail_popsmtp_no", "value", value_text, 64);
		}
	} else if(!strcmp(g_szItemIds[index], "MAILER_SEDIT_DETAIL_SMTPAUTH")) {
		get_tag_attr("TEXT", "msgmailer_set_item_detail_smtpauth", "value", label_text, 64);
		item = GetItemIndex("SEDIT_DETAIL_ITEM", "MAILER_SEDIT_DETAIL_SMTPAUTH");
		if(!strcmp(yes_no_ids[g_iChoices[item]], "MAILER_SEDIT_YES")) {
			get_tag_attr("TEXT", "msgmailer_set_item_detail_smtpauth_yes", "value", value_text, 64);
		} else if(!strcmp(yes_no_ids[g_iChoices[item]], "MAILER_SEDIT_NO")) {
			get_tag_attr("TEXT", "msgmailer_set_item_detail_smtpauth_no", "value", value_text, 64);
		}
	} else if(!strcmp(g_szItemIds[index], "MAILER_SEDIT_DETAIL_SMTPAUTH_USER")) {
		get_tag_attr("TEXT", "msgmailer_set_item_detail_smtpauth_user", "value", label_text, 64);
		copy_string(value_text, g_szAuthUser, 128);
	} else if(!strcmp(g_szItemIds[index], "MAILER_SEDIT_DETAIL_SMTPAUTH_PASS")) {
		get_tag_attr("TEXT", "msgmailer_set_item_detail_smtpauth_pass", "value", label_text, 64);
		mask_password(value_text, g_szAuthPass);
	} else if(!strcmp(g_szItemIds[index], "MAILER_SEDIT_DETAIL_DEFAULT")) {
		get_tag_attr("TEXT", "msgmailer_set_item_detail_default", "value", label_text, 64);
		copy_string(value_text, "", 256); // the button has no value
	}
	copy_string(label, label_text, 256);
	copy_string(value, value_text, 256);
}

// The arguments of mailradiobutton for item
GetChoiceArgs(args[], item)
{
	new label[32];
	new choices[10][32];
	{
		// The text of every choice
		new saved = g_iChoices[item];
		g_iChoices[item] = 0;
		for(new i; i < 2; i++) {
			GetItemTexts(item, label, choices[i]);
			g_iChoices[item]++;
		}
		g_iChoices[item] = saved;
	}
	sprintf(args, "btn0=%s;btn1=%s;label=%s;sel=%d;", choices[0], choices[1], label, g_iChoices[item]);
}

// The arguments of mailspinnumber for item
GetSpinArgs(args[], item, max_value, min_value, speed, suffix[])
{
	new label[64];
	new value[64];
	GetItemTexts(item, label, value);
	sprintf(args, "max=%d;min=%d;spd=%d;label=%s;end=%s;sel=%d;", max_value, min_value, speed, label, suffix,
			g_iChoices[item]);
}

// Opens the software keyboard on the selected item
EditText(text[], password, title[])
{
	SetActive(0);
	new args[64];
	g_objKeyboard = CreateNull(Self());
	if(!strcmp(g_szItemIds[g_iSetMenu], "MAILER_SEDIT_DETAIL_SMTPAUTH_USER")) {
		sprintf(args, "mode=%d;input=%d;opt=%d;type=%d;limit=%d;title=%s;pass=%d;ucs4=%d;", SKB_KEYBOARD_QWERTY,
				SKB_INPUT_DIRECT, SKB_LOCK_KEYBOARD | SKB_LOCK_INPUT_MODE | SKB_KANA_LOCK_FIXED | SKB_HALF_WIDTH,
				SKB_LENGTH_BYTES, 128, title, password, 1);
	} else if(!strcmp(g_szItemIds[g_iSetMenu], "MAILER_SEDIT_DETAIL_SMTPAUTH_PASS")) {
		sprintf(args, "mode=%d;input=%d;opt=%d;type=%d;limit=%d;title=%s;pass=%d;ucs4=%d;", SKB_KEYBOARD_QWERTY,
				SKB_INPUT_DIRECT, SKB_LOCK_KEYBOARD | SKB_LOCK_INPUT_MODE | SKB_KANA_LOCK_FIXED | SKB_HALF_WIDTH,
				SKB_LENGTH_BYTES, 120, title, password, 1);
	}

	AttachScript(g_objKeyboard, _, "mailsetskb", args);
	SetPubVar(g_objKeyboard, "g_manager", Self());
	SetOptionI(g_objKeyboard, TAG("ZSRT"), ZSORT_OVERLAY);
	SendMessageStr(g_objKeyboard, TAG("INIT"), text);
}

// On ok keeps text and saves it; gives the pad back
FinishEdit(text[], ok)
{
	if(ok) {
		new shown[32];
		if(!strcmp(g_szItemIds[g_iSetMenu], "MAILER_SEDIT_DETAIL_SMTPAUTH_USER")) {
			copy_string(g_szAuthUser, text, 32);
			copy_string(shown, text, 32);
			mx_SetPrefStr("SMTPAUTH_USER", g_szAuthUser);
			mx_Restart();
		} else if(!strcmp(g_szItemIds[g_iSetMenu], "MAILER_SEDIT_DETAIL_SMTPAUTH_PASS")) {
			copy_string(g_szAuthPass, text, 30);
			mask_password(shown, text);
			mx_SetPrefStr("SMTPAUTH_PASS", g_szAuthPass);
			mx_Restart();
		}
		SetOptionS(g_objValues[g_iSetMenu], TAG("UTF8"), shown);
	}

	SetSystemParam(SYS_PADHELP, PADHELP_CIRCLE | PADHELP_CROSS); // redundant as written
	Destroy(g_objKeyboard);
	SetActive(1);
}

// Only those of the servers; shows them
RestoreDefaults()
{
	mx_DefaultPref();
	mx_Restart(); // saves the preferences
	for(new i; i < 9; i++) {
		g_bEnabled[i] = 1;
		if(!strcmp(g_szItemIds[i], "MAILER_SEDIT_DETAIL_CERTIFY")) {
			mx_GetPref("CERTIFY", g_iChoices[i]);
		} else if(!strcmp(g_szItemIds[i], "MAILER_SEDIT_DETAIL_MAIL")) {
			mx_GetPref("RMMAIL", g_iChoices[i]);
		} else if(!strcmp(g_szItemIds[i], "MAILER_SEDIT_DETAIL_SMTP")) {
			mx_GetPref("SMTP_PORT", g_iChoices[i]);
		} else if(!strcmp(g_szItemIds[i], "MAILER_SEDIT_DETAIL_POP3")) {
			mx_GetPref("POP3_PORT", g_iChoices[i]);
		} else if(!strcmp(g_szItemIds[i], "MAILER_SEDIT_DETAIL_POPSMTP")) {
			mx_GetPref("POPSMTP", g_iChoices[i]);
			g_iChoices[i] ^= 1; // the choice 0 is yes
		} else if(!strcmp(g_szItemIds[i], "MAILER_SEDIT_DETAIL_SMTPAUTH")) {
			mx_GetPref("SMTPAUTH", g_iChoices[i]);
			g_iChoices[i] ^= 1;
		} else if(!strcmp(g_szItemIds[i], "MAILER_SEDIT_DETAIL_SMTPAUTH_USER")) {
			mx_GetPrefStr("SMTPAUTH_USER", g_szAuthUser, 128);
		} else if(!strcmp(g_szItemIds[i], "MAILER_SEDIT_DETAIL_SMTPAUTH_PASS")) {
			mx_GetPrefStr("SMTPAUTH_PASS", g_szAuthPass, 120);
		}
		new label[64];
		new value[64];
		GetItemTexts(i, label, value);
		SetOptionS(g_objLabels[i], TAG("UTF8"), label);
		SetOptionS(g_objValues[i], TAG("UTF8"), value);
	}

	UpdateAuthItems();
	SendMessage(Self(), TAG("FADE"), TAG("IN"), 0, 0, 0); // dims the disabled items
}

#include "mailsync.inc"
