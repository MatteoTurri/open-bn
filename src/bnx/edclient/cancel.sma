// /opt0/bn/script/edclient/cancel.bnx: Small 2.1.0, sc -d0 -t0 -\ -C+ -P+ -;+ -iinclude
// The end of a paid service: a question, the log in, the service, the request

#include <core>
#include <bn>

#pragma dynamic 1280

#include "edpage.inc"

// g_state: the page shown
const STATE_CANCEL_START = 0; // the first question
const STATE_INFORMATION = 1;  // the text of the server
const STATE_CERTIFICATE = 2;
const STATE_SELECT = 3;
const STATE_CONFIRM = 4;      // the service chosen
const STATE_SEND_CONFIRM = 5; // the last question
const STATE_COMPLETE = 6;
const STATE_NONE = 7;         // no page

#include "edclient.inc"

#include "wait.inc"

#include "tag.inc"

#include <float>

#include "imgsync.inc"

// Sleeps until msg arrives
wait_message(msg, &a=0, &b=0, &c=0, &d=0)
{
	while(!FindMessage(msg, a, b, c, d)) {
		sleep;
	}
}

#include "sound.inc"

is_packed(const str[])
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
append_string(dest[], const src[], maxlen)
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

#include "disc.inc"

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

// The arguments of the member pages, passed on from page to page
new g_arg_ret[] = "ret";
new g_arg_retarg[] = "retarg";
new g_arg_retflag[] = "retflag"; // RETFLAG_*
new g_arg_game_ver[] = "GameVer";
new g_arg_game_id[] = "GameID";
new g_arg_game_passwd[] = "GamePasswd";
new g_arg_given_name[] = "givenname";
new g_arg_family_name[] = "familyname";
new g_arg_birthday[] = "birthday";
new g_arg_zipcode[] = "zipcode";
new g_arg_sex[] = "sex";
new g_arg_mail_addr[] = "mailaddr";
new g_arg_mail_hope[] = "mailhope";
new g_arg_unload_bgp[] = "unloadBGP"; // 1 keeps the old background
new g_arg_unload_bgm[] = "unloadBGM";
new g_arg_service_focus[] = "service_focus";

// Appends the member arguments to args, as "name=value;"
append_member_args(args[], maxlen)
{
	new value[64];
	new found;

	found = GetArg(g_arg_ret, value, 64);
	if(found == 1) {
		sprintf(value, "%s=%s;", g_arg_ret, value);
		append_string(args, value, maxlen);
	}
	found = GetArg(g_arg_retarg, value, 64);
	if(found == 1) {
		sprintf(value, "%s=%s;", g_arg_retarg, value);
		append_string(args, value, maxlen);
	}
	found = GetArg(g_arg_game_ver, value, 64);
	if(found == 1) {
		sprintf(value, "%s=%s;", g_arg_game_ver, value);
		append_string(args, value, maxlen);
	}
	found = GetArg(g_arg_game_id, value, 64);
	if(found == 1) {
		sprintf(value, "%s=%s;", g_arg_game_id, value);
		append_string(args, value, maxlen);
	}
	found = GetArg(g_arg_game_passwd, value, 64);
	if(found == 1) {
		sprintf(value, "%s=%s;", g_arg_game_passwd, value);
		append_string(args, value, maxlen);
	}
	found = GetArg(g_arg_given_name, value, 64);
	if(found == 1) {
		sprintf(value, "%s=%s;", g_arg_given_name, value);
		append_string(args, value, maxlen);
	}
	found = GetArg(g_arg_family_name, value, 64);
	if(found == 1) {
		sprintf(value, "%s=%s;", g_arg_family_name, value);
		append_string(args, value, maxlen);
	}
	found = GetArg(g_arg_birthday, value, 64);
	if(found == 1) {
		sprintf(value, "%s=%s;", g_arg_birthday, value);
		append_string(args, value, maxlen);
	}
	found = GetArg(g_arg_zipcode, value, 64);
	if(found == 1) {
		sprintf(value, "%s=%s;", g_arg_zipcode, value);
		append_string(args, value, maxlen);
	}
	found = GetArg(g_arg_sex, value, 64);
	if(found == 1) {
		sprintf(value, "%s=%s;", g_arg_sex, value);
		append_string(args, value, maxlen);
	}
	found = GetArg(g_arg_mail_addr, value, 64);
	if(found == 1) {
		sprintf(value, "%s=%s;", g_arg_mail_addr, value);
		append_string(args, value, maxlen);
	}
	found = GetArg(g_arg_mail_hope, value, 64);
	if(found == 1) {
		sprintf(value, "%s=%s;", g_arg_mail_hope, value);
		append_string(args, value, maxlen);
	}
	found = GetArg(g_arg_unload_bgp, value, 64);
	if(found == 1) {
		sprintf(value, "%s=%s;", g_arg_unload_bgp, value);
		append_string(args, value, maxlen);
	}
	found = GetArg(g_arg_unload_bgm, value, 64);
	if(found == 1) {
		sprintf(value, "%s=%s;", g_arg_unload_bgm, value);
		append_string(args, value, maxlen);
	}
}

// The same for service_focus
append_focus_arg(args[], maxlen)
{
	new value[64];
	if(GetArg(g_arg_service_focus, value, 64) == 1) {
		sprintf(value, "%s=%s;", g_arg_service_focus, value);
		append_string(args, value, maxlen);
	}
}

#include "misc.inc"

