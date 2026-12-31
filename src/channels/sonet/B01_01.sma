// B01_01.bnx: Small 1.8.4, sc -d0 -t0 -\ -C+ -P+ -;+ KIT=2
// A page of a section (B00_01.xml, C02_01.xml, ...): three panels, the title, the menu and the details

#include <bn>
#include "misc.inc"
#include "image_manager.inc"
#include "header.inc"
#include "bg.inc"
#include "padhelp.inc"
#include "anim.inc"
#include "tags.inc"
#include "image.inc"
#include "textmenu.inc"

// What the page is doing
const PAGE_LOAD = 1; // waits for the images
const PAGE_SHOW = 2;
const PAGE_BACK = 3;
const PAGE_LINK = 4; // to the page of an item

new Float:g_menu_angle = 20.0; // degrees
new Float:g_out_left = -400.0; // where the panels come from
new Float:g_out_right = 400.0;
new Float:g_theme_color[3]; // of the page
new Float:g_active_color[3]; // of its menu
new g_cursor; // the arrow next to the item
new g_main_root; // the section
new g_main_panel;
new g_main_logo;
new g_main_title;
new g_has_main_logo;
new g_main_menu[64]; // group of its elements
new g_menu;
new g_back_root; // the panel behind the menu
new g_back_panel;
new g_back_title; // not read
new g_menu_root; // the menu
new g_menu_panel;
new g_menu_frame;
new g_lines; // of an item
new g_rows;
new g_font_size;
new g_sub_menu[64]; // group of the items
new g_detail_root; // the details
new g_detail_panel;
new g_detail_logo;
new g_detail_image;
new g_detail_text;
new g_scroll_text; // scripts of the page, 0 for none
new g_dialog;
new g_has_detail_logo;
new g_has_scroll_text;
new g_has_dialog;
new g_has_default_image; // the same for all the items
new g_has_detail_image;

set_pos(obj, Float:pos[], ref)
{
	SetPos(obj, pos[0], pos[1], pos[2], ref);
}

get_tag_pos(tag[], id[], Float:pos[])
{
	get_tag_point(tag, id, pos[0], pos[1], pos[2]);
}

