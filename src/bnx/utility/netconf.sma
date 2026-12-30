// /opt0/bn/script/utility/netconf.bnx: Small 2.1.0, sc -d0 -t0 -\ -C+ -P+ -;+ -iinclude
// The network settings: pages that slide left and right to edit, back up, restore or test them

#include <core>
#include <bn>

#pragma dynamic 1280

#include "netconf.inc"

// The steps, g_mode
const MODE_DONE = -1;
const MODE_EDIT = 0;
const MODE_BACKUP = 1;
const MODE_RESTORE = 2;
const MODE_TEST = 3;
const MODE_CONNECT = 4; // with the saved settings
const MODE_ERROR = 5;   // shows g_status

// The pages, "page_<n>" in the XML
const PAGE_NONE = -1;
const PAGE_START = 0;
const PAGE_PPPOE = 1;           // whether to use PPPoE
const PAGE_USER_ID = 2;         // and the password
const PAGE_DHCP = 3;            // automatic address or not
const PAGE_ADDRESS = 4;         // address, netmask, default route
const PAGE_AUTO_DNS = 5;        // automatic DNS or not
const PAGE_DNS = 6;
const PAGE_SUMMARY = 7;
const PAGE_ROUTER = 8;          // whether to set up a router
const PAGE_END = 9;             // saves and connects
const PAGE_BACKUP_PORT = 10;    // the port of the memory card
const PAGE_BACKUP_START = 11;
const PAGE_RESTORE_PORT = 12;   // the port again
const PAGE_RESTORE_START = 13;
const PAGE_COPYING = 14;        // backup or restore
const PAGE_COPY_DONE = 15;
const PAGE_TEST_START = 16;
const PAGE_TESTING = 17;
const PAGE_TEST_OK = 18;        // with the addresses, as the next
const PAGE_TEST_FAILED = 19;
const PAGE_CONNECTING = 20;
const PAGE_CONNECTED = 21;
const PAGE_TO_ROUTER = 22;      // the router setup comes next
const PAGE_OTHER_PS2 = 23;      // the settings are of another PS2
const PAGE_HOST_NOT_FOUND = 24; // the errors of the test, from here on
const PAGE_UNREACHABLE = 25;
const PAGE_REFUSED = 26;
const PAGE_TIMED_OUT = 27;

// The controls of the pages; the others have a NETCONF_* item as id
const CTRL_PPPOE = 0;
const CTRL_DHCP = 1;
const CTRL_AUTO_DNS = 2;
const CTRL_ROUTER = 3;
const CTRL_PORT = 11;

// The errors shown with their code
const STATUS_CONNECT_FAILED = -50000; // the network does not come up
const STATUS_TEST_FAILED = -50001;    // or the test after it fails

#include "wait.inc"

#include "tag.inc"

#include <float>

#include "imgsync.inc"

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

#include "imgdec.inc"

#include "focus.inc"

#include "string.inc"

show_message_dialog(focus, msg[])
{
	new args[128];

	sprintf(args, "msg=%s", msg);
	new dialog = open_dialog(args);
	SetPubVar(dialog, "focus", focus);
	SetPubVar(dialog, "padhelp", PADHELP_CROSS);
	while(SCRIPT_FINISHED != ScriptState(dialog)) {
		sleep;
	}
	Destroy(dialog);
}

// id: a dialog element of the page; select: the first button
open_id_dialog(focus, id[], cancelable, select)
{
	new args[16];

	sprintf(args, "id=%s", id);
	new dialog = open_dialog(args);
	SetPubVar(dialog, "focus", focus);
	SetPubVar(dialog, "select", select);
	SetPubVar(dialog, "padhelp", cancelable ? PADHELP_CROSS : 0);
	return dialog;
}

// Returns the button, -1 if cancelled
ask_id_dialog(focus, id[], cancelable, select)
{
	new dialog = open_id_dialog(focus, id, cancelable, select);

	while(SCRIPT_FINISHED != ScriptState(dialog)) {
		sleep;
	}
	select = GetPubVar(dialog, "canceled") ? -1 : GetPubVar(dialog, "select");
	Destroy(dialog);
	return select;
}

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

#include "disc.inc"

new g_focus;
new g_config; // always 0
new g_device; // always 0
new g_router; // the router setup comes next
new g_port; // of the memory card, -1 before the choice
new g_detect_state; // the memory cards found
new g_mode; // MODE_*
new g_status; // below 0 an error
new g_first_setup; // at the first start
new g_on_first_page; // cross leaves without asking
new g_format; // formats the memory card too
new g_overwrite; // replaces the old backup
new g_backup; // 0 is a restore
new g_has_isp_file; // the ISP settings come next
new g_tested; // the test after connecting has started
new Float:g_center_x;
new Float:g_center_y;
new g_page_tex;
new g_prev_arrow;
new g_next_arrow;
new g_next_arrow_hi; // the next arrow, lit
new g_prev_shown;
new g_next_shown;
new g_next_plain;
new g_cancel_shown;
new g_saved_cross_label[16];

