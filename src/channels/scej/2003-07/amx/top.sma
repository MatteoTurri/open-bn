// 2003-07/amx/top.bnx: Small 1.8.4, sc -d0 -t0 -\ -C+ -P+ -;+ KIT=5
// The first page of July 2003: three icons, for golf, SOCOM and one that does not open

#include <bn>
#include "fw.inc"

// What the page does
const STATE_SHOW = 0;
const STATE_WAIT = 1; // for the icons
const STATE_MENU = 2;
const STATE_QUIT = 10;
const STATE_FLASH = 11; // the icon that was chosen
const STATE_CLOSE = 12;
const STATE_OPEN = 13; // the next page

// The current icon, its number + 3
const ENTRY_GOLF = 3;
const ENTRY_SOCOM = 4;
const ENTRY_INFO = 5; // does not open

const ICON_MAX = 3;
const DATE_MAX = 2;

// How bright an icon is, percent
const ICON_ON = 100;
const ICON_OFF = 30;

new g_state;
new g_entry = ENTRY_GOLF;
new g_logo;
new g_mist;
new Float:g_mist_pos[2] = {220.0, 224.0};
new g_frame;
new Float:g_frame_pos[2] = {119.0, 245.0};
new g_dates[DATE_MAX]; // of the last update, near the first two icons
new Float:g_date_pos[DATE_MAX][2] = {{181.0, 146.0}, {181.0, 238.0}};
new g_icons[ICON_MAX];
new Float:g_icon_pos[ICON_MAX][2] = {{118.0, 173.0}, {119.0, 285.0}, {114.0, 360.0}};

main()
{
	new msg;
	new a;
	new b;
	new c;
	new d;
	new text[64];
	new bg;
	new key;
	new link_num = 99;

	printf("headspace = %d\n", heapspace());

	// The page we come from
	new arg[16];
	if(GetArg("LnkNum", arg, 16)) {
		link_num = atoi(arg);
		printf("arg LnkNum = %d\n", link_num);
	} else {
		link_num = 99;
	}
	if(link_num == 3) {
		printf("return socom\n");
		g_entry = ENTRY_SOCOM;
	}

	// The background, with the settings of this page
	load_bg("bg");
	bg = wndGetScene(WND_BG);
	connect_bg(bg);
	printf("main: Connected BG\n");
	SendMessage(bg, TAG("BGM"), TAG("STOP"), 0, 0, 0);
	SendMessage(bg, TAG("PCOL"), 253, 253, 253, 0);
	SendMessage(bg, TAG("MODE"), TAG("PLNE"), 0, 0, 0);
	SendMessage(bg, TAG("MODE"), TAG("LOAD"), 0, 0, 0);

	create_mist();
	create_logo();
	create_frame();
	create_icons();
	create_dates();
	SendMessage(bg, TAG("MODE"), TAG("TOP"), 0, 0, 0);
	if(g_entry == ENTRY_SOCOM) {
		SendMessage(wndGetScene(WND_BG), TAG("SLD"), 1, 0, 0, 0);
	}

	for(;;) {
		// Only printed
		if(RecvMessageStr(msg, text, 64)) {
			printf("main:RecvMessageStr [%d:%s]\n", msg, text);
		}
		if(RecvMessage(msg, a, b, c, d)) {
			printf("main:RecvMessage [%d:%d]\n", msg, a);
		}

		key = get_key();
		switch(g_state) {
			case STATE_SHOW: { show_icons(); }
			case STATE_WAIT: { wait_icons(); }
			case STATE_MENU: { move_cursor(key); }
			case STATE_FLASH: { flash_icon(); }
			case STATE_CLOSE: { close_page(); }
			case STATE_OPEN: { open_next_page(); }
		}
		sleep;
	}

	return;
}

