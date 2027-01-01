// 2004-07/schedule/schedule.bnx: Small 2.1.0, sc -d1 -t0 -\ -C+ -P+ -;+ KIT=8
// The titles already out and the ones to come: two lists, with the current row open

#include <bn>

#define EXHEAP_SIZE 1024
#include "page.inc"
#include "exheap.inc"

const STATE_LIST = 0;
const STATE_LOADING = 1; // the picture, while the page goes
const STATE_PICTURE = 2; // over the page
const STATE_CLOSING = 3; // the picture goes

const SHOWN_NOW = 0;
const SHOWN_SOON = 1;

const ARROW_UP = 0;
const ARROW_DOWN = 1;
const ARROW_LEFT = 2;
const ARROW_RIGHT = 3;
const ARROW_MAX = 4;

const FADE_OFF = 0;
const FADE_ON = 1; // appears, and blinks
const FADE_OUT = 2;

// An image of the page
const IMAGE_TEXTURE = 0;
const IMAGE_WIDTH = 1;
const IMAGE_HEIGHT = 2;
const IMAGE_MAX = 3;

// A list
const CONTENT_TAB_X = 0;
const CONTENT_TAB_Y = 1;
const CONTENT_LABEL_X = 2;
const CONTENT_LABEL_Y = 3;
const CONTENT_LABEL = 4; // its object
const CONTENT_CURSOR = 5; // the title that is open
const CONTENT_TOP = 6; // the first one that is seen
const CONTENT_OUT_X = 7; // where the list waits
const CONTENT_ARROW = 8; // ARROW_*, -1 for none
const CONTENT_COUNT = 9;
const CONTENT_ITEMS = 10; // on the external heap
const CONTENT_MAX = 11;

// A title of a list
const ITEM_OLD_POS = 0; // an animation goes from here
const ITEM_NEW_POS = 2; // to here
const ITEM_OLD_SIZE = 4;
const ITEM_NEW_SIZE = 6;
const ITEM_OLD_WINDOW = 8; // size of the window
const ITEM_NEW_WINDOW = 10;
const ITEM_OLD_ALPHA = 12;
const ITEM_NEW_ALPHA = 13;
const ITEM_OLD_TEXT_ALPHA = 14;
const ITEM_NEW_TEXT_ALPHA = 15;
const ITEM_PLATE = 16;
const ITEM_WINDOW = 17; // child of the plate
const ITEM_TITLE = 18;
const ITEM_TEXT = 19;
const ITEM_LOGO_COUNT = 20;
const ITEM_LOGOS = 21;
const ITEM_IMAGE = 22; // path of the picture
const ITEM_MAX = 23;

// A logo
const LOGO_NAME = 0;
const LOGO_TEXTURE = 1;
const LOGO_WIDTH = 2;
const LOGO_HEIGHT = 3;
const LOGO_MAX = 4;

new g_tag_bg[] = "bg";
new g_tag_bgm[] = "bgm";
new g_tag_se[] = "se";
new g_tag_images[] = "images";
new g_tag_logo[] = "logo";
new g_tag_option[] = "option";
new g_tag_now[] = "now";
new g_tag_soon[] = "soon";
new g_comma[] = ",";
new g_bgm_done = 1; // playing, failed or not there
new g_se_ready;
new g_se_move[2]; // number and volume
new g_se_decide[2];
new g_se_cancel[2];
new g_se_leave[2]; // not played

// The images, IMAGE_MAX cells each
new g_tab[IMAGE_MAX];
new g_now_label[IMAGE_MAX];
new g_soon_label[IMAGE_MAX];
new g_plate[IMAGE_MAX]; // with the title
new g_window[IMAGE_MAX]; // with the text, under it
new g_arrows[ARROW_MAX][IMAGE_MAX];
new g_arrow_names[ARROW_MAX][1] = {"u", "d", "l", "r"};
new Float:g_arrow_pos[ARROW_MAX][2];
new g_logo_count;
new g_logos; // on the external heap
new g_now[CONTENT_MAX]; // the titles already out
new g_soon[CONTENT_MAX]; // the ones to come
new g_state;
new g_shown; // SHOWN_*
new g_row_count = 4; // titles that are seen
new g_picture; // of a title, over everything
new g_tab_plane;
new Float:g_tab_old_pos[2];
new Float:g_tab_new_pos[2];
new g_panel; // behind the list

// The arrow at the side, to the other list
new g_side_state;
new g_side_next = -1; // the arrow that takes its place
new g_side_arrow;
new Float:g_side_old_alpha; // always 0
new Float:g_side_new_alpha;

// The arrows above and below the list
new g_up_state;
new g_down_state;
new g_up_arrow;
new g_down_arrow;
new Float:g_up_old_alpha; // always 0
new Float:g_up_new_alpha;
new Float:g_down_old_alpha; // always 0
new Float:g_down_new_alpha;
new Float:g_menu_x = 55.0;
new Float:g_menu_y = 122.0;
new Float:g_menu_space = 6.0;
new Float:g_title_x; // in the plate
new Float:g_title_y;
new g_title_size = 15;
new Float:g_text_x; // in the window
new Float:g_text_y;
new g_text_size = 15;
new Float:g_title_color[4] = {0.9, 0.9, 0.9, 1.0};
new Float:g_text_color[4] = {0.1, 0.1, 0.1, 1.0};
new Float:g_panel_color[4] = {1.0, 1.0, 1.0, 1.0};
new Float:g_logo_x; // the right side of the first one
new Float:g_logo_y;
new Float:g_logo_space;
new Float:g_anim_time = 200.0; // in ms
new Float:g_arrow_time = 200.0;

// The cell with the path of the picture
/* @line 183 */
get_cursor_image(content[])
{
	new item[ITEM_MAX];

	return content[CONTENT_ITEMS] + content[CONTENT_CURSOR] * sizeof item + ITEM_IMAGE;
}

