// /opt0/bn/script/music/music.bnx: Small 2.1.0, sc -d0 -t0 -\ -C+ -P+ -;+ -iinclude
// The music page: the albums to choose, by device, and their option menu

#include <core>
#include <bn>

#pragma dynamic 1500

#include "musicdb.inc"

#include "devimage.inc"

#include "stdmenu.inc"
#include "genmenu.inc"
#include "scroll.inc"

// What run_album_option asks for, besides 0
const OPTION_CLOSE = -1;        // closes the menu
const OPTION_ALBUM_CHANGED = 2; // reloads the album and closes the menu
const OPTION_RENAMED = 3;       // only the names are new

// The items of the option menus
const ITEM_CHECKOUT = 0;       // optmenu0: the hard disk
const ITEM_DELETE = 1;
const ITEM_INFORMATION = 2;
const ITEM_FAV_CHECKOUT = 0;   // optmenu1: the favorite albums
const ITEM_FAV_INFORMATION = 1;
const ITEM_CD_INFORMATION = 0; // optmenu2: the audio CD
const ITEM_PD_CHECKIN = 0;     // optmenu3: the portable device
const ITEM_PD_DELETE = 1;
const ITEM_PD_INFORMATION = 2;

const BUTTON_PD = 2; // on the page of the collection

#include "player.inc"

forward Float:get_node_x(node);
forward Float:get_node_y(node);
forward Float:get_node_z(node);

#include "wait.inc"

#include "tag.inc"

#include <float>

#include "imgsync.inc"

// Sleeps until msg arrives
wait_message(msg, &a, &b, &c, &d)
{
	while(!FindMessage(msg, a, b, c, d)) {
		sleep;
	}
}

is_packed(str[])
{
	return str[0] <= 0 || str[0] > 255; // a packed string has more in a cell
}

// maxlen is in cells
copy_string(dest[], src[], maxlen)
{
	new len = strlen(src) + 1;

	if(is_packed(src)) {
		len = (len + 3) / 4; // four characters in a cell
	}
	len = min(len, maxlen);
	for(new i; i < len; i++) {
		dest[i] = src[i];
	}
}

// dest stays packed or unpacked; maxlen is in cells
append_string(dest[], src[], maxlen)
{
	new dest_len;
	new src_len;
	new i;
	new room;

	dest_len = strlen(dest);
	src_len = strlen(src);
	if(is_packed(dest)) {
		room = maxlen * 4 - dest_len - 1;
		if(is_packed(src)) {
			for(i = 0; i < src_len && i < room; i++) {
				dest{dest_len + i} = src{i};
			}
		} else {
			for(i = 0; i < src_len && i < room; i++) {
				dest{dest_len + i} = src[i];
			}
		}
		new pad = 4 - (dest_len + i) % 4; // ends the last cell with zeros
		for(new j; j < pad; j++) {
			dest{dest_len + i + j} = 0;
		}
	} else {
		room = maxlen - dest_len - 1;
		if(is_packed(src)) {
			for(i = 0; i < src_len && i < room; i++) {
				dest[dest_len + i] = src{i};
			}
		} else {
			for(i = 0; i < src_len && i < room; i++) {
				dest[dest_len + i] = src[i];
			}
		}
		dest[dest_len + i] = 0;
	}

	return;
}

#include "xmlsync.inc"

// Returns the length of the attribute, 0 without the element
get_tag_attr(tag[], id[], attr[], value[], maxlen)
{
	if(0 == tag[0] || 0 == id[0]) {
		return 0;
	}
	new node = domFindTag(domRoot(), tag, id, 0);
	if(node) {
		new len = domGetData(node, attr, value, maxlen);
		if(0 == strcmp(attr, "src") || 0 == strcmp(attr, "href")) { // made full paths
			xmlMakeFullPath(value, maxlen);
		}
		return len;
	}
	return 0;
}

#include "text.inc"

#include "imgdec.inc"

#include "misc.inc"

new g_db_name[] = "music";
new g_shadow_colors[4] = {0x5F000000, 0x5F000000, 0x5F000000, 0x5F000000}; // the shadow of the labels

#include "string.inc"

#include "dom.inc"

#include "disc.inc"

#include "layout.inc"

new g_common_bg_name[] = "SCEI:CommonBG";

load_common_bg(link_id[], Float:fade_time)
{
	{
		new name[256];
		if(wndGetName(WND_BG, name, 256) && 0 == strcmp(name, g_common_bg_name)) {
			return;
		}
	}
	new url[256];
	get_tag_attr("LINK", link_id, "href", url, 256);
	xmlLoadStart(url, g_common_bg_name, "", XMLLOAD_BG);
	wait_xml_load();
	fade_in_background(fade_time);
}

#include "background.inc"

#include "bgmode.inc"

// The background camera follows this one, by these shares
link_bg_camera(Float:pos_follow, rot_follow)
{
	new bg_scene = wndGetScene(WND_BG);
	if(bg_scene) {
		SendMessage(bg_scene, TAG("LINK"), Camera(0), pos_follow, rot_follow, 0);
	}
}

#include "fileop.inc"

#include "focus.inc"

send_focus2(obj, target, z_offset, Float:sharp, Float:extra_w, Float:extra_h, Float:move_time, smoothing, blinking)
{
	if(!obj) {
		return;
	}
	SendMessage(obj, TAG("FOC0"), target, TAG(""), z_offset, sharp); // TAG(""): no class
	SendMessage(obj, TAG("FOC1"), extra_w, extra_h, move_time, smoothing);
	SendMessage(obj, TAG("FOC2"), blinking, 0, 0, 0);
}

public stdmenu_curr_group; // the MENUGROUP of the menu shown

// Returns 0 if there is no such menu
find_menu_group(id[])
{
	stdmenu_curr_group = domFindTag(domRoot(), "MENUGROUP", id, 0);
	if(stdmenu_curr_group) {
		return 1;
	}
	return 0;
}

#include "validate.inc"

// The menu and the item that cross goes back to; returns 0 without them
get_menu_return(ret_group[], ret_item[], group_len, item_len)
{
	if(!stdmenu_curr_group) {
		return 0;
	}
	if(!domGetData(stdmenu_curr_group, "retgroup", ret_group, group_len)) {
		return 0;
	}
	if(!domGetData(stdmenu_curr_group, "retitem", ret_item, item_len)) {
		return 0;
	}
	return 1;
}

get_menu_title(label[], maxlen)
{
	if(!stdmenu_curr_group) {
		return 0;
	}
	new title = domFirstChild(stdmenu_curr_group, "TITLE");
	if(!title) {
		return 0;
	}
	if(!domGetData(title, "label", label, maxlen)) {
		return 0;
	}
	return 1;
}

count_menu_items()
{
	new count;

	if(!stdmenu_curr_group) {
		return -1;
	}
	for(new node = domFirstChild(stdmenu_curr_group, "ITEM"); node; node = domNext(node, "ITEM")) {
		count++;
	}
	return count;
}

find_menu_item_index(id[])
{
	new index;

	if(!stdmenu_curr_group) {
		return -1;
	}
	for(new node = domFirstChild(stdmenu_curr_group, "ITEM"); node; node = domNext(node, "ITEM")) {
		new value[64];
		domGetData(node, "id", value, 64);
		if(!strcmp(value, id)) {
			return index;
		}
		index++;
	}
	return -1;
}

// Returns 0 if there is no such item
get_item_attr(index, attr[], value[], maxlen)
{
	new i;

	if(!stdmenu_curr_group || index < 0) {
		return 0;
	}
	new node;
	for(node = domFirstChild(stdmenu_curr_group, "ITEM"); node && i < index; node = domNext(node, "ITEM")) {
		i++;
	}
	if(!node) {
		return 0;
	}
	return domGetData(node, attr, value, maxlen);
}

// One menu of pop_std_menu, on an object of its own
public std_menu_core()
{
	new title[64];

	GetArg("title", title, 64);
	new group[64];
	GetArg("group", group, 64);
	new id[64];
	GetArg("id", id, 64);
	sleep;
	new self = Self();
	new Float:screen_w;
	new Float:screen_h;
	get_screen_size3(screen_w, screen_h);
	new manager;
	new result;
	new side;
	new mode;
	{
		new init_manager;
		new init_side;
		new init_result;
		new init_mode;
		wait_message(TAG("INIT"), init_manager, init_side, init_result, init_mode); // from pop_std_menu
		manager = init_manager;
		side = init_side;
		result = init_result;
		mode = init_mode;
	}

	find_menu_group(group);
	if(MENU_MODE_GROUP == mode) {
		get_menu_title(title, 64);
	}
	sleep;
	new title_label;
	new menu;
	new scroll_bar;
	rebuild: // for MENU_REDRAW
	new selected;
	new item_count;
	if(MENU_MODE_GROUP == mode) { // the items of a MENUGROUP
		item_count = item_count + count_menu_items();
		selected = find_menu_item_index(id);
		if(selected < 0) { // no such item: the first
			selected = 0;
		}
	}

	sleep;

	// Items that the page adds
	item_count = item_count + count_extra_items(side, result, mode, title, group, id, selected);
	if(item_count <= 0 || selected < 0) { // nothing to show
		goto finish;
	}

	// The title, above the items
	title_label = CreateLabel(self);
	{
		new Float:x;
		new Float:y;
		get_list_title_pos(0, item_count, 1, x, y);
		SetPos(title_label, 0.0 * screen_w, screen_h * y, 0.0, 0);
		SetColor(title_label, 0.902, 0.902, 0.215, 0.0);
		AnimColor(title_label, 0.902, 0.902, 0.215, 1.0, 300.0, 0.0, ANIM_FUNC_LINEAR);
		SetOptionI(title_label, TAG("FONT"), FontID(0));
		SetOptionS(title_label, TAG("UTF8"), title);
		SetOptionI(title_label, TAG("FSIZ"), 17);
		SetOptionI(title_label, TAG("ZSRT"), ZSORT_OVERLAY);
		SetOptionI(title_label, TAG("HALN"), ALIGN_CENTER);
		SetOptionI(title_label, TAG("VALN"), ALIGN_CENTER);
	}

	sleep;

	// The menu under the title
	menu = CreateNull(self);
	new columns = 1;
	new rows = 5;
	{
		new Float:y;
		get_list_top(item_count, 1, y);
		SetPos(menu, 0.0 * screen_w, screen_h * y, 0.0, 0);
		SetOptionI(menu, TAG("ZSRT"), ZSORT_OVERLAY);
		AttachScript(menu, "general_menu", "general_menu");
		SetPubVar(menu, "manager", Self());
		SetPubVar(menu, "focus", GetPubVar(manager, "focus_glowfly"));
		SetPubVar(menu, "pad_enable", PAD_CROSS);
		rows = item_count >= 8 ? 8 : item_count;
		SendMessage(menu, TAG("INUM"), item_count, 0, 0, 0);
		SendMessage(menu, TAG("CLRW"), columns, rows, 0, 0);
		SendMessage(menu, TAG("PADL"), -1, 1, 0, 0); // up and down only
		SendMessage(menu, TAG("DIST"), 0, 0.0583 * screen_h, 0, 0); // the height of a row
		SendMessage(menu, TAG("MGIN"), 2, 2, 0, 0); // spare rows above and below
		SendMessage(menu, TAG("MODE"), MENU_TYPE_POPUP, SCROLL_LINE, 0, 0);
		SendMessage(menu, TAG("ANIM"), 200.0, 0, ANIM_FUNC_EXPONENT, 0);
		SendMessage(menu, TAG("OFFA"), -1.0, 0, 0, 0); // the spare rows are not visible
		SendMessage(menu, TAG("IDLA"), 1.0, 0, 0, 0);
		SendMessage(menu, TAG("REPT"), 100.0, 100.0, 0, 0);
		SendMessage(menu, TAG("SLCT"), selected, 0, 0, 0);
		SendMessage(menu, TAG("FOCS"), TAG("FRST"), 0, 0, 0);
	}

	sleep;

	// A scroll bar for more than a page
	if(item_count > rows * columns) {
		scroll_bar = CreateNull(self);
		new Float:bar_x;
		new Float:bar_y;
		new Float:list_x;
		new bar_side;
		if(side == MENU_SIDE_RIGHT) {
			bar_side = MENU_SIDE_RIGHT;
		}
		get_list_pos(bar_side, item_count, 1, list_x, bar_y);
		get_scroll_bar_pos(bar_side, item_count, 1, bar_x, bar_y);
		SetPos(scroll_bar, screen_w * (bar_x - list_x), screen_h * bar_y, 0.0, 0);
		get_list_body_height(item_count, 1, bar_y);
		SetOptionI(scroll_bar, TAG("ZSRT"), ZSORT_OVERLAY);
		AttachScript(scroll_bar, _, "scroll_bar");
		SetPubVar(scroll_bar, "manager", Self());
		SetPubVar(scroll_bar, "focus", GetPubVar(manager, "focus_glowfly"));
		SetPubVar(scroll_bar, "height", screen_h * (bar_y + 0.0583 * 2.0));
	}

	sleep;
	for(;;) {
		result = 0;
		new msg;
		new a;
		new b;
		new c;

		while(RecvMessage(msg, a, b, c)) {
			if(msg == TAG("ITEM")) { // a: the menu, b: the path, c: the index
				if(a == menu) {
					new index = c;
					new label[64];
					if(MENU_MODE_GROUP == mode) {
						get_item_attr(index, "label", label, 64);
					}
					fill_menu_item(side, mode, index, group, label);
					new item = create_label_item(b, label);
					SendMessage(a, TAG("ITEM"), item, c, 0, 0);
				}
			}

			if(msg == TAG("PUSH")) { // a: the index, b: the button
				SendMessage(menu, TAG("PUSH"), 0, 0, 0, 0); // the menu waits for it
				SendMessage(menu, TAG("FOCS"), TAG("FOUT"), 0, 0, 0);
				selected = a;
				if(MENU_MODE_GROUP == mode) {
					get_item_attr(selected, "id", id, 64);
				}
				result = handle_menu_push(manager, side, mode, selected, b, title, group, id);
				if(MENU_MODE_GROUP == mode) {
					apply_result(result, selected, group, id);
				}
				if(result < MENU_REOPEN) { // the same menu goes on
					SendMessage(menu, TAG("FOCS"), TAG("RTRN"), 0, 0, 0);
				}
			}
		}

		// The scroll bar follows the menu
		if(scroll_bar) {
			new scroll_top = GetPubVar(menu, "scroll_top");
			SetPubVar(scroll_bar, "top", float(scroll_top) / float(item_count));
			SetPubVar(scroll_bar, "length", float(rows * columns) / float(item_count));
		}

		if(result >= MENU_REDRAW) {
			SetSystemParam(SYS_PADHELP, 0);
			SendMessage(menu, TAG("FOCS"), TAG("FOUT"), 0, 0, 0);
			break;
		}

		if(ScriptState(menu) == SCRIPT_FINISHED) {
			break;
		}
		sleep;
	}

	finish:
	// What pop_std_menu opens next
	if(result >= MENU_REOPEN) {
		SendMessageStr(manager, TAG("TITL"), title);
		SendMessageStr(manager, TAG("GRUP"), group);
		SendMessageStr(manager, TAG("IDTY"), id);
		SendMessage(manager, TAG("FNSH"), result, mode, selected, 0);
	}

	// Fade out
	if(menu) {
		SendMessage(menu, TAG("FADE"), 0, 300.0, 0, 0);
	}
	if(title_label) {
		AnimColor(title_label, 0.902, 0.902, 0.215, 0.0, 300.0, 0.0, ANIM_FUNC_LINEAR);
	}

	// As long as the fades
	wait_ms(300);
	if(menu) {
		Destroy(menu);
		menu = 0;
	}
	if(scroll_bar) {
		Destroy(scroll_bar);
		scroll_bar = 0;
	}
	if(title_label) {
		Destroy(title_label);
		title_label = 0;
	}
	if(result == MENU_REDRAW) { // the same menu again
		goto rebuild;
	}
	return selected;
}

