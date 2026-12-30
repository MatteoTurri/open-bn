// /opt0/bn/script/parts/general_menu_item.bnx: Small 2.1.0, sc -d0 -t0 -\ -C+ -P+ -;+ -iinclude
// An item of general_menu: a label (argument "label_string") that moves along its path

#include <core>
#include <bn>
#include <float>

#pragma dynamic 1280

#include "tag.inc"

#include "scroll.inc"

new g_path; // the parent, the path of the menu
new g_item;
new Float:g_pos; // on the path, 0.0 to 1.0
new Float:g_from_pos;
new Float:g_to_pos;
new g_node_count;
new g_index; // -1 for a blank item
new g_update_mask = UPDATE_FADE | UPDATE_SCROLL | UPDATE_FOCUS;
new g_fade_pending;
new g_focus_pending;
new g_timer_running;
new g_scroll_kind = SCROLL_LINE;
new Float:g_move_time = 600.0;
new Float:g_move_delay;
new g_move_curve = ANIM_FUNC_EXPONENT;
new Float:g_alpha;
new Float:g_fade_time = 600.0;
public pad_enable; // read by the menu, PAD_*
public padhelp;
public focus; // not read
new g_focused = -2;

// Sleeps until msg arrives
wait_message(msg, &a, &b, &c, &d)
{
	while(!FindMessage(msg, a, b, c, d)) {
		sleep;
	}
}

// Waits for "INIT" and places the item
init_item(item)
{
	g_item = item;
	SetOptionI(g_item, TAG("FLIP"), 0);
	new index;
	new pos;
	new node_count;
	new focus_obj;
	wait_message(TAG("INIT"), index, pos, node_count, focus_obj); // index, place, nodes, focus
	g_path = Parent(0);
	g_index = index;
	g_to_pos = pos;
	g_pos = g_to_pos;
	g_from_pos = g_to_pos;
	g_node_count = node_count;
	focus = focus_obj;
	{
		new Float:x;
		new Float:y;
		new Float:z;
		get_curve_pos(g_path, g_pos, g_node_count, x, y, z);
		SetPos(g_item, x, y, z, 0);
	}

	// The help of its buttons
	if(pad_enable & PAD_CIRCLE) {
		padhelp = PADHELP_CIRCLE;
	}
	if(pad_enable & PAD_SQUARE) {
		padhelp = padhelp | PADHELP_SQUARE;
	}
	if(pad_enable & PAD_TRIANGLE) {
		padhelp = padhelp | PADHELP_TRIANGLE;
	}
	if(pad_enable & PAD_CROSS) {
		padhelp = padhelp | PADHELP_CROSS;
	}
	if(g_index < 0) { // a blank
		Hide(Self());
		HideChildren(Self());
		g_update_mask = 0;
	}

	return g_index;
}