/* @line 191 */
main()
{
	exheap_init();


	SetPos(Camera(0), 0.0, 0.0, 300.0, 0);
	LookAt(Camera(0), Scene(0), 0.0, 0.0, 0.0, 0, 0.0, 0.0, 0.0);


	read_page();


	create_objects();


	show_page();

	for(;;)
	{
		// The music that loads
		if(!g_bgm_done) {
			new status = soundBgmLoadSync();
			if(0 != status) {
				g_bgm_done = 1;

				if(status == 1) {
					printf("play bgm\n");
					soundBgmSeek(0);
					soundBgmPlay();
				}
			}
		}
		// The pad
		new pressed;
		PadState(_, pressed, _, _, -1);
		if(STATE_LIST == g_state)
		{

			if(pressed & PAD_LEFT && g_shown == SHOWN_SOON) {
				g_shown = SHOWN_NOW;
				change_content();
				if(g_se_ready) {
					soundSePlay(g_se_move[0], g_se_move[1]);
				}
			}
			if(pressed & PAD_RIGHT && SHOWN_NOW == g_shown) {
				g_shown = SHOWN_SOON;
				change_content();
				if(g_se_ready) {
					soundSePlay(g_se_move[0], g_se_move[1]);
				}
			}
			if(pressed & PAD_CROSS) {
				if(g_se_ready) {
					soundSePlay(g_se_cancel[0], g_se_cancel[1]);
				}
				hisJump(-1); // back to the first page
			}
			// Another title
			new step;
			if(pressed & PAD_UP) {
				step = step - 1;
				if(g_se_ready) {
					soundSePlay(g_se_move[0], g_se_move[1]);
				}
			}
			if(pressed & PAD_DOWN) {
				step = step + 1;
				if(g_se_ready) {
					soundSePlay(g_se_move[0], g_se_move[1]);
				}
			}
			if(0 != step) {
				if(SHOWN_NOW == g_shown) {
					if(move_cursor(g_now, step)) {
						set_pad_help(g_now);
						set_scroll_arrows(g_now);
						layout_contents();
					}
				} else if(g_shown == SHOWN_SOON) {
					if(move_cursor(g_soon, step)) {
						set_pad_help(g_soon);
						set_scroll_arrows(g_soon);
						layout_contents();
					}
				}
			}
			// The picture of the title
			if(pressed & PAD_CIRCLE) {
				new path_ptr;
				if(SHOWN_NOW == g_shown) {
					path_ptr = exheap_get(get_cursor_image(g_now), 0);
				}
				else if(g_shown == SHOWN_SOON) {
					path_ptr = exheap_get(get_cursor_image(g_soon), 0);
				}

				if(0 != path_ptr) { // it has a picture
					if(g_se_ready) {
						soundSePlay(g_se_decide[0], g_se_decide[1]);
					}

					new path[64];
					exheap_read_string(path, path_ptr, 64);
					printf("load image: %s\n", path);
					imgDecStart(path, 0, 0, -1, 100, 0);
					// All of the page goes
					hide_page();
					g_state = STATE_LOADING;
				}
			}

			update_tab();
			update_side_arrow();
			update_scroll_arrows();
			update_items(g_now);
			update_items(g_soon);
		} else if(g_state == STATE_LOADING)
		{
			if(FADE_OFF == g_side_state && FADE_OFF == g_up_state && FADE_OFF == g_down_state) // the arrows have gone
			{


				if(imgDecSync() == IMG_DONE) { // NOTE: bug: if it has failed this waits forever
					printf("image loaded\n");
					SetTexture(g_picture, imgTexID(), 0, -1);
					SetSystemParam(SYS_PADHELP, PADHELP_CROSS);
					Show(g_picture);
					AnimColor(g_picture, 1.0, 1.0, 1.0, 1.0, g_anim_time, 0.0, ANIM_FUNC_LINEAR);

					g_state = STATE_PICTURE;
				}
			}
			update_tab();
			update_side_arrow();
			update_scroll_arrows();
			update_items(g_now);
			update_items(g_soon);
		} else if(g_state == STATE_PICTURE)
		{

			if(pressed & PAD_CROSS) {
				AnimColor(g_picture, 1.0, 1.0, 1.0, 0.0, g_anim_time, 0.0, ANIM_FUNC_LINEAR);

				g_state = STATE_CLOSING;

				if(g_se_ready) {
					soundSePlay(g_se_cancel[0], g_se_cancel[1]);
				}
			}
		} else if(g_state == STATE_CLOSING)
		{
			if(ANIM_DONE == AnimGetState(g_picture, ANIM_COLOR))
			{

				Hide(g_picture);
				SetTexture(g_picture, 0, 0, -1); // frees it

				if(SHOWN_NOW == g_shown) {
					set_pad_help(g_now);
					set_scroll_arrows(g_now);
				} else if(g_shown == SHOWN_SOON) {
					set_pad_help(g_soon);
					set_scroll_arrows(g_soon);
				}
				show_page();

				g_state = STATE_LIST;
			}
		}


		sleep;
	}
}

/* @line 371 */
show_page()
{
	AnimColor(g_panel, g_panel_color[0], g_panel_color[1], g_panel_color[2], g_panel_color[3], g_anim_time, 0.0,
			ANIM_FUNC_LINEAR);

	AnimColor(g_tab_plane, 1.0, 1.0, 1.0, 1.0, g_anim_time, 0.0, ANIM_FUNC_LINEAR);
	show_label(g_now);
	show_label(g_soon);

	change_content();
}

/* @line 381 */
show_label(content[]) {
	AnimColor(content[CONTENT_LABEL], 1.0, 1.0, 1.0, 1.0, g_anim_time, 0.0, ANIM_FUNC_LINEAR);
}

/* @line 391 */
hide_page()
{
	AnimColor(g_panel, g_panel_color[0], g_panel_color[1], g_panel_color[2], 0.0, g_anim_time, 0.0, ANIM_FUNC_LINEAR);


	AnimColor(g_tab_plane, 1.0, 1.0, 1.0, 0.0, g_anim_time, 0.0, ANIM_FUNC_LINEAR);
	hide_content(g_now);
	hide_content(g_soon);

	hide_side_arrow(-1);
	hide_scroll_arrows();
}

/* @line 402 */
hide_content(content[]) {
	AnimColor(content[CONTENT_LABEL], 1.0, 1.0, 1.0, 0.0, g_anim_time, 0.0, ANIM_FUNC_LINEAR);

	new record[ITEM_MAX];
	new count = content[CONTENT_COUNT];
	new item = content[CONTENT_ITEMS];
	for(new i; i < count; i++) {
		exheap_set(0, item + ITEM_NEW_ALPHA, 0);
		AnimTimerManager(exheap_get(item, ITEM_PLATE), g_anim_time, 0.0, ANIM_FUNC_LINEAR);

		item = item + sizeof record;
	}
}

// The tab moves onto the other label
/* @line 422 */
update_tab()
{
	new Float:pos[2];
	if(ANIM_DONE != AnimGetState(g_tab_plane, ANIM_TIMER)) {
		new Float:t = AnimGetCurrTime(g_tab_plane, ANIM_TIMER);
		new Float:rest = 1.0 - t;

		for(new i; i < 2; i++) {
			pos[i] = rest * g_tab_old_pos[i] + t * g_tab_new_pos[i];
		}
	} else {
		for(new i; i < 2; i++) {
			pos[i] = g_tab_old_pos[i] = g_tab_new_pos[i];
		}
	}
	SetPos(g_tab_plane, pos[0], pos[1], 0.0, 0);
}

/* @line 438 */
update_side_arrow() {
	if(FADE_OFF != g_side_state) {
		new moving;

		if(ANIM_DONE != AnimGetState(g_side_arrow, ANIM_TIMER)) {
			moving = 1;

			new Float:t = AnimGetCurrTime(g_side_arrow, ANIM_TIMER);
			new Float:rest = 1.0 - t;

			new Float:alpha = rest * g_side_old_alpha + t * g_side_new_alpha;

			SetColor(g_side_arrow, 1.0, 1.0, 1.0, alpha);
		}
		else if(g_side_state) { // it blinks
			AnimTimerManager(g_side_arrow, g_arrow_time, 0.0, ANIM_FUNC_LINEAR);
		}

		if(!moving && g_side_state == FADE_OUT) {
			g_side_state = FADE_OFF;
			if(g_side_next >= 0 && g_side_next < ARROW_MAX)
			{

				show_side_arrow(g_side_next);
			}
		}
	}
}

/* @line 467 */
update_scroll_arrows()
{
	if(FADE_OFF != g_up_state) {
		if(ANIM_DONE != AnimGetState(g_up_arrow, ANIM_TIMER)) {
			new Float:t = AnimGetCurrTime(g_up_arrow, ANIM_TIMER);
			new Float:rest = 1.0 - t;

			new Float:alpha = rest * g_up_old_alpha + t * g_up_new_alpha;

			SetColor(g_up_arrow, 1.0, 1.0, 1.0, alpha);
		} else {
			switch(g_up_state) {
				case FADE_ON:
					AnimTimerManager(g_up_arrow, g_arrow_time, 0.0, ANIM_FUNC_LINEAR);
				case FADE_OUT:
					g_up_state = FADE_OFF;
			}

		}
	}
	if(FADE_OFF != g_down_state) {
		if(ANIM_DONE != AnimGetState(g_down_arrow, ANIM_TIMER)) {
			new Float:t = AnimGetCurrTime(g_down_arrow, ANIM_TIMER);
			new Float:rest = 1.0 - t;

			new Float:alpha = rest * g_down_old_alpha + t * g_down_new_alpha;

			SetColor(g_down_arrow, 1.0, 1.0, 1.0, alpha);
		} else {
			switch(g_down_state) {
				case FADE_ON:
					AnimTimerManager(g_down_arrow, g_arrow_time, 0.0, ANIM_FUNC_LINEAR);
				case FADE_OUT:
					g_down_state = FADE_OFF;
			}

		}
	}
}

