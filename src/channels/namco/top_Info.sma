// top_Info.bnx: Small 2.1.0, sc -d1 -t0 -\ -C+ -P+ -;+ KIT=7
// The news: a list of titles, each with a picture that scrolls

#define WITH_WND_VAR
#include <bn>
#include "background.inc"
/* @files 1 */
#include "bgm.inc"

const LINE_MAX = 18; // on the screen
const NEWS_MAX = 40;
const TEXT_MAX = 500; // lines of all the news
const COLUMN_MAX = 17; // cells of a line
const PAGE_FRAMES = 10;

const FADE_NONE = 0;
const FADE_IN = 1;
const FADE_OUT = 2;

new g_curtain;
new g_plane; // the last one of the frame
new g_pacman;
new g_pane; // the titles, or a picture
new g_pane_back;
new g_labels[LINE_MAX];
new g_cursor;
new g_bar; // where the pane is in the whole
new g_knob;
new Float:g_knob_height;
new Float:g_knob_y;
new g_news_count;
new g_news; // the current one
new g_news_line[NEWS_MAX]; // its first line
new g_line_green[TEXT_MAX]; // always 0
new g_lines[TEXT_MAX][COLUMN_MAX];
new g_picture;
new g_picture_height;
new g_scroll; // of the picture
public Float:INTERVAL; // of the cursor

/* @line 53 */
public blinkTarget()
{
	for(;;) {
		AnimColor(Self(), 0.75, 0.75, 0.75, 0.3, INTERVAL, 0.0, ANIM_FUNC_LINEAR);
		while(AnimGetState(Self(), ANIM_COLOR) == ANIM_RUN) {
			sleep;
		}

		AnimColor(Self(), 0.75, 0.75, 0.75, 1.0, INTERVAL, 0.0, ANIM_FUNC_LINEAR);
		while(AnimGetState(Self(), ANIM_COLOR) == ANIM_RUN) {
			sleep;
		}
	}
}

/* @line 79 */
clear_messages()
{
	new msg, a, b, c, d;

	while(0 != RecvMessage(msg, a, b, c, d))
	{
	}
}

// value is added to its argument
/* @line 91 */
open_link(id[], value)
{
	new url[256];
	new arg[256];


	if(get_tag_attr("LINK", id, "href", url, 256)) {
		if(get_tag_attr("LINK", id, "arg", arg, 256)) {
			sprintf(arg, "%s=%d", arg, value);
			xmlLoadStart(url, _, arg, XMLLOAD_MAIN);
		} else {
			xmlLoadStart(url, _, _, XMLLOAD_MAIN);
		}
		wait_xml_load();
	}
}

// When there is no news
/* @line 113 */
create_empty_page()
{
	new url[256];



	new node = CreateNull(Disp2D(0));
	SetPos(node, 0.0, 0.5, 0.0, 0);
	SetScale(node, 1.0, 1.0, 1.0);



	g_curtain = CreatePlane(Disp2D(0));
	SetColor(g_curtain, 0.0, 0.0, 0.0, 1.0);
	SetPos(g_curtain, 320.0, 224.0, 0.0, 0);
	SetScale(g_curtain, 640.0, 448.0, 0.0);
	SetOptionI(g_curtain, TAG("ZSRT"), ZSORT_OVERLAY);



	if(get_tag_attr("IMG", "back", "src", url, 256)) {
		imgDecStart(url, 0, 0, -1, 100, 0);
		wait_image_decode();
		// A pattern above and below
		for(new i; i < 16; i++) {
			g_plane = CreatePlane(node);
			SetTexture(g_plane, imgTexID(), 0);
			SetColor(g_plane, 1.0, 1.0, 1.0, 1.0);
			SetPos(g_plane, 40.0 + 80.0 * (i % 8), i < 8 ? 20.0 : 428.0, 0.0, 0);
			SetScale(g_plane, 80.0, 80.0, 1.0);
			SetOptionF(g_plane, TAG("ZOFS"), 100.0);
		}
	}



	if(get_tag_attr("IMG", "noinfo", "src", url, 256)) {
		imgDecStart(url, 0, 0, -1, 100, 1);
		wait_image_decode();

		for(new i; i < 4; i++) {
			imgTrimStart(i * 160, 0, 160, 328);
			wait_image_trim();

			g_plane = CreatePlane(node);
			SetTexture(g_plane, imgTexID(), 0);
			SetColor(g_plane, 0.75, 0.75, 0.75, 1.0);
			SetPos(g_plane, 160 * (0.5 + i), 224.0, 0.0, 0);
			SetScale(g_plane, 160.0, 328.0, 1.0);
			SetOptionF(g_plane, TAG("ZOFS"), -1.0);
		}
	}


	return node;
}

