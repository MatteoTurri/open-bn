// ground/bgv2.bnx: Small 1.8.4, sc -d1 -t0 -\ -C+ -P+ -;+ KIT=5
// The channel of 2003 (ground/bgv2.xml): menus of three and nine cubes, and the lists of the games

#include <bn>
#include "pad.inc"

// What is on the screen
const STATUS_TOP = 0; // three cubes
const STATUS_GAMES = 1; // nine cubes
const STATUS_LIBRARY = 2; // nine cubes, from the fourth item of GAMES
const STATUS_LIST = 4; // the pictures of the games
const STATUS_TOP_TEXT = 5; // a page of text, from TOP
const STATUS_INFO_TEXT = 6; // a page of text, from GAMES
const STATUS_GAME = 7; // the page of a game

// Music of each status
const BGM_NONE = 0;
const BGM_TOP = 1;
const BGM_GAMES = 2;
const BGM_LIBRARY = 3;
const BGM_LIST = 4;
const BGM_TEXT = 5;
const BGM_GAME = 6;

// Places of the names
const NAME_FOCUS = 0; // of the item with the focus
const NAME_LEFT = 1; // over the page
const NAME_RIGHT = 2;

// How the menus move by themselves
const IDLE_START = 0; // their place is not known yet
const IDLE_DOWN = 1; // in their place: they go up
const IDLE_UP = 2; // they go down again
const IDLE_GROW = 3; // nobody has touched the buttons for IDLE_TIME
const IDLE_SHRINK = 4;
const IDLE_RESET = 5; // a button was pressed
const IDLE_TIME = 30000;

const TOP_MAX = 3;
const CUBE_MAX = 27;
const FACE_MAX = 9;
const CELL_MAX = 6;
const ARROW_MAX = 4;
const NAME_MAX = 3;
const PICTURE_MAX = 6;
const TITLE_MAX = 3;
const COPYRIGHT_MAX = 4;
const LIBRARY_FIRST = 6; // its first item in the tables

new g_top_names[TOP_MAX][] = {"BANDAI GAMES", "BANDAI CHANNEL", "NEWS"};
new Float:g_top_colors[TOP_MAX][3] = {{0.0, 0.0, 0.7968}, {0.7968}, {1.0, 0.7968}};
new g_game_count = 5;
new g_library_count = 5;
new g_names[12][] = { // GAMES, then LIBRARY from LIBRARY_FIRST
	"INFO", "NEW SOFT", "GUNDAM", "SOFT LIBRARY", "MOVIE", "TEST", "PlayStation 2", "PlayStation",
	"KIDS STATION", "SIMPLE CHARACTER 2000", "BANDAI THE BEST", "TEST"
};
new g_logos[12][] = { // the IMG elements
	"bt_info", "bt_newsoft", "bt_gundam", "bt_softlib", "bt_movie", "", "bt_playstation2", "bt_playstation",
	"bt_kids", "bt_2000", "bt_best", ""
};
new g_keys[12][] = { // of the lists: "" has none
	"", "game", "gundam", "", "movie", "", "ps2_", "ps_", "kidss", "simple", "best", ""
};
new Float:g_colors[6][3] = {
	{1.0}, {0.0, 0.3281, 0.6484}, {1.0, 0.2969}, {0.9102, 0.8633, 0.0039}, {0.0, 0.6484, 0.3164}, {1.0, 0.3984}
};
new Float:g_list_step = 150.0; // between the pictures
public APP_STATUS; // STATUS_*
new g_root; // of the menus
new g_top_root;
new g_sub_root;
new g_bg;
new g_logo;
new g_page_logo; // the same, on the pages
new g_cover; // black, while a download starts
new g_page; // the script of a page
new g_preload;
new g_bgm;
new g_top_cubes_root;
new g_top_cubes[TOP_MAX];
new g_top_faces_root;
new g_top_faces[TOP_MAX]; // the colors in front of them
new g_top_texture;
new g_sub_cubes_root;
new g_sub_cubes[CUBE_MAX];
new g_sub_faces_root;
new g_sub_faces[FACE_MAX];
new g_games_texture;
new g_library_texture;
new g_map; // the squares that show where the focus is
new g_map_cells[CELL_MAX];
new g_map_arrows[ARROW_MAX];
new g_map_target;
new g_list_arrows[2];
new g_cell_texture;
new g_map_arrow_texture;
new g_target_texture;
new g_list_arrow_texture;
new g_map_item;
new g_target_faint = 1;
new g_title;
new g_places[NAME_MAX];
new g_place_names[NAME_MAX];
new g_place_marks[NAME_MAX];
new g_item_logo;
new g_top_band;
new g_bottom_band;
new g_top_line;
new g_bottom_line;
new g_pictures[PICTURE_MAX];
new g_picture_textures[PICTURE_MAX];
new g_picture_order[PICTURE_MAX]; // the last one is out of the screen
new g_list_titles[TITLE_MAX];
new g_list_copyright[COPYRIGHT_MAX];
new g_list_key[16];
new g_from_games = 1; // the list is of GAMES, not of LIBRARY
public download_started; // main reads it
new g_idle_state; // IDLE_*
new Float:g_idle_scale_x;
new Float:g_idle_scale_y;
new Float:g_idle_scale_z;
new Float:g_idle_x;
new Float:g_idle_y;
new Float:g_idle_z;
new g_input_time; // of the last button
new g_top_item;
new g_game_item;
new g_library_item;
new g_list_item;
new g_preload_step;

/* @line 151 */
main()
{
	SetSystemParam(SYS_PADHELP, 0);


	SetSystemParam(SYS_FGBAR_ALPHA, 210);

	// The screen
	create_bg();


	g_root = CreateNull(Disp2D(0));
	SetPos(g_root, 360.0, 240.0, 0.0, 0);
	SetScale(g_root, 360.0, 360.0, 360.0); // the size of the cubes is 1

	g_top_root = CreateNull(g_root);
	g_sub_root = CreateNull(g_root);

	create_names();
	create_top_cubes(g_top_root);
	create_sub_cubes(g_sub_root);
	create_map();

	SetRot(g_top_root, 0.0, g_pi / 4.0, 0.0, 0, 0);
	SetRot(g_sub_root, 0.0, g_pi / 8.0, 0.0, 0, 0);

	Show(g_title);




	// The images of the menus
	g_preload = CreateNull(Disp2D(0));
	AttachScript(g_preload, _, "preload_images");




	g_bgm = CreateNull(Disp2D(0));
	AttachScript(g_bgm, _, "bgm_player");

	play_opening();




	while(SCRIPT_FINISHED != ScriptState(g_preload)) {
		wait_ms(20);
	}
	Destroy(g_preload);
	g_preload = 0;
	// The logo, down on the right
	SetScale(g_logo, 40.0, 40.0, 1.0);
	SetPos(g_logo, 610.0, 360.0, 0.0, 0);
	SetScale(g_page_logo, 40.0, 40.0, 1.0);
	SetPos(g_page_logo, 610.0, 360.0, 0.0, 0);
	Show(g_logo);
	// The menu
	show_map(3);
	show_top_cubes(1);

	show_name(NAME_FOCUS, g_top_colors[g_top_item][0], g_top_colors[g_top_item][1], g_top_colors[g_top_item][2],
			g_top_names[g_top_item]);



	SetSystemParam(SYS_PADHELP, PADHELP_CIRCLE | PADHELP_CROSS);

	SendMessage(g_bgm, TAG("BGM"), BGM_TOP, 0, 0, 0);
	// For the idle move
	g_input_time = tickcount();




	for(;;) {
		new msg;
		while(RecvMessage(msg)) {
			if(msg == TAG("DFIN")) // back from the downloads
			{
				download_started = 0;
				remove_cover();
				SendMessage(g_bgm, TAG("BGM"), BGM_GAME, 0, 0, 0);
				SetSystemParam(SYS_PADHELP, PADHELP_CIRCLE | PADHELP_CROSS);
			} else if(msg == TAG("DSTT")) { // a download starts
				download_started = 1;
				SendMessage(g_bgm, TAG("BGM"), BGM_NONE, 0, 0, 0);
				show_cover();
			}
		}
		// A page that has ended
		if(g_page) {
			if(ScriptState(g_page) == SCRIPT_FINISHED) {
				if(APP_STATUS == STATUS_TOP_TEXT) {
					APP_STATUS = STATUS_TOP;
					SendMessage(g_bgm, TAG("BGM"), BGM_TOP, 0, 0, 0);
					close_text_page();
				} else if(APP_STATUS == STATUS_INFO_TEXT) {
					APP_STATUS = STATUS_GAMES;
					SendMessage(g_bgm, TAG("BGM"), BGM_GAMES, 0, 0, 0);
					close_text_page();
				} else if(APP_STATUS == STATUS_GAME) {
					APP_STATUS = STATUS_LIST;
					SendMessage(g_bgm, TAG("BGM"), BGM_LIST, 0, 0, 0);
					close_game_page();
				}
			}
		}
		// The images of the lists, one list after the other
		if(0 != g_preload) {
			if(ScriptState(g_preload) == SCRIPT_FINISHED) {
				Destroy(g_preload);
				g_preload = 0;
				if(g_preload_step == 1) {
					g_preload = CreateNull(Disp2D(0));
					AttachScript(g_preload, _, "preload_images", "title_key=gundam");
					g_preload_step = 2;
				}
			}
		}


		move_idle(g_root);

		blink_target();

		new key, held, pressed;
		// The page of the downloads has them
		PadState(held, pressed);
		if(!download_started) {
			key = get_key();
			// Any button stops the idle move
			if(pressed & PAD_CIRCLE || pressed & PAD_CROSS || pressed & PAD_TRIANGLE || key == KEY_DOWN || key == KEY_UP || key == KEY_LEFT || key == KEY_RIGHT) {
				if(g_idle_state > IDLE_UP) {
					g_idle_state = IDLE_RESET;
					move_idle(g_root);
				}
				g_input_time = tickcount();
			}
			else if(g_input_time + IDLE_TIME < tickcount()) { // nobody is there
				if(g_idle_state == IDLE_DOWN || g_idle_state == IDLE_UP) {
					g_idle_state = IDLE_GROW;
				}
			}


			if(pressed & PAD_CIRCLE) {
				push_circle();
			} else if(pressed & PAD_CROSS) {
				if(STATUS_TOP == APP_STATUS) {
					sndSePlay(SE_DIALOG_OPEN);
					load_top_menu(); // out of the channel
				} else {
					push_cross();
				}
			} else if(pressed & PAD_TRIANGLE) {
				push_triangle();
			} else if(key == KEY_DOWN) {
				push_down();
			} else if(key == KEY_UP) {
				push_up();
			} else if(key == KEY_LEFT) {
				push_left();
			} else if(key == KEY_RIGHT) {
				push_right();
			}


			else if(key == KEY_TRIANGLE) { // held: the opening again
				if(STATUS_TOP == APP_STATUS) {
					hide_menus();
					show_top_cubes(0);

					wait_ms(500);
					Show(g_title);
					play_opening();

					show_map(3); // NOTE: bug: the square of the focus stays hidden
					show_top_cubes(1);

					show_name(NAME_FOCUS, g_top_colors[g_top_item][0], g_top_colors[g_top_item][1], g_top_colors[g_top_item][2], g_top_names[g_top_item]);
				}
			}
		}
		else
		{



			g_input_time = tickcount();
		}

		sleep;
	}

	return;
}

