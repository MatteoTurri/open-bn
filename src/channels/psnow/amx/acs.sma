// amx/acs.bnx: Small 1.8.4, sc -d1 -t0 -\ -C+ -P+ -;+ KIT=5
// The list of the accessories, with an image of each one; circle opens its text

#include <bn>
#pragma dynamic 1024
/* @files 1 */
#include "image.inc"
#include "camera.inc"
/* @files 1 */
#include "background.inc"
#include "text_area.inc"
#include "shooting_star.inc"

const SLOT_MAX = 8; // items in memory
const SLOT_LINES = 3; // of each one
const LABEL_MAX2 = 24; // SLOT_MAX * SLOT_LINES
const ROW_MAX = 13; // of the list

new Float:g_list_top = 75.0; // y of the first line
new Float:g_list_bottom = -96.0;
new g_switch_time = 150; // in ms
new Float:g_move_time = 300.0;
new Float:g_thumb_h;
new Float:g_thumb_step; // for each item
new g_unused; // not read
new Float:g_label_colors[2][4] = { // without and with the cursor
	{1.0, 1.0, 1.0, 1.0},
	{1.0, 1.0, 0.0, 1.0}
};
new Float:g_image_pos[3] = {180.0};
new Float:g_image_away[2][3] = { // away from there: the items below, and above
	{400.0, 0.0, -100.0},
	{-400.0, 100.0, -400.0}
};
new g_root;
new g_bg; // only checked
new g_item_count;
new g_group_node;
new g_item_node; // the last item that was read
new g_last_item_node;
new g_item_node_index;
new g_labels[LABEL_MAX2];
new g_image_roots[SLOT_MAX];
new g_image_arms[SLOT_MAX];
new g_images[SLOT_MAX];
new g_track;
new g_thumb;
new g_slot_items[SLOT_MAX]; // the item that each slot has
new g_slot_shown[SLOT_MAX];
new g_slot_lines[SLOT_MAX];
new g_slot_labels[SLOT_MAX]; // its first label
new g_slot_rows[SLOT_MAX]; // the row of its first line
new g_image_state[SLOT_MAX]; // 2: it can come in
new g_image_urls[SLOT_MAX][32];
new g_titles[SLOT_LINES][64]; // of the last item that was read
new g_item_texts[LABEL_MAX2][64];
new g_unused2; // not read
new g_cursor;
new g_detail_open;
new g_detail_labels[SLOT_LINES];
new g_move_timer; // the list waits for it
new g_last_button;
new g_frame[2][3]; // left and right: up, side and down

/* @line 168 */
main()
{
	if(is_bg_loaded()) {
		bg_set_page(PAGE_TEXT);
	}

	bg_start_shooting_stars();

	new held, pressed, released, repeated;
	new msg, a, b, c;

	init_camera();

	g_root = Self();
	g_bg = wndGetScene(WND_BG);
	assert g_bg;

	bg_set_page(PAGE_ACS);

	g_detail_open = 0;
	create_list();
	show_first_items();
	fade_in_scroll_bar();
	set_item_color(0, 1, 1);










	SetSystemParam(SYS_PADHELP, PADHELP_CIRCLE | PADHELP_CROSS);
	for(;;)
	{
		while(RecvMessage(msg, a, b, c))
		{
			if(msg == TAG("DEND")) // the image of an accessory is ready
			{
				new slot;

				if((slot = find_slot(a)) >= 0)
				{
					g_image_state[slot] = 2;
				}
			}

			else if(msg == TAG("DERR"))
			{
			}
		}

		PadState(held, pressed, released, repeated);
		if(0 == g_detail_open) // the list
		{
			new top = find_top_slot();
			new bottom = find_bottom_slot();


			if(g_item_count == 5) {
				update_list_arrows(5, g_slot_items[top], 5);
			} else
				update_list_arrows(g_item_count, g_slot_items[top], g_slot_items[bottom]);
			if(ANIM_DONE == AnimGetState(g_move_timer, ANIM_MOVE)) // it is still
			{
				on_button(repeated);
			}
		}
		else
		{
			update_arrows();
			if(is_text_still() == 1)
			{
				on_detail_button(repeated);
			}
		}
		update_image();
		sleep;
	}
	return;
}

