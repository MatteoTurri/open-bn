// /opt0/bn/script/mailer/mailline.bnx: Small 2.1.0, sc -d0 -t0 -\ -C+ -P+ -;+ -iinclude
// A line of the mail list: the icon, the sender or the recipient, the subject and the date

#include <core>
#include <bn>

#pragma dynamic 1280

#include "tag.inc"

#include <float>

// The color of the texts
new Float:g_flTextRed = 0.7843;
new Float:g_flTextGreen = 0.7843;
new Float:g_flTextBlue = 0.7843;

// The color at the cursor
new Float:g_flLitRed = 1.0;
new Float:g_flLitGreen = 1.0;
new Float:g_flLitBlue = 1.0;
new Float:g_flDimAlpha = 0.2;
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

public g_manager; // the mailer page: holds the icons
public g_focus; // not read
new g_objFrom; // the recipient out of the inbox
new g_objSubject;
new g_objDate;
new g_objIcon;

main()
{
	new Float:icon_w = GetPubVar(g_manager, "g_AWidth");
	new Float:icon_h = GetPubVar(g_manager, "g_AHeight");

	// The icon
	g_objIcon = CreatePlane(Self());
	SetPos(g_objIcon, -221.0, 0.0, 0.0, 0);
	SetScale(g_objIcon, icon_w, icon_h, 0.0);
	SetColor(g_objIcon, 1.0, 1.0, 1.0, 0.0);
	SetOptionI(g_objIcon, TAG("ZSRT"), ZSORT_OVERLAY);
	SetOptionI(g_objIcon, TAG("ALPH"), BLEND_ADD);
	Hide(g_objIcon);

	// The sender or the recipient
	g_objFrom = CreateLabel(Self());
	SetPos(g_objFrom, -169.0, 2.0, 0.0, 0);
	SetColor(g_objFrom, g_flTextRed, g_flTextGreen, g_flTextBlue, 0.0);
	SetOptionI(g_objFrom, TAG("HALN"), ALIGN_LEFT);
	SetOptionI(g_objFrom, TAG("VALN"), ALIGN_CENTER);
	SetOptionI(g_objFrom, TAG("FSIZ"), 15);
	SetOptionI(g_objFrom, TAG("W64 "), floatround(210.0 - 50.0 - 10.0, 0) * 64);
	SetOptionI(g_objFrom, TAG("ZSRT"), ZSORT_OVERLAY);

	// The subject
	g_objSubject = CreateLabel(Self());
	SetPos(g_objSubject, -0.7, 2.0, 0.0, 0);
	SetColor(g_objSubject, g_flTextRed, g_flTextGreen, g_flTextBlue, 0.0);
	SetOptionI(g_objSubject, TAG("HALN"), ALIGN_LEFT);
	SetOptionI(g_objSubject, TAG("VALN"), ALIGN_CENTER);
	SetOptionI(g_objSubject, TAG("FSIZ"), 15);
	SetOptionI(g_objSubject, TAG("W64 "), floatround(360.0 - 210.0 - 10.0, 0) * 64);
	SetOptionI(g_objSubject, TAG("ZSRT"), ZSORT_OVERLAY);

	// The date
	g_objDate = CreateLabel(Self());
	SetPos(g_objDate, 162.0, 2.0, 0.0, 0);
	SetColor(g_objDate, g_flTextRed, g_flTextGreen, g_flTextBlue, 0.0);
	SetOptionI(g_objDate, TAG("HALN"), ALIGN_LEFT);
	SetOptionI(g_objDate, TAG("VALN"), ALIGN_CENTER);
	SetOptionI(g_objDate, TAG("FSIZ"), 14);
	SetOptionI(g_objDate, TAG("W64 "), floatround(100.0, 0) * 64);
	SetOptionI(g_objDate, TAG("ZSRT"), ZSORT_OVERLAY);
	for(;;) {
		new msg;
		new what;
		new Float:duration;

		// From the list: "FADE" and "COL", with the time in ms
		while(RecvMessage(msg, what, duration)) {
			if(msg == TAG("FADE")) {
				if(what == TAG("IN1")) {
					FadeInLit(duration, 0.0);
				} else if(what == TAG("IN2")) {
					FadeIn(duration, 0.0);
				} else if(what == TAG("OUT")) {
					FadeOut(duration);
				} else if(what == TAG("DIM")) {
					DimLine(duration);
				}
			} else if(msg == TAG("COL")) {
				if(what == TAG("NOR")) {
					SetTextColor(g_flTextRed, g_flTextGreen, g_flTextBlue, duration, 0.0);
				} else if(what == TAG("MAT")) { // white at the cursor
					SetTextColor(1.0, 1.0, 1.0, duration, 0.0);
				}
			}
		}

		new text[246];

		// The texts and the icon of the mail
		while(RecvMessageStr(msg, text, 246)) {
			if(msg == TAG("SUBJ")) {
				SetOptionS(g_objSubject, TAG("UTF8"), text);
			} else if(msg == TAG("FROM")) {
				SetOptionS(g_objFrom, TAG("UTF8"), text);
			} else if(msg == TAG("DATE")) {
				SetOptionS(g_objDate, TAG("UTF8"), text);
			} else if(msg == TAG("READ")) { // the icon, as "R1L0C0T0"
				ShowStatusIcon(text);
			}
		}

		sleep;
	}

	return;
}

