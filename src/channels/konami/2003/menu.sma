// 2003/menu.bnx: Small 2.1.0, sc -d0 -t0 -\ -C+ -P+ -;+ KIT=7
// The menus of 2003: groups of TEXT elements, "mainmenu", "submenu00", ...; the mascot reads the public variables

#include <bn>
#include "tm2.inc"
#include "bbml/download.inc"
#include "image.inc"
#include "component.inc"
#include "konami.inc"

// What the menu shows
const STATE_NONE = 0;
const STATE_MAIN = 1;
const STATE_SUB = 2;
const STATE_CONFIRM = 3; // a download

const MAIN_MAX = 5;
const SUB_MAX = 6;
const ANSWER_MAX = 3;
const TOPIC_LINE_MAX = 15;
const GLOW_MAX = 16;
const BLINK_TIME = 50; // frames

// Items of the main menu
const ITEM_INFO = 0;
const ITEM_GAME = 2;
const ITEM_PLAY = 3;

const MENU_X = 142; // middle of the menus
const MAIN_Y = 146;
const Float:MAIN_STEP = 52.0;
const Float:MAIN_Z = -70.0;
const PAGE_Y = 196; // number of the page
const SUB_Y = 220;
const QUESTION_Y = 260;
const ANSWER_Y = 292;
const Float:TEXT_X = 280.0;
const Float:TEXT_Y = 90.0;

// Sounds of the channel (soundSePlay)
const KSE_CANCEL = 60;
const KSE_REFUSED = 62;
const KSE_DECIDE = 64;
const KSE_CURSOR = 65;

public manager; // the script that started this one
new g_first_answer = 1;
new g_state; // STATE_*
new g_main; // item of the main menu
new g_sub; // item of the page
new g_answer; // 1 yes, 2 no
new g_page;
new g_page_top; // its first item
new g_page_count;
new g_has_pictures; // of the item: opt="pic"
new g_text_only; // opt="info"
new g_help; // PADHELP_*
new g_page_help; // the same, for the pages
new g_main_count;
new g_sub_count; // on the page
new g_main_enabled[MAIN_MAX];
new g_sub_labels[SUB_MAX];
new g_sub_enabled[SUB_MAX];
new g_answer_labels[ANSWER_MAX]; // a question, yes and no
new g_page_label;
new g_page_arrows;
new g_note1; // two lines about the item
new g_note2;
new Float:g_note_color[3];
new g_font_size = 16;
new Float:g_item_color[3] = {1.0, 1.0, 1.0};
new g_narrow_arg[] = "w=90"; // of rescale_label_main
new g_wide_arg[] = "w=135";
new Float:g_pink[4]; // not read
new Float:g_yellow[4]; // not read
new Float:g_blue[4]; // not read
new g_topic_lines[TOPIC_LINE_MAX];
new g_main_planes[MAIN_MAX];
new g_main_focus;
// Focus of the main menu: its place, its item and whether there is one
public top_menu_focus_x;
public top_menu_focus_y;
public top_menu_focus_num;
public top_menu_focus_used;
// Of the pages
public sub_menu_focus_x;
public sub_menu_focus_y;
public sub_menu_focus_num;
public sub_menu_focus_used;
// Not used
public dl_menu_focus_x;
public dl_menu_focus_y;
public dl_menu_focus_num;
public dl_menu_focus_used;
public s_MascotUsed; // the mascot is on
new g_glow[GLOW_MAX]; // of the focus, when it is chosen
new g_sub_focus;
new g_main_textures[MAIN_MAX];
new g_main_focus_texture;
new g_sub_focus_texture;
new g_blink; // frame of the focus
new g_left_texture; // the arrows of the pages
new g_right_texture;
new g_both_texture;
new g_arrows_width;
new g_arrows_height;

// Out of the screen
create_main_menu()
{
	new i;

	for(i = 0; i < MAIN_MAX; i++) {
		g_main_planes[i] = CreatePlane(Disp2D(0));
		SetTexture(g_main_planes[i], g_main_textures[i], 0);
		SetPos(g_main_planes[i], -300.0, float(MAIN_Y) + MAIN_STEP * i, MAIN_Z, 0);

		SetScale(g_main_planes[i], 280.0, 56.0, 1.0);
		SetColor(g_main_planes[i], 1.0, 1.0, 1.0, 0.0);
		SetOptionI(g_main_planes[i], TAG("ALPH"), BLEND_ALPHA);
		SetOptionI(g_main_planes[i], TAG("FDEG"), 0);
		SetOptionI(g_main_planes[i], TAG("ZSRT"), ZSORT_NONE);
		SetOptionF(g_main_planes[i], TAG("ZOFS"), 5.0);
	}
}

create_main_focus()
{
	g_main_focus = CreatePlane(Disp2D(0));
	SetTexture(g_main_focus, g_main_focus_texture, 0);
	SetPos(g_main_focus, float(MENU_X), float(MAIN_Y) + MAIN_STEP * g_main, MAIN_Z, 0);
	SetRot(g_main_focus, 0.0, 0.3 * g_pi, 0.0, 0, 0);
	SetScale(g_main_focus, 1.0, 1.0, 1.0);
	SetLocalScale(g_main_focus, 280.0, 56.0, 1.0);
	SetColor(g_main_focus, 1.0, 1.0, 1.0, 0.0);
	SetOptionI(g_main_focus, TAG("ALPH"), BLEND_ALPHA);
	SetOptionI(g_main_focus, TAG("FDEG"), 0);
	SetOptionI(g_main_focus, TAG("ZSRT"), ZSORT_NONE);
	SetOptionF(g_main_focus, TAG("ZOFS"), 4.0);
	{
		new i;
		for(i = 0; i < GLOW_MAX; i++) {
			g_glow[i] = CreatePlane(Disp2D(0));
			SetTexture(g_glow[i], g_main_focus_texture, 0);
			SetPos(g_glow[i], float(MENU_X), float(MAIN_Y) + MAIN_STEP * g_main, MAIN_Z, 0);
			SetRot(g_glow[i], 0.0, 0.3 * g_pi, 0.0, 0, 0);
			SetScale(g_glow[i], 280.0 + 4.0 * i, 56.0 + 4.0 * i, 1.0);
			SetColor(g_glow[i], 1.0, 1.0, 1.0, 0.0);
			SetOptionI(g_glow[i], TAG("ALPH"), BLEND_ALPHA);
			SetOptionI(g_glow[i], TAG("FDEG"), 0);
			SetOptionI(g_glow[i], TAG("ZSRT"), ZSORT_NONE);
			SetOptionF(g_glow[i], TAG("ZOFS"), 4.0);
		}
	}

	g_blink = 0;
}

create_sub_focus()
{
	g_sub_focus = CreatePlane(Disp2D(0));
	SetTexture(g_sub_focus, g_sub_focus_texture, 0);
	SetPos(g_sub_focus, float(MENU_X), float(SUB_Y) + 26.0 * g_sub, 0.0, 0);
	SetScale(g_sub_focus, 176.0, 20.0, 1.0);
	SetColor(g_sub_focus, 1.0, 1.0, 1.0, 0.0);
	SetOptionI(g_sub_focus, TAG("ALPH"), BLEND_ALPHA);
	SetOptionI(g_sub_focus, TAG("FDEG"), 0);
	SetOptionI(g_sub_focus, TAG("ZSRT"), ZSORT_NONE);
	SetOptionF(g_sub_focus, TAG("ZOFS"), 4.0);
}