/* @line 349 */
push_circle()
{
	if(STATUS_TOP == APP_STATUS) {
		sndSePlay(SE_DECIDE);
		// The games
		if(0 == g_top_item) {
			APP_STATUS = STATUS_GAMES;
			// Not all the lists are ready
			if(0 == g_preload_step) {
				g_preload = CreateNull(Disp2D(0));
				AttachScript(g_preload, _, "preload_images", "title_key=game");
				g_preload_step = 1;
			}
			SendMessage(g_bgm, TAG("BGM"), BGM_GAMES, 0, 0, 0);

			g_game_item = 0;
			SetRot(g_sub_cubes_root, 0.0, 0.0, 0.0, 0, 0);
			// The nine cubes take the place of the three
			hide_menus();
			show_top_cubes(0);

			show_map(g_game_count);
			show_sub_cubes(1);
			move_map_target(g_game_item);
			show_name(NAME_RIGHT, g_top_colors[g_top_item][0], g_top_colors[g_top_item][1],
					g_top_colors[g_top_item][2], g_top_names[g_top_item]);
		}

		else if(g_top_item == 1) { // BANDAI CHANNEL
			APP_STATUS = STATUS_TOP_TEXT;
			SendMessage(g_bgm, TAG("BGM"), BGM_TEXT, 0, 0, 0);

			open_text_page("id=bandai_channel");
		} else if(g_top_item == 2) { // the news
			APP_STATUS = STATUS_TOP_TEXT;
			SendMessage(g_bgm, TAG("BGM"), BGM_TEXT, 0, 0, 0);

			open_text_page("id=news");
		}
	} else if(APP_STATUS == STATUS_GAMES) {
		sndSePlay(SE_DECIDE);
		// The library
		if(g_game_item == 3) {
			APP_STATUS = STATUS_LIBRARY;
			SendMessage(g_bgm, TAG("BGM"), BGM_LIBRARY, 0, 0, 0);

			g_library_item = 0;
			hide_menus();
			change_sub_cubes();
		} else if(0 == g_game_item) { // about BANDAI
			APP_STATUS = STATUS_INFO_TEXT;
			SendMessage(g_bgm, TAG("BGM"), BGM_TEXT, 0, 0, 0);

			g_from_games = 1;
			open_text_page("id=bandai_info");
		}
		else if(strcmp(g_keys[g_game_item], "")) { // a list of games
			APP_STATUS = STATUS_LIST;
			SendMessage(g_bgm, TAG("BGM"), BGM_LIST, 0, 0, 0);

			g_from_games = 1;
			copy_string(g_list_key, g_keys[g_game_item], 16);
			open_list(1);
		}
	}
	else if(APP_STATUS == STATUS_LIBRARY) {
		sndSePlay(SE_DECIDE);

		APP_STATUS = STATUS_LIST;
		SendMessage(g_bgm, TAG("BGM"), BGM_LIST, 0, 0, 0);

		g_from_games = 0;
		copy_string(g_list_key, g_keys[g_library_item + LIBRARY_FIRST], 16);
		open_list(1);
	} else if(APP_STATUS == STATUS_LIST) {
		sndSePlay(SE_DECIDE);

		APP_STATUS = STATUS_GAME;
		SendMessage(g_bgm, TAG("BGM"), BGM_GAME, 0, 0, 0);

		open_game_page();
	} else if(APP_STATUS == STATUS_TOP_TEXT || APP_STATUS == STATUS_INFO_TEXT || APP_STATUS == STATUS_GAME)
	{
		// The page has its own keys
		SendMessage(g_page, TAG("PAD"), TAG("RRHT"), 0, 0, 0);
	}
}

/* @line 437 */
push_cross()
{
	sndSePlay(SE_DIALOG_OPEN);

	if(APP_STATUS == STATUS_GAMES) {
		APP_STATUS = STATUS_TOP;
		SendMessage(g_bgm, TAG("BGM"), BGM_TOP, 0, 0, 0);
		// Back to the three cubes
		show_sub_cubes(0);
		Hide(g_places[NAME_LEFT]);
		Hide(g_places[NAME_RIGHT]); // NOTE: bug: only the parent of the name: it stays, with the bands
		Hide(g_item_logo);

		Show(g_title);
		show_top_cubes(1);
		show_map(3);
		move_map_target(g_top_item);
		show_name(NAME_FOCUS, g_top_colors[g_top_item][0], g_top_colors[g_top_item][1],
				g_top_colors[g_top_item][2], g_top_names[g_top_item]);
	}

	else if(APP_STATUS == STATUS_LIBRARY) {
		APP_STATUS = STATUS_GAMES;
		SendMessage(g_bgm, TAG("BGM"), BGM_GAMES, 0, 0, 0);
		// Back to the games
		hide_menus();
		change_sub_cubes();
	} else if(APP_STATUS == STATUS_LIST) {
		Show(g_logo); // back to the cubes the list was opened from
		Hide(g_page_logo);

		if(g_from_games) {
			APP_STATUS = STATUS_GAMES;
			SendMessage(g_bgm, TAG("BGM"), BGM_GAMES, 0, 0, 0);
		} else {
			APP_STATUS = STATUS_LIBRARY;
			SendMessage(g_bgm, TAG("BGM"), BGM_LIBRARY, 0, 0, 0);
		}
		hide_list(1);
	} else if(APP_STATUS == STATUS_TOP_TEXT || APP_STATUS == STATUS_INFO_TEXT || APP_STATUS == STATUS_GAME)
	{
		// The page closes itself
		SendMessage(g_page, TAG("PAD"), TAG("RDWN"), 0, 0, 0);
	}
}

// Only for the pages
/* @line 483 */
push_triangle()
{
	if(APP_STATUS == STATUS_TOP_TEXT || APP_STATUS == STATUS_INFO_TEXT || APP_STATUS == STATUS_GAME)
	{

		SendMessage(g_page, TAG("PAD"), TAG("RUP"), 0, 0, 0);
	}
}

/* @line 492 */
push_right()
{
	new x, y, z; // not used

	if(STATUS_TOP == APP_STATUS) {
		if(g_top_item < 2) {
			sndSePlay(SE_WINDOW_CLOSE);
			g_top_item++;
			move_map_target(g_top_item);
			turn_top_cubes(g_pi / 2.0);
		}
	} else if(APP_STATUS == STATUS_GAMES) {
		if(g_game_item < g_game_count - 1 && g_game_item % 3 < 2) { // three on each row
			sndSePlay(SE_WINDOW_CLOSE);
			g_game_item++;
			turn_sub_cubes(0.0, g_pi / 2.0);
		}
	} else if(APP_STATUS == STATUS_LIBRARY) {
		if(g_library_item < g_library_count - 1 && g_library_item % 3 < 2) {
			sndSePlay(SE_WINDOW_CLOSE);
			g_library_item++;
			turn_sub_cubes(0.0, g_pi / 2.0);
		}
	} else if(APP_STATUS == STATUS_LIST) {
		move_list(-1); // the next picture
	} else if(APP_STATUS == STATUS_TOP_TEXT || APP_STATUS == STATUS_INFO_TEXT || APP_STATUS == STATUS_GAME)
	{

		SendMessage(g_page, TAG("PAD"), TAG("LRHT"), 0, 0, 0);
	}
}

