// ground/text_page2.bnx: Small 1.8.4, sc -d1 -t0 -\ -C+ -P+ -;+ KIT=5
// The page of a game, or of a movie: its picture, its text and its screenshots

#include <bn>
#include "pad.inc"
#include "download.inc"

const LINE_MAX = 6;
const TITLE_MAX = 3;
const EDGE_MAX = 9;
const DATA_MAX = 3;
const COPYRIGHT_MAX = 4;
const SHOT_MAX = 3;

// What has the focus
const FOCUS_NONE = -1;
const FOCUS_BACK = 0; // the page before
const FOCUS_NEXT = 1; // the next page
const FOCUS_SHOTS = 2;

new Float:g_text_left = 180.0;
new Float:g_text_right = 520.0;
new Float:g_text_top = 120.0;
new Float:g_text_bottom = 250.0;
new Float:g_title_y = 280.0;
new Float:g_shots_bottom = 330.0;
new Float:g_picture_bottom = 300.0;
new Float:g_shot_width = 68.0;
new Float:g_shot_height = 52.0;
new g_is_movie;
new g_key[32]; // of the list: "game", "movie", ...
new g_no; // in the list
new g_page; // counted from 0, its GAMEDATA element from 1
new g_top_line; // always 0
new g_lines[LINE_MAX];
new g_node; // the GAMEDATA of the page
new g_has_next;
new g_has_back;
new g_back_button;
new g_next_button;
new g_separator;
new g_picture;
new g_titles[TITLE_MAX];
new g_title_edges[EDGE_MAX]; // the title again, white, around it
new g_data[DATA_MAX];
new g_copyright[COPYRIGHT_MAX];
new g_heading; // "Story"
new g_shot_arrows[SHOT_MAX];
new g_shots[SHOT_MAX];
new g_shot_textures[SHOT_MAX];
new g_shot_count;
new g_arrow_texture;
new g_open_shot; // the one over the page
new g_open_texture;
new g_is_open;
new g_focus; // FOCUS_*
new g_shot; // the one with the focus
new g_movie_title;
new g_movie_name;
new g_movie_time;
new g_movie_size;