destroy_main_item(index)
{
	if(IsValidObject(g_main_planes[index])) { Destroy(g_main_planes[index]); }
}

destroy_main_focus()
{
	if(IsValidObject(g_main_focus)) {
		Destroy(g_main_focus);
		printf("TOPMENU FOCUS OBJ DESTROY\n");
	}

	new i;
	for(i = 0; i < GLOW_MAX; i++) {
		if(IsValidObject(g_glow[i])) { Destroy(g_glow[i]); }
	}
}

new g_thumb; // the script thumb
new g_thumb_main = -1; // its item
new g_thumb_sub = -1;

destroy_sub_focus()
{
	if(IsValidObject(g_sub_focus)) { Destroy(g_sub_focus); }
}

// The item with the focus is full
show_main_item()
{
	new i;

	for(i = 0; i < MAIN_MAX; i++) {
		if(i == g_main) {
			SetColor(g_main_planes[i], 1.0, 1.0, 1.0, 1.0);
		} else {
			SetColor(g_main_planes[i], 1.0, 1.0, 1.0, 0.3);
		}
	}
}

move_main_focus()
{
	new i;

	for(i = 0; i < MAIN_MAX; i++) {
		SetColor(g_main_planes[i], 1.0, 1.0, 1.0, 0.3);
	}
	g_blink = 0;
	SetColor(g_main_focus, 1.0, 1.0, 1.0, 0.2); // fainter while it moves
	AnimMoveLine(g_main_focus, float(MENU_X), float(MAIN_Y) + MAIN_STEP * g_main, MAIN_Z, 100.0, 0.0,
			ANIM_FUNC_ANGULER);
	wait_ms(100);
	SetColor(g_main_focus, 1.0, 1.0, 1.0, 0.4);

	for(i = 0; i < GLOW_MAX; i++) {
		SetPos(g_glow[i], float(MENU_X), float(MAIN_Y) + MAIN_STEP * g_main, MAIN_Z, 0);
	}

	// For the mascot
	top_menu_focus_x = MENU_X;
	top_menu_focus_y = g_main * 52 + MAIN_Y;
	top_menu_focus_num = g_main;
}

blink_main_focus()
{
	new Float:alpha;
	new Float:r, Float:g, Float:b;

	GetColor(g_main_focus, r, g, b, alpha);
	if(alpha < 0.4) { // it has moved: up to 0.4, then between 0.4 and 0.8
		alpha = alpha + 0.4 / float(BLINK_TIME);
		g_blink = 0;
	} else if(g_blink < BLINK_TIME) {
		alpha = 0.4 + 0.4 * float(g_blink) / float(BLINK_TIME);
	} else {
		alpha = 0.8 - 0.4 * float(g_blink - BLINK_TIME) / float(BLINK_TIME);
	}

	SetColor(g_main_focus, 1.0, 1.0, 1.0, alpha);

	g_blink++;
	if(g_blink >= 2 * BLINK_TIME) {
		g_blink = 0;
	}
}

move_sub_focus()
{
	AnimMoveLine(g_sub_focus, float(MENU_X), float(SUB_Y) + 26.0 * g_sub, 0.0, 100.0, 0.0, ANIM_FUNC_ANGULER);
	wait_ms(100);

	// For the mascot
	sub_menu_focus_x = MENU_X;
	sub_menu_focus_y = g_sub * 26 + SUB_Y;
	sub_menu_focus_num = g_sub;
}

move_answer_focus()
{
	AnimMoveLine(g_sub_focus, float(MENU_X), float(ANSWER_Y) + 26.0 * (g_answer - 1), 0.0, 100.0, 0.0,
			ANIM_FUNC_ANGULER);
	wait_ms(100);

	// For the mascot
	sub_menu_focus_x = MENU_X;
	sub_menu_focus_y = (g_answer - 1) * 26 + ANSWER_Y;
	sub_menu_focus_num = g_answer;
}

// The picture of the item
show_thumb(main, sub)
{
	if(g_thumb_main == main && g_thumb_sub == sub) { return; } // it is there already
	g_thumb_main = main;
	g_thumb_sub = sub;

	if(IsValidObject(g_thumb)) { Destroy(g_thumb); }

	new text[64], url[64];
	sprintf(text, "submenu%02d", main);
	get_group_tag_attr("IMG", text, sub, "src", url, 64);
	sprintf(text, "path=%s", url);

	g_thumb = CreatePlane3x3(Disp2D(0));
	SetColor(g_thumb, 1.0, 1.0, 1.0, 0.0);
	AttachScript(g_thumb, _, "thumb", text);
	return;
}

destroy_thumb()
{
	if(IsValidObject(g_thumb)) { Destroy(g_thumb); }
	g_thumb_main = -1;
	g_thumb_sub = -1;
}

// A page of text of the menu INFO
show_topic(index)
{
	new i;
	new text[64];
	new id[2];

	for(i = 0; i < TOPIC_LINE_MAX; i++) {
		if(IsValidObject(g_topic_lines[i])) { Destroy(g_topic_lines[i]); }

		g_topic_lines[i] = CreateLabel(Self());
		SetPos(g_topic_lines[i], TEXT_X + 8.0, TEXT_Y + 8.0 + 16.0 * i, 0.0, 0);
		SetColor(g_topic_lines[i], 0.0, 0.0, 0.0, 0.0);
		SetOptionI(g_topic_lines[i], TAG("HALN"), 4); // as ALIGN_LEFT
		SetOptionI(g_topic_lines[i], TAG("VALN"), ALIGN_TOP);
		SetOptionI(g_topic_lines[i], TAG("FSIZ"), 16);
		SetOptionF(g_topic_lines[i], TAG("ZOFS"), 21.0);
		// Attributes note1, note2, ...
		sprintf(id, "note%d", i + 1);
		get_group_tag_attr("TEXT", "topics", index, id, text, 64);
		SetOptionS(g_topic_lines[i], TAG("UTF8"), text);
	}
	fade_topic(1.0, 100.0, 200.0);
	return;
}

destroy_topic()
{
	new i;

	for(i = 0; i < TOPIC_LINE_MAX; i++) {
		if(IsValidObject(g_topic_lines[i])) { Destroy(g_topic_lines[i]); }
	}
}

fade_topic(Float:alpha, Float:duration, Float:delay)
{
	new i;
	for(i = 0; i < TOPIC_LINE_MAX; i++) {
		AnimColor(g_topic_lines[i], g_note_color[0], g_note_color[1], g_note_color[2], alpha, duration, delay,
				ANIM_FUNC_LINEAR);
	}
}