/* @line 524 */
push_left()
{
	if(STATUS_TOP == APP_STATUS) {
		if(g_top_item > 0) {
			sndSePlay(SE_WINDOW_CLOSE);

			g_top_item--;
			move_map_target(g_top_item);
			turn_top_cubes(-g_pi / 2.0);
		}
	} else if(APP_STATUS == STATUS_GAMES) {
		if(g_game_item > 0 && g_game_item % 3 > 0) {
			sndSePlay(SE_WINDOW_CLOSE);

			g_game_item--;
			turn_sub_cubes(0.0, -g_pi / 2.0);
		}
	} else if(APP_STATUS == STATUS_LIBRARY) {
		if(g_library_item > 0 && g_library_item % 3 > 0) {
			sndSePlay(SE_WINDOW_CLOSE);

			g_library_item--;
			turn_sub_cubes(0.0, -g_pi / 2.0);
		}
	} else if(APP_STATUS == STATUS_LIST) {
		move_list(1); // the picture before
	} else if(APP_STATUS == STATUS_TOP_TEXT || APP_STATUS == STATUS_INFO_TEXT || APP_STATUS == STATUS_GAME)
	{

		SendMessage(g_page, TAG("PAD"), TAG("LLFT"), 0, 0, 0);
	}
}

/* @line 557 */
push_up()
{
	if(APP_STATUS == STATUS_GAMES) {
		if(g_game_item - 3 >= 0) { // the row above
			sndSePlay(SE_WINDOW_CLOSE);
			g_game_item = g_game_item - 3;
			turn_sub_cubes(-g_pi / 2.0, 0.0);
		}
	} else if(APP_STATUS == STATUS_LIBRARY) {
		if(g_library_item - 3 >= 0) {
			sndSePlay(SE_WINDOW_CLOSE);
			g_library_item = g_library_item - 3;
			turn_sub_cubes(-g_pi / 2.0, 0.0);
		}
	} else if(APP_STATUS == STATUS_TOP_TEXT || APP_STATUS == STATUS_INFO_TEXT || APP_STATUS == STATUS_GAME)
	{

		SendMessage(g_page, TAG("PAD"), TAG("LUP"), 0, 0, 0);
	}
}

/* @line 578 */
push_down()
{
	if(APP_STATUS == STATUS_GAMES) {
		if(g_game_item + 3 < g_game_count) { // the row below
			sndSePlay(SE_WINDOW_CLOSE);
			g_game_item = g_game_item + 3;
			turn_sub_cubes(g_pi / 2.0, 0.0);
		}
	} else if(APP_STATUS == STATUS_LIBRARY) {
		if(g_library_item + 3 < g_game_count) { // the count of the games, the same number
			sndSePlay(SE_WINDOW_CLOSE);
			g_library_item = g_library_item + 3;
			turn_sub_cubes(g_pi / 2.0, 0.0);
		}
	} else if(APP_STATUS == STATUS_TOP_TEXT || APP_STATUS == STATUS_INFO_TEXT || APP_STATUS == STATUS_GAME)
	{

		SendMessage(g_page, TAG("PAD"), TAG("LDWN"), 0, 0, 0);
	}
}

// To another item
/* @line 599 */
turn_top_cubes(Float:angle)
{
	new Float:x, Float:y, Float:z;
	new Float:angles_x[TOP_MAX], Float:angles_y[TOP_MAX], Float:angles_z[TOP_MAX];
	new i;
	new Float:time = 200.0;

	GetPos(g_top_faces_root, x, y, z, 0);
	for(i = 0; i < TOP_MAX; i++) {
		AnimColor(g_top_faces[i], 1.0, 1.0, 1.0, 0.0, time, 0.0, ANIM_FUNC_LINEAR);
	}
	AnimMoveLine(g_top_faces_root, x - 0.4, y, 0.4 + z, time, 0.0, ANIM_FUNC_LINEAR); // the colors go away

	for(i = 0; i < TOP_MAX; i++) {
		GetRot(g_top_cubes[i], angles_x[i], angles_y[i], angles_z[i], 0, 0);
	}
	// Half of the turn
	for(i = 0; i < TOP_MAX; i++) {
		AnimRotate(g_top_cubes[i], angles_x[i], angles_y[i] + angle / 2.0, angles_z[i], time, 0.0,
				ANIM_FUNC_LINEAR, 0);
	}
	show_name(NAME_FOCUS, g_top_colors[g_top_item][0], g_top_colors[g_top_item][1], g_top_colors[g_top_item][2],
			g_top_names[g_top_item]);



	AnimMoveLine(g_top_faces_root, x, y, z, time, 0.0, ANIM_FUNC_LINEAR);
	while(ANIM_DONE != AnimGetState(g_top_faces_root, ANIM_MOVE) ||
			ANIM_DONE != AnimGetState(g_top_cubes[2], ANIM_ROTATE)) { // of the last cube
		wait_ms(20);
	}
	// The other half
	for(i = 0; i < TOP_MAX; i++) {
		AnimRotate(g_top_cubes[i], angles_x[i], angles_y[i] + angle, angles_z[i], time, 0.0, ANIM_FUNC_LINEAR, 0);
	}
	// The colors of the new item
	for(i = 0; i < TOP_MAX; i++) {
		AnimColor(g_top_faces[i], g_top_colors[g_top_item][0], g_top_colors[g_top_item][1],
				g_top_colors[g_top_item][2], 1.0, time, 0.0, ANIM_FUNC_LINEAR);
	}



	AnimMoveLine(g_top_faces_root, x, y, z, time, 0.0, ANIM_FUNC_LINEAR);
	while(ANIM_DONE != AnimGetState(g_top_faces_root, ANIM_MOVE) ||
			ANIM_DONE != AnimGetState(g_top_cubes[2], ANIM_ROTATE)) {
		wait_ms(20);
	}
}

// To another item
/* @line 649 */
turn_sub_cubes(Float:angle_x, Float:angle_y)
{
	new Float:x, Float:y, Float:z;
	new i;
	new Float:time = 150.0;
	new item;
	new name;

	if(APP_STATUS == STATUS_GAMES) {
		item = g_game_item;
		name = item;
	} else {
		item = g_library_item;
		name = g_library_item + LIBRARY_FIRST; // they are after the games
	}

	move_map_target(item);
	show_item_logo(1, g_colors[item][0], g_colors[item][1], g_colors[item][2], g_logos[name]);



	// The colors go away
	GetPos(g_sub_faces_root, x, y, z, 0);
	for(i = 0; i < FACE_MAX; i++) {
		AnimColor(g_sub_faces[i], 1.0, 1.0, 1.0, 0.0, time, 0.0, ANIM_FUNC_LINEAR);
	}
	AnimMoveLine(g_sub_faces_root, x - 0.4, y, 0.4 + z, time, 0.0, ANIM_FUNC_LINEAR);

	new Float:rx, Float:ry, Float:rz;
	GetRot(g_sub_cubes_root, rx, ry, rz, 0, 0); // all the cubes together
	rx = rx + angle_x;
	ry = ry + angle_y;

	AnimRotate(g_sub_cubes_root, rx, ry, rz, 2.0 * time, 0.0, ANIM_FUNC_LINEAR, 0);

	show_name(NAME_FOCUS, g_colors[item][0], g_colors[item][1], g_colors[item][2], g_names[name]);




	while(ANIM_DONE != AnimGetState(g_sub_faces_root, ANIM_MOVE)) {
		wait_ms(20);
	}
	// The colors of the new item
	for(i = 0; i < FACE_MAX; i++) {
		AnimColor(g_sub_faces[i], g_colors[item][0], g_colors[item][1], g_colors[item][2], 1.0, time, 0.0,
				ANIM_FUNC_LINEAR);
	}



	AnimMoveLine(g_sub_faces_root, x, y, z, time, 0.0, ANIM_FUNC_LINEAR);
	while(ANIM_DONE != AnimGetState(g_sub_faces_root, ANIM_MOVE) ||
			ANIM_DONE != AnimGetState(g_sub_cubes_root, ANIM_ROTATE)) {
		wait_ms(20);
	}
	SetRot(g_sub_cubes_root, 0.0, 0.0, 0.0, 0, 0); // they look the same after a quarter of a turn
}

// Between GAMES and LIBRARY: a quarter of a turn
/* @line 708 */
change_sub_cubes()
{
	new i;
	new Float:time = 200.0;
	new item;
	new name;

	if(APP_STATUS == STATUS_GAMES) {
		for(i = 0; i < CUBE_MAX; i++) { // back from the library
			SetTexture(g_sub_cubes[i], g_games_texture, 0);
		}

		item = g_game_item;
		name = g_game_item;
	} else {
		item = g_library_item;
		name = g_library_item + LIBRARY_FIRST;
	}
	// No colors while they turn
	for(i = 0; i < FACE_MAX; i++) {
		Hide(g_sub_faces[i]);
	}

	new Float:rx, Float:ry, Float:rz;
	GetRot(g_sub_cubes_root, rx, ry, rz, 0, 0);
	ry = ry + -g_pi / 2.0;

	AnimRotate(g_sub_cubes_root, rx, ry, rz, 2.0 * time, 0.0, ANIM_FUNC_LINEAR, 0);
	while(ANIM_DONE != AnimGetState(g_sub_cubes_root, ANIM_ROTATE)) {
		wait_ms(20);
	}
	SetRot(g_sub_cubes_root, 0.0, 0.0, 0.0, 0, 0);

	fade_in_faces(1, item, 250.0);

	if(APP_STATUS == STATUS_GAMES) {
		show_map(g_game_count);
	} else {
		for(i = 0; i < CUBE_MAX; i++) { // the library has its own texture
			SetTexture(g_sub_cubes[i], g_library_texture, 0);
		}
		show_map(g_library_count);
	}

	move_map_target(item);
	show_name(NAME_RIGHT, g_top_colors[g_top_item][0], g_top_colors[g_top_item][1], g_top_colors[g_top_item][2],
			g_top_names[g_top_item]);

	// Where it was opened from
	if(APP_STATUS == STATUS_LIBRARY) {
		show_name(NAME_LEFT, g_colors[g_game_item][0], g_colors[g_game_item][1], g_colors[g_game_item][2],
				g_names[g_game_item]);
	}


	show_name(NAME_FOCUS, g_colors[item][0], g_colors[item][1], g_colors[item][2], g_names[name]);



	show_item_logo(1, g_colors[item][0], g_colors[item][1], g_colors[item][2], g_logos[name]);
}