main()
{
	new state = PAGE_LOAD;
	new done, ready;
	new selected = -1;
	new url[64];
	create_page();
	new menu = g_menu;
	SendMessage(menu, TAG("FOCS"), TAG("FRST"), 0, 0, 0);
	while(!done) {
		new msg, a, b, c;
		while(RecvMessage(msg, a, b, c)) {
			if(msg == TAG("FOCS")) {
				SendMessage(menu, TAG("FOCS"), TAG("RTRN"), 0, 0, 0);
			} else if(msg == TAG("CRSR")) { // the menu is on another item
				new index = a;
				new label = b;
				new cursor;
				new id[64];
				new Float:half_size;
				cursor = g_cursor;
				half_size = g_font_size / 2.0;
				sprintf(id, "%s_detail%d", g_sub_menu, index + 1);
				if(selected != index) {
					selected = index;
					{
						// The arrow goes next to it
						new Float:x, Float:y, Float:z;
						GetPos(label, x, y, z, Parent(cursor));
						AnimMoveLine(cursor, x - 20.0, y + half_size, z, 300.0, 0.0, ANIM_FUNC_SLOWER);
					}

					// Its details: a text that scrolls, or one with an image
					if(g_has_scroll_text) { SendMessage(g_scroll_text, TAG("CHTX"), index, 0, 0, 0); }
					new text[256];
					new value[64];
					new size;
					if(get_tag_attr("TEXTAREA", id, "fontsize", value, 64)) {
						size = atoi(value);
					} else {
						size = 17;
					}
					SetOptionI(g_detail_text, TAG("FSIZ"), size);
					if(!xmlGetText("TEXTAREA", id, text, 256)) { // or the page's own
						if(!xmlGetText("TEXTAREA", "default_detail", text, 256)) {
							copy_string(text, "", 256);
						}
					}
					SetOptionS(g_detail_text, TAG("UTF8"), text);

					// The image of the item
					if(g_has_default_image) {
					} else {
						if(g_has_detail_image) {
							Destroy(g_detail_image);
							g_has_detail_image = 0;
						}
						if(has_tag_attr("IMG", id, "src")) {
							new plane;
							new image_url[64];
							new found; // not read
							new Float:image_pos[3];
							get_tag_pos("IMG", id, image_pos);
							plane = CreatePlane(g_detail_panel);
							SetPos(plane, 0.0 + image_pos[0], 6.0 + image_pos[1], image_pos[2], 0);
							SetOptionF(plane, TAG("ZOFS"), 2.0);
							AttachScript(plane, "image_manager", "image_manager");
							found = set_image_vars(plane, "IMG", id, image_url, 64);
							SendMessageStr(plane, TAG("DCDE"), image_url);
							g_detail_image = plane;
							g_has_detail_image = 1;
						}
					}
				}
			} else if(msg == TAG("PUSH")) {
				new item = a;
				new button = b;
				new link_id[64];

				// Not yet: the panels are moving
				if(!ready) {
					SetPubVar(menu, "active", 1);
					SendMessage(menu, TAG("PUSH"), 0, 0, 0, 0);
				} else {
					if(button == TAG("RRGT")) {
						// Circle: a dialog, the text, or the page of the item
						if(g_has_dialog) {
							sndSePlay(SE_DECIDE);
							set_pad_help(PADHELP_CROSS);
							fade_to(g_cursor, 0.3, 300.0, 0.0, ANIM_FUNC_LINEAR);
							SendMessage(menu, TAG("FADE"), 1.0, 100.0, 0, 0.3);
							SendMessage(menu, TAG("PUSH"), 0, 0, 0, 0);
							SendMessage(g_dialog, TAG("DRPI"), item, 0, 0, 0);
							wait_message(TAG("DRPO")); // closed
							SendMessage(menu, TAG("FOCS"), TAG("RTRN"), 0, 0, 0);
							fade_to(g_cursor, 1.0, 300.0, 0.0, ANIM_FUNC_LINEAR);
							set_pad_help(PADHELP_CIRCLE | PADHELP_CROSS);
						} else if(g_has_scroll_text) {
							sndSePlay(SE_DECIDE);
							set_pad_help(PADHELP_CROSS);
							fade_to(g_cursor, 0.3, 300.0, 0.0, ANIM_FUNC_LINEAR);
							SendMessage(menu, TAG("FADE"), 1.0, 100.0, 0, 0.3);
							SendMessage(menu, TAG("FADE"), 1.0, 100.0, 0, 0.3); // redundant as written
							SendMessage(menu, TAG("PUSH"), 0, 0, 0, 0);
							SendMessage(g_scroll_text, TAG("DRPI"), 0, 0, 0, 0);
							wait_message(TAG("DRPO"));
							SendMessage(menu, TAG("FOCS"), TAG("RTRN"), 0, 0, 0);
							fade_to(g_cursor, 1.0, 300.0, 0.0, ANIM_FUNC_LINEAR);
							set_pad_help(PADHELP_CIRCLE | PADHELP_CROSS);
						} else {
							SetPubVar(menu, "active", 1);
							sprintf(link_id, "url%d", item + 1);
							if(get_tag_attr("LINK", link_id, "href", url, 64)) {
								sndSePlay(SE_DECIDE);
								state = PAGE_LINK;
							} else {
							}
						}
					} else if(button == TAG("RDWN")) {
						sndSePlay(SE_DECIDE);
						SetPubVar(menu, "active", 1);
						state = PAGE_BACK;
					} else if(button == TAG("RUP")) {
					} else if(button == TAG("RLFT")) {
					}
					SendMessage(menu, TAG("PUSH"), 0, 0, 0, 0);
				}
			}
		}

		// The state of the page
		if(state == PAGE_LOAD) {
			if(is_page_ready()) {
				slide_in();
				wait_slide();
				ready = 1;
				new help = PADHELP_CROSS;
				if(g_has_scroll_text | g_has_dialog) { help = help | PADHELP_CIRCLE; }
				set_pad_help(help);
				state = PAGE_SHOW;
			}
		} else if(state == PAGE_SHOW) {
			if(g_has_detail_image) { // it appears when it is loaded
				if(GetPubVar(g_detail_image, "decoded")) {
					AnimColor(g_detail_image, 1.0, 1.0, 1.0, 1.0, 500.0, 0.0, ANIM_FUNC_LINEAR);
				}
			}
		} else if(state == PAGE_BACK) {
			set_pad_help(0);
			ready = 0;
			slide_out();
			if(get_tag_attr("LINK", "back_url", "href", url, 64)) { // or the page before
				xmlLoadStart(url, _, _, XMLLOAD_MAIN);
				wait_xml_load();
				wait_ms(500);
			} else if(hisCheck(-1)) {
				hisJump(-1);
				wait_ms(500);
			}
			done = 1;
		} else if(state == PAGE_LINK) {
			set_pad_help(0);
			ready = 0;
			slide_out();
			xmlLoadStart(url, _, _, XMLLOAD_MAIN);
			wait_xml_load();
			wait_ms(500);
			done = 1;
		} else {
		}
		show_header_footer();
		sleep;
	}
	Destroy(Scene(0));
	return;
}

