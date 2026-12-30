// /opt0/bn/script/utility/browser_grid.bnx: Small 2.1.0, sc -d0 -t0 -\ -C+ -P+ -;+ -iinclude
// The grid of the saves of an album: icons on tilted tiles, three by three in view

#include <core>
#include <bn>

#pragma dynamic 1280

#include "tag.inc"

#include <float>

const MOVE_NONE = 0x8000; // for show_cell and hide_cell: only fades

send_focus(obj, target, z_offset, Float:sharp, Float:extra_w, Float:extra_h, Float:move_time, smoothing, blinking)
{
	if(!obj) {
		return;
	}
	SendMessage(obj, TAG("FOC0"), target, TAG(""), z_offset, sharp); // TAG(""): no class
	SendMessage(obj, TAG("FOC1"), extra_w, extra_h, move_time, smoothing);
	SendMessage(obj, TAG("FOC2"), blinking, 0, 0, 0);
}

public owner; // gets "PUSH" (index, button) and "SCRL" (yview, dir)
public focus;
public padhelp; // PADHELP_*
public size; // number of items
public cursor; // the selected item
public select; // not used
public yview; // first row in view
public idle; // not read
public texture0; // front of the tiles
public texture1; // back of the tiles
new g_repeat_delay = 15; // in frames
new g_buffered_dirs; // pressed during the wait
new g_has_focus = 1;
new g_pushed; // the owner has not answered yet
new g_move_wait; // frames to the next move
new g_max_yview; // at the end of the list
new g_root;

// The tiles, by item % 27: the view and the rows around it
new g_cells[27];
new g_backs[27];
new g_icons[27];
new g_busy_frames = 60; // until idle is set
new g_cleanup_wait; // until the tiles out of view go
new g_icon_files[1024]; // of each item, -1 for none
new g_shown_files[27]; // on each tile

main()
{
	init_grid();
	for(;;) {
		update();
		sleep;
	}
}

init_grid()
{
	if(size <= 0) {
		padhelp = padhelp & ~(PADHELP_CIRCLE | PADHELP_TRIANGLE); // nothing to open
	}
	g_max_yview = (size + 3 - 1) / 3 - 3; // the rows less the three in view
	if(g_max_yview < 0) {
		g_max_yview = 0;
	}
	idle = 0;
	for(new i; i < 1024; i++) {
		g_icon_files[i] = -1;
	}
	for(new i; i < 27; i++) {
		g_shown_files[i] = -1;
	}
	create_cells();
	move_cursor(cursor);
}

update()
{
	new msg;
	new a;
	new b;

	while(RecvMessage(msg, a, b)) {
		if(msg == TAG("FOCS")) { // a: a direction or a command
			handle_focus(a);
		}
		if(msg == TAG("FADE")) { // a: the alpha, b: ms
			fade_view(a, b);
		}
		if(msg == TAG("PUSH")) { // the owner has answered
			end_push();
		}
		if(msg == TAG("LOAD")) { // a: the item, b: its icon file
			set_icon_file(a, b);
		}
	}

	if(g_has_focus && !g_pushed) {
		handle_pad();
	}
	if(g_cleanup_wait > 0) {
		g_cleanup_wait--;
		if(0 == g_cleanup_wait) {
			// Hide the 18 tiles out of view
			new index = yview * 3 + 9;
			for(new i; i < 18; i++) {
				remove_cell(index++);
			}
		}
	}

	if(g_busy_frames > 0) {
		g_busy_frames--;
		idle = 0;
	} else {
		idle = 1;
	}
}

end_push()
{
	g_pushed = 0;
}

set_icon_file(index, file)
{
	if(index < 0 || index >= 1024) {
		return;
	}
	g_icon_files[index] = file;
	update_icon(index, 1);
}

fade_view(Float:alpha, duration)
{
	new shown = alpha > 0.0;

	for(new i; i < 9; i++) {
		new index = yview * 3 + i;
		if(shown) {
			show_cell(index, MOVE_NONE, duration);
		} else {
			hide_cell(index, MOVE_NONE, duration);
		}
	}
}

// "FOUT" gives the focus up, the others take it
handle_focus(cmd)
{
	if(cmd == TAG("LEFT")) {
		sndSePlay(SE_CURSOR);
	} else if(cmd == TAG("RIGT")) {
		sndSePlay(SE_CURSOR);
	} else if(cmd == TAG("UP")) {
		cursor = 0;
		sndSePlay(SE_CURSOR);
	} else if(cmd == TAG("DOWN")) {
		cursor = size - 1;
		sndSePlay(SE_CURSOR);
	} else if(cmd == TAG("FRST")) {
		move_cursor(cursor);
	} else if(cmd == TAG("FOUT")) {
		leave_focus();
		return;
	}
	if(size > 0) {
		send_focus(focus, g_cells[cursor % 27], 0, 0.5, 60.0, 60.0, 150.0, 1, 1);
	}
	show_pad_help();
	if(!g_has_focus) {
		g_has_focus = 1;
		move_cursor(cursor);
	}
}