/* @line 773 */
fade_in_faces(wait, item, Float:time)
{
	new i;
	new Float:x, Float:y, Float:z;
	GetPos(g_sub_faces_root, x, y, z, 0);
	for(i = 0; i < FACE_MAX; i++) {
		SetColor(g_sub_faces[i], 1.0, 1.0, 1.0, 0.0);
		Show(g_sub_faces[i]);

		AnimColor(g_sub_faces[i], g_colors[item][0], g_colors[item][1], g_colors[item][2], 1.0, time, 0.0,
				ANIM_FUNC_LINEAR);
	}



	// From the left, nearer
	SetPos(g_sub_faces_root, x - 0.4, y, 0.4 + z, 0);
	AnimMoveLine(g_sub_faces_root, x, y, z, 200.0, 0.0, ANIM_FUNC_LINEAR);

	if(wait) {
		while(ANIM_DONE != AnimGetState(g_sub_faces_root, ANIM_MOVE)) {
			wait_ms(20);
		}
	}
}

// Up and down; larger and smaller after a while
/* @line 799 */
move_idle(obj)
{
	if(STATUS_TOP != APP_STATUS && STATUS_GAMES != APP_STATUS && STATUS_LIBRARY != APP_STATUS) { // only the cubes
		return;
	}
	if(g_idle_state == IDLE_RESET) { // a button was pressed
		g_idle_state = IDLE_DOWN;
		SetPos(obj, g_idle_x, g_idle_y, g_idle_z, 0);
		SetScale(obj, g_idle_scale_x, g_idle_scale_y, g_idle_scale_z);
		return;
	}
	if(ANIM_DONE != AnimGetState(obj, ANIM_MOVE) || ANIM_DONE != AnimGetState(obj, ANIM_SCALE)) // still on the way
	{
		return;
	}
	// Where they are at rest
	if(IDLE_START == g_idle_state) {
		GetScale(obj, g_idle_scale_x, g_idle_scale_y, g_idle_scale_z);
		GetPos(obj, g_idle_x, g_idle_y, g_idle_z, 0);
		g_idle_state = IDLE_DOWN;
	}

	if(g_idle_state == IDLE_DOWN)
	{
		g_idle_state = IDLE_UP;
		AnimMoveLine(obj, g_idle_x, g_idle_y - 4.0, g_idle_z, 1000.0, 0.0, ANIM_FUNC_LINEAR);
	} else if(g_idle_state == IDLE_UP)
	{
		g_idle_state = IDLE_DOWN;
		AnimMoveLine(obj, g_idle_x, g_idle_y, g_idle_z, 1000.0, 0.0, ANIM_FUNC_LINEAR);
	} else if(g_idle_state == IDLE_GROW) {
		g_idle_state = IDLE_SHRINK;
		AnimScale(obj, 1.3 * g_idle_scale_x, 1.3 * g_idle_scale_y, 1.3 * g_idle_scale_z, 1000.0, 0.0, ANIM_FUNC_LINEAR);
	} else if(g_idle_state == IDLE_SHRINK) {
		g_idle_state = IDLE_GROW;
		AnimScale(obj, g_idle_scale_x, g_idle_scale_y, g_idle_scale_z, 1000.0, 0.0, ANIM_FUNC_LINEAR);
	}
}

/* @line 838 */
show_top_cubes(shown)
{
	new i;
	new Float:time = 200.0;

	if(shown) {
		for(i = 0; i < TOP_MAX; i++) {
			SetColor(g_top_cubes[i], 1.0, 1.0, 1.0, 0.0);
			SetColor(g_top_faces[i], 1.0, 1.0, 1.0, 0.0);
			Show(g_top_cubes[i]);
			Show(g_top_faces[i]);

			AnimColor(g_top_cubes[i], 1.0, 1.0, 1.0, 1.0, time, 0.0, ANIM_FUNC_LINEAR);
			AnimColor(g_top_faces[i], g_top_colors[g_top_item][0], g_top_colors[g_top_item][1],
					g_top_colors[g_top_item][2], 1.0, time, 0.0, ANIM_FUNC_LINEAR);
		}

		// From nearer than the screen
		SetPos(g_top_root, 0.0, 0.0, 0.8, 0);
		AnimMoveLine(g_top_root, 0.0, 0.0, 0.0, time, 0.0, ANIM_FUNC_LINEAR);

		while(ANIM_DONE != AnimGetState(g_top_root, ANIM_MOVE)) {
			wait_ms(20);
		}
	} else {
		for(i = 0; i < TOP_MAX; i++) { // and back there
			AnimColor(g_top_cubes[i], 1.0, 1.0, 1.0, 0.0, time, 0.0, ANIM_FUNC_LINEAR);
			AnimColor(g_top_faces[i], g_top_colors[g_top_item][0], g_top_colors[g_top_item][1],
					g_top_colors[g_top_item][2], 0.0, time, 0.0, ANIM_FUNC_LINEAR);
		}



		AnimMoveLine(g_top_root, 0.0, 0.0, 0.8, time, 0.0, ANIM_FUNC_LINEAR);
		while(ANIM_DONE != AnimGetState(g_top_root, ANIM_MOVE)) {
			wait_ms(20);
		}

		for(i = 0; i < TOP_MAX; i++) {
			Hide(g_top_cubes[i]);
			Hide(g_top_faces[i]);
		}
	}
}

/* @line 883 */
show_sub_cubes(shown)
{
	new i;
	new Float:time = 350.0;

	if(shown) {
		SetRot(g_sub_cubes_root, 0.0, 0.0, 0.0, 0, 0);
		for(i = 0; i < FACE_MAX; i++) {
			SetColor(g_sub_faces[i], 1.0, 1.0, 1.0, 0.0);
			Show(g_sub_faces[i]);
		}
		for(i = 0; i < CUBE_MAX; i++) {
			SetColor(g_sub_cubes[i], 1.0, 1.0, 1.0, 0.0);
			Show(g_sub_cubes[i]);

			AnimColor(g_sub_cubes[i], 1.0, 1.0, 1.0, 1.0, time, 0.0, ANIM_FUNC_SLOWER);
		}
		SetPos(g_sub_root, 0.0, 0.0, -2.0, 0); // from far away
		AnimMoveLine(g_sub_root, 0.0, 0.0, 0.0, time, 0.0, ANIM_FUNC_LINEAR);

		while(ANIM_DONE != AnimGetState(g_sub_root, ANIM_MOVE)) {
			wait_ms(20);
		}

		// To show the first item
		turn_sub_cubes(0.0, -g_pi / 2.0);
	} else {
		for(i = 0; i < FACE_MAX; i++) {
			AnimColor(g_sub_faces[i], 0.0, 0.0, 0.0, 0.0, time, 0.0, ANIM_FUNC_FASTER);
		}

		for(i = 0; i < CUBE_MAX; i++) {
			AnimColor(g_sub_cubes[i], 1.0, 1.0, 1.0, 0.0, time, 0.0, ANIM_FUNC_FASTER);
		}
		// And back there
		AnimMoveLine(g_sub_root, 0.0, 0.0, -2.0, time, 0.0, ANIM_FUNC_LINEAR);
		while(ANIM_DONE != AnimGetState(g_sub_root, ANIM_MOVE)) {
			wait_ms(20);
		}

		for(i = 0; i < CUBE_MAX; i++) {
			Hide(g_sub_cubes[i]);
		}
		for(i = 0; i < FACE_MAX; i++) {
			Hide(g_sub_faces[i]);
		}
	}
}

// closed: back to the cubes
/* @line 932 */
hide_list(closed)
{
	new i;
	new Float:time;

	if(closed) {
		Hide(g_place_names[NAME_LEFT]);
		Hide(g_place_marks[NAME_LEFT]);
		Hide(g_place_names[NAME_RIGHT]);
		Hide(g_place_marks[NAME_RIGHT]);

		for(i = 0; i < PICTURE_MAX; i++) {
			Destroy(g_pictures[i]);
			if(0 != g_picture_textures[i]) {
				imgReleaseTex(g_picture_textures[i]);
				g_picture_textures[i] = 0;
			}
		}
		// Also the texts
		Destroy(g_list_arrows[0]);
		Destroy(g_list_arrows[1]);
		for(i = 0; i < TITLE_MAX; i++) {
			Destroy(g_list_titles[i]);
		}
		for(i = 0; i < COPYRIGHT_MAX; i++) {
			Destroy(g_list_copyright[i]);
		}
		// NOTE: bug: never released, each list loads one more
		g_list_arrow_texture = 0;

		time = 100.0;
		AnimColor(g_bg, 1.0, 1.0, 1.0, 1.0, time, 0.0, ANIM_FUNC_SLOWER);
		reopen_sub_cubes(); // the cubes again
	}
	else {
		for(i = 0; i < PICTURE_MAX; i++) { // only for a while
			Hide(g_pictures[i]);
		}

		Hide(g_item_logo);
		Hide(g_list_arrows[0]);
		Hide(g_list_arrows[1]);
		for(i = 0; i < TITLE_MAX; i++) {
			Hide(g_list_titles[i]);
		}
		for(i = 0; i < COPYRIGHT_MAX; i++) {
			Hide(g_list_copyright[i]);
		}
	}
}

