// nina/NINA_menu.bnx: Small 2.1.0, sc -d1 -t0 -\ -C+ -P+ -;+ KIT=8
// The pages of Death by Degrees: a menu whose buttons turn and become the pages

#include <bn>
#include "background.inc"
/* @files 1 */
#include "nina_sound.inc"

// The items of the menu
const MENU_ABOUT = 0;
const MENU_STORY = 1;
const MENU_SYSTEM = 2;
const MENU_SHOT = 3;
const MENU_TUTORIAL = 4;
const MENU_CHARA = 5;
const MENU_WEAPON = 6;
const MENU_MEMORY = 7;
const MENU_INFO = 8;

new g_page; // the node of everything
new g_curtain;
new g_back;
new g_bar; // above and below the page
new g_text[256]; // for the attributes; a "src" can be a prefix, for "%02d.png"

// The page of a LINK element: an "id", or with an index one of a "group"
/* @line 20 */
open_page(id[], index)
{
	new found;
	new arg[256] = {0};

	if(index == -1) {
		found = get_tag_attr("LINK", id, "href", g_text, 256);
		get_tag_attr("LINK", id, "arg", arg, 256);
	} else {
		found = get_group_tag_attr("LINK", id, index, "href", g_text, 256);
		get_group_tag_attr("LINK", id, index, "arg", arg, 256);
	}
	if(found) {
		xmlLoadStart(g_text, "", arg, XMLLOAD_MAIN);
		wait_xml_load();
	}
}

/* @line 40 */
wait_anim(obj, type)
{
	while(AnimGetState(obj, type)) { sleep; }
}

/* @line 58 */
create_page()
{
	g_page = CreateNull(Disp2D(0));
	SetPos(g_page, 0.0, 0.0, 0.0, 0);
	SetScale(g_page, 1.0, 1.0, 1.0);

	g_curtain = CreatePlane(g_page);
	SetPos(g_curtain, 320.0, 224.0, 0.0, 0);
	SetScale(g_curtain, 640.0, 328.0, 1.0);
	SetColor(g_curtain, 0.0, 0.0, 0.0, 1.0);
	SetOptionI(g_curtain, TAG("ZSRT"), ZSORT_OVERLAY);

	g_back = CreatePlane(g_page);
	SetPos(g_back, 320.0, 224.0, 0.0, 0);
	SetScale(g_back, 640.0, 448.0, 1.0);
	SetColor(g_back, 0.0, 0.0, 0.0, 1.0);
	SetOptionI(g_back, TAG("ZSRT"), ZSORT_BACKGROUND);

	for(new i; i < 2; i++) {
		g_bar = CreatePlane(g_page);
		SetPos(g_bar, 320.0, i ? 418.0 : 30.0, 0.0, 0);
		SetScale(g_bar, 640.0, 60.0, 1.0);
		SetColor(g_bar, 0.0, 0.0, 0.0, 1.0);
		SetOptionI(g_bar, TAG("ZSRT"), ZSORT_OVERLAY);
	}
}

/* @line 86 */
destroy_page()
{
	Destroy(g_page);
}

/* @line 91 */
fade_in(Float:time)
{
	AnimColor(g_curtain, 0.0, 0.0, 0.0, 0.0, time, 0.0, ANIM_FUNC_LINEAR);
	while(AnimGetState(g_curtain, ANIM_COLOR)) { sleep; }
}

/* @line 98 */
fade_out(Float:time)
{
	AnimColor(g_curtain, 0.0, 0.0, 0.0, 1.0, time, 0.0, ANIM_FUNC_LINEAR);
	while(AnimGetState(g_curtain, ANIM_COLOR)) { sleep; }
}

// PADHELP_* bits
/* @line 105 */
set_pad_help(buttons) SetSystemParam(SYS_PADHELP, buttons);

/* @line 106 */
hide_pad_help() SetSystemParam(SYS_PADHELP, 0);

new g_picture; // of the page
new g_picture_tex;

/* @files 1 */
#include "nina_button.inc"
#include "nina_about.inc"
#include "nina_story.inc"
#include "nina_system.inc"
#include "nina_shot.inc"
#include "nina_pages.inc"
#include "nina_info.inc"