new Float:g_arm_x = 190.0; // of the arms, which carry nothing
new Float:g_arm_y; // always 0
new Float:g_arm_z = -600.0;
new Float:g_arm_length = 600.0;

/* @line 259 */
on_detail_button(repeated)
{
	if(repeated & PAD_UP) // the text scrolls
	{
		scroll_text(0);
	}
	else if(repeated & PAD_DOWN)
	{
		scroll_text(1);
	}
	else if(repeated & PAD_CROSS) // back to the list
	{
		sndSePlay(SE_CANCEL);
		switch_view(0);
	}
}

// The image of the item with the cursor comes in, once it is loaded
/* @line 290 */
update_image()
{
	new slot;

	new held, pressed, released, repeated;
	PadState(held, pressed, released, repeated); // not read

	if((slot = find_slot(g_cursor)) < 0)
	{
		return;
	}

	if(g_image_state[slot] == 2)
	{
		g_image_state[slot] = 1;
		Show(g_images[slot]);

		SetColor(g_images[slot], 1.0, 1.0, 1.0, 0.0);
		AnimColor(g_images[slot], 1.0, 1.0, 1.0, 1.0, 150.0 * 2.0, 0.0, ANIM_FUNC_LINEAR);
		if(g_last_button == PAD_DOWN || 0 == g_last_button) // from the side of the items below
		{
			SetPos(g_images[slot], g_image_pos[0] + g_image_away[0][0], g_image_pos[1] + g_image_away[0][1],
					g_image_pos[2] + g_image_away[0][2], 0);


			AnimMoveLine(g_images[slot], g_image_pos[0], g_image_pos[1], g_image_pos[2], 100.0 + 150.0 * 2.0,
					0.0, ANIM_FUNC_SLOWER);
		}
		else {


			SetPos(g_images[slot], g_image_pos[0] + g_image_away[1][0], g_image_pos[1] + g_image_away[1][1],
					g_image_pos[2] + g_image_away[1][2], 0);

			AnimMoveLine(g_images[slot], g_image_pos[0], g_image_pos[1], g_image_pos[2], 100.0 + 150.0 * 2.0,
					0.0, ANIM_FUNC_SLOWER);
		}
	}
}

/* @line 337 */
move_image_away(item, down)
{
	new slot;

	slot = find_slot(item);

	AnimColor(g_images[slot], 1.0, 1.0, 1.0, 0.0, 150.0 * 2.0, 0.0, ANIM_FUNC_LINEAR);
	if(0 != down)
	{
		AnimMoveHermite(g_images[slot], g_image_pos[0] + g_image_away[1][0], g_image_pos[1] + g_image_away[1][1],
				g_image_pos[2] + g_image_away[1][2], 100.0 + 150.0 * 2.0, 0.0, ANIM_FUNC_LINEAR, 1.0);
	}
	else {



		AnimMoveHermite(g_images[slot], g_image_pos[0] + g_image_away[0][0], g_image_pos[1] + g_image_away[0][1],
				g_image_pos[2] + g_image_away[0][2], 100.0 + 150.0 * 2.0, 0.0, ANIM_FUNC_LINEAR, 1.0);
	}



	g_image_state[slot] = 2;
}

