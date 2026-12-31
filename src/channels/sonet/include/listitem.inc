// An item of a list: moves along the path of the list and fades

#if defined _listitem_included
	#endinput
#endif
#define _listitem_included

#include <bn>
#include "scroll.inc"

new g_path; // of the list
new g_item;
new Float:g_pos; // on the path, from 0.0 to 1.0
new Float:g_from_pos;
new Float:g_to_pos;
new g_slot_count;
public itemindex; // -1: an empty slot
new g_alpha_changed;
public Float:anim_time = 600.0; // of the next move
public Float:delay_time;
new g_scroll_mode = SCROLL_LINE;
public timer_func = ANIM_FUNC_EXPONENT;
new g_look_mode; // 1: turns to the target
new Float:g_look_target;
new Float:g_fade_time = 500.0;
new Float:g_meta_alpha = 1.0;
public Float:dst_alpha;
public Float:idle_alpha = 0.7;
public Float:focus_alpha = 1.0;
public setdir; // turns along the line from the origin to it; always 0
public focus; // the frame of the focus
public focus_index = -1;
public debug; // always 0

// Reads the "INIT" of the list; gives the number of the item
/* @line 61 */
stock init_item(item)
{
	new index, pos, slot_count, frame;

	g_item = item;
	SetOptionI(g_item, TAG("FLIP"), 0);


	// From the list
	wait_message(TAG("INIT"), index, pos, slot_count, frame);




	g_path = Parent(0);
	itemindex = index;
	g_to_pos = pos;
	g_pos = g_to_pos;
	g_from_pos = g_to_pos;
	g_slot_count = slot_count;
	focus = frame;
	{ new Float:x, Float:y, Float:z; // its place on the path
		get_path_pos(g_path, g_pos, g_slot_count, x, y, z);
		SetPos(g_item, x, y, z, 0);
	}



	return itemindex;
}

// At every frame; index is not read
/* @line 93 */
stock update_item(index)
{
	new msg;
	new a, Float:b, c, d;


	while(RecvMessage(msg, a, b, c, d))
	{

		// The objects in it: how many
		if(msg == TAG("NCLD")) { // never sent
			new to = a;
			SendMessage(to, TAG("NCLD"), listSize(), 0, 0, 0);
		} else if(msg == TAG("ACLD")) { // another
			listAddLast(a);
		} else if(msg == TAG("GCLD")) { // the one with a number
			new child_index = a, Float:child_to = b;
			new child = child_index >= 0 && child_index < listSize() ? listGetAt(child_index) : 0;
			SendMessage(child_to, TAG("GCLD"), child, 0, 0, 0);
		} else if(msg == TAG("ICLD")) { // another, at a place; never sent
			new insert_index = a, Float:insert_item = b;
			if(insert_index >= 0 && insert_index < listSize()) { listInsert(insert_index, insert_item); }
		} else if(msg == TAG("RCLD")) { // one less; never sent
			new remove_index = a;
			if(remove_index >= 0 && remove_index < listSize()) { listRemoveAt(remove_index); }

		}
		if(msg == TAG("MODE"))
		{
			g_scroll_mode = a;
		}
		if(msg == TAG("TIME")) // of the next move
		{
			anim_time = a;
			delay_time = b;
			timer_func = c;
		}
		// Moves
		if(msg == TAG("SCRL"))
		{




			g_to_pos = a;
			g_from_pos = g_pos;
			new Float:x, Float:y, Float:z;
			get_path_pos(g_path, g_to_pos, g_slot_count, x, y, z);
			switch(c) {
				case SCROLL_ALONG_CURVE:
				{
					AnimTimerManager(g_item, anim_time, delay_time, timer_func);
					AnimDoTimer(g_item, ANIM_TIMER);
					g_scroll_mode = SCROLL_ALONG_CURVE;
				}
				case SCROLL_LINE:
				{
					AnimMoveLine(g_item, x, y, z, anim_time, delay_time, timer_func);
					g_scroll_mode = SCROLL_LINE;
				}
				case SCROLL_HERMITE:
				{
					AnimMoveHermite(g_item, x, y, z, anim_time, delay_time, timer_func, 1.0);
					g_scroll_mode = SCROLL_HERMITE;
				}
			}
		}
		if(msg == TAG("LOOK")) // as LookAt
		{
			g_look_mode = a;
			g_look_target = b;
		}
		if(msg == TAG("FADE")) // alpha and time; never sent
		{
			g_meta_alpha = a;
			g_fade_time = b;
			g_alpha_changed = 1;
		}

		/* @line 208 */
		if(msg == TAG("FOCS")) // the item with the focus, and the alpha of this slot
		{


			dst_alpha = b * idle_alpha;
			focus_index = a;
			if(itemindex == focus_index) {
				dst_alpha = focus_alpha;
			}

			g_alpha_changed = 1;
		}
	}
	{



		new Float:t = AnimGetCurrTime(g_item, ANIM_TIMER); // the move along the path
		g_pos = g_from_pos + (g_to_pos - g_from_pos) * t;


		if(SCROLL_ALONG_CURVE == g_scroll_mode) {
			new Float:x, Float:y, Float:z;
			get_path_pos(g_path, g_pos, g_slot_count, x, y, z);
			SetPos(g_item, x, y, z, 0);


			if(setdir) { SetDir(g_item, x, y, z, 0.0, 1.0, 0.0, 0); }

		}

		if(g_look_mode == 1) { LookAt(g_item, g_look_target, 0.0, 0.0, 0.0, 0, 0.0, 0.0, 0.0); }


		if(g_alpha_changed == 1) {
			if(itemindex < 0) { dst_alpha = 0.0; } // an empty slot
			fade_children(dst_alpha);
			g_alpha_changed = 0;
		}
	}
}

/* @line 254 */
stock get_path_pos(path, Float:pos, slot_count, &Float:x, &Float:y, &Float:z)
{
	GetPosHermite(path, x, y, z, pos, slot_count);
}

// The item and the objects in it
/* @line 261 */
stock fade_children(Float:alpha)
{
	new Float:r, Float:g, Float:b, Float:a;

	alpha = alpha * g_meta_alpha;

	// Keeps the color
	GetColor(g_item, r, g, b, a);
	AnimColor(g_item, r, g, b, alpha, g_fade_time, 0.0, ANIM_FUNC_LINEAR);


	new count = listSize();
	for(new i; i < count; i++) {
		new child = listGetAt(i);
		GetColor(child, r, g, b, a);
		AnimColor(child, r, g, b, alpha, g_fade_time, 0.0, ANIM_FUNC_LINEAR);
	}
}
