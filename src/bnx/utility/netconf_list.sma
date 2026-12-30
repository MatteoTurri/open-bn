// /opt0/bn/script/utility/netconf_list.bnx: Small 2.1.0, sc -d0 -t0 -\ -C+ -P+ -;+ -iinclude
// The list of the network settings, six rows at a time, with a scroll bar

#include <core>
#include <bn>

#pragma dynamic 1280

#include "tag.inc"

#include <float>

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

public manager; // told of focus moves and presses
public focus;
public padhelp; // pad help besides the circle
new g_scroll_bar;
new g_active;
new g_cursor;
new g_top; // the first item on the screen
new g_rows; // rows shown at a time

update_scroll_length()
{
	new Float:length;

	if(listSize()) {
		length = 144.0 / (24.0 * listSize()); // 144 pixels, 24 a row
		if(length > 1.0) {
			length = 1.0;
		}
	} else {
		length = 1.0;
	}
	SetPubVar(g_scroll_bar, "length", length);
}

// text is "name\nvalue"
create_item(text[])
{
	new i;
	new j;
	new line[128];

	for(j = 0; text{i}; i++, j++) { // the name
		if(text{i} == '\n') {
			i++;
			break;
		}
		line{j} = text{i};
	}

	line{j} = 0;
	new item = CreateLabel(Self());
	SetColor(item, 0.7843, 0.7843, 0.7843, 0.0);
	SetOptionI(item, TAG("ALPH"), BLEND_ADD);
	SetOptionI(item, TAG("FONT"), FontID(0));
	SetOptionI(item, TAG("VALN"), ALIGN_CENTER);
	SetOptionI(item, TAG("HALN"), ALIGN_RIGHT);
	SetOptionS(item, TAG("UTF8"), line);
	SetOptionI(item, TAG("FSIZ"), 15);
	SetOptionI(item, TAG("ZSRT"), ZSORT_OVERLAY);
	SetPos(item, -8.0, 24.0 * listSize() - 58.0, 0.0, 0);
	for(j = 0; text{i}; i++, j++) { // the value
		line{j} = text{i};
	}
	line{j} = 0;
	AttachScript(item, _, "netconf_item");
	SendMessageStr(item, TAG("TEXT"), line);
	if(listSize() >= g_top && listSize() < g_top + g_rows) {
		SendMessage(item, TAG("FADE"), 1.0, 200.0, 0, 0);
	}
	return item;
}

// The row top becomes the first; returns it
scroll_to(top)
{
	for(new i; i < listSize(); i++) {
		AnimMoveLine(listGetAt(i), 12.0, 24.0 * (i - top) - 58.0, 0.0, 200.0, 0.0, ANIM_FUNC_EXPONENT);
	}
	if(listSize()) {
		SetPubVar(g_scroll_bar, "top", float(top) / listSize());
	}
	return top;
}