/* @line 58 */
main()
{
	new done;
	new no[8];
	// Which list, and which of its games
	GetArg("key", g_key, 32);
	GetArg("no", no, 8);
	g_no = atoi(no);

	if(0 == strcmp(g_key, "movie")) {
		g_is_movie = 1;
	} else {
		g_is_movie = 0;
	}

	g_page = 0;
	g_top_line = 0;
	g_node = 0;
	g_focus = FOCUS_NONE; // show_page chooses it
	g_shot = 0;

	create_page();
	show_page(1);
	slide_picture();
	slide_shots();

	if(g_shot_count > 0 || g_page > 0 || g_has_next) {
		SetSystemParam(SYS_PADHELP, PADHELP_CIRCLE | PADHELP_CROSS);
	} else {
		SetSystemParam(SYS_PADHELP, PADHELP_CROSS);
	}

	done = 0;
	while(!done) {
		sleep;

		new msg, button;

		while(RecvMessage(msg, button)) {
			if(msg == TAG("PAD")) {
				if(g_is_open) { // a shot over the page
					if(button == TAG("RDWN")) {
						sndSePlay(SE_DIALOG_OPEN);
						close_shot();
						SetSystemParam(SYS_PADHELP, PADHELP_CIRCLE | PADHELP_CROSS);
					} else if(button == TAG("RRHT")) {
						if(g_is_movie) { // the movie of the shot
							sndSePlay(SE_DECIDE);
							start_download();
						}
					}
				}
				else if(button == TAG("LUP")) { // the shots are one above the other
					if(g_shot_count > 0 && g_focus == FOCUS_SHOTS && g_shot > 0) {
						sndSePlay(SE_WINDOW_CLOSE);
						g_shot--;
						show_focus();
					}
				} else if(button == TAG("LDWN")) {
					if(g_shot_count > 0 && g_focus == FOCUS_SHOTS && g_shot < g_shot_count - 1) {
						sndSePlay(SE_WINDOW_CLOSE);
						g_shot++;
						show_focus();
					}
				} else if(button == TAG("LLFT")) {
					if(g_focus == FOCUS_SHOTS) { // from right to left: the shots, next, back
						if(g_has_next) {
							g_focus = FOCUS_NEXT;
							show_focus();
						} else if(g_has_back) {
							g_focus = FOCUS_BACK;
							show_focus();
						}
					} else if(g_focus == FOCUS_NEXT) {
						if(g_has_back) {
							g_focus = FOCUS_BACK;
							show_focus();
						}
					}
				} else if(button == TAG("LRHT")) {
					if(FOCUS_BACK == g_focus) { // and from left to right
						if(g_has_next) {
							g_focus = FOCUS_NEXT;
							show_focus();
						} else if(g_shot_count > 0) {
							g_focus = FOCUS_SHOTS;
							show_focus();
						}
					} else if(g_focus == FOCUS_NEXT) {
						if(g_shot_count > 0) {
							g_focus = FOCUS_SHOTS;
							show_focus();
						}
					}
				} else if(button == TAG("RRHT")) {
					if(g_focus == FOCUS_SHOTS) { // over the page
						if(g_shot_count > 0) {
							sndSePlay(SE_DECIDE);
							open_shot();
							if(g_is_movie) {
								SetSystemParam(SYS_PADHELP, PADHELP_CIRCLE | PADHELP_CROSS);
							} else {
								SetSystemParam(SYS_PADHELP, PADHELP_CROSS);
							}
						}
					} else if(FOCUS_BACK == g_focus) {
						if(g_has_back) {
							sndSePlay(SE_DECIDE);
							g_page--; // the page before
							g_top_line = 0;
							load_shots();
							read_page();
							show_page(0);
							slide_shots();
						}
					} else if(g_focus == FOCUS_NEXT) {
						if(g_has_next) {
							sndSePlay(SE_DECIDE);
							g_page++; // the next page
							g_top_line = 0;
							load_shots();
							read_page();
							show_page(1);
							slide_shots();
						}
					}
				} else if(button == TAG("RDWN")) {
					sndSePlay(SE_DIALOG_OPEN);
					done = 1; // back to the list
					break;
				}
			}
		}
	}


	SetSystemParam(SYS_PADHELP, PADHELP_CIRCLE | PADHELP_CROSS);
}

// The focus goes to the button that was pressed
/* @line 197 */
show_page(to_next)
{
	new i;

	for(i = 0; i < LINE_MAX; i++)
	{
		AnimColor(g_lines[i], 0.0, 0.0, 0.0, 1.0, 800.0, 0.0, ANIM_FUNC_LINEAR); // the text slowly
	}

	SetColor(g_heading, 0.0, 0.0, 0.0, 1.0);

	for(i = 0; i < EDGE_MAX; i++) {
		SetColor(g_title_edges[i], 1.0, 1.0, 1.0, 0.8);
	}
	for(i = 0; i < TITLE_MAX; i++) {
		if(0 == i) { // redundant as written
			SetColor(g_titles[i], 0.0, 0.0, 0.0, 1.0);
		} else {
			SetColor(g_titles[i], 0.0, 0.0, 0.0, 1.0);
		}
	}
	for(i = 0; i < DATA_MAX; i++) {
		SetColor(g_data[i], 0.0, 0.0, 0.0, 1.0);
	}
	for(i = 0; i < COPYRIGHT_MAX; i++) {
		SetColor(g_copyright[i], 0.0, 0.0, 0.0, 1.0);
	}

	SetColor(g_separator, 0.0, 0.0, 0.0, 1.0);
	// The same way as before, when there is one
	g_shot = 0;
	if(to_next) {
		if(g_has_next) {
			g_focus = FOCUS_NEXT;
		} else if(g_has_back) {
			g_focus = FOCUS_BACK;
		} else if(g_shot_count > 0) {
			g_focus = FOCUS_SHOTS;
		} else {
			g_focus = FOCUS_NONE;
		}
	}
	else if(g_has_back) {
		g_focus = FOCUS_BACK;
	} else if(g_has_next) {
		g_focus = FOCUS_NEXT;
	} else if(g_shot_count > 0) {
		g_focus = FOCUS_SHOTS;
	} else {
		g_focus = FOCUS_NONE;
	}


	show_focus();
}