/* @line 369 */
on_button(repeated)
{
	new where;
	// The item above
	if(repeated & PAD_UP)
	{
		if(g_cursor > 0)
		{
			g_last_button = PAD_UP;
			sndSePlay(SE_CURSOR);
			move_image_away(g_cursor, 0);
			g_cursor--;
			move_thumb(g_cursor);
			where = where_is_item(g_cursor);
			if(0 == where) // it is on the screen
			{
				set_item_color(g_cursor, 1, 0);
				set_item_color(g_cursor + 1, 0, 0);
			}
			else if(where == 1) // it is read, but not on the screen
			{
				scroll_list(1);
				set_item_color(g_cursor, 1, 1);
				set_item_color(g_cursor + 1, 0, 0);
			}
			else
			{
				read_item(g_cursor);
				scroll_list(1);
				set_item_color(g_cursor, 1, 1);
				set_item_color(g_cursor + 1, 0, 0);
			}

			AnimMoveLine(g_move_timer, 0.0, 0.0, 0.0, g_move_time, 0.0, ANIM_FUNC_LINEAR);
		}
	}
	else if(repeated & PAD_DOWN) // the item below
	{
		if(g_cursor < g_item_count - 1)
		{
			g_last_button = PAD_DOWN;
			sndSePlay(SE_CURSOR);
			move_image_away(g_cursor, 1);
			g_cursor++;
			move_thumb(g_cursor);
			where = where_is_item(g_cursor);
			if(0 == where)
			{
				set_item_color(g_cursor, 1, 0);
				set_item_color(g_cursor - 1, 0, 0);
			}
			else if(where == 1)
			{
				scroll_list(0);
				set_item_color(g_cursor, 1, 1);
				set_item_color(g_cursor - 1, 0, 0);
			}
			else
			{
				read_item(g_cursor);
				scroll_list(0);
				set_item_color(g_cursor, 1, 1);
				set_item_color(g_cursor - 1, 0, 0);
			}

			AnimMoveLine(g_move_timer, 0.0, 0.0, 0.0, g_move_time, 0.0, ANIM_FUNC_LINEAR);
		}
	}
	else if(repeated & PAD_CIRCLE) // its text
	{
		sndSePlay(SE_DECIDE);
		switch_view(1);
	}
	else if(repeated & PAD_CROSS)
	{
		sndSePlay(SE_CANCEL);
		go_back();
	}
}

// To the page before
/* @line 457 */
go_back()
{
	bg_stop_shooting_stars();

	new url[256];

	get_tag_attr("LINK", "link_back", "href", url, 256);
	xmlLoadStart(url, "", "", XMLLOAD_MAIN);
	wait_xml_load();
}

// The text of an accessory, with its name above
/* @line 475 */
open_detail()
{
	new node;
	new id[128];

	node = read_item_node(g_cursor);
	if(0 == domGetData(node, "id", id, 128))
	{
		printf("Error:Cannot TextTag id attr!!\n");
		return;
	}
	set_text_color(0.8, 0.8, 0.8, 0.8);
	create_text_area(g_root, id, -118.0, -18.0, 22, 8, 13, 16.0, 86.0, 0.0);
	fade_in_text(600.0);
	fade_in_frame(600.0);

	new slot;
	new label;

	slot = find_slot(g_cursor);
	label = g_slot_labels[slot];

	// The list goes
	for(new i; i < LABEL_MAX2; i++)
	{
		if(IsValidObject(g_labels[i]))
		{
			Hide(g_labels[i]);
		}
	}



	for(new j; j < g_slot_lines[slot]; j++)
	{
		create_label(g_root, g_detail_labels[j]);
		SetOptionS(g_detail_labels[j], TAG("UTF8"), g_item_texts[label + j]);
		SetPos(g_detail_labels[j], -116.0, 112.0 - 16.0 * j, 0.0, 0);
		AnimColor(g_detail_labels[j], g_label_colors[1][0], g_label_colors[1][1], g_label_colors[1][2],
				g_label_colors[1][3], 600.0, 0.0, ANIM_FUNC_LINEAR);
	}
}

/* @line 526 */
set_item_color(item, focused, fade)
{
	new slot;
	new label;

	slot = find_slot(item);
	label = g_slot_labels[slot];

	for(new i; i < g_slot_lines[slot]; i++)
	{
		if(0 == fade)
		{
			SetColor(g_labels[label + i], g_label_colors[focused][0], g_label_colors[focused][1],
					g_label_colors[focused][2], g_label_colors[focused][3]);
		}
		else {
			SetColor(g_labels[label + i], g_label_colors[focused][0], g_label_colors[focused][1], g_label_colors[focused][2], 0.0);
			AnimColor(g_labels[label + i], g_label_colors[focused][0], g_label_colors[focused][1],
					g_label_colors[focused][2], g_label_colors[focused][3], 300.0, 0.0, ANIM_FUNC_LINEAR);
		}
	}
}