#include "pfs.inc"

// Returns the length, 0 if there is none
get_list_text(list_id[], index, text[], maxlen)
{
	new node;

	if(0 != (node = domFindTag(domRoot(), "list", list_id, 0))) {
		new key[16];
		sprintf(key, "%d", index);
		if(0 != (node = domFindTag(node, "item", key, 0))) {
			return get_linked_text(node, text, maxlen);
		}
	}
	return 0;
}

create_image_plane(img_id[])
{
	new plane = CreatePlane(Disp2D(0));
	new result;
	new url[64];

	get_tag_attr("IMG", img_id, "src", url, 64);
	start_image_decode2(url);
	result = finish_image_decode();
	if(result == IMG_DONE) {
		SetScale(plane, float(imgTexOrgWidth()), float(imgTexOrgHeight()), 1.0);
		SetColor(plane, 1.0, 1.0, 1.0, 0.0);
		SetOptionI(plane, TAG("ALPH"), BLEND_ADD);
		SetOptionI(plane, TAG("ZSRT"), ZSORT_OVERLAY);
		SetTexture(plane, imgTexID(), 0, -1);
	}
	return plane;
}

// arrow: "PREV" or "NEXT"
show_arrow(arrow, show)
{
	if(arrow == TAG("PREV")) {
		if(g_prev_shown != show) {
			AnimColor(g_prev_arrow, 1.0, 1.0, 1.0, show ? 1.0 : 0.0, 100.0, 0.0, ANIM_FUNC_LINEAR);
			g_prev_shown = show;
		}
	} else if(arrow == TAG("NEXT")) {
		if(g_next_shown != show) {
			if(g_next_plain) {
				AnimColor(g_next_arrow, 1.0, 1.0, 1.0, show ? 1.0 : 0.0, 100.0, 0.0, ANIM_FUNC_LINEAR);
			} else {
				AnimColor(g_next_arrow_hi, 1.0, 1.0, 1.0, show ? 1.0 : 0.0, 100.0, 0.0, ANIM_FUNC_LINEAR);
			}
			g_next_shown = show;
		}
	}
}

set_next_plain(plain)
{
	if(g_next_plain != plain) {
		if(g_next_shown) {
			if(plain) {
				AnimColor(g_next_arrow, 1.0, 1.0, 1.0, 1.0, 100.0, 0.0, ANIM_FUNC_LINEAR);
				AnimColor(g_next_arrow_hi, 1.0, 1.0, 1.0, 0.0, 100.0, 0.0, ANIM_FUNC_LINEAR);
			} else {
				AnimColor(g_next_arrow, 1.0, 1.0, 1.0, 0.0, 100.0, 0.0, ANIM_FUNC_LINEAR);
				AnimColor(g_next_arrow_hi, 1.0, 1.0, 1.0, 1.0, 100.0, 0.0, ANIM_FUNC_LINEAR);
			}
		}
		g_next_plain = plain;
	}
}

// The cross reads "cancel" while show is 1
show_cancel_help(show)
{
	if(g_cancel_shown != show) {
		if(show) {
			new label[8];
			get_tag_attr("TEXT", "msgutil_common_cancel", "value", label, 8);
			GetSystemParamStr(SYS_STR_PADHELP_RD, g_saved_cross_label, 16);
			SetSystemParamStr(SYS_STR_PADHELP_RD, label);
		} else {
			SetSystemParamStr(SYS_STR_PADHELP_RD, g_saved_cross_label);
		}
		g_cancel_shown = show;
	}
}

#include "fileop.inc"

