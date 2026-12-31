// parts/button_list_B00_01.bnx: Small 1.8.4, sc -d0 -t0 -\ -C+ -P+ -;+ KIT=2
// The menu of a page of news: moves the focus between its texts ("ITEM") and scrolls them

#include <bn>
#pragma dynamic 512

const ITEM_MAX = 32;

public manager; // the script that started this one
public active; // it has the focus
public alpha_blend_mode = 1; // not read
public Float:meta_alpha = 1.0; // of all of it
public menu_height_limit = 8; // items in sight
public item_height = 18;
public padhelp; // not used
new g_count;
new g_focus;
new g_row; // of the focus, in sight

// In frames
get_repeat_time()
{
	return FrameRate() / 6;
}

main()
{
	new msg, a;
	new Float:b, Float:c, Float:d;
	new repeat; // not read
	wait_message(TAG("STRT"));

	// The settings
	while(FindMessage(TAG("ITEM"), a, b, c, d)) {
		listAddLast(a);
		if(listSize() > ITEM_MAX) {
			printf("button_list : ITEM %d over!!!\n", ITEM_MAX);
			break;
		}
	}
	g_count = listSize();
	if(FindMessage(TAG("HLMT"), a, b, c, d)) { menu_height_limit = a; } // never sent
	for(;;) {
		// From the manager
		while(RecvMessage(msg, a, b, c, d)) {
			if(msg == TAG("FOCS")) {
				take_focus(a);
			} else if(msg == TAG("FADE")) {
				meta_alpha = a;
				fade_items(b, c, d);
			}
		}

		// The manager answers to the buttons
		if(active) {
			new held, pressed, repeated;
			PadState(held, pressed, _, repeated);
			if(pressed & PAD_UP) { // nothing more: asks to go out
				repeat = get_repeat_time();
				if(!move_up()) { SendMessage(manager, TAG("FOCS"), TAG("UP"), 0, 0, 0); }
			}
			if(pressed & PAD_DOWN) {
				repeat = get_repeat_time();
				if(!move_down()) { SendMessage(manager, TAG("FOCS"), TAG("DOWN"), 0, 0, 0); }
			}
			if(pressed & PAD_LEFT) { SendMessage(manager, TAG("FOCS"), TAG("LEFT"), 0, 0, 0); }
			if(pressed & PAD_RIGHT) { SendMessage(manager, TAG("FOCS"), TAG("RIGT"), 0, 0, 0); }
			if(pressed & PAD_CIRCLE) {
				active = 0;
				SendMessage(manager, TAG("PUSH"), g_focus, TAG("RRGT"), 0, 0);
				wait_message(TAG("PUSH"));
				wait_ms(100);
			} else if(pressed & PAD_CROSS) {
				active = 0;
				SendMessage(manager, TAG("PUSH"), g_focus, TAG("RDWN"), 0, 0);
				wait_message(TAG("PUSH"));
				wait_ms(100);
			} else if(pressed & PAD_TRIANGLE) {
				SendMessage(manager, TAG("PUSH"), g_focus, TAG("RUP"), 0, 0);
				wait_message(TAG("PUSH"));
			} else if(pressed & PAD_SQUARE) {
				SendMessage(manager, TAG("PUSH"), g_focus, TAG("RLFT"), 0, 0);
				wait_message(TAG("PUSH"));
			} else if(pressed & PAD_SELECT) {
				SendMessage(manager, TAG("PUSH"), g_focus, TAG("SLCT"), 0, 0);
				wait_message(TAG("PUSH"));
			} else if(pressed & PAD_START) {
				SendMessage(manager, TAG("PUSH"), g_focus, TAG("STRT"), 0, 0);
				wait_message(TAG("PUSH"));
			}
			if(repeat > 0) { repeat--; }
		}
		sleep;
	}
	return;
}

// The one with the focus is full, those out of sight are hidden
fade_items(Float:duration, Float:delay, Float:alpha)
{
	for(new i; i < g_count; i++) {
		new Float:item_alpha = alpha;
		if(active && g_focus == i) { item_alpha = 1.0; }
		if(g_count > menu_height_limit) {
			if(i < g_focus - g_row || i >= g_focus - g_row + menu_height_limit) { item_alpha = 0.0; }
		}
		fade_item(listGetAt(i), item_alpha, duration, delay);
	}
}

take_focus(from)
{
	active = 1;
	if(from == TAG("FRST")) { // the first time
		g_focus = 0;
		g_row = 0;
	}
	SendMessage(manager, TAG("CRSR"), g_focus, listGetAt(g_focus), 0, 0);
	fade_items(100.0, 0.0, 0.5);
}

// 0 on the first item
move_up()
{
	if(g_focus - 1 < 0) { return 0; }
	sndSePlay(SE_CURSOR);
	g_focus--;

	// Scrolls at the first row
	if(0 == g_row) {
		fade_item(listGetAt(g_focus + 1), 0.5, 100.0, 0.0);
		fade_item(listGetAt(g_focus + menu_height_limit), 0.0, 100.0, 0.0); // the last one goes out of sight
		for(new i; i < g_count; i++) {
			new Float:x, Float:y, Float:z;
			GetPos(listGetAt(i), x, y, z, 0);
			AnimMoveLine(listGetAt(i), x, y - item_height, z, 100.0, 100.0, ANIM_FUNC_SLOWER);
		}
		wait_items();
	} else {
		g_row--;
	}
	SendMessage(manager, TAG("CRSR"), g_focus, listGetAt(g_focus), 0, 0);
	fade_items(100.0, 0.0, 0.5);
	return 1;
}

// 0 on the last item
move_down()
{
	if(g_focus + 1 >= g_count) { return 0; }
	sndSePlay(SE_CURSOR);
	g_focus++;

	// Scrolls at the last row
	if(g_row == menu_height_limit - 1) {
		fade_item(listGetAt(g_focus - 1), 0.5, 100.0, 0.0);
		fade_item(listGetAt(g_focus - menu_height_limit), 0.0, 100.0, 0.0); // the first one goes out of sight
		for(new i; i < g_count; i++) {
			new Float:x, Float:y, Float:z;
			GetPos(listGetAt(i), x, y, z, 0);
			AnimMoveLine(listGetAt(i), x, y + item_height, z, 100.0, 100.0, ANIM_FUNC_SLOWER);
		}
		wait_items();
	} else {
		g_row++;
	}
	SendMessage(manager, TAG("CRSR"), g_focus, listGetAt(g_focus), 0, 0);
	fade_items(100.0, 0.0, 0.5);
	return 1;
}

fade_item(item, Float:alpha, Float:duration, Float:delay)
{
	new Float:r, Float:g, Float:b, Float:a;
	GetColor(item, r, g, b, a);
	AnimColor(item, r, g, b, alpha * meta_alpha, duration, delay, ANIM_FUNC_LINEAR);
}

// Until they are still
wait_items()
{
	for(;;) {
		new done = 1;
		for(new i; i < g_count; i++) {
			if(ANIM_DONE != AnimGetState(listGetAt(i), ANIM_MOVE)) {
				done = 0;
				break;
			}
		}
		if(done) { break; }
		sleep;
	}
}