// The titles, with the bar next to them
/* @line 174 */
create_page()
{
	new url[256];



	new node = CreateNull(Disp2D(0));
	SetPos(node, 0.0, 0.5, 0.0, 0);
	SetScale(node, 1.0, 1.0, 1.0);



	g_curtain = CreatePlane(Disp2D(0));
	SetColor(g_curtain, 0.0, 0.0, 0.0, 1.0);
	SetPos(g_curtain, 320.0, 224.0, 0.0, 0);
	SetScale(g_curtain, 640.0, 448.0, 0.0);
	SetOptionI(g_curtain, TAG("ZSRT"), ZSORT_OVERLAY);



	if(get_tag_attr("IMG", "back", "src", url, 256)) {
		imgDecStart(url, 0, 0, -1, 100, 0);
		wait_image_decode();
		// A pattern above and below
		for(new i; i < 16; i++) {
			g_plane = CreatePlane(node);
			SetTexture(g_plane, imgTexID(), 0);
			SetColor(g_plane, 1.0, 1.0, 1.0, 1.0);
			SetPos(g_plane, 40.0 + 80.0 * (i % 8), i < 8 ? 20.0 : 428.0, 0.0, 0);
			SetScale(g_plane, 80.0, 80.0, 1.0);
			SetOptionF(g_plane, TAG("ZOFS"), 100.0);
		}
	}



	if(get_tag_attr("IMG", "base", "src", url, 256)) {
		imgDecStart(url, 0, 0, -1, 100, 1);
		wait_image_decode();

		for(new i; i < 4; i++) {
			imgTrimStart(i * 160, 0, 160, 328);
			wait_image_trim();

			g_plane = CreatePlane(node);
			SetTexture(g_plane, imgTexID(), 0);
			SetColor(g_plane, 0.75, 0.75, 0.75, 1.0);
			SetPos(g_plane, 160 * (0.5 + i), 224.0, 0.0, 0);
			SetScale(g_plane, 160.0, 328.0, 1.0);
			SetOptionF(g_plane, TAG("ZOFS"), -1.0);
		}
	}



	g_pacman = CreatePlane(node);
	SetColor(g_pacman, 0.75, 0.75, 0.75, 0.0);
	SetPos(g_pacman, 103.0, 224.0, 0.0, 0);
	SetScale(g_pacman, 240.0, 328.0, 1.0);
	SetOptionF(g_pacman, TAG("ZOFS"), 1.0);



	g_pane = CreateNull(node);
	SetPos(g_pane, 430.0, 224.0, 0.0, 0);

	g_pane_back = CreatePlane(g_pane);
	SetPos(g_pane_back, 0.0, 0.0, 0.0, 0);
	SetScale(g_pane_back, 360.0, 296.0, 1.0);
	SetColor(g_pane_back, 0.0, 0.0, 0.0, 0.5);
	SetOptionF(g_pane_back, TAG("ZOFS"), 0.0);
	// Over the titles
	g_picture = CreatePlane(g_pane_back);
	SetPos(g_picture, 0.0, 0.0, 0.0, 0);
	SetColor(g_picture, 0.75, 0.75, 0.75, 0.0);
	SetOptionF(g_picture, TAG("ZOFS"), 1.0);


	for(new i; i < LINE_MAX; i++) {
		g_labels[i] = CreateLabel(g_pane);
		SetPos(g_labels[i], -175.0, -129.0 + 16.0 * i, 0.0, 0);
		SetColor(g_labels[i], 0.75, 0.75, 0.75, 1.0);
		SetScale(g_labels[i], 1.0, 1.0, 1.0);
		SetOptionS(g_labels[i], TAG("UTF8"), "");
		SetOptionI(g_labels[i], TAG("FSIZ"), 16);
		SetOptionI(g_labels[i], TAG("KP64"), 0);
		SetOptionF(g_labels[i], TAG("ZOFS"), 1.0);
	}

	if(get_tag_attr("IMG", "cursor", "src", url, 256)) {
		imgDecStart(url, 0, 0, -1, 100, 0);
		wait_image_decode();

		g_cursor = CreatePlane(g_pane);
		SetTexture(g_cursor, imgTexID(), 0);
		SetPos(g_cursor, -168.0, -136.0, 0.0, 0);
		SetScale(g_cursor, 0.0, 22.0, 1.0);
		SetColor(g_cursor, 1.0, 1.0, 1.0, 1.0);
		SetOptionI(g_cursor, TAG("ALPH"), BLEND_ADD);
		SetOptionF(g_cursor, TAG("ZOFS"), 2.0);

		AttachScript(g_cursor, "blinkTarget", "", "");
		SetPubVar(g_cursor, "INTERVAL", 900.0);
	}
	// The bar
	g_bar = CreatePlane(g_pane);
	SetPos(g_bar, -188.0, 0.0, 0.0, 0);
	SetScale(g_bar, 4.0, 296.0, 1.0);
	SetColor(g_bar, 0.0, 0.0, 0.0, 0.5);
	SetOptionF(g_bar, TAG("ZOFS"), 0.0);

	g_knob = CreatePlane(g_pane);
	SetPos(g_knob, -188.0, 0.0, 0.0, 0);
	SetScale(g_knob, 4.0, 1.0, 1.0);
	SetColor(g_knob, 0.5, 1.0, 1.0, 1.0);
	SetOptionI(g_knob, TAG("ALPH"), BLEND_ADD);
	SetOptionF(g_knob, TAG("ZOFS"), 1.0);


	return node;
}