handle_pad()
{
	new held;
	new pressed;

	PadState(held, pressed, _, _, -1);
	if(g_move_wait > 0) {
		g_move_wait--;
		if(0 == g_move_wait) {
			// With those pressed meanwhile
			held = held | g_buffered_dirs;
			g_buffered_dirs = 0;
		}
	}

	if(0 == held) {
		return;
	}
	new dirs = held & (PAD_UP | PAD_RIGHT | PAD_DOWN | PAD_LEFT);

	// Too early: keep them for later
	if(g_move_wait > 0) {
		dirs = 0;
		g_buffered_dirs = g_buffered_dirs | pressed & (PAD_UP | PAD_RIGHT | PAD_DOWN | PAD_LEFT);
	}
	if(0 != dirs) {
		g_busy_frames = 30;
		if(dirs & PAD_UP) {
			g_move_wait = g_repeat_delay;
			if(move_cursor(cursor - 3)) {
				sndSePlay(SE_CURSOR);
			} else {
			}
		} else if(dirs & PAD_DOWN) {
			g_move_wait = g_repeat_delay;
			if(move_cursor(cursor + 3)) {
				sndSePlay(SE_CURSOR);
			} else {
			}
		} else if(dirs & PAD_LEFT) {
			g_move_wait = g_repeat_delay;
			if(0 != cursor % 3) { // not from the first column
				if(move_cursor(cursor - 1)) {
					sndSePlay(SE_CURSOR);
				}
			} else {
			}
		} else if(dirs & PAD_RIGHT) {
			g_move_wait = g_repeat_delay;
			if(2 != cursor % 3) { // not from the last
				if(move_cursor(cursor + 1)) {
					sndSePlay(SE_CURSOR);
				}
			} else {
			}
		}

		sleep;
	}

	// The buttons are for the owner
	if(0 != pressed) {
		if(pressed & PAD_TRIANGLE) { // the option menu
			if(size > 0) {
				SendMessage(owner, TAG("PUSH"), cursor, TAG("RUP"), 0, 0);
				g_pushed = 1; // waits for the answer
			}
		} else if(pressed & PAD_CROSS) {
			SendMessage(owner, TAG("PUSH"), cursor, TAG("RDWN"), 0, 0);
			g_pushed = 1;
		} else if(pressed & PAD_SQUARE) {
			SendMessage(owner, TAG("PUSH"), cursor, TAG("RLFT"), 0, 0);
			g_pushed = 1;
		}
	}
}

// Returns whether the cursor has moved
move_cursor(index)
{
	if(index < 0) {
		return 0;
	}
	if(index >= size) {
		if(index - (size - 1) / 3 * 3 >= 3) { // below the last row
			return 0;
		}
		if(size <= 3) { // only one row
			return 0;
		}

		// An empty place: the last item, or from there the one above
		if(cursor != size - 1) {
			index = size - 1;
		} else {
			index = size - 3;
		}
	}

	new old = cursor;
	cursor = index;

	// The old tile sinks and dims
	new slot = old % 27;
	new cell = g_cells[slot];
	new back = g_backs[slot];
	new icon = g_icons[slot];
	new view_pos = old - yview * 3;
	if(view_pos >= 0 && view_pos < 9) { // in view
		new Float:x = 92.0 * (old % 3);
		new Float:y = 92.0 * (old / 3);
		AnimMoveLine(cell, x, -y, 0.0, 200.0, 0.0, ANIM_FUNC_EXPONENT);
		AnimColor(cell, 1.0, 1.0, 1.0, 0.8, 200.0, 0.0, ANIM_FUNC_LINEAR);
		AnimColor(back, 1.0, 1.0, 1.0, 0.8, 200.0, 0.0, ANIM_FUNC_LINEAR);
		AnimColor(icon, 0.8, 0.8, 0.8, 1.0, 1000.0, 0.0, ANIM_FUNC_LINEAR);
	}

	// The new one rises
	slot = index % 27;
	cell = g_cells[slot];
	back = g_backs[slot];
	icon = g_icons[slot];
	view_pos = index - yview * 3;
	if(view_pos >= 0 && view_pos < 9) {
		new Float:x = 92.0 * (index % 3);
		new Float:y = 92.0 * (index / 3);
		new Float:z = g_has_focus ? 35.0 : 0.0; // nearer
		AnimMoveLine(cell, x, -y, z, 200.0, 0.0, ANIM_FUNC_EXPONENT);
		AnimColor(cell, 1.0, 1.0, 1.0, 1.0, 200.0, 0.0, ANIM_FUNC_LINEAR);
		AnimColor(back, 1.0, 1.0, 1.0, 1.0, 200.0, 0.0, ANIM_FUNC_LINEAR);
		AnimColor(icon, 1.0, 1.0, 1.0, 1.0, 1000.0, 0.0, ANIM_FUNC_LINEAR);
	}

	if(g_has_focus) {
		send_focus(focus, cell, 0, 0.5, 60.0, 60.0, 150.0, 1, 1);
	}

	// Scroll after the cursor
	if(index < yview * 3) {
		if(yview > 0) {
			scroll_view(-1);
		}
	} else if(index >= yview * 3 + 9) {
		if(yview < g_max_yview) {
			scroll_view(1);
		}
	}

	return index != old;
}