// The items go to their places, open or close
/* @line 506 */
update_items(content[])
{
	new item = content[CONTENT_ITEMS];
	new record[ITEM_MAX];

	for(new i; i < content[CONTENT_COUNT]; i++) {
		new plate = exheap_get(item, ITEM_PLATE);
		new window = exheap_get(item, ITEM_WINDOW);
		new Float:pos[2], Float:plate_size[2], Float:window_size[2];
		new Float:alpha, Float:text_alpha;
		if(ANIM_DONE != AnimGetState(plate, ANIM_TIMER)) {
			new Float:t = AnimGetCurrTime(plate, ANIM_TIMER);
			new Float:rest = 1.0 - t;
			{
				// Between the old place and the new one
				new Float:old_pos[2], Float:new_pos[2];
				exheap_read(old_pos, item + ITEM_OLD_POS, 2);
				exheap_read(new_pos, item + ITEM_NEW_POS, 2);

				for(new j; j < 2; j++) {
					pos[j] = rest * old_pos[j] + t * new_pos[j];
				}
			}
			{
				new Float:old_size[2], Float:new_size[2];
				exheap_read(old_size, item + ITEM_OLD_SIZE, 2);

				exheap_read(new_size, item + ITEM_NEW_SIZE, 2);


				for(new j; j < 2; j++) {
					plate_size[j] = rest * old_size[j] + t * new_size[j];
				}
			}
			{

				new Float:old_size[2], Float:new_size[2];
				exheap_read(old_size, item + ITEM_OLD_WINDOW, 2);

				exheap_read(new_size, item + ITEM_NEW_WINDOW, 2);


				for(new j; j < 2; j++) {
					window_size[j] = rest * old_size[j] + t * new_size[j];
				}
			}


			alpha = rest * Float:exheap_get(item, ITEM_OLD_ALPHA) + t * Float:exheap_get(item, ITEM_NEW_ALPHA);


			text_alpha = rest * Float:exheap_get(item, ITEM_OLD_TEXT_ALPHA) + t * Float:exheap_get(item, ITEM_NEW_TEXT_ALPHA);
		}
		else
		{
			// It has ended
			exheap_read(pos, item + ITEM_NEW_POS, 2);
			exheap_write(pos, item + ITEM_OLD_POS, 2);

			exheap_read(plate_size, item + ITEM_NEW_SIZE, 2);
			exheap_write(plate_size, item + ITEM_OLD_SIZE, 2);

			exheap_read(window_size, item + ITEM_NEW_WINDOW, 2);
			exheap_write(window_size, item + ITEM_OLD_WINDOW, 2);

			alpha = exheap_get(item, ITEM_NEW_ALPHA);
			exheap_set(alpha, item, ITEM_OLD_ALPHA);

			text_alpha = exheap_get(item, ITEM_NEW_TEXT_ALPHA);

			exheap_set(text_alpha, item, ITEM_OLD_TEXT_ALPHA);
		}

		SetPos(plate, pos[0], pos[1], 1.0, 0);
		SetScale(plate, plate_size[0], plate_size[1], 1.0);
		SetScale(window, window_size[0], window_size[1], 1.0);
		{
			new Float:h;
			// Right under the plate
			GetLocalScale(plate, _, h);
			SetPos(window, 0.0, (window_size[1] * float(g_window[IMAGE_HEIGHT]) + plate_size[1] * h) / 2.0, 1.0, 0);
		}
		{




			new Float:rgb[3];
			GetColor(plate, rgb[0], rgb[1], rgb[2]);
			SetColor(plate, rgb[0], rgb[1], rgb[2], alpha);
		}
		{
			new Float:rgb[3];
			GetColor(window, rgb[0], rgb[1], rgb[2]);
			SetColor(window, rgb[0], rgb[1], rgb[2], alpha);
		}
		{
			new textbox = exheap_get(item, ITEM_TEXT);
			new Float:rgb[3];
			GetColor(textbox, rgb[0], rgb[1], rgb[2]);
			SetColor(textbox, rgb[0], rgb[1], rgb[2], alpha * text_alpha);
		}
		{
			// The logos fade with the text
			new logo_count = exheap_get(item, ITEM_LOGO_COUNT);
			new logo_ptr = exheap_get(item, ITEM_LOGOS);
			for(new j; j < logo_count; j++) {
				new logo = exheap_get(logo_ptr, 0);
				new Float:rgb[3];
				GetColor(logo, rgb[0], rgb[1], rgb[2]);
				SetColor(logo, rgb[0], rgb[1], rgb[2], alpha * text_alpha);

				logo_ptr++;
			}
		}
		{
			// The part of the image that is seen
			new Float:size[2]; // not read
			size[0] = float(g_plate[IMAGE_WIDTH]);
			size[1] = float(g_plate[IMAGE_HEIGHT]);

			new Float:crop[4];
			for(new j; j < 2; j++) {
				crop[j + 2] = plate_size[j];
				crop[j + 0] = 1.0 - crop[j + 2];
			}
			SetOptionP(plate, TAG("CROP"), crop, 4);
		}
		{
			new Float:size[2]; // not read
			size[0] = float(g_window[IMAGE_WIDTH]);
			size[1] = float(g_window[IMAGE_HEIGHT]);

			new Float:crop[4];
			for(new j; j < 2; j++) {
				crop[j + 2] = window_size[j];
				crop[j + 0] = 1.0 - crop[j + 2];
			}
			SetOptionP(window, TAG("CROP"), crop, 4);
		}
		// What can be seen of it
		if(0.0 == alpha || 0.0 == plate_size[0] || 0.0 == plate_size[1])
		{

			hide_item(item);
		} else if(0.0 == window_size[0] || 0.0 == window_size[1])
		{
			show_closed_item(item);
		} else {
			show_item(item);
		}

		item = item + sizeof record;
	}
}

/* @line 663 */
show_item(item)
{
	Show(exheap_get(item, ITEM_PLATE));
	Show(exheap_get(item, ITEM_TITLE));

	Show(exheap_get(item, ITEM_WINDOW));
	Show(exheap_get(item, ITEM_TEXT));
	show_logos(item);
}

/* @line 674 */
hide_item(item)
{
	Hide(exheap_get(item, ITEM_PLATE));
	Hide(exheap_get(item, ITEM_TITLE));

	Hide(exheap_get(item, ITEM_WINDOW));
	Hide(exheap_get(item, ITEM_TEXT));
	hide_logos(item);
}

// Only the plate with the title
/* @line 685 */
show_closed_item(item)
{
	Show(exheap_get(item, ITEM_PLATE));
	Show(exheap_get(item, ITEM_TITLE));

	Hide(exheap_get(item, ITEM_WINDOW));
	Hide(exheap_get(item, ITEM_TEXT));
	hide_logos(item);
}

/* @line 694 */
show_logos(item)
{
	new count = exheap_get(item, ITEM_LOGO_COUNT);
	if(count > 0) {
		new logo = exheap_get(item, ITEM_LOGOS);
		for(new i; i < count; i++) {
			Show(exheap_get(logo, 0));
			logo++;
		}
	}
}