/* @line 985 */
reopen_sub_cubes()
{
	new i;
	new Float:time;

	time = 200.0;
	for(i = 0; i < CUBE_MAX; i++) {
		Show(g_sub_cubes[i]);
	}

	for(i = 0; i < CUBE_MAX; i++) {
		AnimColor(g_sub_cubes[i], 1.0, 1.0, 1.0, 1.0, time, 0.0, ANIM_FUNC_SLOWER);
	}
	AnimMoveLine(g_sub_root, 0.0, 0.0, 0.0, time, 0.0, ANIM_FUNC_SLOWER); // from nearer than the screen
	while(ANIM_DONE != AnimGetState(g_sub_root, ANIM_MOVE)) {
		wait_ms(20);
	}

	new item; // where the focus was
	new name;

	if(APP_STATUS == STATUS_GAMES) {
		item = g_game_item;
		name = g_game_item;
		show_map(g_game_count);
	} else {
		item = g_library_item;
		name = g_library_item + LIBRARY_FIRST;
		show_map(g_library_count);
	}

	fade_in_faces(1, item, time);

	move_map_target(item);
	show_name(NAME_RIGHT, g_top_colors[g_top_item][0], g_top_colors[g_top_item][1], g_top_colors[g_top_item][2],
			g_top_names[g_top_item]);

	// Where it was opened from
	if(APP_STATUS == STATUS_LIBRARY) {
		show_name(NAME_LEFT, g_colors[g_game_item][0], g_colors[g_game_item][1], g_colors[g_game_item][2],
				g_names[g_game_item]);
	}


	show_name(NAME_FOCUS, g_colors[item][0], g_colors[item][1], g_colors[item][2], g_names[name]);



	show_item_logo(1, g_colors[item][0], g_colors[item][1], g_colors[item][2], g_logos[name]);
}

// 0 when the list has no such item
/* @line 1039 */
load_picture(item, index, list[])
{
	new id[64];
	new url[64];
	new type[16];

	// The elements are counted from 2
	sprintf(id, "%s%d", list, item + 2);
	if(!get_tag_attr("IMG", id, "src", url, 64)) {
		return 0;
	}

	if(0 != g_picture_textures[index]) {
		imgReleaseTex(g_picture_textures[index]);
		g_picture_textures[index] = 0;
	}
	new Float:aspect; // in place of the picture that was there
	aspect = 0.95 * load_texture(g_picture_textures[index], url);

	get_tag_attr("IMG", id, "type", type, 16);
	if(0 == strcmp(type, "PS2")) { // the boxes of PS2 are taller
		SetLocalScale(g_pictures[index], 90.0, 90.0 * aspect, 1.0);
	} else {
		SetLocalScale(g_pictures[index], 112.0, 112.0 * aspect, 1.0);
	}
	SetTexture(g_pictures[index], g_picture_textures[index], 0);

	return 1;
}

/* @line 1069 */
show_list_text(item, list[])
{
	new id[64];
	new text[128];
	new i;
	// The title, on three lines
	for(i = 0; i < TITLE_MAX; i++) {
		sprintf(id, "%s%d", list, item + 2);
		if(0 == i) {
			get_tag_attr("IMG", id, "title", text, 128);
		} else if(i == 1) {
			get_tag_attr("IMG", id, "title1", text, 128);
		} else {
			get_tag_attr("IMG", id, "title2", text, 128);
		}
		SetOptionS(g_list_titles[i], TAG("UTF8"), text);
		Show(g_list_titles[i]);
	}

	new node;
	new line;
	// The lines of a TEXTAREA element
	sprintf(id, "%s_copy_right%d", list, item + 2);
	node = domFindTag(domRoot(), "TEXTAREA", id, 0);
	if(node) {
		line = domFirstChild(node, "");
		for(i = 0; i < COPYRIGHT_MAX && line; i++) {
			domGetData(line, "", text, 128);
			SetOptionS(g_list_copyright[i], TAG("UTF8"), text);
			Show(g_list_copyright[i]);
			line = domNext(line, "");
		}
	}
}

// first: not back from the page of a game
/* @line 1104 */
open_list(first)
{
	new i;
	new Float:time;
	new url[64]; // not used

	if(first) {
		if(0 == g_preload) {
			new arg[128]; // the images of the whole list
			sprintf(arg, "title_key=%s", g_list_key);
			g_preload = CreateNull(Disp2D(0));
			AttachScript(g_preload, _, "preload_images", arg);
		}


		g_list_item = 0;
		create_list();

		hide_menus();
		leave_sub_cubes();
		// The first one is in the middle
		for(i = 2; i < 5; i++) {
			load_picture(i - 2, i, g_list_key);
		}
		// The spare one
		g_picture_order[5] = 5;

		Show(g_page_logo);
		Hide(g_logo);
	}


	show_page_names(1);

	Show(g_list_arrows[0]);
	Show(g_list_arrows[1]);

	new Float:x;
	time = 200.0; // they come from the right
	new last = -1;
	for(i = 0; i < 5; i++) {
		if(0 != g_picture_textures[g_picture_order[i]]) {
			x = 320.0 + g_list_step * (i - 2);
			SetPos(g_pictures[g_picture_order[i]], 640.0 + x, 200.0, 0.0, 0);
			Show(g_pictures[g_picture_order[i]]);
			AnimMoveLine(g_pictures[g_picture_order[i]], x, 200.0, 0.0, time, 0.0, ANIM_FUNC_SLOWER);
			last = g_picture_order[i];
		}
	}
	if(last >= 0) { // until the last one is there
		while(ANIM_DONE != AnimGetState(g_pictures[last], ANIM_MOVE)) {
			wait_ms(20);
		}
	}
	// The one in the middle comes nearer
	if(g_picture_order[2] >= 0) {
		show_list_text(g_list_item, g_list_key);
		AnimMoveLine(g_pictures[g_picture_order[2]], 320.0, 200.0, 100.0, 150.0, 0.0, ANIM_FUNC_SLOWER);
		while(ANIM_DONE != AnimGetState(g_pictures[g_picture_order[2]], ANIM_MOVE)) {
			wait_ms(20);
		}
	}
}

// 1 to the picture before, -1 to the next one
/* @line 1168 */
move_list(step)
{
	new i;
	new Float:x, Float:z;
	new last = -1;
	new index;
	// Already the first
	if(0 == g_list_item && step > 0) {
		return;
	}

	// The new one, out of the screen
	index = g_picture_order[5];
	if(g_list_item - step * 3 >= 0) {
		if(!load_picture(g_list_item - step * 3, index, g_list_key)) { // none to come in from the right
			return;
		}
	}

	sndSePlay(SE_WINDOW_CLOSE);

	new shift = step;
	if(step > 0) {
		for(i = 5; i > 0; i--) { // it becomes the first one
			g_picture_order[i] = g_picture_order[i - 1];
		}
		g_picture_order[0] = index; // on the left
		SetPos(g_pictures[index], 320.0 - g_list_step * 3, 200.0, 0.0, 0);
		shift = 0;
	} else {
		SetPos(g_pictures[index], 320.0 + g_list_step * 3, 200.0, 0.0, 0); // on the right
	}
	Show(g_pictures[index]);
	// No texts on the way
	for(i = 0; i < TITLE_MAX; i++) {
		Hide(g_list_titles[i]);
	}
	for(i = 0; i < COPYRIGHT_MAX; i++) {
		Hide(g_list_copyright[i]);
	}
	// All of them move by one place
	for(i = 0; i < PICTURE_MAX; i++) {
		if(0 != g_picture_textures[g_picture_order[i]]) {
			x = 320.0 + g_list_step * (i - 2);
			if(i + shift == 2) { // the middle
				z = 100.0;
			} else {
				z = 0.0;
			}
			AnimMoveLine(g_pictures[g_picture_order[i]], x + shift * g_list_step, 200.0, z, 200.0, 0.0, ANIM_FUNC_SLOWER);
			last = g_picture_order[i];
		}
	}
	// The first one becomes the spare one
	if(step < 0) {
		index = g_picture_order[0];
		for(i = 0; i < 5; i++) {
			g_picture_order[i] = g_picture_order[i + 1];
		}
		g_picture_order[5] = index;
	}
	index = g_picture_order[5];

	g_list_item = g_list_item - step;
	if(g_picture_order[2] >= 0) {
		show_list_text(g_list_item, g_list_key);
	}
	if(last >= 0) {
		while(ANIM_DONE != AnimGetState(g_pictures[last], ANIM_MOVE)) {
			wait_ms(20);
		}
	}
	// The one that went out
	if(0 != g_picture_textures[index]) {
		SetTexture(g_pictures[index], 0, 0);
		imgReleaseTex(g_picture_textures[index]);
		g_picture_textures[index] = 0;
	}
}