// The current one brighter than the others
show_icons()
{
	new i;
	new current;
	switch(g_entry) {
		case ENTRY_GOLF: { current = 0; }
		case ENTRY_SOCOM: { current = 1; }
	}
	AnimColor(g_icons[current], 1.0, 1.0, 1.0, float(ICON_ON) / 100.0, 400.0, 0.0, ANIM_FUNC_LINEAR);
	for(i = 0; i < ICON_MAX; i++) {
		if(i != current) {
			AnimColor(g_icons[i], 1.0, 1.0, 1.0, float(ICON_OFF) / 100.0, 400.0, 0.0, ANIM_FUNC_LINEAR);
		}
	}
	g_state = STATE_WAIT;
}

wait_icons()
{
	if(ANIM_DONE == AnimGetState(g_icons[0], ANIM_COLOR)) {
		SetSystemParam(SYS_PADHELP, PADHELP_CIRCLE | PADHELP_CROSS);
		g_state = STATE_MENU;
	}
}

move_cursor(key)
{
	if(key == KEY_DOWN) {
		switch(g_entry) {
			case ENTRY_GOLF: {
				SendMessage(wndGetScene(WND_BG), TAG("SLD"), 1, 0, 0, 0); // it slides too
				sndSePlay(SE_CURSOR);
				g_entry = ENTRY_SOCOM;
				AnimColor(g_icons[0], 1.0, 1.0, 1.0, float(ICON_OFF) / 100.0, 200.0, 0.0, ANIM_FUNC_LINEAR);
				AnimColor(g_icons[1], 1.0, 1.0, 1.0, float(ICON_ON) / 100.0, 100.0, 0.0, ANIM_FUNC_LINEAR);
			}
			case ENTRY_SOCOM: {
				SendMessage(wndGetScene(WND_BG), TAG("SLD"), 1, 0, 0, 0);
				sndSePlay(SE_CURSOR);
				SetSystemParam(SYS_PADHELP, PADHELP_CROSS); // nothing to open
				g_entry = ENTRY_INFO;
				AnimColor(g_icons[1], 1.0, 1.0, 1.0, float(ICON_OFF) / 100.0, 200.0, 0.0, ANIM_FUNC_LINEAR);
				AnimColor(g_icons[2], 1.0, 1.0, 1.0, float(ICON_ON) / 100.0, 100.0, 0.0, ANIM_FUNC_LINEAR);
			}
		}
	} else if(key == KEY_UP) {
		switch(g_entry) {
			case ENTRY_SOCOM: {
				SendMessage(wndGetScene(WND_BG), TAG("SLD"), 0, 0, 0, 0);
				sndSePlay(SE_CURSOR);
				g_entry = ENTRY_GOLF;
				AnimColor(g_icons[1], 1.0, 1.0, 1.0, float(ICON_OFF) / 100.0, 200.0, 0.0, ANIM_FUNC_LINEAR);
				AnimColor(g_icons[0], 1.0, 1.0, 1.0, float(ICON_ON) / 100.0, 100.0, 0.0, ANIM_FUNC_LINEAR);
			}
			case ENTRY_INFO: {
				SendMessage(wndGetScene(WND_BG), TAG("SLD"), 0, 0, 0, 0);
				SetSystemParam(SYS_PADHELP, PADHELP_CIRCLE | PADHELP_CROSS);
				sndSePlay(SE_CURSOR);
				g_entry = ENTRY_SOCOM;
				AnimColor(g_icons[2], 1.0, 1.0, 1.0, float(ICON_OFF) / 100.0, 200.0, 0.0, ANIM_FUNC_LINEAR);
				AnimColor(g_icons[1], 1.0, 1.0, 1.0, float(ICON_ON) / 100.0, 100.0, 0.0, ANIM_FUNC_LINEAR);
			}
		}
	} else if(key == KEY_CROSS) {
		if(0 == ask_quit()) { // yes
			g_state = STATE_QUIT;
			quit(wndGetScene(WND_BG));
		} else if(g_entry == ENTRY_INFO) {
			SetSystemParam(SYS_PADHELP, PADHELP_CROSS); // the box has changed it
		}
	} else if(key == KEY_CIRCLE) {
		if(ENTRY_INFO != g_entry) {
			sndSePlay(SE_OPEN);
			g_state = STATE_FLASH;
		}
	}
}

new Float:g_flash_alpha;
new g_flash_count;