create_page()
{
	new value[64];
	if(get_tag_attr("BG", "so-net", "value", value, 64)) {
		new kind = atoi(value);
		open_bg(kind);
	}
	{
		// The 3D view
		new Float:camera_pos[3] = {0.0, 0.0, 550.0};
		get_tag_pos("POSITION", "camera", camera_pos);
		set_pos(Camera(0), camera_pos, 0);
		LookAt(Camera(0), Scene(0), 0.0, 0.0, 0.0, 0, 0.0, 0.0, 0.0);
	}

	// The panels turn a little towards the middle
	if(get_tag_attr("DEGREE", "menu_deg", "value", value, 64)) { g_menu_angle = atof(value); }
	g_main_root = CreateNull(Scene(0));
	SetPos(g_main_root, -150.0, -12.0, 0.0, 0);
	SetRot(g_main_root, 0.0, to_radians(g_menu_angle), 0.0, 0, 0);
	g_back_root = CreateNull(Scene(0));
	g_menu_root = CreateNull(g_back_root);
	SetPos(g_back_root, -150.0, -12.0, 0.0, 0);
	SetPos(g_menu_root, g_out_left, -10.0, 0.0, 0);
	g_detail_root = CreateNull(Scene(0));
	SetPos(g_detail_root, 175.0, 0.0, 0.0, 0);
	SetRot(g_detail_root, 0.0, 0.0, 0.0, 0, 0);
	{
		// The colors
		new color[2] = "ffffff";
		if(get_tag_attr("COLOR", "theme", "value", color, 2)) {
			unpack_color(parse_hex(color), g_theme_color[0], g_theme_color[1], g_theme_color[2]);
		}
		if(get_tag_attr("COLOR", "active", "value", color, 2)) {
			unpack_color(parse_hex(color), g_active_color[0], g_active_color[1], g_active_color[2]);
		}
	}
	read_menu_tags();
	create_parts();
	create_header();
}

read_menu_tags()
{
	new len; // not read
	len = get_tag_attr("TEXT", "main_menu", "value", g_main_menu, 64);
	len = get_tag_attr("TEXT", "sub_menu", "value", g_sub_menu, 64);
	new value[64];
	if(get_tag_attr("TEXT", "sub_menu", "line", value, 64)) {
		g_lines = atoi(value);
	} else {
		g_lines = 1;
	}
	if(get_tag_attr("TEXT", "sub_menu", "hlmt", value, 64)) {
		g_rows = atoi(value);
	} else {
		g_rows = 8;
	}
	if(get_tag_attr("TEXT", "sub_menu", "fontsize", value, 64)) {
		g_font_size = atoi(value);
	} else {
		g_font_size = 18;
	}
}