// They come nearer than the screen
/* @line 1248 */
leave_sub_cubes()
{
	new Float:time = 200.0;
	new i;

	for(i = 0; i < FACE_MAX; i++) {
		Hide(g_sub_faces[i]);
	}

	for(i = 0; i < CUBE_MAX; i++) {
		AnimColor(g_sub_cubes[i], 0.0, 0.0, 0.0, 0.0, time, 0.0, ANIM_FUNC_SLOWER);
	}
	AnimMoveLine(g_sub_root, 0.0, 0.0, 1.2, time, 0.0, ANIM_FUNC_SLOWER); // past the screen
	while(ANIM_DONE != AnimGetState(g_sub_root, ANIM_MOVE)) {
		wait_ms(20);
	}
	for(i = 0; i < CUBE_MAX; i++) {
		Hide(g_sub_cubes[i]);
	}
}

/* @line 1269 */
show_page_names(with_logo)
{
	new name;
	new item;

	if(g_from_games) {
		item = g_game_item;
		name = g_game_item;
	} else {
		item = g_library_item;
		name = g_library_item + LIBRARY_FIRST;
	}
	// The item of the top menu
	show_name(NAME_RIGHT, g_top_colors[g_top_item][0], g_top_colors[g_top_item][1], g_top_colors[g_top_item][2],
			g_top_names[g_top_item]);

	// The item of the cubes
	show_name(NAME_LEFT, g_colors[item][0], g_colors[item][1], g_colors[item][2], g_names[name]);



	if(with_logo) {
		show_item_logo(0, g_colors[item][0], g_colors[item][1], g_colors[item][2], g_logos[name]);
	}


	// The lines above and below the page
	Show(g_top_band);
	Show(g_bottom_band);
	Show(g_top_line);
	Show(g_bottom_line);
}

/* @line 1302 */
blink_target()
{
	if(STATUS_TOP != APP_STATUS && STATUS_GAMES != APP_STATUS && STATUS_LIBRARY != APP_STATUS) {
		return;
	}
	if(ANIM_DONE != AnimGetState(g_map_target, ANIM_COLOR)) { // still on the way
		return;
	}

	new Float:alpha;

	if(g_target_faint) {
		alpha = 0.1;
		g_target_faint = 0;
	} else {
		alpha = 0.8;
		g_target_faint = 1;
	}

	AnimColor(g_map_target, 1.0, 1.0, 1.0, alpha, 300.0, 0.0, ANIM_FUNC_LINEAR);
}

/* @line 1326 */
create_bg()
{
	g_bg = CreatePlane(Disp2D(0));

	SetColor(g_bg, 1.0, 1.0, 1.0, 1.0);
	SetScale(g_bg, 640.0, 448.0, 1.0);
	SetPos(g_bg, 320.0, 224.0, 0.0, 0);
	SetOptionI(g_bg, TAG("ZSRT"), ZSORT_BACKGROUND);

	new url[256];
	new found = get_tag_attr("IMG", "background_v2", "src", url, 256);
	assert found;

	new texture; // the whole screen
	load_texture(texture, url);
	SetTexture(g_bg, texture, 0);


	new floor; // a black strip for the help of the pad
	floor = CreatePlane(Disp2D(0));
	SetColor(floor, 0.0, 0.0, 0.0, 1.0);
	SetScale(floor, 640.0, 60.0, 1.0);
	SetPos(floor, 320.0, 418.0, -1.0, 0);

	// Two copies, the second for the pages
	g_logo = CreatePlane(Disp2D(0));
	Hide(g_logo);
	get_tag_attr("IMG", "logo1", "src", url, 256);

	new logo_texture;
	load_texture(logo_texture, url);
	SetTexture(g_logo, logo_texture, 0);
	SetColor(g_logo, 1.0, 1.0, 1.0, 1.0);

	g_page_logo = CreatePlane(Disp2D(0));
	Hide(g_page_logo);
	get_tag_attr("IMG", "logo2", "src", url, 256);



	// The image logo2 is not loaded
	SetTexture(g_page_logo, logo_texture, 0);
	SetColor(g_page_logo, 1.0, 1.0, 1.0, 1.0);
}

/* @line 1372 */
create_top_cubes(parent)
{
	new i;
	new url[64];

	get_tag_attr("IMG", "top_cube", "src", url, 64);
	load_texture(g_top_texture, url);




	g_top_cubes_root = CreateNull(parent);
	for(i = 0; i < TOP_MAX; i++) {
		g_top_cubes[i] = CreatePrim(g_top_cubes_root);
		Hide(g_top_cubes[i]);
		SetOptionI(g_top_cubes[i], TAG("TYPE"), PRIM_CUBE);
		SetScale(g_top_cubes[i], 0.2, 0.2, 0.2);
		SetPos(g_top_cubes[i], 0.25 * (i - 1.0), 0.0, 0.0, 0);
		SetTexture(g_top_cubes[i], g_top_texture, 0);
	}

	g_top_faces_root = CreateNull(parent);
	for(i = 0; i < TOP_MAX; i++) {
		g_top_faces[i] = CreatePlane(g_top_faces_root);
		Hide(g_top_faces[i]);
		SetScale(g_top_faces[i], 0.19, 0.19, 0.19); // a little smaller than the side
		SetPos(g_top_faces[i], 0.25 * (i - 1.0), 0.0, 0.101, 0);

		SetColor(g_top_faces[i], g_top_colors[g_top_item][0], g_top_colors[g_top_item][1],
				g_top_colors[g_top_item][2], 1.0);
	}
}

/* @line 1407 */
create_sub_cubes(parent)
{
	new i;
	new url[64];

	get_tag_attr("IMG", "sub_cube1", "src", url, 64);
	load_texture(g_games_texture, url);

	get_tag_attr("IMG", "sub_cube2", "src", url, 64);
	load_texture(g_library_texture, url);




	new x, y, z;
	i = 0;
	g_sub_cubes_root = CreateNull(parent); // three by three by three
	for(z = 0; z < 3; z++) {
		for(y = 0; y < 3; y++) {
			for(x = 0; x < 3; x++) {
				g_sub_cubes[i] = CreatePrim(g_sub_cubes_root);
				Hide(g_sub_cubes[i]);
				SetOptionI(g_sub_cubes[i], TAG("TYPE"), PRIM_CUBE);
				SetScale(g_sub_cubes[i], 0.12, 0.12, 0.12);
				SetPos(g_sub_cubes[i], 0.15 * (x - 1.0), 0.15 * (y - 1.0), 0.15 * (z - 1.0), 0);
				SetTexture(g_sub_cubes[i], g_games_texture, 0);
				i++;
			}
		}
	}
	// Only on the front
	g_sub_faces_root = CreateNull(parent);
	i = 0;
	for(y = 0; y < 3; y++) {
		for(x = 0; x < 3; x++) {
			g_sub_faces[i] = CreatePlane(g_sub_faces_root);
			Hide(g_sub_faces[i]);
			SetScale(g_sub_faces[i], 0.112, 0.112, 0.112);
			SetPos(g_sub_faces[i], 0.15 * (x - 1.0), 0.15 * (y - 1.0), 0.211, 0);

			SetColor(g_sub_faces[i], g_colors[0][0], g_colors[0][1], g_colors[0][2], 1.0);



			i++;
		}
	}
}

/* @line 1456 */
create_names()
{
	new url[64];
	new path[64]; // not used
	new texture;

	get_tag_attr("IMG", "title", "src", url, 64);
	load_texture(texture, url);
	// The title of the top menu
	g_title = CreatePlane(Disp2D(0));

	SetLocalScale(g_title, 282.0, 20.0, 1.0);
	SetPos(g_title, 170.0, 78.0, 0.0, 0);
	SetTexture(g_title, texture, 0);
	SetColor(g_title, 1.0, 1.0, 1.0, 1.0);
	// Above the page, a line and a band of the item's color
	g_top_line = CreatePlane(Disp2D(0));
	Hide(g_top_line);
	SetLocalScale(g_top_line, 640.0, 1.0, 1.0);
	SetPos(g_top_line, 320.0, 61.0, 0.0, 0);
	SetColor(g_top_line, 1.0, 1.0, 1.0, 1.0);

	g_top_band = CreatePlane(Disp2D(0));
	Hide(g_top_band);
	SetLocalScale(g_top_band, 640.0, 4.0, 1.0);
	SetPos(g_top_band, 320.0, 64.0, 0.1, 0);
	// And below it
	g_bottom_line = CreatePlane(Disp2D(0));
	Hide(g_bottom_line);
	SetLocalScale(g_bottom_line, 640.0, 1.0, 1.0);
	SetPos(g_bottom_line, 320.0, 387.0, 0.0, 0);
	SetColor(g_bottom_line, 1.0, 1.0, 1.0, 1.0);

	g_bottom_band = CreatePlane(Disp2D(0));
	Hide(g_bottom_band);
	SetLocalScale(g_bottom_band, 640.0, 4.0, 1.0);
	SetPos(g_bottom_band, 320.0, 384.0, 0.1, 0);

	new i;
	for(i = 0; i < NAME_MAX; i++) {
		g_places[i] = CreateNull(Disp2D(0));
		if(0 == i) {
			SetPos(g_places[i], 0.0, 0.0, 0.0, 0);
		} else if(i == 1) {
			SetPos(g_places[i], 20.0, 84.0, 0.0, 0);
		} else {
			SetPos(g_places[i], 460.0, 84.0, 0.0, 0);
		}

		g_place_names[i] = CreateLabel(g_places[i]);
		Hide(g_place_names[i]);
		SetPos(g_place_names[i], 15.0, 0.0, 0.0, 0);
		SetColor(g_place_names[i], 0.0, 0.0, 0.0, 1.0);
		g_place_marks[i] = CreatePlane(g_places[i]); // the mark before the name
		Hide(g_place_marks[i]);
		SetPos(g_place_marks[i], 5.0, 0.0, 0.0, 0);
		SetLocalScale(g_place_marks[i], 10.0, 16.0, 1.0);

		SetOptionI(g_place_names[i], TAG("HALN"), ALIGN_LEFT);
		SetOptionI(g_place_names[i], TAG("VALN"), ALIGN_CENTER);
	}






	g_item_logo = CreatePlane(Disp2D(0));

	Hide(g_item_logo);
}