/* @line 705 */
hide_logos(item)
{
	new count = exheap_get(item, ITEM_LOGO_COUNT);
	if(count > 0) {
		new logo = exheap_get(item, ITEM_LOGOS);
		for(new i; i < count; i++) {
			Hide(exheap_get(logo, 0));
			logo++;
		}
	}
}

// 0: there is nothing there
/* @line 716 */
move_cursor(content[], step)
{
	new cursor = content[CONTENT_CURSOR];
	cursor = cursor + step;
	if(cursor < 0 || cursor >= content[CONTENT_COUNT]) { return 0; }
	// Scrolls before the cursor gets to the end
	new row = cursor - content[CONTENT_TOP];
	if(row >= g_row_count - 1 && content[CONTENT_COUNT] > cursor + 1)
	{
		content[CONTENT_TOP] += row - (g_row_count - 1 - 1); // one more title is seen below it
	}
	if(row < 1 && cursor >= 1)
	{
		content[CONTENT_TOP] += row - 1; // and above it
	}
	content[CONTENT_CURSOR] = cursor;
	return 1;
}

/* @line 740 */
read_image_sync(path[])
{
	printf("read_image_sync: %s\n", path);

	imgDecStart(path, 0, 0, -1, 100, 0);

	new status;
	while(IMG_BUSY == (status = imgDecSync())) {
		sleep;
	}

	if(status == IMG_FAILED) {
		printf("failed to read image\n");
		exit 1;
	}
}

/* @line 762 */
read_page()
{
	new root = domRoot();
	new element;

	if(0 != (element = domFindTag(root, g_tag_bg, _, 0))) {
		load_bg(element);
	}

	if(0 != (element = domFindTag(root, g_tag_se, _, 0))) {
		load_se(element);
	}
	{
		// Not if there is music already
		new state[1];
		soundGetInfo(SNDINFO_BGM_STATE, state, 1);
		if(0 == state[0]) { // nothing plays
			if(0 != (element = domFindTag(root, g_tag_bgm, _, 0))) {
				load_bgm(element);
			}
		}
	}

	if(0 != (element = domFindTag(root, g_tag_option, _, 0))) {
		read_option(element);
	}

	if(0 != (element = domFindTag(root, g_tag_images, _, 0))) {
		read_images(element);
	}

	if(0 != (element = domFindTag(root, g_tag_logo, _, 0))) {
		read_logos(element);
	}

	if(0 != (element = domFindTag(root, g_tag_now, _, 0))) {
		read_content(element, g_now);
		dump_content(g_now, "now");
	}

	if(0 != (element = domFindTag(root, g_tag_soon, _, 0))) {
		read_content(element, g_soon);
		dump_content(g_soon, "soon");
	}
}

/* @line 813 */
load_bgm(element)
{
	new bd[64];
	new hd[64];
	new sq[64];

	printf("start loading bgm\n");
	if(domGetData(element, "bd", bd, 64) && domGetData(element, "hd", hd, 64) && domGetData(element, "sq", sq, 64))
	{


		soundBgmLoadStart(bd, hd, sq);
		g_bgm_done = 0;
	}
}

/* @line 833 */
load_se(element)
{
	new bd[64];
	new hd[64];

	printf("load se\n");
	if(domGetData(element, "bd", bd, 64) && domGetData(element, "hd", hd, 64))
	{

		printf("bd=%s, hd=%s\n", bd, hd);

		soundSeLoadStart(bd, hd);
		new status;
		while(0 == (status = soundSeLoadSync()))
		{
			sleep;
		}
		if(status == 1) {
			g_se_ready = 1;

			printf("loaded se\n");
			read_se(element);
		}
	}
}

// Number and volume of each sound
/* @line 858 */
read_se(element)
{
	new value[64];
	if(domGetData(element, "se_move", value, 64)) {
		read_numbers(value, g_se_move, 64);
		printf("SE(move) = %d (v %d)\n", g_se_move, g_se_move[1]);
	}
	if(domGetData(element, "se_decide", value, 64)) {
		read_numbers(value, g_se_decide, 64);
		printf("SE(decide) = %d (v %d)\n", g_se_decide, g_se_decide[1]);
	}
	if(domGetData(element, "se_cancel", value, 64)) {
		read_numbers(value, g_se_cancel, 64);
		printf("SE(cancel) = %d (v %d)\n", g_se_cancel, g_se_cancel[1]);
	}
	if(domGetData(element, "se_leave", value, 64)) {
		read_numbers(value, g_se_leave, 64);
		printf("SE(leave) = %d (v %d)\n", g_se_leave, g_se_leave[1]);
	}
}

/* @line 884 */
read_option(element)
{
	new value[64];


	if(domGetData(element, "menu_pos", value, 64)) {
		new pos[2];
		read_numbers(value, pos, 64);
		g_menu_x = float(pos[0]);
		g_menu_y = float(pos[1]);
	}
	if(domGetData(element, "menu_space", value, 64)) {
		g_menu_space = atof(value);
	}


	if(domGetData(element, "scr_u_pos", value, 64)) {
		new pos[2];
		read_numbers(value, pos, 64);
		g_arrow_pos[ARROW_UP][0] = float(pos[0]);
		g_arrow_pos[ARROW_UP][1] = float(pos[1]);
	}
	if(domGetData(element, "scr_d_pos", value, 64)) {
		new pos[2];
		read_numbers(value, pos, 64);
		g_arrow_pos[ARROW_DOWN][0] = float(pos[0]);
		g_arrow_pos[ARROW_DOWN][1] = float(pos[1]);
	}


	if(domGetData(element, "title_pos", value, 64)) {
		new pos[2];
		read_numbers(value, pos, 64);
		g_title_x = float(pos[0]); g_title_y = float(pos[1]);
	}
	if(domGetData(element, "title_size", value, 64)) {
		g_title_size = atoi(value);
	}
	if(domGetData(element, "text_pos", value, 64)) {
		new pos[2];
		read_numbers(value, pos, 64);
		g_text_x = float(pos[0]); g_text_y = float(pos[1]);
	}
	if(domGetData(element, "text_size", value, 64)) {
		g_text_size = atoi(value);
	}
	if(domGetData(element, "rect_color", value, 64)) {
		new color[4];
		read_numbers(value, color, 64);
		for(new i; i < 4; i++) {
			g_panel_color[i] = float(color[i]) / 255.0;
		}
	}
	// x, y, w, h
	if(domGetData(element, "rect", value, 64)) {
		new rect[4];
		read_numbers(value, rect, 64);
		new Float:x = float(rect[0]);
		new Float:y = float(rect[1]);
		new Float:w = float(rect[2]);
		new Float:h = float(rect[3]);
		// Clear until show_page
		g_panel = CreatePlane(Disp2D(0));
		SetColor(g_panel, g_panel_color[0], g_panel_color[1], g_panel_color[2], 0.0);

		SetLocalScale(g_panel, w, h, 1.0);
		SetPos(g_panel, x + w / 2.0, y + h / 2.0, 0.0, 0);
		SetOptionI(g_panel, TAG("ZSRT"), ZSORT_BACKGROUND);
		SetOptionI(g_panel, TAG("ALPH"), BLEND_ALPHA);
	}
	if(domGetData(element, "tab_l_pos", value, 64)) {
		new pos[2];
		read_numbers(value, pos, 64);
		g_arrow_pos[ARROW_LEFT][0] = float(pos[0]);
		g_arrow_pos[ARROW_LEFT][1] = float(pos[1]);
	}
	if(domGetData(element, "tab_r_pos", value, 64)) {
		new pos[2];
		read_numbers(value, pos, 64);
		g_arrow_pos[ARROW_RIGHT][0] = float(pos[0]);
		g_arrow_pos[ARROW_RIGHT][1] = float(pos[1]);
	}
	// How many titles, and the times
	if(domGetData(element, "num_show", value, 64)) {
		g_row_count = atoi(value);
	}
	if(domGetData(element, "animtime", value, 64)) {
		g_anim_time = atof(value);
	}
	if(domGetData(element, "arrow_animtime", value, 64)) {
		g_arrow_time = atof(value);
	}

	printf("menu_pos (%f, %f) line-space %f\n", g_menu_x, g_menu_y, g_menu_space);

	printf("scroll arrow (U) pos (%f, %f)\n", g_arrow_pos[ARROW_UP], g_arrow_pos[ARROW_UP][1]);

	printf("scroll arrow (D) pos (%f, %f)\n", g_arrow_pos[ARROW_DOWN], g_arrow_pos[ARROW_DOWN][1]);

	printf("title_pos (%f, %f), title_size %f\n", g_title_x, g_title_y, g_title_size);

	printf("text_pos (%f, %f), text_size %f\n", g_text_x, g_text_y, g_text_size);

	printf("num_show = %d\n", g_row_count);
	printf("animtime = %f\n", g_anim_time);
	printf("arrow_animtime = %f\n", g_arrow_time);
}