create_parts()
{
	{
		new plane;
		new url[64];
		new found; // not read
		plane = CreatePlane(g_main_root);
		SetColor(plane, g_active_color[0], g_active_color[1], g_active_color[2], 1.0);
		SetPos(plane, g_out_left, 30.0, 0.0, 0);
		SetOptionF(plane, TAG("ZOFS"), -500.0);
		AttachScript(plane, "image_manager", "image_manager");
		found = set_image_vars(plane, "IMG", "main_bg_image", url, 64);
		SendMessageStr(plane, TAG("DCDE"), url);
		g_main_panel = plane;
	}
	{
		new label;
		new value[64];
		new len, size; // len is not read
		new Float:pos[3];
		new id[64];
		sprintf(id, "%s_title", g_main_menu);
		get_tag_pos("TEXT", id, pos);
		label = CreateLabel(g_main_panel);
		SetPos(label, -110.0 + pos[0], 130.0 + pos[1], pos[2], 0);
		SetOptionF(label, TAG("ZOFS"), -400.0);
		if(get_tag_attr("TEXT", id, "fontsize", value, 64)) {
			size = atoi(value);
		} else {
			size = 22;
		}
		len = get_tag_attr("TEXT", id, "value", value, 64);
		SetOptionI(label, TAG("FONT"), FontID(0));
		SetOptionI(label, TAG("HALN"), ALIGN_LEFT);
		SetOptionI(label, TAG("VALN"), ALIGN_CENTER);
		SetOptionI(label, TAG("FSIZ"), size);
		SetOptionS(label, TAG("UTF8"), value);
		g_main_title = label;
	}
	{
		new id[64];
		copy_string(id, "main_logo", 64);
		if(has_tag_attr("IMG", id, "src")) {
			g_has_main_logo = 1;
			new plane;
			new url[64];
			new found; // not read
			new Float:pos[3];
			get_tag_pos("IMG", id, pos);
			plane = CreatePlane(g_menu_root);
			SetPos(plane, pos[0], pos[1], pos[2], 0);
			SetOptionI(plane, TAG("ZSRT"), ZSORT_OVERLAY);
			AttachScript(plane, "image_manager", "image_manager");
			found = set_image_vars(plane, "IMG", id, url, 64);
			SendMessageStr(plane, TAG("DCDE"), url);
			g_main_logo = plane;
		}
	}
	{
		new plane;
		new url[64];
		new found; // not read
		plane = CreatePlane(g_back_root);
		SetColor(plane, g_active_color[0], g_active_color[1], g_active_color[2], 1.0);
		SetPos(plane, g_out_left, 0.0, 0.0, 0);
		SetRot(plane, 0.0, to_radians(g_menu_angle), 0.0, 0, 0);
		SetOptionF(plane, TAG("ZOFS"), 100.0);
		AttachScript(plane, "image_manager", "image_manager");
		found = set_image_vars(plane, "IMG", "sub_bg_image", url, 64);
		SendMessageStr(plane, TAG("DCDE"), url);
		g_back_panel = plane;
	}
	{
		new label;
		new value[64];
		new len, size; // len is not read
		new Float:pos[3];
		new id[64];
		sprintf(id, "%s_title", g_sub_menu);
		get_tag_pos("TEXT", id, pos);
		label = CreateLabel(g_back_panel);
		SetPos(label, -110.0 + pos[0], 130.0 + pos[1], pos[2], 0);
		SetOptionF(label, TAG("ZOFS"), 200.0);
		if(get_tag_attr("TEXT", id, "fontsize", value, 64)) {
			size = atoi(value);
		} else {
			size = 22;
		}
		len = get_tag_attr("TEXT", id, "value", value, 64);
		SetOptionI(label, TAG("FONT"), FontID(0));
		SetOptionI(label, TAG("HALN"), ALIGN_LEFT);
		SetOptionI(label, TAG("VALN"), ALIGN_CENTER);
		SetOptionI(label, TAG("FSIZ"), size);
		SetOptionS(label, TAG("UTF8"), value);
		g_back_title = label;
	}
	{
		new plane;
		new url[64];
		new found; // not read
		plane = CreatePlane(g_menu_root);
		SetColor(plane, g_theme_color[0], g_theme_color[1], g_theme_color[2], 1.0);
		SetPos(plane, 0.0, 0.0, 0.0, 0);
		SetRot(plane, 0.0, to_radians(g_menu_angle), 0.0, 0, 0);
		SetOptionF(plane, TAG("ZOFS"), 300.0);
		AttachScript(plane, "image_manager", "image_manager");
		found = set_image_vars(plane, "IMG", "sub_image", url, 64);
		SendMessageStr(plane, TAG("DCDE"), url);
		g_menu_panel = plane;
	}
	{
		new plane;
		new url[64];
		new found; // not read
		plane = CreatePlane(g_menu_panel);
		SetPos(plane, 0.0, 0.0, 0.0, 0);
		SetOptionF(plane, TAG("ZOFS"), 400.0);
		AttachScript(plane, "image_manager", "image_manager");
		found = set_image_vars(plane, "IMG", "sub_menu_image", url, 64);
		SendMessageStr(plane, TAG("DCDE"), url);
		g_menu_frame = plane;
	}
	{
		new plane;
		new url[64];
		new found; // not read
		plane = CreatePlane(g_menu_frame);
		SetColor(plane, 1.0, 1.0, 1.0, 0.0);
		SetPos(plane, 0.0, 0.0, 0.0, 0);
		SetOptionF(plane, TAG("ZOFS"), 500.0);
		AttachScript(plane, "image_manager", "image_manager");
		found = set_image_vars(plane, "IMG", "arrow", url, 64);
		SendMessageStr(plane, TAG("DCDE"), url);
		g_cursor = plane;
	}
	g_menu = create_menu(g_menu_frame, g_sub_menu, -75.0, 78.0, 600.0, 200.0, g_lines, g_rows, g_font_size);
	{
		new plane;
		new url[64];
		new found; // not read
		plane = CreatePlane(g_detail_root);
		SetPos(plane, g_out_right, 0.0, 0.0, 0);
		SetOptionF(plane, TAG("ZOFS"), 0.0);
		AttachScript(plane, "image_manager", "image_manager");
		found = set_image_vars(plane, "IMG", "detail_image", url, 64);
		SendMessageStr(plane, TAG("DCDE"), url);
		g_detail_panel = plane;
	}
	{
		new id[64];
		copy_string(id, "detail_logo", 64);
		if(has_tag_attr("IMG", id, "src")) {
			g_has_detail_logo = 1;
			new plane;
			new url[64];
			new found; // not read
			new Float:pos[3];
			get_tag_pos("IMG", id, pos);
			plane = CreatePlane(g_detail_panel);
			SetColor(plane, 1.0, 1.0, 1.0, 1.0);
			SetPos(plane, pos[0], pos[1], pos[2], 0);
			SetOptionF(plane, TAG("ZOFS"), 2.0);
			AttachScript(plane, "image_manager", "image_manager");
			found = set_image_vars(plane, "IMG", id, url, 64);
			SendMessageStr(plane, TAG("DCDE"), url);
			g_detail_logo = plane;
		}
	}
	{
		new box;
		box = CreateTextbox(g_detail_panel);
		SetPos(box, -125.0, 110.0, 0.0, 0);
		SetOptionF(box, TAG("ZOFS"), 1.0);
		SetOptionI(box, TAG("TW64"), floatround(251.0 * 64.0, 0));
		SetOptionI(box, TAG("TH64"), floatround(270.0 * 64.0, 0));
		SetOptionI(box, TAG("LS64"), 4 * 64);
		SetOptionI(box, TAG("FSIZ"), 17);
		g_detail_text = box;
	}
	{
		new url[256];
		new id[64];
		copy_string(id, "default_detail", 64);
		if(get_tag_attr("IMG", id, "src", url, 256)) {
			new plane;
			new image_url[64];
			new found; // not read
			new Float:pos[3];
			get_tag_pos("IMG", id, pos);
			plane = CreatePlane(g_detail_panel);
			SetPos(plane, 0.0 + pos[0], 6.0 + pos[1], pos[2], 0);
			SetOptionF(plane, TAG("ZOFS"), 2.0);
			AttachScript(plane, "image_manager", "image_manager");
			found = set_image_vars(plane, "IMG", id, image_url, 64);
			SendMessageStr(plane, TAG("DCDE"), image_url);
			g_detail_image = plane;
			g_has_detail_image = 1;
			g_has_default_image = 1;
		}
	}
	if(has_tag_attr("SCRIPT", "C05_01", "src")) {
		new dialog = CreateNull(Disp2D(0)); // no page has it
		AttachScript(dialog, _, "C05_01");
		SetOptionI(dialog, TAG("ZSRT"), ZSORT_OVERLAY);
		g_dialog = dialog;
		g_has_dialog = 1;
	}
	if(has_tag_attr("SCRIPT", "scroll_text", "src")) {
		new text = CreateNull(g_detail_panel);
		AttachScript(text, _, "scroll_text");
		SetPos(text, 20.0, 100.0, 0.0, 0);
		SetPubVar(text, "print_line", 9);
		g_scroll_text = text;
		g_has_scroll_text = 1;
	}
}