// Until cross: the picture of the item, over all
show_picture()
{
	new width, height;
	new plane = CreatePlane3x3(Self());
	new url[64];
	new group[64];

	new defocus = CreateDefocus(Self()); // blurs what is behind

	SetColor(defocus, 1.0, 1.0, 1.0, 0.0);
	SetOptionI(defocus, TAG("LEVL"), 3);
	SetOptionF(defocus, TAG("ZOFS"), 31.0);
	AnimColor(defocus, 0.7, 0.7, 0.7, 1.0, 200.0, 0.0, ANIM_FUNC_LINEAR);

	SetColor(plane, 1.0, 1.0, 1.0, 0.0);
	SetOptionI(plane, TAG("ZSRT"), ZSORT_OVERLAY);

	sprintf(group, "submenu%02d_pic", g_main);
	get_group_tag_attr("IMG", group, g_sub + g_page_top, "src", url, 64);

	if(load_image(url, width, height) == -1) { return -1; }

	SetScale(plane, float(width), float(height), 1.0);
	SetTexture(plane, imgTexID(), 0);
	SetColor(plane, 1.0, 1.0, 1.0, 1.0);
	// From the left
	SetPos(plane, -320.0, 223.0, 0.0, 0);

	SetSystemParam(SYS_PADHELP, PADHELP_CROSS);

	AnimMoveLine(plane, 320.0, 223.0, 0.0, 350.0, 0.0, ANIM_FUNC_ANGULER);

	for(;;) {
		new pressed;
		PadState(_, pressed);
		if(pressed & PAD_CROSS) {
			sndSePlay(SE_CANCEL);
			break;
		}
		sleep;
	}

	SetSystemParam(SYS_PADHELP, g_help | g_page_help);
	AnimColor(defocus, 0.85, 0.85, 0.85, 0.0, 200.0, 0.0, ANIM_FUNC_LINEAR);
	AnimMoveLine(plane, 324.0 + SCREEN_WIDTH, 224.0, 0.0, 350.0, 0.0, ANIM_FUNC_ANGULER); // to the right
	wait_ms(350);
	Destroy(defocus);
	Destroy(plane);
	return 0;
}

close_confirm()
{
	for(new i; i < ANSWER_MAX; i++) {
		if(0 == i) {
			AnimMoveLine(g_answer_labels[i], float(MENU_X), float(QUESTION_Y), 0.0, 200.0, 0.0, ANIM_FUNC_ANGULER);
		} else {
			AnimMoveLine(g_answer_labels[i], float(MENU_X), float(ANSWER_Y) + (i - 1) * 26, 0.0, 200.0, 0.0,
					ANIM_FUNC_ANGULER);
		}
		AnimColor(g_answer_labels[i], g_item_color[0], g_item_color[1], g_item_color[2], 0.0, 100.0, 0.0,
				ANIM_FUNC_LINEAR);
	}

	SetColor(g_sub_focus, 1.0, 1.0, 1.0, 0.0);

	wait_ms(300);

	for(new j; j < ANSWER_MAX; j++) {
		Destroy(g_answer_labels[j]);
	}

	g_state = STATE_NONE;
}

open_confirm()
{
	new i;

	const MOVE_TIME = 200;
	const FADE_TIME = 60;
	const STEP_TIME = 80;

	for(i = 0; i < ANSWER_MAX; i++) {
		if(0 == i) {
			SetPos(g_answer_labels[i], float(MENU_X), float(QUESTION_Y), 0.0, 0);
			AnimMoveLine(g_answer_labels[i], float(MENU_X), float(QUESTION_Y), 0.0, float(MOVE_TIME),
					i * float(STEP_TIME), ANIM_FUNC_ANGULER);
		} else {
			SetPos(g_answer_labels[i], float(MENU_X), float(ANSWER_Y) + (i - 1) * 26, 0.0, 0);
			AnimMoveLine(g_answer_labels[i], float(MENU_X), float(ANSWER_Y) + (i - 1) * 26, 0.0,
					float(MOVE_TIME), i * float(STEP_TIME), ANIM_FUNC_ANGULER);
		}

		SetColor(g_answer_labels[i], g_item_color[0], g_item_color[1], g_item_color[2], 0.0);

		AnimColor(g_answer_labels[i], g_item_color[0], g_item_color[1], g_item_color[2], 1.0, float(FADE_TIME),
				i * float(STEP_TIME) + float(MOVE_TIME), ANIM_FUNC_LINEAR);
	}

	wait_ms((ANSWER_MAX - 1) * STEP_TIME + FADE_TIME + MOVE_TIME);

	SetPos(g_sub_focus, float(MENU_X), float(ANSWER_Y) + (g_answer - 1) * 26, 0.0, 0);
	AnimColor(g_sub_focus, 1.0, 1.0, 1.0, 0.5, float(FADE_TIME), 0.0, ANIM_FUNC_LINEAR);
	wait_ms((ANSWER_MAX - 1) * STEP_TIME + FADE_TIME + MOVE_TIME);

	g_state = STATE_CONFIRM;

	// For the mascot
	sub_menu_focus_x = MENU_X;
	sub_menu_focus_y = (g_answer - 1) * 26 + ANSWER_Y;
	sub_menu_focus_num = g_answer;
	sub_menu_focus_used = 1;
}

create_confirm()
{
	new i;
	new last_label;

	g_answer_labels[i] = CreateLabel(Self());
	{
		new text[64]; // the question

		SetPos(g_answer_labels[i], 0.0, 0.0, 0.0, 0);
		SetColor(g_answer_labels[i], 1.0, 1.0, 1.0, 0.0);
		get_group_tag_attr("TEXT", "dl_confirm", i, "head", text, 64);
		SetOptionS(g_answer_labels[i], TAG("UTF8"), text);
		SetOptionI(g_answer_labels[i], TAG("HALN"), ALIGN_CENTER);
		SetOptionI(g_answer_labels[i], TAG("VALN"), ALIGN_CENTER);
		SetOptionI(g_answer_labels[i], TAG("FSIZ"), g_font_size);
		SetOptionF(g_answer_labels[i], TAG("ZOFS"), 1.0);

		AttachScript(g_answer_labels[i], "rescale_label_main", _, g_wide_arg);
	}
	// Yes and no
	for(i = 1; i < ANSWER_MAX; i++) {
		g_answer_labels[i] = CreateLabel(Self());

		new text[64];

		SetPos(g_answer_labels[i], 0.0, 0.0, 0.0, 0);
		SetColor(g_answer_labels[i], 1.0, 1.0, 1.0, 0.0);
		get_group_tag_attr("TEXT", "dl_confirm", i, "head", text, 64);
		SetOptionS(g_answer_labels[i], TAG("UTF8"), text);
		SetOptionI(g_answer_labels[i], TAG("HALN"), ALIGN_CENTER);
		SetOptionI(g_answer_labels[i], TAG("VALN"), ALIGN_CENTER);
		SetOptionI(g_answer_labels[i], TAG("FSIZ"), g_font_size);
		SetOptionF(g_answer_labels[i], TAG("ZOFS"), 1.0);

		AttachScript(g_answer_labels[i], "rescale_label_main", _, g_narrow_arg);
		last_label = g_answer_labels[i];
	}

	// Until the last one has its size
	while(ScriptState(last_label) == SCRIPT_RUNNING) { sleep; }
	g_answer = g_first_answer;
}

update_page_number()
{
	if(IsValidObject(g_page_label)) {
		new text[64];
		if(g_page_count > 9) {
			sprintf(text, "%02d/%02d", g_page + 1, g_page_count);
		} else {
			sprintf(text, "%2d/%2d", g_page + 1, g_page_count);
		}
		SetOptionS(g_page_label, TAG("UTF8"), text);
		// Where one can go
		if(0 == g_page) {
			g_page_help = PADHELP_R1;
			SetTexture(g_page_arrows, g_right_texture, 0);
		} else if(g_page == g_page_count - 1) {
			g_page_help = PADHELP_L1;
			SetTexture(g_page_arrows, g_left_texture, 0);
		} else {
			g_page_help = PADHELP_L1 | PADHELP_R1;
			SetTexture(g_page_arrows, g_both_texture, 0);
		}
		SetSystemParam(SYS_PADHELP, g_help | g_page_help);
		SetColor(g_page_arrows, 1.0, 1.0, 1.0, 1.0);

		Abort(g_page_arrows);
		AttachScript(g_page_arrows, "pageno_blinkd_main");
	}
}