// Creates a nine-slice plane; border is left, right, top, bottom
create_frame_plane(parent, rect[], zsort, color, texture, Float:tex_w, Float:tex_h, Float:border[] = {0, 0, 0, 0})
{
	new plane;
	new Float:x;
	new Float:y;
	new Float:z;
	new Float:plane_w;
	new Float:plane_h;
	new Float:margins[4];
	new Float:red;
	new Float:green;
	new Float:blue;
	new Float:alpha;

	unpack_color(color, red, green, blue, alpha);
	plane = CreatePlane3x3(parent);
	x = rect[0];
	y = rect[1];
	z = rect[2];
	plane_w = rect[3];
	plane_h = rect[4];
	if(0.0 == plane_w && 0.0 == plane_h) { // no size: that of the texture
		plane_w = tex_w;
		plane_h = tex_h;
	}
	SetPos(plane, x, y, z, 0);
	SetOptionI(plane, TAG("ZSRT"), zsort);
	SetColor(plane, red, green, blue, 0.0); // shown by the caller
	if(0 != texture) {
		SetTexture(plane, texture, 0, -1);
	}
	SetLocalScale(plane, plane_w, plane_h, 0.0);

	// The border as fractions of the plane
	margins[0] = border[0] / plane_w;
	margins[1] = border[1] / plane_w;
	margins[2] = border[2] / plane_h;
	margins[3] = border[3] / plane_h;
	SetOptionP(plane, TAG("MGN"), margins, 4);

	// And as fractions of the texture
	margins[0] = border[0] / tex_w;
	margins[1] = border[1] / tex_w;
	margins[2] = border[2] / tex_h;
	margins[3] = border[3] / tex_h;
	SetOptionP(plane, TAG("MGNT"), margins, 4);
	return plane;
}

new g_any_child2[1]; // empty: any element
new g_any_next2[1]; // empty: any element

#include "dom.inc"

// Opens the next page and ends the script; direct ignores "retflag"
load_page(link_id[], args[], direct)
{
	new value[64];
	new url[64];
	new page_args[128];
	new found;
	new retflag;

	copy_string(page_args, args, 128);
	if(direct == 1) {
		get_tag_attr("LINK", link_id, "href", url, 64);
	} else {
		found = GetArg(g_arg_retflag, value, 64);
		if(found == 1) {
			retflag = atoi(value);
		}
		switch(retflag) {
			case RETFLAG_RET: { // back to the page of "ret"
				found = GetArg(g_arg_ret, url, 64);
				if(found == 1) {
				} else {
					get_tag_attr("LINK", link_id, "href", url, 64); // no "ret": the link
				}
			}
			case RETFLAG_LINK: { // the link
				found = GetArg(g_arg_ret, value, 64);
				if(found == 1) {
					append_member_args(page_args, 128); // with the arguments of this page
				}
				get_tag_attr("LINK", link_id, "href", url, 64);
			}
			case RETFLAG_AUTHOR: {
				found = GetArg(g_arg_ret, value, 64);
				if(found == 1) {
					append_member_args(page_args, 128);
				}
				copy_string(url, "author.xml", 64);
			}
			default: {
			}
		}
	}

	wait_xml_idle();
	xmlLoadStart(url, "", page_args, XMLLOAD_MAIN);
	wait_xml_load();
	Destroy(Self()); // ends the script
}

// Opens a page, slid in as slide says, with the focus
open_ed_page(page_id[], focus_obj, &slide, args[] = "")
{
	new page_args[256];
	new page;

	page = CreateNull(Disp2D(0));
	sprintf(page_args, "page_id=%s;", page_id);
	if(strlen(args) > 0) {
		append_string(page_args, args, 256); // the values that it shows
	}
	AttachScript(page, _, "ed_page", page_args);
	SetPubVar(page, "g_objManager", Self()); // gets the messages of the page
	SetPubVar(page, "g_objFocus", focus_obj);
	if(slide == SLIDE_IN_LEFT) {
		SetPos(page, -320.0, 0.0, 0.0, 0);
	} else if(slide == SLIDE_IN_RIGHT) {
		SetPos(page, 320.0, 0.0, 0.0, 0);
	}
	AnimMoveLine(page, 0.0, 0.0, 0.0, 200.0, 0.0, ANIM_FUNC_EXPONENT);
	SendMessage(page, TAG("FOCS"), TAG("FRST"), 0, 0, 0);
	slide = SLIDE_IN_NONE; // only this time
	return page;
}

// Fades out a page and waits until it is gone
close_ed_page(page, focus_obj, slide_dir)
{
	new Float:x;
	new Float:y;

	SendMessage(page, TAG("FADE"), floatround(0.0, 0), floatround(200.0, 0), 0, 0);
	send_focus2(focus_obj, 0, 0, 0.5, 60.0, 60.0, 150.0, 1, 1); // no target: hides the focus plane
	x = 0.0;
	y = 0.0;
	if(SLIDE_OUT_NONE == slide_dir) {
	} else if(slide_dir == SLIDE_OUT_LEFT) {
		x = -160.0;
	} else if(slide_dir == SLIDE_OUT_RIGHT) {
		x = 160.0;
	}
	AnimMoveLine(page, x, y, 0.0, 200.0, 0.0, ANIM_FUNC_EXPONENT);
	wait_message(TAG("END")); // the page has faded out
}