// -1 when the item is not read
/* @line 554 */
find_slot(item)
{
	for(new i; i < SLOT_MAX; i++)
	{
		if(g_slot_items[i] == item)
		{
			return i;
		}
	}

	return -1;
}

// 0: on the screen, 1: only read, 2: not even read
/* @line 573 */
where_is_item(item)
{
	for(new i; i < SLOT_MAX; i++)
	{
		if(g_slot_items[i] == item)
		{
			if(g_slot_shown[i] == 1) { return 0; }
			return 1;
		}
	}

	return 2;
}

// The group psacs, its scroll bar and the arrows
/* @line 598 */
create_list()
{
	g_unused2 = 0;
	g_item_count = count_children("GROUP", "psacs");
	g_group_node = domFindTag(domRoot(), "GROUP", "psacs", 0);
	g_item_node = domFirstChild(g_group_node);
	g_item_node_index = 0;


	for(new i; i < SLOT_MAX; i++)
	{
		g_slot_items[i] = -1;
		g_slot_shown[i] = 0;
		g_image_state[i] = 0;
		g_slot_lines[i] = 0;
		g_slot_labels[i] = -1;
		g_slot_rows[i] = -1;
	}

	g_cursor = 0;
	read_first_items(0);


	g_track = CreatePlane(g_root);
	SetPos(g_track, -280.0, 0.0, 0.0, 0);
	SetColor(g_track, 1.0, 1.0, 1.0, 0.0);
	SetLocalScale(g_track, 0.2, 240.0, 1.0);
	g_thumb = CreatePlane(g_track);
	g_thumb_h = 240.0 / g_item_count;
	// Not shorter than this
	if(g_thumb_h < 20.0)
	{
		g_thumb_step = g_thumb_h;
		g_thumb_h = 20.0;
	}
	else
	{
		g_thumb_step = g_thumb_h;
	}
	SetColor(g_thumb, 1.0, 1.0, 1.0, 0.0);
	SetLocalScale(g_thumb, 5.0, g_thumb_h, 1.0);
	move_thumb(g_cursor);



	set_arrow_place(-120.0, 114.0, -114.0);
	create_arrows(g_root);
	create_frame();


	for(new j; j < SLOT_MAX; j++)
	{
		create_item_image(j);
	}

	g_move_timer = CreateNull(Scene(0));
	g_unused = 0;
}

/* @line 678 */
create_item_image(item)
{
	new slot;

	slot = find_slot(item);

	if(slot < 0) {
		return;
	}
	g_image_roots[slot] = CreateNull(g_root);
	g_image_arms[slot] = CreateNull(g_image_roots[slot]);

	g_images[slot] = create_image_plane(g_root, g_image_urls[slot], item, 0);

	SetPos(g_image_roots[slot], g_arm_x, g_arm_y, g_arm_z, 0);
	SetPos(g_image_arms[slot], 0.0, 0.0, g_arm_length, 0);
	g_image_state[slot] = 0;
	Hide(g_images[slot]);
}

// Two brackets around the text
/* @line 707 */
create_frame()
{
	for(new i; i < 3; i++)
	{
		g_frame[0][i] = CreatePlane(g_root);
		g_frame[1][i] = CreatePlane(g_root);
		SetColor(g_frame[0][i], 0.6, 0.6, 0.6, 0.0);
		SetColor(g_frame[1][i], 0.6, 0.6, 0.6, 0.0);
	}
	for(new j; j < 2; j++) // up, side and down
	{
		SetScale(g_frame[j][0], 10.0, 0.2, 1.0);
		SetScale(g_frame[j][1], 0.2, 160.0, 1.0);
		SetScale(g_frame[j][2], 10.0, 0.2, 1.0);
	}
	SetPos(g_frame[0][0], -295.0 + 5.0, -16.0 + 160.0 / 2.0, 0.0, 0);
	SetPos(g_frame[0][1], -295.0, -16.0, 0.0, 0);
	SetPos(g_frame[0][2], -295.0 + 5.0, -16.0 - 160.0 / 2.0, 0.0, 0);

	SetPos(g_frame[1][0], 55.0 - 5.0, -16.0 + 160.0 / 2.0, 0.0, 0);
	SetPos(g_frame[1][1], 55.0, -16.0, 0.0, 0);
	SetPos(g_frame[1][2], 55.0 - 5.0, -16.0 - 160.0 / 2.0, 0.0, 0);
}