// Puts its icon file on the tile of an item; reload gives it a shadow
update_icon(index, reload)
{
	if(index < 0 || index >= size) {
		return;
	}

	// The first of the 27 items on the tiles
	new first = yview * 3 - 9;
	if(first < 0) {
		first = 0;
	}
	if(first > size - 27) {
		first = size - 27;
	}
	new offset = index - first;

	// The item has a tile
	if(offset >= 0 && offset < 27) {
		new slot = index % 27;
		new icon = g_icons[slot];
		new file = g_icon_files[index];

		// No file yet
		if(file < 0) {
			if(g_shown_files[slot] >= 0) {
				g_shown_files[slot] = -1;
				SetOptionS(icon, TAG("FILE"), "");
			}
		} else {
			// Not the one shown
			if(g_shown_files[slot] != file) {
				g_shown_files[slot] = file;
				new path[64];
				sprintf(path, "/opt0/cache/ictmp%04d", file);
				SetOptionS(icon, TAG("FILE"), path);
			}

			new Float:brightness = index == cursor ? 1.0 : 0.8; // the selected one is brighter
			offset = index - yview * 3;
			if(offset >= 0 && offset < 9) { // in view: fades in
				SetColor(icon, brightness, brightness, brightness, 0.0);
				AnimColor(icon, brightness, brightness, brightness, 1.0, 1000.0, 0.0, ANIM_FUNC_LINEAR);
				if(reload) {
					SetOptionI(icon, TAG("FBUF"), 2); // a shadow while it fades in
				}
			} else {
				SetColor(icon, brightness, brightness, brightness, 0.0);
			}
		}
	}
}

// The columns of a new row as they appear, the one of the cursor last
new g_column_order[3][3] = {{2, 1}, {0, 2, 1}, {0, 1, 2}};

// dir is -1 up, 1 down
scroll_view(dir)
{
	g_move_wait = 7;
	yview = yview + dir;
	g_cleanup_wait = 30;
	SendMessage(owner, TAG("SCRL"), yview, dir, 0, 0);
	new Float:x = -92.0;
	new Float:y = 92.0 + 92.0 * float(yview); // a row is 92 high
	AnimMoveHermite(g_root, x, y, 0.0, 500.0, 0.0, ANIM_FUNC_EXPONENT, 1.0);
	new load_row;
	new show_row;
	new hide_row;
	new far_row; // not read
	if(dir < 0) {
		load_row = yview - 1;
		show_row = yview;
		hide_row = yview + 3;
		far_row = hide_row + 1;
	} else {
		load_row = yview + 3;
		show_row = yview + 3 - 1;
		hide_row = yview - 1;
		far_row = hide_row - 1;
	}

	// One row goes, the other comes
	for(new i; i < 3; i++) {
		hide_cell(hide_row * 3 + i, dir, 500.0);
	}
	for(new i; i < 3; i++) { // a column at each frame
		sleep;
		new column = g_column_order[cursor % 3][i];
		show_cell(show_row * 3 + column, dir, 500.0);
	}

	// The icons of the row beyond, later
	for(new i; i < 3; i++) {
		sleep;
		sleep;
		sleep;
		sleep;
		sleep;
		update_icon(load_row * 3 + i, 0);
	}
}