// Shows an option menu and those it leads to; prefix is not used
pop_std_menu(prefix[], group[], flags, select)
{
	new result;
	new mode;
	new side = flags & 0x3;
	new Float:screen_w;
	new Float:screen_h;

	get_screen_size3(screen_w, screen_h);
	new menu_obj = CreateNull(Disp2D(0));
	if(MENU_SIDE_LEFT == side || side == 2) { // 2 is the left too
		new Float:x;
		new Float:y;
		get_list_pos(MENU_SIDE_LEFT, 5, 1, x, y);
		SetPos(menu_obj, screen_w * x, 0.0, 0.0, 0);
	} else if(side == MENU_SIDE_RIGHT) {
		new Float:x;
		new Float:y;
		get_list_pos(MENU_SIDE_RIGHT, 5, 1, x, y);
		SetPos(menu_obj, screen_w * x, 0.0, 0.0, 0);
	}

	new backdrop;
	new backdrop_kind = flags & 0x300;

	// Darken that half of the screen
	if(0 != backdrop_kind) {
		backdrop = CreatePlane(Disp2D(0));
		if(MENU_SIDE_LEFT == side) {
			SetPos(backdrop, 0.25 * screen_w, 0.5 * screen_h, 0.0, 0);
		} else if(side == MENU_SIDE_RIGHT) {
			SetPos(backdrop, 0.75 * screen_w, 0.5 * screen_h, 0.0, 0);
		}
		SetLocalScale(backdrop, 0.5 * screen_w, 2.0 * (0.364 * screen_h), 0.0);
		SetColor(backdrop, 0.0, 0.0, 0.0, 0.0);
		AnimColor(backdrop, 0.0, 0.0, 0.0, 0.3, 500.0, 0.0, ANIM_FUNC_LINEAR);
		SetOptionI(backdrop, TAG("ZSRT"), ZSORT_BACKGROUND);
		if(backdrop_kind == MENU_BACKDROP_FADED) {
			SetOptionI(backdrop, TAG("FDEG"), 1);
		}
	}

	new cur_title[64];
	new cur_group[64];
	new cur_id[64];
	copy_string(cur_group, prefix, 64); // redundant as written
	copy_string(cur_group, group, 64);
	find_menu_group(cur_group);
	if(!get_item_attr(select, "id", cur_id, 64)) {
		cur_id = "";
	}
	sleep;
	for(;;) { // a menu each time
		new args[256];
		sprintf(args, "title = %s ; group = %s ; id = %s", cur_title, cur_group, cur_id);
		AttachScript(menu_obj, "std_menu_core", _, args);
		SendMessage(menu_obj, TAG("INIT"), Self(), side, result, mode);
		for(;;) {
			new msg;
			new a;
			new b;
			new c;
			new str[64];

			// What to open next
			while(RecvMessageStr(msg, str, 64)) {
				if(msg == TAG("TITL")) {
					copy_string(cur_title, str, 64);
				}
				if(msg == TAG("GRUP")) {
					copy_string(cur_group, str, 64);
				}
				if(msg == TAG("IDTY")) {
					copy_string(cur_id, str, 64);
				}
			}

			if(FindMessage(TAG("FNSH"), a, b, c)) { // a: the result, b: the mode
				result = a;
				mode = b;
			}
			if(ScriptState(menu_obj) == SCRIPT_FINISHED) {
				break;
			}
			sleep;
		}

		if(result >= MENU_CANCEL) { // nothing more to open
			break;
		}
	}

	if(0 != backdrop) {
		AnimColor(backdrop, 0.0, 0.0, 0.0, 0.0, 300.0, 0.0, ANIM_FUNC_LINEAR);
		wait_ms(300);
		Destroy(backdrop);
	}

	if(menu_obj) {
		Destroy(menu_obj);
	}
	return result;
}

// Makes group and id those of the next menu
apply_result(&result, index, group[], id[])
{
	if(result == MENU_RETURN) { // the same menu
	} else if(result == MENU_SUBMENU) { // the group that the item opens
		new sub_group[64];
		get_item_attr(index, "subgroup", sub_group, 64);
		printf("%s -------------\n", sub_group);
		if(!strcmp(sub_group, "")) {
			printf("WARNING: nothing sub item !!\n");
		} else {
			// So that cross comes back here
			set_menu_return(sub_group, group, id);
			copy_string(group, sub_group, 64);
		}
	} else if(result == MENU_BACK) { // the group that this one goes back to
		new ret_group[64];
		new ret_item[64];
		get_menu_return(ret_group, ret_item, 64, 64);
		printf(" %d, %s, %s, %s, %s \n", index, group, id, ret_group, ret_item);
		if(!strcmp(ret_group, "") || !strcmp(ret_item, "")) {
			printf("WARNING: nothing return menu !!\n");
			result = MENU_CLOSED; // so the menu closes
		} else {
			copy_string(group, ret_group, 64);
			copy_string(id, ret_item, 64);
		}
	}
}

create_label_item(parent, label[])
{
	new item;

	item = CreateLabelShadow(parent);
	SetOptionP(item, TAG("SCL4"), g_shadow_colors, 4);
	SetOptionI(item, TAG("SX64"), 2 * 64); // a shadow 2 pixels away
	SetOptionI(item, TAG("SY64"), 2 * 64);
	SetColor(item, 0.215, 0.708, 0.999, 0.0);
	SetOptionI(item, TAG("ALPH"), BLEND_ADD);
	SetOptionI(item, TAG("FONT"), FontID(0));
	SetOptionS(item, TAG("UTF8"), label);
	SetOptionI(item, TAG("FSIZ"), 15);
	SetOptionI(item, TAG("HALN"), ALIGN_CENTER);
	SetOptionI(item, TAG("VALN"), ALIGN_CENTER);
	AttachScript(item, "label_item", "label_item");
	SetPubVar(item, "pad_enable", PAD_CIRCLE);
	return item;
}

new g_focus_box; // the name and the number of the selected album

create_focus_box(Float:x, Float:y)
{
	if(!g_focus_box) {
		g_focus_box = CreateNull(Disp2D(0));
		SetPos(g_focus_box, x, y, 0.0, 0);
		SetOptionI(g_focus_box, TAG("ZSRT"), ZSORT_OVERLAY);
		AttachScript(g_focus_box, _, "focus_box");
	}
}

// line is 0 to 2
set_box_header(line, text[])
{
	if(g_focus_box) {
		switch(line) {
			case 0: {
				SendMessageStr(g_focus_box, TAG("HED0"), text);
			}
			case 1: {
				SendMessageStr(g_focus_box, TAG("HED1"), text);
			}
			case 2: {
				SendMessageStr(g_focus_box, TAG("HED2"), text);
			}
		}
	}
}

set_box_footer(text[])
{
	if(g_focus_box) {
		SendMessageStr(g_focus_box, TAG("FOOT"), text);
	}
}

fade_box(Float:alpha, Float:duration, Float:red, Float:green, Float:blue)
{
	if(g_focus_box) {
		SendMessage(g_focus_box, TAG("FADE"), alpha, duration, 0, 0);
		SendMessage(g_focus_box, TAG("FCOL"), red, green, blue, duration);
	}
}

fade_box_header(Float:alpha, Float:duration, Float:red, Float:green, Float:blue)
{
	if(g_focus_box) {
		SendMessage(g_focus_box, TAG("FAD1"), alpha, duration, 0, 0);
		SendMessage(g_focus_box, TAG("FCL1"), red, green, blue, duration);
	}
}

fade_box_footer(Float:alpha, Float:duration, Float:red, Float:green, Float:blue)
{
	if(g_focus_box) {
		SendMessage(g_focus_box, TAG("FAD2"), alpha, duration, 0, 0);
		SendMessage(g_focus_box, TAG("FCL2"), red, green, blue, duration);
	}
}

set_box_focus(focus_obj)
{
	if(g_focus_box) {
		SetPubVar(g_focus_box, "focus", focus_obj);
	}
}

focus_box_slot(slot)
{
	if(g_focus_box) {
		SendMessage(g_focus_box, TAG("FOCS"), slot, 0, 0, 0);
	}
}