/* @line 737 */
fade_in_scroll_bar()
{
	AnimColor(g_track, 1.0, 1.0, 1.0, 1.0, 300.0, 0.0, ANIM_FUNC_LINEAR);
	AnimColor(g_thumb, 1.0, 1.0, 1.0, 1.0, 300.0, 0.0, ANIM_FUNC_LINEAR);
}

/* @line 749 */
fade_out_scroll_bar(Float:time)
{
	new Float:t;

	if(0.0 != time) { t = time; } else {
		t = 150.0;
	}
	AnimColor(g_track, 1.0, 1.0, 1.0, 0.0, t, 0.0, ANIM_FUNC_LINEAR);
	AnimColor(g_thumb, 1.0, 1.0, 1.0, 0.0, t, 0.0, ANIM_FUNC_LINEAR);
}

/* @line 767 */
fade_in_frame(Float:time)
{
	new Float:t;

	if(0.0 != time) { t = time; } else {
		t = 300.0;
	}
	for(new i; i < 2; i++)
	{
		for(new j; j < 3; j++)
		{
			AnimColor(g_frame[i][j], 0.6, 0.6, 0.6, 0.6, t, 0.0, ANIM_FUNC_LINEAR);
		}
	}
}

/* @line 789 */
fade_out_frame()
{
	for(new i; i < 2; i++)
	{
		for(new j; j < 3; j++)
		{
			AnimColor(g_frame[i][j], 0.6, 0.6, 0.6, 0.0, 150.0, 0.0, ANIM_FUNC_LINEAR);
		}
	}
}

/* @line 806 */
move_thumb(item)
{
	new Float:y;

	y = -(g_thumb_step * item) + 240.0 / 2.0 - g_thumb_h / 2.0;

	SetPos(g_thumb, 0.0, y, 0.0, 0);
}

// As many as the labels are enough for
/* @line 821 */
read_first_items(item)
{
	new count;
	new label;

	for(new i; ; i++)
	{
		if(label >= LABEL_MAX2)
		{
			break;
		}

		if(!(g_item_node = read_item_node(item + i)))
		{
			break;
		}

		count = read_titles(g_item_node);
		read_image_url(g_item_node, i);
		g_slot_items[i] = item + i;
		g_slot_lines[i] = count;
		g_image_state[i] = 0;
		for(new j; j < count; j++)
		{
			copy_string(g_item_texts[label + j], g_titles[j], 64);
		}
		label = label + SLOT_LINES;
	}
}

// In the place of one that is not on the screen
/* @line 857 */
read_item(item)
{
	new slot;
	new count;
	new label;


	if(!(g_item_node = read_item_node(item)))
	{
		printf("Error:AdvanceNextAcs 0\n");
	}
	count = read_titles(g_item_node);

	for(slot = 0; slot < SLOT_MAX; slot++)
	{
		if(0 == g_slot_shown[slot]) { break; }
	}
	if(slot == SLOT_MAX) { printf("Error:Can not Find Empty!!\n"); }

	read_image_url(g_item_node, slot);
	g_slot_items[slot] = item;
	g_slot_lines[slot] = count;


	for(new i; i < count; i++)
	{
		copy_string(g_item_texts[slot * SLOT_LINES + i], g_titles[i], 64);
	}

	label = g_slot_labels[slot];
	for(new j; j < g_slot_lines[slot]; j++, label++)
	{
		if(IsValidObject(g_labels[label]))
		{
			Destroy(g_labels[label]);
		}
		create_label(g_root, g_labels[label]);
		Hide(g_labels[label]);
	}
	if(IsValidObject(g_image_roots[slot]) == 1) { Destroy(g_image_roots[slot]); }
	if(IsValidObject(g_image_arms[slot]) == 1) { Destroy(g_image_arms[slot]); }
	if(IsValidObject(g_images[slot]) == 1) { Destroy(g_images[slot]); }
	create_item_image(item);
}