main()
{
	// The scroll bar
	g_scroll_bar = CreateNull(Self());
	SetOptionI(g_scroll_bar, TAG("ZSRT"), ZSORT_OVERLAY);
	AttachScript(g_scroll_bar, _, "scroll_bar");
	SetPubVar(g_scroll_bar, "manager", Self());
	SetPubVar(g_scroll_bar, "focus", focus);
	SetPubVar(g_scroll_bar, "height", 144.0);
	SetPubVar(g_scroll_bar, "top", 0);
	g_top = 0;
	g_rows = floatround(144.0 / 24.0, 0);
	update_scroll_length();
	SendMessage(g_scroll_bar, TAG("FADE"), 0, 0, 0, 0);
	for(new pushed;;) { // waits for the manager
		sleep;
		new msg;
		new a;
		new b;

		// "FOCS" direction; "FADE" alpha, duration; "PUSH"
		if(RecvMessage(msg, a, b)) {
			if(msg == TAG("FOCS")) { // never sent
				receive_focus(a);
			} else if(msg == TAG("FADE")) {
				fade_items(a, b);
			} else if(msg == TAG("PUSH")) { // never sent
				pushed = 0;
			}
		}

		new text[128];
		if(RecvMessageStr(msg, text, 128)) { // "ITEM": a new row
			if(msg == TAG("ITEM")) {
				listAddLast(create_item(text));
				update_scroll_length();
			}
		}

		if(g_active && !pushed) {
			new pressed;
			PadState(_, pressed, _, _, -1);
			if(pressed & PAD_UP) {
				if(g_cursor > 0) {
					g_cursor--;
					if(g_cursor < g_top) { // scrolls one row up
						SendMessage(listGetAt(g_cursor), TAG("FADE"), 1.0, 200.0, 0, 0);
						SendMessage(listGetAt(g_top + g_rows - 1), TAG("FADE"), 0, 200.0, 0, 0);
						g_top = scroll_to(g_top - 1);
					}
					sndSePlay(SE_CURSOR);
					send_label_focus2(focus, listGetAt(g_cursor), 0, 0.5, 60.0, 60.0, 150.0, 1, 1);
				} else {
					SendMessage(manager, TAG("FOCS"), TAG("UP"), 0, 0, 0);
					lose_focus();
				}
			} else if(pressed & PAD_DOWN) {
				if(g_cursor < listSize() - 1) {
					g_cursor++;
					if(g_cursor >= g_top + g_rows) {
						SendMessage(listGetAt(g_cursor), TAG("FADE"), 1.0, 200.0, 0, 0);
						SendMessage(listGetAt(g_top), TAG("FADE"), 0, 200.0, 0, 0);
						g_top = scroll_to(g_top + 1);
					}
					sndSePlay(SE_CURSOR);
					send_label_focus2(focus, listGetAt(g_cursor), 0, 0.5, 60.0, 60.0, 150.0, 1, 1);
				} else {
					SendMessage(manager, TAG("FOCS"), TAG("DOWN"), 0, 0, 0);
					lose_focus();
				}
			} else if(pressed & PAD_LEFT) {
				SendMessage(manager, TAG("FOCS"), TAG("LEFT"), 0, 0, 0);
				lose_focus();
			} else if(pressed & PAD_RIGHT) {
				SendMessage(manager, TAG("FOCS"), TAG("RIGT"), 0, 0, 0);
				lose_focus();
			} else if(pressed & PAD_CIRCLE) { // the same as right
				SendMessage(manager, TAG("FOCS"), TAG("RIGT"), 0, 0, 0);
				lose_focus();
			} else if(pressed & PAD_CROSS) {
				SendMessage(manager, TAG("PUSH"), g_cursor, TAG("RDWN"), 0, 0);
				pushed = 1;
			} else if(pressed & PAD_TRIANGLE) {
				SendMessage(manager, TAG("PUSH"), g_cursor, TAG("RUP"), 0, 0);
				pushed = 1;
			} else if(pressed & PAD_SQUARE) {
				SendMessage(manager, TAG("PUSH"), g_cursor, TAG("RLFT"), 0, 0);
				pushed = 1;
			} else if(pressed & PAD_SELECT) {
				SendMessage(manager, TAG("PUSH"), g_cursor, TAG("SLCT"), 0, 0);
				pushed = 1;
			} else if(pressed & PAD_START) {
				SendMessage(manager, TAG("PUSH"), g_cursor, TAG("STRT"), 0, 0);
				pushed = 1;
			}
		}
	}
}

fade_items(alpha, duration)
{
	for(new i; i < listSize(); i++) {
		SendMessage(listGetAt(i), TAG("FADE"), alpha, duration, 0, 0);
	}
	SendMessage(g_scroll_bar, TAG("FADE"), alpha, duration, 0, 0);
}

// Takes the focus from direction, "FOUT" gives it up
receive_focus(direction)
{
	g_active = 1;
	if(direction == TAG("FOUT")) {
		lose_focus();
		return;
	}
	if(direction == TAG("LEFT")) {
		g_cursor = 0;
		sndSePlay(SE_CURSOR);
	} else if(direction == TAG("RIGT")) {
		if(listSize()) {
			g_cursor = listSize() - 1;
		}
		sndSePlay(SE_CURSOR);
	} else if(direction == TAG("UP")) {
		sndSePlay(SE_CURSOR);
	} else if(direction == TAG("DOWN")) {
		sndSePlay(SE_CURSOR);
	} else if(direction == TAG("FRST")) {
		printf("got initial focus.\n");
	}
	if(listSize()) {
		send_label_focus2(focus, listGetAt(g_cursor), 0, 0.5, 60.0, 60.0, 150.0, 1, 1);
	} else {
		send_focus(focus, 0, 0, 0.5, 60.0, 60.0, 150.0, 1, 1);
	}
	show_pad_help();
}

lose_focus()
{
	g_active = 0;
}

// The circle and the buttons of padhelp
show_pad_help()
{
	new buttons = padhelp;
	buttons = buttons | PADHELP_CIRCLE;
	SetSystemParam(SYS_PADHELP, buttons);
}