unfocus_box()
{
	if(g_focus_box) {
		SendMessage(g_focus_box, TAG("FOUT"), 0, 0, 0, 0);
	}
}

new g_device_image;
new Float:g_device_x = 130.0;
new Float:g_device_y = 350.0;
new Float:g_device_w = 512.0;
new Float:g_device_h = 512.0;

set_box_title(text[])
{
	set_box_header(0, text);
}

create_device_image()
{
	g_device_image = CreatePlane(Camera(0));
	SetPos(g_device_image, g_device_x, g_device_y, 0.0, Disp2D(0));
	SetRot(g_device_image, 0.0, 0.0, 0.0, Disp2D(0), 0);
	SetColor(g_device_image, 1.0, 1.0, 1.0, 0.0); // not visible yet
	SetScale(g_device_image, g_device_w, g_device_h, 1.0);
	SetOptionI(g_device_image, TAG("ZSRT"), ZSORT_BACKGROUND);
	SetOptionI(g_device_image, TAG("ALPH"), BLEND_ADD);
	SetOptionF(g_device_image, TAG("ZOFS"), -100.0);
	AttachScript(g_device_image, _, "device_image");
}

// device is a DEVICE_*, any other for no image
show_device_image(device)
{
	if(!g_device_image) {
		return;
	}
	if(device == DEVICE_DISC) {
		SendMessageStr(g_device_image, TAG("IMAG"), "file:/opt0/bn/data/tex/device_image/disc.tm2");
		SendMessage(g_device_image, TAG("POS"), g_device_x, g_device_y - 15.0, 0, 0);
	} else if(device == DEVICE_HDD) {
		SendMessageStr(g_device_image, TAG("IMAG"), "file:/opt0/bn/data/tex/device_image/hdd.tm2");
		SendMessage(g_device_image, TAG("POS"), g_device_x, g_device_y, 0, 0);
	} else if(device == DEVICE_MC) {
		SendMessageStr(g_device_image, TAG("IMAG"), "file:/opt0/bn/data/tex/device_image/mc.tm2");
		SendMessage(g_device_image, TAG("POS"), g_device_x - 30.0, 5.0 + g_device_y, 0, 0);
	} else if(device == DEVICE_USB) {
		SendMessageStr(g_device_image, TAG("IMAG"), "file:/opt0/bn/data/tex/device_image/usb.tm2");
		SendMessage(g_device_image, TAG("POS"), 30.0 + g_device_x, g_device_y, 0, 0);
	} else {
		SendMessageStr(g_device_image, TAG("IMAG"), "");
	}
}

new g_caption_labels2[2][2]; // two pairs of lines, shown in turn
new g_caption_index2; // the pair to use next
new Float:g_caption_x2;
new Float:g_caption_y2;

create_captions(shadow)
{
	new i;
	new j;
	{
		new Float:screen_w;
		new Float:screen_h;
		get_screen_size3(screen_w, screen_h);
		g_caption_x2 = 0.546875 * screen_w;
		g_caption_y2 = 0.5 * screen_h;
	}

	for(i = 0; i < 2; i++) {
		for(j = 0; j < 2; j++) {
			if(!shadow) {
				g_caption_labels2[i][j] = CreateLabel(Disp2D(0));
			} else {
				g_caption_labels2[i][j] = CreateLabelShadow(Disp2D(0));
			}
			SetPos(g_caption_labels2[i][j], g_caption_x2, g_caption_y2, 0.0, 0);
			SetOptionI(g_caption_labels2[i][j], TAG("FONT"), FontID(0));
			SetOptionI(g_caption_labels2[i][j], TAG("HALN"), ALIGN_LEFT);
			SetOptionI(g_caption_labels2[i][j], TAG("VALN"), ALIGN_CENTER);
			SetOptionI(g_caption_labels2[i][j], TAG("FSIZ"), 17);
			if(shadow) {
				SetOptionP(g_caption_labels2[i][j], TAG("SCL4"), g_shadow_colors, 4);
				SetOptionI(g_caption_labels2[i][j], TAG("SX64"), 2 * 64);
				SetOptionI(g_caption_labels2[i][j], TAG("SY64"), 2 * 64);
			}

			SetColor(g_caption_labels2[i][j], 0.7843, 0.7843, 0.7843, 0.0);
		}
	}
}

show_caption2(line1[] = "", line2[] = "", Float:target_a, Float:duration, Float:delay)
{
	new incoming = g_caption_index2;

	g_caption_index2 = ++g_caption_index2 & 1;
	new outgoing = g_caption_index2;
	SetOptionS(g_caption_labels2[incoming][0], TAG("UTF8"), line1);
	SetOptionS(g_caption_labels2[incoming][1], TAG("UTF8"), line2);
	if(strlen(line2) > 0) { // two lines, 24 pixels apart
		SetPos(g_caption_labels2[incoming][0], g_caption_x2, g_caption_y2 - 12.0, 0.0, 0);
		SetPos(g_caption_labels2[incoming][1], g_caption_x2, 12.0 + g_caption_y2, 0.0, 0);
	} else {
		SetPos(g_caption_labels2[incoming][0], g_caption_x2, g_caption_y2, 0.0, 0);
		SetPos(g_caption_labels2[incoming][1], g_caption_x2, g_caption_y2, 0.0, 0);
	}
	AnimColor(g_caption_labels2[incoming][0], 0.7843, 0.7843, 0.7843, target_a, duration, delay, ANIM_FUNC_LINEAR);
	AnimColor(g_caption_labels2[incoming][1], 0.7843, 0.7843, 0.7843, target_a, duration, delay, ANIM_FUNC_LINEAR);

	// The old text goes twice as fast
	AnimColor(g_caption_labels2[outgoing][0], 0.7843, 0.7843, 0.7843, 0.0, 0.5 * duration, 0.0, ANIM_FUNC_LINEAR);
	AnimColor(g_caption_labels2[outgoing][1], 0.7843, 0.7843, 0.7843, 0.0, 0.5 * duration, 0.0, ANIM_FUNC_LINEAR);
}

// By MUSIC_ALBUM_*
new g_option_groups[4][3] = {"optmenu1", "optmenu0", "optmenu2", "optmenu3"};
new g_album_device[4] = {DEVICE_HDD, DEVICE_HDD, DEVICE_DISC, DEVICE_USB};

set_caption_pos2(Float:x, Float:y)
{
	g_caption_x2 = x;
	g_caption_y2 = y;
}

load_page(link_id[], args[])
{
	if(!strcmp(link_id, "top")) { // a built-in page
		xmlLoadStart("$$BUILDIN_TOPMENU$$", _, args, XMLLOAD_MAIN);
	} else {
		new url[256];
		get_tag_attr("LINK", link_id, "href", url, 256);
		xmlLoadStart(url, _, args, XMLLOAD_MAIN);
	}
	wait_xml_load();
}

open_info_page(link_id[], edit_mode, watch)
{
	new url[256];
	new args[16];
	sprintf(args, "editmode=%d;media_watcher=%d", edit_mode, watch);
	get_tag_attr("LINK", link_id, "href", url, 256);
	xmlLoadStart(url, _, args, XMLLOAD_MODAL);
	wait_xml_load();
}

set_aval_int(name[], value)
{
	new text[16];
	sprintf(text, "%d", value);
	avalSet(name, text);
}

get_aval_int(name[])
{
	new text[16];
	if(0 != avalGetValue(name, 0, text, 16)) {
		return 0; // not set
	}
	return atoi(text);
}

// Only sets a variable that has no value yet
init_aval_int(name[], value)
{
	new text[16];
	if(0 != avalGetValue(name, 0, text, 16)) {
		set_aval_int(name, value);
	}
}

#include "playerctl.inc"

public idx = -1; // of the player; below 0 the watchers do not start
new Float:g_screen_w;
new Float:g_screen_h;
public camera_focus; // the camera looks at it
public camera_uptgt; // not used
public focus_glowfly; // the focus object
new g_active; // takes the pad: g_mode_buttons or g_album
new g_mode_buttons;
new g_album; // the general_menu of the albums
new g_default_icon;
new g_next_link[256]; // a LINK id, "top" or "player"
new g_next_args[256];
new g_quit;
new g_disc_type; // CDVD_*
new g_pd_event; // not read
new g_start_mode; // MUSIC_ALBUM_FAVORITE or MUSIC_ALBUM_COLLECTION
new g_album_title[256];
new g_album_mode; // MUSIC_ALBUM_*
new g_album_select;
new g_album_count; // below 0 an error
new g_album_idle; // it has stopped moving
new g_enter_album; // the focus goes into it when it stops
new g_content_path[256]; // the folder of the selected album
new g_album_tracks[16]; // the number of tracks, as text
public music_quality; // QUALITY_*
new g_pd_tracks = -2; // below 0 no device
new g_cd_items; // 1 with an audio CD
new g_pd_items; // always 0
new g_db_open;
new g_pd_result; // the last error of query_album
new g_album_no; // the album of the last visit, or ALBUM_NO_*
new g_idle_since = -1; // in seconds; below 0 the pad is in use
new g_hold_compression = -1; // 1 once PLAYER_HOLD_COMPRESSION is done

// Doubles the single quotes, for an SQL string
escape_sql(dest[], src[])
{
	new len = strlen(src);
	new out;

	for(new i; i < len; i++) {
		if(src{i} == '\'') {
			dest{out++} = '\'';
			dest{out++} = '\'';
		} else if(src{i} == '\\') {
			// The same as the else below
			dest{out++} = '\\';
		} else {
			dest{out++} = src{i};
		}
	}
	dest{out} = 0;
}

public main()
{
	g_next_link = "top";
	g_next_args = "";
	init_page();
	while(1 != g_quit) {
		handle_messages();
		sleep;
	}
	close_page();
	if(0 != strcmp(g_next_link, "player")) { // the other pages have no player
		stop_player();
	} else if(MUSIC_ALBUM_PD != g_album_mode) {
		// The check of the portable device would go on: stops it
		set_aval_int("MusicCheckoutCancel", 1);
	}
	fade_background(0, 0, 600.0);
	load_page(g_next_link, g_next_args);
}