create_page_number()
{
	if(!IsValidObject(g_page_label)) {
		g_page_label = CreateLabel(Self());
		SetPos(g_page_label, float(MENU_X), float(PAGE_Y), 0.0, 0);
		SetColor(g_page_label, 1.0, 1.0, 1.0, 0.0);
		SetOptionI(g_page_label, TAG("HALN"), ALIGN_CENTER);
		SetOptionI(g_page_label, TAG("VALN"), ALIGN_CENTER);
		SetOptionI(g_page_label, TAG("FSIZ"), 14);
		SetOptionF(g_page_label, TAG("ZOFS"), 1.0);

		g_page_arrows = CreatePlane3x3(g_page_label);
		SetPos(g_page_arrows, 0.0, 0.0, 0.0, 0);
		SetLocalScale(g_page_arrows, float(g_arrows_width), float(g_arrows_height), 1.0);
		SetColor(g_page_arrows, 1.0, 1.0, 1.0, 0.0);
		AttachScript(g_page_arrows, "pageno_blinkd_main");

		update_page_number();
		SetColor(g_page_arrows, 1.0, 1.0, 1.0, 0.0); // not shown yet
	}
}

// The script of the arrows
public pageno_blinkd_main()
{
	for(;;) {
		SetPos(Self(), 0.0, 0.0, 0.0, 0);
		wait_ms(1000);
		SetPos(Self(), 1000.0, 0.0, 0.0, 0);
		wait_ms(500);
	}
}

fade_page_number(Float:alpha, Float:duration, Float:delay)
{
	if(IsValidObject(g_page_label)) {
		AnimColor(g_page_label, 1.0, 1.0, 1.0, alpha, duration, delay, ANIM_FUNC_LINEAR);
		AnimColor(g_page_arrows, 1.0, 1.0, 1.0, alpha, duration, delay, ANIM_FUNC_LINEAR);
	}
}

destroy_page_number()
{
	if(IsValidObject(g_page_label)) {
		Destroy(g_page_label);
	}
}

// The items of a page: the ones up to an attribute "ff"
create_sub_menu(main, page)
{
	new i;
	new last_label;
	new group[64];

	sub_menu_focus_used = 1;

	get_group_tag_attr("TEXT", "mainmenu", g_main, "opt", group, 64);
	if(!strcmp(group, "pic")) { // what circle does in it
		g_has_pictures = 1;
		g_text_only = 0;
		g_help = PADHELP_CIRCLE | PADHELP_CROSS;
	} else if(!strcmp(group, "info")) {
		g_has_pictures = 0;
		g_text_only = 1;
		g_help = PADHELP_CROSS;
	} else {
		g_has_pictures = 0;
		g_text_only = 0;
		g_help = PADHELP_CIRCLE | PADHELP_CROSS;
	}
	g_page_help = 0;

	sprintf(group, "submenu%02d", main);
	g_sub_count = count_group_tags("TEXT", group);

	new ends_page[64];
	new first;
	new count;
	new page_items;
	// Looks for the page and counts them
	g_page_count = 0;
	for(i = 0; i < g_sub_count; i++) {
		count++;
		new ends = get_group_tag_attr("TEXT", group, i, "ff", ends_page, 64);
		if(i == g_sub_count - 1) { ends = 1; }

		if(ends) {
			if(page == g_page_count) {
				g_page_top = first;
				page_items = count;
			}
			g_page_count++;
			first = i + 1;
			count = 0;
		}
	}
	g_sub_count = page_items;

	if(g_sub > g_sub_count - 1) {
		g_sub = g_sub_count - 1;
	}

	for(i = 0; i < g_sub_count; i++) {
		if(!IsValidObject(g_sub_labels[i])) {
			g_sub_labels[i] = CreateLabel(Self());

			new text[64]; // can it be chosen
			get_group_tag_attr("TEXT", group, i + g_page_top, "sw", text, 64);
			if(!strcmp(text, "off")) {
				g_sub_enabled[i] = 0;
			} else {
				g_sub_enabled[i] = 1;
			}

			SetPos(g_sub_labels[i], 0.0, 0.0, 0.0, 0);
			SetColor(g_sub_labels[i], 1.0, 1.0, 1.0, 0.0);
			get_group_tag_attr("TEXT", group, i + g_page_top, "head", text, 64);
			SetOptionS(g_sub_labels[i], TAG("UTF8"), text);
			SetOptionI(g_sub_labels[i], TAG("HALN"), ALIGN_CENTER);
			SetOptionI(g_sub_labels[i], TAG("VALN"), ALIGN_CENTER);
			SetOptionI(g_sub_labels[i], TAG("FSIZ"), g_font_size);
			SetOptionF(g_sub_labels[i], TAG("ZOFS"), 1.0);

			AttachScript(g_sub_labels[i], "rescale_label_main", _, g_wide_arg);
			last_label = g_sub_labels[i];
		}
	}

	if(IsValidObject(last_label)) {
		while(ScriptState(last_label) == SCRIPT_RUNNING) { sleep; } // laid out
	}
	if(g_page_count > 1) {
		create_page_number();
	}
}

close_sub_menu()
{
	new i;
	destroy_thumb();
	destroy_topic();

	AnimColor(g_sub_focus, 1.0, 1.0, 1.0, 0.0, 100.0, 0.0, ANIM_FUNC_LINEAR);

	for(i = 0; i < g_sub_count; i++) {
		AnimMoveLine(g_sub_labels[i], float(MENU_X), float(SUB_Y) + i * 26, 0.0, 200.0, 0.0, ANIM_FUNC_ANGULER);
		AnimColor(g_sub_labels[i], g_item_color[0], g_item_color[1], g_item_color[2], 0.0, 100.0, 0.0,
				ANIM_FUNC_LINEAR);
	}

	fade_page_number(0.0, 200.0, 0.0);
	wait_ms(200);
	for(i = 0; i < g_sub_count; i++) {
		Destroy(g_sub_labels[i]);
	}
	destroy_page_number();
	destroy_sub_focus();

	sub_menu_focus_used = 0;
	g_state = STATE_NONE;
}

// Only the item chosen stays, at the top
keep_sub_item()
{
	for(new i; i < g_sub_count; i++) {
		if(i == g_sub) {
			AnimMoveLine(g_sub_labels[i], float(MENU_X), float(SUB_Y), 0.0, 100.0, 100.0, ANIM_FUNC_LINEAR);
		} else {
			AnimMoveLine(g_sub_labels[i], float(MENU_X), float(SUB_Y) + 26.0 * i, 0.0, 200.0, 0.0, ANIM_FUNC_ANGULER);
			AnimColor(g_sub_labels[i], g_item_color[0], g_item_color[1], g_item_color[2], 0.0, 100.0, 0.0,
					ANIM_FUNC_LINEAR);
		}
	}

	AnimColor(g_sub_focus, 1.0, 1.0, 1.0, 0.0, 100.0, 0.0, ANIM_FUNC_LINEAR);

	wait_ms(300);

	for(new j; j < g_sub_count; j++) {
		if(j != g_sub) { Destroy(g_sub_labels[j]); }
	}
	g_state = STATE_NONE;
}