// dir as in get_slide_offset; returns 0 for PAGE_NONE
open_page(page, dir)
{
	switch(page) {
		case PAGE_CONNECTING: {
			SystemCommand(SYSCMD_BUSY, 1);
			netConfDefault(-1); // brings the network up
			show_cancel_help(1);
		}
		case PAGE_TESTING: {
			SystemCommand(SYSCMD_BUSY, 1);
			netConfTest(-1);
			show_cancel_help(1);
		}
		case PAGE_BACKUP_PORT, PAGE_RESTORE_PORT: {
			netConfDetect();
			g_detect_state = wait_netconf();
		}
		case PAGE_COPYING: {
			if(g_mode == MODE_BACKUP) {
				netConfBackup(0, g_port, g_overwrite, g_format);
			} else {
				netConfRestore(0, g_port);
			}
		}
	}

	new obj;
	if(page >= 0) {
		obj = CreateNull(Disp2D(0));
		SetPos(obj, g_center_x - get_slide_offset(dir), g_center_y, 0.0, 0);
		new args[16];
		sprintf(args, "xml_item = page_%d", page);
		AttachScript(obj, _, "netconf_page", args);
		SetPubVar(obj, "manager", Self());
		SetPubVar(obj, "focus", g_focus);
		SetPubVar(obj, "texid", g_page_tex);
		AnimMoveLine(obj, g_center_x, g_center_y, 0.0, 200.0, 0.0, ANIM_FUNC_EXPONENT);
		sndSePlay(SE_DIALOG_OPEN);

		// Only the ports with a PS2 memory card
		if(page == PAGE_BACKUP_PORT || page == PAGE_RESTORE_PORT) {
			SendMessage(obj, TAG("ENBL"), 0, g_detect_state & 0x30 == NETCONF_CARD_PS2 << 4, 0, 0);
			SendMessage(obj, TAG("ENBL"), 1, g_detect_state & 3 == NETCONF_CARD_PS2, 0, 0);
		}
	} else {
		obj = 0;
	}
	update_arrows(page);
	return obj;
}

// Returns 1 if the cross need not ask
close_page(obj, dir)
{
	new first;
	if(obj) {
		AnimMoveLine(obj, g_center_x + get_slide_offset(dir), g_center_y, 0.0, 200.0, 0.0, ANIM_FUNC_EXPONENT);
		SendMessage(obj, TAG("FADE"), 0, 200.0, 0, 0);
		wait_ms(250);
		show_cancel_help(0);
		first = g_on_first_page;
		g_on_first_page = 0;
	}
	return first;
}

// Returns 1 when its operation is over
poll_page(obj, page)
{
	new done;

	switch(page) {
		case PAGE_CONNECTING: {
			if(!netConfSync(g_status)) {
				// Nothing comes next: test it
				if(g_status >= 0 && !g_first_setup && !g_router && !g_has_isp_file && !g_tested) {
					SystemCommand(SYSCMD_BUSY, 1);
					netConfTest(-1);
					g_tested = 1;
				} else {
					SystemCommand(SYSCMD_BUSY, 0);
					if(g_status < 0 && NETCONF_CANCELED != g_status) {
						if(g_tested) {
							g_status = STATUS_TEST_FAILED;
						} else {
							g_status = STATUS_CONNECT_FAILED;
						}
					}
					done = 1;
				}
			}
		}
		case PAGE_TESTING: {
			if(!netConfSync(g_status)) {
				SystemCommand(SYSCMD_BUSY, 0);
				done = 1;
			}
		}
		case PAGE_BACKUP_PORT, PAGE_RESTORE_PORT: {
			if(!netConfSync(g_status)) {
				netConfDetect();
				if(g_detect_state != g_status) { // a card went in or out
					SendMessage(obj, TAG("ENBL"), 0, g_status & 0x30 == NETCONF_CARD_PS2 << 4, 0, 0);
					SendMessage(obj, TAG("ENBL"), 1, g_status & 3 == NETCONF_CARD_PS2, 0, 0);
					g_detect_state = g_status;
				}
			}
			set_next_plain(g_port < 0); // lit once a port is chosen
		}
		case PAGE_COPYING: {
			if(netConfSync(g_status)) {
				SendMessage(obj, TAG("PROG"), g_status, 0, 0, 0);
			} else {
				done = 1;
			}
		}
		default: {
		}
	}

	return done;
}

update_arrows(page)
{
	switch(page) {
		case PAGE_PPPOE, PAGE_BACKUP_PORT, PAGE_RESTORE_PORT: { // the first pages
			show_arrow(TAG("PREV"), 0);
			show_arrow(TAG("NEXT"), 1);
		}
		case PAGE_END, PAGE_BACKUP_START, PAGE_RESTORE_START: { // the last ones
			show_arrow(TAG("PREV"), 1);
			show_arrow(TAG("NEXT"), 0);
		}
		case PAGE_USER_ID .. PAGE_ROUTER: {
			show_arrow(TAG("PREV"), 1);
			show_arrow(TAG("NEXT"), 1);
		}
		default: {
			show_arrow(TAG("PREV"), 0);
			show_arrow(TAG("NEXT"), 0);
		}
	}
}