// Opens the albums of "mode", or the album of the last visit
init_page()
{
	get_screen_size3(g_screen_w, g_screen_h);
	start_top_page(0); // clears the history
	load_common_bg("bg", 1000.0);
	set_background_poor(600.0, 0);
	create_camera();
	link_bg_camera(2.0, 0);
	reset_bg_camera();
	focus_glowfly = create_focus_plane2("focus");
	g_quit = 0;
	g_disc_type = CDVD_NO_DISC;
	g_pd_event = -1;
	g_album_title = "";
	g_album_select = 0;
	g_album_idle = 0;
	set_aval_int("MediaWatcherFlag", 1); // the device watcher waits
	set_aval_int("MusicMediaChanged", 0);
	set_aval_int("MusicChannelMode", CHANNEL_ALBUM);
	init_aval_int("MusicAlbumMode", MUSIC_ALBUM_COLLECTION);
	init_aval_int("MusicPrefNewDisc", 0);
	new from_arg;
	{
		new mode_arg[64];
		GetArg("mode", mode_arg, 64);

		// The page: from the top menu with "mode", from the player without
		if(!strcmp("favorite", mode_arg)) {
			g_album_mode = MUSIC_ALBUM_FAVORITE;
			g_start_mode = MUSIC_ALBUM_FAVORITE;
			from_arg = 1;
		} else if(!strcmp("collection", mode_arg)) {
			g_album_mode = MUSIC_ALBUM_COLLECTION;
			g_start_mode = MUSIC_ALBUM_COLLECTION;
			from_arg = 1;
		} else { // back from the player
			g_album_mode = get_aval_int("MusicAlbumMode");
			g_start_mode = g_album_mode;
			g_album_no = get_aval_int("MusicAlbumNo");
			if(g_album_no == ALBUM_NO_CD) {
				g_album_mode = MUSIC_ALBUM_CD;
			} else if(g_album_no == ALBUM_NO_PD) {
				g_album_mode = MUSIC_ALBUM_PD;
			}
			from_arg = 0;
		}

		printf("============ current_album_no = %d\n", g_album_no);
	}

	// The device, the box of the album and the captions
	g_default_icon = load_icon_texture("default_icon");
	create_device_image();
	show_device_image(g_album_device[g_album_mode]);
	create_focus_box(0.7625 * g_screen_w, 0.5 * g_screen_h);
	fade_box(0.0, 0.0, 1.0, 1.0, 1.0);
	set_box_focus(focus_glowfly);
	set_box_title("");
	create_captions(0);
	set_caption_pos2(0.546875 * g_screen_w, 0.5 * g_screen_h);
	g_mode_buttons = create_mode_buttons();

	// The radio button that was chosen
	if(g_album_no < 0) {
		SetPubVar(g_mode_buttons, "select", -g_album_no); // 1 the CD, 2 the portable device
		SetPubVar(g_mode_buttons, "cursor", -g_album_no);
		if(-g_album_no + 1 == MUSIC_ALBUM_PD) {
			set_aval_int("MediaWatcherFlag", 0); // the device watcher runs
		}
	} else {
		SetPubVar(g_mode_buttons, "select", 0);
		SetPubVar(g_mode_buttons, "cursor", 0);
	}
	g_active = g_mode_buttons;
	g_album = 0;
	new enter;
	if(from_arg) {
		enter = 0;
	} else {
		enter = 1; // the focus goes to the album
	}
	new mode = g_album_mode;
	g_album_mode--; // so that change_album reloads it
	change_album(mode, 0, enter);
	if(idx >= 0) {
		// The watchers of the disc and of the portable device
		new args[256];
		sprintf(args, "owner = %d", Self());
		new media_watcher = CreateNull(Self());
		AttachScript(media_watcher, "media_watcher_main", _, args);
		SetPubVar(media_watcher, "idx", idx);
		new pd_watcher = CreateNull(Self());
		sprintf(args, "owner = %d; initial = %d", Self(), get_aval_int("PDTracks"));
		set_aval_int("MusicCheckoutCancel", 0);
		AttachScript(pd_watcher, "pd_watcher_main", _, args);
		SetPubVar(pd_watcher, "idx", idx);
	} else {
		printf("===================== NOT INITIALIZED\n");
	}
	new repeat_mode;
	new shuffle_mode;

	// The settings of the player
	playerExecCommand(PLAYER_GET_PREFS, music_quality, repeat_mode, shuffle_mode);
	set_aval_int("MusicPrefQuality", music_quality);
	set_aval_int("MusicRepeatMode", repeat_mode);
	set_aval_int("MusicShuffleMode", shuffle_mode);
}

close_page()
{
	if(g_mode_buttons) {
		SendMessage(g_mode_buttons, TAG("FOCS"), TAG("FOUT"), 0, 0, 0);
	}
	if(g_album) {
		SendMessage(g_album, TAG("FOCS"), TAG("FOUT"), 0, 0, 0);
	}
	datClose();
	set_aval_int("MusicAlbumMode", g_album_mode);
}

new g_init_status = -2; // below 0 until the player has started, 0 on an error

handle_messages()
{
	if(g_init_status < 0) {
		playerExecCommand(PLAYER_GET_INIT, g_init_status);
		if(0 == g_init_status) {
			printf("INIT ERR\n");
			show_unit_warning();
			go_to_top();
			return 0;
		}
	}

	new msg;
	new a;
	new b;
	new c;
	while(RecvMessage(msg, a, b, c)) {
		if(g_active == g_mode_buttons) {
			// The radio buttons
			if(msg == TAG("CHNG")) {
				change_album(a + g_start_mode, 1, 1); // a: the button
			}
			if(msg == TAG("FOCS")) {
				on_buttons_focus(a); // a: the direction
			}
			if(msg == TAG("PUSH")) {
				on_buttons_push(b); // b: the pad button
			}
		}

		if(g_active == g_album) {
			// The album
			if(msg == TAG("FOCS")) {
				on_album_focus(a);
			}
			if(msg == TAG("PUSH")) {
				on_album_push(b);
			}
		}

		if(msg == TAG("ITEM")) {
			send_album_item(a, b, c, g_album_count); // a: the menu, b: the path, c: the index
		}
		if(msg == TAG("PUSH")) {
			on_push(b);
		}
		if(msg == TAG("DISC")) {
			on_disc_change(a); // a: CDVD_*
		}
		if(msg == TAG("PDEV")) {
			on_pd_change(a); // a: the tracks
		}
	}

	update_album_info();
	update_buttons_pad_help();
	new cursor = GetPubVar(g_mode_buttons, "cursor");

	// The device watcher runs only on its button
	if(cursor == BUTTON_PD) {
		new pressed;
		new released;
		new held;
		PadState(held, pressed, released, _, -1);
		if(0 == pressed && 0 == released) {
			if(g_idle_since > 0) {
				new elapsed = tickcount() / 1000;
				elapsed = elapsed - g_idle_since;

				// Half an hour with an idle pad
				if(elapsed > 1800 || elapsed < 0) {
					set_aval_int("MediaWatcherFlag", 1);
				}
			} else {
				set_aval_int("MediaWatcherFlag", 0);
				g_idle_since = tickcount() / 1000;
			}
		} else {
			set_aval_int("MediaWatcherFlag", 0);
			g_idle_since = -1;
		}
	} else if(get_aval_int("MediaWatcherFlag")) {
		new pd_tracks;
		new prev_tracks;
		pd_tracks = get_aval_int("PDTracks");
		prev_tracks = get_aval_int("PrevTracks");
		if(g_album_mode == MUSIC_ALBUM_PD) {
			// The portable device has changed
			if(prev_tracks != pd_tracks || prev_tracks < 0) {
				set_aval_int("MediaWatcherFlag", 0);
			}
		} else {
			set_aval_int("MediaWatcherFlag", 1);
		}
		g_idle_since = -1;
	}

	return 1;
}

// From the album to the radio buttons, from them to the top page
go_back()
{
	if(g_active == g_album) {
		sndSePlay(SE_CANCEL);
		SendMessage(g_album, TAG("FOCS"), TAG("FOUT"), 0, 0, 0);
		unfocus_box();
		dim_album();
		sleep;
		sleep;
		g_active = g_mode_buttons;
		light_buttons();
		SendMessage(g_mode_buttons, TAG("FOCS"), TAG("FRST"), 0, 0, 0);
		g_enter_album = 0;
	} else {
		go_to_top();
		sndSePlay(SE_CANCEL);
		return;
	}
}

on_push(button)
{
	if(button == TAG("RDWN")) { // cross
		go_back();
	}
}

on_pd_change(tracks)
{
	g_pd_event = tracks;
	if(MUSIC_ALBUM_FAVORITE == g_start_mode) {
		return;
	}
	if(MUSIC_ALBUM_PD != g_album_mode) {
		// Another album is shown
		return;
	}
	if(g_active == g_album) {
		go_back();
	}
	g_album_mode = MUSIC_ALBUM_COLLECTION; // so that change_album reloads it
	if(tracks < 0) {
		change_album(MUSIC_ALBUM_PD, 0, 1);
	} else {
		change_album(MUSIC_ALBUM_PD, 1, 1);
	}
}

on_disc_change(type)
{
	printf("======= on_any_disc\n");
	g_disc_type = type;
	if(MUSIC_ALBUM_FAVORITE == g_start_mode) {
		return;
	}
	if(MUSIC_ALBUM_CD != g_album_mode) {
		return;
	}
	if(g_disc_type <= CDVD_DETECTING) { // no disc, or not known yet
		if(g_active == g_album) {
			go_back();
		}
		g_album_mode = MUSIC_ALBUM_COLLECTION; // so that change_album reloads it
		change_album(MUSIC_ALBUM_CD, 0, 0);
	} else {
		g_album_mode = MUSIC_ALBUM_COLLECTION;
		change_album(MUSIC_ALBUM_CD, 1, 1);
	}
}

// Shows the album mode; with enter the focus goes into it
change_album(mode, with_se, enter)
{
	// Only a first visit to the hard disk lets compression go on
	g_hold_compression = mode == MUSIC_ALBUM_COLLECTION && 0 == with_se && 0 == enter ? 0 : -1;
	playerExecCommand(PLAYER_HOLD_COMPRESSION, g_hold_compression);
	while(1 != g_hold_compression) {
		sleep;
	}
	printf("====== on_menu_change %d,%d,%d  albummode=%d \n", mode, with_se, enter, g_album_mode);
	if(with_se) {
		sndSePlay(SE_DECIDE);
	}
	send_focus2(focus_glowfly, 0, 0, 0.5, 60.0, 60.0, 150.0, 1, 1); // the focus on nothing
	SendMessage(g_mode_buttons, TAG("FOCS"), TAG("FOUT"), 0, 0, 0);
	dim_buttons();
	SendMessage(g_active, TAG("CHNG"), 0, 0, 0, 0); // answers the change
	SetPubVar(g_mode_buttons, "disable_selected", 1);
	if(g_album_mode != mode) { // another album
		g_album_mode = mode;
		show_device_image(g_album_device[g_album_mode]);
		if((MUSIC_ALBUM_FAVORITE == g_album_mode || g_album_mode == MUSIC_ALBUM_COLLECTION) && g_album_no >= 0) {
			// Back from the player: selects the album it was left with
			g_album_count = load_album(g_album, g_album_mode, g_album_no);
			g_album_no = -1;
		} else {
			g_album_count = load_album(g_album, g_album_mode, 0);
		}
		SendMessage(g_mode_buttons, TAG("DSEL"), g_album_count <= 0, 0, 0, 0); // no choice of an empty album
		if(enter) {
			// Enters it once it is idle
			g_enter_album = 1;
		}
	} else if(g_album_count > 0 && enter) {
		g_active = g_album;
		focus_box_slot(0);
		SendMessage(g_active, TAG("FOCS"), TAG("RTRN"), 0, 0, 0);
		light_album();
		g_enter_album = 1;
	}

	// Nothing to enter: the focus stays on the radio buttons
	if(g_album_count <= 0 && PD_READ_ERROR != g_album_count) {
		g_album_count = 0;
		g_active = g_mode_buttons;
		SendMessage(g_active, TAG("FOCS"), TAG("RTRN"), 0, 0, 0);
		light_buttons();
		g_enter_album = 0;
	} else if(g_album_count > 0 && !enter) {
		SendMessage(g_album, TAG("FOCS"), TAG("FOUT"), 0, 0, 0);
		unfocus_box();
		dim_album();
		g_enter_album = 0;
		sleep;
		sleep;
		g_active = g_mode_buttons;
		light_buttons();
		SendMessage(g_mode_buttons, TAG("FOCS"), TAG("FRST"), 0, 0, 0);
	}

	printf("=== mode = %d album_mode = %d, after_idle = %d\n", mode, g_album_mode, g_enter_album);
	SetPubVar(g_mode_buttons, "disable_selected", 0);
}

// The pad cannot leave the radio buttons
on_buttons_focus(direction)
{
	printf("==== on_menu_focus = %s\n", direction);
	SendMessage(g_active, TAG("FOCS"), TAG("RTRN"), 0, 0, 0);
}