// From below
/* @line 253 */
slide_picture()
{
	new Float:x, Float:y, Float:z;
	new Float:time;

	time = 300.0;
	GetPos(g_picture, x, y, z, 0);
	// It starts below its place
	SetPos(g_picture, x, 200.0 + y, z, 0);
	AnimColor(g_picture, 1.0, 1.0, 1.0, 1.0, time, 0.0, ANIM_FUNC_LINEAR);
	AnimMoveLine(g_picture, x, y, z, time, 0.0, ANIM_FUNC_LINEAR);
}

// From the right
/* @line 266 */
slide_shots()
{
	new i;
	new Float:x, Float:y, Float:z;
	new Float:time;

	time = 300.0;
	for(i = 0; i < g_shot_count; i++) {
		GetPos(g_shot_arrows[i], x, y, z, 0); // the mark on the left of the shot
		SetPos(g_shot_arrows[i], 200.0 + x, y, z, 0);
		if(g_focus == FOCUS_SHOTS && i == g_shot) {
			AnimColor(g_shot_arrows[i], 1.0, 1.0, 1.0, 1.0, time, 0.0, ANIM_FUNC_LINEAR);
		} else {
			AnimColor(g_shot_arrows[i], 1.0, 0.8, 0.8, 0.5, time, 0.0, ANIM_FUNC_LINEAR);
		}
		AnimMoveLine(g_shot_arrows[i], x, y, z, time, 0.0, ANIM_FUNC_LINEAR);
		// The shot
		GetPos(g_shots[i], x, y, z, 0);
		SetPos(g_shots[i], 200.0 + x, y, z, 0);
		AnimColor(g_shots[i], 1.0, 1.0, 1.0, 1.0, time, 0.0, ANIM_FUNC_LINEAR);
		AnimMoveLine(g_shots[i], x, y, z, time, 0.0, ANIM_FUNC_LINEAR);
	}
}