// The arrows at the sides, plain and lit, hidden at first
create_page_arrows(arrows[])
{
	new buf[64];
	new texture;
	new Float:tex_w;
	new Float:tex_h;
	new rect[5];
	new zsort;
	new color;
	new res;

	// The one on the right
	res = domFindTag(domRoot(), "IMG_RESOURCE", "IMG_NEXT", 0);
	domGetData(res, "texture", buf, 64);
	texture = atoi(buf);
	domGetData(res, "w", buf, 64);
	tex_w = atof(buf);
	domGetData(res, "h", buf, 64);
	tex_h = atof(buf);
	rect[0] = 600.0;
	rect[1] = 260.0;
	rect[2] = 0;
	rect[3] = 0; // as large as the image
	rect[4] = 0;
	zsort = ZSORT_NONE;
	color = pack_color(255, 255, 255, 0);
	arrows[PAGE_ARROW_NEXT] = create_frame_plane(Disp2D(0), rect, zsort, color, texture, tex_w, tex_h);

	// The same, lit
	res = domFindTag(domRoot(), "IMG_RESOURCE", "IMG_NEXT_HI", 0);
	domGetData(res, "texture", buf, 64);
	texture = atoi(buf);
	domGetData(res, "w", buf, 64);
	tex_w = atof(buf);
	domGetData(res, "h", buf, 64);
	tex_h = atof(buf);
	rect[0] = 600.0;
	rect[1] = 260.0;
	rect[2] = 0;
	rect[3] = 0;
	rect[4] = 0;
	zsort = ZSORT_NONE;
	color = pack_color(255, 255, 255, 0);
	arrows[PAGE_ARROW_NEXT_LIT] = create_frame_plane(Disp2D(0), rect, zsort, color, texture, tex_w, tex_h);

	// The one on the left
	res = domFindTag(domRoot(), "IMG_RESOURCE", "IMG_PREV", 0);
	domGetData(res, "texture", buf, 64);
	texture = atoi(buf);
	domGetData(res, "w", buf, 64);
	tex_w = atof(buf);
	domGetData(res, "h", buf, 64);
	tex_h = atof(buf);
	rect[0] = 40.0;
	rect[1] = 260.0;
	rect[2] = 0;
	rect[3] = 0;
	rect[4] = 0;
	zsort = ZSORT_NONE;
	color = pack_color(255, 255, 255, 0);
	arrows[PAGE_ARROW_PREV] = create_frame_plane(Disp2D(0), rect, zsort, color, texture, tex_w, tex_h);

	// The same, lit
	res = domFindTag(domRoot(), "IMG_RESOURCE", "IMG_PREV_HI", 0);
	domGetData(res, "texture", buf, 64);
	texture = atoi(buf);
	domGetData(res, "w", buf, 64);
	tex_w = atof(buf);
	domGetData(res, "h", buf, 64);
	tex_h = atof(buf);
	rect[0] = 40.0;
	rect[1] = 260.0;
	rect[2] = 0;
	rect[3] = 0;
	rect[4] = 0;
	zsort = ZSORT_NONE;
	color = pack_color(255, 255, 255, 0);
	arrows[PAGE_ARROW_PREV_LIT] = create_frame_plane(Disp2D(0), rect, zsort, color, texture, tex_w, tex_h);
}

#include "layout.inc"

// Loads the background, unless that of edclient is there
load_background(link_id[])
{
	new buf[64];
	new bg_name[2] = "EDBG"; // the name of its window

	if(wndGetName(WND_BG, buf, 64) && 0 == strcmp(buf, bg_name)) {
		fade_ed_background(0.5, 600.0);
		return; // there already
	}
	get_tag_attr("LINK", link_id, "href", buf, 64);
	xmlLoadStart(buf, bg_name, "", XMLLOAD_BG);
	wait_xml_load();
	fade_ed_background(0.5, 600.0);
}

// Records the textures of the IMG elements in IMG_RESOURCE elements
load_image_resources2()
{
	new id[64];
	new buf[64];
	new node;
	new len;

	for(node = domFirstChild(domRoot(), g_any_child2); node; node = domNext(node, g_any_next2)) {
		domGetTagName(node, buf, 64);
		if(0 != strcmp("IMG", buf)) {
			continue;
		}
		len = domGetData(node, "id", id, 64);
		if(0 == len) {
			continue;
		}
		len = domGetData(node, "src", buf, 64);
		if(0 == len) {
			continue;
		}
		imgDecStart(buf, 0, 0, -1, 100, 0); // as large as the file
		for(;;) {
			new status = imgDecSync();
			switch(status) {
				case IMG_BUSY: {
				}
				case IMG_DONE: {
					new tex;
					new tex_w;
					new tex_h;
					new res;
					tex = imgTexID();
					imgKeepTex(tex); // not freed with the next image
					tex_w = imgTexOrgWidth();
					tex_h = imgTexOrgHeight();

					// The texture and its size, by the id of the image
					res = domAddTag(domRoot(), "IMG_RESOURCE");
					domSetData(res, "id", id);
					sprintf(buf, "%d", tex);
					domSetData(res, "texture", buf);
					sprintf(buf, "%d", tex_w);
					domSetData(res, "w", buf);
					sprintf(buf, "%d", tex_h);
					domSetData(res, "h", buf);
					break; // out of the loop
				}
				case IMG_FAILED: {
					printf("@@@ Error : image decode fail. [%s]\n", buf);
					break;
				}
				default: {
				}
			}

			sleep;
		}
	}
}

#include "background.inc"

// The server of the paid services, by https
new g_server_host[] = "lib.feega.sonyfinance.co.jp";
new g_server_port = 14020;
new g_client_name[] = "BBnavi"; // never sent
new g_client_version[] = "1.0.0";

#include "edsreq.inc"

#include "validate.inc"

#include "pfs.inc"

new g_default_game_id[1]; // without the argument

get_client_name(name[], maxlen)
{
	copy_string(name, g_client_name, maxlen);
}

get_client_version(version[], maxlen)
{
	new found;
	found = GetArg(g_arg_game_ver, version, maxlen);
	if(0 == found) { // no argument
		copy_string(version, g_client_version, maxlen);
	}
}

get_game_id(game_id[], maxlen)
{
	new found;
	found = GetArg(g_arg_game_id, game_id, maxlen);
	if(0 == found) {
		copy_string(game_id, g_default_game_id, maxlen);
	}
}

// 1 if the page must not load its background
get_unload_bgp_arg()
{
	new unload;
	new value[32];
	new found;

	found = GetArg(g_arg_unload_bgp, value, 32);
	if(0 == found) {
		return;
	}
	unload = atoi(value);
	return 0 == unload || unload == 1 ? unload : 0;
}

#include "title.inc"

