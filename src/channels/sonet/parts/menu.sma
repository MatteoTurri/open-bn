// parts/menu.bnx: Small 1.8.4, sc -d0 -t0 -\ -C+ -P+ -;+ KIT=2
// A menu whose items ("ITEM") turn on a path: its manager has the settings and the answers

#include <bn>
#include "focus.inc"
#include "listsys.inc"

const MENU_MANAGED = 0; // the manager answers to the buttons
const MENU_ALONE = 1; // circle and cross end the script; never set

// Sides where the focus may go out
const EXIT_UP = 1;
const EXIT_DOWN = 2;
const EXIT_LEFT = 4;
const EXIT_RIGHT = 8;

public select; // the item with the focus, -1 with cross
public idle = 1; // it is not moving
public item_default_scale = 256; // not read
public scroll_up_mask = PAD_UP; // buttons to the item before
public scroll_down_mask = PAD_DOWN; // and to the next
new g_locked; // always 0
new g_count;
new g_exits; // EXIT_*
new g_from; // "RTRN": the focus comes back
new g_exit; // where it went
new g_menu_columns = 1;
new g_mode; // MENU_*

Float:get_node_x(slot, columns)
{
	return float(slot % columns) * g_column_dist;
}

Float:get_node_y(slot, columns)
{
	return -float(slot / columns) * g_row_dist;
}

Float:get_node_z(slot, columns)
{
	return 0.0 * float(slot * columns);
}

Float:get_slot_alpha(slot)
{
	if(g_slot_count <= 0 || slot >= g_slot_count || slot < 0) { return 0.0; }
	if(!fade) { return 1.0; }

	// From 0.0, the first row, to 1.0
	new Float:pos = float(slot / g_columns) / float(g_last_row);
	if(pos < g_first_inner_row || pos > g_last_inner_row) { return g_off_alpha; }
	if(pos < g_fade_in_end) { return pos / (g_fade_in_end * (1.0 + g_off_alpha)) + g_off_alpha; }
	if(pos > g_fade_out_start) {
		return (1.0 - pos) / ((1.0 - g_fade_out_start) * (1.0 + g_off_alpha)) + g_off_alpha;
	}
	return 1.0;
}

// In frames
get_repeat_time()
{
	return FrameRate() / 6;
}