// After a question
reopen_sub_menu()
{
	create_sub_menu(g_main, g_page);
	update_page_number();

	new i = g_sub;
	// The item chosen goes back to its place
	AnimMoveLine(g_sub_labels[i], float(MENU_X), float(SUB_Y) + i * 26, 0.0, 100.0, 100.0, ANIM_FUNC_LINEAR);

	fade_page_number(1.0, 80.0, 0.0);
	wait_ms(80);

	const MOVE_TIME = 200;
	const FADE_TIME = 100;
	const STEP_TIME = 50;

	for(i = 0; i < g_sub_count; i++) {
		if(i == g_sub) { continue; }

		SetPos(g_sub_labels[i], float(MENU_X), float(SUB_Y) + i * 26, 0.0, 0);
		SetColor(g_sub_labels[i], g_item_color[0], g_item_color[1], g_item_color[2], 0.0);

		AnimMoveLine(g_sub_labels[i], float(MENU_X), float(SUB_Y) + i * 26, 0.0, float(MOVE_TIME),
				i * float(STEP_TIME), ANIM_FUNC_ANGULER);

		if(g_sub_enabled[i]) {
			AnimColor(g_sub_labels[i], g_item_color[0], g_item_color[1], g_item_color[2], 1.0, float(FADE_TIME),
					i * float(STEP_TIME) + float(MOVE_TIME), ANIM_FUNC_LINEAR);
		} else {
			AnimColor(g_sub_labels[i], g_item_color[0], g_item_color[1], g_item_color[2], 0.3, float(FADE_TIME),
					i * float(STEP_TIME) + float(MOVE_TIME), ANIM_FUNC_LINEAR);
		}
	}
	wait_ms((g_sub_count - 1) * STEP_TIME + FADE_TIME + MOVE_TIME);

	if(ITEM_INFO == g_main) {
		show_topic(g_sub + g_page_top);
	} else {
		show_thumb(g_main, g_sub + g_page_top);
	}

	SetPos(g_sub_focus, float(MENU_X), float(SUB_Y) + g_sub * 26, 0.0, 0);
	AnimColor(g_sub_focus, 1.0, 1.0, 1.0, 0.5, 100.0, 100.0, ANIM_FUNC_LINEAR);
	wait_ms(100);

	g_state = STATE_SUB;
	SetSystemParam(SYS_PADHELP, g_help | g_page_help);

	// For the mascot
	sub_menu_focus_x = MENU_X;
	sub_menu_focus_y = g_sub * 26 + SUB_Y;
	sub_menu_focus_num = g_sub;
	sub_menu_focus_used = 1;
}

// At once
show_sub_menu()
{
	for(new i; i < g_sub_count; i++) {
		SetPos(g_sub_labels[i], float(MENU_X), float(SUB_Y) + i * 26, 0.0, 0);

		if(g_sub_enabled[i]) {
			SetColor(g_sub_labels[i], g_item_color[0], g_item_color[1], g_item_color[2], 1.0);
		} else {
			SetColor(g_sub_labels[i], g_item_color[0], g_item_color[1], g_item_color[2], 0.3);
		}
	}
	fade_page_number(1.0, 0.0, 0.0);
	g_state = STATE_SUB;

	AnimColor(g_sub_focus, 1.0, 1.0, 1.0, 0.5, 500.0, 0.0, ANIM_FUNC_LINEAR);
	wait_ms(500);

	SetSystemParam(SYS_PADHELP, g_help | g_page_help);
}

open_sub_menu(move_time, fade_time, step_time, Float:from_x)
{
	for(new i; i < g_sub_count; i++) {
		SetPos(g_sub_labels[i], 50.0 + from_x, 220.0 + 26.0 * i, 0.0, 0);
		SetColor(g_sub_labels[i], g_item_color[0], g_item_color[1], g_item_color[2], 0.0);

		AnimMoveLine(g_sub_labels[i], float(MENU_X), float(SUB_Y) + i * 26, 0.0, float(move_time),
				i * float(step_time), ANIM_FUNC_ANGULER); // one after the other

		if(g_sub_enabled[i]) {
			AnimColor(g_sub_labels[i], g_item_color[0], g_item_color[1], g_item_color[2], 1.0, float(fade_time),
					i * float(step_time) + float(move_time), ANIM_FUNC_LINEAR);
		} else {
			AnimColor(g_sub_labels[i], g_item_color[0], g_item_color[1], g_item_color[2], 0.3, float(fade_time),
					i * float(step_time) + float(move_time), ANIM_FUNC_LINEAR);
		}
	}
	fade_page_number(1.0, float(fade_time), float(move_time));

	// About the item
	if(ITEM_INFO == g_main) {
		show_topic(g_sub + g_page_top);
	} else {
		show_thumb(g_main, g_sub + g_page_top);
	}

	wait_ms((g_sub_count - 1) * step_time + fade_time + move_time);
	g_state = STATE_SUB;

	AnimColor(g_sub_focus, 1.0, 1.0, 1.0, 0.5, 500.0, 0.0, ANIM_FUNC_LINEAR);
	wait_ms(500);

	SetSystemParam(SYS_PADHELP, g_help | g_page_help);

	// For the mascot
	sub_menu_focus_x = MENU_X;
	sub_menu_focus_y = g_sub * 26 + SUB_Y;
	sub_menu_focus_num = g_sub;
	sub_menu_focus_used = 1;
}

next_page()
{
	if(g_page == g_page_count - 1) { return; }
	g_page++;

	new i;
	// This page goes away
	for(i = 0; i < g_sub_count; i++) {
		AnimMoveLine(g_sub_labels[i], float(MENU_X), float(SUB_Y) + i * 26, 0.0, 200.0, 0.0, ANIM_FUNC_ANGULER);
		AnimColor(g_sub_labels[i], g_item_color[0], g_item_color[1], g_item_color[2], 0.0, 100.0, 0.0,
				ANIM_FUNC_LINEAR);
	}

	destroy_thumb();
	destroy_sub_focus();
	if(ITEM_INFO == g_main) {
		destroy_topic();
	}
	wait_ms(200);
	for(i = 0; i < g_sub_count; i++) {
		Destroy(g_sub_labels[i]);
	}
	// And the new one comes
	create_sub_menu(g_main, g_page);

	g_sub = 0;
	create_sub_focus();
	update_page_number();
	open_sub_menu(200, 100, 0, 12.0);
	return;
}

previous_page()
{
	if(0 == g_page) { return; }
	g_page--;

	new i;
	// This page goes away
	for(i = 0; i < g_sub_count; i++) {
		AnimMoveLine(g_sub_labels[i], float(MENU_X), float(SUB_Y) + i * 26, 0.0, 200.0, 0.0, ANIM_FUNC_ANGULER);
		AnimColor(g_sub_labels[i], g_item_color[0], g_item_color[1], g_item_color[2], 0.0, 100.0, 0.0,
				ANIM_FUNC_LINEAR);
	}
	destroy_thumb();
	destroy_sub_focus();
	if(ITEM_INFO == g_main) {
		destroy_topic();
	}

	wait_ms(200);
	for(i = 0; i < g_sub_count; i++) {
		Destroy(g_sub_labels[i]);
	}
	// And the new one comes
	create_sub_menu(g_main, g_page);

	g_sub = 0;
	create_sub_focus();
	update_page_number();
	open_sub_menu(200, 100, 0, float(-89));

	return;
}