// Depends on the settings; page itself if there is none
get_next_page(page)
{
	switch(page) {
		case PAGE_PPPOE: {
			page = netConfGetValue(NETCONF_PPPOE) ? PAGE_USER_ID : PAGE_DHCP;
		}
		case PAGE_USER_ID: {
			netConfSetValue(NETCONF_DHCP, 0); // not with PPPoE
			page = PAGE_AUTO_DNS;
		}
		case PAGE_DHCP: {
			page = netConfGetValue(NETCONF_DHCP) ? PAGE_AUTO_DNS : PAGE_ADDRESS;
		}
		case PAGE_ADDRESS: {
			netConfSetValue(NETCONF_AUTO_DNS, 0); // a fixed address has fixed servers
			page = PAGE_DNS;
		}
		case PAGE_AUTO_DNS: {
			page = netConfGetValue(NETCONF_AUTO_DNS) ? PAGE_SUMMARY : PAGE_DNS;
		}
		case PAGE_DNS: {
			page = PAGE_SUMMARY;
		}
		case PAGE_SUMMARY: {
			page = netConfGetValue(NETCONF_PPPOE) ? PAGE_END : PAGE_ROUTER; // no router with PPPoE
		}
		case PAGE_ROUTER: {
			page = PAGE_END;
		}
		case PAGE_BACKUP_PORT: {
			if(g_port >= 0) { // a port is chosen
				page = PAGE_BACKUP_START;
			}
		}
		case PAGE_RESTORE_PORT: {
			if(g_port >= 0) {
				page = PAGE_RESTORE_START;
			}
		}
		default: {
		}
	}

	return page;
}

get_prev_page(page)
{
	switch(page) {
		case PAGE_USER_ID: {
			page = PAGE_PPPOE;
		}
		case PAGE_DHCP: {
			page = PAGE_PPPOE;
		}
		case PAGE_ADDRESS: {
			page = PAGE_DHCP;
		}
		case PAGE_AUTO_DNS: {
			page = netConfGetValue(NETCONF_PPPOE) ? PAGE_USER_ID : PAGE_DHCP;
		}
		case PAGE_DNS: {
			page = netConfGetValue(NETCONF_PPPOE) || netConfGetValue(NETCONF_DHCP) ? PAGE_AUTO_DNS : PAGE_ADDRESS;
		}
		case PAGE_SUMMARY: {
			page = netConfGetValue(NETCONF_AUTO_DNS) ? PAGE_AUTO_DNS : PAGE_DNS;
		}
		case PAGE_ROUTER: {
			page = PAGE_SUMMARY;
		}
		case PAGE_END: {
			page = netConfGetValue(NETCONF_PPPOE) ? PAGE_SUMMARY : PAGE_ROUTER;
		}
		case PAGE_BACKUP_START: {
			page = PAGE_BACKUP_PORT;
		}
		case PAGE_RESTORE_START: {
			page = PAGE_RESTORE_PORT;
		}
		default: {
		}
	}

	return page;
}

// Answers "GET"; for a question, 0 is yes
send_value(obj, id)
{
	new text[64];

	switch(id) {
		case CTRL_PPPOE: {
			SendMessage(obj, TAG("GET"), !netConfGetValue(NETCONF_PPPOE), 0, 0, 0);
		}
		case CTRL_DHCP: {
			SendMessage(obj, TAG("GET"), !netConfGetValue(NETCONF_DHCP), 0, 0, 0);
		}
		case CTRL_AUTO_DNS: {
			SendMessage(obj, TAG("GET"), !netConfGetValue(NETCONF_AUTO_DNS), 0, 0, 0);
		}
		case CTRL_ROUTER: {
			SendMessage(obj, TAG("GET"), !g_router, 0, 0, 0);
		}
		case NETCONF_IP_ADDRESS: {
			SendMessage(obj, TAG("GET"), netConfGetValue(NETCONF_IP_ADDRESS), 0, 0, 0);
		}
		case NETCONF_NETMASK: {
			SendMessage(obj, TAG("GET"), netConfGetValue(NETCONF_NETMASK), 0, 0, 0);
		}
		case NETCONF_GATEWAY: {
			SendMessage(obj, TAG("GET"), netConfGetValue(NETCONF_GATEWAY), 0, 0, 0);
		}
		case NETCONF_DNS1: {
			SendMessage(obj, TAG("GET"), netConfGetValue(NETCONF_DNS1), 0, 0, 0);
		}
		case NETCONF_DNS2: {
			SendMessage(obj, TAG("GET"), netConfGetValue(NETCONF_DNS2), 0, 0, 0);
		}
		case NETCONF_USER_ID: {
			netConfGetString(NETCONF_USER_ID, text, 64);
			SendMessageStr(obj, TAG("GET"), text);
		}
		case NETCONF_PASSWORD: {
			netConfGetString(NETCONF_PASSWORD, text, 64);
			SendMessageStr(obj, TAG("GET"), text);
		}
		case CTRL_PORT: {
			SendMessage(obj, TAG("GET"), g_port > 0 ? g_port : 0, 0, 0, 0);
		}
	}
}