/* @line 290 */
create_page()
{
	new i;
	new id[64];
	new url[64];
	new text[128];
	new type[16];
	new back_texture;
	new next_texture;
	new texture;
	new Float:height;
	new Float:width;
	// The picture of the list again
	width = 112.0;

	sprintf(id, "%s%d", g_key, g_no);
	get_tag_attr("IMG", id, "src", url, 64);
	height = 0.95 * (width * load_texture(texture, url));

	get_tag_attr("IMG", id, "type", type, 16); // not read






	g_picture = CreatePlane(Self());
	SetColor(g_picture, 0.0, 0.0, 0.0, 0.0);
	SetPos(g_picture, g_text_left / 2.0, g_picture_bottom - height / 2.0, 0.0, 0);
	SetLocalScale(g_picture, 112.0, height, 1.0);
	SetTexture(g_picture, texture, 0);

	get_tag_attr("IMG", "arrow_button", "src", url, 64);
	load_texture(g_arrow_texture, url);
	// A line under the text
	g_separator = CreatePlane(Self());
	SetColor(g_separator, 1.0, 1.0, 1.0, 0.0);
	SetScale(g_separator, g_text_right - g_text_left, 2.0, 1.0);
	SetPos(g_separator, (g_text_right + g_text_left) / 2.0, 2.0 + g_text_bottom, 0.0, 0);
	// The buttons, under the line
	g_back_button = CreatePlane(Self());
	SetColor(g_back_button, 1.0, 1.0, 1.0, 0.0);
	SetScale(g_back_button, 60.0, 18.0, 1.0);
	SetPos(g_back_button, 30.0 + g_text_left, 15.0 + g_text_bottom, 0.0, 0);
	get_tag_attr("IMG", "back_button", "src", url, 64);
	load_texture(back_texture, url);
	SetTexture(g_back_button, back_texture, 0);

	g_next_button = CreatePlane(Self());
	SetColor(g_next_button, 1.0, 1.0, 1.0, 0.0);
	SetScale(g_next_button, 60.0, 18.0, 1.0);
	SetPos(g_next_button, g_text_right - 30.0, 15.0 + g_text_bottom, 0.0, 0);
	get_tag_attr("IMG", "next_button", "src", url, 64);
	load_texture(next_texture, url);
	SetTexture(g_next_button, next_texture, 0);

	new Float:step;
	step = (g_text_bottom - g_text_top) / 6;

	if(g_is_movie) {
		g_heading = CreateNull(Self()); // a movie has none
	} else {
		g_heading = CreateLabel(Self());
		SetOptionI(g_heading, TAG("HALN"), ALIGN_LEFT);
		SetOptionI(g_heading, TAG("VALN"), ALIGN_BOTTOM);
		SetOptionI(g_heading, TAG("FSIZ"), 14);
		SetColor(g_heading, 1.0, 0.8, 0.0, 0.0);
		SetOptionS(g_heading, TAG("UTF8"), "Story");
		SetPos(g_heading, g_text_left - 4.0, g_text_top - 4.0, 0.0, 0);
	}

	for(i = 0; i < LINE_MAX; i++) {
		g_lines[i] = CreateLabel(Self());
		SetOptionI(g_lines[i], TAG("HALN"), ALIGN_LEFT);
		SetOptionI(g_lines[i], TAG("VALN"), ALIGN_TOP);
		SetOptionI(g_lines[i], TAG("FSIZ"), 16);
		SetColor(g_lines[i], 0.0, 0.0, 0.0, 0.0);
		SetPos(g_lines[i], g_text_left, g_text_top + i * step, 0.0, 0);
	}
	// The title: the first line is larger
	for(i = 0; i < TITLE_MAX; i++) {
		g_titles[i] = CreateLabel(Self());
		SetOptionI(g_titles[i], TAG("HALN"), ALIGN_LEFT);
		SetOptionI(g_titles[i], TAG("VALN"), ALIGN_TOP);
		if(0 == i) {
			SetColor(g_titles[i], 0.0, 0.0, 0.0, 0.0);
			SetOptionI(g_titles[i], TAG("FSIZ"), 20);
			SetPos(g_titles[i], g_text_left, g_title_y, 0.01, 0);
		} else if(i == 1) {
			SetColor(g_titles[i], 1.0, 1.0, 1.0, 0.0);
			SetOptionI(g_titles[i], TAG("FSIZ"), 14);
			SetPos(g_titles[i], g_text_left, 22.0 + g_title_y, 0.0, 0);
		} else {
			SetColor(g_titles[i], 1.0, 1.0, 1.0, 0.0);
			SetOptionI(g_titles[i], TAG("FSIZ"), 14);
			SetPos(g_titles[i], g_text_left, 37.0 + g_title_y, 0.0, 0);
		}
	}
	// Around the first line, by one pixel
	for(i = 0; i < EDGE_MAX; i++) {
		g_title_edges[i] = CreateLabel(Self());
		SetOptionI(g_title_edges[i], TAG("HALN"), ALIGN_LEFT);
		SetOptionI(g_title_edges[i], TAG("VALN"), ALIGN_TOP);
		SetColor(g_title_edges[i], 1.0, 1.0, 1.0, 0.0);
		SetOptionI(g_title_edges[i], TAG("FSIZ"), 20);
		SetPos(g_title_edges[i], g_text_left + 1.0 * (i % 3 - 1), g_title_y + 1.0 * (i / 3 - 1), 0.0, 0);
	}
	// Under the picture
	for(i = 0; i < DATA_MAX; i++) {
		g_data[i] = CreateLabel(Self());
		SetOptionI(g_data[i], TAG("FSIZ"), 12);
		SetOptionI(g_data[i], TAG("HALN"), ALIGN_CENTER);
		SetOptionI(g_data[i], TAG("VALN"), ALIGN_TOP);
		SetColor(g_data[i], 1.0, 1.0, 1.0, 0.0);
		SetPos(g_data[i], g_text_left / 2.0, 4.0 + g_picture_bottom + 16.0 * i, 0.1, 0);
	}
	// Small, under the title
	for(i = 0; i < COPYRIGHT_MAX; i++) {
		g_copyright[i] = CreateLabel(Self());
		SetOptionI(g_copyright[i], TAG("FSIZ"), 10);
		SetOptionI(g_copyright[i], TAG("HALN"), ALIGN_LEFT);
		SetOptionI(g_copyright[i], TAG("VALN"), ALIGN_TOP);
		SetColor(g_copyright[i], 1.0, 1.0, 1.0, 0.0);
		SetPos(g_copyright[i], g_text_left, 54.0 + g_title_y + 11.0 * i, 0.0, 0);
	}

	for(i = 0; i < TITLE_MAX; i++) {
		sprintf(id, "%s%d", g_key, g_no); // the texts
		if(0 == i) {
			get_tag_attr("IMG", id, "title", text, 128);
			for(new j; j < EDGE_MAX; j++) {
				SetOptionS(g_title_edges[j], TAG("UTF8"), text);
			}
		} else if(i == 1) {
			get_tag_attr("IMG", id, "title1", text, 128);
		} else {
			get_tag_attr("IMG", id, "title2", text, 128);
		}
		SetOptionS(g_titles[i], TAG("UTF8"), text);
	}

	new node;
	new line;
	// The lines of a TEXTAREA element
	sprintf(id, "%s_copy_right%d", g_key, g_no);
	node = domFindTag(domRoot(), "TEXTAREA", id, 0);
	if(node) {
		line = domFirstChild(node);
		for(i = 0; i < COPYRIGHT_MAX && line; i++) {
			domGetData(line, _, text, 128);
			SetOptionS(g_copyright[i], TAG("UTF8"), text);
			line = domNext(line);
		}
	}
	// The ones under the picture
	sprintf(id, "%s_data%d", g_key, g_no);
	node = domFindTag(domRoot(), "TEXTAREA", id, 0);
	if(node) {
		line = domFirstChild(node);
		for(i = 0; i < DATA_MAX && line; i++) {
			domGetData(line, _, text, 128);
			SetOptionS(g_data[i], TAG("UTF8"), text);
			line = domNext(line);
		}
	}

	load_shots();
	read_page();
}