/* @line 996 */
read_images(element)
{
	new path[64];

	if(domGetData(element, "tab", path, 64)) {
		read_image_sync(path);
		keep_image(g_tab);
	}
	if(domGetData(element, "now", path, 64)) {
		read_image_sync(path);
		keep_image(g_now_label);
	}
	if(domGetData(element, "soon", path, 64)) {
		read_image_sync(path);
		keep_image(g_soon_label);
	}
	if(domGetData(element, "plate", path, 64)) {
		read_image_sync(path);
		keep_image(g_plate);
	}
	if(domGetData(element, "win", path, 64)) {
		read_image_sync(path);
		keep_image(g_window);
	}

	if(domGetData(element, "arrow_u", path, 64)) {
		read_image_sync(path);
		keep_image(g_arrows[ARROW_UP]);
	}
	if(domGetData(element, "arrow_d", path, 64)) {
		read_image_sync(path);
		keep_image(g_arrows[ARROW_DOWN]);
	}
	if(domGetData(element, "arrow_l", path, 64)) {
		read_image_sync(path);
		keep_image(g_arrows[ARROW_LEFT]);
	}
	if(domGetData(element, "arrow_r", path, 64)) {
		read_image_sync(path);
		keep_image(g_arrows[ARROW_RIGHT]);
	}
}

/* @line 1039 */
keep_image(image[])
{
	image[IMAGE_TEXTURE] = imgTexID();
	image[IMAGE_WIDTH] = imgTexWidth();
	image[IMAGE_HEIGHT] = imgTexHeight();
	imgKeepTex(image[IMAGE_TEXTURE]);
}

/* @line 1051 */
read_logos(element)
{
	new value[64];

	if(domGetData(element, "pos", value, 64)) {
		new pos[2];
		read_numbers(value, pos, 64);
		g_logo_x = float(pos[0]);
		g_logo_y = float(pos[1]);
	}
	if(domGetData(element, "space", value, 64)) {
		g_logo_space = float(atoi(value));
	}


	new count;
	for(new child = domFirstChild(element, "item"); 0 != child; child = domNext(child, "item"))
	{

		count++;
	}
	// A record for each
	new logo[LOGO_MAX];
	new place = exheap_alloc(count * sizeof logo);
	g_logos = place;
	for(new child = domFirstChild(element, "item"); 0 != child; child = domNext(child, "item"))
	{

		for(new i; i < LOGO_MAX; i++) { logo[i] = 0; }
		// Its name
		new name_ptr;
		new texture;
		new width;
		new height;
		{
			new name[64];
			if(domGetData(child, "id", name, 64)) {
				new cells = (strlen(name) + 3 + 1) / 4;
				name_ptr = exheap_alloc(cells);
				exheap_write(name, name_ptr, cells);
			}
		}

		new path[64];
		if(domGetData(child, "path", path, 64)) {
			read_image_sync(path);
			texture = imgTexID();
			width = imgTexWidth();
			height = imgTexHeight();
		}
		// Only with both
		if(0 != name_ptr && 0 != texture) {
			logo[LOGO_NAME] = name_ptr;
			logo[LOGO_TEXTURE] = texture;
			logo[LOGO_WIDTH] = width;
			logo[LOGO_HEIGHT] = height;
			exheap_write(logo, place, sizeof logo);
			place = place + sizeof logo;

			imgKeepTex(texture);
		} else {
			printf("failed to read logo image: %s\n", path);
			if(0 != name_ptr) {
				exheap_free(name_ptr);
				name_ptr = 0;
			}
			count--;
		}
	}

	g_logo_count = count;

	dump_logo();
}