set_value(id, value)
{
	switch(id) {
		case CTRL_PPPOE: {
			netConfSetValue(NETCONF_PPPOE, 0 == value);
		}
		case CTRL_DHCP: {
			netConfSetValue(NETCONF_DHCP, 0 == value);
		}
		case CTRL_AUTO_DNS: {
			netConfSetValue(NETCONF_AUTO_DNS, 0 == value);
		}
		case CTRL_ROUTER: {
			g_router = 0 == value;
		}
		case NETCONF_IP_ADDRESS: {
			netConfSetValue(NETCONF_IP_ADDRESS, value);
		}
		case NETCONF_NETMASK: {
			netConfSetValue(NETCONF_NETMASK, value);
		}
		case NETCONF_GATEWAY: {
			netConfSetValue(NETCONF_GATEWAY, value);
		}
		case NETCONF_DNS1: {
			netConfSetValue(NETCONF_DNS1, value);
		}
		case NETCONF_DNS2: {
			netConfSetValue(NETCONF_DNS2, value);
		}
		case CTRL_PORT: {
			g_port = value;
		}
	}
}

set_text(id, text[])
{
	switch(id) {
		case NETCONF_USER_ID: {
			netConfSetString(NETCONF_USER_ID, text);
		}
		case NETCONF_PASSWORD: {
			netConfSetString(NETCONF_PASSWORD, text);
		}
	}
}

send_title(obj, id)
{
	new title[64];
	get_list_text("setting", id, title, 64);
	SendMessageStr(obj, TAG("GTXT"), title);
}

// A row is "name\nvalue"
send_text_row(obj, item)
{
	new row[128];
	new value[64];

	get_list_text("setting", item, row, 128);
	append_string(row, "\n", 128);
	netConfGetString(item, value, 64);
	if(item == NETCONF_PASSWORD) { // as asterisks
		for(new i; i < strlen(value); i++) {
			append_string(row, "*", 128);
		}
	} else {
		append_string(row, value, 128);
	}
	SendMessageStr(obj, TAG("ITEM"), row);
	sleep;
}

send_address_row(obj, item)
{
	new row[32];
	new name[16];
	get_list_text("setting", item, name, 16);
	item = netConfGetValue(item);

	// The first byte is the lowest
	sprintf(row, "%s\n%d.%d.%d.%d", name, item & 0xFF, item >> 8 & 0xFF, item >> 16 & 0xFF, item >> 24 & 0xFF);
	SendMessageStr(obj, TAG("ITEM"), row);
	sleep;
}

// For what is assigned automatically
send_auto_row(obj, item)
{
	new row[32];
	new auto_text[16];

	get_list_text("setting", item, row, 32);
	append_string(row, "\n", 32);
	get_tag_attr("TEXT", "msgutil_netconf_autosetting", "value", auto_text, 16);
	append_string(row, auto_text, 32);
	SendMessageStr(obj, TAG("ITEM"), row);
	sleep;
}

send_settings_list(obj)
{
	for(new page = PAGE_PPPOE; PAGE_SUMMARY != page; page = get_next_page(page)) { // the pages that apply
		switch(page) {
			case PAGE_USER_ID: {
				send_text_row(obj, NETCONF_USER_ID);
				send_text_row(obj, NETCONF_PASSWORD);
			}
			case PAGE_DHCP: {
				if(netConfGetValue(NETCONF_DHCP)) {
					send_auto_row(obj, NETCONF_IP_ADDRESS);
					send_auto_row(obj, NETCONF_NETMASK);
					send_auto_row(obj, NETCONF_GATEWAY);
				}
			}
			case PAGE_ADDRESS: {
				send_address_row(obj, NETCONF_IP_ADDRESS);
				send_address_row(obj, NETCONF_NETMASK);
				send_address_row(obj, NETCONF_GATEWAY);
			}
			case PAGE_AUTO_DNS: {
				if(netConfGetValue(NETCONF_AUTO_DNS)) {
					send_auto_row(obj, NETCONF_DNS1);
					send_auto_row(obj, NETCONF_DNS2);
				}
			}
			case PAGE_DNS: {
				send_address_row(obj, NETCONF_DNS1);
				send_address_row(obj, NETCONF_DNS2);
			}
		}
	}

	SendMessageStr(obj, TAG("ITEM"), ""); // the end of the list
}