// The menus of the pages that have one
/* @line 127 */
run_submenu(menu)
{
	new item_max;
	new item;
	new back_id[64];
	new button_id[64];
	new is_first = 1;
	new quit;


	switch(menu) {
		case MENU_SYSTEM: {
			sprintf(back_id, "system_sel_bgi");
			sprintf(button_id, "system_sel_button"); }

		case MENU_SHOT: {
			sprintf(back_id, "shot_sel_bgi");
			sprintf(button_id, "shot_sel_button"); }

		case MENU_INFO: {
			sprintf(back_id, "info_sel_bgi");
			sprintf(button_id, "info_sel_button");
		}
	}

	item_max = get_tag_attr("IMG", back_id, "max", g_text, 256) ? atoi(g_text) : 1;

	for(;;)
	{



		if(get_tag_attr("IMG", button_id, "src", g_text, 256)) {
			imgDecStart(g_text, 0, 0, -1, 100, 1);
			wait_image_decode();
			new w = imgWidth() / 2;
			new h = imgHeight() / item_max;
			new new_items = get_tag_attr("IMG", button_id, "new", g_text, 256) ? atoi(g_text) : 0; // a bit each

			for(new i; i < item_max; i++) {
				imgTrimStart(0, h * i, w * 2, h);
				wait_image_trim();
				switch(menu) {
					case MENU_SYSTEM: { create_button(imgTexID(), 320.0, 200.0 + 40 * (i - (item_max - 1) / 2.0), float(w), float(h), new_items >> i & 1); }
					case MENU_SHOT: { create_button(imgTexID(), 320 + (i % 2 - 0.5) * (w + 60), 145 + 40 * (i / 2 - 1.5), float(w), float(h), new_items >> i & 1); }
					case MENU_INFO: { create_button(imgTexID(), 320.0, 200.0 + 40 * (i - (item_max - 1) / 2.0), float(w), float(h), new_items >> i & 1); }
				}

			}
		}
		if(is_first) // the buttons come in, else the picture becomes the button again
		{
			for(new i; i < item_max; i++) {
				show_button(i, 200.0, 50.0 * i);
			}
			wait_button(item_max - 1);
			is_first = 0;
		}


		else if(get_tag_attr("IMG", back_id, "src", g_text, 256)) {
			imgDecStart(g_text, 0, 0, -1, 100, 0);
			wait_image_decode();
			close_button(item, imgTexID());
		}


		set_pad_help(PADHELP_CIRCLE | PADHELP_CROSS);




		for(;;) {
			blink_button(item);

			new pressed;
			PadState(_, pressed, _, _, -1);
			// Back
			if(pressed & PAD_CROSS) { play_se(SE_ITEM_CANCEL); quit = 1; break; }
			if(pressed & PAD_CIRCLE) { play_se(SE_ITEM_DECIDE); break; } // its page


			if(pressed & (PAD_UP | PAD_RIGHT | PAD_DOWN | PAD_LEFT)) {
				new last_item = item;
				switch(menu) {
					case MENU_SYSTEM: { item = clamp(item + (pressed & PAD_UP ? -1 : 1), 0, item_max - 1); }
					case MENU_SHOT: {
						if(pressed & PAD_LEFT) { item = item - 1; }
						if(pressed & PAD_RIGHT) { item = item + 1; }
						if(pressed & PAD_UP) { item = item - 2; }
						if(pressed & PAD_DOWN) { item = item + 2; }
						if(item < 0) { item = last_item; }
						if(item > item_max - 1) { item = last_item; } }

					case MENU_INFO: { item = clamp(item + (pressed & PAD_UP ? -1 : 1), 0, item_max - 1); }
				}

				if(last_item != item) { // the light goes to another button
					play_se(SE_ITEM_MOVE);
					unlight_button(last_item);
					reset_light();
				}
			}

			sleep;
		}




		hide_pad_help();
		unlight_button(item);
		reset_light();

		if(quit)
		{
			for(new i; i < item_max; i++) {
				hide_button(i, 200.0, 50.0 * (item_max - 1 - i));
			}
			wait_button(0);
		}
		else
		{
			switch(menu) {
				case MENU_SYSTEM: { get_group_tag_attr("IMG", "system_bgi", item, "src", g_text, 256); sprintf(g_text, "%s%02d.png", g_text, 1); }
				case MENU_SHOT: { get_group_tag_attr("IMG", "shot_bgi", item, "src", g_text, 256); }
				case MENU_INFO: { get_group_tag_attr("IMG", "info_bgi", item, "src", g_text, 256); }
			}
			imgDecStart(g_text, 0, 0, -1, 100, 0);
			wait_image_decode();
			open_button(item, imgTexID());
		}


		destroy_buttons();


		if(quit) {
			break; } else {
			switch(menu) {
				case MENU_SYSTEM: { run_system(item); }
				case MENU_SHOT: { run_shot(item); }
				case MENU_INFO: { run_info(item); }
			}

		}
	}
}