// Follows the messages of the menu
update_item(index)
{
	g_fade_pending = 0;
	g_focus_pending = 0;
	new msg;
	new a;
	new b;
	new c;
	new d;
	if(PeekMessage(msg, a, b, c)) {
		while(FindMessage(TAG("TIME"), a, b, c)) { // duration, delay, curve
			g_move_time = a;
			g_move_delay = b;
			g_move_curve = c;
		}

		while(FindMessage(TAG("SCRL"), a, b, c)) { // position, _, mode
			if(!(g_update_mask & UPDATE_SCROLL)) {
				continue;
			}
			g_to_pos = a;
			g_from_pos = g_pos;
			new Float:x;
			new Float:y;
			new Float:z;
			get_curve_pos(g_path, g_to_pos, g_node_count, x, y, z);
			switch(c) {
				case SCROLL_ALONG_CURVE: {
					AnimTimerManager(g_item, g_move_time, g_move_delay, g_move_curve);
					g_timer_running = 1;
					AnimDoTimer(g_item, ANIM_TIMER, 1.0);
					g_scroll_kind = SCROLL_ALONG_CURVE;
				}
				case SCROLL_LINE: {
					AnimMoveLine(g_item, x, y, z, g_move_time, g_move_delay, g_move_curve);
					g_scroll_kind = SCROLL_LINE;
				}
				case SCROLL_HERMITE: {
					AnimMoveHermite(g_item, x, y, z, g_move_time, g_move_delay, g_move_curve, 1.0);
					g_scroll_kind = SCROLL_HERMITE;
				}
			}
		}

		while(FindMessage(TAG("ACTN"), a, b, c)) {
		}

		while(FindMessage(TAG("FOCS"), a, b, c, d)) { // index, alpha, duration, active
			g_focused = a;
			g_alpha = b;
			if(g_index == g_focused && g_focused >= 0 && d) {
				g_focus_pending = UPDATE_FOCUS;
				if(pad_enable & PAD_CIRCLE) {
					padhelp = PADHELP_CIRCLE;
				}
				if(pad_enable & PAD_SQUARE) {
					padhelp = padhelp | PADHELP_SQUARE;
				}
				if(pad_enable & PAD_TRIANGLE) {
					padhelp = padhelp | PADHELP_TRIANGLE;
				}
				if(pad_enable & PAD_CROSS) {
					padhelp = padhelp | PADHELP_CROSS;
				}
				SetSystemParam(SYS_PADHELP, GetSystemParam(SYS_PADHELP) | padhelp);
			} else {
				g_focus_pending = 0;
			}
			g_move_time = c;
			g_fade_time = c;
			g_fade_pending = UPDATE_FADE;
		}

		while(FindMessage(TAG("FADE"), a, b, c)) {
			g_alpha = a;
			g_fade_time = b;
			g_fade_pending = UPDATE_FADE;
		}
	}

	if(SCROLL_ALONG_CURVE == g_scroll_kind && g_update_mask & UPDATE_SCROLL && g_timer_running) {
		new Float:progress = AnimGetCurrTime(g_item, ANIM_TIMER);
		if(ANIM_RUN != AnimGetState(g_item, ANIM_TIMER)) {
			g_timer_running = 0;
			progress = 1.0;
		}
		g_pos = g_from_pos + (g_to_pos - g_from_pos) * progress;
		new Float:x;
		new Float:y;
		new Float:z;
		get_curve_pos(g_path, g_pos, g_node_count, x, y, z);
		SetPos(g_item, x, y, z, 0);
	}

	if(g_fade_pending & g_update_mask) {
		if(g_index < 0) {
			g_alpha = 0.0;
		}
		new Float:red;
		new Float:green;
		new Float:blue;
		new Float:alpha;
		GetColor(g_item, red, green, blue, alpha);
		AnimColor(g_item, red, green, blue, g_alpha, g_fade_time, 0.0, ANIM_FUNC_LINEAR);
	}

	if(g_focus_pending & g_update_mask) {
	}
	index = index * 0; // redundant as written
}

#include "misc.inc"

// Not used
public general_menu_item()
{
	new self = Self();
	new index;
	new label;
	label = CreateLabel(self);
	{
		new text[256];
		GetArg("label_string", text, 256);
		SetOptionI(label, TAG("FONT"), FontID(0));
		SetOptionS(label, TAG("UTF8"), text);
		SetOptionI(label, TAG("FSIZ"), 24);
	}

	index = init_item(self);

	for(;;) {
		update_item(index);
		new Float:red;
		new Float:green;
		new Float:blue;
		new Float:alpha;

		// Follow the color of the object
		GetColor(self, red, green, blue, alpha);
		{
			new colors[4];
			new bytes[16] = {255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255}; // white
			new alpha_byte = floatround(255.0 * alpha, 0);
			bytes[3] = alpha_byte; // the alpha of each corner
			bytes[7] = alpha_byte;
			bytes[11] = alpha_byte;
			bytes[15] = alpha_byte;
			pack_color_bytes(colors, bytes);
			SetOptionP(label, TAG("COL4"), colors, 4);
		}

		sleep;
	}

	return;
}