// All the images are there
is_page_ready()
{
	if(GetPubVar(g_main_panel, "decoded") && GetPubVar(g_back_panel, "decoded")
			&& GetPubVar(g_menu_panel, "decoded") && GetPubVar(g_menu_frame, "decoded")
			&& GetPubVar(g_cursor, "decoded") && GetPubVar(g_detail_panel, "decoded")) {
		if(g_has_scroll_text && !GetPubVar(g_scroll_text, "font_created")) { return 0; }
		if(g_has_main_logo && !GetPubVar(g_main_logo, "decoded")) { return 0; }
		if(g_has_detail_logo && !GetPubVar(g_detail_logo, "decoded")) { return 0; }
		printf("all menu_parts have decoded.\n");
		return 1;
	}
	return 0;
}

// One panel after the other
slide_in()
{
	new Float:delay;
	AnimMoveHermite(g_main_panel, -10.0, 30.0, 0.0, 420.0, delay, ANIM_FUNC_LINEAR, 1.0);
	delay = 210.0 + delay;
	AnimColor(g_main_panel, g_theme_color[0], g_theme_color[1], g_theme_color[2], 1.0, 800.0, delay,
			ANIM_FUNC_LINEAR);
	AnimColor(g_main_title, g_active_color[0], g_active_color[1], g_active_color[2], 1.0, 800.0, delay,
			ANIM_FUNC_LINEAR);
	delay = 400.0 + delay;
	AnimMoveHermite(g_back_panel, 0.0, 0.0, 0.0, 420.0, delay, ANIM_FUNC_LINEAR, 1.0);
	delay = 210.0 + delay;
	AnimMoveHermite(g_menu_root, 10.0, -10.0, 0.0, 420.0, delay, ANIM_FUNC_LINEAR, 1.0);
	delay = 420.0 + delay;
	AnimMoveHermite(g_detail_panel, 0.0, 0.0, 0.0, 180.0, delay, ANIM_FUNC_LINEAR, 1.0);
	AnimColor(g_detail_panel, 1.0, 1.0, 1.0, 1.0, delay, 0.0, ANIM_FUNC_LINEAR);
	AnimColor(g_detail_text, 0.0, 0.0, 0.0, 1.0, delay, 0.0, ANIM_FUNC_LINEAR);
	delay = 180.0 + delay;
	AnimColor(g_cursor, 1.0, 1.0, 1.0, 1.0, 300.0, delay, ANIM_FUNC_LINEAR);
}