// As many as the rows of the list
/* @line 908 */
show_first_items()
{
	new i;
	new unused;
	new row;
	new Float:y;


	for(i = 0; i < LABEL_MAX2; i++)
	{
		create_label(g_root, g_labels[i]);
		Hide(g_labels[i]);
	}

	for(i = 0; i < SLOT_MAX; i++)
	{
		g_slot_labels[i] = i * SLOT_LINES;
	}
	y = 0.0;

	for(i = 0; i < SLOT_MAX; i++, unused = unused + SLOT_LINES, row++)
	{
		if(row + g_slot_lines[i] > ROW_MAX) { break; }

		g_slot_rows[i] = row;
		place_item(i, g_list_top + y);
		set_item_text(i);
		fade_in_item(i, 0);

		y = y - (9.0 + 16.0 * g_slot_lines[i]);



		row = row + g_slot_lines[i];
		g_slot_shown[i] = 1;
	}
}

// The lowest item on the screen
/* @line 952 */
find_bottom_slot()
{
	new slot = -1;
	new row;

	for(new i; i < SLOT_MAX; i++)
	{
		if(g_slot_shown[i] == 1)
		{
			if(slot < 0)
			{
				slot = i;
				row = g_slot_rows[i];
			}


			else if(row < g_slot_rows[i])
			{
				slot = i;
				row = g_slot_rows[i];
			}
		}
	}


	return slot;
}

/* @line 986 */
find_top_slot()
{
	new slot = -1;
	new row;

	for(new i; i < SLOT_MAX; i++)
	{
		if(g_slot_shown[i] == 1)
		{
			if(slot < 0)
			{
				slot = i;
				row = g_slot_rows[i];
			}


			else if(row > g_slot_rows[i])
			{
				slot = i;
				row = g_slot_rows[i];
			}
		}
	}


	return slot;
}

// Free rows below the last item
/* @line 1021 */
get_bottom_room()
{
	new slot;
	new rows;

	slot = find_bottom_slot();
	rows = ROW_MAX - (g_slot_rows[slot] + g_slot_lines[slot]);
	return rows;
}

/* @line 1037 */
get_top_room()
{
	new slot;

	slot = find_top_slot();

	return g_slot_rows[slot];
}

