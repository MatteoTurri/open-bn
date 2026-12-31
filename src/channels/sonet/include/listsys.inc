// A list whose items (listitem.inc) move along a path of slots, created when they come into sight

#if defined _listsys_included
	#endinput
#endif
#define _listsys_included

#include <bn>

#include "scroll.inc"
#include "focus.inc"

// Place of a slot, by its number
forward Float:get_node_x(slot, columns);
forward Float:get_node_y(slot, columns);
forward Float:get_node_z(slot, columns);
// Alpha of the item in a slot
forward Float:get_slot_alpha(slot);

// Where the items have changed since the last move
const SCROLL_DIR_NONE = 0;
const SCROLL_DIR_FORWARD = 1; // gone at the start, or new at the end
const SCROLL_DIR_BACKWARD = 2; // the opposite

public manager; // the script that creates the items
public focus; // the frame of the focus, always 0
public scroll_top; // first item in sight
new g_page_size; // slots in sight
new g_margin_before; // slots before them
new g_margin_after; // and after
new g_list_count;
public visible_top_index; // item in the first slot
new g_columns = 1;
new g_slot_count; // all of them
public loop; // the first item follows the last
public destroy = 1; // the items that go out of sight
public event_mask; // 2: tells the manager of them; always 0
public debug; // always 0
new g_scroll_dir; // SCROLL_DIR_*
new g_focused; // the item with the focus
new g_moves; // not read
new Float:g_focus_pos; // place of the focus on the path, from 0.0 to 1.0
new Float:g_slot_step; // from a slot to the next
new g_path;
new Float:g_move_time = 600.0;
new Float:g_move_delay;
new g_scroll_mode = SCROLL_LINE;
new g_move_curve = ANIM_FUNC_EXPONENT;
new g_look_mode;
new g_look_c; // not read by the items
new g_look_target;
new Float:g_look_d; // the same
new g_blanks_before; // slots without an item
new g_blanks_after;
new Float:g_column_dist = 40.0; // between the slots
new Float:g_row_dist = 30.0;
new g_last_row;
new Float:g_first_inner_row; // out of these two the items are the faintest
new Float:g_last_inner_row;
new Float:g_fade_in_end; // between these two the items are full
new Float:g_fade_out_start;
new Float:g_off_alpha = 0.15;
public fade = 1; // the items near the ends

stock init_layout(parent, item_count, page_size, margin_before, margin_after, columns,
		Float:column_dist, Float:row_dist)
{
	g_focused = 0;
	g_list_count = item_count;
	g_page_size = page_size;
	g_margin_before = margin_before;
	g_margin_after = margin_after;
	g_columns = columns;
	g_slot_count = g_margin_before + g_margin_after + g_page_size;
	g_column_dist = column_dist;
	g_row_dist = row_dist;
	if(g_slot_count > 0) {
		g_slot_step = 1.0 / float(g_slot_count - 1);
		g_focus_pos = float(g_focused - visible_top_index) * g_slot_step;
	} else {
		g_focus_pos = 0.0;
	}

	// The path, with the places of the slots
	g_scroll_dir = SCROLL_DIR_NONE;
	g_path = CreateHermite(parent);
	SetPos(g_path, 0.0, 0.0, 0.0, 0);
	InitNodeArray(g_path, g_slot_count, 1);
	for(new i = -g_margin_before; i < g_margin_after + g_page_size; i++) {
		SetNodePos(g_path, get_node_x(i, g_columns), get_node_y(i, g_columns), get_node_z(i, g_columns),
				i + g_margin_before);
	}

	// Where the items fade, on the path from 0.0 to 1.0
	g_last_row = g_slot_count / g_columns - 1;
	g_first_inner_row = 1.0 / float(g_last_row);
	g_last_inner_row = float(g_last_row - 1) / float(g_last_row);
	g_fade_in_end = float(g_margin_before / g_columns) / float(g_last_row);
	g_fade_out_start = float((g_slot_count - g_margin_after) / g_columns - 1) / float(g_last_row);
}

// As LookAt
stock set_look(mode, target, c, Float:d)
{
	g_look_mode = mode;
	g_look_c = c;
	g_look_target = target;
	g_look_d = d;
}

stock set_move_anim(Float:time, Float:delay, curve)
{
	g_move_time = time;
	g_move_delay = delay;
	g_move_curve = curve;
}

// SCROLL_*
stock set_scroll_mode(mode)
{
	g_scroll_mode = mode;
}

stock set_node_pos(slot, Float:x, Float:y, Float:z)
{
	SetNodePos(g_path, x, y, z, slot);
}

stock focus_items(index)
{
	for(new i; i < listSize(); i++) {
		new item = listGetAt(i);
		if(item) { SendMessage(item, TAG("FOCS"), index, get_slot_alpha(i), 0, 0); }
	}
}