slide_out()
{
	new Float:delay;
	AnimColor(g_cursor, 1.0, 1.0, 1.0, 0.0, 300.0, delay, ANIM_FUNC_LINEAR);
	AnimMoveHermite(g_detail_panel, g_out_right, 0.0, 0.0, 180.0, delay, ANIM_FUNC_LINEAR, 1.0);
	AnimColor(g_detail_panel, 1.0, 1.0, 1.0, 0.0, 180.0, delay, ANIM_FUNC_LINEAR);
	AnimColor(g_detail_text, 0.0, 0.0, 0.0, 0.0, 180.0, delay, ANIM_FUNC_LINEAR);
	delay = 180.0 + delay;
	AnimMoveHermite(g_menu_root, g_out_left, -10.0, 0.0, 420.0, delay, ANIM_FUNC_LINEAR, 1.0);
	delay = 210.0 + delay;
	AnimMoveHermite(g_back_panel, g_out_left, 0.0, 0.0, 420.0, delay, ANIM_FUNC_LINEAR, 1.0);
	delay = 210.0 + delay;
	AnimColor(g_main_title, 1.0, 1.0, 1.0, 1.0, 800.0, delay, ANIM_FUNC_LINEAR);
	AnimColor(g_main_panel, g_active_color[0], g_active_color[1], g_active_color[2], 1.0, 800.0, delay,
			ANIM_FUNC_LINEAR);
	delay = 400.0 + delay;
	AnimMoveHermite(g_main_panel, g_out_left, 30.0, 0.0, 420.0, delay, ANIM_FUNC_LINEAR, 1.0);
	wait_ms(1600); // until the last one is out
}

wait_slide()
{
	for(;;) {
		if(ANIM_DONE == AnimGetState(g_detail_panel, ANIM_MOVE)) { break; }
		sleep;
	}
}