// Shows a dialog element and returns the button chosen
pop_dialog(focus_obj, dialog_id[], const extra[] = "")
{
	new n;
	new choice;
	new buf[128];
	new args[256];
	new dialog_node;
	new node;
	new len;
	new buttons;
	new old_pad_help;
	new wait_time;
	new se_open = ED_SE_DIALOG_OPEN;
	new se_close = ED_SE_DIALOG_CLOSE;
	new Float:red;
	new Float:green = 0.2353;
	new Float:blue = 0.3922;

	old_pad_help = GetSystemParam(SYS_PADHELP);
	new old_circle[8];
	new old_cross[8];
	new old_triangle[8];
	new old_square[8];
	GetSystemParamStr(SYS_STR_PADHELP_RR, old_circle, 8);
	GetSystemParamStr(SYS_STR_PADHELP_RD, old_cross, 8);
	GetSystemParamStr(SYS_STR_PADHELP_RU, old_triangle, 8);
	GetSystemParamStr(SYS_STR_PADHELP_RL, old_square, 8);
	dialog_node = find_child_tag2(domRoot(), "dialog", "id", dialog_id);
	len = domGetData(dialog_node, "type", buf, 128);
	if(0 == strcmp("ok", buf)) { // circle only
		copy_string(args, "type=confirm;", 256);
		buttons = PADHELP_CIRCLE;
	} else if(0 == strcmp("yesno", buf)) {
		copy_string(args, "type=confirm;", 256);
		buttons = PADHELP_CIRCLE | PADHELP_CROSS;
		choice = 1; // starts on "no"
	} else if(0 == strcmp("decide", buf)) { // circle closes it
		buttons = PADHELP_CIRCLE;
	} else if(0 == strcmp("cancel", buf)) { // cross closes it
		buttons = PADHELP_CROSS;
	} else if(0 == strcmp("error", buf)) {
		buttons = PADHELP_CROSS;
		red = 0.549; // in red
		green = 0.0784;
		blue = 0.1961;
		se_open = ED_SE_ERROR_OPEN;
		se_close = ED_SE_ERROR_CLOSE;
	} else if(0 == strcmp("moment", buf)) { // closes by itself
		wait_time = 3000; // ms
	} else {
		printf("@@@@@ Unknow PopDialog type : [%s]\n", buf);
	}
	set_pad_help_labels(buttons);

	// The first title with a text
	for(node = domFirstChild(dialog_node, g_any_child2); node; node = domNext(node, g_any_next2)) {
		domGetTagName(node, buf, 128);
		if(0 != strcmp("title", buf)) {
			continue;
		}
		len = domGetData(node, "text_id", buf, 128);
		if(0 == len) {
			continue;
		}
		len = get_tag_attr("TEXT", buf, "value", buf, 128);
		if(0 == len) {
			continue;
		}
		append_string(args, "title=", 256);
		append_string(args, buf, 256);
		append_string(args, ";", 256);
		break;
	}

	append_string(args, "msg=", 256);

	// The lines of the text
	for(node = domFirstChild(dialog_node, g_any_child2); node; node = domNext(node, g_any_next2)) {
		domGetTagName(node, buf, 128);
		if(0 != strcmp("text", buf)) {
			continue;
		}
		len = domGetData(node, "text_id", buf, 128);
		if(0 == len) {
			continue;
		}
		len = get_tag_attr("TEXT", buf, "value", buf, 128);
		if(0 == len) {
			continue;
		}
		append_string(args, buf, 256);
		append_string(args, "\n", 256);
	}

	append_string(args, extra, 256); // after the lines
	append_string(args, ";", 256);
	n = 0;

	// The buttons
	for(node = domFirstChild(dialog_node, g_any_child2); node; node = domNext(node, g_any_next2)) {
		domGetTagName(node, buf, 128);
		if(0 != strcmp("item", buf)) {
			continue;
		}
		len = domGetData(node, "text_id", buf, 128);
		if(0 == len) {
			continue;
		}
		len = get_tag_attr("TEXT", buf, "value", buf, 128);
		if(0 == len) {
			continue;
		}
		sprintf(buf, "btn%d=%s;", n, buf);
		append_string(args, buf, 256);
		n++;
	}

	new dialog = CreateNull(Disp2D(0));
	SetPos(dialog, 320.0, 120.0 + 260.0 * 0.5, 0.0, 0);
	AttachScript(dialog, _, "dialog", args);
	SetPubVar(dialog, "manager", Self());
	SetPubVar(dialog, "focus", focus_obj);
	SetPubVar(dialog, "select", choice);
	SetPubVar(dialog, "padhelp", buttons);
	SetPubVar(dialog, "width", 500.0);
	SetPubVar(dialog, "height", 260.0);
	SetPubVar(dialog, "red", red);
	SetPubVar(dialog, "green", green);
	SetPubVar(dialog, "blue", blue);
	SetPubVar(dialog, "bgcolor", 0);
	SetPubVar(dialog, "se_open", se_open);
	SetPubVar(dialog, "se_close", se_close);
	SetPubVar(dialog, "se_ok", ED_SE_DECIDE);
	SetPubVar(dialog, "se_cancel", ED_SE_CANCEL);
	SetPubVar(dialog, "se_cursor", ED_SE_CURSOR);
	if(wait_time > 0) {
		wait_ms(wait_time);
		SetPubVar(dialog, "canceled", 1); // closes the dialog
	}

	// Wait for the answer
	for(;;) {
		if(ScriptState(dialog) == SCRIPT_FINISHED) {
			break;
		}
		sleep;
	}

	choice = GetPubVar(dialog, "select");
	new canceled = GetPubVar(dialog, "canceled");
	if(canceled == 1) {
		choice = 1; // counts as "no"
	}
	choice = choice == -1 ? 1 : choice;
	Destroy(dialog);

	// Put the pad help back
	SetSystemParam(SYS_PADHELP, old_pad_help);
	SetSystemParamStr(SYS_STR_PADHELP_RR, old_circle);
	SetSystemParamStr(SYS_STR_PADHELP_RD, old_cross);
	SetSystemParamStr(SYS_STR_PADHELP_RU, old_triangle);
	SetSystemParamStr(SYS_STR_PADHELP_RL, old_square);
	return choice;
}

new g_focus;
new g_state = STATE_NONE;
new g_next_state = STATE_NONE; // opened by the next enter_state
new g_page;
new g_page_slide = SLIDE_IN_NONE; // how the next page slides in
new g_arrows[4]; // PAGE_ARROW_*
new g_show_prev; // the arrows of the log in page
new g_show_next;
new g_psbb_id[16];
new g_password[8];
new g_cursor; // the service in the menu
new g_service_id[256]; // the one to end
new g_service_menu; // the menu element
new g_game_id[64];
new g_has_services; // the menu is not empty
new g_service_chosen; // chosen with circle
new g_input_valid; // 1 lights the arrow to the next page
new g_info_error; // an error, told when the information page is left
new g_service_status; // not 0: the service cannot be used
new g_text[12288];