// The SCREENSHOT elements of the page
/* @line 460 */
load_shots()
{
	new id[64];
	new url[64];
	new page;
	new node;
	new i;

	for(i = 0; i < g_shot_count; i++) {
		SetTexture(g_shot_arrows[i], 0, 0); // the ones of the page before
		Destroy(g_shot_arrows[i]);
		Destroy(g_shots[i]);
		g_shot_arrows[i] = 0;
		g_shot_arrows[i] = 0; // redundant as written, g_shots is meant
		imgReleaseTex(g_shot_textures[i]);
		g_shot_textures[i] = 0;
	}

	g_shot_count = 0;
	// The elements are counted from 1
	sprintf(id, "%s%d_%d", g_key, g_no, g_page + 1);
	page = domFindTag(domRoot(), "GAMEDATA", id, 0);
	if(!page) {
		return;
	}

	node = domFirstChild(page);

	new Float:y;
	for(i = 0; node && i < SHOT_MAX; ) {
		domGetTagName(node, id, 64);
		if(!strcmp(id, "SCREENSHOT")) {
			y = (g_shots_bottom - g_text_top - g_shot_height - 4.0) / 2.0 * i + g_text_top + g_shot_height; // three in a page
			g_shot_arrows[i] = CreatePlane(Self());
			SetColor(g_shot_arrows[i], 1.0, 1.0, 1.0, 0.0);
			SetScale(g_shot_arrows[i], 16.0, 16.0, 1.0);
			SetPos(g_shot_arrows[i], 16.0 + g_text_right, y - 8.0, 0.0, 0);
			SetTexture(g_shot_arrows[i], g_arrow_texture, 0);

			domGetData(node, "thumbnail", url, 64);
			load_texture(g_shot_textures[i], url);

			g_shots[i] = CreatePlane(Self());
			SetColor(g_shots[i], 1.0, 1.0, 1.0, 0.0);
			if(g_is_movie) // the ones of the movies are square
			{
				SetScale(g_shots[i], g_shot_height, g_shot_height, 1.0);
			} else {
				SetScale(g_shots[i], g_shot_width, g_shot_height, 1.0);
			}
			SetPos(g_shots[i], 30.0 + g_text_right + g_shot_width / 2.0, y - g_shot_height / 2.0, 0.0, 0);
			SetTexture(g_shots[i], g_shot_textures[i], 0);
			i++;
		}
		node = domNext(node);
	}

	g_shot = 0;
	g_shot_count = i;
}