// So much that the item with the cursor is all on the screen
/* @line 1052 */
scroll_list(up)
{
	new slot;
	new lines;
	new shift;
	new room;
	new edge;
	new Float:y;

	slot = find_slot(g_cursor);
	lines = g_slot_lines[slot];

	// The item comes in from below
	if(0 == up)
	{
		room = get_bottom_room();
		if(0 == room) { shift = lines + 1; }
		else if(room == 1) { shift = lines; } // a row is free already
		else if(room == 2) { shift = lines - 1; }
		else if(room == 3) { shift = lines - 2; }

		edge = find_bottom_slot();
		{
			new Float:x1, Float:y1, Float:z1;
			new label;

			label = g_slot_labels[edge];
			GetPos(g_labels[label + g_slot_lines[edge] - 1], x1, y1, z1, 0);
			y = y1 - (16.0 + 9.0);
		}
		set_item_text(slot);
		place_item(slot, y);

		new Float:dist;

		dist = g_list_bottom - (y - 16.0 * lines);
		shift_item(slot, dist);
		fade_in_item(slot, 1);
		for(new i; i < SLOT_MAX; i++)
		{
			shift_item(i, dist);
			g_slot_rows[i] -= shift;
			if(g_slot_rows[i] < 0) // it goes out above
			{
				g_slot_shown[i] = 0;
				fade_out_item(i, 0);
			}
		}
		slot = find_slot(g_cursor);
		g_slot_rows[slot] = ROW_MAX - lines;
		g_slot_lines[slot] = lines;
		g_slot_shown[slot] = 1;
	}
	else
	{

		room = get_top_room();
		if(0 == room) { shift = lines + 1; }
		else if(room == 1) { shift = lines; }
		else if(room == 2) { shift = lines - 1; }
		else if(room == 3) { shift = lines - 2; }

		edge = find_top_slot();
		{
			new Float:x2, Float:y2, Float:z2;
			new label2;

			label2 = g_slot_labels[edge];
			GetPos(g_labels[label2], x2, y2, z2, 0);
			y = y2 + (9.0 + 16.0 * lines);
		}

		set_item_text(slot);
		place_item(slot, y);

		new Float:dist2;

		dist2 = y - g_list_top;

		shift_item(slot, -dist2);
		fade_in_item(slot, 1);

		for(new j; j < SLOT_MAX; j++)
		{
			shift_item(j, -dist2);
			g_slot_rows[j] += shift;
			if(g_slot_rows[j] + g_slot_lines[j] > ROW_MAX) // it goes out below
			{
				fade_out_item(j, 0);
				g_slot_shown[j] = 0;
			}
		}
		slot = find_slot(g_cursor);
		g_slot_rows[slot] = 0;
		g_slot_lines[slot] = lines;
		g_slot_shown[slot] = 1;
	}
}

/* @line 1157 */
fade_in_item(slot, focused)
{
	new label;

	label = g_slot_labels[slot];

	for(new i; i < g_slot_lines[slot]; i++, label++)
	{
		SetColor(g_labels[label], g_label_colors[focused][0], g_label_colors[focused][1], g_label_colors[focused][2], 0.0);
		AnimColor(g_labels[label], g_label_colors[focused][0], g_label_colors[focused][1], g_label_colors[focused][2], g_label_colors[focused][3], 300.0, 0.0, ANIM_FUNC_FASTER);
		Show(g_labels[label]);
	}
}

// all: 0 only the lines out of the list
/* @line 1178 */
fade_out_item(slot, all)
{
	new label;
	new Float:r, Float:g, Float:b, Float:a;

	label = g_slot_labels[slot];

	for(new i; i < g_slot_lines[slot]; i++, label++)
	{
		GetColor(g_labels[label], r, g, b, a);
		if(all)
		{
			AnimColor(g_labels[label], r, g, b, 0.0, 150.0, 0.0, ANIM_FUNC_LINEAR);
		}


		else if(g_slot_rows[slot] + i < 0 || g_slot_rows[slot] + i > ROW_MAX - 1)
		{
			AnimColor(g_labels[label], r, g, b, 0.0, 150.0 * 0.8, 0.0, ANIM_FUNC_LINEAR);
		}
		else
		{
		}
	}
}

/* @line 1212 */
set_item_text(slot)
{
	new label;

	label = g_slot_labels[slot];
	for(new i; i < g_slot_lines[slot]; i++, label++)
	{
		SetOptionS(g_labels[label], TAG("UTF8"), g_item_texts[label]);
	}
}

/* @line 1229 */
place_item(slot, Float:y)
{
	new label;
	new Float:x, Float:old_y, Float:z;

	label = g_slot_labels[slot];
	for(new i; i < g_slot_lines[slot]; i++, label++)
	{
		GetPos(g_labels[label], x, old_y, z, 0);
		SetPos(g_labels[label], -120.0, y - 16.0 * i, z, 0);
	}
}

// 1 when a line goes out of the list
/* @line 1248 */
shift_item(slot, Float:dist)
{
	new label;
	new Float:x, Float:y, Float:z;
	new out;

	label = g_slot_labels[slot];
	for(new i; i < g_slot_lines[slot]; i++)
	{
		GetPos(g_labels[label + i], x, y, z, 0);
		AnimMoveLine(g_labels[label + i], x, y + dist, z, 150.0, 0.0, ANIM_FUNC_LINEAR);

		if(y + dist > g_list_top || y + dist < g_list_bottom)
		{
			out = 1;
		}
	}

	return out;
}

