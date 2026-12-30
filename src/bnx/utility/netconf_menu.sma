// /opt0/bn/script/utility/netconf_menu.bnx: Small 2.1.0, sc -d0 -t0 -\ -C+ -P+ -;+ -iinclude
// A menu of up to ten choices "btn<n>" of the network pages; the cursor makes the choice

#include <core>
#include <bn>

#pragma dynamic 1280

#include "tag.inc"

#include <float>

#include "sysconf.inc"

new g_shadow_colors[4] = {0x5F000000, 0x5F000000, 0x5F000000, 0x5F000000}; // the shadow of the labels
public manager; // told of focus moves, changes and presses
public focus;
public padhelp; // pad help besides the circle
public active; // has the focus
public select; // the item under the cursor
public cursor; // not read
public Float:meta_alpha = 1.0; // overall alpha, set by "FADE"
new g_labels[10];
new g_enabled[10] = {1, 1, 1, 1, 1, 1, 1, 1, 1, 1};
new g_count;

main()
{
	new font_size = 17;
	{
		new value[20];
		if(GetArg("fontsize", value, 20)) {
			font_size = atoi(value);
		}
	}

	// The labels, ten at most
	for(new i; i < 10; i++) {
		new key[64];
		new text[64];
		sprintf(key, "btn%d", i);
		if(GetArg(key, text, 64)) {
			g_labels[i] = CreateLabelShadow(Self());
			SetOptionP(g_labels[i], TAG("SCL4"), g_shadow_colors, 4);
			SetOptionI(g_labels[i], TAG("SX64"), 2 * 64);
			SetOptionI(g_labels[i], TAG("SY64"), 2 * 64);
			SetColor(g_labels[i], 0.215, 0.708, 0.999, 0.0);
			SetOptionI(g_labels[i], TAG("ALPH"), BLEND_ADD);
			SetOptionS(g_labels[i], TAG("UTF8"), text);
			SetOptionI(g_labels[i], TAG("HALN"), ALIGN_LEFT);
			SetOptionI(g_labels[i], TAG("VALN"), ALIGN_CENTER);
			SetOptionI(g_labels[i], TAG("FSIZ"), font_size);
			g_count++;
			sleep;
		} else {
			break;
		}
	}

	{
		// In a column
		new Float:spacing = 60.0;
		new value[20];
		if(GetArg("interval", value, 20)) {
			spacing = atof(value);
		}
		for(new i; i < g_count; i++) {
			new Float:y = spacing * i;
			SetPos(g_labels[i], 0.0, y, 0.0, 0);
		}
	}

	sleep;
	update_color(100.0, 0.0);
	new pushed; // waits for the manager
	new changed; // waits for its "CHNG"
	for(;;) {
		sleep;
		new msg;
		new a;
		new b;

		// "FOCS" direction; "FADE" alpha, duration; "ENBL" index, enabled; "PUSH"; "CHNG"
		if(RecvMessage(msg, a, b)) {
			if(msg == TAG("FOCS")) {
				receive_focus(a);
				if(a == TAG("FRST")) { // tells the first choice
					focus_item(select);
					changed = 1;
				}
			} else if(msg == TAG("FADE")) {
				meta_alpha = a;
				update_color(b, 0.0);
			} else if(msg == TAG("ENBL")) {
				if(g_enabled[a] != b) {
					g_enabled[a] = b;
					update_color(100.0, 0.0);
					if(a == select) {
						focus_item(select);
						changed = 1;
					}
				}
			} else if(msg == TAG("PUSH")) {
				pushed = 0;
			} else if(msg == TAG("CHNG")) {
				changed = 0;
			}
		}

		if(active && !pushed && !changed) {
			new pressed;
			PadState(_, pressed, _, _, -1);
			if(pressed & PAD_UP) {
				if(select > 0) {
					select--;
					sndSePlay(SE_CURSOR);
					update_color(100.0, 0.0);
					focus_item(select);
					changed = 1;
				} else {
					SendMessage(manager, TAG("FOCS"), TAG("UP"), 0, 0, 0);
					lose_focus();
					continue;
				}
			} else if(pressed & PAD_DOWN) {
				if(select < g_count - 1) {
					select++;
					sndSePlay(SE_CURSOR);
					update_color(100.0, 0.0);
					focus_item(select);
					changed = 1;
				} else {
					SendMessage(manager, TAG("FOCS"), TAG("DOWN"), 0, 0, 0);
					lose_focus();
					continue;
				}
			} else if(pressed & PAD_LEFT) {
				SendMessage(manager, TAG("FOCS"), TAG("LEFT"), 0, 0, 0);
				lose_focus();
				continue;
			} else if(pressed & PAD_RIGHT) { // takes the choice, as the circle
				sndSePlay(SE_DECIDE);
				SendMessage(manager, TAG("FOCS"), TAG("RIGT"), 0, 0, 0);
				lose_focus();
				continue;
			}

			if(pressed & PAD_CIRCLE) {
				sndSePlay(SE_DECIDE);
				SendMessage(manager, TAG("FOCS"), TAG("RIGT"), 0, 0, 0);
				lose_focus();
			} else if(pressed & PAD_CROSS) {
				SendMessage(manager, TAG("PUSH"), select, TAG("RDWN"), 0, 0);
				pushed = 1;
			} else if(pressed & PAD_TRIANGLE) {
				SendMessage(manager, TAG("PUSH"), select, TAG("RUP"), 0, 0);
				pushed = 1;
			} else if(pressed & PAD_SQUARE) {
				SendMessage(manager, TAG("PUSH"), select, TAG("RLFT"), 0, 0);
				pushed = 1;
			} else if(pressed & PAD_SELECT) {
				SendMessage(manager, TAG("PUSH"), select, TAG("SLCT"), 0, 0);
				pushed = 1;
			} else if(pressed & PAD_START) {
				SendMessage(manager, TAG("PUSH"), select, TAG("STRT"), 0, 0);
				pushed = 1;
			}
		}
	}
}

