// /opt0/bn/script/parts/context_menu.bnx: Small 2.1.0, sc -d0 -t0 -\ -C+ -P+ -;+ -iinclude
// A menu of the TEXT tags of a group (argument "xml_group") on a turning drum

#include <core>
#include <bn>

#pragma dynamic 1280

forward Float:get_item_x(Float:offset);
forward Float:get_item_y(Float:offset);
forward Float:get_item_z(Float:offset);
forward Float:get_item_alpha(Float:offset);

#include "wait.inc"

#include <float>

#include "text.inc"

public select; // -1 when cancelled
new g_rows_above = 4; // kept above the selected one
new g_rows_below = 4; // kept from the selected one down

// A sixth of a second, in frames
get_repeat_pause()
{
	return FrameRate() / 6;
}

// Not used
public context_menu_main()
{
	new self = Self();
	new Float:scroll;
	new top_index;
	new up_repeat_wait;
	new down_repeat_wait;
	new group[256];

	GetArg("xml_group", group, 256);
	new count = count_group_tags("TEXT", group);
	for(;;) {
		new moved;
		{
			new held;
			new pressed;
			new released;
			new repeated;
			PadState(held, pressed, released, repeated, -1);

			// Move the selection
			if(select + 1 < count && ((down_repeat_wait <= 0 && repeated & PAD_DOWN) || pressed & PAD_DOWN)) {
				select++;
				moved = 1;
				up_repeat_wait = get_repeat_pause(); // up does not repeat for a while
			}

			if(select - 1 >= 0 && ((up_repeat_wait <= 0 && repeated & PAD_UP) || pressed & PAD_UP)) {
				select--;
				moved = 1;
				down_repeat_wait = get_repeat_pause();
			}

			if(pressed & PAD_CIRCLE) {
				// The others fade out, the chosen one blinks
				for(new i; i < listSize(); i++) {
					AnimColor(listGetAt(i), 1.0, 1.0, 1.0, 0.0, 300.0, 0.0, ANIM_FUNC_LINEAR);
				}
				AnimColor(listGetAt(select - top_index), 1.0, 1.0, 1.0, 1.0, 200.0, 0.0, ANIM_FUNC_LINEAR);
				wait_ms(200);
				AnimColor(listGetAt(select - top_index), 1.0, 1.0, 1.0, 0.5, 200.0, 0.0, ANIM_FUNC_LINEAR);
				wait_ms(200);
				AnimColor(listGetAt(select - top_index), 1.0, 1.0, 1.0, 1.0, 200.0, 0.0, ANIM_FUNC_LINEAR);
				wait_ms(200);
				AnimColor(listGetAt(select - top_index), 1.0, 1.0, 1.0, 0.0, 400.0, 0.0, ANIM_FUNC_LINEAR);
				wait_ms(400);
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

			// Turn the drum towards the selection
			new Float:target = 1.0 * select;
			scroll = scroll + (target - scroll) / 10;
			if(moved) {
				printf("select = %d\n", select);
				printf("visible_top_index = %d\n", top_index);
				printf("listSize() = %d\n", listSize());
			}
		}

		// Only the rows near the selection have an object
		for(;;) {
			if(0 == count) {
				break;
			}
			if(0 == listSize()) { // the first one
				printf("----------------- 1 -----------------\n");
				new index;
				top_index = 0;
				select = 0;
				new item = CreateNull(self);
				SetPos(item, get_item_x(0.0), get_item_y(0.0), get_item_z(0.0), 0);
				SetColor(item, 1.0, 1.0, 1.0, 0.0);
				{
					new script[256];
					GetArg("item_script", script, 256);
					new args[256];

					// NOTE: bug: the script name is passed as the group
					sprintf(args, "xml_group = %s ; index = %d", script, index);
					AttachScript(item, "item_main", script, args);
				}

				listAddLast(item);
				printf("add item - %d\n", 0);
				continue;
			}

			// Too far above: remove the first
			if(top_index < select - g_rows_above) {
				printf("----------------- 2 -----------------\n");
				new index = top_index;
				new item = listGetAt(0);
				Destroy(item);
				listRemoveAt(0);
				top_index++;
				printf("remove item - %d\n", index);
				continue;
			}

			// Too far below: remove the last
			if(top_index + listSize() - 1 > select + g_rows_below - 1) {
				printf("----------------- 3 -----------------\n");
				new index = top_index + listSize() - 1;
				new item = listGetAt(listSize() - 1);
				Destroy(item);
				listRemoveAt(listSize() - 1);
				printf("remove item - %d\n", index);
				continue;
			}

			// Add one at the top
			if(top_index - 1 >= 0 && top_index - 1 >= select - g_rows_above) {
				printf("----------------- 4 -----------------\n");
				new index = top_index - 1;
				new item = CreateNull(self);
				new Float:offset = 1.0 * (index - select);
				SetPos(item, get_item_x(offset), get_item_y(offset), get_item_z(offset), 0);
				SetColor(item, 1.0, 1.0, 1.0, 0.0);
				{
					new script[256];
					GetArg("item_script", script, 256);
					new args[256];

					// NOTE: bug: the script name is passed as the group
					sprintf(args, "xml_group = %s ; index = %d", script, index);
					AttachScript(item, "item_main", script, args);
				}

				listInsert(0, item);
				top_index--;
				printf("add item - %d\n", index);
				continue;
			}

			// Add one at the bottom
			if(top_index + listSize() < count && top_index + listSize() < select + g_rows_below) {
				printf("----------------- 5 -----------------\n");
				new index = top_index + listSize();
				new item = CreateNull(self);
				new Float:offset = 1.0 * (index - select);
				SetPos(item, get_item_x(offset), get_item_y(offset), get_item_z(offset), 0);
				SetColor(item, 1.0, 1.0, 1.0, 0.0);
				{
					new script[256];
					GetArg("item_script", script, 256);
					new args[256];

					// NOTE: bug: the script name is passed as the group
					sprintf(args, "xml_group = %s ; index = %d", script, index);
					AttachScript(item, "item_main", script, args);
				}

				listAddLast(item);
				printf("add item - %d\n", index);
				continue;
			}

			break;
		}

		// Place the rows on the drum
		for(new i; i < listSize(); i++) {
			new item = listGetAt(i);
			new Float:offset = i + top_index - scroll;
			SetPos(item, get_item_x(offset), get_item_y(offset), get_item_z(offset), 0);
			SetColor(item, 1.0, 1.0, 1.0, get_item_alpha(offset));
		}

		if(up_repeat_wait > 0) {
			up_repeat_wait--;
		}
		if(down_repeat_wait > 0) {
			down_repeat_wait--;
		}
		sleep;
	}

	return;
}

// The place of a row, offset rows from the selection
Float:get_item_x(Float:offset)
{
	return 0.0 * offset;
}

Float:get_item_y(Float:offset)
{
	return -50.0 * sin(0.4 * offset); // 0.4 radians for each row
}

Float:get_item_z(Float:offset)
{
	return -100.0 + 100.0 * cos(0.4 * offset);
}

Float:get_item_alpha(Float:offset)
{
	new Float:alpha;

	// 0.0 at the first and the last row
	if(offset < 0.0) {
		alpha = 1.0 - -offset / g_rows_above;
	} else {
		alpha = 1.0 - offset / (g_rows_below - 1);
	}
	if(alpha < 0.0) {
		alpha = 0.0;
	}
	if(alpha > 1.0) {
		alpha = 1.0;
	}
	return alpha;
}