on_buttons_push(button)
{
	printf("============ on_menu_push\n");
	new cursor = GetPubVar(g_mode_buttons, "cursor");
	if(button == TAG("RRGT")) { // circle: never sent, "CHNG" is
		printf("---------- SELECT = %d\n", cursor);
		g_active = g_album;
		change_album(cursor + g_start_mode, 1, 1);
	} else if(button == TAG("RUP") && cursor == BUTTON_PD) { // triangle
		sndSePlay(SE_OPEN);
		sndSePlay(SE_WINDOW_OPEN);
		SetSystemParam(SYS_ENABLE_NAVIMENU, 0);
		SetSystemParam(SYS_ALERT_ILLEGAL_DISC, 0);

		// Answers the push
		SendMessage(g_active, TAG("PUSH"), TAG("RUP"), 0, 0, 0);
		SendMessage(g_active, TAG("FOCS"), TAG("FOUT"), 0, 0, 0);
		send_focus2(focus_glowfly, 0, 0, 0.5, 60.0, 60.0, 150.0, 1, 1);
		if(g_active == g_album) {
			unfocus_box();
		}

		// Makes room for the menu
		fade_menus(0.0, 400.0);
		slide_camera(MENU_SIDE_RIGHT);
		wait_ms(floatround(750.0, 0));
		new result = MENU_ITEM;
		new unused;
		new unused2;

		// Item 0 opens the menu again
		while(result == MENU_ITEM) {
			result = pop_std_menu("optmenu", "optmenu4", MENU_SIDE_RIGHT, 0);
			printf("status = %d\n", result - MENU_ITEM);
		}

		// Back to the page
		sndSePlay(SE_WINDOW_CLOSE);
		center_camera();
		wait_ms(floatround(750.0, 0));
		fade_menus(1.0, 400.0);
		if(g_album_count > 0) {
			dim_album();
		} else if(g_album_mode == MUSIC_ALBUM_PD) {
			show_album_error(g_pd_result);
		} else {
			show_album_error(g_album_count);
		}
		light_buttons();
		SendMessage(g_active, TAG("FOCS"), TAG("RTRN"), 0, 0, 0);
		SetSystemParam(SYS_ENABLE_NAVIMENU, 1);
		SetSystemParam(SYS_ALERT_ILLEGAL_DISC, 1);
	} else {
		SendMessage(g_active, TAG("PUSH"), 0, 0, 0, 0);
	}
}

// Triangle only on the button of the portable device
update_buttons_pad_help()
{
	if(g_enter_album == 1) {
		// The focus is about to leave
		return;
	}
	new cursor = GetPubVar(g_mode_buttons, "cursor");
	if(g_active == g_mode_buttons) {
		if(cursor == BUTTON_PD) {
			SetPubVar(g_mode_buttons, "padhelp", PADHELP_CIRCLE | PADHELP_CROSS | PADHELP_TRIANGLE);
			set_aval_int("MediaWatcherFlag", 0); // the device watcher runs
		} else {
			set_aval_int("MediaWatcherFlag", 1);
			SetPubVar(g_mode_buttons, "padhelp", PADHELP_CIRCLE | PADHELP_CROSS);
		}
		SendMessage(g_active, TAG("FOCS"), TAG("RTRN"), 0, 0, 0);
	}
}

send_album_item(menu, path, index, count)
{
	if(IsValidObject(path)) {
		new item = create_album_item(path, index, count); // past the ends, a blank one
		SendMessage(menu, TAG("ITEM"), item, path, 0, 0);
	} else {
		printf("invalid parent %d\n", path);
	}
}

// The pad cannot leave the album
on_album_focus(direction)
{
	printf("===== on_list_focus %s\n", direction);
	SendMessage(g_active, TAG("FOCS"), TAG("RTRN"), 0, 0, 0);
}

// Circle opens the album in the player page, triangle its option menu
on_album_push(button)
{
	printf("==== on_list_push \n");
	if(button == TAG("RRGT")) { // circle
		sndSePlay(SE_DECIDE);

		// Answers the push
		SendMessage(g_active, TAG("PUSH"), 0, 0, 0, 0);
		if(g_album_idle) { // not while it scrolls
			set_aval_int("MusicAlbumMode", g_start_mode);
			if(g_album_mode == MUSIC_ALBUM_PD) {
				set_aval_int("MusicAlbumNo", ALBUM_NO_PD);
			} else { // the row in the database, or ALBUM_NO_CD
				set_aval_int("MusicAlbumNo", g_album_select - g_cd_items - g_pd_items);
			}
			avalSet("MusicAlbumName", g_album_title);
			if(g_album_mode == MUSIC_ALBUM_COLLECTION) {
				playerExecCommand(PLAYER_SET_ALBUM_PATH, g_content_path);
			}
			g_quit = 1;
			g_next_link = "player";
		}

		return;
	}

	new can_open = 1;
	if(g_album_mode == MUSIC_ALBUM_COLLECTION) {
		if(0 == strlen(g_content_path)) {
			// An album without a folder
			can_open = 0;
		}
	}

	if(button == TAG("RUP") && can_open && g_album_idle) { // triangle
		sndSePlay(SE_OPEN);
		sndSePlay(SE_WINDOW_OPEN);
		SendMessage(g_active, TAG("PUSH"), TAG("RUP"), 0, 0, 0);
		SetSystemParam(SYS_ENABLE_NAVIMENU, 0);
		SetSystemParam(SYS_ALERT_ILLEGAL_DISC, 0);
		new redraw; // what the menu changed
		avalSet("MusicAlbumName", g_album_title);
		if(g_album_mode == MUSIC_ALBUM_COLLECTION) {
			playerExecCommand(PLAYER_SET_ALBUM_PATH, g_content_path);
		}
		SendMessage(g_active, TAG("FOCS"), TAG("FOUT"), 0, 0, 0);
		send_focus2(focus_glowfly, 0, 0, 0.5, 60.0, 60.0, 150.0, 1, 1);
		if(g_active == g_album) {
			unfocus_box();
		}
		SendMessage(g_mode_buttons, TAG("FADE"), 0, 400.0, 0, 0);

		// Makes room for the menu
		SetPos(g_focus_box, 0.7625 * g_screen_w, 0.5 * g_screen_h, 0.0, 0);
		AnimMoveHermite(g_focus_box, 0.7625 * g_screen_w - 300.0, 0.5 * g_screen_h, 0.0, 750.0, 0.0, ANIM_FUNC_EXPONENT,
				1.0);
		fade_box_footer(0.0, 400.0, 0.7843, 0.7843, 0.7843);
		slide_camera(MENU_SIDE_RIGHT);
		wait_ms(floatround(750.0, 0));
		new result;
		new action;
		new media_changed;
		set_aval_int("MusicMediaChanged", 0);

		// The menu, until it is closed or the album has changed
		while(OPTION_CLOSE != action) {
			result = pop_std_menu("optmenu", g_option_groups[g_album_mode], MENU_SIDE_RIGHT, result - MENU_ITEM);
			action = run_album_option(result);
			if(action >= 1) {
				redraw = action;
			}
			if(action == OPTION_ALBUM_CHANGED) {
				action = OPTION_CLOSE;
			}
			printf("redraw = %d\n", redraw);
			if(action == OPTION_RENAMED) {
				new album_name[128];
				avalGetValue("MusicAlbumName", 0, album_name, 128); // not read
				set_box_header(0, g_album_title);
			}

			media_changed = get_aval_int("MusicMediaChanged");
			if(g_album_mode == MUSIC_ALBUM_CD && media_changed & 1) { // the disc has changed
				break;
			}
		}

		sndSePlay(SE_WINDOW_CLOSE);
		center_camera();

		// Back to the page
		SetPos(g_focus_box, 0.7625 * g_screen_w - 300.0, 0.5 * g_screen_h, 0.0, 0);
		AnimMoveHermite(g_focus_box, 0.7625 * g_screen_w, 0.5 * g_screen_h, 0.0, 750.0, 0.0, ANIM_FUNC_EXPONENT, 1.0);
		wait_ms(floatround(750.0, 0));
		fade_box_footer(1.0, 400.0, 0.7843, 0.7843, 0.7843);
		SendMessage(g_mode_buttons, TAG("FADE"), 1.0, 400.0, 0, 0);
		media_changed = get_aval_int("MusicMediaChanged");
		if(media_changed) {
			// The disc has changed
			playerExecCommand(PLAYER_CD_READ_TOC, 1);
			redraw = 1;
		}
		if(!redraw) {
			light_album();
			dim_buttons();
			if(g_active == g_album) {
				focus_box_slot(0);
			}
			SendMessage(g_active, TAG("FOCS"), TAG("RTRN"), 0, 0, 0);
		} else {
			new mode;
			if(redraw == OPTION_RENAMED) {
				// Only the names are new
				query_album(g_album_mode);
				mode = g_album_mode;
				g_album_idle = 0;
			} else {
				go_back();
				mode = g_album_mode;
				g_album_mode--; // so that change_album reloads it
			}
			change_album(mode, 0, 1);
		}

		SetSystemParam(SYS_ENABLE_NAVIMENU, 1);
		SetSystemParam(SYS_ALERT_ILLEGAL_DISC, 1);
		return;
	}

	SendMessage(g_active, TAG("PUSH"), 0, 0, 0, 0);
}

// Once the album stops, shows the selected one and keeps its values
update_album_info()
{
	if(g_album_count <= 0 || 0 == g_album) {
		return;
	}
	new was_idle = g_album_idle;
	new idle = GetPubVar(g_album, "idle");
	g_album_select = GetPubVar(g_album, "select");
	g_album_idle = idle == 1;
	if(g_album_idle != was_idle) {
		if(g_album_idle) {
			// It has just stopped
			g_album_title = "    ";
			set_box_header(0, g_album_title);
			if(g_start_mode == MUSIC_ALBUM_COLLECTION) {
				if(g_album_mode == MUSIC_ALBUM_CD) {
					get_tag_attr("TEXT", "msgmusic_ainfo_audiocd", "value", g_album_title, 256);
					new tracks = -1;
					new audio_tracks = -1;
					new tries;

					// Waits until the player has read the disc
					while(tracks == -1) {
						playerExecCommand(PLAYER_CD_GET_TOC, tracks, audio_tracks);
						tries++;
						if(tries >= 600) { // about 10 seconds
							break;
						}
						sleep;
					}

					new minutes;
					new seconds;
					new frames;
					new length[128];
					playerExecCommand(PLAYER_CD_GET_TOC_TIME, tracks, minutes, seconds, frames); // of the whole CD
					new size_kb;

					// 75 sectors of 2352 bytes a second
					size_kb = ((minutes * 60 + seconds) * 75 + frames) * 2352;
					size_kb = size_kb / 1024;
					set_aval_int("DataSize", size_kb);
					if(minutes >= 60) {
						new hours;
						hours = minutes / 60;
						minutes = minutes - hours * 60;
						sprintf(length, "%02d:%02d:%02d", hours, minutes, seconds);
					} else {
						sprintf(length, "00:%02d:%02d", minutes, seconds);
					}
					avalSet("Length", length);
					new artist[256];
					get_tag_attr("TEXT", "msgmusic_ainfo_artist_default", "value", artist, 256);
					avalSet("ArtistName", artist);
				} else if(g_album_mode == MUSIC_ALBUM_PD) {
					get_tag_attr("TEXT", "msgmusic_menu_pd", "value", g_album_title, 256);
				} else {
					// A row of the database
					datGetData(g_album_select - g_cd_items - g_pd_items, ALBUM_COL_NAME, g_album_title, 256);
					datGetData(g_album_select - g_cd_items - g_pd_items, ALBUM_COL_URL, g_content_path, 256);
					avalSet("ContentPath", g_content_path);

					// Fills the last cell for PLAYER_SET_ALBUM_PATH: a path has 46 characters
					new path_len = strlen(g_content_path);
					new pad_count = path_len % 4;

					for(new i; i < pad_count; i++) {
						append_string(g_content_path, " ", 256);
					}
					datGetData(g_album_select - g_cd_items - g_pd_items, ALBUM_COL_TRACKS, g_album_tracks, 16);
					set_aval_int("AlbumTracks", atoi(g_album_tracks));
					new value[256];
					datGetData(g_album_select - g_cd_items - g_pd_items, ALBUM_COL_ARTIST, value, 256);
					avalSet("ArtistName", value);
					datGetData(g_album_select - g_cd_items - g_pd_items, ALBUM_COL_LENGTH, value, 256);
					avalSet("Length", value);
					datGetData(g_album_select - g_cd_items - g_pd_items, ALBUM_COL_SIZE, value, 256);
					avalSet("DataSize", value);
				}
			} else if(MUSIC_ALBUM_FAVORITE == g_start_mode) {
				// The favorite albums
				datGetData(g_album_select, ALBUM_COL_NAME, g_album_title, 256);
				playerExecCommand(PLAYER_SET_FAVORITE, g_album_select + 1); // counted from 1
			} else if(g_album_mode == MUSIC_ALBUM_CD) {
				get_tag_attr("TEXT", "msgmusic_ainfo_audiocd", "value", g_album_title, 256);
			} else {
				get_tag_attr("TEXT", "msgmusic_menu_pd", "value", g_album_title, 256);
			}
			set_box_header(0, g_album_title);
			new counter[256];
			sprintf(counter, "%d/%d", g_album_select + 1, g_album_count);
			set_box_footer(counter);
			if(g_enter_album) {
				// The focus that change_album asked for
				g_active = g_album;
				focus_box_slot(0);
				light_album();
				SendMessage(g_album, TAG("FOCS"), TAG("RTRN"), 0, 0, 0);
			}

			if(g_active == g_album) {
				focus_box_slot(0);
			}
		} else {
			// It has just started to move
			if(g_active == g_album) {
				unfocus_box();
			}
			fade_box(0.0, 200.0, 1.0, 1.0, 1.0);
		}
	}
}