// Off, half, on, for about 20 frames
flash_icon()
{
	if(g_flash_count > 20) {
		g_state = STATE_CLOSE;
		g_flash_alpha = 1.0;
	}

	switch(g_entry) {
		case ENTRY_GOLF: { SetColor(g_icons[0], 1.0, 1.0, 1.0, g_flash_alpha); }
		case ENTRY_SOCOM: { SetColor(g_icons[1], 1.0, 1.0, 1.0, g_flash_alpha); }
	}
	g_flash_alpha = 0.5 + g_flash_alpha;
	if(g_flash_alpha > 1.0) { g_flash_alpha = 0.0; }
	g_flash_count++;
}

// All of it fades out
close_page()
{
	new bg;
	bg = wndGetScene(WND_BG);
	SendMessage(bg, TAG("PCOL"), 253, 253, 253, 0);
	SendMessage(bg, TAG("MODE"), TAG("PLNE"), 0, 0, 0);
	SendMessage(bg, TAG("MODE"), TAG("LOAD"), 0, 0, 0);
	hide_logo();
	hide_frame();
	hide_mist();
	hide_dates();
	hide_icons();
	g_state = STATE_OPEN;
}

open_next_page()
{
	new url[64];
	if(ANIM_DONE == AnimGetState(g_icons[0], ANIM_COLOR)) {
		switch(g_entry) {
			case ENTRY_GOLF: { get_tag_attr("LINK", "golf", "href", url, 64); }
			case ENTRY_SOCOM: { get_tag_attr("LINK", "socom", "href", url, 64); }
		}
		printf("NextPage = %s\n", url);
		xmlLoadStart(url, "", _, XMLLOAD_MAIN);
		wait_xml_load();
		Destroy(Self());
		for(;;) { sleep; }
	}
}

new g_focus; // of the question

// 0: yes
ask_quit()
{
	new args[512];
	g_focus = create_focus("focus");

	new message[64];
	new yes_text[16];
	new no_text[16];
	get_tag_attr("TEXT", "quit_msg", "value", message, 64);
	get_tag_attr("TEXT", "quit_yes", "value", yes_text, 16);
	get_tag_attr("TEXT", "quit_no", "value", no_text, 16);
	sprintf(args, "msg=%s;yes=%s;no=%s", message, yes_text, no_text);

	new box = CreateNull(Disp2D(0));
	SetPos(box, 320.0, 224.0, 0.0, 0);
	AttachScript(box, _, "confirm_yesno", args);
	SetPubVar(box, "manager", Self());
	SetPubVar(box, "focus", g_focus);
	while(SCRIPT_FINISHED != ScriptState(box)) { sleep; }

	new answer = GetPubVar(box, "select");
	Destroy(box);
	if(answer == -1) { answer = 1; } // cancelled
	return answer;
}

create_logo()
{
	new texture;
	new size[2];
	g_logo = CreatePlane(Disp2D(0));
	SetPos(g_logo, 103.0, 84.0, 1.0, 0);
	SetLocalScale(g_logo, 133.0, 39.0, 1.0);
	SetColor(g_logo, 1.0, 1.0, 1.0, 0.0);

	if(!load_texture(texture, "LOGO_TEX", size[0], size[1], 10)) {
		printf("CreateTexture() error [LOGO_TEX]\n");
		return;
	}
	SetTexture(g_logo, texture, 0);
	AnimColor(g_logo, 1.0, 1.0, 1.0, 1.0, 500.0, 0.0, ANIM_FUNC_LINEAR);
}

hide_logo()
{
	AnimColor(g_logo, 1.0, 1.0, 1.0, 0.0, 500.0, 0.0, ANIM_FUNC_LINEAR);
}

// The background does the rest
quit(bg)
{
	SetSystemParam(SYS_PADHELP, 0);
	hide_logo();
	SendMessage(bg, TAG("EXIT"), 0, 0, 0, 0);
	for(;;) { sleep; }
}