main()
{
	init_page();
	for(;;) {
		enter_state();
		update_state();
		sleep;
	}
}

init_page()
{
	new ret;

	SystemCommand(SYSCMD_WIPE_ON_FREE); // it holds passwords
	start_top_page(0); // clears the history
	if(0 == get_unload_bgp_arg()) {
		load_background("bg");
	}
	SetPos(Camera(0), 0.0, 0.0, 300.0, 0);
	LookAt(Camera(0), Scene(0), 0.0, 0.0, 0.0, 0, 0.0, 0.0, 0.0);
	g_focus = create_focus_plane2("focus");
	SetOptionI(g_focus, TAG("ZSRT"), ZSORT_OVERLAY);
	SetOptionF(g_focus, TAG("ZOFS"), -1.0);
	load_image_resources2();
	create_page_arrows(g_arrows);

	// The client of the shop server
	ret = edsClientInit(g_server_host, g_server_port);
	if(ret < 0) {
		printf("@@@@ Error : client init fail.\n");
		quit_page();
	}
	{
		new value[64];
		get_client_name(value, 64);
		edsClientSetStr(EDS_FIELD_CLIENT_NAME, value);
		get_client_version(value, 64);
		edsClientSetStr(EDS_FIELD_CLIENT_VERSION, value);
	}

	// The game, from the arguments
	get_game_id(g_game_id, 64);
	create_title("msged_buy_titlemenu_cancellation");
	g_next_state = STATE_CANCEL_START;
}

// Opens the page of a new state
enter_state()
{
	if(g_state == g_next_state) {
		return;
	}
	g_state = g_next_state;
	switch(g_state) {
		case STATE_CANCEL_START: {
			open_cancel_start_page();
		}
		case STATE_INFORMATION: {
			open_information_page();
		}
		case STATE_CERTIFICATE: {
			open_certificate_page();
		}
		case STATE_SELECT: {
			open_select_page();
		}
		case STATE_CONFIRM: {
			open_confirm_page();
		}
		case STATE_SEND_CONFIRM: {
			open_send_confirm_page();
		}
		case STATE_COMPLETE: {
			open_complete_page();
		}
		default: {
		}
	}
}

update_state()
{
	switch(g_state) {
		case STATE_CANCEL_START: {
			update_cancel_start_page();
		}
		case STATE_INFORMATION: {
			update_information_page();
		}
		case STATE_CERTIFICATE: {
			update_certificate_page();
		}
		case STATE_SELECT: {
			update_select_page();
		}
		case STATE_CONFIRM: {
			update_confirm_page();
		}
		case STATE_SEND_CONFIRM: {
			update_send_confirm_page();
		}
		case STATE_COMPLETE: {
			update_complete_page();
		}
		default: {
		}
	}
}

set_next_state(state)
{
	if(g_next_state == state) {
		g_state = STATE_NONE; // opens the same page again
	}
	g_next_state = state;
}

// Leaves for LINK_TOP, or where "retflag" says
quit_page()
{
	edsClientExit();
	kill_object(g_focus);
	new args[64];
	args = "";
	append_focus_arg(args, 64);
	load_page("LINK_TOP", args, 0);
}

// Asks whether to leave the page
ask_abort(play_cancel_se)
{
	new choice;

	if(play_cancel_se == 1) {
		play_se(ED_SE_CANCEL);
	}
	choice = pop_dialog(g_focus, "DIALOG_ABORT");
	if(0 == choice) { // yes
		quit_page();
	} else {
	}
}

fetch_information()
{
	new ret;

	ret = run_eds_request(EDS_REQ_GET_QUIT_INFO, "PAGE_SERVER_CONNECT", g_focus, g_arrows, 1);
	if(ret < 0) {
		if(ret == EDS_STATUS_ERROR) {
			g_info_error = ret; // told later
		} else {
			if(ret == EDS_CANCELED) { // cross was pressed
				set_next_state(STATE_CANCEL_START); // back to the first question
				return 0;
			}
			if(ret == EDS_NETWORK_ERROR) {
				pop_dialog(g_focus, "ERR_DIALOG_NETWORK_DISCONNECT");
				quit_page();
				return 0;
			}
			pop_dialog(g_focus, "ERR_DIALOG_ED_SYSTEM");
			quit_page();
			return 0;
		}
	}

	g_service_status = edsClientGetInt(QUIT_INFO_SERVICE_STATUS);
	ret = edsClientGetStr(QUIT_INFO_MESSAGE, g_text, 12288);
	set_text_value("mess_infomation", g_text);
	return 1;
}

// Logs in and gets the services that can be ended
fetch_services()
{
	new ret;

	edsClientSetStr(EDS_FIELD_GROUP_ID, g_game_id);
	edsClientSetStr(EDS_FIELD_AUTH_SYSTEM_ID, "001");
	edsClientSetStr(EDS_FIELD_AUTH_ID, g_psbb_id);
	edsClientSetStr(EDS_FIELD_AUTH_PASSWD, g_password);
	ret = run_eds_request(EDS_REQ_GET_QUIT_SERVICE, "PAGE_SERVER_CONNECT", g_focus, g_arrows, 1);
	if(ret < 0) {
		if(ret == EDS_CANCELED) {
			set_next_state(STATE_CERTIFICATE); // type the ID again
			return 0;
		}
		if(ret == EDS_NETWORK_ERROR) {
			pop_dialog(g_focus, "ERR_DIALOG_NETWORK_DISCONNECT");
		} else {
			pop_dialog(g_focus, "ERR_DIALOG_ED_SYSTEM");
		}
		quit_page();
		return 0;
	}

	ret = edsClientGetInt(QUIT_SERVICES_AUTH_STATUS);
	if(0 != ret) { // the ID is refused
		pop_dialog(g_focus, "ERR_DIALOG_AUTHNG");
		set_next_state(STATE_CERTIFICATE);
		g_page_slide = SLIDE_IN_LEFT;
		return 0;
	}

	new listed = build_service_menu();
	if(0 == listed) { // nothing to end
		pop_dialog(g_focus, "ERR_DIALOG_CANCEL_NOLIST");
		quit_page();
	}
	g_has_services = listed > 0 ? 1 : 0;
	return 1;
}