/* @line 278 */
run_menu()
{
	new item_max = get_tag_attr("IMG", "menu_bgi", "max", g_text, 256) ? atoi(g_text) : 1;
	new item;
	new is_first = 1;
	new quit;

	for(;;)
	{



		if(get_tag_attr("IMG", "menu_button", "src", g_text, 256)) {
			imgDecStart(g_text, 0, 0, -1, 100, 1);
			wait_image_decode();

			new new_items = get_tag_attr("IMG", "menu_button", "new", g_text, 256) ? atoi(g_text) : 0; // a bit each

			for(new i; i < item_max; i++) {
				imgTrimStart(0, i * 24, 320, 24);
				wait_image_trim();
				create_button(imgTexID(), 160.0, 80.0 + i * 36, 160.0, 24.0, new_items >> i & 1);
			}
		}

		// The buttons come in, else the picture becomes the button again
		if(is_first)
		{
			for(new i; i < item_max; i++) {
				show_button(i, 200.0, 50.0 * i);
			}
			wait_button(item_max - 1);
			is_first = 0;
		}


		else if(get_tag_attr("IMG", "menu_bgi", "src", g_text, 256)) {
			imgDecStart(g_text, 0, 0, -1, 100, 0);
			wait_image_decode();
			close_button(item, imgTexID());
		}


		set_pad_help(PADHELP_CIRCLE | PADHELP_CROSS);




		for(;;) {
			blink_button(item);

			new pressed;
			PadState(_, pressed, _, _, -1);
			// Back
			if(pressed & PAD_CROSS) { play_se(SE_ITEM_CANCEL); quit = 1; break; }
			if(pressed & PAD_CIRCLE) { play_se(SE_ITEM_DECIDE); break; } // its page


			if(pressed & (PAD_UP | PAD_DOWN)) {
				new last_item = item;
				item = clamp(item + (pressed & PAD_UP ? -1 : 1), 0, item_max - 1);
				// The light goes to another button
				if(last_item != item) {
					play_se(SE_ITEM_MOVE);
					unlight_button(last_item);
					reset_light();
				}
			}

			sleep;
		}




		hide_pad_help();
		unlight_button(item);
		reset_light();

		if(quit)
		{
			for(new i; i < item_max; i++) {
				hide_button(i, 200.0, 50.0 * (item_max - 1 - i));
			}
			wait_button(0);
		}
		else
		{
			switch(item) {
				case MENU_ABOUT: { get_tag_attr("IMG", "about_bgi", "src", g_text, 256); }
				case MENU_STORY: { get_tag_attr("IMG", "story_bgi", "src", g_text, 256); }
				case MENU_SYSTEM: { get_tag_attr("IMG", "system_sel_bgi", "src", g_text, 256); }
				case MENU_SHOT: { get_tag_attr("IMG", "shot_sel_bgi", "src", g_text, 256); }
				case MENU_TUTORIAL: { get_tag_attr("IMG", "tutorial_bgi", "src", g_text, 256); sprintf(g_text, "%s%02d.png", g_text, 1); }
				case MENU_CHARA: {
					new number = random(64); // now and then it is another picture
					if(0 == number) { number = 93; }
					else if(1 <= number && number <= 4) { number = 92; }
					else if(5 <= number && number <= 20) { number = 91; } else {
						number = 1; }
					get_tag_attr("IMG", "chara_bgi", "src", g_text, 256);
					sprintf(g_text, "%s%02d.png", g_text, number); }

				case MENU_WEAPON: { get_tag_attr("IMG", "weapon_bgi", "src", g_text, 256); sprintf(g_text, "%s%02d.png", g_text, 1); }
				case MENU_MEMORY: { get_tag_attr("IMG", "memory_bgi", "src", g_text, 256); sprintf(g_text, "%s%02d.png", g_text, 1); }
				case MENU_INFO: { get_tag_attr("IMG", "info_sel_bgi", "src", g_text, 256); }
			}
			imgDecStart(g_text, 0, 0, -1, 100, 0);
			wait_image_decode();
			open_button(item, imgTexID());
		}


		destroy_buttons();


		if(quit) {
			break; } else {
			switch(item) {
				case MENU_ABOUT: { run_about(); }
				case MENU_STORY: { run_story(); }
				case MENU_SYSTEM: { run_submenu(item); }
				case MENU_SHOT: { run_submenu(item); }
				case MENU_TUTORIAL: { run_pages("tutorial_bgi"); }
				case MENU_CHARA: { run_pages("chara_bgi"); }
				case MENU_WEAPON: { run_pages("weapon_bgi"); }
				case MENU_MEMORY: { run_pages("memory_bgi"); }
				case MENU_INFO: { run_submenu(item); }
			}

		}
	}
}