// Asks the player for the tracks of the portable device
check_pd(mode)
{
	if(idx < 0) { // the player is not ready
		g_pd_tracks = -1;
		return -1;
	}
	playerExecCommand(PLAYER_PD_CHECK, mode);
	new status = -1; // below 0 until it answers
	new tries;
	while(status < 0) {
		new cancel = get_aval_int("MusicCheckoutCancel");
		if(cancel) {
			// The page is left
			playerExecCommand(PLAYER_CANCEL);
			return -1;
		}
		if(0 == tries % 6) { // every sixth frame
			playerExecCommand(PLAYER_GET_STATUS, status);
		}
		tries++;
		if(tries >= 3000) { // about 50 seconds
			printf("======= TIMEOUT in pd_check()\n");
			break;
		}
		sleep;
	}

	new pd_type;
	if(tries < 3000) {
		playerExecCommand(PLAYER_PD_GET_INFO, g_pd_tracks, pd_type, 0);
		set_aval_int("PDTracks", g_pd_tracks);
		set_aval_int("PDType", pd_type);
		if(pd_type >= 0) {
			set_aval_int("PrevPDType", pd_type);
		}
	} else {
		// No answer
		g_pd_tracks = -1;
		set_aval_int("PDTracks", g_pd_tracks);
	}
	return g_pd_tracks;
}

// Runs an item of the option menu; returns 0 or an OPTION_*
run_album_option(result)
{
	new action;

	result = result - MENU_ITEM; // below 0, the menu was closed
	switch(g_start_mode) {
		case MUSIC_ALBUM_COLLECTION: {
			if(g_album_mode == MUSIC_ALBUM_CD) {
				switch(result) {
					case ITEM_CD_INFORMATION: {
						action = show_information();
					}
					default: {
						action = OPTION_CLOSE;
					}
				}
			} else if(g_album_mode == MUSIC_ALBUM_PD) {
				switch(result) {
					case ITEM_PD_CHECKIN: {
						action = run_checkin();
						if(action) {
							action = OPTION_ALBUM_CHANGED;
						}

						// Reads the tracks again
						check_pd(2);
					}
					case ITEM_PD_DELETE: {
						action = run_delete();
						if(action) {
							action = OPTION_ALBUM_CHANGED;
						}
					}
					case ITEM_PD_INFORMATION: {
						action = show_information();
					}
					default: {
						action = OPTION_CLOSE;
					}
				}
			} else {
				switch(result) {
					case ITEM_CHECKOUT: {
						run_checkout();
					}
					case ITEM_DELETE: {
						action = run_delete();
						if(action) {
							action = OPTION_ALBUM_CHANGED;
						}
					}
					case ITEM_INFORMATION: {
						action = show_information();
						if(action) {
							action = OPTION_RENAMED;
						}
					}
					default: {
						action = OPTION_CLOSE;
					}
				}
			}
		}
		case MUSIC_ALBUM_FAVORITE: {
			switch(result) {
				case ITEM_FAV_CHECKOUT: {
					run_checkout();
				}
				case ITEM_FAV_INFORMATION: {
					action = show_information();
					if(action) {
						action = OPTION_RENAMED;
					}
				}
				default: {
					action = OPTION_CLOSE;
				}
			}
		}
		case MUSIC_ALBUM_CD: {
			switch(result) {
				case ITEM_CD_INFORMATION: {
					action = show_information();
				}
				default: {
					action = OPTION_CLOSE;
				}
			}
		}
		case MUSIC_ALBUM_PD: {
			switch(result) {
				case ITEM_PD_CHECKIN: {
					action = run_checkin();
					if(action) {
						action = OPTION_ALBUM_CHANGED;
					}
					check_pd(2);
				}
				case ITEM_PD_DELETE: {
					action = run_delete();
					if(action) {
						action = OPTION_ALBUM_CHANGED;
					}
				}
				case ITEM_PD_INFORMATION: {
					action = show_information();
				}
				default: {
					action = OPTION_CLOSE;
				}
			}
		}
	}

	return action;
}

run_checkin()
{
	set_aval_int("MediaWatcherFlag", 1); // the device watcher waits
	new args[64] = {0};
	sprintf(args, "channel_mode=%d;album_mode=%d", CHANNEL_ALBUM, g_album_mode);
	new dialog = CreateNull(Disp2D(0));
	SetPos(dialog, 0.5 * g_screen_w, 0.5 * g_screen_h, 0.0, 0);
	if(g_pd_tracks < 0) { // no device
		set_aval_int("CheckoutTrack", -1);
	} else {
		set_aval_int("CheckoutTrack", -g_pd_tracks); // below 0, all the tracks
	}
	AttachScript(dialog, "checkin_main", "music_dialog", args);
	SetPubVar(dialog, "focus", focus_glowfly);
	while(SCRIPT_FINISHED != ScriptState(dialog)) {
		sleep;
	}
	new result = GetPubVar(dialog, "result");
	Destroy(dialog);
	set_aval_int("MediaWatcherFlag", 0);
	return result;
}

run_checkout()
{
	set_aval_int("MediaWatcherFlag", 1);
	new args[64] = {0};
	sprintf(args, "channel_mode=%d;album_mode=%d", CHANNEL_ALBUM, g_album_mode);
	new dialog = CreateNull(Disp2D(0));
	SetPos(dialog, 0.5 * g_screen_w, 0.5 * g_screen_h, 0.0, 0);
	if(MUSIC_ALBUM_FAVORITE == g_album_mode) {
		new status; // not read
		status = open_db(0);
		new query[512];
		sprintf(query,
				"select scei_jukebox.url from scei_jukebox_favorite_color,scei_jukebox where scei_jukebox.url = scei_jukebox_favorite_color.url AND favorite = %d ORDER BY entrydate ASC",
				g_album_select + 1);
		status = datSQLExec(query);
		status = wait_database();
		new count;

		// Counts the tracks in the database
		count = datGetNum();
		set_aval_int("CheckoutTrack", -count);
	} else {
		set_aval_int("CheckoutTrack", -atoi(g_album_tracks)); // below 0, all the tracks
	}
	AttachScript(dialog, "checkout_main", "music_dialog", args);
	SetPubVar(dialog, "focus", focus_glowfly);
	while(SCRIPT_FINISHED != ScriptState(dialog)) {
		sleep;
	}
	new result = GetPubVar(dialog, "result");
	Destroy(dialog);
	return result;
}

run_delete()
{
	new args[64] = {0};

	sprintf(args, "channel_mode=%d;album_mode=%d", CHANNEL_ALBUM, g_album_mode);
	new dialog = CreateNull(Disp2D(0));
	SetPos(dialog, 0.5 * g_screen_w, 0.5 * g_screen_h, 0.0, 0);
	set_aval_int("CheckoutTrack", -atoi(g_album_tracks));
	AttachScript(dialog, "delete_main", "music_dialog", args);
	SetPubVar(dialog, "focus", focus_glowfly);
	while(SCRIPT_FINISHED != ScriptState(dialog)) {
		sleep;
	}
	new result = GetPubVar(dialog, "result");
	Destroy(dialog);
	return result;
}

// Opens the information page; returns 1 after a rename, -1 on an error
show_information()
{
	set_aval_int("MusicAlbumMode", g_album_mode);
	if(MUSIC_ALBUM_FAVORITE == g_album_mode) {
		new query[512];
		new status; // not read
		sprintf(query,
				"select sum(scei_jukebox.datasize/1024),sum(substr(scei_jukebox.length,1,2)*3600)+sum(substr(scei_jukebox.length,4,2)*60+substr(scei_jukebox.length,7,2)) from scei_jukebox_favorite_color,scei_jukebox where scei_jukebox.url = scei_jukebox_favorite_color.url AND favorite = %d",
				g_album_select + 1);
		status = open_db(0);
		status = datSQLExec(query);
		status = wait_database();

		// NOTE: bug: the sums are in row 0, not in g_album_select
		datGetData(g_album_select, 1, query, 512);
		avalSet("DataSize", query);
		printf("DATASIZE = %s\n", query);
		new total;
		new sec;
		new minutes;
		new hours;
		datGetData(g_album_select, 2, query, 512);
		total = atoi(query);
		hours = total / 3600;
		minutes = (total - hours * 60 * 60) / 60;
		sec = total - (hours * 60 + minutes) * 60;
		sprintf(query, "%02d:%02d:%02d", hours, minutes, sec);
		avalSet("Length", query);
		printf("LENGTH = %s\n", query);
	} else if(g_album_mode == MUSIC_ALBUM_PD) {
		new query[512];
		new status; // not read
		g_pd_tracks = get_aval_int("PDTracks");
		if(g_pd_tracks > 0) {
			// The datasize of these tracks is their length, in milliseconds
			copy_string(query, "select sum(scei_jukebox.datasize) from scei_jukebox where format <= -3", 512);
			status = open_db(0);
			status = datSQLExec(query);
			status = wait_database();
			new total;
			new sec;
			new minutes;
			new hours;
			datGetData(g_album_select, 1, query, 512);
			total = atoi(query) / 1000;
			hours = total / 3600;
			minutes = (total - hours * 60 * 60) / 60;
			sec = total - (hours * 60 + minutes) * 60;
			sprintf(query, "%02d:%02d:%02d", hours, minutes, sec);
			avalSet("Length", query);
			printf("LENGTH = %s\n", query);
		} else {
			avalSet("Length", "00:00:00");
		}
	}

	if(g_start_mode == MUSIC_ALBUM_COLLECTION) {
		if(g_album_mode == MUSIC_ALBUM_CD) {
			open_info_page("info", 1, 1); // read only, and the page watches the disc
			return 0;
		}
		if(g_album_mode == MUSIC_ALBUM_PD) {
			open_info_page("info", 1, 0);
			return 0;
		}
		open_info_page("info", 0, 0); // the album and the artist
	} else {
		open_info_page("info", 2, 0); // only the name of the album
	}
	new edited = get_aval_int("MusicInfoEdit"); // the page has changed a name
	if(0 == edited) {
		return 0;
	}
	new result;
	new path[129];
	new update[384];
	new artist[129];
	new escaped[257];
	open_db(0);
	avalGetValue("ContentPath", 0, path, 128);
	printf("url = %s\n", path);
	avalGetValue("MusicAlbumName", 0, g_album_title, 128);
	printf("albumname = %s\n", g_album_title);
	if(0 == strlen(g_album_title)) {
		// An empty name gets the default one
		if(MUSIC_ALBUM_FAVORITE == g_album_mode) {
			get_tag_attr("TEXT", "msgmusic_optmenut_library_favorite", "value", escaped, 257);
		} else {
			get_tag_attr("TEXT", "msgmusic_ainfo_album_default", "value", escaped, 257);
		}
		sprintf(g_album_title, "%s%d", escaped, g_album_select + 1);
		avalSet("MusicAlbumName", g_album_title);
	}

	escape_sql(escaped, g_album_title);
	printf("+++++++ %s\n", escaped);
	if(MUSIC_ALBUM_FAVORITE == g_album_mode) {
		// The url of a favorite album is its number
		sprintf(update, "UPDATE scei_jukebox SET albumname = '%s', albumname2 = '' WHERE url = '%d'", escaped,
				g_album_select);
	} else {
		// The album and all its tracks
		sprintf(update, "UPDATE scei_jukebox SET albumname = '%s', albumname2 = '' WHERE url like '%s%s'", escaped,
				path, "%");
	}
	result = datSQLExec(update);
	if(0 != result) {
		return -1;
	}
	result = wait_database();
	if(result < 0) {
		return -1;
	}
	if(MUSIC_ALBUM_FAVORITE == g_album_mode) { // it has no artist
		return 1;
	}

	// The artist, the same way
	avalGetValue("ArtistName", 0, artist, 128);
	printf("artistname = %s\n", artist);
	if(0 == strlen(artist)) {
		get_tag_attr("TEXT", "msgmusic_ainfo_artist_default", "value", artist, 129);
		avalSet("ArtistName", artist);
	}
	escape_sql(escaped, artist);
	printf("+++++++ %s\n", escaped);
	sprintf(update, "UPDATE scei_jukebox SET artistname = '%s', artistname2 = '' WHERE url like '%s%s'", escaped, path,
			"%");
	result = datSQLExec(update);
	if(0 != result) {
		return -1;
	}
	result = wait_database();
	if(result < 0) {
		return -1;
	}
	return 1;
}