// Splits the titles into lines
/* @line 301 */
read_news()
{
	new text[256];
	new node;



	g_news = 0;
	g_news_count = 0;
	if(0 != (node = domFirstChild(domRoot(), "INFORMATION"))) {
		do {
			g_news_count++;
		} while(0 != (node = domNext(node, "INFORMATION")));
	} else {
		return;
	}


	new line;

	for(new i; i < g_news_count; i++) {
		g_news_line[i] = line;


		sprintf(text, "%d", i + 1);
		if(domGetData(domFindTag(domRoot(), "INFORMATION", text, 0), "", text, 256)) {
			new start;
			new end;
			while(-1 != (end = find_substring(text, "\n", start))) { // a line of the element
				g_line_green[line] = 0; copy_substring(g_lines[line++], 0, text, start, end - start, COLUMN_MAX);
				start = end + 1;
			}

			g_line_green[line] = 0; copy_substring(g_lines[line++], 0, text, start, -1, COLUMN_MAX);
		}

		// An empty one after each title
		g_line_green[line] = 0; sprintf(g_lines[line++], "\n");
	}

	// The last one can go to the top
	for(new i; i < LINE_MAX; i++) {
		g_line_green[line] = 0; sprintf(g_lines[line++], "\n");
	}
}

// LINE_MAX lines from this one; fade: FADE_*
/* @line 351 */
show_lines(first, fade)
{
	new Float:r;
	new Float:g;
	new Float:b;


	g_knob_height = 296.0 * 18.0 / (g_news_line[g_news_count - 1] + LINE_MAX);
	g_knob_y = -148.0 + g_knob_height / 2.0 + first * g_knob_height / 18.0;

	SetPos(g_knob, -188.0, g_knob_y, 0.0, 0);
	SetScale(g_knob, 4.0, g_knob_height, 1.0);
	switch(fade) {
		case FADE_IN: { AnimColor(g_knob, 0.5, 1.0, 1.0, 1.0, 300.0, 0.0, ANIM_FUNC_LINEAR); }
		case FADE_OUT: { AnimColor(g_knob, 0.5, 1.0, 1.0, 0.0, 300.0, 0.0, ANIM_FUNC_LINEAR); }
	}

	for(new i; i < LINE_MAX; i++)
	{
		if(g_line_green[first]) { // never reached
			r = 0.5 * 0.75; g = 1.0 * 0.75; b = 0.5 * 0.75;
		} else {
			r = 1.0 * 0.75; g = 1.0 * 0.75; b = 1.0 * 0.75;
		}
		switch(fade) {

			case FADE_NONE: { SetColor(g_labels[i], r, g, b, 1.0); }

			case FADE_IN: {
				SetColor(g_labels[i], r, g, b, 0.0);
				AnimColor(g_labels[i], r, g, b, 1.0, 300.0, 0.0, ANIM_FUNC_LINEAR);
			}

			case FADE_OUT: {
				SetColor(g_labels[i], r, g, b, 1.0);
				AnimColor(g_labels[i], r, g, b, 0.0, 300.0, 0.0, ANIM_FUNC_LINEAR);
			}
		}
		SetOptionS(g_labels[i], TAG("UTF8"), g_lines[first]);
		first++;
	}
}