// Tells the manager the choice, -1 if disabled
focus_item(index)
{
	send_label_focus(focus, g_labels[index], 0, 0.5, 60.0, 60.0, 150.0, 1, 1);
	if(g_enabled[index]) {
		show_pad_help(1);
		SendMessage(manager, TAG("CHNG"), index, 0, 0, 0);
	} else {
		show_pad_help(0);
		SendMessage(manager, TAG("CHNG"), -1, 0, 0, 0);
	}
}

update_color(Float:duration, Float:delay)
{
	for(new i; i < g_count; i++) {
		new Float:alpha = 1.0;
		new Float:red = 0.215;
		new Float:green = 0.708;
		new Float:blue = 0.999;
		if(active && select == i) { // redundant as written
			alpha = 1.0;
		}
		if(!g_enabled[i]) { // dim
			red = 0.03;
			green = 0.18;
			blue = 0.36;
			alpha = 1.0;
		}
		AnimColor(g_labels[i], red, green, blue, alpha * meta_alpha, duration, delay, ANIM_FUNC_LINEAR);
	}
}

// Takes the focus from direction, "FOUT" gives it up
receive_focus(direction)
{
	active = 1;
	if(direction == TAG("FOUT")) {
		lose_focus();
		return;
	}
	if(direction == TAG("LEFT")) {
		sndSePlay(SE_CURSOR);
	} else if(direction == TAG("RIGT")) {
		sndSePlay(SE_CURSOR);
	} else if(direction == TAG("UP")) {
		cursor = 0;
		sndSePlay(SE_CURSOR);
	} else if(direction == TAG("DOWN")) {
		cursor = g_count - 1;
		sndSePlay(SE_CURSOR);
	} else if(direction == TAG("FRST")) {
		printf("got initial focus.\n");
	}
	update_color(100.0, 0.0);
}

lose_focus()
{
	active = 0;
	update_color(100.0, 40.0);
}

// padhelp, plus the circle when set
show_pad_help(circle)
{
	new buttons = padhelp;
	if(circle) {
		buttons = buttons | PADHELP_CIRCLE;
	}
	SetSystemParam(SYS_PADHELP, buttons);
}