// Fills the menu of the services without an end
build_service_menu()
{
	new i;
	new listed;
	new count;
	new id[32];
	new parent[32];
	new buf[64];

	count = edsClientGetInt(QUIT_SERVICES_COUNT);
	if(0 != g_service_menu) { // the menu of the last log in
		domRemoveTag(g_service_menu);
		g_service_menu = 0;
	}
	g_service_menu = domAddTag(domRoot(), "menu");
	domSetData(g_service_menu, "id", "menu_cancel");
	for(i = 0; i < count; i++) {
		if(edsClientEnter(i) < 0) {
			continue;
		}
		edsClientGetStr(SERVICE_END_DATE, g_text, 12288);
		if(0 != strncmp(g_text, "9999", 4)) { // it ends by itself
			edsClientLeave();
			continue;
		}
		edsClientGetStr(SERVICE_SERVICE_ID, id, 32);
		edsClientGetStr(SERVICE_PARENT_SERVICE_ID, parent, 32);
		new is_child;
		is_child = 0;
		if(0 == strcmp(id, parent)) { // its own parent
		} else {
			is_child = 1; // goes under another service
		}
		new item = domAddTag(g_service_menu, "item");
		edsClientGetStr(SERVICE_SERVICE_ID, g_text, 12288);
		domSetData(item, "id", g_text);
		g_text = "";
		if(is_child == 1) { // indented under its parent
			append_string(g_text, "  ", 12288);
			get_tag_attr("TEXT", "msged_buy_service_select_dott", "value", buf, 64);
			append_string(g_text, buf, 12288);
		}

		edsClientGetStr(SERVICE_NAME, buf, 64);
		append_string(g_text, buf, 12288);
		domSetData(item, "value", g_text);
		edsClientGetStr(SERVICE_NAME, g_text, 12288);
		domSetData(item, "name", g_text);
		edsClientGetStr(SERVICE_PARENT_SERVICE_ID, g_text, 12288);
		domSetData(item, "parent", g_text);
		edsClientGetStr(SERVICE_START_DATE, g_text, 12288);
		domSetData(item, "startdate", g_text); // not read, as the next
		edsClientGetStr(SERVICE_END_DATE, g_text, 12288);
		domSetData(item, "enddate", g_text);
		listed++;
		edsClientLeave();
	}

	return listed;
}

send_cancel()
{
	new ret;

	close_ed_page(g_page, g_focus, SLIDE_OUT_NONE);
	edsClientSetStr(EDS_FIELD_SERVICE_ID, g_service_id);
	edsClientSetStr(EDS_FIELD_AUTH_SYSTEM_ID, "001");
	edsClientSetStr(EDS_FIELD_AUTH_ID, g_psbb_id);
	edsClientSetStr(EDS_FIELD_AUTH_PASSWD, g_password);
	ret = run_eds_request(EDS_REQ_QUIT_SERVICE, "PAGE_SERVER_CONNECT", g_focus, g_arrows, 0);
	if(ret < 0) {
		if(ret == EDS_NETWORK_ERROR) {
			pop_dialog(g_focus, "ERR_DIALOG_NETWORK_DISCONNECT");
		} else {
			pop_dialog(g_focus, "ERR_DIALOG_ED_SYSTEM");
		}
		quit_page();
		return;
	}

	ret = edsClientGetInt(QUIT_SERVICE_QUIT_STATUS);
	if(0 != ret) {
		pop_dialog(g_focus, "ERR_DIALOG_SERVICE_NG");
		quit_page();
		return;
	}

	set_next_state(STATE_COMPLETE); // ended
	return;
}

open_cancel_start_page()
{
	g_text = "";
	g_page = open_ed_page("PAGE_CANCEL_START", g_focus, g_page_slide, g_text);
	update_page_arrows(g_arrows, 0, 0, 1, 1);
}

update_cancel_start_page()
{
	new msg;
	new a;
	new b;
	new c;
	new id[64];
	new choice = -1;

	// "FOCS" direction; "PUSH" _, button; "PARM"
	while(RecvMessage(msg, a, b, c)) {
		if(msg == TAG("FOCS")) {
			SendMessage(g_page, TAG("FOCS"), TAG("FOUT"), 0, 0, 0);
			if(a == TAG("RIGT")) {
			}
			if(IsValidObject(g_page) == 1) { // still open: gets the focus back
				SendMessage(g_page, TAG("FOCS"), TAG("RTRN"), 0, 0, 0);
			}
		} else if(msg == TAG("PUSH")) {
			SendMessage(g_page, TAG("FOCS"), TAG("FOUT"), 0, 0, 0);
			if(b == TAG("RRGT")) { // circle
				if(0 == choice) { // the first button
					close_ed_page(g_page, g_focus, SLIDE_OUT_NONE);
					new fetched = fetch_information(); // sets the page itself when it fails
					if(fetched == 1) {
						set_next_state(STATE_INFORMATION);
					} else {
					}
				}
			} else if(b == TAG("RDWN")) { // cross
				play_se(ED_SE_CANCEL);
				quit_page();
			}
			if(IsValidObject(g_page) == 1) {
				SendMessage(g_page, TAG("FOCS"), TAG("RTRN"), 0, 0, 0);
			}
		} else if(msg == TAG("PARM")) { // then "ID" item, "VAL" its button
			wait_message_str(TAG("ID"), id, 64);
			if(0 == strcmp("item0", id)) {
				wait_message(TAG("VAL"), a);
				choice = a;
			}
		}
	}
}

open_information_page()
{
	g_text = "";
	g_page = open_ed_page("PAGE_INFOMATION", g_focus, g_page_slide, g_text);
	update_page_arrows(g_arrows, 0, 1, 1, 1);
}