// Over the page
/* @line 521 */
open_shot()
{
	new id[64];
	new url[64];
	new page;
	new node;
	new i;

	sprintf(id, "%s%d_%d", g_key, g_no, g_page + 1);
	page = domFindTag(domRoot(), "GAMEDATA", id, 0);
	if(!page) {
		return;
	}

	node = domFirstChild(page);
	new Float:y;
	for(i = 0; node; ) { // the one with the focus
		domGetTagName(node, id, 64);
		if(!strcmp(id, "SCREENSHOT")) {
			if(i == g_shot) {
				break;
			}
			i++;
		}
		node = domNext(node);
	}

	if(!node) {
		return;
	}
	// The large picture, over the small one
	domGetData(node, "src", url, 64);
	load_texture(g_open_texture, url);

	y = (g_shots_bottom - g_text_top - g_shot_height - 4.0) / 2.0 * g_shot + g_text_top + g_shot_height / 2.0;
	g_open_shot = CreatePlane(Self());
	if(g_is_movie)
	{
		SetScale(g_open_shot, g_shot_height, g_shot_height, 1.0);
	} else {
		SetScale(g_open_shot, g_shot_width, g_shot_height, 1.0);
	}
	SetPos(g_open_shot, 30.0 + g_text_right + g_shot_width / 2.0, y, 0.0, 0);
	SetColor(g_open_shot, 1.0, 1.0, 1.0, 1.0);
	SetTexture(g_open_shot, g_open_texture, 0);

	g_is_open = 1;
	// Nothing else is seen
	for(i = 0; i < g_shot_count; i++) {
		Hide(g_shot_arrows[i]);
		Hide(g_shots[i]);
	}
	Hide(g_next_button);
	Hide(g_back_button);
	Hide(g_separator);
	Hide(g_heading);

	for(i = 0; i < LINE_MAX; i++) {
		Hide(g_lines[i]);
	}

	Hide(g_picture);
	for(i = 0; i < TITLE_MAX; i++) {
		Hide(g_titles[i]);
		Hide(g_data[i]); // as many as the titles
	}
	for(i = 0; i < COPYRIGHT_MAX; i++) {
		Hide(g_copyright[i]);
	}

	for(i = 0; i < EDGE_MAX; i++) {
		Hide(g_title_edges[i]);
	}

	new Float:to_x, Float:to_y;
	new Float:width, Float:height;
	if(g_is_movie) {
		create_movie_info(page);
		// On the left, with its texts on the right
		to_x = 150.0;
		to_y = 240.0;
		width = 160.0;
		height = 160.0;
	} else {
		to_x = 320.0; // in the middle
		to_y = 240.0;
		width = 360.0;
		height = 280.0;
	}

	new Float:time = 300.0;
	AnimMoveLine(g_open_shot, to_x, to_y, 0.0, time, 0.0, ANIM_FUNC_LINEAR);
	AnimScale(g_open_shot, width, height, 1.0, time, 0.0, ANIM_FUNC_LINEAR);

	while(ANIM_DONE != AnimGetState(g_open_shot, ANIM_MOVE) || ANIM_DONE != AnimGetState(g_open_shot, ANIM_SCALE))
	{
		wait_ms(20);
	}
}

/* @line 621 */
close_shot()
{
	new Float:y; // of its place in the page
	new Float:time = 300.0;
	new i;

	if(g_is_movie) {
		destroy_movie_info();
	}
	// NOTE: bug: the shot of a movie is square, it gets wider
	y = (g_shots_bottom - g_text_top - g_shot_height - 4.0) / 2.0 * g_shot + g_text_top + g_shot_height / 2.0;
	AnimScale(g_open_shot, g_shot_width, g_shot_height, 1.0, time, 0.0, ANIM_FUNC_LINEAR);
	AnimMoveLine(g_open_shot, 30.0 + g_text_right + g_shot_width / 2.0, y, 0.0, time, 0.0, ANIM_FUNC_LINEAR);

	while(ANIM_DONE != AnimGetState(g_open_shot, ANIM_MOVE) || ANIM_DONE != AnimGetState(g_open_shot, ANIM_SCALE))
	{
		wait_ms(20);
	}
	// The page again
	Hide(g_open_shot);
	SetTexture(g_open_shot, 0, 0);
	Destroy(g_open_shot);
	g_open_shot = 0;
	imgReleaseTex(g_open_texture);
	g_open_texture = 0;

	g_is_open = 0;

	for(i = 0; i < g_shot_count; i++) {
		Show(g_shot_arrows[i]);
		Show(g_shots[i]);
	}
	Show(g_next_button);
	Show(g_back_button);
	Show(g_separator);
	Show(g_heading);

	for(i = 0; i < LINE_MAX; i++) {
		Show(g_lines[i]);
	}

	Show(g_picture);
	for(i = 0; i < TITLE_MAX; i++) {
		Show(g_titles[i]);
		Show(g_data[i]);
	}
	for(i = 0; i < COPYRIGHT_MAX; i++) {
		Show(g_copyright[i]);
	}

	for(i = 0; i < EDGE_MAX; i++) {
		Show(g_title_edges[i]);
	}
}