create_icons()
{
	new texture;
	new size[2];
	new i;
	new id[8];
	for(i = 0; i < ICON_MAX; i++) {
		g_icons[i] = CreatePlane(Disp2D(0));
		SetColor(g_icons[i], 1.0, 1.0, 1.0, 0.0);
		SetPos(g_icons[i], g_icon_pos[i][0], g_icon_pos[i][1], 1.0, 0);

		sprintf(id, "ICON_TEX_%d", i);
		if(!load_texture(texture, id, size[0], size[1], 10)) {
			printf("ERROR: CreateTexture() error [ICON_TEX_%d]\n", i);
			return;
		}
		SetTexture(g_icons[i], texture, 0);
		SetLocalScale(g_icons[i], float(size[0]), float(size[1]), 1.0);
	}
}

hide_icons()
{
	new i;
	for(i = 0; i < ICON_MAX; i++) {
		AnimColor(g_icons[i], 1.0, 1.0, 1.0, 0.0, 500.0, 0.0, ANIM_FUNC_LINEAR);
	}
}

// It comes in from the left
create_frame()
{
	new texture;
	new size[2];
	g_frame = CreatePlane(Disp2D(0));
	SetColor(g_frame, 1.0, 1.0, 1.0, 0.0);
	SetPos(g_frame, 0.0 - g_frame_pos[0], g_frame_pos[1], 1.0, 0);

	if(!load_texture(texture, "FRAME_TEX", size[0], size[1], 10)) {
		printf("ERROR: CreateTexture() error [FRAME_TEX]\n");
		return;
	}
	SetTexture(g_frame, texture, 0);
	SetLocalScale(g_frame, float(size[0]), float(size[1]), 1.0);
	SetColor(g_frame, 1.0, 1.0, 1.0, 1.0);
	AnimMoveLine(g_frame, g_frame_pos[0], g_frame_pos[1], 1.0, 500.0, 0.0, ANIM_FUNC_LINEAR);
}

hide_frame()
{
	AnimColor(g_frame, 1.0, 1.0, 1.0, 0.0, 500.0, 0.0, ANIM_FUNC_LINEAR);
}

// Behind the rest
create_mist()
{
	new texture;
	new size[2];
	g_mist = CreatePlane(Disp2D(0));
	SetColor(g_mist, 1.0, 1.0, 1.0, 0.0);
	SetPos(g_mist, g_mist_pos[0], g_mist_pos[1], 1.0, 0);

	if(!load_texture(texture, "MIST_TEX", size[0], size[1], 10)) {
		printf("ERROR: CreateTexture() error [MIST_TEX]\n");
		return;
	}
	SetTexture(g_mist, texture, 0);
	SetLocalScale(g_mist, float(size[0]), float(size[1]), 1.0);
	SetColor(g_mist, 1.0, 1.0, 1.0, 1.0);
}

hide_mist()
{
	AnimColor(g_mist, 1.0, 1.0, 1.0, 0.0, 500.0, 0.0, ANIM_FUNC_LINEAR);
}

// TEXT elements date0 and date1, with their colors
create_dates()
{
	new i;
	new id[8];
	new text[32];
	new Float:color[3];
	for(i = 0; i < DATE_MAX; i++) {
		g_dates[i] = CreateLabel(Disp2D(0));
		SetColor(g_dates[i], 0.0, 0.0, 0.0, 0.0);

		sprintf(id, "date%d", i);
		if(get_tag_attr("TEXT", id, "value", text, 32)) {
			get_float_attr("TEXT", id, "r", color[0], 0.0, 1.0);
			get_float_attr("TEXT", id, "g", color[1], 0.0, 1.0);
			get_float_attr("TEXT", id, "b", color[2], 0.0, 1.0);
			set_label(g_dates[i], id, g_date_pos[i][0], g_date_pos[i][1], 100.0, 11, color[0], color[1], color[2], 1.0,
					ALIGN_RIGHT);
		} else {
			printf("ERROR: in UpdateDayCreate() xmlGetAttr()\n");
		}
	}
}

hide_dates()
{
	new i;
	for(i = 0; i < DATE_MAX; i++) {
		AnimColor(g_dates[i], 1.0, 1.0, 1.0, 0.0, 500.0, 0.0, ANIM_FUNC_LINEAR);
	}
}