// 1 with circle, -1 with cross: out of the channel
show_welcome()
{
	new result;
	new welcome = create_component("welcome", 0); // a title, an image and a text

	SetSystemParam(SYS_PADHELP, PADHELP_CIRCLE | PADHELP_CROSS);

	for(;;) {
		new pressed;
		PadState(_, pressed);

		if(pressed & PAD_CIRCLE) {
			Destroy(welcome);
			result = 1;
			break;
		} else if(pressed & PAD_CROSS) {
			soundSePlay(KSE_CANCEL, 80);
			Destroy(welcome);
			// As exit_channel
			SendMessage(manager, TAG("MEND"), 0, 0, 0, 0);
			wait_ms(500);

			SendMessage(manager, TAG("FADE"), 0, 0, 0, 0);
			close_main_menu();
			SendMessage(manager, TAG("EXIT"), 0, 0, 0, 0);

			result = -1;
			break;
		}
		sleep;
	}
	return result;
}

destroy_notes()
{
	Destroy(g_note1);
	Destroy(g_note2);
}

create_notes()
{
	if(IsValidObject(g_note1)) {
		destroy_notes();
	}

	g_note1 = CreateLabel(Self());
	SetPos(g_note1, TEXT_X + 8.0, TEXT_Y + 8.0, 0.0, 0);

	SetColor(g_note1, 1.0, 1.0, 1.0, 0.0);
	SetOptionI(g_note1, TAG("HALN"), 4); // as ALIGN_LEFT
	SetOptionI(g_note1, TAG("VALN"), ALIGN_TOP);
	SetOptionI(g_note1, TAG("FSIZ"), 16);
	SetOptionF(g_note1, TAG("ZOFS"), 21.0);

	g_note2 = CreateLabel(Self());
	SetPos(g_note2, TEXT_X + 8.0, 16.0 + (TEXT_Y + 8.0), 0.0, 0);
	SetColor(g_note2, 1.0, 1.0, 1.0, 0.0);
	SetOptionI(g_note2, TAG("HALN"), 4); // as ALIGN_LEFT
	SetOptionI(g_note2, TAG("VALN"), ALIGN_TOP);
	SetOptionI(g_note2, TAG("FSIZ"), 16);
	SetOptionF(g_note2, TAG("ZOFS"), 21.0);

	new note1[64], note2[64];

	get_group_tag_attr("TEXT", "mainmenu", g_main, "note1", note1, 64);
	get_group_tag_attr("TEXT", "mainmenu", g_main, "note2", note2, 64);

	SetOptionS(g_note1, TAG("UTF8"), note1);
	SetOptionS(g_note2, TAG("UTF8"), note2);

	SetColor(g_note1, g_note_color[0], g_note_color[1], g_note_color[2], 0.0);
	SetColor(g_note2, g_note_color[0], g_note_color[1], g_note_color[2], 0.0);
}

reset_notes()
{
	create_notes();
	SetColor(g_note1, g_note_color[0], g_note_color[1], g_note_color[2], 0.0); // redundant as written, as the next
	SetColor(g_note2, g_note_color[0], g_note_color[1], g_note_color[2], 0.0);
}

fade_notes(Float:alpha, Float:duration, Float:delay)
{
	AnimColor(g_note1, g_note_color[0], g_note_color[1], g_note_color[2], alpha, duration, delay, ANIM_FUNC_LINEAR);
	AnimColor(g_note2, g_note_color[0], g_note_color[1], g_note_color[2], alpha, duration, delay, ANIM_FUNC_LINEAR);
}

read_main_menu()
{
	reset_notes();
	top_menu_focus_used = 1;

	new i;
	g_main_count = count_group_tags("TEXT", "mainmenu");

	for(i = 0; i < g_main_count; i++) {
		new value[64];
		get_group_tag_attr("TEXT", "mainmenu", i, "sw", value, 64);
		if(!strcmp(value, "off")) { // sw="off": it cannot be chosen
			g_main_enabled[i] = 0;
		} else {
			g_main_enabled[i] = 1;
		}
	}
}

// Only the item chosen stays, at the top
keep_main_item()
{
	{
		new Float:alpha, Float:step; // the focus grows and fades

		alpha = 0.8;
		step = 0.8 / 16.0;
		SetColor(g_main_focus, 1.0, 1.0, 1.0, 0.0);
		top_menu_focus_used = 0;

		for(new i; i < GLOW_MAX - 1; i++) {
			if((alpha = alpha - step) < 0.0) {
				alpha = 0.0;
			}
			SetColor(g_glow[i], 1.0, 1.0, 1.0, alpha);
			wait_ms(20);
			SetColor(g_glow[i], 1.0, 1.0, 1.0, 0.0);
		}

		if(alpha > 0.0) {
			AnimColor(g_glow[GLOW_MAX - 1], 1.0, 1.0, 1.0, 0.0, 20.0 * alpha / 0.04, 0.0, ANIM_FUNC_LINEAR);
		}
	}

	fade_notes(0.0, 100.0, 0.0);
	wait_ms(300);
	{
		new j;
		for(j = 0; j < MAIN_MAX; j++) { // the others fade
			if(j == g_main) {
				AnimMoveLine(g_main_planes[j], 2.0 + 0.5 * 280, 118.0 + 0.5 * 56, MAIN_Z, 200.0, 0.0,
						ANIM_FUNC_ANGULER);
			} else {
				AnimColor(g_main_planes[j], 1.0, 1.0, 1.0, 0.0, 200.0, 0.0, ANIM_FUNC_LINEAR);
			}
		}
	}

	g_state = STATE_NONE;
}

close_main_menu()
{
	new i;

	destroy_main_focus();

	for(i = 0; i < MAIN_MAX; i++) {
		AnimColor(g_main_planes[i], 1.0, 1.0, 1.0, 0.0, 150.0, 0.0, ANIM_FUNC_LINEAR);
		AnimRotate(g_main_planes[i], 0.0, 0.5 * g_pi, 0.0, 150.0, 0.0, ANIM_FUNC_LINEAR, 0);
	}

	wait_ms(400);

	for(i = 0; i < MAIN_MAX; i++) {
		destroy_main_item(i);
	}

	s_MascotUsed = 0; // it goes too
	g_state = STATE_NONE;
}

// After a submenu
reopen_main_menu()
{
	read_main_menu();

	const MOVE_TIME = 200;
	const FADE_TIME = 100;
	const STEP_TIME = 50;

	new rest;
	if(g_main_count > 1) {
		rest = g_main_count - 2;
	} else {
		rest = 0;
	}

	wait_ms(80);

	fade_notes(1.0, float(FADE_TIME), float(MOVE_TIME));
	wait_ms(rest * STEP_TIME + FADE_TIME + MOVE_TIME);
	{
		new i;
		for(i = 0; i < MAIN_MAX; i++) {
			if(i == g_main) {
				AnimMoveLine(g_main_planes[i], 2.0 + 0.5 * 280, 118.0 + 0.5 * 56 + MAIN_STEP * i, MAIN_Z, 200.0,
						0.0, ANIM_FUNC_ANGULER);
			} else {
				AnimColor(g_main_planes[i], 1.0, 1.0, 1.0, 0.3, 400.0, 0.0, ANIM_FUNC_LINEAR);
			}
		}
		wait_ms(400);
	}

	g_state = STATE_MAIN;
	SetSystemParam(SYS_PADHELP, PADHELP_CIRCLE | PADHELP_CROSS);
}