stock unfocus_items(index)
{
	set_focus(focus, 0, 0, 0.5, 60.0, 60.0, 1);
	for(new i; i < listSize(); i++) {
		new item = listGetAt(i);
		if(item) { SendMessage(item, TAG("FOCS"), -2, get_slot_alpha(i), 0, 0); }
		i = i + index * 0; // redundant as written
	}
}

// Creates and destroys the items at the two ends, then moves all of them; -1.0 when it cannot, else the time
// of the move, from 0.0 to 1.0
stock Float:scroll_to(&index)
{
	if(!g_path) { return -1.0; }
	if(!loop && index < 0) { return -1.0; }
	new row_start = g_columns * (index / g_columns); // its first item

	// One item at a time, until they cover the rows around index
	for(;;) {
		if(0 == g_list_count) { break; }

		// The first time
		if(0 == listSize()) {
			if(debug) { printf("----------------- 1 -----------------\n"); }
			g_focused = -1;
			visible_top_index = row_start - g_margin_before;
			if(g_list_count <= g_page_size) {
				visible_top_index = 0 - g_margin_before;
			} else if(visible_top_index + (g_margin_before + g_page_size) > g_list_count - 1) {
				new last_row = (g_list_count - 1) / g_columns * g_columns; // the last page is full
				visible_top_index = last_row + g_columns - (g_margin_before + g_page_size);
			}
			if(debug) { printf("visible %d \n", visible_top_index); }
		}

		// One too many at the start
		if(visible_top_index + (g_margin_before + g_page_size) < row_start + g_columns) {
			if(debug) {
				printf("---------- scroll-out:up --------- %d, %d\n", visible_top_index, row_start);
			}
			new old_index = visible_top_index;
			new old_item = listGetAt(0);
			if(g_focused == old_index) { set_focus(focus, 0, 0, 0.5, 60.0, 60.0, 1); }
			if(event_mask & 2) { // the manager answers when it is done
				SendMessage(manager, TAG("SCRO"), old_index, old_item, TAG("UP"), 0);
				wait_message(TAG("SCRO"));
			}
			if(destroy) { Destroy(old_item); }
			listRemoveAt(0);
			g_scroll_dir = SCROLL_DIR_FORWARD;
			if(visible_top_index < 0) { g_blanks_before--; }
			if(debug) { printf("remove item - %d\n", old_index); }
			visible_top_index++;
			if(debug) {
				printf("---------- scroll-out:up --------- %d, %d\n", visible_top_index, row_start);
			}
			continue;
		}

		// One too many at the end
		if(visible_top_index + listSize() > row_start + g_margin_after + g_page_size) {
			if(debug) {
				printf("---------- scroll-out:down --------- %d, %d\n", visible_top_index, row_start);
			}
			new old_index = visible_top_index + listSize() - 1;
			new old_item = listGetAt(listSize() - 1);
			if(g_focused == old_index) { set_focus(focus, 0, 0, 0.5, 60.0, 60.0, 1); }
			if(event_mask & 2) {
				SendMessage(manager, TAG("SCRO"), old_index, old_item, TAG("DOWN"), 0);
				wait_message(TAG("SCRO"));
			}
			if(destroy) { Destroy(old_item); }
			listRemoveAt(listSize() - 1);
			g_scroll_dir = SCROLL_DIR_BACKWARD;
			if(old_index >= g_list_count) { g_blanks_after--; }
			if(debug) { printf("remove item - %d\n", old_index); }
			if(debug) {
				printf("---------- scroll-out:down --------- %d, %d\n", visible_top_index, row_start);
			}
			continue;
		}

		// One is missing at the start
		if(visible_top_index + g_margin_before > row_start) {
			if(debug) {
				printf("---------- scroll-in:up --------- %d, %d\n", visible_top_index, row_start);
			}
			new new_index = visible_top_index - 1;
			if(loop) { // it comes from the other end
				if(new_index < 0) {
					g_blanks_before++;
					new_index = new_index + g_list_count;
				} else if(new_index >= g_list_count) {
					g_blanks_after++;
					new_index = new_index - g_list_count;
				}
			}
			new new_item;
			SendMessage(manager, TAG("ITEM"), Self(), g_path, new_index, 0); // the manager creates it
			wait_message(TAG("ITEM"), new_item);
			if(new_index < 0) { // an empty slot
				g_blanks_before++;
				new_index = -1;
			}
			if(new_index >= g_list_count) {
				g_blanks_after++;
				new_index = -1;
			}
			new pos; // 0: from the start of the path
			SendMessage(new_item, TAG("INIT"), new_index, pos, g_slot_count, focus);
			SendMessage(new_item, TAG("MODE"), g_scroll_mode, 0, 0, 0);
			SendMessage(new_item, TAG("LOOK"), g_look_mode, g_look_target, g_look_c, g_look_d);
			listInsert(0, new_item);
			g_scroll_dir = SCROLL_DIR_BACKWARD;
			if(debug) { printf("add item - %d\n", new_index); }
			visible_top_index--;
			if(debug) {
				printf("---------- scroll-in:up --------- %d, %d\n", visible_top_index, row_start);
			}
			continue;
		}

		// One is missing at the end
		if(visible_top_index + listSize() < row_start + g_margin_after || listSize() < g_slot_count) {
			if(debug) {
				printf("---------- scroll-in:down ---------- %d, %d\n", visible_top_index, row_start);
			}
			new new_index = visible_top_index + listSize();
			if(loop) {
				if(new_index < 0) {
					g_blanks_before++;
					new_index = new_index + g_list_count;
				} else if(new_index >= g_list_count) {
					g_blanks_after++;
					new_index = new_index - g_list_count;
				}
			}
			new new_item;
			SendMessage(manager, TAG("ITEM"), Self(), g_path, new_index, listSize());
			wait_message(TAG("ITEM"), new_item);
			if(new_index < 0) {
				g_blanks_before++;
				new_index = -1;
			}
			if(new_index >= g_list_count) {
				g_blanks_after++;
				new_index = -1;
			}
			new Float:pos = 1.0; // from the end of the path
			SendMessage(new_item, TAG("INIT"), new_index, pos, g_slot_count, focus);
			SendMessage(new_item, TAG("MODE"), g_scroll_mode, 0, 0, 0);
			SendMessage(new_item, TAG("LOOK"), g_look_mode, g_look_target, g_look_c, g_look_d);
			listAddLast(new_item);
			g_scroll_dir = SCROLL_DIR_FORWARD;
			if(debug) { printf("add item - %d\n", new_index); }
			if(debug) {
				printf("---------- scroll-in:down ---------- %d, %d\n", visible_top_index, row_start);
			}
			continue;
		}
		break;
	}

	// All of them to their new places, one after the other
	g_focus_pos = float(index - visible_top_index) * g_slot_step;
	if(g_focused != index) { g_moves = g_moves + (index - g_focused); }
	if(g_scroll_dir == SCROLL_DIR_FORWARD) {
		for(new i; i < listSize(); i++) {
			new item = listGetAt(i);
			new order = i - g_blanks_before < 0 ? 0 : i - g_blanks_before;
			if(Float:AnimGetCurrTime(item, ANIM_TIMER) <= 0.8) { order = 0; } // still moving
			SendMessage(item, TAG("TIME"), g_move_time, g_move_delay * float(order), g_move_curve, 0);
			SendMessage(item, TAG("SCRL"), i * g_slot_step, g_focus_pos, g_scroll_mode, 0);
		}
		AnimTimerManager(g_path, g_move_time, 0.0, g_move_curve);
		AnimDoTimer(g_path, ANIM_TIMER);
		g_scroll_dir = SCROLL_DIR_NONE;
		g_moves = 0;
	} else if(g_scroll_dir == SCROLL_DIR_BACKWARD) {
		for(new i = listSize() - 1; i >= 0; i--) { // from the last one
			new item = listGetAt(i);
			new order = listSize() - 1 - i - g_blanks_after < 0 ? 0 : listSize() - 1 - i - g_blanks_after;
			if(Float:AnimGetCurrTime(item, ANIM_TIMER) <= 0.8) { order = 0; }
			SendMessage(item, TAG("TIME"), g_move_time, g_move_delay * float(order), g_move_curve, 0);
			SendMessage(item, TAG("SCRL"), i * g_slot_step, g_focus_pos, g_scroll_mode, 0);
		}
		AnimTimerManager(g_path, g_move_time, 0.0, g_move_curve);
		AnimDoTimer(g_path, ANIM_TIMER);
		g_scroll_dir = SCROLL_DIR_NONE;
		g_moves = 0;
	}

	// From an end to the other
	if(loop) {
		if(index < 0) {
			index = g_list_count - 1;
			visible_top_index = g_list_count - 1 - g_margin_before;
		} else if(index >= g_list_count) {
			index = 0;
			visible_top_index = 0 - g_margin_before;
		}
	}
	for(new i; i < listSize(); i++) {
		new item = listGetAt(i);
		if(item) {
			if(g_focused != index) { SendMessage(item, TAG("FOCS"), index, get_slot_alpha(i), 0, 0); }
		}
	}
	g_focused = index;
	scroll_top = visible_top_index + g_margin_before;
	new Float:time = AnimGetCurrTime(g_path, ANIM_TIMER);
	return time;
}