create_mode_buttons()
{
	new buttons;

	buttons = CreateNull(Disp2D(0));
	new label0[64];
	new label1[64];
	new label2[64];
	new label3[64];
	new args[256];
	get_group_tag_attr2("TEXT", "album_menu", 0, "value", label0, 64);
	get_group_tag_attr2("TEXT", "album_menu", 1, "value", label1, 64);
	get_group_tag_attr2("TEXT", "album_menu", 2, "value", label2, 64);
	get_group_tag_attr2("TEXT", "album_menu", 3, "value", label3, 64);
	new count;
	if(g_start_mode == MUSIC_ALBUM_COLLECTION) { // the hard disk, the CD and the portable device
		sprintf(args, "btn0 = %s ; btn1 = %s ; btn2 = %s ; interval = %d", label1, label2, label3,
				floatround(0.08 * g_screen_h, 0));
		count = 3;
	} else { // the favorite albums
		sprintf(args, "btn0 = %s ; interval = %d", label0, floatround(0.08 * g_screen_h, 0));
		count = 1;
	}
	AttachScript(buttons, _, "radio_button_v", args);
	new Float:top = 0.5 - 0.08 * float(count - 1) / 2.0;
	SetPos(buttons, 0.14 * g_screen_w, g_screen_h * top, 0.0, 0);
	SetColor(buttons, 0.215, 0.708, 0.999, 0.0);
	SetOptionI(buttons, TAG("ZSRT"), ZSORT_OVERLAY);
	SetPubVar(buttons, "manager", Self());
	SetPubVar(buttons, "focus", focus_glowfly);
	SetPubVar(buttons, "padhelp", PADHELP_CIRCLE | PADHELP_CROSS);
	SetPubVar(buttons, "disable_selected", 0); // the selected button can be pushed again
	SetPubVar(buttons, "se_decide", -1); // change_album plays it
	return buttons;
}

// Creates the curve of the albums, select in front
create_album(count, select)
{
	new album;

	album = CreateNull(Self());
	new Float:x;
	new Float:y;
	new Float:z;
	map_screen_point(x, y, z, 0.7625 * g_screen_w, 0.5 * g_screen_h, Parent(0));
	SetPos(album, x, y, z, 0);
	AttachScript(album, "general_menu", "general_menu");
	SetPubVar(album, "manager", Self());
	SetPubVar(album, "focus", focus_glowfly);
	SetPubVar(album, "pad_enable", PAD_TRIANGLE | PAD_CROSS);
	SetPubVar(album, "padhelp", PADHELP_CROSS);
	SendMessage(album, TAG("INUM"), count, 0, 0, 0);
	SendMessage(album, TAG("CLRW"), 1, 1, 0, 0);
	SendMessage(album, TAG("PADL"), 0, 0, 1, -1); // left goes on, right goes back
	SendMessage(album, TAG("MGIN"), 1, 7, 0, 0); // one before it and seven after
	SendMessage(album, TAG("MODE"), MENU_TYPE_PAGE, SCROLL_ALONG_CURVE, 0, 0);
	SendMessage(album, TAG("ANIM"), 250.0, 0, ANIM_FUNC_EXPONENT, 0);
	SendMessage(album, TAG("REPT"), 50.01, 83.34, 0, 0);
	SendMessage(album, TAG("SLCT"), select, 0, 0, 0);
	for(new node; node < 9; node++) { // the nine slots of the curve
		SendMessage(album, TAG("NPOS"), node, get_node_x(node - 1), get_node_y(node - 1), get_node_z(node - 1));
	}
	if(0 == count) { // never reached: there are albums
		SetSystemParam(SYS_PADHELP, PADHELP_CROSS);
	}

	return album;
}

// Replaces the album; returns its items, below 0 on an error
load_album(&album, mode, select)
{
	SetSystemParam(SYS_PADHELP, 0);
	show_caption2(_, _, 0.0, 400.0, 0.0);
	if(g_active == album) {
		unfocus_box();
	}
	fade_box(0.0, 1000.0, 1.0, 1.0, 1.0);
	if(album) {
		SendMessage(album, TAG("FADE"), 0, 1000.0, 0, 0);
	}
	if(album) {
		SendMessage(album, TAG("FOCS"), TAG("FOUT"), 0, 0, 0);
	}
	if(MUSIC_ALBUM_CD != g_album_mode) {
		// The old album stays for a second
		AnimTimerManager(Self(), 1000.0, 0.0, ANIM_FUNC_LINEAR);
		wait_ms(200);
		new caption[64];
		if(g_album_mode == MUSIC_ALBUM_COLLECTION || MUSIC_ALBUM_FAVORITE == g_album_mode) {
			get_tag_attr("TEXT", "msgmusic_album_getinfo", "value", caption, 64);
		} else {
			get_tag_attr("TEXT", "msgmusic_usb_connect_confirm", "value", caption, 64);
		}
		show_caption2(caption, _, 1.0, 400.0, 0.0);
		wait_ms(400.0); // NOTE: bug: the bits of a float overflow: it does not wait
	}

	new count = query_album(mode);
	printf("new db opened %d = %d\n", mode, count);
	while(ANIM_DONE != AnimGetState(Self(), ANIM_TIMER)) {
		sleep;
	}
	if(album) {
		Destroy(album);
	}
	album = 0;
	if(count > 0) {
		album = create_album(count, select);
		new pd_busy;
		SystemCommand(SYSCMD_BUSY, 1);

		// Waits until the player has read the portable device
		do {
			printf(" +++++++++++++++++++++++++++++++++++++++++++  pd_db_status = %d\n", pd_busy);
			playerExecCommand(PLAYER_PD_GET_BUSY, pd_busy);
			wait_ms(1000);
		} while(pd_busy);
		SystemCommand(SYSCMD_BUSY, 0);
		show_caption2(_, _, 0.0, 400.0, 0.0);
	} else { // nothing to show
		show_caption2(_, _, 0.0, 400.0, 0.0);
		wait_ms(200);
		show_album_error(count);
		g_pd_result = count;
	}

	return count;
}

create_album_item(path, index, count)
{
	new item = CreatePlane(path);

	AttachScript(item, "album_item", "album_item");
	SetPubVar(item, "pad_enable", PAD_CIRCLE); // opens the album
	SetOptionI(item, TAG("FDEG"), 1);
	SetColor(item, 1.0, 1.0, 1.0, 0.0);
	if(index >= 0 && index < count) { // the others stay blank
		SendMessage(item, TAG("TEX"), g_default_icon, 1.0, 0, 0);
	}
	return item;
}

// Lists the albums of mode; returns their number, below 0 on an error
query_album(mode)
{
	printf("==== album_db_open %d\n", mode);
	idx = reset_player();
	new status;
	new count;
	switch(mode) {
		case MUSIC_ALBUM_COLLECTION: {
			new ready = -1;
			new tries;
			while(ready < 0) {
				// Waits for the last request to the player
				if(0 == tries % 6) {
					playerExecCommand(PLAYER_GET_STATUS, ready);
				}
				tries++;
				if(tries >= 3000) { // about 50 seconds
					break;
				}
				sleep;
			}

			status = open_db(0);
			status = datSQLExec(
					"select albumname,url,trackno,artistname,length,datasize/1024 from scei_jukebox where format = -1 ORDER BY album_no DESC");
			if(0 != status) {
				return -1;
			}
			status = wait_database();
			if(status < 0) {
				return -1;
			}
			new value[256];

			// The values of the first album
			datGetData(0, ALBUM_COL_URL, g_content_path, 256);
			new path_len = strlen(g_content_path); // not read
			avalSet("ContentPath", g_content_path);
			datGetData(0, ALBUM_COL_TRACKS, value, 256);
			set_aval_int("AlbumTracks", atoi(value));
			datGetData(0, ALBUM_COL_ARTIST, value, 256);
			avalSet("ArtistName", value);
			datGetData(0, ALBUM_COL_LENGTH, value, 256);
			avalSet("Length", value);
			datGetData(0, ALBUM_COL_SIZE, value, 256);
			avalSet("DataSize", value);
			count = datGetNum();
			set_aval_int("MusicAlbumNum", count);
			g_cd_items = 0;
			g_pd_items = 0;
			return count + g_cd_items + g_pd_items;
		}
		case MUSIC_ALBUM_FAVORITE: {
			new retries;
			retry:
			if(retries > 20) {
				return -1;
			}

			// Tries again until an album is found
			status = open_db(0);
			printf("open ret %d\n", status);
			status = datSQLExec(
					"select albumname,url,trackno,artistname,length,datasize/1024 from scei_jukebox where format = -2 ORDER BY album_no DESC");
			printf("exec ret %d\n", status);
			if(0 != status) {
				return -1;
			}
			status = wait_database();
			printf("wait ret %d\n", status);
			if(status < 0) {
				datClose();
				g_db_open = 0;
				wait_ms(100);
				retries++;
				goto retry;
			}

			count = datGetNum();
			if(count <= 0) {
				wait_ms(100);
				retries++;
				goto retry;
			}

			return count;
		}
		case MUSIC_ALBUM_CD: {
			g_disc_type = get_disc_type();
			g_cd_items = g_disc_type == CDVD_CDDA ? 1 : 0; // one album, the CD
			return g_cd_items;
		}
		case MUSIC_ALBUM_PD: {
			printf("++++++++++++++++++++++++++++++++ from album_db_open\n");
			set_aval_int("MediaWatcherFlag", 1);
			new ready = -1;
			new tries;

			// Waits for the last request to the player
			while(ready < 0) {
				if(0 == tries % 6) {
					playerExecCommand(PLAYER_GET_STATUS, ready);
				}
				tries++;
				if(tries >= 3000) {
					break;
				}
				sleep;
			}

			g_pd_tracks = get_aval_int("PDTracks");
			if(g_pd_tracks > 0) {
				// Known already: does not wait for the names
				check_pd(2);
			} else {
				check_pd(0);
			}
			set_aval_int("MediaWatcherFlag", 0);
			if(g_pd_tracks >= 0) {
				return 1; // one album, the portable device
			} else {
				return g_pd_tracks;
			}
		}
	}

	return 0;
}