update_information_page()
{
	new msg;
	new a;
	new b;
	new c;

	// "FOCS" direction; "PUSH" _, button
	while(RecvMessage(msg, a, b, c)) {
		SendMessage(g_page, TAG("FOCS"), TAG("FOUT"), 0, 0, 0); // no input while it is handled
		if(msg == TAG("FOCS")) {
			if(a == TAG("RIGT")) {
				close_ed_page(g_page, g_focus, SLIDE_OUT_LEFT);
				if(0 != g_info_error) { // fetch_information has failed
					pop_dialog(g_focus, "ERR_DIALOG_ED_SYSTEM");
					quit_page();
				}
				if(0 != g_service_status) { // cannot go on
					pop_dialog(g_focus, "ERR_DIALOG_SERVICE_NG");
					quit_page();
				}
				set_next_state(STATE_CERTIFICATE);
				g_page_slide = SLIDE_IN_RIGHT;
			}
		} else if(msg == TAG("PUSH")) {
			if(b == TAG("RRGT")) {
			} else if(b == TAG("RDWN")) { // cross
				play_se(ED_SE_CANCEL);
				quit_page();
			}
		}

		if(IsValidObject(g_page) == 1) { // still open: gets the focus back
			SendMessage(g_page, TAG("FOCS"), TAG("RTRN"), 0, 0, 0);
		}
	}
}

open_certificate_page()
{
	sprintf(g_text, "psbbid=%s;password=%s;", g_psbb_id, g_password);
	g_page = open_ed_page("PAGE_CERTIFICATE", g_focus, g_page_slide, g_text);
	g_show_prev = 1;
	g_show_next = 1;
	update_page_arrows(g_arrows, g_show_prev, g_show_next, g_input_valid, 1);
}

update_certificate_page()
{
	new msg;
	new a;
	new b;
	new c;
	new name[64];

	// "PARM" name, then its value
	while(RecvMessageStr(msg, name, 64)) {
		if(msg == TAG("PARM")) {
			if(0 == strcmp("psbbid", name)) {
				wait_message_str(TAG("STR"), g_psbb_id, 16);
				g_input_valid = is_id_input_valid(); // lights the arrow or not
				update_page_arrows(g_arrows, g_show_prev, g_show_next, g_input_valid, 1);
			} else if(0 == strcmp("password", name)) {
				wait_message_str(TAG("STR"), g_password, 8);
				g_input_valid = is_id_input_valid();
				update_page_arrows(g_arrows, g_show_prev, g_show_next, g_input_valid, 1);
			}
		}
	}

	// "FOCS" direction; "PUSH" _, button
	while(RecvMessage(msg, a, b, c)) {
		SendMessage(g_page, TAG("FOCS"), TAG("FOUT"), 0, 0, 0);
		if(msg == TAG("FOCS")) {
			if(a == TAG("RIGT")) {
				if(g_input_valid == 1) { // well typed
					close_ed_page(g_page, g_focus, SLIDE_OUT_LEFT);
					new fetched = fetch_services(); // sets the page itself when it fails
					if(fetched == 1) {
						set_next_state(STATE_SELECT);
						g_page_slide = SLIDE_IN_RIGHT;
					} else {
					}
				}
			} else if(a == TAG("LEFT")) {
				close_ed_page(g_page, g_focus, SLIDE_OUT_RIGHT);
				g_page_slide = SLIDE_IN_LEFT;
				set_next_state(STATE_INFORMATION);
			}
		} else if(msg == TAG("PUSH")) {
			if(b == TAG("RRGT")) {
			} else if(b == TAG("RDWN")) {
				ask_abort(1);
			}
		}

		if(IsValidObject(g_page) == 1) {
			SendMessage(g_page, TAG("FOCS"), TAG("RTRN"), 0, 0, 0);
		}
	}
}

is_id_input_valid()
{
	if(0 == is_valid_psbb_id(g_psbb_id)) {
		return 0;
	}
	if(0 == is_valid_password(g_password)) {
		return 0;
	}
	return 1;
}

open_select_page()
{
	{
		// The cursor goes back to the last choice
		new node;
		node = find_child_tag2(domRoot(), "page", "id", "PAGE_SELECT");
		node = find_child_tag2(node, "item", "id", "item0");
		domRemoveData(node, "current");
		sprintf(g_text, "%d", g_cursor);
		domSetData(node, "current", g_text);
	}
	g_text = "";
	g_page = open_ed_page("PAGE_SELECT", g_focus, g_page_slide, g_text);
	g_service_chosen = 0; // until circle is pressed
	update_page_arrows(g_arrows, 1, g_has_services, g_service_chosen, 1);
}

update_select_page()
{
	new msg;
	new a;
	new b;
	new c;

	// "FOCS" direction; "PUSH" row, button
	while(RecvMessage(msg, a, b, c)) {
		SendMessage(g_page, TAG("FOCS"), TAG("FOUT"), 0, 0, 0);
		if(msg == TAG("FOCS")) {
			if(a == TAG("RIGT")) {
				if(g_has_services == 1 && g_service_chosen == 1) { // one is chosen
					new has_children = has_child_services(g_cursor);
					if(has_children == 1) { // those under it must end first
						pop_dialog(g_focus, "ERR_DIALOG_CANCEL_CONNECTION_SERVICE");
					} else {
						new item = find_nth_child_tag(g_service_menu, "item", g_cursor);
						domGetData(item, "id", g_service_id, 256);
						close_ed_page(g_page, g_focus, SLIDE_OUT_LEFT);
						g_page_slide = SLIDE_IN_RIGHT;
						set_next_state(STATE_CONFIRM);
					}
				}
			} else if(a == TAG("LEFT")) {
				close_ed_page(g_page, g_focus, SLIDE_OUT_RIGHT);
				g_page_slide = SLIDE_IN_LEFT;
				set_next_state(STATE_CERTIFICATE);
			}
		} else if(msg == TAG("PUSH")) {
			if(b == TAG("RRGT")) {
				g_cursor = a;
				g_service_chosen = 1;
				update_page_arrows(g_arrows, 1, g_has_services, g_service_chosen, 1);
			} else if(b == TAG("RDWN")) {
				ask_abort(1);
			}
		}

		if(IsValidObject(g_page) == 1) {
			SendMessage(g_page, TAG("FOCS"), TAG("RTRN"), 0, 0, 0);
		}
	}
}