send_address_list(obj)
{
	send_address_row(obj, NETCONF_IP_ADDRESS);
	send_address_row(obj, NETCONF_DNS1);
	send_address_row(obj, NETCONF_DNS2);
	SendMessageStr(obj, TAG("ITEM"), "");
}

wait_netconf()
{
	new status;
	while(netConfSync(status)) {
		sleep;
	}
	return status;
}

confirm_dialog(id[])
{
	update_arrows(PAGE_NONE);
	wait_ms(200);
	wait_netconf();
	return 0 == ask_id_dialog(g_focus, id, 1, 1);
}

// With the code, if it is a STATUS_*
show_error(msg_id[], code)
{
	update_arrows(PAGE_NONE);
	wait_ms(200);
	wait_netconf();
	new msg[64];
	get_tag_attr("TEXT", msg_id, "value", msg, 64);
	if(code <= STATUS_CONNECT_FAILED) {
		new text[16];
		get_tag_attr("TEXT", "msgutil_netconf_warn_setting", "value", text, 16);
		append_string(msg, "\n(", 64);
		append_string(msg, text, 64);
		sprintf(text, " %d)", code);
		append_string(msg, text, 64);
	}
	show_message_dialog(g_focus, msg);
}

// Returns 1 if left with the circle
run_pages(page)
{
	new current = PAGE_NONE;
	new obj;
	new dir = 3;
	new canceled; // left with the cross
	new ok; // left with the circle
	new info;

	// The line at the bottom
	info = CreateLabel(Disp2D(0));
	AttachScript(info, _, "netconf_info");
	for(;;) {
		sleep;

		// The page changes
		if(current != page) {
			SendMessageStr(info, TAG("CHNG"), "");
			new no_confirm = close_page(obj, dir);
			if(canceled) {
				if(current == PAGE_CONNECTING || current == PAGE_TESTING) {
					new cancel = 1;
					while(netConfSync(g_status)) {
						if(cancel) {
							netConfCancel();
							cancel = 0;
						}
						sleep;
					}
					SystemCommand(SYSCMD_BUSY, 0);
					no_confirm = 1;
				}

				if(no_confirm || confirm_dialog("dialog_cancel")) {
					current = PAGE_NONE;
				} else {
					page = current;
					dir = 2;
				}
				canceled = 0;
			} else {
				current = page;
			}
			if(!(obj = open_page(current, dir))) {
				break;
			}
		}

		if(poll_page(obj, current)) {
			page = PAGE_NONE;
			continue;
		}
		new msg;
		new a;
		new b;
		new text[64];

		// From the page: "INFO", or the new text of a control
		if(RecvMessageStr(msg, text, 64)) {
			if(msg == TAG("INFO")) {
				SendMessageStr(info, TAG("CHNG"), text);
			} else {
				set_text(msg, text);
			}
		}

		// "FOCS" direction; "PUSH" _, button; "LIST"; "GET" and "GTXT" id
		if(RecvMessage(msg, a, b)) {
			if(msg == TAG("FOCS")) {
				if(a == TAG("LEFT")) {
					page = get_prev_page(current);
					dir = page != current ? 0 : 3;
				} else if(a == TAG("RIGT")) {
					page = get_next_page(current);
					dir = page != current ? 1 : 3;
				}
				if(page == current) { // no page there: gives it back
					SendMessage(obj, TAG("FOCS"), TAG("RTRN"), 0, 0, 0);
				}
			} else if(msg == TAG("PUSH")) {
				if(b == TAG("RRGT")) { // circle
					page = PAGE_NONE;
					dir = 3;
					ok = 1;
				} else if(b == TAG("RDWN")) { // cross
					page = PAGE_NONE;
					dir = 3;
					sndSePlay(SE_CANCEL);

					// The results are left without asking
					if(current < PAGE_HOST_NOT_FOUND && PAGE_COPY_DONE != current && PAGE_TEST_OK != current &&
						PAGE_TEST_FAILED != current && PAGE_CONNECTED != current) {
						canceled = 1;
					}
				} else {
					SendMessage(obj, TAG("PUSH"), 0, 0, 0, 0);
				}
			} else if(msg == TAG("LIST")) {
				if(current == PAGE_SUMMARY) {
					send_settings_list(obj);
				} else if(current == PAGE_TEST_OK || current == PAGE_TEST_FAILED || current >= PAGE_HOST_NOT_FOUND) {
					send_address_list(obj);
				} else {
					SendMessageStr(obj, TAG("ITEM"), ""); // nothing to list
				}
			} else if(msg == TAG("GET")) {
				send_value(obj, a);
			} else if(msg == TAG("GTXT")) {
				send_title(obj, a);
			} else { // the new value of a control
				set_value(msg, a);
			}
		}
	}

	wait_ms(200);
	wait_netconf();
	Destroy(info);
	return ok;
}