// A picture and a button
/* @line 414 */
run_top()
{
	new is_first = 1;
	new quit;



	if(get_tag_attr("IMG", "top_bgi", "src", g_text, 256)) {
		imgDecStart(g_text, 0, 0, -1, 100, 0);
		wait_image_decode();

		g_picture = CreatePlane(g_page);
		SetPos(g_picture, 320.0, 224.0, 0.0, 0);
		SetScale(g_picture, 640.0, 328.0, 1.0);
		SetColor(g_picture, 0.75, 0.75, 0.75, 1.0);
		SetTexture(g_picture, imgTexID(), 0, -1);
		SetOptionF(g_picture, TAG("ZOFS"), 0.0);
	}
	fade_in(300.0);


	for(;;)
	{



		if(get_tag_attr("IMG", "top_button", "src", g_text, 256)) {
			imgDecStart(g_text, 0, 0, -1, 100, 0);
			wait_image_decode();
			create_button(imgTexID(), 200.0, 214.0, 80.0, 24.0, 0);
		}
		// The button comes in, else the picture becomes the button again
		if(is_first)
		{
			show_button(0, 200.0, 0.0);
			wait_button(0);
			is_first = 0;
		}


		else if(get_tag_attr("IMG", "top_bgi", "src", g_text, 256)) {
			imgDecStart(g_text, 0, 0, -1, 100, 0);
			wait_image_decode();
			close_button(0, imgTexID());
		}


		set_pad_help(PADHELP_CIRCLE | PADHELP_CROSS);




		for(;;) {
			blink_button(0);

			new pressed;
			PadState(_, pressed, _, _, -1);
			// Back
			if(pressed & PAD_CROSS) { play_se(SE_ITEM_CANCEL); quit = 1; break; }
			if(pressed & PAD_CIRCLE) { play_se(SE_ITEM_DECIDE); break; }

			sleep;
		}




		hide_pad_help();
		unlight_button(0);
		reset_light();

		if(quit)
		{
			hide_button(0, 200.0, 0.0);
			wait_button(0);
		}


		else if(get_tag_attr("IMG", "menu_bgi", "src", g_text, 256)) {
			imgDecStart(g_text, 0, 0, -1, 100, 0);
			wait_image_decode();
			open_button(0, imgTexID());
		}



		destroy_buttons();


		if(quit) {
			break;
		} else {
			run_menu();
		}
	}


	fade_out(300.0);
	Destroy(g_picture);
}

/* @line 519 */
main()
{
	hide_pad_help();
	load_background("bg");
	load_sounds();
	create_page();


	run_top();


	destroy_page();
	open_page("back", -1);
}