has_child_services(index)
{
	new id[32];
	new parent[32];
	new item;

	item = find_nth_child_tag(g_service_menu, "item", index);
	domGetData(item, "id", id, 32);
	domGetData(item, "parent", parent, 32);
	if(0 != strcmp(id, parent)) { // under another one itself
		return 0;
	}

	// Look for one under it
	for(item = domNext(item, g_any_next2); item; item = domNext(item, g_any_next2)) {
		domGetTagName(item, parent, 32);
		if(0 != strcmp("item", parent)) {
			continue;
		}
		domGetData(item, "parent", parent, 32);
		if(0 == strcmp(id, parent)) {
			return 1;
		}
	}

	return 0;
}

open_confirm_page()
{
	new line[64];
	new name[64];

	g_text = "";
	new item = find_nth_child_tag(g_service_menu, "item", g_cursor);
	if(0 != item) {
		domGetData(item, "name", name, 64);
	}
	get_tag_attr("TEXT", "msged_buy_contents_service_name", "value", line, 64);
	sprintf(line, line, name);
	sprintf(g_text, "service=%s", line);
	g_page = open_ed_page("PAGE_CONFIRM", g_focus, g_page_slide, g_text);
	update_page_arrows(g_arrows, 1, 1, 1, 1);
}

update_confirm_page()
{
	new msg;
	new a;
	new b;
	new c;

	// "FOCS" direction; "PUSH" _, button
	while(RecvMessage(msg, a, b, c)) {
		SendMessage(g_page, TAG("FOCS"), TAG("FOUT"), 0, 0, 0);
		if(msg == TAG("FOCS")) {
			if(a == TAG("RIGT")) {
				close_ed_page(g_page, g_focus, SLIDE_OUT_LEFT);
				g_page_slide = SLIDE_IN_RIGHT;
				set_next_state(STATE_SEND_CONFIRM);
			} else if(a == TAG("LEFT")) {
				close_ed_page(g_page, g_focus, SLIDE_OUT_RIGHT);
				g_page_slide = SLIDE_IN_LEFT;
				set_next_state(STATE_SELECT);
			}
		} else if(msg == TAG("PUSH")) {
			if(b == TAG("RRGT")) {
			} else if(b == TAG("RDWN")) {
				ask_abort(1);
			}
		}

		if(IsValidObject(g_page) == 1) {
			SendMessage(g_page, TAG("FOCS"), TAG("RTRN"), 0, 0, 0);
		}
	}
}

open_send_confirm_page()
{
	g_text = "";
	g_page = open_ed_page("PAGE_SEND_CONFIRM", g_focus, g_page_slide, g_text);
	update_page_arrows(g_arrows, 1, 0, 1, 1);
}

update_send_confirm_page()
{
	new msg;
	new a;
	new b;
	new c;
	new id[64];
	new choice = -1;

	// "FOCS" direction; "PUSH" _, button; "PARM"
	while(RecvMessage(msg, a, b, c)) {
		if(msg == TAG("FOCS")) {
			SendMessage(g_page, TAG("FOCS"), TAG("FOUT"), 0, 0, 0);
			if(a == TAG("RIGT")) {
			} else if(a == TAG("LEFT")) {
				close_ed_page(g_page, g_focus, SLIDE_OUT_RIGHT);
				g_page_slide = SLIDE_IN_LEFT;
				set_next_state(STATE_CONFIRM);
			}
			if(IsValidObject(g_page) == 1) { // still open: gets the focus back
				SendMessage(g_page, TAG("FOCS"), TAG("RTRN"), 0, 0, 0);
			}
		} else if(msg == TAG("PUSH")) {
			SendMessage(g_page, TAG("FOCS"), TAG("FOUT"), 0, 0, 0);
			if(b == TAG("RRGT")) { // circle
				if(0 == choice) { // the first button
					new answer = pop_dialog(g_focus, "DIALOG_SEND_CONFIRM");
					if(0 == answer) { // yes
						send_cancel();
					} else {
						ask_abort(0);
					}
				}
			} else if(b == TAG("RDWN")) { // cross
				ask_abort(1);
			}
			if(IsValidObject(g_page) == 1) {
				SendMessage(g_page, TAG("FOCS"), TAG("RTRN"), 0, 0, 0);
			}
		} else if(msg == TAG("PARM")) { // then "ID" item, "VAL" its button
			wait_message_str(TAG("ID"), id, 64);
			if(0 == strcmp("item0", id)) {
				wait_message(TAG("VAL"), a);
				choice = a;
			}
		}
	}
}

open_complete_page()
{
	new item = find_nth_child_tag(g_service_menu, "item", g_cursor);

	if(0 != item) {
		domGetData(item, "name", g_text, 12288);
	}
	sprintf(g_text, "service=%s", g_text);
	g_page = open_ed_page("PAGE_COMPLETE", g_focus, g_page_slide, g_text);
	update_page_arrows(g_arrows, 0, 0, 1, 1);
	play_se(ED_SE_COMPLETE);
}

update_complete_page()
{
	new msg;
	new a;
	new b;
	new c;

	// "PUSH" _, button
	while(RecvMessage(msg, a, b, c)) {
		SendMessage(g_page, TAG("FOCS"), TAG("FOUT"), 0, 0, 0);
		if(msg == TAG("FOCS")) {
		} else if(msg == TAG("PUSH")) {
			if(b == TAG("RRGT")) {
			} else if(b == TAG("RDWN")) {
				quit_page();
			}
		}

		if(IsValidObject(g_page) == 1) {
			SendMessage(g_page, TAG("FOCS"), TAG("RTRN"), 0, 0, 0);
		}
	}
}