// The MOVIE element of the shot
/* @line 676 */
create_movie_info(page)
{
	new node;
	new i;
	new text[64];
	new value[64];

	node = domFirstChild(page);
	for(i = 0; node; ) { // the one of the shot with the focus
		domGetTagName(node, text, 64);
		if(!strcmp(text, "MOVIE")) {
			if(i == g_shot) {
				break;
			}
			i++;
		}
		node = domNext(node);
	}

	if(!node) {
		return;
	}

	g_movie_title = CreateLabel(Self());
	SetOptionI(g_movie_title, TAG("HALN"), ALIGN_LEFT);
	SetOptionI(g_movie_title, TAG("VALN"), ALIGN_BOTTOM);
	SetOptionI(g_movie_title, TAG("FSIZ"), 22);
	SetColor(g_movie_title, 0.0, 0.0, 0.0, 0.0);
	domGetData(node, "title", text, 64);
	SetOptionS(g_movie_title, TAG("UTF8"), text);
	SetPos(g_movie_title, 270.0, 190.0, 0.0, 0);

	g_movie_name = CreateLabel(Self());
	SetOptionI(g_movie_name, TAG("HALN"), ALIGN_LEFT);
	SetOptionI(g_movie_name, TAG("VALN"), ALIGN_BOTTOM);
	SetOptionI(g_movie_name, TAG("FSIZ"), 22);
	SetColor(g_movie_name, 0.0, 0.0, 0.0, 0.0);
	domGetData(node, "name", text, 64);
	SetOptionS(g_movie_name, TAG("UTF8"), text);
	SetPos(g_movie_name, 270.0, 220.0, 0.0, 0);

	g_movie_time = CreateLabel(Self());
	SetOptionI(g_movie_time, TAG("HALN"), ALIGN_LEFT);
	SetOptionI(g_movie_time, TAG("VALN"), ALIGN_BOTTOM);
	SetOptionI(g_movie_time, TAG("FSIZ"), 22);
	SetColor(g_movie_time, 0.0, 0.0, 0.0, 0.0);
	domGetData(node, "play_time", value, 64);
	sprintf(text, "Play time: %s", value);
	SetOptionS(g_movie_time, TAG("UTF8"), text);
	SetPos(g_movie_time, 280.0, 260.0, 0.0, 0);

	g_movie_size = CreateLabel(Self());
	SetOptionI(g_movie_size, TAG("HALN"), ALIGN_LEFT);
	SetOptionI(g_movie_size, TAG("VALN"), ALIGN_BOTTOM);
	SetOptionI(g_movie_size, TAG("FSIZ"), 22);
	SetColor(g_movie_size, 1.0, 1.0, 1.0, 0.0);
	domGetData(node, "data_size", value, 64);
	sprintf(text, "Size: %s", value);
	SetOptionS(g_movie_size, TAG("UTF8"), text);
	SetPos(g_movie_size, 280.0, 290.0, 0.0, 0);

	new Float:time = 300.0; // when the picture is there
	AnimColor(g_movie_title, 0.0, 0.0, 0.0, 1.0, 0.0, time, ANIM_FUNC_LINEAR);
	AnimColor(g_movie_name, 0.0, 0.0, 0.0, 1.0, 0.0, time, ANIM_FUNC_LINEAR);
	AnimColor(g_movie_time, 0.0, 0.0, 0.0, 1.0, 0.0, time, ANIM_FUNC_LINEAR);
	AnimColor(g_movie_size, 0.0, 0.0, 0.0, 1.0, 0.0, time, ANIM_FUNC_LINEAR);
}