// A list: the titles already out, or the ones to come
/* @line 1131 */
read_content(element, content[])
{
	new value[64];
	new pos[2];

	if(domGetData(element, "label_pos", value, 64)) {
		read_numbers(value, pos, 64);
		content[CONTENT_LABEL_X] = pos[0];
		content[CONTENT_LABEL_Y] = pos[1];
	}
	if(domGetData(element, "tab_pos", value, 64)) {
		read_numbers(value, pos, 64);
		content[CONTENT_TAB_X] = pos[0];
		content[CONTENT_TAB_Y] = pos[1];
	}
	if(domGetData(element, "out_x", value, 64)) {
		content[CONTENT_OUT_X] = atof(value);
	} else {
		content[CONTENT_OUT_X] = 640.0; // on the right of the screen
	}
	{
		new arrow = -1;
		if(domGetData(element, "arrow", value, 64)) {
			for(new i; i < ARROW_MAX; i++) {
				if(0 == strcmp(g_arrow_names[i], value)) {
					arrow = i;
					break;
				}
			}
		}
		content[CONTENT_ARROW] = arrow;
	}

	new count;
	for(new child = domFirstChild(element, "item"); 0 != child; child = domNext(child, "item"))
	{
		count++;
	}


	new place;
	{
		new record[ITEM_MAX];
		place = exheap_alloc(count * sizeof record);
	}
	content[CONTENT_ITEMS] = place;
	content[CONTENT_COUNT] = count;
	// All the titles have the same plate and window
	new Float:plate_w = float(g_plate[IMAGE_WIDTH]);
	new Float:plate_h = float(g_plate[IMAGE_HEIGHT]);
	new Float:window_w = float(g_window[IMAGE_WIDTH]);
	new Float:window_h = float(g_window[IMAGE_HEIGHT]);


	new text[64];
	for(new child = domFirstChild(element, "item"); 0 != child; child = domNext(child, "item"))
	{

		new item[ITEM_MAX];
		new plate = CreatePlane(Disp2D(0));
		SetTexture(plate, g_plate[IMAGE_TEXTURE], 0, -1);
		SetLocalScale(plate, plate_w, plate_h, 1.0);
		SetPos(plate, 1000.0, 1000.0, 0.0, 0);
		Hide(plate);
		item[ITEM_PLATE] = plate;
		// Under the plate, as its child
		new window = CreatePlane(plate);
		SetTexture(window, g_window[IMAGE_TEXTURE], 0, -1);
		SetLocalScale(window, float(g_window[IMAGE_WIDTH]), float(g_window[IMAGE_HEIGHT]), 1.0);



		SetScale(window, 1.0, 1.0, 1.0);
		SetPos(window, 0.0, float(g_plate[IMAGE_HEIGHT] + g_window[IMAGE_HEIGHT]) / 2.0, 0.0, 0);




		item[ITEM_WINDOW] = window;
		// In the plate
		if(domGetData(child, "title", text, 64)) {
			new size = g_title_size;
			{
				new size_value[64];
				if(domGetData(child, "title_size", size_value, 64)) {
					size = atoi(size_value);
				}
			}
			new label = CreateLabel(plate);
			SetColor(label, g_title_color[0], g_title_color[1], g_title_color[2], g_title_color[3]);


			SetOptionI(label, TAG("FSIZ"), size);
			SetOptionI(label, TAG("HALN"), ALIGN_LEFT);
			SetOptionI(label, TAG("VALN"), ALIGN_BOTTOM);
			SetOptionS(label, TAG("UTF8"), text);
			SetPos(label, g_title_x - plate_w / 2.0, g_title_y - plate_h / 2.0, 1.0, 0);



			wait_text(label);
			Hide(label);
			item[ITEM_TITLE] = label;
		}
		if(domGetData(child, "text", text, 64)) {
			new size = g_text_size;
			{
				new size_value[64];
				if(domGetData(child, "text_size", size_value, 64)) {
					size = atoi(size_value);
				}
			}
			new textbox = CreateTextbox(window);
			SetColor(textbox, g_text_color[0], g_text_color[1], g_text_color[2], g_text_color[3]);


			SetOptionI(textbox, TAG("FSIZ"), size);
			SetOptionI(textbox, TAG("HALN"), ALIGN_LEFT);
			SetOptionI(textbox, TAG("VALN"), ALIGN_TOP);
			SetOptionI(textbox, TAG("TW64"), 640 * 64);
			SetOptionS(textbox, TAG("UTF8"), text);
			wait_text(textbox);
			SetPos(textbox, g_text_x - window_w / 2.0, g_text_y - window_h / 2.0 - plate_h, 1.0, 0);



			Hide(textbox);
			item[ITEM_TEXT] = textbox;
		}
		if(domGetData(child, "logo", text, 64)) {
			if(strlen(text) > 0) {
				new Float:logo_x = g_logo_x - float(g_window[IMAGE_WIDTH]) / 2.0;

				new logo_count = 1; // one more than the commas
				for(new comma = find_any_char(text, g_comma, 0); comma >= 0; comma = find_any_char(text, g_comma, comma + 1))
				{




					logo_count++;
				}
				new logo_ptr = exheap_alloc(logo_count);
				item[ITEM_LOGOS] = logo_ptr;
				{
					new created; // not read
					new start;
					new comma = find_any_char(text, g_comma, 0);
					for(; comma >= 0; comma = find_any_char(text, g_comma, comma + 1))
					{


						new name[64];
						copy_substring(name, 0, text, start, comma - start, 64);

						new logo[LOGO_MAX];
						if(find_logo(name, logo)) {
							exheap_set(create_logo(window, logo, logo_x), logo_ptr, 0);
							logo_ptr++;
							created++;
							logo_x = logo_x - (float(logo[LOGO_WIDTH]) + g_logo_space);
						} else {
							printf("not found logo data: %s\n", name);
							logo_count--;
						}
						start = comma + 1;
					}
					{
						new name[64];
						copy_substring(name, 0, text, start, -1, 64);
						new logo[LOGO_MAX];
						if(find_logo(name, logo)) {
							exheap_set(create_logo(window, logo, logo_x), logo_ptr, 0);
							logo_ptr++;
							created++;
							logo_x = logo_x - (float(logo[LOGO_WIDTH]) + g_logo_space);
						} else {
							printf("not found logo data: %s\n", name);
							logo_count--;
						}
					}

					item[ITEM_LOGO_COUNT] = logo_count;
				}
			}
		}
		// Only the path: it is loaded when it is opened
		if(domGetData(child, "image", text, 64)) {
			new cells = (strlen(text) + 3 + 1) / 4;
			new path_ptr = exheap_alloc(cells);
			exheap_write(text, path_ptr, cells);
			item[ITEM_IMAGE] = path_ptr;
		}

		exheap_write(item, place, sizeof item);
		place = place + sizeof item;
	}
}

/* @line 1328 */
wait_text(object) {
	new rect[5];
	for(;;) {
		GetOptionP(object, TAG("RECT"), rect, 5);
		if(rect[0]) { break; }
		sleep;
	}
}

/* @line 1341 */
create_logo(parent, logo[], Float:right)
{
	new plane = CreatePlane(parent);
	SetTexture(plane, logo[LOGO_TEXTURE], 0, -1);
	SetLocalScale(plane, float(logo[LOGO_WIDTH]), float(logo[LOGO_HEIGHT]), 1.0);



	SetPos(plane, right - float(logo[LOGO_WIDTH]) / 2.0,
			g_logo_y - float(logo[LOGO_HEIGHT]) / 2.0 - float(g_window[IMAGE_HEIGHT]) / 2.0 - float(g_plate[IMAGE_HEIGHT]),
			1.0, 0);




	Hide(plane);
	printf("logo: %d: pr %d: (%f, %f)\n", plane, parent, right - float(logo[LOGO_WIDTH]) / 2.0,
			g_logo_y - float(logo[LOGO_HEIGHT]) / 2.0 - float(g_window[IMAGE_HEIGHT]) / 2.0,
			-float(g_plate[IMAGE_HEIGHT]));



	return plane;
}

/* @line 1372 */
create_objects()
{
	g_picture = CreatePlane(Disp2D(0));
	SetColor(g_picture, 1.0, 1.0, 1.0, 0.0);
	SetLocalScale(g_picture, 640.0, 480.0, 1.0);
	SetPos(g_picture, 640.0 / 2.0, 480.0 / 2.0, 1.0, 0);
	SetOptionI(g_picture, TAG("ZSRT"), ZSORT_OVERLAY);
	Hide(g_picture);


	g_side_arrow = CreatePlane(Disp2D(0));
	SetOptionI(g_side_arrow, TAG("ZSRT"), ZSORT_OVERLAY);


	g_tab_plane = CreatePlane(Disp2D(0));
	SetScale(g_tab_plane, float(g_tab[IMAGE_WIDTH]), float(g_tab[IMAGE_HEIGHT]), 1.0);



	SetTexture(g_tab_plane, g_tab[IMAGE_TEXTURE], 0, -1);
	SetColor(g_tab_plane, 1.0, 1.0, 1.0, 0.0);
	move_tab();
	{


		new Float:w = float(g_arrows[ARROW_UP][IMAGE_WIDTH]);
		new Float:h = float(g_arrows[ARROW_UP][IMAGE_HEIGHT]);
		// Above the list
		g_up_arrow = CreatePlane(Disp2D(0));
		SetOptionI(g_up_arrow, TAG("ZSRT"), ZSORT_OVERLAY);
		SetTexture(g_up_arrow, g_arrows[ARROW_UP][IMAGE_TEXTURE], 0, -1);

		SetLocalScale(g_up_arrow, w, h, 1.0);
		SetPos(g_up_arrow, g_arrow_pos[ARROW_UP][0] + w / 2.0, g_arrow_pos[ARROW_UP][1] + h / 2.0, 1.0, 0);



		SetColor(g_up_arrow, 1.0, 1.0, 1.0, 0.0);
		g_up_state = FADE_OFF;
	}
	{

		new Float:w = float(g_arrows[ARROW_DOWN][IMAGE_WIDTH]);
		new Float:h = float(g_arrows[ARROW_DOWN][IMAGE_HEIGHT]);
		// Below the list
		g_down_arrow = CreatePlane(Disp2D(0));
		SetOptionI(g_down_arrow, TAG("ZSRT"), ZSORT_OVERLAY);
		SetTexture(g_down_arrow, g_arrows[ARROW_DOWN][IMAGE_TEXTURE], 0, -1);

		SetLocalScale(g_down_arrow, w, h, 1.0);
		SetPos(g_down_arrow, g_arrow_pos[ARROW_DOWN][0] + w / 2.0, g_arrow_pos[ARROW_DOWN][1] + h / 2.0, 1.0, 0);



		SetColor(g_down_arrow, 1.0, 1.0, 1.0, 0.0);
		g_down_state = FADE_OFF;
	}
	if(SHOWN_NOW == g_shown) {
		set_pad_help(g_now);
		set_scroll_arrows(g_now);
	} else if(g_shown == SHOWN_SOON) {
		set_pad_help(g_soon);
		set_scroll_arrows(g_soon);
	}
	// The labels, and the titles in their places
	create_label(g_now, g_now_label);
	create_label(g_soon, g_soon_label);
	layout_contents();

	for(new i; i < 2; i++) { g_tab_old_pos[i] = g_tab_new_pos[i]; }
	SetPos(g_tab_plane, g_tab_new_pos[0], g_tab_new_pos[1], 0.0, 0);
	place_items(g_now);
	place_items(g_soon);
}