/* @line 398 */
load_picture()
{
	new text[256];
	new node;

	sprintf(text, "%d", g_news + 1);
	if(0 != (node = domFindTag(domRoot(), "INFORMATION", text, 0))) {
		domGetData(node, "src", text, 256);

		imgDecStart(text, 0, 0, -1, 100, 1);
		wait_image_decode();
	}

	g_picture_height = imgHeight();
	g_scroll = 0;
}

// The part of it that is seen; fade: FADE_*
/* @line 419 */
show_picture(fade)
{
	g_knob_height = 296.0 * 296.0 / g_picture_height;
	g_knob_y = -148.0 + g_knob_height / 2.0 + 296.0 * g_scroll / g_picture_height;

	SetPos(g_knob, -268.0, g_knob_y, 0.0, 0);
	SetScale(g_knob, 4.0, g_knob_height, 1.0);
	switch(fade) {
		case FADE_IN: { AnimColor(g_knob, 0.5, 1.0, 1.0, 1.0, 300.0, 0.0, ANIM_FUNC_LINEAR); }
		case FADE_OUT: { AnimColor(g_knob, 0.5, 1.0, 1.0, 0.0, 300.0, 0.0, ANIM_FUNC_LINEAR); }
	}


	imgTrimStart(0, g_scroll, 440, 296);
	wait_image_trim();
	SetTexture(g_picture, imgTexID(), 0);

	switch(fade) {
		case FADE_IN: { AnimColor(g_picture, 0.75, 0.75, 0.75, 1.0, 300.0, 0.0, ANIM_FUNC_LINEAR); }
		case FADE_OUT: { AnimColor(g_picture, 0.75, 0.75, 0.75, 0.0, 300.0, 0.0, ANIM_FUNC_LINEAR); }
	}

	set_pad_help((0 == g_scroll ? 0 : PADHELP_L1) | PADHELP_CROSS | (g_scroll == g_picture_height - 296 ? 0 : PADHELP_R1));
}

// From the titles to a picture and back: it is wider
/* @line 452 */
turn_pane()
{
	static wide;


	AnimColor(g_bar, 0.0, 0.0, 0.0, 0.0, 300.0, 0.0, ANIM_FUNC_LINEAR);
	AnimColor(g_pane_back, 0.0, 0.0, 0.0, 0.0, 300.0, 0.0, ANIM_FUNC_LINEAR);
	while(AnimGetState(g_pane_back, ANIM_COLOR)) {
		sleep;
	}


	if(wide) {
		SetPos(g_pane_back, 0.0, 0.0, 0.0, 0);
		SetScale(g_pane_back, 360.0, 296.0, 1.0);
		SetPos(g_bar, -188.0, 0.0, 0.0, 0);
	} else {
		SetPos(g_pane_back, -40.0, 0.0, 0.0, 0);
		SetScale(g_pane_back, 440.0, 296.0, 1.0);
		SetPos(g_bar, -268.0, 0.0, 0.0, 0);
	}


	AnimColor(g_pane_back, 0.0, 0.0, 0.0, 0.5, 300.0, 0.0, ANIM_FUNC_LINEAR);
	AnimColor(g_bar, 0.0, 0.0, 0.0, 0.5, 300.0, 0.0, ANIM_FUNC_LINEAR);
	while(AnimGetState(g_pane_back, ANIM_COLOR)) {
		sleep;
	}

	wide = ~wide;
}

/* @line 487 */
open_curtain()
{
	AnimColor(g_curtain, 0.0, 0.0, 0.0, 0.0, 900.0, 0.0, ANIM_FUNC_LINEAR);
	wait_ms(900);
}

/* @line 493 */
close_curtain()
{
	AnimColor(g_curtain, 0.0, 0.0, 0.0, 1.0, 900.0, 0.0, ANIM_FUNC_LINEAR);
	wait_ms(900);
}

// PADHELP_* bits
/* @line 502 */
set_pad_help(buttons)
{
	SetSystemParam(SYS_PADHELP, buttons);
}

/* @line 507 */
hide_pad_help()
{
	SetSystemParam(SYS_PADHELP, 0);
}

/* @line 515 */
show_cursor()
{
	AnimScale(g_cursor, 20.0, 22.0, 1.0, 60.0, 0.0, ANIM_FUNC_LINEAR);
}

/* @line 520 */
hide_cursor()
{
	AnimScale(g_cursor, 0.0, 22.0, 1.0, 30.0, 0.0, ANIM_FUNC_LINEAR);
}

/* @line 528 */
show_pacman()
{
	AnimColor(g_pacman, 0.75, 0.75, 0.75, 1.0, 300.0, 0.0, ANIM_FUNC_LINEAR);
}