show_album_error(count)
{
	new line1[64] = {0};
	new line2[64] = {0};

	if(g_album_mode == MUSIC_ALBUM_COLLECTION || MUSIC_ALBUM_FAVORITE == g_album_mode) {
		if(count <= 0) { // NOTE: bug: "<=" for "==", so the next message never shows
			get_tag_attr("TEXT", "msgmusic_album_none", "value", line1, 64);
		} else if(count < 0) {
			get_tag_attr("TEXT", "msgmusic_album_corrupt", "value", line1, 64);
		}
	} else if(g_album_mode == MUSIC_ALBUM_CD) {
		if(CDVD_NO_DISC == g_disc_type) {
			get_tag_attr("TEXT", "msgmusic_disc_none", "value", line1, 64);
		} else if(g_disc_type == CDVD_DETECTING) {
			get_tag_attr("TEXT", "msgmusic_disc_reading", "value", line1, 64);
		} else {
			get_tag_attr("TEXT", "msgmusic_disc_notreading", "value", line1, 64);
		}
	} else if(count == PD_NO_MEDIA) {
		get_tag_attr("TEXT", "msgmusic_usb_insert1", "value", line1, 64);
		get_tag_attr("TEXT", "msgmusic_usb_insert2", "value", line2, 64);
	} else if(count == PD_READ_ERROR) {
		get_tag_attr("TEXT", "msgmusic_usb_connect_confirm", "value", line1, 64);
	} else {
		get_tag_attr("TEXT", "msgmusic_usb_nodevice", "value", line1, 64);
		get_tag_attr("TEXT", "msgmusic_usb_nodevice2", "value", line2, 64);
	}
	set_caption_pos2(0.546875 * g_screen_w, 0.5 * g_screen_h);
	if(strlen(line2) > 0) {
		show_caption2(line1, line2, 1.0, 400.0, 0.0);
	} else {
		show_caption2(line1, _, 1.0, 400.0, 0.0);
	}
	return 1;
}

light_buttons()
{
	if(!g_mode_buttons) {
		return;
	}
	SendMessage(g_mode_buttons, TAG("FCOL"), 0.215, 0.708, 0.999, 0); // blue
	SendMessage(g_mode_buttons, TAG("FADE"), 1.0, 400.0, 0, 0);
}

dim_buttons()
{
	if(!g_mode_buttons) {
		return;
	}
	SendMessage(g_mode_buttons, TAG("FCOL"), 0.7843, 0.7843, 0.7843, 0); // grey
	SendMessage(g_mode_buttons, TAG("FADE"), 0.5, 400.0, 0, 0);
}

light_album()
{
	fade_box(1.0, 400.0, 1.0, 1.0, 1.0);
	fade_box_header(1.0, 400.0, 0.215, 0.708, 0.999); // the header is blue
	if(!g_album) {
		return;
	}
	SendMessage(g_album, TAG("FADE"), 1.0, 400.0, 0, 0);
}

dim_album()
{
	fade_box(0.25, 400.0, 1.0, 1.0, 1.0);
	fade_box_header(1.0, 400.0, 1.0, 1.0, 1.0);
	if(!g_album) {
		return;
	}
	SendMessage(g_album, TAG("FADE"), 0.25, 400.0, 0, 0);
}

get_disc_type()
{
	new type = GetSystemParam(SYS_CDVD_TYPE);

	if(CDVD_NO_DISC == type) {
		return CDVD_NO_DISC;
	}
	if(type == CDVD_UNKNOWN) {
		return CDVD_ILLEGAL;
	}
	if(type < CDVD_PS1_CD) { // still being detected
		return CDVD_DETECTING;
	}
	if(type == CDVD_CDDA || type == CDVD_PS1_CDDA || type == CDVD_PS2_CDDA) { // the audio CD of a game too
		return CDVD_CDDA;
	}
	return CDVD_ILLEGAL; // any other disc
}

// Sends "DISC" (type) to "owner" when the disc changes
public media_watcher_main()
{
	new owner;
	new arg[64];

	if(GetArg("owner", arg, 64)) {
		owner = atoi(arg);
	}
	new old_type = get_disc_type();
	playerExecCommand(PLAYER_CD_READ_TOC, 1); // the player reads the tracks
	for(;;) {
		new type = get_disc_type();
		if(type != old_type) {
			playerExecCommand(PLAYER_CD_READ_TOC, 1);
			SendMessage(owner, TAG("DISC"), type, 0, 0, 0);
			old_type = type;
		}
		wait_ms(500);
	}

	return;
}

// Sends "PDEV" (tracks) to "owner" when the portable device changes
public pd_watcher_main()
{
	new owner;
	new initial; // the tracks known already
	new arg[64];

	if(GetArg("owner", arg, 64)) {
		owner = atoi(arg);
	}
	if(GetArg("initial", arg, 64)) {
		initial = atoi(arg);
	}
	new prev_tracks = -1;
	if(prev_tracks != initial) { // redundant as written
		prev_tracks = initial;
	}
	new count; // always 0
	new unused = -1;
	new paused;
	for(;;) {
		paused = get_aval_int("MediaWatcherFlag"); // the page can make it wait
		if(!paused) {
			check_pd(1); // without the names of the tracks
			g_pd_tracks = get_aval_int("PDTracks");
			if(prev_tracks != g_pd_tracks) {
				printf("=== count = %d PD found %d trks  prev = %d\n", count, g_pd_tracks, prev_tracks);
				printf("!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!! STATUS change\n");
				SendMessage(owner, TAG("PDEV"), g_pd_tracks, 0, 0, 0);
				prev_tracks = g_pd_tracks;
				set_aval_int("PrevTracks", g_pd_tracks);
			}
		}
		wait_ms(1000);
	}

	return;
}

// Returns the texture of an IMG element, 0 on a failure
load_icon_texture(id[])
{
	new url[256];

	get_tag_attr("IMG", id, "src", url, 256);
	start_image_decode2(url);
	if(IMG_DONE != finish_image_decode()) {
		return 0;
	}
	new texture = imgTexID();

	// Not freed with the next image
	imgKeepTex(texture);
	return texture;
}

// A parabola, 0 for the selected album
Float:get_node_x(node)
{
	new Float:t = 0.5 * float(node);
	return 80.0 * (-t * t);
}

Float:get_node_y(node)
{
	new n = node;
	return 0.0 * n;
}

// Behind the selected album after it, in front before it
Float:get_node_z(node)
{
	new Float:n = float(node);
	if(n < 0) {
		return 380.0 * -n;
	}
	return 400.0 * -n;
}

fade_menus(Float:alpha, Float:duration)
{
	SendMessage(g_mode_buttons, TAG("FADE"), alpha, duration, 0, 0);
	new Float:box_alpha;
	box_alpha = g_album_count <= 0 ? 0.0 : alpha; // no box without albums
	fade_box(box_alpha, duration, 1.0, 1.0, 1.0);
	box_alpha = g_album_count > 0 ? 0.0 : alpha; // redundant as written
	show_caption2(_, _, 0.0, 400.0, 0.0);
}

// Makes room for a menu; dir is a MENU_SIDE_*
slide_camera(dir)
{
	if(MENU_SIDE_LEFT == dir) { // never reached
		AnimMoveHermite(Camera(0), -280.0, 0.0, 0.0, 750.0, 0.0, ANIM_FUNC_EXPONENT, 1.0);
		AnimMoveHermite(camera_focus, -280.0, 0.0, -100.0, 750.0, 0.0, ANIM_FUNC_EXPONENT, 1.0);
	} else {
		AnimMoveHermite(Camera(0), 300.0, 0.0, 0.0, 750.0, 0.0, ANIM_FUNC_EXPONENT, 1.0);
		AnimMoveHermite(camera_focus, 300.0, 0.0, -100.0, 750.0, 0.0, ANIM_FUNC_EXPONENT, 1.0);
	}
}

center_camera()
{
	AnimMoveHermite(Camera(0), 0.0, 0.0, 0.0, 750.0, 0.0, ANIM_FUNC_EXPONENT, 1.0);
	AnimMoveHermite(camera_focus, 0.0, 0.0, -100.0, 750.0, 0.0, ANIM_FUNC_EXPONENT, 1.0);
}

create_camera()
{
	new camera = Camera(0);

	camera_focus = CreateNull(Self());
	SetPos(camera_focus, 0.0, 0.0, -100.0, 0);
	SetPos(camera, 0.0, 0.0, 0.0, 0);
	LookAt(camera, camera_focus, 0.0, 0.0, 0.0, 0, 0.0, 0.0, 0.0);
	AttachScript(Camera(0), "camera_main"); // looks at camera_focus
	SetPubVar(Camera(0), "camera_focus", camera_focus);
}

// Keeps the camera on camera_focus
public camera_main()
{
	for(;;) {
		LookAt(Self(), camera_focus, 0.0, 0.0, 0.0, 0, 0.0, 0.0, 0.0);
		sleep;
	}
}

// Answers a push in an option menu, by the id of the item
handle_menu_push(manager, side, &mode, index, button, title[], group[], id[])
{
	new unused; // not read
	new buffer[64];

	unused = manager;
	unused = side;
	unused = mode;
	unused = index;
	unused = 64;
	copy_string(buffer, id, unused);
	copy_string(buffer, group, unused);
	copy_string(buffer, title, unused);
	if(0 == strncmp(id, "command_", 8)) { // chosen with circle
		if(button == TAG("RRGT")) {
			return index + MENU_ITEM;
		}
		if(button == TAG("RDWN")) {
			return MENU_BACK;
		}
	} else if(0 == strncmp(id, "submenu_", 8)) { // opens a submenu
		if(button == TAG("RRGT")) {
			if(0 == strcmp(id, "submenu_preference")) {
				return MENU_SUBMENU;
			}

			// On the current quality
			if(0 == strcmp(id, "submenu_quality")) {
				new quality = get_aval_int("MusicPrefQuality");
				switch(quality) {
					case QUALITY_HIGH: {
						sprintf(id, "radio_quality_high");
					}
					case QUALITY_NORMAL: {
						sprintf(id, "radio_quality_norm");
					}
					case QUALITY_LOW: {
						sprintf(id, "radio_quality_low");
					}
				}
				return MENU_SUBMENU;
			}
		}

		if(button == TAG("RDWN")) {
			return MENU_BACK;
		}
	} else if(0 == strncmp(id, "radio_", 6)) { // a recording quality
		if(button == TAG("RRGT")) {
			playerExecCommand(PLAYER_SET_QUALITY, index); // index: QUALITY_*
			set_aval_int("MusicPrefQuality", index);
			return MENU_BACK;
		}
		if(button == TAG("RDWN")) {
			return MENU_BACK;
		}
	}

	return MENU_REOPEN; // for any other button
}

// No items besides those of the MENUGROUP
count_extra_items(side, result, mode, title[], group[], id[], &selected)
{
	new unused; // not read
	new buffer[64];

	unused = side;
	unused = result;
	unused = mode;
	unused = selected;
	unused = 64;
	copy_string(buffer, title, unused);
	copy_string(buffer, group, unused);
	copy_string(buffer, id, unused);
	return;
}

// Keeps the label
fill_menu_item(side, mode, index, group[], label[])
{
	new unused; // not read
	new buffer[64];

	unused = side;
	unused = mode;
	unused = index;
	unused = 64;
	copy_string(buffer, group, unused);
	copy_string(buffer, label, unused);
}

// Opens the music database, once
open_db(no_wait)
{
	new status;

	if(0 == g_db_open) {
		status = datOpen(DAT_DATABASE, g_db_name, DAT_ORDER_MTIME_DESC);
		if(0 != status) {
			return -1;
		}
		if(!no_wait) {
			status = wait_database();
			if(status < 0) {
				return -1;
			}
		}
		g_db_open = 1;
	}

	return status;
}

go_to_top()
{
	g_quit = 1;
	g_next_link = "top";
	if(MUSIC_ALBUM_FAVORITE == g_start_mode) {
		g_next_args = "channel_id = BNCH-MUSIC-FAVORITE ;"; // the channel to show there
	} else if(g_start_mode == MUSIC_ALBUM_COLLECTION) {
		g_next_args = "channel_id = BNCH-MUSIC-COLLECTION ;";
	}
}

// The player could not be initialized
show_unit_warning()
{
	new args[513];
	new line1[256];
	new line2[256];

	get_tag_attr("TEXT", "msgmusic_warn_unitwrong1", "value", line1, 256);
	get_tag_attr("TEXT", "msgmusic_warn_unitwrong2", "value", line2, 256);
	sprintf(args, "msg=%s\n%s", line1, line2);
	new dialog = CreateNull(Disp2D(0));
	SetPos(dialog, 0.5 * g_screen_w, 0.5 * g_screen_h, 0.0, 0);
	AttachScript(dialog, _, "confirm_d", args);
	SetPubVar(dialog, "manager", Self());
	while(SCRIPT_FINISHED != ScriptState(dialog)) {
		sleep;
	}
	Destroy(dialog);
}