// At once
/* @line 1445 */
place_items(content[]) {
	new count = content[CONTENT_COUNT];
	new item = content[CONTENT_ITEMS];
	new record[ITEM_MAX];
	for(new i; i < count; i++) {
		new plate = exheap_get(item, ITEM_PLATE);
		new window = exheap_get(item, ITEM_WINDOW);
		{
			new Float:pos[2];
			exheap_read(pos, item + ITEM_NEW_POS, 2);
			exheap_write(pos, item + ITEM_OLD_POS, 2);
			SetPos(plate, pos[0], pos[1], 1.0, 0);
		}
		{
			new Float:size[2];
			exheap_read(size, item + ITEM_NEW_SIZE, 2);
			exheap_write(size, item + ITEM_OLD_SIZE, 2);
			SetScale(plate, size[0], size[1], 1.0);
		}
		{
			new Float:size[2];
			exheap_read(size, item + ITEM_NEW_WINDOW, 2);
			exheap_write(size, item + ITEM_OLD_WINDOW, 2);
			SetScale(window, size[0], size[1], 1.0);
		}

		item = item + sizeof record;
	}
}

/* @line 1475 */
create_label(content[], image[])
{
	new plane = CreatePlane(Disp2D(0));

	new Float:w = float(image[IMAGE_WIDTH]);
	new Float:h = float(image[IMAGE_HEIGHT]);

	SetOptionI(plane, TAG("ZSRT"), ZSORT_OVERLAY);
	SetPos(plane, float(content[CONTENT_LABEL_X]) + w / 2.0, float(content[CONTENT_LABEL_Y]) + h / 2.0, 0.0, 0);



	SetScale(plane, w, h, 1.0);
	SetColor(plane, 1.0, 1.0, 1.0, 0.0);
	SetTexture(plane, image[IMAGE_TEXTURE], 0, -1);

	content[CONTENT_LABEL] = plane;
}

/* @line 1496 */
change_content()
{
	move_tab();
	if(SHOWN_NOW == g_shown) {
		set_pad_help(g_now);
		set_scroll_arrows(g_now);
	} else if(g_shown == SHOWN_SOON) {
		set_pad_help(g_soon);
		set_scroll_arrows(g_soon);
	}
	layout_contents();
}

/* @line 1512 */
move_tab()
{
	new Float:x = float(g_tab[IMAGE_WIDTH]) / 2.0;
	new Float:y = float(g_tab[IMAGE_HEIGHT]) / 2.0;
	new arrow = -1;

	if(SHOWN_NOW == g_shown) {
		x = x + float(g_now[CONTENT_TAB_X]);
		y = y + float(g_now[CONTENT_TAB_Y]);
		arrow = g_now[CONTENT_ARROW];
	} else if(g_shown == SHOWN_SOON) {
		x = x + float(g_soon[CONTENT_TAB_X]);
		y = y + float(g_soon[CONTENT_TAB_Y]);
		arrow = g_soon[CONTENT_ARROW];
	}
	g_tab_new_pos[0] = x;
	g_tab_new_pos[1] = y;
	AnimTimerManager(g_tab_plane, g_anim_time, 0.0, ANIM_FUNC_ANGULER);


	GetPos(g_tab_plane, g_tab_old_pos[0], g_tab_old_pos[1], _, 0);

	hide_side_arrow(arrow);
}

/* @line 1538 */
show_side_arrow(arrow)
{
	switch(g_side_state) {
		case FADE_OFF:
			if(arrow >= 0 && arrow < ARROW_MAX) {
				start_side_arrow(arrow);
				g_side_state = FADE_ON;
			} else { // never reached: the caller tests arrow
				g_side_next = -1;
			}
		case FADE_ON: // never reached: it is FADE_OFF here
			hide_side_arrow(arrow);
	}
}

/* @line 1552 */
start_side_arrow(arrow)
{
	assert arrow >= 0 && arrow < ARROW_MAX;

	new Float:x = g_arrow_pos[arrow][0];
	new Float:y = g_arrow_pos[arrow][1];

	AnimTimerManager(g_side_arrow, g_arrow_time, 0.0, ANIM_FUNC_LINEAR);
	new Float:w = float(g_arrows[arrow][IMAGE_WIDTH]);

	new Float:h = float(g_arrows[arrow][IMAGE_HEIGHT]);

	SetTexture(g_side_arrow, g_arrows[arrow][IMAGE_TEXTURE], 0, -1);

	SetLocalScale(g_side_arrow, w, h, 1.0);
	SetPos(g_side_arrow, x + w / 2.0, y + h / 2.0, 1.0, 0);
	g_side_new_alpha = 1.0;
}

// Then the arrow next appears
/* @line 1570 */
hide_side_arrow(next)
{
	AnimTimerManager(g_side_arrow, g_arrow_time, 0.0, ANIM_FUNC_LINEAR);
	g_side_new_alpha = 0.0;

	g_side_state = FADE_OUT;
	g_side_next = next;
}

/* @line 1580 */
set_scroll_arrows(content[])
{
	if(content[CONTENT_TOP] > 0) {
		if(FADE_ON != g_up_state) {
			g_up_new_alpha = 1.0;
			g_up_state = FADE_ON;
			AnimTimerManager(g_up_arrow, g_arrow_time, 0.0, ANIM_FUNC_LINEAR);
		}
	} else {
		g_up_new_alpha = 0.0;
		if(FADE_OFF != g_up_state) {
			g_up_state = FADE_OUT;
			AnimTimerManager(g_up_arrow, g_arrow_time, 0.0, ANIM_FUNC_LINEAR);
		}
	}
	if(content[CONTENT_TOP] + g_row_count < content[CONTENT_COUNT]) {
		if(FADE_ON != g_down_state) {
			g_down_new_alpha = 1.0;
			g_down_state = FADE_ON;
			AnimTimerManager(g_down_arrow, g_arrow_time, 0.0, ANIM_FUNC_LINEAR);
		}
	} else {
		g_down_new_alpha = 0.0;
		if(FADE_OFF != g_down_state) {
			g_down_state = FADE_OUT;
			AnimTimerManager(g_down_arrow, g_arrow_time, 0.0, ANIM_FUNC_LINEAR);
		}
	}
}