create_cells()
{
	g_root = CreateNull(Self());
	SetPos(g_root, -92.0, 92.0, 0.0, 0);
	for(new i; i < 27; i++) {
		new mirrored = i % 3 < 1; // the first column faces the other way
		new cell = CreatePlane(g_root);
		new back = CreatePlane(cell);
		g_cells[i] = cell;
		g_backs[i] = back;
		if(mirrored) {
			SetRot(cell, 0.0, 3.1416, 0.0, 0, 0);
		}
		SetLocalScale(cell, 92.0 * 1.3, 92.0 * 1.3, 1.0);
		SetOptionI(cell, TAG("ALPH"), BLEND_ADD);
		SetTexture(cell, texture0, 0, -1);
		SetOptionF(cell, TAG("ZOFS"), 92.0 * 0.5); // in front of the back
		SetLocalScale(back, 92.0 * 1.3, 92.0 * 1.3, 1.0);
		SetOptionI(back, TAG("ALPH"), BLEND_ADD);
		SetTexture(back, texture1, 0, -1);
		new icon = CreateIcon(g_cells[i]);
		g_icons[i] = icon;
		new Float:icon_size = 92.0 * 0.75;
		SetLocalScale(icon, icon_size, icon_size, icon_size);
		if(!mirrored) { // in front of the tile
			SetPos(icon, 0.0, 0.0, 92.0 * 0.167, 0);
			SetRot(icon, 1.5708, 0.0, 0.0, 0, 0);
		} else { // the tile is turned: the icon turns back
			SetPos(icon, 0.0, 0.0, -92.0 * 0.167, 0);
			SetRot(icon, 1.5708, -3.1416, 0.0, 0, 0);
		}
		static Float:icon_rot[3] = {-1.5708, 0.0, 0.0};
		static Float:icon_pos[3] = {0.0, -0.167, 0.0};
		SetOptionP(icon, TAG("ROT1"), icon_rot, 3);
		SetOptionP(icon, TAG("POS1"), icon_pos, 3);
		if(i < 9) { // in view
			show_cell(i, 0, 1000.0);
		} else {
			remove_cell(i);
		}
	}
}

// Fades in a tile, which slides in from dir rows away; without an item hides it
show_cell(index, dir, Float:duration)
{
	new slot = (index + 27) % 27;
	new cell = g_cells[slot];
	new back = g_backs[slot];

	if(index < 0 || index >= size) {
		Hide(cell);
		Hide(back);
		return;
	}

	Show(cell);
	Show(back);
	if(MOVE_NONE != dir) {
		new Float:x = 92.0 * (index % 3);
		new Float:y = 92.0 * (index / 3);
		new Float:z = index == cursor && g_has_focus ? 35.0 : 0.0;
		if(0 == dir) { // in place
			SetPos(cell, x, -y, z, 0);
		} else {
			SetPos(cell, x, -y - 92.0 * dir, z, 0);
			AnimMoveHermite(cell, x, -y, z, duration, 0.0, ANIM_FUNC_EXPONENT, 1.0);
		}
	}

	new Float:alpha = 0.8; // NOTE: bug: the selected tile too, which stays dim after a scroll
	SetColor(cell, 1.0, 1.0, 1.0, 0.0);
	AnimColor(cell, 1.0, 1.0, 1.0, alpha, duration, 0.0, ANIM_FUNC_LINEAR);
	SetColor(back, 1.0, 1.0, 1.0, 0.0);
	AnimColor(back, 1.0, 1.0, 1.0, alpha, duration, 0.0, ANIM_FUNC_LINEAR);
	new icon = g_icons[slot];
	SetColor(icon, 0.8, 0.8, 0.8, 0.0);
	AnimColor(icon, 0.8, 0.8, 0.8, 1.0, duration, 200.0, ANIM_FUNC_LINEAR); // after the tile
}

hide_cell(index, dir, Float:duration)
{
	new slot = (index + 27) % 27;

	AnimColor(g_cells[slot], 1.0, 1.0, 1.0, 0.0, duration, 200.0, ANIM_FUNC_LINEAR); // after the icon
	AnimColor(g_backs[slot], 1.0, 1.0, 1.0, 0.0, duration, 200.0, ANIM_FUNC_LINEAR);
	AnimColor(g_icons[slot], 0.8, 0.8, 0.8, 0.0, duration, 0.0, ANIM_FUNC_LINEAR);
	if(MOVE_NONE != dir) {
		new Float:x = 92.0 * (index % 3);
		new Float:y = 92.0 * (index / 3);
		new cell = g_cells[slot];
		AnimMoveHermite(cell, x, -y + 92.0 * dir, 0.0, duration, 0.0, ANIM_FUNC_EXPONENT, 1.0);
	}
}

remove_cell(index)
{
	new slot = (index + 27) % 27;
	Hide(g_cells[slot]);
	Hide(g_backs[slot]);
}

leave_focus()
{
	g_has_focus = 0;
	move_cursor(cursor);
}

show_pad_help()
{
	SetSystemParam(SYS_PADHELP, padhelp);
}