/* @line 533 */
hide_pacman()
{
	AnimColor(g_pacman, 0.75, 0.75, 0.75, 0.0, 300.0, 0.0, ANIM_FUNC_LINEAR);
}

/* @line 538 */
load_pacman(number)
{
	new url[256];

	if(get_tag_attr("IMG", "pacman", "src", url, 256)) {
		sprintf(url, "%s%02d.png", url, number);
		imgDecStart(url, 0, 0, -1, 100, 0);
		wait_image_decode();
		SetTexture(g_pacman, imgTexID(), 0);
	}
}

// The news of the title: a picture as long as it needs
/* @line 554 */
open_picture()
{
	hide_pad_help();
	hide_cursor();
	hide_pacman();
	show_lines(g_news_line[g_news], FADE_OUT);
	turn_pane();
	load_pacman(random(4) + 2); // one of four
	show_pacman();
	load_picture();
	show_picture(FADE_IN);

	for(;;) {
		new held;
		new pressed;
		new stick;
		PadState(held, pressed);
		PadAnalog(stick);

		if(held & (PAD_UP | PAD_DOWN) || 0 != stick) {
			new step;

			if(held & PAD_UP) { step = -3; }
			else if(held & PAD_DOWN) { step = 3; } else {
				step = stick / 5;
			}
			g_scroll = clamp(g_scroll + step, 0, g_picture_height - 296);
			show_picture(FADE_NONE);
		}
		// A page
		if(pressed & (PAD_L1 | PAD_R1)) {
			new step;

			if(pressed & PAD_R1) { step = 28; }
			else if(pressed & PAD_L1) { step = -28; }

			for(new i; i < PAGE_FRAMES; i++) {
				g_scroll = clamp(g_scroll + step, 0, g_picture_height - 296);
				show_picture(FADE_NONE);
				sleep;
			}
		}

		if(pressed & PAD_CROSS) {
			play_se(SE_ITEM_CANCEL, SE_VOLUME);
			break;
		}

		clear_messages();
		sleep;
	}

	show_picture(FADE_OUT);
	hide_pad_help();
	hide_pacman();
	turn_pane();
	load_pacman(0);
	show_pacman();
	show_lines(g_news_line[g_news], FADE_IN);
	show_cursor();
	set_pad_help(PADHELP_CIRCLE | PADHELP_CROSS);
}

/* @line 621 */
main()
{
	new node;



	load_background("bg");
	load_sounds();


	read_news();
	// Nothing to read
	if(0 == g_news_count) {
		node = create_empty_page();
		open_curtain();
		set_pad_help(PADHELP_CROSS);

		for(;;) {
			new pressed;
			PadState(_, pressed);

			if(pressed & PAD_CROSS) {
				play_se(SE_ITEM_CANCEL, SE_VOLUME);
				break;
			}

			clear_messages();
			sleep;
		}

		hide_pad_help();
		close_curtain();
	}
	else {
		node = create_page();
		show_lines(g_news_line[g_news], FADE_IN);

		load_pacman(0);
		show_pacman();
		open_curtain();
		show_cursor();
		set_pad_help(PADHELP_CIRCLE | PADHELP_CROSS);




		for(;;) {
			new pressed;
			PadState(_, pressed);

			if(pressed & PAD_UP) {
				if(g_news > 0) {
					hide_cursor();
					play_se(SE_ITEM_MOVE, SE_VOLUME);
					for(new i = g_news_line[g_news]; i >= g_news_line[g_news - 1]; i--) { // up to the title before
						show_lines(i, FADE_NONE);
						sleep;
					}
					g_news--;
					show_cursor();
				}
			}

			if(pressed & PAD_DOWN) {
				if(g_news < g_news_count - 1) {
					hide_cursor();
					play_se(SE_ITEM_MOVE, SE_VOLUME);
					for(new i = g_news_line[g_news]; i <= g_news_line[g_news + 1]; i++) { // down to the next one
						show_lines(i, FADE_NONE);
						sleep;
					}
					g_news++;
					show_cursor();
				}
			}

			if(pressed & PAD_CIRCLE) {
				play_se(SE_ITEM_DECIDE, SE_VOLUME);
				open_picture();
			}

			if(pressed & PAD_CROSS) {
				play_se(SE_ITEM_CANCEL, SE_VOLUME);
				break;
			}

			clear_messages();
			sleep;
		}


		hide_pad_help();
		hide_pacman(); wait_ms(300);
		load_pacman(1); // it says goodbye
		show_pacman(); wait_ms(600);
		close_curtain();
	}

	Destroy(node);
	open_link("back", 0);
}