public main()
{
	new self = Self();
	new repeat, index;
	{
		new a, b, c;
		new Float:d;

		// The settings; the last ones may not be there
		wait_message(TAG("INUM"), g_count);
		wait_message(TAG("CLRW"), a, b); // columns, rows
		g_menu_columns = a;
		new rows = b;
		new page_size = g_menu_columns * rows;
		new margin_before = g_menu_columns; // redundant as written, as the next
		new margin_after = g_menu_columns;
		wait_message(TAG("MGIN"), a, b); // slots before and after: whole rows
		new rest = a % g_menu_columns;
		if(rest) {
			margin_before = a + g_menu_columns - rest;
		} else {
			margin_before = a;
		}
		rest = b % g_menu_columns;
		if(rest) {
			margin_after = b + g_menu_columns - rest;
		} else {
			margin_after = b;
		}
		new Float:column_dist = 40.0;
		new Float:row_dist = 30.0;
		if(FindMessage(TAG("DIST"), a, b)) { // never sent
			column_dist = a;
			row_dist = b;
		}
		if(FindMessage(TAG("MODE"), a, b, c)) {
			g_mode = a;
			set_scroll_mode(b);
			if(MENU_MANAGED == g_mode) {
				g_exits = c;
			} else {
				g_exits = 0;
			}
		}
		if(FindMessage(TAG("ANIM"), a, b, c)) { set_move_anim(a, b, c); }
		if(FindMessage(TAG("LOOK"), a, b, c, d)) { set_look(a, b, c, d); }

		// The first items
		init_layout(self, g_count, page_size, margin_before, margin_after, g_menu_columns, column_dist, row_dist);
		while(FindMessage(TAG("NPOS"), a, b, c, d)) { set_node_pos(a, b, c, d); }
		sleep;
		new Float:time = scroll_to(select);
		if(time > 0.95) {
			idle = 1;
		} else {
			idle = 0;
		}
		if(g_count > 0) { SendMessage(manager, TAG("SLCT"), select, get_selected_item(), -1, 0); }
	}
	new focused;
	for(;;) {
		sleep;

		// What the manager says
		read_messages(index, focused);
		if(!focused) { continue; }

		// The buttons
		new leave, held, pressed, released, repeated;
		PadState(held, pressed, released, repeated);
		if(g_mode == MENU_ALONE) {
			if(pressed & PAD_CIRCLE) {
				sndSePlay(SE_DECIDE);
				for(new i; i < listSize(); i++) {
					AnimColor(listGetAt(i), 1.0, 1.0, 1.0, 0.0, 300.0, 0.0, ANIM_FUNC_LINEAR); // fades out
				}
				return;
			}
			if(pressed & PAD_CROSS) {
				for(new i; i < listSize(); i++) {
					AnimColor(listGetAt(i), 1.0, 1.0, 1.0, 0.0, 300.0, 0.0, ANIM_FUNC_LINEAR);
				}
				wait_ms(300);
				select = -1;
				return;
			}
		} else if(pressed & PAD_CIRCLE) {
			sndSePlay(SE_DECIDE);
			SendMessage(manager, TAG("PUSH"), index, TAG("RRGT"), 0, 0);
			g_exit = TAG("PUSH");
			wait_message(TAG("PUSH"));
			leave = 1;
		} else if(pressed & PAD_CROSS) {
			SendMessage(manager, TAG("PUSH"), index, TAG("RDWN"), 0, 0);
			g_exit = TAG("PUSH");
			wait_message(TAG("PUSH"));
			leave = 1;
		} else if(pressed & PAD_TRIANGLE) {
			SendMessage(manager, TAG("PUSH"), index, TAG("RUP"), 0, 0);
			g_exit = TAG("PUSH");
			wait_message(TAG("PUSH"));
			leave = 1;
		} else if(pressed & PAD_SQUARE) {
			SendMessage(manager, TAG("PUSH"), index, TAG("RLFT"), 0, 0);
			g_exit = TAG("PUSH");
			wait_message(TAG("PUSH"));
			leave = 1;
		} else if(pressed & PAD_SELECT) {
			SendMessage(manager, TAG("PUSH"), index, TAG("SLCT"), 0, 0);
			g_exit = TAG("PUSH");
			wait_message(TAG("PUSH"));
			leave = 1;
		} else if(pressed & PAD_START) {
			SendMessage(manager, TAG("PUSH"), index, TAG("STRT"), 0, 0);
			g_exit = TAG("PUSH");
			wait_message(TAG("PUSH"));
			leave = 1;
		}

		// The directions; past the first or last item the focus may leave
		if((repeat <= 0 && repeated & PAD_UP) || pressed & PAD_UP) {
			repeat = get_repeat_time();
			if(scroll_up_mask & PAD_UP) { leave = !move_back(index); }

			// To the manager
			if(leave) { leave = g_exits & EXIT_UP; }
			if(leave) { g_exit = TAG("UP"); }
		} else if((repeat <= 0 && repeated & PAD_DOWN) || pressed & PAD_DOWN) {
			repeat = get_repeat_time();
			if(scroll_down_mask & PAD_DOWN) { leave = !move_forward(index); }
			if(leave) { leave = g_exits & EXIT_DOWN; }
			if(leave) { g_exit = TAG("DOWN"); }
		} else if((repeat <= 0 && repeated & PAD_LEFT) || pressed & PAD_LEFT) {
			repeat = get_repeat_time();
			if(scroll_up_mask & PAD_LEFT) { leave = !move_back(index); }
			if(leave) { leave = g_exits & EXIT_LEFT; }
			if(leave) { g_exit = TAG("LEFT"); }
		} else if((repeat <= 0 && repeated & PAD_RIGHT) || pressed & PAD_RIGHT) {
			repeat = get_repeat_time();
			if(scroll_down_mask & PAD_RIGHT) { leave = !move_forward(index); }
			if(leave) { leave = g_exits & EXIT_RIGHT; }
			if(leave) { g_exit = TAG("RIGT"); }
		}
		if(leave) {
			SendMessage(manager, TAG("FOCS"), g_exit, 0, 0, 0);
			focused = 0;
			unfocus_items(select);
			continue;
		}
		if(repeat > 0) { repeat--; }

		// To the item
		if(1 != g_locked) {
			new last = select;
			new item, last_item;
			last_item = get_selected_item();
			new Float:time = scroll_to(index);
			if(time > 0.9) {
				idle = 1;
			} else {
				idle = 0;
			}
			select = index;
			if(select != last) {
				item = get_selected_item();
				if(!has_item(last_item)) { last_item = 0; } // destroyed
				SendMessage(manager, TAG("SLCT"), select, item, last, last_item);
			}
		}
	}
	return;
}