/* @line 1528 */
create_list()
{
	new url[64];
	new path[64]; // not used
	new i;

	get_tag_attr("IMG", "game_arrow", "src", url, 64);
	load_texture(g_list_arrow_texture, url);
	// On the sides of the one in the middle
	g_list_arrows[0] = CreatePlane(Disp2D(0));
	Hide(g_list_arrows[0]);
	SetLocalScale(g_list_arrows[0], 24.0, 24.0, 1.0);
	SetPos(g_list_arrows[0], 236.0, 200.0, 0.1, 0);
	SetTexture(g_list_arrows[0], g_list_arrow_texture, 0);
	SetRot(g_list_arrows[0], 0.0, 0.0, g_pi, 0, 0);

	g_list_arrows[1] = CreatePlane(Disp2D(0));
	Hide(g_list_arrows[1]);
	SetLocalScale(g_list_arrows[1], 24.0, 24.0, 1.0);
	SetPos(g_list_arrows[1], 404.0, 200.0, 0.1, 0);
	SetTexture(g_list_arrows[1], g_list_arrow_texture, 0);
	// The title
	for(i = 0; i < TITLE_MAX; i++) {
		g_list_titles[i] = CreateLabel(Disp2D(0));
		Hide(g_list_titles[i]);
		SetOptionI(g_list_titles[i], TAG("HALN"), ALIGN_CENTER);
		SetOptionI(g_list_titles[i], TAG("VALN"), ALIGN_CENTER);

		SetColor(g_list_titles[i], 0.0, 0.0, 0.0, 1.0);
		if(0 == i) {
			SetOptionI(g_list_titles[i], TAG("FSIZ"), 20);
			SetPos(g_list_titles[i], 320.0, 288.0, 0.0, 0);
		} else if(i == 1) {
			SetOptionI(g_list_titles[i], TAG("FSIZ"), 14);
			SetPos(g_list_titles[i], 320.0, 310.0, 0.0, 0);
		} else {
			SetOptionI(g_list_titles[i], TAG("FSIZ"), 14);
			SetPos(g_list_titles[i], 320.0, 327.0, 0.0, 0);
		}
	}
	// Small, under the title
	for(i = 0; i < COPYRIGHT_MAX; i++) {
		g_list_copyright[i] = CreateLabel(Disp2D(0));
		Hide(g_list_copyright[i]);
		SetOptionI(g_list_copyright[i], TAG("FSIZ"), 10);
		SetOptionI(g_list_copyright[i], TAG("HALN"), ALIGN_CENTER);
		SetOptionI(g_list_copyright[i], TAG("VALN"), ALIGN_CENTER);

		SetColor(g_list_copyright[i], 0.0, 0.0, 0.0, 1.0);
		SetPos(g_list_copyright[i], 320.0, 344.0 + 11.0 * i, 0.0, 0);
	}
	// One is always out of the screen
	for(i = 0; i < PICTURE_MAX; i++) {
		g_picture_order[i] = i;
		g_pictures[i] = CreatePlane(Disp2D(0));
		Hide(g_pictures[i]);
		g_picture_textures[i] = 0;
	}
}

/* @line 1588 */
show_item_logo(slide, Float:r, Float:g, Float:b, id[])
{
	new Float:x, Float:y, Float:z;











































	new texture;
	new url[64];
	new width;
	new height;

	get_tag_attr("IMG", id, "src", url, 64);
	load_texture(texture, url);
	width = imgTexOrgWidth(); // as large as it is
	height = imgTexOrgHeight();
	SetTexture(g_item_logo, texture, 0);
	SetScale(g_item_logo, float(width), float(height), 1.0);
	SetPos(g_item_logo, 140.0 + width / 2, 240.0, 0.0, 0);
	imgReleaseTex(texture);

	if(slide)
	{
		// Down on the left
		x = 4.0 + width / 2;
		y = 380.0 - height / 2.0;
		z = -1.0;
	} else {
		x = 320.0; // in the middle of the page
		y = 220.0;
		z = -1.0;
	}

	SetColor(g_item_logo, r, g, b, 0.0);
	Show(g_item_logo);


	SetOptionI(g_item_logo, TAG("ZSRT"), ZSORT_BACKGROUND);
	if(slide) {
		SetPos(g_item_logo, 400 + x, y, z, 0); // it comes from the right
		AnimColor(g_item_logo, r, g, b, 0.6, 300.0, 0.0, ANIM_FUNC_ANGULER);
		AnimMoveLine(g_item_logo, x, y, z, 300.0, 0.0, ANIM_FUNC_ANGULER);
	} else {
		SetPos(g_item_logo, x, y, z, 0);
		SetColor(g_item_logo, r, g, b, 0.6);
	}
}

// place: NAME_*
/* @line 1675 */
show_name(place, Float:r, Float:g, Float:b, text[])
{
	new size;
	new width;
	new Float:text_r, Float:text_g, Float:text_b;






	// Always black
	text_r = text_g = text_b = 0.0;


	SetColor(g_place_names[place], text_r, text_g, text_b, 0.0);
	Show(g_place_names[place]);
	Hide(g_place_marks[place]);

	SetColor(g_place_marks[place], r, g, b, 1.0);
	// The largest
	size = 16;
	SetOptionI(g_place_names[place], TAG("FSIZ"), size);
	SetOptionS(g_place_names[place], TAG("UTF8"), text);

	if(NAME_FOCUS == place && STATUS_TOP != APP_STATUS) {
		width = 160;
	} else if(NAME_RIGHT == place) {
		width = 160;
	} else {
		width = 200;
	}

	new rect[5]; // smaller until it fits
	for(; size > 8; ) {
		GetOptionP(g_place_names[place], TAG("RECT"), rect, 5);
		if(0 == rect[0]) { // not laid out yet
			wait_ms(20);
		}
		else if(rect[3] > width * 64) { // in 1/64 of a pixel
			size--;
			SetOptionI(g_place_names[place], TAG("FSIZ"), size);
		} else {
			break;
		}
	}


	if(NAME_FOCUS != place) {
		SetColor(g_top_band, r, g, b, 1.0); // not the focus: the bands take its color
		SetColor(g_bottom_band, r, g, b, 1.0);
		Show(g_top_band);
		Show(g_bottom_band);
		Show(g_top_line);
		Show(g_bottom_line);
		SetColor(g_place_names[place], text_r, text_g, text_b, 1.0);
		Show(g_place_marks[place]);
	} else {
		new Float:x, Float:y, Float:z; // in the menu: it slides in
		GetPos(g_places[place], x, y, z, 0);
		SetPos(g_place_names[place], 45.0 + x, y, z, 0);
		SetPos(g_place_marks[place], 5.0 + x, y - 10.0, z, 0);
		SetColor(g_place_marks[place], r, g, b, 0.0);

		Show(g_place_marks[place]);
		AnimColor(g_place_marks[place], r, g, b, 1.0, 250.0, 0.0, ANIM_FUNC_ANGULER);
		AnimMoveLine(g_place_marks[place], x, y, z, 250.0, 0.0, ANIM_FUNC_ANGULER);
		AnimColor(g_place_names[place], text_r, text_g, text_b, 1.0, 250.0, 0.0, ANIM_FUNC_ANGULER);
		AnimMoveLine(g_place_names[place], 15.0 + x, y, z, 250.0, 0.0, ANIM_FUNC_ANGULER);
	}
}

/* @line 1747 */
create_map()
{
	new x, y;
	new url[64];
	new path[64]; // not used

	get_tag_attr("IMG", "focus_bg", "src", url, 64);
	load_texture(g_cell_texture, url);

	get_tag_attr("IMG", "focus_arrow", "src", url, 64);
	load_texture(g_map_arrow_texture, url);

	get_tag_attr("IMG", "focus_target", "src", url, 64);
	load_texture(g_target_texture, url);
	// Above, on the left
	g_map = CreateNull(Disp2D(0));
	SetScale(g_map, 80.0, 80.0, 1.0);

	g_map_target = CreatePlane(g_map);
	SetScale(g_map_target, 0.2, 0.2, 1.0);
	SetTexture(g_map_target, g_target_texture, 0);
	SetColor(g_map_target, 1.0, 1.0, 1.0, 0.5);

	// Two rows of three: x is the row, y the column
	for(x = 0; x < 2; x++) {
		for(y = 0; y < 3; y++) {
			g_map_cells[x * 3 + y] = CreatePlane(g_map);
			SetScale(g_map_cells[x * 3 + y], 0.2, 0.2, 1.0);
			SetPos(g_map_cells[x * 3 + y], 0.2 * (y + 1), 0.2 * (x + 1), 0.0, 0);
			SetTexture(g_map_cells[x * 3 + y], g_cell_texture, 0);
		}
	}


	for(x = 0; x < ARROW_MAX; x++) {
		g_map_arrows[x] = CreatePlane(g_map);
		SetScale(g_map_arrows[x], 0.2, 0.2, 1.0);
		SetTexture(g_map_arrows[x], g_map_arrow_texture, 0);
		SetRot(g_map_arrows[x], 0.0, 0.0, g_pi * (3 - x) / 2.0, 0, 0); // one on each side
	}
}