/* @line 744 */
destroy_movie_info()
{
	Destroy(g_movie_title);
	Destroy(g_movie_name);
	Destroy(g_movie_time);
	Destroy(g_movie_size);

	g_movie_title = 0;
	g_movie_name = 0;
	g_movie_time = 0;
	g_movie_size = 0;
}

/* @line 757 */
show_focus()
{
	new i;

	if(FOCUS_SHOTS != g_focus) {
		for(i = 0; i < g_shot_count; i++) { // the shots have lost it
			SetColor(g_shot_arrows[i], 1.0, 0.8, 0.8, 0.5);
		}
	} else {
		SetColor(g_back_button, 1.0, 0.8, 0.8, 0.5); // the buttons have lost it
		SetColor(g_next_button, 1.0, 0.8, 0.8, 0.5);
	}

	if(FOCUS_BACK == g_focus) {
		SetColor(g_back_button, 1.0, 1.0, 1.0, 1.0);
		SetColor(g_next_button, 1.0, 0.8, 0.8, 0.5);
	} else if(g_focus == FOCUS_NEXT) {
		SetColor(g_next_button, 1.0, 1.0, 1.0, 1.0);
		SetColor(g_back_button, 1.0, 0.8, 0.8, 0.5);
	} else if(g_focus == FOCUS_SHOTS) {
		for(i = 0; i < g_shot_count; i++) {
			if(i == g_shot) {
				SetColor(g_shot_arrows[i], 1.0, 1.0, 1.0, 1.0);
			} else {
				SetColor(g_shot_arrows[i], 1.0, 0.8, 0.8, 0.5);
			}
		}
	}
}

/* @line 787 */
read_page()
{
	new i; // not used
	new id[64];

	g_top_line = 0;
	g_has_next = 0;
	if(0 == g_page) {
		g_has_back = 0;
	} else {
		g_has_back = 1;
	}
	// The elements are counted from 1
	sprintf(id, "%s%d_%d", g_key, g_no, g_page + 1);
	g_node = domFindTag(domRoot(), "GAMEDATA", id, 0);
	if(!g_node) {
		return;
	}

	update_text();

	new next; // is there another one?
	sprintf(id, "%s%d_%d", g_key, g_no, g_page + 2);
	next = domFindTag(domRoot(), "GAMEDATA", id, 0);
	if(next) {
		g_has_next = 1;
	}
}

// Of the movie
/* @line 816 */
start_download()
{
	new element;
	new node;
	new page;
	new i;
	new id[64];

	sprintf(id, "%s%d_%d", g_key, g_no, g_page + 1);
	page = domFindTag(domRoot(), "GAMEDATA", id, 0);
	if(!page) {
		return;
	}

	node = domFirstChild(page);
	for(i = 0; node; ) { // the MOVIE element of the shot
		domGetTagName(node, id, 64);
		if(!strcmp(id, "MOVIE")) {
			if(i == g_shot) {
				break;
			}
			i++;
		}
		node = domNext(node);
	}

	if(!node) {
		return;
	}
	// The menu goes dark, without music
	SendMessage(wndGetScene(WND_BG), TAG("DSTT"), 0, 0, 0, 0);
	domGetData(node, "dl", id, 64); // its DOWNLOAD element
	element = domFindTag(domRoot(), "DOWNLOAD", id, 1);
	open_download(element);
}

/* @line 852 */
update_text()
{
	new i;
	new node;
	new next; // not used
	new text[128];

	node = domFirstChild(g_node);
	for(i = 0; node && i < g_top_line; ) { // the lines above
		domGetTagName(node, text, 128);
		if(!strcmp(text, "LINE")) {
			i++;
		}
		node = domNext(node);
	}
	// The ones that are seen
	for(i = 0; node && i < LINE_MAX; ) {
		domGetTagName(node, text, 128);
		if(!strcmp(text, "LINE")) {
			if(!domGetData(node, _, text, 128)) {
				copy_string(text, "", 128);
			}
			SetOptionS(g_lines[i], TAG("UTF8"), text);
			i++;
		}
		node = domNext(node);
	}
	for(; i < LINE_MAX; i++) { // the last ones are empty
		SetOptionS(g_lines[i], TAG("UTF8"), "");
	}
}

// Tried up to three times, then the texture of the grid; gives height / width
/* @line 884 */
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