open_main_menu()
{
	const MOVE_TIME = 400;
	const FADE_TIME = 100;
	const STEP_TIME = 100;

	new rest;
	if(g_main_count > 1) {
		rest = g_main_count - 2;
	} else {
		rest = 0;
	}

	fade_notes(1.0, float(FADE_TIME), float(MOVE_TIME));

	wait_ms(rest * STEP_TIME + FADE_TIME + MOVE_TIME);

	g_state = STATE_MAIN;
	SetSystemParam(SYS_PADHELP, PADHELP_CIRCLE | PADHELP_CROSS);

	// For the mascot
	top_menu_focus_x = MENU_X;
	top_menu_focus_y = g_main * 52 + MAIN_Y;
	top_menu_focus_num = g_main;
	top_menu_focus_used = 1;
}

read_main_item()
{
	new index;
	g_main_count = count_group_tags("TEXT", "mainmenu");

	index = g_main;
	{
		new value[64];
		get_group_tag_attr("TEXT", "mainmenu", index, "sw", value, 64);
		if(!strcmp(value, "off")) {
			g_main_enabled[index] = 0;
		} else {
			g_main_enabled[index] = 1;
		}
	}
}

update_confirm()
{
	new pressed;
	PadState(_, pressed);

	// Yes or no
	if(pressed & PAD_UP) {
		soundSePlay(KSE_CURSOR, 90);
		if(g_answer - 1 >= 1) {
			g_answer--;
		} else {
			g_answer = ANSWER_MAX - 1;
		}

		move_answer_focus();
	} else if(pressed & PAD_DOWN) {
		soundSePlay(KSE_CURSOR, 90);
		if(g_answer + 1 < ANSWER_MAX) {
			g_answer++;
		} else {
			g_answer = 1;
		}

		move_answer_focus();
	}

	if(pressed & PAD_CIRCLE) {
		if(g_answer == 1) { // yes
			soundSePlay(KSE_DECIDE, 100);
			soundBgmStop();

			new group[64], id[64]; // the element to download
			sprintf(group, "submenu%02d", g_main);
			get_group_tag_attr("TEXT", group, g_sub + g_page_top, "dlid", id, 64);

			new node;
			if(g_main == ITEM_GAME) { // with the DNAS
				node = domFindTag(domRoot(), "DNAS_Download_nokey", id, 1);
				if(node) { start_download(node); }
			} else {
				node = domFindTag(domRoot(), "Download", id, 0);
				if(node) { start_download(node); }
			}
		} else { // no
			soundSePlay(KSE_CANCEL, 80);
			close_confirm();
			reopen_sub_menu();
		}
	} else if(pressed & PAD_CROSS) {
		soundSePlay(KSE_CANCEL, 80);
		close_confirm();
		reopen_sub_menu();
	}
}

update_sub_menu()
{
	new pressed;
	PadState(_, pressed);

	// The items of the page
	if(pressed & PAD_UP && 1 != g_sub_count) {
		soundSePlay(KSE_CURSOR, 90);
		if(g_sub - 1 >= 0) {
			g_sub--;
		} else {
			g_sub = g_sub_count - 1;
		}

		if(ITEM_INFO == g_main) {
			show_topic(g_sub + g_page_top);
		} else {
			show_thumb(g_main, g_sub + g_page_top);
		}

		move_sub_focus();
	} else if(pressed & PAD_DOWN && 1 != g_sub_count) {
		soundSePlay(KSE_CURSOR, 90);
		if(g_sub + 1 < g_sub_count) {
			g_sub++;
		} else {
			g_sub = 0;
		}

		if(ITEM_INFO == g_main) {
			show_topic(g_sub + g_page_top);
		} else {
			show_thumb(g_main, g_sub + g_page_top);
		}

		move_sub_focus();
	}

	// The pages
	PadState(_, _, _, pressed);
	if((pressed & PAD_LEFT || pressed & PAD_L1) && g_page > 0) {
		soundSePlay(KSE_CURSOR, 90);
		previous_page();
	} else if((pressed & PAD_RIGHT || pressed & PAD_R1) && g_page < g_page_count - 1) {
		soundSePlay(KSE_CURSOR, 90);
		next_page();
	}

	if(pressed & PAD_CIRCLE) {
		// The first item of the menu PLAY: the mascot comes or goes
		if(top_menu_focus_num == ITEM_PLAY && 0 == sub_menu_focus_num) {
			if(0 == s_MascotUsed) {
				s_MascotUsed = 1;
			} else if(s_MascotUsed == 1) {
				s_MascotUsed = 0;
			}
			soundSePlay(KSE_CANCEL, 80);
			close_sub_menu();
			reopen_main_menu();
			return;
		}

		// Nothing to choose in the menu INFO
		if(!g_text_only) {
			if(g_sub_enabled[g_sub]) {
				soundSePlay(KSE_DECIDE, 100);
				// A picture, another page or a download
				if(g_has_pictures) {
					show_picture();
				} else {
					keep_sub_item();

					new group[64], value[64];
					sprintf(group, "submenu%02d", g_main);
					get_group_tag_attr("TEXT", group, g_sub + g_page_top, "sw", value, 64);

					if(!strcmp(value, "next")) { // sw="next": another page
						new cover = CreatePlane(Disp2D(0)); // to black
						SetPos(cover, 320.0, 224.0, 0.0, 0);
						SetScale(cover, 640.0, 448.0, 0.0);
						SetColor(cover, 0.0, 0.0, 0.0, 0.0);
						SetOptionI(cover, TAG("ALPH"), BLEND_ALPHA);
						SetOptionI(cover, TAG("FDEG"), 0);
						SetOptionI(cover, TAG("ZSRT"), ZSORT_NONE);
						SetOptionF(cover, TAG("ZOFS"), 100.0);
						AnimColor(cover, 0.0, 0.0, 0.0, 1.0, 400.0, 0.0, ANIM_FUNC_LINEAR);
						wait_ms(400);

						// Nothing stays behind it
						SendMessage(manager, TAG("NEXT"), 0, 0, 0, 0);
						{
							new i;
							for(i = 0; i < MAIN_MAX; i++) {
								destroy_main_item(i);
							}
							destroy_main_focus();
							destroy_sub_focus();
							for(i = 0; i < SUB_MAX; i++) {
								if(IsValidObject(g_sub_labels[i])) { Destroy(g_sub_labels[i]); }
							}
							destroy_page_number();
							destroy_thumb();
						}
						soundBgmStop();
						s_MascotUsed = 0;
						SetSystemParam(SYS_PADHELP, 0);

						new id[4]; // the LINK element
						new url[64];
						get_group_tag_attr("TEXT", group, g_sub + g_page_top, "nextid", id, 4);
						get_tag_attr("LINK", id, "href", url, 64);
						xmlMakeFullPath(url, 64);
						xmlLoadStart(url, "KONAMI", _, XMLLOAD_MAIN);
						wait_xml_load();
					} else { // a download
						create_confirm();
						open_confirm();
					}
				}
			}
		}
	} else if(pressed & PAD_CROSS) {
		soundSePlay(KSE_CANCEL, 80);
		close_sub_menu();
		reopen_main_menu();
	}
}