FadeLine(Float:alpha, Float:duration, Float:delay)
{
	new Float:color[4];

	GetColor(g_objFrom, color[0], color[1], color[2], color[3]);
	AnimColor(g_objFrom, color[0], color[1], color[2], alpha, duration, delay, ANIM_FUNC_LINEAR);
	GetColor(g_objSubject, color[0], color[1], color[2], color[3]);
	AnimColor(g_objSubject, color[0], color[1], color[2], alpha, duration, delay, ANIM_FUNC_LINEAR);
	GetColor(g_objDate, color[0], color[1], color[2], color[3]);
	AnimColor(g_objDate, color[0], color[1], color[2], alpha, duration, delay, ANIM_FUNC_LINEAR);
	GetColor(g_objIcon, color[0], color[1], color[2], color[3]);
	AnimColor(g_objIcon, color[0], color[1], color[2], alpha, duration, delay, ANIM_FUNC_LINEAR);
}

// In the color of the cursor
FadeInLit(Float:duration, Float:delay)
{
	new Float:alpha = 1.0;
	new Float:color[4];
	AnimColor(g_objFrom, g_flLitRed, g_flLitGreen, g_flLitBlue, alpha, duration, delay, ANIM_FUNC_LINEAR);
	AnimColor(g_objSubject, g_flLitRed, g_flLitGreen, g_flLitBlue, alpha, duration, delay, ANIM_FUNC_LINEAR);
	AnimColor(g_objDate, g_flLitRed, g_flLitGreen, g_flLitBlue, alpha, duration, delay, ANIM_FUNC_LINEAR);
	GetColor(g_objIcon, color[0], color[1], color[2], color[3]);
	AnimColor(g_objIcon, color[0], color[1], color[2], alpha, duration, delay, ANIM_FUNC_LINEAR);
}

// In the normal color
FadeIn(Float:duration, Float:delay)
{
	new Float:alpha = 1.0;
	new Float:color[4];
	AnimColor(g_objFrom, g_flTextRed, g_flTextGreen, g_flTextBlue, alpha, duration, delay, ANIM_FUNC_LINEAR);
	AnimColor(g_objSubject, g_flTextRed, g_flTextGreen, g_flTextBlue, alpha, duration, delay, ANIM_FUNC_LINEAR);
	AnimColor(g_objDate, g_flTextRed, g_flTextGreen, g_flTextBlue, alpha, duration, delay, ANIM_FUNC_LINEAR);
	GetColor(g_objIcon, color[0], color[1], color[2], color[3]);
	AnimColor(g_objIcon, color[0], color[1], color[2], alpha, duration, delay, ANIM_FUNC_LINEAR);
}

FadeOut(Float:duration)
{
	FadeLine(0.0, duration, 0.0);
}

DimLine(Float:duration)
{
	FadeLine(g_flDimAlpha, duration, 0.0);
}

// Over 1 ms it also makes the texts opaque
SetTextColor(Float:r, Float:g, Float:b, Float:duration, Float:delay)
{
	if(duration > 1.0) {
		AnimColor(g_objFrom, r, g, b, 1.0, duration, delay, ANIM_FUNC_LINEAR);
		AnimColor(g_objSubject, r, g, b, 1.0, duration, delay, ANIM_FUNC_LINEAR);
		AnimColor(g_objDate, r, g, b, 1.0, duration, delay, ANIM_FUNC_LINEAR);
	} else {
		new Float:color[4];
		GetColor(g_objFrom, color[0], color[1], color[2], color[3]);
		AnimColor(g_objFrom, r, g, b, color[3], duration, delay, ANIM_FUNC_LINEAR);
		GetColor(g_objSubject, color[0], color[1], color[2], color[3]);
		AnimColor(g_objSubject, r, g, b, color[3], duration, delay, ANIM_FUNC_LINEAR);
		GetColor(g_objDate, color[0], color[1], color[2], color[3]);
		AnimColor(g_objDate, r, g, b, color[3], duration, delay, ANIM_FUNC_LINEAR);
	}
}

// R is unread, L locked, C partial, T always 0
ShowStatusIcon(status[])
{
	new tex;

	Show(g_objIcon);
	if(!strcmp(status, "R1L0C0T0")) {
		tex = GetPubVar(g_manager, "g_txA01");
		SetTexture(g_objIcon, tex, 0, -1);
	} else if(!strcmp(status, "R0L0C0T0")) {
		tex = GetPubVar(g_manager, "g_txA09");
		SetTexture(g_objIcon, tex, 0, -1);
	} else if(!strcmp(status, "R1L1C0T0")) {
		tex = GetPubVar(g_manager, "g_txA05");
		SetTexture(g_objIcon, tex, 0, -1);
	} else if(!strcmp(status, "R0L1C0T0")) {
		tex = GetPubVar(g_manager, "g_txA13");
		SetTexture(g_objIcon, tex, 0, -1);
	} else if(!strcmp(status, "R1L0C1T0")) {
		tex = GetPubVar(g_manager, "g_txA03");
		SetTexture(g_objIcon, tex, 0, -1);
	} else if(!strcmp(status, "R0L0C1T0")) {
		tex = GetPubVar(g_manager, "g_txA11");
		SetTexture(g_objIcon, tex, 0, -1);
	} else if(!strcmp(status, "R1L1C1T0")) {
		tex = GetPubVar(g_manager, "g_txA07");
		SetTexture(g_objIcon, tex, 0, -1);
	} else if(!strcmp(status, "R0L1C1T0")) {
		tex = GetPubVar(g_manager, "g_txA15");
		SetTexture(g_objIcon, tex, 0, -1);
	} else { // no icon
		Hide(g_objIcon);
	}
}