// 0 on the first item
move_back(&index)
{
	if(select >= g_menu_columns) {
		sndSePlay(SE_CURSOR);
		index = select - g_menu_columns;
	} else {
		sndSePlay(SE_CURSOR);
		if(loop) {
			index = select - g_menu_columns;
		} else {
			index = 0;
			return 0;
		}
	}
	return 1;
}

read_messages(&index, &focused)
{
	new msg, a, b, c;
	new Float:d;
	while(RecvMessage(msg, a, b, c, d)) {
		if(msg == TAG("FOCS")) { // it has the focus
			g_from = a;
			if(g_exit == TAG("LEFT") && g_from == TAG("RTRN")) { // where it was, or next to it
				if(select > 0) { index = select - 1; }
			}
			if(g_exit == TAG("RIGT") && g_from == TAG("RTRN")) {
				if(select + 1 < g_count) { index = select + 1; }
			}
			if(g_exit == TAG("PUSH") && g_from == TAG("RTRN")) {
			}
			if(1 != g_locked) { focus_items(index); }
			focused = 1;
			sleep;
		} else if(msg == TAG("FOUT")) { // it must leave it; never sent
			g_exit = a;
			SendMessage(manager, TAG("FOCS"), g_exit, 0, 0, 0);
			focused = 0;
			unfocus_items(select);
		} else if(msg == TAG("NPOS")) {
			set_node_pos(a, b, c, d);
		} else if(msg == TAG("ANIM")) {
			set_move_anim(a, b, c);
		} else if(msg == TAG("MODE")) {
			g_mode = a;
			set_scroll_mode(b);
			if(MENU_MANAGED == g_mode) {
				g_exits = c;
			} else {
				g_exits = 0;
			}
		} else if(msg == TAG("STTX")) { // for all the items; never sent
			for(new i; i < listSize(); i++) { SendMessage(listGetAt(i), TAG("STTX"), a, b, c, 0); }
		} else if(msg == TAG("GITM")) { // the object in a slot
			new slot = a;
			new to = b;
			if(slot >= 0 && slot < listSize()) {
				SendMessage(to, TAG("GITM"), listGetAt(slot), 0, 0, 0);
			} else {
				SendMessage(to, TAG("GITM"), 0, 0, 0, 0);
			}
		} else {
			printf("WARNING : listcontrol may lost a message!!\n");
		}
	}
}

// 0 on the last item
move_forward(&index)
{
	if(select + g_menu_columns < g_count) {
		sndSePlay(SE_CURSOR);
		index = select + g_menu_columns;
	} else {
		sndSePlay(SE_CURSOR);
		if(loop) {
			index = select + g_menu_columns;
		} else {
			index = g_count - 1;
			return 0;
		}
	}
	return 1;
}

get_selected_item()
{
	new slot;
	slot = select - visible_top_index;
	if(slot >= 0 && slot < listSize()) { return listGetAt(slot); }
	return 0;
}

has_item(item)
{
	new i;
	new count = listSize();
	i = 0;
	for(; i < count; i++) {
		if(listGetAt(i) == item) { break; }
	}
	if(i >= count) { return 0; }
	return 1;
}