// With a square for each item
/* @line 1789 */
show_map(count)
{
	new i;

	// NOTE: bug: x and y are swapped, until move_map_target
	SetColor(g_map_target, 0.0, 0.0, 0.0, 0.0);
	SetPos(g_map_target, 0.2 * (g_map_item / 3 + 1), 0.2 * (g_map_item % 3 + 1), 0.1, 0);

	// One for each item
	for(i = 0; i < count; i++) {
		SetColor(g_map_cells[i], 1.0, 1.0, 1.0, 0.0);
		Show(g_map_cells[i]);


		AnimColor(g_map_cells[i], 1.0, 1.0, 1.0, 1.0, 250.0, 0.0, ANIM_FUNC_ANGULER);
	}
	for(i = count; i < CELL_MAX; i++) {
		Hide(g_map_cells[i]);
	}

	for(i = 0; i < ARROW_MAX; i++) {
		SetColor(g_map_arrows[i], 1.0, 1.0, 1.0, 0.0);
	}

	// Up and down only with two rows
	Show(g_map_arrows[0]);
	Show(g_map_arrows[2]);
	if(count <= 3) {
		Hide(g_map_arrows[1]);
		Hide(g_map_arrows[3]);
	} else {
		Show(g_map_arrows[1]);
		Show(g_map_arrows[3]);
	}

	new Float:height, Float:x, Float:y; // one row or two
	if(count <= 3) {
		height = 0.4;
		SetPos(g_map, 40.0, 94.0, 0.0, 0);
		SetPos(g_places[NAME_FOCUS], 20.0, 72.0, 0.0, 0);
	} else {
		height = 0.6;
		SetPos(g_map, 40.0, 104.0, 0.0, 0);
		SetPos(g_places[NAME_FOCUS], 20.0, 92.0, 0.0, 0);
	}


	for(i = 0; i < ARROW_MAX; i++) {
		AnimColor(g_map_arrows[i], 1.0, 1.0, 1.0, 1.0, 250.0, 0.0, ANIM_FUNC_ANGULER);
		// They come from outside
		x = 0.4 * abs(i - 2);
		y = (2 - abs((i + 1) % 4 - 2)) * height / 2.0;
		SetPos(g_map_arrows[i], x + 3.0 * (x - 0.4), y + 3.0 * (y - height / 2.0), 0.0, 0);
		AnimMoveLine(g_map_arrows[i], x, y, 0.0, 250.0, 0.0, ANIM_FUNC_ANGULER);
	}

	SetPos(g_map_target, 0.2 * (g_map_item / 3 + 1), 0.2 * (g_map_item % 3 + 1), 0.1, 0); // NOTE: bug: as above
}

/* @line 1848 */
move_map_target(item)
{
	g_map_item = item;
	Show(g_map_target);
	AnimMoveLine(g_map_target, 0.2 * (g_map_item % 3 + 1), 0.2 * (g_map_item / 3 + 1), 0.1, 250.0, 0.0,
			ANIM_FUNC_LINEAR);
}

/* @line 1856 */
hide_menus()
{
	new i;

	Hide(g_top_band);
	Hide(g_bottom_band);
	Hide(g_top_line);
	Hide(g_bottom_line);
	// The squares, and all the names
	hide_map();

	for(i = 0; i < NAME_MAX; i++) {
		Hide(g_place_names[i]);
		Hide(g_place_marks[i]);
	}
	Hide(g_item_logo);
	Hide(g_title);
}

/* @line 1875 */
hide_map()
{
	new i;

	Hide(g_map_target);
	for(i = 0; i < CELL_MAX; i++) {
		Hide(g_map_cells[i]);
	}
	for(i = 0; i < ARROW_MAX; i++) {
		Hide(g_map_arrows[i]);
	}
}

/* @line 1888 */
open_text_page(arg[])
{
	Show(g_page_logo);
	Hide(g_logo);

	if(APP_STATUS == STATUS_TOP_TEXT) {
		Hide(g_place_names[NAME_FOCUS]); // from the three cubes
		Hide(g_place_marks[NAME_FOCUS]);
		hide_map();
		show_top_cubes(0);

		Hide(g_title);
		show_name(NAME_RIGHT, g_top_colors[g_top_item][0], g_top_colors[g_top_item][1],
				g_top_colors[g_top_item][2], g_top_names[g_top_item]);
	}
	else {
		// From the nine cubes
		Hide(g_place_names[NAME_FOCUS]);
		Hide(g_place_marks[NAME_FOCUS]);
		Hide(g_place_names[NAME_LEFT]);
		Hide(g_place_marks[NAME_LEFT]);
		Hide(g_item_logo);
		hide_map();
		leave_sub_cubes();
		show_page_names(0);
	}
	// Its script reads the keys from the messages
	g_page = CreateNull(Disp2D(0));
	AttachScript(g_page, _, "text_page1", arg);
}

/* @line 1920 */
close_text_page()
{
	Show(g_logo);
	Hide(g_page_logo);

	Destroy(g_page);
	g_page = 0;
	// The name over the page
	Hide(g_place_marks[NAME_RIGHT]);
	Hide(g_place_names[NAME_RIGHT]);

	AnimColor(g_bg, 1.0, 1.0, 1.0, 1.0, 200.0, 0.0, ANIM_FUNC_SLOWER);
	if(STATUS_TOP == APP_STATUS) {
		Hide(g_top_band); // back to the three cubes
		Hide(g_bottom_band);
		Hide(g_top_line);
		Hide(g_bottom_line);

		Show(g_title);
		show_top_cubes(1);
		show_map(3);
		move_map_target(g_top_item);
		show_name(NAME_FOCUS, g_top_colors[g_top_item][0], g_top_colors[g_top_item][1],
				g_top_colors[g_top_item][2], g_top_names[g_top_item]);
	}
	else {
		// Back to the nine cubes
		Hide(g_place_marks[NAME_LEFT]);
		Hide(g_place_names[NAME_LEFT]);
		reopen_sub_cubes();
	}

	SetSystemParam(SYS_PADHELP, PADHELP_CIRCLE | PADHELP_CROSS);
}

/* @line 1955 */
open_game_page()
{
	new arg[64];

	hide_list(0);
	// The elements are counted from 2
	sprintf(arg, "key=%s;no=%d", g_list_key, g_list_item + 2);
	g_page = CreateNull(Disp2D(0));

	AttachScript(g_page, _, "text_page2", arg);
}

/* @line 1967 */
close_game_page()
{
	Destroy(g_page);
	g_page = 0;
	// The list was only hidden
	open_list(0);
	SetSystemParam(SYS_PADHELP, PADHELP_CIRCLE | PADHELP_CROSS);
}

/* @line 1976 */
play_opening()
{
	new obj;

	obj = CreateNull(Disp2D(0));
	AttachScript(obj, _, "opening");
	// Until it ends
	while(SCRIPT_FINISHED != ScriptState(obj)) {
		wait_ms(20);
	}

	Destroy(obj);
	obj = 0;
}

/* @line 1994 */
show_cover()
{
	g_cover = CreatePlane(Disp2D(0));
	SetColor(g_cover, 0.0, 0.0, 0.0, 0.0);
	SetScale(g_cover, 640.0, 448.0, 1.0);
	SetPos(g_cover, 320.0, 224.0, 0.0, 0);
	SetOptionI(g_cover, TAG("ZSRT"), ZSORT_OVERLAY); // over everything
	AnimColor(g_cover, 0.0, 0.0, 0.0, 1.0, 500.0, 0.0, ANIM_FUNC_LINEAR);
}

/* @line 2007 */
remove_cover()
{
	if(0 != g_cover)
	{

		AnimColor(g_cover, 0.0, 0.0, 0.0, 0.0, 500.0, 0.0, ANIM_FUNC_LINEAR);

		while(ANIM_DONE != AnimGetState(g_cover, ANIM_COLOR))
		{
			wait_ms(20);
		}


		Destroy(g_cover);
		g_cover = 0;
	}
}

// Tried up to three times, then the texture of the grid; gives height / width
/* @line 2025 */
Float:load_texture(&texture, url[])
{
	if(0 == strlen(url)) {
		return 1.0;
	}
	new path[64];
	sprintf(path, url); // NOTE: bug: url is the format: the copy ends at a %
	new tries;

	while(0 == texture)
	{
		if(tries == 3) {
			break;
		}

		imgDecStart(path, 0, 0, -1, 100, 0);


		new status = imgDecSync(); // one image at a time

		while(IMG_BUSY == status)
		{
			status = imgDecSync();
			sleep;
		}

		texture = imgTexID();
		tries++;
	}

	new Float:aspect;
	if(tries == 3) // NOTE: bug: the third try is lost even when it works
	{
		texture = 0; // redundant as written
		texture = imgGetResource(RES_GRID); // not found
		aspect = 1.0;
	}
	else {
		imgKeepTex(texture); // else the next image takes its place
		aspect = 1.0 * imgTexOrgHeight();
		aspect = aspect / imgTexOrgWidth();
	}
	return aspect;
}