/* @line 1608 */
hide_scroll_arrows() {
	g_up_state = FADE_OUT;
	g_up_new_alpha = 0.0;
	AnimTimerManager(g_up_arrow, g_arrow_time, 0.0, ANIM_FUNC_LINEAR);
	g_down_state = FADE_OUT;
	g_down_new_alpha = 0.0;
	AnimTimerManager(g_down_arrow, g_arrow_time, 0.0, ANIM_FUNC_LINEAR);
}

/* @line 1620 */
layout_contents()
{
	layout_content(g_now, SHOWN_NOW == g_shown);
	layout_content(g_soon, g_shown == SHOWN_SOON);
}

// The new places of the titles: g_row_count can be seen, the one of the cursor is open
/* @line 1624 */
layout_content(content[], active) {
	new count = content[CONTENT_COUNT];
	new item = content[CONTENT_ITEMS];
	new record[ITEM_MAX];
	// From the top
	new Float:y = g_menu_y;

	new cursor = content[CONTENT_CURSOR];
	new Float:plate_w = float(g_plate[IMAGE_WIDTH]);
	new Float:plate_h = float(g_plate[IMAGE_HEIGHT]);



	for(new i; i < count; i++) {
		exheap_read(record, item, sizeof record);
		// From where it is now
		new plate = record[ITEM_PLATE];
		new window = record[ITEM_WINDOW];
		new textbox = record[ITEM_TEXT];
		AnimTimerManager(plate, g_anim_time, 0.0, ANIM_FUNC_ANGULER);
		{

			new Float:pos[2], Float:size[2], Float:window_size[2];
			new Float:alpha, Float:text_alpha;
			GetPos(plate, pos[0], pos[1], _, 0);
			GetScale(plate, size[0], size[1]);
			GetScale(window, window_size[0], window_size[1]);
			GetColor(plate, _, _, _, alpha);
			GetColor(textbox, _, _, _, text_alpha);
			if(0.0 == alpha) {
				text_alpha = 0.0;
			} else {
				text_alpha = text_alpha / alpha; // it was multiplied by it
			}
			exheap_write(pos, item + ITEM_OLD_POS, 2);
			exheap_write(size, item + ITEM_OLD_SIZE, 2);
			exheap_write(window_size, item + ITEM_OLD_WINDOW, 2);
			exheap_set(alpha, item, ITEM_OLD_ALPHA);
			exheap_set(text_alpha, item, ITEM_OLD_TEXT_ALPHA);
		}

		if(i < content[CONTENT_TOP]) { // above the ones that are seen
			new Float:pos[2], size[2];

			pos[0] = (active ? g_menu_x : content[CONTENT_OUT_X]) + plate_w / 2.0;


			pos[1] = g_menu_y - g_menu_space;
			exheap_write(pos, item + ITEM_NEW_POS, 2);

			size[0] = 1.0; size[1] = 0;
			exheap_write(size, item + ITEM_NEW_SIZE, 2);
			exheap_write(size, item + ITEM_NEW_WINDOW, 2);

			exheap_set(0, item, ITEM_NEW_ALPHA);
			exheap_set(0, item, ITEM_NEW_TEXT_ALPHA);
		} else if(i > content[CONTENT_TOP] + g_row_count - 1) { // below them
			new Float:pos[2], size[2];

			pos[0] = (active ? g_menu_x : content[CONTENT_OUT_X]) + plate_w / 2.0;


			pos[1] = g_menu_y + (float(g_plate[IMAGE_HEIGHT]) + g_menu_space) * g_row_count +
					float(g_window[IMAGE_HEIGHT]);


			exheap_write(pos, item + ITEM_NEW_POS, 2);

			size[0] = 1.0; size[1] = 0;
			exheap_write(size, item + ITEM_NEW_SIZE, 2);
			exheap_write(size, item + ITEM_NEW_WINDOW, 2);

			exheap_set(0, item, ITEM_NEW_ALPHA);
			exheap_set(0, item, ITEM_NEW_TEXT_ALPHA);
		} else {
			new text_alpha, scale_x, Float:scale_y;
			if(i == cursor) { // open
				text_alpha = 1.0;
				scale_x = 1.0;
				scale_y = 1.0;
			} else {
				text_alpha = 0;
				scale_x = 1.0;
				scale_y = 0.0;
			}
			exheap_set(text_alpha, item, ITEM_NEW_TEXT_ALPHA);
			{

				new Float:pos[2];
				new size[2], Float:window_size[2];
				new alpha;

				pos[0] = (active ? g_menu_x : content[CONTENT_OUT_X]) + plate_w / 2.0;


				pos[1] = y + plate_h / 2.0;
				exheap_write(pos, item + ITEM_NEW_POS, 2);

				size[0] = size[1] = 1.0;
				exheap_write(size, item + ITEM_NEW_SIZE, 2);

				window_size[0] = scale_x;
				window_size[1] = scale_y;
				exheap_write(window_size, item + ITEM_NEW_WINDOW, 2);

				alpha = active ? 1.0 : 0.0;
				exheap_set(alpha, item, ITEM_NEW_ALPHA);
			}

			y = y + (scale_y * float(g_window[IMAGE_HEIGHT]) + float(g_plate[IMAGE_HEIGHT]) + g_menu_space);
		}


		item = item + sizeof record;
	}
}

// Circle only if there is a picture
/* @line 1743 */
set_pad_help(content[])
{
	new help;

	help = help | PADHELP_CROSS;


	if(0 != exheap_get(get_cursor_image(content), 0))
	{
		help = help | PADHELP_CIRCLE;
	}

	SetSystemParam(SYS_PADHELP, help);
}

/* @line 1763 */
find_logo(name[], logo[])
{
	assert 0 != g_logos;
	new place = g_logos;
	for(new i; i < g_logo_count; i++) {
		exheap_read(logo, place, LOGO_MAX);

		new logo_name[64];
		exheap_read_string(logo_name, logo[LOGO_NAME], 64);
		if(0 == strcmp(logo_name, name)) { return 1; }

		place = place + LOGO_MAX;
	}
	return 0;
}

/* @line 1785 */
dump_content(content[], name[])
{
	printf("content dump %s:\n", name);
	printf("\tpos: (%d, %d)\n", content[CONTENT_LABEL_X], content[CONTENT_LABEL_Y]);
	printf("\ttab_pos: (%d, %d)\n", content, content[CONTENT_TAB_Y]);
	printf("\tout_x: %f\n", content[CONTENT_OUT_X]);
	printf("\tarrow no.: %d\n", content[CONTENT_ARROW]);

	new count = content[CONTENT_COUNT];
	new item = content[CONTENT_ITEMS];

	for(new i; i < count; i++) {
		new record[ITEM_MAX];
		exheap_read(record, item, sizeof record);

		printf("\tno.%d: num logo=%d\n", i, record[ITEM_LOGO_COUNT]);
		item = item + sizeof record;
	}
}

/* @line 1809 */
dump_logo()
{
	printf("dump_logo(): %d\n", g_logo_count);

	new logo[LOGO_MAX];
	new place = g_logos;
	for(new i; i < g_logo_count; i++) {
		printf("%d: ", place);
		exheap_read(logo, place, sizeof logo);
		printf("texid=%d,width=%d,height=%d,[%d]", logo[LOGO_TEXTURE], logo[LOGO_WIDTH], logo[LOGO_HEIGHT], logo);



		new name[64];
		exheap_read_string(name, logo[LOGO_NAME], 64);
		printf("%s\n", name);
		place = place + sizeof logo;
	}
}