has_default_isp()
{
	new mode;
	new size;
	return 0 == fileLstat("pfs:/__contents/bn.conf/default_isp.dat", mode, size);
}

main()
{
	start_top_page(0);
	SetSystemParam(SYS_ENABLE_NAVIMENU, 0);
	new url[64];
	{
		new screen_w;
		new screen_h;
		new screen_d;
		wndGetScreen(WND_SELF, screen_w, screen_h, screen_d);
		g_center_x = 0.5 * float(screen_w);
		g_center_y = 0.5 * float(screen_h);
	}

	load_common_bg("bg", 1000.0);
	set_background_poor(600.0, 0);
	new args[16];
	{
		// What to do
		new start[4];
		if(GetArg("start", start, 4)) {
			g_config = 0;
			if(!strcmp(start, "edit")) {
				g_mode = MODE_EDIT;
			} else if(!strcmp(start, "backup")) {
				g_backup = 1;
				g_mode = MODE_BACKUP;
			} else if(!strcmp(start, "restore")) {
				g_backup = 0;
				g_mode = MODE_RESTORE;
			} else if(!strcmp(start, "test")) {
				g_mode = MODE_TEST;
			}
			sprintf(args, "resume=netconf_%s", start);
		} else { // the first setup
			g_config = 0;
			g_first_setup = 1;
			g_mode = MODE_EDIT;
			copy_string(args, "mode=NetworkSetup", 16);
		}
	}

	{
		// The texture of the pages
		new tex_url[64];
		get_tag_attr("IMG", "page", "src", tex_url, 64);
		start_image_decode2(tex_url);
		finish_image_decode();
		g_page_tex = imgTexID();
		imgKeepTex(g_page_tex);
	}

	// The arrows
	g_prev_arrow = create_image_plane("prev");
	SetPos(g_prev_arrow, 64.0, g_center_y, 0.0, 0);
	g_next_arrow = create_image_plane("next");
	SetPos(g_next_arrow, 2.0 * g_center_x - 64.0, g_center_y, 0.0, 0);
	g_next_arrow_hi = create_image_plane("next_hi");
	SetPos(g_next_arrow_hi, 2.0 * g_center_x - 64.0, g_center_y, 0.0, 0);
	SetPos(Camera(0), 0.0, 0.0, 300.0, 0);
	LookAt(Camera(0), Scene(0), 0.0, 0.0, 0.0, 0, 0.0, 0.0, 0.0);
	g_focus = create_focus_plane2("focus");
	SetOptionI(g_focus, TAG("ZSRT"), 1); // as ZSORT_NONE
	SetOptionF(g_focus, TAG("ZOFS"), -1.0);
	if(!g_first_setup) {
		g_on_first_page = 1;
	}
	netConfInit();
	if((g_status = wait_netconf()) < 0) {
		g_mode = MODE_ERROR;
	}

	// Each step sets the next
	while(g_mode >= 0) {
		switch(g_mode) {
			case MODE_EDIT: {
				g_router = 0;
				g_device = 0;
				netConfGetDevCount();
				netConfOpen(g_config);
				g_status = wait_netconf();
				netConfSetValue(NETCONF_DEVICE, g_device);
				if(run_pages(g_status == NETCONF_BAD_SETTINGS ? PAGE_OTHER_PS2 : PAGE_START)) {
					if(run_pages(PAGE_PPPOE)) {
						if(netConfGetValue(NETCONF_PPPOE)) {
							g_router = 0;
							g_has_isp_file = has_default_isp();
						} else if(!g_first_setup && !g_router) {
							g_has_isp_file = has_default_isp();
						}
						netConfClose();
						wait_netconf();
						g_mode = MODE_CONNECT;
					} else {
						g_router = 0;
						g_mode = MODE_DONE;
					}
				} else {
					g_mode = MODE_DONE;
				}
			}
			case MODE_BACKUP: {
				g_port = -1;
				if(run_pages(PAGE_BACKUP_PORT)) {
					backup:
					run_pages(PAGE_COPYING);
					if(g_status < 0) {
						if(g_status == NETCONF_UNFORMATTED) {
							if(confirm_dialog("dialog_error_unformat")) {
								g_format = 1;
								goto backup; // again, with g_format
							}
							g_mode = MODE_DONE;
						} else if(g_status == NETCONF_BACKUP_EXISTS) {
							if(confirm_dialog("dialog_error_overwrite")) {
								g_overwrite = 1;
								goto backup; // again, with g_overwrite
							}
							g_mode = MODE_DONE;
						} else {
							g_mode = MODE_ERROR;
						}
					} else {
						run_pages(PAGE_COPY_DONE);
						g_mode = MODE_DONE;
					}
				} else {
					g_mode = MODE_DONE;
				}
			}
			case MODE_RESTORE: {
				g_port = -1;
				if(run_pages(PAGE_RESTORE_PORT)) {
					run_pages(PAGE_COPYING);
					if(g_status < 0) {
						g_mode = MODE_ERROR;
					} else {
						g_mode = MODE_CONNECT;
					}
				} else {
					g_mode = MODE_DONE;
				}
			}
			case MODE_TEST: {
				g_mode = MODE_DONE;
				if(run_pages(PAGE_TEST_START)) {
					netConfGetInfo();
					g_status = wait_netconf();
					if(g_status >= 0) {
						run_pages(PAGE_TESTING);
						if(g_status == -1) { // any other failure
							run_pages(PAGE_TEST_FAILED);
						} else if(g_status == NETCONF_CANCELED) {
							show_error("msgutil_netconf_nettest_cancel", -1);
						} else if(g_status >= 0) {
							run_pages(PAGE_TEST_OK);
						} else {
							g_mode = MODE_ERROR;
						}
					} else {
						g_mode = MODE_ERROR;
					}
				}
			}
			case MODE_CONNECT: {
				g_mode = MODE_DONE;
				run_pages(PAGE_CONNECTING);
				if(g_status < 0) {
					if(g_status == NETCONF_CANCELED) {
						show_error("msgutil_netconf_connect_cancel", -1);
					} else {
						g_mode = MODE_ERROR;
					}
					g_router = 0;
					g_has_isp_file = 0;
				} else if(!g_first_setup && !g_router && !g_has_isp_file) {
					run_pages(PAGE_CONNECTED);
				}
			}
			case MODE_ERROR: {
				if(g_status <= STATUS_CONNECT_FAILED) {
					show_error("msgutil_netconf_connect_fail", g_status);
				} else {
					switch(g_status) {
						case NETCONF_NOT_CONNECTED: {
							show_error("msgutil_netconf_nettest_fail_netconnect", -1);
						}
						case NETCONF_HOST_NOT_FOUND: {
							run_pages(PAGE_HOST_NOT_FOUND);
						}
						case NETCONF_UNREACHABLE: {
							run_pages(PAGE_UNREACHABLE);
						}
						case NETCONF_REFUSED: {
							run_pages(PAGE_REFUSED);
						}
						case NETCONF_TIMED_OUT: {
							run_pages(PAGE_TIMED_OUT);
						}
						case NETCONF_BAD_SETTINGS: {
							show_error("msgutil_netconf_mc_warn_settingdata", -1);
						}
						case NETCONF_CARD_FULL: {
							show_error("msgutil_netconf_mc_warn_space", -1);
						}
						case NETCONF_NO_CARD: {
							show_error("msgutil_netconf_mc_warn_insertmc", -1);
						}
						case NETCONF_NO_SERVER: {
							show_error("msgutil_netconf_nettest_warn_providerinfo", -1);
						}
						case NETCONF_NOT_FOUND: {
							if(g_backup) { // on the hard disk
								show_error("msgutil_netconf_hdd_warn_setting_notfound", -1);
							} else { // on the memory card
								show_error("msgutil_netconf_mc_warn_setting_notfound", -1);
							}
						}
						default: {
							show_error("msgutil_netconf_nettest_error", -1);
						}
					}
				}

				g_mode = MODE_DONE;
			}
			default: {
				g_mode = MODE_DONE;
			}
		}
	}

	if(g_router) {
		g_router = run_pages(PAGE_TO_ROUTER);
	}
	kill_object(g_focus);
	Destroy(g_prev_arrow);
	Destroy(g_next_arrow);
	Destroy(g_next_arrow_hi);
	imgReleaseTex(g_page_tex);
	SetSystemParam(SYS_ENABLE_NAVIMENU, 1);
	fade_background(0, 0, 600.0);
	if(g_router) {
		System("StartX;mode=router"); // the router setup, under X
	} else {
		if(g_first_setup) {
			get_tag_attr("LINK", "Init", "href", url, 64);
		} else if(g_has_isp_file) {
			get_tag_attr("LINK", "Ispconf", "href", url, 64);
		} else {
			get_tag_attr("LINK", "Back", "href", url, 64);
		}
		xmlLoadStart(url, "", args, XMLLOAD_MAIN);
		wait_xml_load();
	}

	Destroy(Self());
}