/* @line 1275 */
create_label(parent, &label)
{
	label = CreateLabel(parent);
	SetColor(label, g_label_colors[0][0], g_label_colors[0][1], g_label_colors[0][2], g_label_colors[0][3]);

	SetOptionI(label, TAG("FONT"), FontID(0));
	SetOptionI(label, TAG("VALN"), ALIGN_CENTER);
	SetOptionI(label, TAG("HALN"), ALIGN_CENTER);
	SetOptionI(label, TAG("FSIZ"), 14);
}

// From the last one that was read, up or down
/* @line 1292 */
read_item_node(item)
{
	new i;

	if(0 == g_item_node) {
		g_item_node = g_last_item_node;
	}
	for(i = 0; i < g_item_count; i++)
	{
		if(item >= g_item_count)
		{
			return 0;
		}
		if(item > g_item_node_index)
		{
			g_item_node = domNext(g_item_node);
			g_item_node_index++;
		}
		else if(item < g_item_node_index)
		{
			g_item_node = domPrev(g_item_node, _);
			g_item_node_index--;
			if(0 == g_item_node) {
				break;
			}
		}
		else {
			break;
		}
	}

	g_last_item_node = g_item_node;
	return g_item_node;
}

// "title1" to "title3"
/* @line 1333 */
read_titles(node)
{
	new count;
	new name[16];

	for(new i; i < SLOT_LINES; i++)
	{
		sprintf(name, "title%d", i + 1);
		domGetData(node, name, g_titles[i], 64);
		if(strlen(g_titles[i]) > 0) { count++; } else {
			break;
		}
	}
	return count;
}

/* @line 1355 */
read_image_url(node, slot)
{
	domGetData(node, "src", g_image_urls[slot], 32);
}

/* @line 1366 */
count_children(tag[], id[])
{
	new count;
	new parent = domFindTag(domRoot(), tag, id, 0);
	assert parent;

	new child = domFirstChild(parent);
	for(; child; child = domNext(child))
	{
		count++;
	}

	return count;
}

// From the list to the text of an item, or back
/* @line 1388 */
switch_view(detail)
{
	if(0 == g_detail_open)
	{
		SetSystemParam(SYS_PADHELP, PADHELP_CROSS);
		for(new i; i < SLOT_MAX; i++)
		{
			if(g_slot_shown[i] == 1)
			{
				fade_out_item(i, 1);
			}
		}
		fade_out_scroll_bar(150.0);
		destroy_arrows();
		open_detail();
		wait_ms(g_switch_time);
	}
	else
	{
		SetSystemParam(SYS_PADHELP, PADHELP_CIRCLE | PADHELP_CROSS);
		for(new j; j < SLOT_MAX; j++)
		{
			if(g_slot_shown[j] == 1)
			{
				if(g_slot_items[j] == g_cursor) { fade_in_item(j, 1); } else
					fade_in_item(j, 0);
			}
			fade_in_scroll_bar();
		}
		for(new k; k < SLOT_LINES; k++)
		{
			if(IsValidObject(g_detail_labels[k]) == 1)
			{
				AnimColor(g_detail_labels[k], g_label_colors[1][0], g_label_colors[1][1], g_label_colors[1][2],
						0.0, 150.0, 0.0, ANIM_FUNC_LINEAR);
			}
		}


		fade_out_text(150.0);
		fade_out_frame();
		wait_ms(g_switch_time);

		destroy_text();
		for(new n; n < SLOT_LINES; n++)
		{
			if(IsValidObject(g_detail_labels[n]) == 1)
			{
				Destroy(g_detail_labels[n]);
			}
		}

		set_arrow_place(-120.0, 124.0, -124.0);
		create_arrows(g_root);
	}
	g_detail_open = detail;
}