exit_channel()
{
	destroy_notes();
	SendMessage(manager, TAG("MEND"), 0, 0, 0, 0); // the frame goes away
	wait_ms(500);
	// And the bands
	SendMessage(manager, TAG("FADE"), 0, 0, 0, 0);
	close_main_menu();
	SendMessage(manager, TAG("EXIT"), 0, 0, 0, 0);
}

update_main_menu()
{
	new pressed;
	PadState(_, pressed);

	if(pressed & PAD_UP) {
		soundSePlay(KSE_CURSOR, 90);
		if(g_main - 1 >= 0) {
			g_main--;
		} else {
			g_main = g_main_count - 1;
		}
		create_notes(); // the lines about it
		fade_notes(1.0, 100.0, 200.0);
		move_main_focus();
	} else if(pressed & PAD_DOWN) {
		soundSePlay(KSE_CURSOR, 90);
		if(g_main + 1 < g_main_count) {
			g_main++;
		} else {
			g_main = 0;
		}
		create_notes();
		fade_notes(1.0, 100.0, 200.0);
		move_main_focus();
	}

	show_main_item();
	blink_main_focus();

	if(pressed & PAD_CIRCLE) {
		if(g_main_enabled[g_main]) {
			soundSePlay(KSE_DECIDE, 100);
			keep_main_item();
			printf("TOP MENU TARGET OK?");

			g_page++; // redundant as written
			g_sub = 0;
			g_page = 0;
			create_sub_menu(g_main, g_page);
			create_sub_focus();
			open_sub_menu(300, 100, 100, 12.0);
		} else {
			soundSePlay(KSE_REFUSED, 60);
		}
	} else if(pressed & PAD_CROSS) {
		soundSePlay(KSE_CANCEL, 80);
		exit_channel();
	}
}

main()
{
	new i;

	SetSystemParam(SYS_FGBAR_ALPHA, 192);

	SetPos(Self(), -1.0, 1.0, 0.0, 0);

	// Colors
	g_pink[0] = 251 / 255.0; g_pink[1] = 11 / 255.0; g_pink[2] = 108 / 255.0; g_pink[3] = 0.5 * (80 / 255.0);
	g_yellow[0] = 251 / 255.0; g_yellow[1] = 193 / 255.0; g_yellow[2] = 11 / 255.0; g_yellow[3] = 0.5 * (80 / 255.0);
	g_blue[0] = 26 / 255.0; g_blue[1] = 108 / 255.0; g_blue[2] = 255 / 255.0; g_blue[3] = 0.5 * (80 / 255.0);
	g_note_color[0] = 159 / 255.0; g_note_color[1] = 213 / 255.0; g_note_color[2] = 226 / 255.0;
	{
		new url[64];
		new width, height;

		// Items of the main menu
		get_tag_attr("IMG", "top_menu_info", "src", url, 64);
		if(load_tm2(url, width, height, g_main_textures[0]) == -1) { return -1; }
		get_tag_attr("IMG", "top_menu_movie", "src", url, 64);
		if(load_tm2(url, width, height, g_main_textures[1]) == -1) { return -1; }
		get_tag_attr("IMG", "top_menu_game", "src", url, 64);
		if(load_tm2(url, width, height, g_main_textures[2]) == -1) { return -1; }
		get_tag_attr("IMG", "top_menu_play", "src", url, 64);
		if(load_tm2(url, width, height, g_main_textures[3]) == -1) { return -1; }
		get_tag_attr("IMG", "top_menu_show", "src", url, 64);
		if(load_tm2(url, width, height, g_main_textures[4]) == -1) { return -1; }

		// The focus
		get_tag_attr("IMG", "top_menu_focus", "src", url, 64);
		if(load_tm2(url, width, height, g_main_focus_texture) == -1) { return -1; }
		get_tag_attr("IMG", "sub_menu_focus", "src", url, 64);
		if(load_tm2(url, width, height, g_sub_focus_texture) == -1) { return -1; }

		// Three images in one
		get_tag_attr("IMG", "pagearrow", "src", url, 64);
		if(decode_image(url, g_arrows_width, g_arrows_height) == -1) { return -1; }
		g_arrows_height = g_arrows_height / 3;
		keep_image_part(0, g_arrows_height * 0, g_arrows_width, g_arrows_height, g_left_texture);
		keep_image_part(0, g_arrows_height * 1, g_arrows_width, g_arrows_height, g_right_texture);
		keep_image_part(0, g_arrows_height * 2, g_arrows_width, g_arrows_height, g_both_texture);
	}

	create_main_menu();
	create_main_focus();

	// The items come in from the left
	for(i = 0; i < MAIN_MAX; i++) {
		AnimMoveLine(g_main_planes[i], float(MENU_X), float(MAIN_Y) + MAIN_STEP * i, MAIN_Z, 500.0, 50.0 * i,
				ANIM_FUNC_LINEAR);
		AnimRotate(g_main_planes[i], 0.0, 0.3 * g_pi, 0.0, 150.0, 850.0, ANIM_FUNC_LINEAR, 0);
		AnimColor(g_main_planes[i], 1.0, 1.0, 1.0, 0.3, 1000.0, 0.0, ANIM_FUNC_LINEAR);
	}

	wait_ms(1000);
	// Ready
	SendMessage(manager, TAG("MNRD"), 0, 0, 0, 0);

	new welcome;

	for(;;) {
		new msg, a, b, c;
		while(RecvMessage(msg, a, b, c)) {
			if(msg == TAG("ENTR")) { // the first time: a greeting

				welcome = show_welcome();

				if(welcome == -1) {
					g_state = STATE_NONE;
				} else {
					read_main_menu();
					open_main_menu();
				}
			} else if(msg == TAG("RSME")) { // back from a download, b and c are 0
				g_main = a;
				g_sub = b;
				g_page = c;

				read_main_item();
				create_sub_menu(g_main, g_page);
				show_sub_menu();
				SendMessage(manager, TAG("RSME"), 0, 0, 0, 0);
				wait_message(TAG("RRDY"));
				show_thumb(g_main, g_sub + g_page_top);
				printf("b");
			}
		}

		switch(g_state) {
			case STATE_MAIN: update_main_menu();
			case STATE_SUB: update_sub_menu();
			case STATE_CONFIRM: update_confirm();
		}

		sleep;
	}

	return 0;
}

// The script of a label: narrows it to the width w, when it is laid out
public rescale_label_main()
{
	new Float:width;
	new value[32];
	GetArg("w", value, 32);
	width = float(atoi(value));

	new rect[5];
	for(;;) {
		GetOptionP(Self(), TAG("RECT"), rect, 5);
		if(rect[0]) { break; }
		sleep;
		continue;
	}

	// The sizes are in 64ths
	if(rect[3] / 64.0 > width) {
		SetLocalScale(Self(), width / (rect[3] / 64.0), 1.0, 1.0);
		rect[3] = floatround(64.0 * width, 0); // redundant as written
	}

	Abort(Self());
}
