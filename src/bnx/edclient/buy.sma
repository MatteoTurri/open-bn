// /opt0/bn/script/edclient/buy.bnx: Small 2.1.0, sc -d0 -t0 -\ -C+ -P+ -;+ -iinclude
// The shop of the paid services of a game: log in, service, charge, agreement and payment

#include <core>
#include <bn>

#pragma dynamic 1280

#include "edpage.inc"

// g_state: the page shown
const STATE_BUY_INFORMATION = 0;
const STATE_SERVICE_INFORMATION = 1;
const STATE_CERTIFICATE = 2;
const STATE_EVERYTIME_EXPLAIN = 3;
const STATE_REGULAR_EXPLAIN = 4;
const STATE_SELECT_SERVICE = 5;
const STATE_SERVICE_DETAIL = 6;  // of a service bought before
const STATE_AGREEMENT = 7;
const STATE_SELECT_CHARGE = 8;
const STATE_SELECT_PAYMENT = 9;
const STATE_CONTENTS = 10;       // the order, paid by card
const STATE_CONFIRM = 11;
const STATE_WM_CONTENTS = 12;    // the order, paid with WebMoney
const STATE_WM_CONFIRM = 13;
const STATE_SCRATCH_NO = 14;
const STATE_ADD_SCRATCH_NO = 15; // one more number
const STATE_REGIST_NOTICE = 16;  // before a card is typed
const STATE_CARD = 17;
const STATE_CARD_REINPUT = 18;   // refused: typed again
const STATE_SECURITY_CODE = 19;
const STATE_CODE_REINPUT = 20;   // typed again
const STATE_COMPLETE = 21;       // the receipt
const STATE_NONE = 22;           // no page

// g_payment: the ids of the server
const PAYMENT_REGISTERED_CARD = 0; // the card of the member
const PAYMENT_CARD = 1;            // a card typed now
const PAYMENT_PSBB_ID = 2;         // never offered
const PAYMENT_WEBMONEY = 3;        // scratch numbers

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

#include "text.inc"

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
new g_arg_ret[] = "ret"; // the page to go back to
new g_arg_retarg[] = "retarg";
new g_arg_retflag[] = "retflag"; // RETFLAG_*
new g_arg_game_ver[] = "GameVer";
new g_arg_game_id[] = "GameID";
new g_arg_game_passwd[] = "GamePasswd";
new g_arg_given_name[] = "givenname";
new g_arg_family_name[] = "familyname";
new g_arg_birthday[] = "birthday"; // YYYYMMDD
new g_arg_zipcode[] = "zipcode";
new g_arg_sex[] = "sex"; // 0 male, 1 female
new g_arg_mail_addr[] = "mailaddr";
new g_arg_mail_hope[] = "mailhope"; // 1 wants the mail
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
new g_default_period[] = "200201"; // YYYYMM, until the server gives its date

#include "edsreq.inc"

#include "validate.inc"

#include "pfs.inc"

#include "card.inc"

new g_no_inquiry_head[1]; // empty: the inquiry ID is too short
new g_no_inquiry_tail[1];

// Up to 16 letters, digits and signs
is_valid_scratch_no(scratch_no[])
{
	new i;
	new c;
	new len;

	len = strlen(scratch_no);
	if(!(len > 0 && len <= 16)) {
		return 0;
	}
	for(i = 0; scratch_no{i}; i++) {
		c = scratch_no{i};
		if(c == 'I' || c == 'O' || c == 'l') { // look like 1 and 0
			return 0;
		}
		if(c == '@' || c == '$' || c == '#' || c == '-' || c == '*') { // the signs allowed
			continue;
		}
		if(c >= '0' && c <= '9') {
			continue;
		}
		if((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z')) {
			continue;
		}
		return 0; // not allowed
	}

	return 1;
}

#include "date.inc"

// Splits an inquiry ID into two groups of 4
split_inquiry_id(inquiry_id[], head[], tail[], head_max, tail_max)
{
	if(strlen(inquiry_id) < 8) { // too short: both empty
		copy_string(head, g_no_inquiry_head, head_max);
		copy_string(tail, g_no_inquiry_tail, tail_max);
		return;
	}
	copy_substring(head, 0, inquiry_id, 0, 4, head_max);
	copy_substring(tail, 0, inquiry_id, 4, 4, tail_max);
}

#include "fileop.inc"

// No game without the arguments
new g_default_game_id[1];
new g_default_game_passwd[1];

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

get_game_passwd(game_passwd[], maxlen)
{
	new found;
	found = GetArg(g_arg_game_passwd, game_passwd, maxlen);
	if(0 == found) {
		copy_string(game_passwd, g_default_game_passwd, maxlen);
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

new g_focus; // the focus plane
new g_state = STATE_NONE;
new g_next_state = STATE_NONE; // opened by the next enter_state
new g_page; // the page that is open
new g_page_slide = SLIDE_IN_NONE; // how the next page slides in
new g_arrows[4]; // PAGE_ARROW_*
new g_show_prev; // the arrows of the log in page
new g_show_next;
new g_psbb_id[16];
new g_password[8];
new g_card_number[5];
new g_card_period[2]; // YYYYMM
new g_scratch_no[64];
new g_security_code[2];

// What the user has chosen
new g_service_id[64];
new g_service_name[64];
new g_charge_id[64];
new g_charge_kind = -1; // 0: offer to register the card, 1: only tell it is
new g_charge_name[64]; // as in the menu
new g_price; // with the tax
new g_payment = -1; // PAYMENT_*

// From the server with the order
new g_order_id[64]; // the receipt number
new g_expire_date[64]; // YYYYMMDD, "9999..." without an end
new g_wm_session_id[64]; // a payment that needs more numbers

// From the server with the payment
new g_inquiry_id[64];
new g_ticket[64]; // not read
new g_card_regist_status; // 0: the member has a registered card
new g_need_security_code; // the card needs its security code
new g_service_cursor; // the item in its menu
new g_has_services; // the menu is not empty
new g_service_chosen; // chosen with circle
new g_charge_cursor;
new g_has_charges;
new g_charge_chosen;
new g_payment_cursor;
new g_has_payments;
new g_payment_chosen;

// The menu elements
new g_service_menu;
new g_charge_menu;
new g_payment_menu;
new g_retry_count; // payments refused, 5 at most
new g_card_typed; // offer to register it

// 1 lights the arrow to the next page
new g_input_valid;
new g_card_valid;
new g_security_code_valid;
new g_scratch_no_valid;
new g_game_id[64];
new g_game_passwd[64];
new g_info_error; // an error, told when the information page is left
new g_group_status; // not 0: the game is refused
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
	get_game_passwd(g_game_passwd, 64);
	copy_string(g_card_period, g_default_period, 2);
	create_title("msged_buy_titlemenu_buy");
	fetch_information();
	g_next_state = STATE_BUY_INFORMATION;
}

// Opens the page of a new state
enter_state()
{
	if(g_state == g_next_state) {
		return;
	}
	g_state = g_next_state;
	switch(g_state) {
		case STATE_BUY_INFORMATION: {
			open_buy_information_page();
		}
		case STATE_SERVICE_INFORMATION: {
			open_service_information_page();
		}
		case STATE_CERTIFICATE: {
			open_certificate_page();
		}
		case STATE_EVERYTIME_EXPLAIN: {
			open_everytime_explain_page();
		}
		case STATE_REGULAR_EXPLAIN: {
			open_regular_explain_page();
		}
		case STATE_SELECT_SERVICE: {
			open_select_service_page();
		}
		case STATE_SERVICE_DETAIL: {
			open_service_detail_page();
		}
		case STATE_AGREEMENT: {
			open_agreement_page();
		}
		case STATE_SELECT_CHARGE: {
			open_select_charge_page();
		}
		case STATE_SELECT_PAYMENT: {
			open_select_payment_page();
		}
		case STATE_CONTENTS: {
			open_contents_page();
		}
		case STATE_CONFIRM: {
			open_confirm_page();
		}
		case STATE_WM_CONTENTS: {
			open_wm_contents_page();
		}
		case STATE_WM_CONFIRM: {
			open_wm_confirm_page();
		}
		case STATE_SCRATCH_NO: {
			open_scratch_no_page();
		}
		case STATE_ADD_SCRATCH_NO: {
			open_add_scratch_no_page();
		}
		case STATE_REGIST_NOTICE: {
			open_regist_notice_page();
		}
		case STATE_CARD: {
			open_card_page();
		}
		case STATE_CARD_REINPUT: {
			open_card_reinput_page();
		}
		case STATE_SECURITY_CODE: {
			open_security_code_page();
		}
		case STATE_CODE_REINPUT: {
			open_code_reinput_page();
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
		case STATE_BUY_INFORMATION: {
			update_buy_information_page();
		}
		case STATE_SERVICE_INFORMATION: {
			update_service_information_page();
		}
		case STATE_CERTIFICATE: {
			update_certificate_page();
		}
		case STATE_EVERYTIME_EXPLAIN: {
			update_everytime_explain_page();
		}
		case STATE_REGULAR_EXPLAIN: {
			update_regular_explain_page();
		}
		case STATE_SELECT_SERVICE: {
			update_select_service_page();
		}
		case STATE_SERVICE_DETAIL: {
			update_service_detail_page();
		}
		case STATE_AGREEMENT: {
			update_agreement_page();
		}
		case STATE_SELECT_CHARGE: {
			update_select_charge_page();
		}
		case STATE_SELECT_PAYMENT: {
			update_select_payment_page();
		}
		case STATE_CONTENTS: {
			update_contents_page();
		}
		case STATE_CONFIRM: {
			update_confirm_page();
		}
		case STATE_WM_CONTENTS: {
			update_wm_contents_page();
		}
		case STATE_WM_CONFIRM: {
			update_wm_confirm_page();
		}
		case STATE_SCRATCH_NO: {
			update_scratch_no_page();
		}
		case STATE_ADD_SCRATCH_NO: {
			update_add_scratch_no_page();
		}
		case STATE_REGIST_NOTICE: {
			update_regist_notice_page();
		}
		case STATE_CARD: {
			update_card_page();
		}
		case STATE_CARD_REINPUT: {
			update_card_reinput_page();
		}
		case STATE_SECURITY_CODE: {
			update_security_code_page();
		}
		case STATE_CODE_REINPUT: {
			update_code_reinput_page();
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

// The lines of the order, as arguments of its page
build_contents_args(args[], maxlen)
{
	new line[64];
	new value[64];
	new year_text[8];
	new month_text[8];
	new day_text[8];

	copy_string(args, "", maxlen);

	// The service
	get_tag_attr("TEXT", "msged_buy_contents_service_name", "value", line, 64);
	sprintf(line, line, g_service_name); // the text is the format
	sprintf(line, "name=%s;", line);
	append_string(args, line, maxlen);

	// The charge
	get_tag_attr("TEXT", "msged_buy_contents_service", "value", line, 64);
	sprintf(line, line, g_charge_name);
	sprintf(line, "service=%s;", line);
	append_string(args, line, maxlen);

	// The payment
	switch(g_payment) {
		case PAYMENT_REGISTERED_CARD: {
			get_tag_attr("TEXT", "msged_buy_payment_select_creditcard_registration", "value", value, 64);
		}
		case PAYMENT_CARD: {
			get_tag_attr("TEXT", "msged_buy_payment_select_creditcard", "value", value, 64);
		}
		case PAYMENT_PSBB_ID: {
		}
		case PAYMENT_WEBMONEY: {
			get_tag_attr("TEXT", "msged_buy_payment_select_webmoney", "value", value, 64);
		}
		default: {
		}
	}

	get_tag_attr("TEXT", "msged_buy_contents_payment", "value", line, 64);
	sprintf(line, line, value);
	sprintf(line, "payment=%s;", line);
	append_string(args, line, maxlen);

	// The price
	get_tag_attr("TEXT", "msged_buy_contents_charge", "value", line, 64);
	sprintf(value, "%d", g_price);
	sprintf(line, line, value);
	sprintf(line, "price=%s;", line);
	append_string(args, line, maxlen);
	if(0 == strncmp(g_expire_date, "9999", 4)) { // no end
		get_tag_attr("TEXT", "msged_servicelist_endless_period", "value", value, 64);
	} else {
		get_tag_attr("TEXT", "msged_servicelist_number_data", "value", line, 64);
		split_date(g_expire_date, year_text, month_text, day_text, 8, 8, 8);
		sprintf(value, line, atoi(year_text), atoi(month_text), atoi(day_text));
	}

	// The end of the service
	get_tag_attr("TEXT", "msged_buy_contents_expire", "value", line, 64);
	sprintf(line, line, value);
	sprintf(line, "expire=%s;", line);
	append_string(args, line, maxlen);
}

fetch_information()
{
	new ret;

	edsClientSetStr(EDS_FIELD_GROUP_ID, g_game_id); // a group is a game
	edsClientSetStr(EDS_FIELD_GROUP_PASSWD, g_game_passwd);
	ret = run_eds_request(EDS_REQ_GET_GROUP_INFO, "PAGE_SERVER_CONNECT", g_focus, g_arrows, 1);
	if(ret < 0) {
		if(ret == EDS_STATUS_ERROR) {
			g_info_error = ret; // told later
		} else {
			if(ret == EDS_CANCELED) { // cross was pressed
				quit_page();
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

	g_group_status = edsClientGetInt(GROUP_INFO_GROUP_AUTH_STATUS);
	g_service_status = edsClientGetInt(GROUP_INFO_SERVICE_STATUS);

	// The texts of the two information pages
	ret = edsClientGetStr(GROUP_INFO_MESSAGE, g_text, 12288);
	set_text_value("mess_buy_infomation", g_text);
	ret = edsClientGetStr(GROUP_INFO_SG_MESSAGE, g_text, 12288);
	set_text_value("mess_service_infomation", g_text);
	return 1;
}

// Logs in and gets the services of the game
fetch_services()
{
	new ret;

	edsClientSetStr(EDS_FIELD_GROUP_ID, g_game_id);
	edsClientSetStr(EDS_FIELD_GROUP_PASSWD, g_game_passwd);
	edsClientSetStr(EDS_FIELD_AUTH_SYSTEM_ID, "001");
	edsClientSetStr(EDS_FIELD_AUTH_ID, g_psbb_id);
	edsClientSetStr(EDS_FIELD_AUTH_PASSWD, g_password);
	ret = run_eds_request(EDS_REQ_AUTH_GROUP, "PAGE_SERVER_CONNECT", g_focus, g_arrows, 1);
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

	ret = edsClientGetInt(AUTH_GROUP_GROUP_AUTH_STATUS);
	if(0 != ret) { // the game is refused
		pop_dialog(g_focus, "ERR_DIALOG_GROUP_AUTHNG");
		quit_page();
		return 0;
	}

	ret = edsClientGetInt(AUTH_GROUP_PURCHASE_STATUS);
	if(0 != ret) { // the purchase is refused
		pop_dialog(g_focus, "ERR_DIALOG_BUY_NG");
		quit_page();
		return 0;
	}

	ret = edsClientGetInt(AUTH_GROUP_AUTH_STATUS);
	if(0 != ret) { // the ID is refused
		pop_dialog(g_focus, "ERR_DIALOG_AUTHNG");
		set_next_state(STATE_CERTIFICATE);
		g_page_slide = SLIDE_IN_LEFT;
		return 0;
	}

	ret = edsClientGetInt(AUTH_GROUP_COUNT);
	if(ret <= 0) {
		pop_dialog(g_focus, "ERR_DIALOG_NO_SERVICE");
		quit_page();
		return 0;
	}

	new listed = build_service_menu();
	g_has_services = listed > 0 ? 1 : 0;
	if(0 == listed) { // none can be shown
		pop_dialog(g_focus, "ERR_DIALOG_NOLIST");
		quit_page();
		return 0;
	}

	return 1;
}

// Fills the menu of the services; returns how many it has
build_service_menu()
{
	new i;
	new listed;
	new count;
	new status;
	new id[32];
	new parent[32];
	new buf[64];
	new end_date[64];
	new item;
	new icon;
	new endless;
	new is_child;
	new len;

	count = edsClientGetInt(AUTH_GROUP_COUNT);
	if(0 != g_service_menu) { // the menu of the last log in
		domRemoveTag(g_service_menu);
		g_service_menu = 0;
	}
	g_service_menu = domAddTag(domRoot(), "menu");
	domSetData(g_service_menu, "id", "select_service");
	for(i = 0; i < count; i++) {
		if(edsClientEnter(i) < 0) {
			continue;
		}
		status = edsClientGetInt(SERVICE_SERVICE_STATUS);
		if(status < 0 || status > SERVICE_STATUS_BOUGHT) {
			printf("@@@@ [SCE_SERVICE_STATUS] Unknow status : [%d]\n", status);
			edsClientLeave();
			continue;
		}

		if(status == SERVICE_STATUS_UNLISTED) {
			edsClientLeave();
			continue;
		}
		edsClientGetStr(SERVICE_END_DATE, end_date, 64);
		endless = 0;
		if(0 == strncmp(end_date, "9999", 4)) { // no end
			endless = 1;
		}
		edsClientGetStr(SERVICE_SERVICE_ID, id, 32);
		edsClientGetStr(SERVICE_PARENT_SERVICE_ID, parent, 32);
		is_child = 0;
		if(0 == strcmp(id, parent)) { // its own parent
		} else {
			is_child = 1; // goes under another service
		}

		// A new one needs its parent: look for it in the menu
		if(SERVICE_STATUS_NEW == status && is_child == 1) {
			for(item = domFirstChild(g_service_menu, g_any_child2); item; item = domNext(item, g_any_next2)) {
				domGetTagName(item, buf, 64);
				if(0 != strcmp("item", buf)) {
					continue;
				}
				len = domGetData(item, "id", buf, 64);
				if(0 == len) {
					continue;
				}
				if(0 != strcmp(parent, buf)) {
					continue;
				}
				len = domGetData(item, "parent", buf, 64);
				if(0 == len) {
					continue;
				}
				if(0 != strcmp(parent, buf)) {
					continue;
				}
				break;
			}

			// NOTE: bug: item is 0 without the parent, and the script stops
			domGetData(item, "status", buf, 64);
			if(SERVICE_STATUS_BOUGHT != atoi(buf)) { // the parent is not bought
				edsClientLeave();
				continue;
			}
		}

		if(status == SERVICE_STATUS_BOUGHT && endless == 1 && is_child == 1) { // bought for good
			edsClientLeave();
			continue;
		}
		item = domAddTag(g_service_menu, "item");
		edsClientGetStr(SERVICE_SERVICE_ID, buf, 64);
		domSetData(item, "id", buf);
		if(status == SERVICE_STATUS_BOUGHT && endless == 1 && 0 == is_child) {
			domSetData(item, "enable", "false"); // shown, but cannot be chosen
		} else {
			domSetData(item, "enable", "true");
		}
		g_text = "";
		append_string(g_text, "            ", 12288); // the room of the icons
		if(is_child == 1) { // indented under its parent
			append_string(g_text, "  ", 12288);
			get_tag_attr("TEXT", "msged_buy_service_select_dott", "value", buf, 64);
			append_string(g_text, buf, 12288);
		}

		edsClientGetStr(SERVICE_NAME, buf, 64);
		append_string(g_text, buf, 12288);
		domSetData(item, "value", g_text);
		domSetData(item, "name", buf);
		sprintf(buf, "%d", status);
		domSetData(item, "status", buf);
		edsClientGetStr(SERVICE_END_DATE, buf, 64);
		domSetData(item, "enddate", buf);
		edsClientGetStr(SERVICE_PARENT_SERVICE_ID, buf, 64);
		domSetData(item, "parent", buf);
		edsClientGetStr(SERVICE_TICKET, buf, 64);
		domSetData(item, "ticket", buf);
		domSetData(item, "pad_ru", "enable"); // triangle shows the details
		if(SERVICE_STATUS_NEW == status) {
			domSetData(item, "pad_ru", "disable"); // no details yet
			icon = domAddTag(item, "plane");
			domSetData(icon, "x", "16");
			domSetData(icon, "img_id", "IMG_ICON_NEW");
		} else if(status == SERVICE_STATUS_BOUGHT && endless == 1 && 0 == is_child) {
			icon = domAddTag(item, "plane");
			domSetData(icon, "x", "48");
			domSetData(icon, "img_id", "IMG_ICON_ALREADY");
		} else if(status == SERVICE_STATUS_BOUGHT && 0 == endless) { // can be bought again
			icon = domAddTag(item, "plane");
			domSetData(icon, "x", "16");
			domSetData(icon, "img_id", "IMG_ICON_ADD");
			icon = domAddTag(item, "plane");
			domSetData(icon, "x", "48");
			domSetData(icon, "img_id", "IMG_ICON_ALREADY");
		}

		edsClientLeave();
		listed++;
	}

	return listed;
}

// Gets the agreement and the date of the server
fetch_agreement()
{
	new ret;

	edsClientSetStr(EDS_FIELD_SERVICE_ID, g_service_id);
	edsClientSetStr(EDS_FIELD_GROUP_ID, g_game_id);
	edsClientSetStr(EDS_FIELD_GROUP_PASSWD, g_game_passwd);
	ret = run_eds_request(EDS_REQ_GET_SERVICE_INFO, "PAGE_SERVER_CONNECT", g_focus, g_arrows, 1);
	if(ret < 0) {
		if(ret == EDS_CANCELED) {
			set_next_state(STATE_SELECT_CHARGE);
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

	ret = edsClientGetInt(SERVICE_INFO_GROUP_AUTH_STATUS);
	if(0 != ret) { // the game is refused
		pop_dialog(g_focus, "ERR_DIALOG_GROUP_AUTHNG");
		quit_page();
		return 0;
	}

	ret = edsClientGetInt(SERVICE_INFO_SERVICE_STATUS);
	if(0 != ret) {
		pop_dialog(g_focus, "ERR_DIALOG_SERVICE_NG");
		quit_page();
		return 0;
	}

	edsClientGetStr(SERVICE_INFO_AGREEMENT, g_text, 12288);
	set_text_value("mess_agreement", g_text);
	{
		// The card pages offer this year and the next ten
		new date_text[64];
		new node;
		ret = edsClientGetStr(EDS_SERVER_DATE, date_text, 64);
		new min_year[8];
		new max_year[8];
		get_card_period_range(date_text, g_card_period, min_year, max_year);
		node = find_child_tag2(domRoot(), "page", "id", "PAGE_CARD");
		node = find_child_tag2(node, "item", "id", "item1");
		node = find_child_tag2(node, "param", "type", "year");
		domRemoveData(node, "min");
		domRemoveData(node, "max");
		domSetData(node, "min", min_year);
		domSetData(node, "max", max_year);
		node = find_child_tag2(domRoot(), "page", "id", "PAGE_CARD_REINPUT");
		node = find_child_tag2(node, "item", "id", "item1");
		node = find_child_tag2(node, "param", "type", "year");
		domRemoveData(node, "min");
		domRemoveData(node, "max");
		domSetData(node, "min", min_year);
		domSetData(node, "max", max_year);
	}

	return 1;
}

// Gets the charges of the service chosen
fetch_charges()
{
	new ret;
	new buf[64];

	edsClientSetStr(EDS_FIELD_SERVICE_ID, g_service_id);
	edsClientSetStr(EDS_FIELD_AUTH_SYSTEM_ID, "001");
	edsClientSetStr(EDS_FIELD_AUTH_ID, g_psbb_id);
	edsClientSetStr(EDS_FIELD_GROUP_ID, g_game_id);
	edsClientSetStr(EDS_FIELD_GROUP_PASSWD, g_game_passwd);
	ret = run_eds_request(EDS_REQ_GET_SERVICE_SETTLEMENT, "PAGE_SERVER_CONNECT", g_focus, g_arrows, 1);
	if(ret < 0) {
		if(ret == EDS_CANCELED) {
			set_next_state(STATE_SELECT_SERVICE);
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

	ret = edsClientGetInt(SETTLEMENT_GROUP_AUTH_STATUS);
	if(0 != ret) {
		pop_dialog(g_focus, "ERR_DIALOG_GROUP_AUTHNG");
		quit_page();
		return 0;
	}

	edsClientGetStr(SETTLEMENT_CARD_VALID_START_YM, buf, 64); // not read, as the next
	edsClientGetStr(SETTLEMENT_CARD_VALID_END_YM, buf, 64);
	g_card_regist_status = edsClientGetInt(SETTLEMENT_CARD_REGIST_STATUS);
	new listed = build_charge_menu();
	g_has_charges = listed > 0 ? 1 : 0;
	return 1;
}

// Fills the menu of the charges, each with its payments
build_charge_menu()
{
	new i;
	new j;
	new payment;
	new count;
	new listed;
	new value;
	new buf[64];

	if(0 != g_charge_menu) {
		domRemoveTag(g_charge_menu);
		g_charge_menu = 0;
	}
	g_charge_menu = domAddTag(domRoot(), "menu");
	domSetData(g_charge_menu, "id", "select_charge");
	domSetData(g_charge_menu, "w", "320");
	count = edsClientGetInt(SETTLEMENT_COUNT);
	if(0 == count) {
		edsClientLeave();
		pop_dialog(g_focus, "ERR_DIALOG_NOSETTLEMENT");
		quit_page();
		return 0;
	}

	for(i = 0; i < count; i++) {
		if(edsClientEnter(i) < 0) {
			continue;
		}
		new item;
		new node;
		item = domAddTag(g_charge_menu, "item");
		edsClientGetStr(CHARGE_SERVICE_SETTLEMENT_ID, buf, 64);
		domSetData(item, "id", buf);
		edsClientGetStr(CHARGE_EXPLANATION, buf, 64);
		domSetData(item, "value", buf);
		value = edsClientGetInt(CHARGE_SETTLEMENT_KIND);
		sprintf(buf, "%d", value);
		domSetData(item, "kind", buf);
		value = edsClientGetInt(CHARGE_END_TERM_SETUP); // not read, as the next seven
		edsClientGetStr(CHARGE_END_TERM_START_YM, buf, 64);
		edsClientGetStr(CHARGE_END_TERM_END_YM, buf, 64);
		value = edsClientGetInt(CHARGE_INITIAL_FREE_TERM);
		value = edsClientGetInt(CHARGE_TERM_VALIDITY);
		value = edsClientGetInt(CHARGE_PURCHASE_UNIT);
		value = edsClientGetInt(CHARGE_PRICE);
		value = edsClientGetInt(CHARGE_TAX_AMOUNT);
		value = edsClientGetInt(CHARGE_TAX_PRICE);
		sprintf(buf, "%d", value);
		domSetData(item, "tax_price", buf);

		// The name on the left
		node = domAddTag(item, "text");
		domSetData(node, "x", "-160");
		domSetData(node, "align_h", "left");
		edsClientGetStr(CHARGE_EXPLANATION, buf, 64);
		domSetData(node, "value", buf);

		// The price on the right
		node = domAddTag(item, "text");
		domSetData(node, "x", "160");
		domSetData(node, "align_h", "right");
		value = edsClientGetInt(CHARGE_TAX_PRICE);
		sprintf(buf, "%d", value);
		get_tag_attr("TEXT", "msged_buy_period_charge_yen", "value", g_text, 12288);
		sprintf(g_text, g_text, buf);
		domSetData(node, "value", g_text);
		new payment_count = edsClientGetInt(CHARGE_PAYMENT_COUNT);
		new payments;
		for(j = 0; j < payment_count; j++) {
			if(edsClientEnter(j) < 0) {
				continue;
			}
			payment = edsClientGetInt(PAYMENT_PAYMENT_ID);
			if(payment < 0) {
				edsClientLeave();
				continue;
			}
			if(payment == PAYMENT_PSBB_ID) { // never offered
				edsClientLeave();
				continue;
			}
			node = domAddTag(item, "payment");
			sprintf(buf, "%d", payment);
			domSetData(node, "id", buf);
			edsClientGetStr(PAYMENT_NAME, buf, 64);
			domSetData(node, "name", buf);
			payments++;
			edsClientLeave();
		}

		if(0 == payments) { // nothing to pay with
			edsClientLeave();
			pop_dialog(g_focus, "ERR_DIALOG_NEED_CREDITCARD");
			quit_page();
			return 0;
		}

		sprintf(buf, "%d", payments);
		domSetData(item, "payment_num", buf);
		listed++;
		edsClientLeave();
	}

	return listed;
}

// Orders the charge; returns 1 when accepted
send_order(payment)
{
	new ret;
	new ok;

	set_order_fields();
	ret = run_eds_request(EDS_REQ_ORDER_SERVICE, "PAGE_SERVER_CONNECT", g_focus, g_arrows, 1);
	if(ret < 0) {
		if(ret == EDS_CANCELED) {
			set_next_state(g_state); // opens the page again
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

	ret = edsClientGetInt(ORDER_GROUP_AUTH_STATUS);
	if(0 != ret) { // the game is refused
		pop_dialog(g_focus, "ERR_DIALOG_GROUP_AUTHNG");
		quit_page();
	}
	switch(payment) {
		case PAYMENT_REGISTERED_CARD, PAYMENT_CARD: {
			ok = read_card_order();
		}
		case PAYMENT_WEBMONEY: {
			ok = read_wm_order();
		}
		default: {
		}
	}

	return ok;
}

set_order_fields()
{
	new buf[64];

	edsClientSetStr(EDS_FIELD_AUTH_SYSTEM_ID, "001");
	edsClientSetStr(EDS_FIELD_AUTH_ID, g_psbb_id);
	edsClientSetStr(EDS_FIELD_AUTH_PASSWD, g_password);
	edsClientSetStr(EDS_FIELD_SERVICE_SETTLEMENT_ID, g_charge_id);
	edsClientSetStr(EDS_FIELD_SETTLEMENT_END_TERM, "");
	edsClientSetStr(EDS_FIELD_STORE_ID, "");
	sprintf(buf, "%d", g_payment);
	edsClientSetStr(EDS_FIELD_PAYMENT_ID, buf);
	edsClientSetStr(EDS_FIELD_GROUP_ID, g_game_id);
	edsClientSetStr(EDS_FIELD_GROUP_PASSWD, g_game_passwd);

	// The card, or the account
	switch(g_payment) {
		case PAYMENT_REGISTERED_CARD: { // the server has it
			edsClientSetStr(EDS_FIELD_CARD_NO, "");
			edsClientSetStr(EDS_FIELD_CARD_VALID_YM, "");
			edsClientSetStr(EDS_FIELD_ACCOUNT_ID, "");
			edsClientSetStr(EDS_FIELD_ACCOUNT_PASSWD, "");
		}
		case PAYMENT_CARD: {
			edsClientSetStr(EDS_FIELD_CARD_NO, g_card_number);
			edsClientSetStr(EDS_FIELD_CARD_VALID_YM, g_card_period);
			edsClientSetStr(EDS_FIELD_ACCOUNT_ID, "");
			edsClientSetStr(EDS_FIELD_ACCOUNT_PASSWD, "");
		}
		case PAYMENT_PSBB_ID: {
			edsClientSetStr(EDS_FIELD_CARD_NO, "");
			edsClientSetStr(EDS_FIELD_CARD_VALID_YM, "");
			edsClientSetStr(EDS_FIELD_ACCOUNT_ID, g_psbb_id);
			edsClientSetStr(EDS_FIELD_ACCOUNT_PASSWD, g_password);
		}
		case PAYMENT_WEBMONEY: {
			edsClientSetStr(EDS_FIELD_CARD_NO, "");
			edsClientSetStr(EDS_FIELD_CARD_VALID_YM, "");
			edsClientSetStr(EDS_FIELD_ACCOUNT_ID, "");
			edsClientSetStr(EDS_FIELD_ACCOUNT_PASSWD, "");
		}
		default: {
			printf("@@@ Unknow payment id : [%d]\n", g_payment);
		}
	}
}

// The answer of an order paid by card
read_card_order()
{
	new ret;

	ret = edsClientGetInt(ORDER_ORDER_STATUS);
	switch(ret) {
		case ORDER_STATUS_OK: {
		}
		case ORDER_STATUS_UNPURCHASABLE: {
			pop_dialog(g_focus, "ERR_DIALOG_ORDER_UNPURCHASABLE");
			quit_page();
			return 0;
		}
		case ORDER_STATUS_INVALID_CARD: {
			pop_dialog(g_focus, "ERR_DIALOG_ORDER_INVALIDCARD");
			set_next_state(STATE_CARD); // type the card again
			g_page_slide = SLIDE_IN_LEFT;
			return 0;
		}
		case ORDER_STATUS_AUTH_ERROR: {
			pop_dialog(g_focus, "ERR_DIALOG_ORDER_AUTHERROR");
			set_next_state(STATE_CERTIFICATE); // log in again
			g_page_slide = SLIDE_IN_LEFT;
			return 0;
		}
		case ORDER_STATUS_PERIOD_NG: {
			pop_dialog(g_focus, "ERR_DIALOG_ORDER_PERIODNG");
			quit_page();
			return 0;
		}
		default: {
			printf("@@@ [SCE_OS_STATUS] Unknow status : [%d]\n,", ret);
		}
	}

	// Accepted
	ret = edsClientGetStr(ORDER_END_DATE, g_expire_date, 64);
	ret = edsClientGetStr(ORDER_ORDER_NO, g_order_id, 64);
	g_need_security_code = edsClientGetInt(ORDER_CARD_SECURITY_FLAG);
	ret = edsClientGetInt(ORDER_BIRTH_MD_FLAG); // not read
	if(g_need_security_code == 1) {
		set_next_state(STATE_SECURITY_CODE);
	} else {
		set_next_state(STATE_CONTENTS);
	}
	return 1;
}

// The answer of an order paid with WebMoney
read_wm_order()
{
	new ret;

	ret = edsClientGetInt(ORDER_ORDER_STATUS);
	switch(ret) {
		case ORDER_STATUS_OK: {
		}
		case ORDER_STATUS_UNPURCHASABLE: {
			pop_dialog(g_focus, "ERR_DIALOG_ORDER_UNPURCHASABLE");
			quit_page();
			return 0;
		}
		case ORDER_STATUS_INVALID_CARD: {
			pop_dialog(g_focus, "ERR_DIALOG_ORDER_INVALIDCARD");
			quit_page();
			return 0;
		}
		case ORDER_STATUS_AUTH_ERROR: {
			pop_dialog(g_focus, "ERR_DIALOG_ORDER_AUTHERROR");
			quit_page();
			return 0;
		}
		case ORDER_STATUS_PERIOD_NG: {
			pop_dialog(g_focus, "ERR_DIALOG_ORDER_PERIODNG");
			quit_page();
			return 0;
		}
		default: {
			printf("@@@ [SCE_OS_STATUS] Unknow status : [%d]\n", ret);
		}
	}

	// Accepted
	ret = edsClientGetStr(ORDER_END_DATE, g_expire_date, 64);
	ret = edsClientGetStr(ORDER_ORDER_NO, g_order_id, 64);
	ret = edsClientGetInt(ORDER_CARD_SECURITY_FLAG); // not read
	ret = edsClientGetInt(ORDER_BIRTH_MD_FLAG); // not read
	return 1;
}

// Pays with the number typed; returns 1 when paid
send_wm_payment()
{
	new ret;

	edsClientSetStr(EDS_FIELD_ORDER_NO, g_order_id);
	edsClientSetStr(EDS_FIELD_SCRATCH_NO, g_scratch_no);
	edsClientSetStr(EDS_FIELD_WM_SESSION_ID, g_wm_session_id);
	edsClientSetStr(EDS_FIELD_AUTH_SYSTEM_ID, "001");
	edsClientSetStr(EDS_FIELD_AUTH_ID, g_psbb_id);
	edsClientSetStr(EDS_FIELD_AUTH_PASSWD, g_password);

	// Cross cannot stop it
	ret = run_eds_request(EDS_REQ_WM_PURCHASE_SERVICE, "PAGE_SERVER_CONNECT", g_focus, g_arrows, 0);
	if(ret < 0) {
		if(ret == EDS_NETWORK_ERROR) {
			pop_dialog(g_focus, "ERR_DIALOG_NETWORK_DISCONNECT");
		} else {
			pop_dialog(g_focus, "ERR_DIALOG_ED_SYSTEM");
		}
		quit_page();
		return 0;
	}

	ret = edsClientGetInt(WM_PURCHASE_AUTH_STATUS);
	switch(ret) {
		case AUTH_STATUS_OK: {
		}
		case AUTH_STATUS_NG: {
			pop_dialog(g_focus, "ERR_DIALOG_AUTH_AUTHNG");
			quit_page();
			return 0;
		}
		case AUTH_STATUS_INVALID: {
			pop_dialog(g_focus, "ERR_DIALOG_AUTH_INVALID");
			quit_page();
			return 0;
		}
		case AUTH_STATUS_QUITTED: {
			pop_dialog(g_focus, "ERR_DIALOG_AUTH_QUITTED");
			quit_page();
			return 0;
		}
		case AUTH_STATUS_ETC_NG: {
			pop_dialog(g_focus, "ERR_DIALOG_AUTH_ETCNG");
			quit_page();
			return 0;
		}
		default: {
			printf("@@@ [SCE_WMPS_AUTHSTATUS] Unknow status : [%d]\n", ret);
		}
	}

	ret = edsClientGetInt(WM_PURCHASE_PURCHASE_STATUS);
	get_wm_error_text(ret, g_text, 12288);
	switch(ret) {
		case PURCHASE_STATUS_OK: {
		}
		case PURCHASE_STATUS_WM_SERVER_NG: {
			pop_dialog(g_focus, "ERR_DIALOG_WM_PURCHASE_SERVERNG", g_text); // told with the reason
			cancel_wm_payment();
			quit_page();
			return 0;
		}
		case PURCHASE_STATUS_WM_NG: {
			pop_dialog(g_focus, "ERR_DIALOG_WM_PURCHASE_NG", g_text);
			cancel_wm_payment();
			quit_page();
			return 0;
		}
		case PURCHASE_STATUS_WM_REENTER: { // type the number again
			pop_dialog(g_focus, "ERR_DIALOG_WM_PURCHASE_REENTER", g_text);
			set_next_state(STATE_SCRATCH_NO);
			return 0;
		}
		case PURCHASE_STATUS_WM_APPEND_CARD: { // type one more number
			pop_dialog(g_focus, "ERR_DIALOG_WM_PURCHASE_APPENDCARD", g_text);
			set_next_state(STATE_ADD_SCRATCH_NO);
			return 0;
		}
		case PURCHASE_STATUS_WM_NO_BALANCE: { // not enough money: one more number
			pop_dialog(g_focus, "ERR_DIALOG_WM_PURCHASE_NOBALANCE", g_text);
			ret = edsClientGetStr(WM_PURCHASE_WM_SESSION_ID, g_wm_session_id, 64); // goes on in the same session
			set_next_state(STATE_ADD_SCRATCH_NO);
			return 0;
		}
		case PURCHASE_STATUS_WM_PURCHASED_NG: {
			pop_dialog(g_focus, "ERR_DIALOG_WM_PURCHASE_PURCHASEDNG", g_text);
			cancel_wm_payment();
			quit_page();
			return 0;
		}
		case PURCHASE_STATUS_WM_SYSTEM_NG: {
			pop_dialog(g_focus, "ERR_DIALOG_WM_PURCHASE_SYSTEMNG", g_text);
			cancel_wm_payment();
			quit_page();
			return 0;
		}
		case PURCHASE_STATUS_WM_CARD_OVER_NG: {
			pop_dialog(g_focus, "ERR_DIALOG_WM_PURCHASE_CARDOVERNG", g_text);
			cancel_wm_payment();
			quit_page();
			return 0;
		}
		default: {
			printf("@@@ [SCE_WMPS_STATUS] Unknow status : [%d]\n", ret);
		}
	}

	new buf[64];
	ret = edsClientGetStr(WM_PURCHASE_WM_ERROR_CODE, buf, 64); // not read, as the next
	ret = edsClientGetStr(WM_PURCHASE_WM_MESSAGE, buf, 64);
	ret = edsClientGetStr(WM_PURCHASE_COMMON_INQ_ID, g_inquiry_id, 64);
	ret = edsClientGetStr(WM_PURCHASE_TICKET, g_ticket, 64);
	return 1;
}

// Gives up a payment that waits for more numbers
cancel_wm_payment()
{
	new ret;

	if(0 == strcmp("", g_wm_session_id)) { // no payment waits
		return;
	}
	edsClientSetStr(EDS_FIELD_ORDER_NO, g_order_id);
	edsClientSetStr(EDS_FIELD_WM_SESSION_ID, g_wm_session_id);
	ret = run_eds_request(EDS_REQ_STOP_WEB_MONEY, "PAGE_SERVER_CONNECT", g_focus, g_arrows, 1);
	if(ret < 0) {
		if(ret == EDS_NETWORK_ERROR) {
			pop_dialog(g_focus, "ERR_DIALOG_NETWORK_DISCONNECT");
		} else {
			pop_dialog(g_focus, "ERR_DIALOG_ED_SYSTEM");
		}
		quit_page();
	}
}

// The message of the server with its code, or ours
get_wm_error_text(status, text[], maxlen)
{
	new message[64];
	new code[16];
	new code_text[16];

	edsClientGetStr(WM_PURCHASE_WM_MESSAGE, message, 64);
	if(strlen(message) > 0) { // the server says why
		edsClientGetStr(WM_PURCHASE_WM_ERROR_CODE, code, 16);
		copy_string(code_text, code, 16);
		sprintf(text, "%s\n(%08d)", message, atoi(code_text));
		return;
	}

	// Else the text of the status
	switch(status) {
		case PURCHASE_STATUS_OK: {
			return;
		}
		case PURCHASE_STATUS_WM_SERVER_NG: {
			message = "msged_error_noservice_webmoney";
		}
		case PURCHASE_STATUS_WM_NG: {
			message = "msged_error_system_w31";
		}
		case PURCHASE_STATUS_WM_REENTER: {
			message = "msged_error_notuse_this_scratchno";
		}
		case PURCHASE_STATUS_WM_APPEND_CARD: {
			message = "msged_error_notuse_available_scratchno";
		}
		case PURCHASE_STATUS_WM_NO_BALANCE: {
			message = "msged_error_nobalance_scratch";
		}
		case PURCHASE_STATUS_WM_PURCHASED_NG: {
			message = "msged_error_already_buy_service_w35";
		}
		case PURCHASE_STATUS_WM_SYSTEM_NG: {
			message = "msged_error_system_w36";
		}
		case PURCHASE_STATUS_WM_CARD_OVER_NG: {
			message = "msged_error_addmax_w37";
		}
		default: {
			printf("@@@ [SCE_WMPS_STATUS] Unknow status : [%d]\n", status);
		}
	}

	get_tag_attr("TEXT", message, "value", text, maxlen);
}

// Checks the card typed again, then pays
check_card()
{
	new ret;

	edsClientSetStr(EDS_FIELD_ORDER_NO, g_order_id);
	edsClientSetStr(EDS_FIELD_CARD_NO, g_card_number);
	edsClientSetStr(EDS_FIELD_CARD_VALID_YM, g_card_period);
	ret = run_eds_request(EDS_REQ_CHECK_CARD, "PAGE_SERVER_CONNECT", g_focus, g_arrows, 0);
	if(ret < 0) {
		if(ret == EDS_NETWORK_ERROR) {
			pop_dialog(g_focus, "ERR_DIALOG_NETWORK_DISCONNECT");
		} else {
			pop_dialog(g_focus, "ERR_DIALOG_ED_SYSTEM");
		}
		quit_page();
		return 0;
	}

	ret = edsClientGetInt(CHECK_CARD_CHECK_STATUS);
	if(0 != ret) { // the card is refused
		pop_dialog(g_focus, "ERR_DIALOG_CARD_NG");
		quit_page();
		return 0;
	}

	g_need_security_code = edsClientGetInt(CHECK_CARD_CARD_SECURITY_FLAG);
	ret = edsClientGetInt(CHECK_CARD_BIRTH_MD_FLAG); // not read
	if(g_need_security_code == 1) {
		set_next_state(STATE_CODE_REINPUT);
	} else {
		send_card_payment();
	}
	return 1;
}

// Pays by card and goes on to the receipt
send_card_payment()
{
	new ret;

	edsClientSetStr(EDS_FIELD_ORDER_NO, g_order_id);
	edsClientSetStr(EDS_FIELD_SECURITY_CODE, g_security_code);
	edsClientSetStr(EDS_FIELD_BIRTH_MD, ""); // never asked for
	edsClientSetStr(EDS_FIELD_AUTH_SYSTEM_ID, "001");
	edsClientSetStr(EDS_FIELD_AUTH_ID, g_psbb_id);
	edsClientSetStr(EDS_FIELD_AUTH_PASSWD, g_password);
	ret = run_eds_request(EDS_REQ_PURCHASE_SERVICE, "PAGE_SERVER_CONNECT", g_focus, g_arrows, 0);
	if(ret < 0) {
		if(ret == EDS_NETWORK_ERROR) {
			pop_dialog(g_focus, "ERR_DIALOG_NETWORK_DISCONNECT");
		} else {
			pop_dialog(g_focus, "ERR_DIALOG_ED_SYSTEM");
		}
		quit_page();
		return;
	}

	ret = edsClientGetInt(PURCHASE_AUTH_STATUS);
	switch(ret) {
		case AUTH_STATUS_OK: {
		}
		case AUTH_STATUS_NG: {
			pop_dialog(g_focus, "ERR_DIALOG_AUTH_AUTHNG");
			quit_page();
			return;
		}
		case AUTH_STATUS_INVALID: {
			pop_dialog(g_focus, "ERR_DIALOG_AUTH_INVALID");
			quit_page();
			return;
		}
		case AUTH_STATUS_QUITTED: {
			pop_dialog(g_focus, "ERR_DIALOG_AUTH_QUITTED");
			quit_page();
			return;
		}
		case AUTH_STATUS_ETC_NG: {
			pop_dialog(g_focus, "ERR_DIALOG_AUTH_ETCNG");
			quit_page();
			return;
		}
		default: {
			printf("@@@ [SCE_PS_AUTHSTATUS] Unknow status : [%d]\n", ret);
		}
	}

	// How the payment went
	ret = edsClientGetInt(PURCHASE_PURCHASE_STATUS);
	if(0 != ret) {
		g_retry_count++;
		if(g_retry_count > 5) { // too many refusals
			pop_dialog(g_focus, "ERR_DIALOG_CALL_OFFICE");
			quit_page();
			return;
		}
	}

	switch(ret) {
		case PURCHASE_STATUS_OK: {
		}
		case PURCHASE_STATUS_FAULT: { // can be tried again
			new choice = pop_dialog(g_focus, "ERR_DIALOG_PURCHASE_FAULT");
			if(0 == choice) { // yes
				send_card_payment();
			} else {
				quit_page();
			}
			return;
		}
		case PURCHASE_STATUS_CARD_NO_NG: { // type the card again
			switch(g_payment) {
				case PAYMENT_REGISTERED_CARD: {
					pop_dialog(g_focus, "ERR_DIALOG_PURCHASE_REGIST_CARDNONG");
				}
				case PAYMENT_CARD: {
					pop_dialog(g_focus, "ERR_DIALOG_PURCHASE_CARDNONG");
				}
				default: {
					printf("@@@ Unknow payment id : [%d]\n", g_payment);
				}
			}
			set_next_state(STATE_CARD_REINPUT);
			g_page_slide = SLIDE_IN_LEFT;
			return;
		}
		case PURCHASE_STATUS_CARD_TERM_NG: { // the period is wrong: the same
			switch(g_payment) {
				case PAYMENT_REGISTERED_CARD: {
					pop_dialog(g_focus, "ERR_DIALOG_PURCHASE_REGIST_CARDTERMNG");
				}
				case PAYMENT_CARD: {
					pop_dialog(g_focus, "ERR_DIALOG_PURCHASE_CARDTERMNG");
				}
				default: {
					printf("@@@ Unknow payment id : [%d]\n", g_payment);
				}
			}
			set_next_state(STATE_CARD_REINPUT);
			g_page_slide = SLIDE_IN_LEFT;
			return;
		}
		case PURCHASE_STATUS_SECURITY_NG: { // type the code again
			pop_dialog(g_focus, "ERR_DIALOG_PURCHASE_SECURITYNG");
			set_next_state(STATE_CODE_REINPUT);
			g_page_slide = SLIDE_IN_LEFT;
			return;
		}
		case PURCHASE_STATUS_BIRTH_MD_NG: {
			pop_dialog(g_focus, "ERR_DIALOG_PURCHASE_BIRTHMDNG");
			quit_page();
			return;
		}
		case PURCHASE_STATUS_SERVER_NG: {
			pop_dialog(g_focus, "ERR_DIALOG_PURCHASE_SERVERNG");
			quit_page();
			return;
		}
		case PURCHASE_STATUS_PURCHASED_NG: { // bought already: goes on as if paid
			pop_dialog(g_focus, "ERR_DIALOG_PURCHASE_PURCHASEDNG");
		}
		case PURCHASE_STATUS_SYSTEM_NG: {
			pop_dialog(g_focus, "ERR_DIALOG_PURCHASE_SYSTEMNG");
			quit_page();
			return;
		}
		default: {
			printf("@@@ [SCE_PS_STATUS] Unknow status : [%d]\n", ret);
		}
	}

	// Paid
	ret = edsClientGetStr(PURCHASE_COMMON_INQ_ID, g_inquiry_id, 64);
	ret = edsClientGetStr(PURCHASE_TICKET, g_ticket, 64);
	if(is_card_typed() == 1) {
		offer_card_regist();
	}
	set_next_state(STATE_COMPLETE);
}

is_card_typed()
{
	if(g_card_typed == 1) {
		return 1;
	}
	return 0;
}

// Offers to register the card just typed
offer_card_regist()
{
	new choice;
	new ret;

	if(0 == g_charge_kind) { // register it as well
		choice = pop_dialog(g_focus, "DIALOG_REGIST_CARD_CONFIRM");
		if(0 == choice) { // yes
			edsClientSetStr(EDS_FIELD_AUTH_SYSTEM_ID, "001");
			edsClientSetStr(EDS_FIELD_AUTH_ID, g_psbb_id);
			edsClientSetStr(EDS_FIELD_AUTH_PASSWD, g_password);
			edsClientSetStr(EDS_FIELD_ORDER_NO, g_order_id);
			ret = run_eds_request(EDS_REQ_REGIST_CARD_INFO, "PAGE_SERVER_CONNECT", g_focus, g_arrows, 0);
			if(ret < 0) {
				if(ret == EDS_NETWORK_ERROR) {
					pop_dialog(g_focus, "ERR_DIALOG_NETWORK_DISCONNECT");
				} else {
					pop_dialog(g_focus, "ERR_DIALOG_ED_SYSTEM");
				}
				quit_page();
			}

			ret = edsClientGetInt(REGIST_CARD_REGIST_STATUS);
			if(0 == ret) {
				pop_dialog(g_focus, "DIALOG_REGIST_CARD");
			} else {
				pop_dialog(g_focus, "ERR_DIALOG_REGIST_FAIL");
			}
		} else {
		}
	} else if(g_charge_kind == 1) { // only tells it
		pop_dialog(g_focus, "DIALOG_REGIST_CARD");
	}
}

open_buy_information_page()
{
	g_text = "";
	g_page = open_ed_page("PAGE_BUY_INFOMATION", g_focus, g_page_slide, g_text);
	update_page_arrows(g_arrows, 0, 1, 1, 1);
}

update_buy_information_page()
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
				if(0 != g_group_status) {
					pop_dialog(g_focus, "ERR_DIALOG_GROUP_AUTHNG");
					quit_page();
				}
				set_next_state(STATE_SERVICE_INFORMATION);
				g_page_slide = SLIDE_IN_RIGHT;
			} else if(a == TAG("LEFT")) {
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

open_service_information_page()
{
	g_text = "";
	g_page = open_ed_page("PAGE_SERVICE_INFOMATION", g_focus, g_page_slide, g_text);
	update_page_arrows(g_arrows, 1, 1, 1, 1);
}

update_service_information_page()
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
				if(0 != g_service_status) { // cannot go on
					pop_dialog(g_focus, "ERR_DIALOG_SERVICE_NG");
					quit_page();
				}
				set_next_state(STATE_CERTIFICATE);
				g_page_slide = SLIDE_IN_RIGHT;
			} else if(a == TAG("LEFT")) {
				close_ed_page(g_page, g_focus, SLIDE_OUT_RIGHT);
				g_page_slide = SLIDE_IN_LEFT;
				set_next_state(STATE_BUY_INFORMATION);
			}
		} else if(msg == TAG("PUSH")) {
			if(b == TAG("RRGT")) {
			} else if(b == TAG("RDWN")) { // cross
				ask_abort(1);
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
						set_next_state(STATE_EVERYTIME_EXPLAIN);
						g_page_slide = SLIDE_IN_RIGHT;
					} else {
					}
				}
			} else if(a == TAG("LEFT")) {
				close_ed_page(g_page, g_focus, SLIDE_OUT_RIGHT);
				g_page_slide = SLIDE_IN_LEFT;
				set_next_state(STATE_SERVICE_INFORMATION);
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

open_everytime_explain_page()
{
	g_text = "";
	g_page = open_ed_page("PAGE_EVERYTIME_EXPLAIN", g_focus, g_page_slide, g_text);
	update_page_arrows(g_arrows, 1, 1, 1, 1);
}

update_everytime_explain_page()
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
				set_next_state(STATE_REGULAR_EXPLAIN);
				close_ed_page(g_page, g_focus, SLIDE_OUT_LEFT);
				g_page_slide = SLIDE_IN_RIGHT;
			} else if(a == TAG("LEFT")) {
				set_next_state(STATE_CERTIFICATE);
				close_ed_page(g_page, g_focus, SLIDE_OUT_RIGHT);
				g_page_slide = SLIDE_IN_LEFT;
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

open_regular_explain_page()
{
	g_text = "";
	g_page = open_ed_page("PAGE_REGULAR_EXPLAIN", g_focus, g_page_slide, g_text);
	update_page_arrows(g_arrows, 1, 1, 1, 1);
}

update_regular_explain_page()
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
				set_next_state(STATE_SELECT_SERVICE);
				close_ed_page(g_page, g_focus, SLIDE_OUT_LEFT);
				g_page_slide = SLIDE_IN_RIGHT;
			} else if(a == TAG("LEFT")) {
				set_next_state(STATE_EVERYTIME_EXPLAIN);
				close_ed_page(g_page, g_focus, SLIDE_OUT_RIGHT);
				g_page_slide = SLIDE_IN_LEFT;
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

open_select_service_page()
{
	{
		// The cursor goes back to the last choice
		new node;
		node = find_child_tag2(domRoot(), "page", "id", "PAGE_SELECT_SERVICE");
		node = find_child_tag2(node, "item", "id", "item0");
		domRemoveData(node, "current");
		sprintf(g_text, "%d", g_service_cursor);
		domSetData(node, "current", g_text);
	}
	g_text = "";
	g_page = open_ed_page("PAGE_SELECT_SERVICE", g_focus, g_page_slide, g_text);
	g_service_chosen = 0; // until circle is pressed
	update_page_arrows(g_arrows, 1, g_has_services, g_service_chosen, 1);
}

update_select_service_page()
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
					get_selected_service();
					close_ed_page(g_page, g_focus, SLIDE_OUT_LEFT);
					new fetched = fetch_charges();
					if(fetched == 1) {
						set_next_state(STATE_SELECT_CHARGE);
						g_page_slide = SLIDE_IN_RIGHT;
					} else {
					}
				}
			} else if(a == TAG("LEFT")) {
				set_next_state(STATE_REGULAR_EXPLAIN);
				close_ed_page(g_page, g_focus, SLIDE_OUT_RIGHT);
				g_page_slide = SLIDE_IN_LEFT;
			}
		} else if(msg == TAG("PUSH")) {
			if(b == TAG("RRGT")) { // circle chooses it
				if(g_has_services == 1) {
					g_service_cursor = a;
					g_service_chosen = 1;
					update_page_arrows(g_arrows, 1, g_has_services, g_service_chosen, 1);
				}
			} else if(b == TAG("RDWN")) { // cross
				ask_abort(1);
			} else if(b == TAG("RUP")) { // triangle shows the details
				if(g_has_services == 1) {
					g_service_cursor = a;
					set_next_state(STATE_SERVICE_DETAIL);
					close_ed_page(g_page, g_focus, SLIDE_OUT_NONE);
				}
			}
		}

		if(IsValidObject(g_page) == 1) {
			SendMessage(g_page, TAG("FOCS"), TAG("RTRN"), 0, 0, 0);
		}
	}
}

get_selected_service()
{
	new item;
	item = find_nth_child_tag(g_service_menu, "item", g_service_cursor);
	domGetData(item, "id", g_service_id, 64);
	domGetData(item, "name", g_service_name, 64);
}

// What is known of a service bought before
open_service_detail_page()
{
	new line[64];
	new value[64];
	new item;
	new endless;

	g_text = "";
	item = find_nth_child_tag(g_service_menu, "item", g_service_cursor);
	domGetData(item, "enddate", value, 64);
	endless = 0;
	if(0 == strncmp(value, "9999", 4)) {
		endless = 1;
	}

	// The name
	get_tag_attr("TEXT", "msged_buy_contents_service_name", "value", line, 64);
	domGetData(item, "name", value, 64);
	sprintf(line, line, value);
	sprintf(line, "name=%s;", line);
	append_string(g_text, line, 12288);
	value = "";

	// Can it be bought again
	if(endless == 1) {
		get_tag_attr("TEXT", "msged_buy_service_impossible", "value", value, 64);
	} else {
		get_tag_attr("TEXT", "msged_buy_service_addbuy", "value", value, 64);
	}
	get_tag_attr("TEXT", "msged_buy_service_buyinfo_status", "value", line, 64);
	sprintf(line, line, value);
	sprintf(line, "status=%s;", line);
	append_string(g_text, line, 12288);

	// It is bought
	value = "";
	get_tag_attr("TEXT", "msged_buy_service_alreadybuy", "value", value, 64);
	get_tag_attr("TEXT", "msged_buy_service_buyinfo_presence", "value", line, 64);
	sprintf(line, line, value);
	sprintf(line, "presence=%s;", line);
	append_string(g_text, line, 12288);

	// Its end
	value = "";
	if(endless == 1) {
		get_tag_attr("TEXT", "msged_servicelist_endless_period", "value", value, 64);
	} else {
		new year_text[8];
		new month_text[8];
		new day_text[8];
		domGetData(item, "enddate", value, 64);
		split_date(value, year_text, month_text, day_text, 8, 8, 8);
		get_tag_attr("TEXT", "msged_servicelist_number_data", "value", line, 64);
		sprintf(value, line, atoi(year_text), atoi(month_text), atoi(day_text));
	}

	get_tag_attr("TEXT", "msged_buy_contents_expire", "value", line, 64);
	sprintf(line, line, value);
	sprintf(line, "expire=%s;", line);
	append_string(g_text, line, 12288);
	g_page = open_ed_page("PAGE_SERVICE_DETAIL", g_focus, g_page_slide, g_text);
	update_page_arrows(g_arrows, 0, 0, 1, 1);
}

update_service_detail_page()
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
			} else if(a == TAG("LEFT")) {
			}
		} else if(msg == TAG("PUSH")) {
			if(b == TAG("RRGT")) {
			} else if(b == TAG("RDWN")) {
				play_se(ED_SE_CANCEL);
				set_next_state(STATE_SELECT_SERVICE); // back to the list
				close_ed_page(g_page, g_focus, SLIDE_OUT_NONE);
			}
		}

		if(IsValidObject(g_page) == 1) {
			SendMessage(g_page, TAG("FOCS"), TAG("RTRN"), 0, 0, 0);
		}
	}
}

open_agreement_page()
{
	g_text = "";
	g_page = open_ed_page("PAGE_AGREEMENT", g_focus, g_page_slide, g_text);
	update_page_arrows(g_arrows, 0, 1, 1, 1);
}

update_agreement_page()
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
				new choice = pop_dialog(g_focus, "DIALOG_AGREEMENT");
				if(0 == choice) { // agreed
					close_ed_page(g_page, g_focus, SLIDE_OUT_LEFT);
					g_page_slide = SLIDE_IN_RIGHT;
					set_next_state(STATE_SELECT_PAYMENT);
				} else {
				}
			} else if(a == TAG("LEFT")) {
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

open_select_charge_page()
{
	{
		// The cursor goes back to the last choice
		new node;
		node = find_child_tag2(domRoot(), "page", "id", "PAGE_SELECT_CHARGE");
		node = find_child_tag2(node, "item", "id", "item0");
		domRemoveData(node, "current");
		sprintf(g_text, "%d", g_charge_cursor);
		domSetData(node, "current", g_text);
	}
	g_text = "";
	g_page = open_ed_page("PAGE_SELECT_CHARGE", g_focus, g_page_slide, g_text);
	g_charge_chosen = 0;
	update_page_arrows(g_arrows, 1, g_has_charges, g_charge_chosen, 1);
}

update_select_charge_page()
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
				if(g_has_charges == 1 && g_charge_chosen == 1) {
					build_payment_menu(); // for the page after the agreement
					close_ed_page(g_page, g_focus, SLIDE_OUT_LEFT);
					new fetched = fetch_agreement();
					if(fetched == 1) {
						set_next_state(STATE_AGREEMENT);
						g_page_slide = SLIDE_IN_RIGHT;
					}
				}
			} else if(a == TAG("LEFT")) {
				close_ed_page(g_page, g_focus, SLIDE_OUT_RIGHT);
				set_next_state(STATE_SELECT_SERVICE);
				g_page_slide = SLIDE_IN_LEFT;
			}
		} else if(msg == TAG("PUSH")) {
			if(b == TAG("RRGT")) {
				if(g_has_charges == 1) { // the menu is not empty
					g_charge_cursor = a;
					g_charge_chosen = 1;
					update_page_arrows(g_arrows, 1, g_has_charges, g_charge_chosen, 1);
				}
			} else if(b == TAG("RDWN")) {
				ask_abort(1);
			}
		}

		if(IsValidObject(g_page) == 1) {
			SendMessage(g_page, TAG("FOCS"), TAG("RTRN"), 0, 0, 0);
		}
	}
}

// Fills the menu of the payments of the charge chosen
build_payment_menu()
{
	new listed;
	new count;
	new buf[64];
	new charge;
	new payment;
	new item;

	if(0 != g_payment_menu) { // the menu of the charge before
		domRemoveTag(g_payment_menu);
		g_payment_menu = 0;
	}
	g_payment_menu = domAddTag(domRoot(), "menu");
	domSetData(g_payment_menu, "id", "select_payment");
	charge = find_nth_child_tag(g_charge_menu, "item", g_charge_cursor);
	g_payment_cursor = 0; // the cursor starts again
	domGetData(charge, "payment_num", buf, 64);
	count = atoi(buf);
	for(new i; i < count; i++) {
		payment = find_nth_child_tag(charge, "payment", i);
		item = domAddTag(g_payment_menu, "item");
		domGetData(payment, "id", buf, 64);
		domSetData(item, "id", buf);
		domGetData(payment, "name", buf, 64);
		domSetData(item, "value", buf);
		listed++;
	}

	g_has_payments = listed > 0 ? 1 : 0;

	// Keep the charge for the order
	domGetData(charge, "id", g_charge_id, 64);
	domGetData(charge, "kind", buf, 64);
	g_charge_kind = atoi(buf);
	domGetData(charge, "value", g_charge_name, 64);
	domGetData(charge, "tax_price", buf, 64);
	g_price = atoi(buf);
}

open_select_payment_page()
{
	{
		// The cursor goes back to the last choice
		new node;
		node = find_child_tag2(domRoot(), "page", "id", "PAGE_SELECT_PAYMENT");
		node = find_child_tag2(node, "item", "id", "item0");
		domRemoveData(node, "current");
		sprintf(g_text, "%d", g_payment_cursor);
		domSetData(node, "current", g_text);
	}

	g_text = "";
	g_page = open_ed_page("PAGE_SELECT_PAYMENT", g_focus, g_page_slide, g_text);
	g_payment_chosen = 0;
	update_page_arrows(g_arrows, 1, g_has_payments, g_payment_chosen, 1);
	if(0 == g_card_regist_status) { // there is a registered card
		SendMessage(g_page, TAG("FOCS"), TAG("FOUT"), 0, 0, 0); // under the dialog
		wait_ms(floatround(200.0 * 2, 0)); // the page has slid in
		new choice = pop_dialog(g_focus, "DIALOG_PAYMENT_REGIST_CARD");
		if(0 == choice) { // pay with that card
			// NOTE: bug: g_card_typed stays 1 after a card typed before
			g_payment = PAYMENT_REGISTERED_CARD;
			close_ed_page(g_page, g_focus, SLIDE_OUT_LEFT);
			new ok = send_order(g_payment);
			if(ok == 1) {
				g_page_slide = SLIDE_IN_RIGHT;
			} else {
			}
		} else {
		}
		if(IsValidObject(g_page) == 1) {
			SendMessage(g_page, TAG("FOCS"), TAG("RTRN"), 0, 0, 0);
		}
	}
}

update_select_payment_page()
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
				if(g_has_payments == 1 && g_payment_chosen == 1) {
					select_payment();
				}
			} else if(a == TAG("LEFT")) {
				set_next_state(STATE_SELECT_CHARGE);
				close_ed_page(g_page, g_focus, SLIDE_OUT_RIGHT);
				g_page_slide = SLIDE_IN_LEFT;
			}
		} else if(msg == TAG("PUSH")) {
			if(b == TAG("RRGT")) {
				g_payment_cursor = a;
				g_payment_chosen = 1;
				update_page_arrows(g_arrows, 1, g_has_payments, g_payment_chosen, 1);
			} else if(b == TAG("RDWN")) {
				ask_abort(1);
			}
		}

		if(IsValidObject(g_page) == 1) {
			SendMessage(g_page, TAG("FOCS"), TAG("RTRN"), 0, 0, 0);
		}
	}
}

// Goes on with the payment chosen
select_payment()
{
	new item;
	new buf[64];

	item = find_nth_child_tag(g_payment_menu, "item", g_payment_cursor);
	domGetData(item, "id", buf, 64);
	g_payment = atoi(buf);
	g_card_typed = 0;
	switch(g_payment) {
		case PAYMENT_REGISTERED_CARD: { // order at once
			close_ed_page(g_page, g_focus, SLIDE_OUT_LEFT);
			new ok = send_order(g_payment);
			if(ok == 1) {
				g_page_slide = SLIDE_IN_RIGHT;
			} else {
			}
		}
		case PAYMENT_CARD: { // type the card first
			close_ed_page(g_page, g_focus, SLIDE_OUT_LEFT);
			set_next_state(STATE_REGIST_NOTICE);
			g_page_slide = SLIDE_IN_RIGHT;
		}
		case PAYMENT_PSBB_ID: {
		}
		case PAYMENT_WEBMONEY: { // order at once
			close_ed_page(g_page, g_focus, SLIDE_OUT_LEFT);
			new ok = send_order(g_payment);
			if(ok == 1) {
				set_next_state(STATE_WM_CONTENTS);
				g_page_slide = SLIDE_IN_RIGHT;
			} else {
			}
		}
		default: {
		}
	}
}

open_contents_page()
{
	build_contents_args(g_text, 12288);
	g_page = open_ed_page("PAGE_CONTENTS", g_focus, g_page_slide, g_text);
	update_page_arrows(g_arrows, 1, 1, 1, 1);
}

update_contents_page()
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
				set_next_state(STATE_CONFIRM);
			} else if(a == TAG("LEFT")) {
				// Back to the last page about the card
				switch(g_payment) {
					case PAYMENT_REGISTERED_CARD: {
						if(0 == g_need_security_code) {
							set_next_state(STATE_SELECT_PAYMENT);
						} else {
							set_next_state(STATE_SECURITY_CODE);
						}
					}
					case PAYMENT_CARD: {
						if(0 == g_need_security_code) {
							set_next_state(STATE_CARD);
						} else {
							set_next_state(STATE_SECURITY_CODE);
						}
					}
					case PAYMENT_PSBB_ID: {
					}
					case PAYMENT_WEBMONEY: {
					}
					default: {
					}
				}

				close_ed_page(g_page, g_focus, SLIDE_OUT_RIGHT);
				g_page_slide = SLIDE_IN_LEFT;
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

open_confirm_page()
{
	g_text = "";
	g_page = open_ed_page("PAGE_CONFIRM", g_focus, g_page_slide, g_text);
	update_page_arrows(g_arrows, 1, 0, 1, 1);
}

update_confirm_page()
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
				set_next_state(STATE_CONTENTS);
			}
			if(IsValidObject(g_page) == 1) { // still open: gets the focus back
				SendMessage(g_page, TAG("FOCS"), TAG("RTRN"), 0, 0, 0);
			}
		} else if(msg == TAG("PUSH")) {
			SendMessage(g_page, TAG("FOCS"), TAG("FOUT"), 0, 0, 0);
			if(b == TAG("RRGT")) { // circle
				if(0 == choice) { // the first button
					new answer = pop_dialog(g_focus, "DIALOG_BUY_CONFIRM");
					if(0 == answer) { // yes
						close_ed_page(g_page, g_focus, SLIDE_OUT_NONE);
						send_card_payment();
					} else {
						ask_abort(0);
					}
				} else {
					ask_abort(0);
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

open_wm_contents_page()
{
	build_contents_args(g_text, 12288);
	g_page = open_ed_page("PAGE_CONTENTS", g_focus, g_page_slide, g_text);
	update_page_arrows(g_arrows, 0, 1, 1, 1);
}

update_wm_contents_page()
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
				set_next_state(STATE_WM_CONFIRM);
			} else if(a == TAG("LEFT")) {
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

open_wm_confirm_page()
{
	g_text = "";
	g_page = open_ed_page("PAGE_CONFIRM", g_focus, g_page_slide, g_text);
	update_page_arrows(g_arrows, 1, 0, 1, 1);
}

update_wm_confirm_page()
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
				set_next_state(STATE_WM_CONTENTS);
			}
			if(IsValidObject(g_page) == 1) { // still open: gets the focus back
				SendMessage(g_page, TAG("FOCS"), TAG("RTRN"), 0, 0, 0);
			}
		} else if(msg == TAG("PUSH")) {
			SendMessage(g_page, TAG("FOCS"), TAG("FOUT"), 0, 0, 0);
			if(b == TAG("RRGT")) { // circle
				if(0 == choice) { // the first button
					new answer = pop_dialog(g_focus, "DIALOG_BUY_CONFIRM");
					if(0 == answer) { // yes
						close_ed_page(g_page, g_focus, SLIDE_OUT_NONE);
						set_next_state(STATE_SCRATCH_NO);
					} else {
						ask_abort(0);
					}
				} else {
					ask_abort(0);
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

open_scratch_no_page()
{
	g_text = "";
	g_wm_session_id = ""; // a new payment
	g_page = open_ed_page("PAGE_SCRACHNO", g_focus, g_page_slide, g_text);
	g_scratch_no_valid = 0;
	g_scratch_no = "";
	update_page_arrows(g_arrows, 0, 1, g_scratch_no_valid, 1);
}

update_scratch_no_page()
{
	new msg;
	new a;
	new b;
	new c;
	new name[64];

	// "PARM" name, then its value
	while(RecvMessageStr(msg, name, 64)) {
		if(msg == TAG("PARM")) {
			if(0 == strcmp("scrachno", name)) {
				wait_message_str(TAG("STR"), g_scratch_no, 64);
				g_scratch_no_valid = is_valid_scratch_no(g_scratch_no);
				update_page_arrows(g_arrows, 0, 1, g_scratch_no_valid, 1);
			}
		}
	}

	// "FOCS" direction; "PUSH" _, button
	while(RecvMessage(msg, a, b, c)) {
		SendMessage(g_page, TAG("FOCS"), TAG("FOUT"), 0, 0, 0);
		if(msg == TAG("FOCS")) {
			if(a == TAG("RIGT")) {
				if(g_scratch_no_valid == 1) {
					close_ed_page(g_page, g_focus, SLIDE_OUT_LEFT);
					new paid = send_wm_payment(); // sets the page itself when it fails
					if(paid == 1) {
						set_next_state(STATE_COMPLETE);
						g_page_slide = SLIDE_IN_RIGHT;
					} else {
						g_page_slide = SLIDE_IN_LEFT;
					}
				}
			} else if(a == TAG("LEFT")) {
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

open_add_scratch_no_page()
{
	g_text = "";
	g_page = open_ed_page("PAGE_ADD_SCRACHNO", g_focus, g_page_slide, g_text);
	g_scratch_no_valid = 0;
	g_scratch_no = "";
	update_page_arrows(g_arrows, 0, 0, 1, 1);
}

update_add_scratch_no_page()
{
	new msg;
	new a;
	new b;
	new c;
	new name[64];

	// "PARM" name, then its value
	while(RecvMessageStr(msg, name, 64)) {
		if(msg == TAG("PARM")) {
			if(0 == strcmp("scrachno", name)) {
				wait_message_str(TAG("STR"), g_scratch_no, 64);
				g_scratch_no_valid = is_valid_scratch_no(g_scratch_no);
				update_page_arrows(g_arrows, 0, 1, g_scratch_no_valid, 1);
			}
		}
	}

	// "FOCS" direction; "PUSH" _, button
	while(RecvMessage(msg, a, b, c)) {
		SendMessage(g_page, TAG("FOCS"), TAG("FOUT"), 0, 0, 0);
		if(msg == TAG("FOCS")) {
			if(a == TAG("RIGT")) {
				if(g_scratch_no_valid == 1) {
					close_ed_page(g_page, g_focus, SLIDE_OUT_NONE);
					new paid = send_wm_payment(); // sets the page itself when it fails
					if(paid == 1) {
						set_next_state(STATE_COMPLETE);
					} else {
						g_page_slide = SLIDE_IN_LEFT;
					}
				}
			} else if(a == TAG("LEFT")) {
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

open_regist_notice_page()
{
	g_text = "";
	g_page = open_ed_page("PAGE_REGIST_NOTICE", g_focus, g_page_slide, g_text);
	update_page_arrows(g_arrows, 1, 1, 1, 1);
}

update_regist_notice_page()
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
				set_next_state(STATE_CARD);
				close_ed_page(g_page, g_focus, SLIDE_OUT_LEFT);
				g_page_slide = SLIDE_IN_RIGHT;
			} else if(a == TAG("LEFT")) {
				set_next_state(STATE_SELECT_PAYMENT);
				close_ed_page(g_page, g_focus, SLIDE_OUT_RIGHT);
				g_page_slide = SLIDE_IN_LEFT;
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

open_card_page()
{
	g_payment = PAYMENT_CARD;
	g_card_typed = 1;
	sprintf(g_text, "cardno=%s;period=%s;", g_card_number, g_card_period);
	g_page = open_ed_page("PAGE_CARD", g_focus, g_page_slide, g_text);
	g_card_valid = is_valid_card_number(g_card_number);
	update_page_arrows(g_arrows, 1, 1, g_card_valid, 1);
}

update_card_page()
{
	new msg;
	new a;
	new b;
	new c;
	new name[64];

	// "PARM" name, then its value
	while(RecvMessageStr(msg, name, 64)) {
		if(msg == TAG("PARM")) {
			if(0 == strcmp("cardno", name)) { // the digits of the card
				wait_message_str(TAG("STR"), g_card_number, 5);
				g_card_valid = is_valid_card_number(g_card_number);
				update_page_arrows(g_arrows, 1, 1, g_card_valid, 1);
			} else if(0 == strcmp("period", name)) { // YYYYMM
				wait_message_str(TAG("STR"), g_card_period, 2);
			}
		}
	}

	// "FOCS" direction; "PUSH" _, button
	while(RecvMessage(msg, a, b, c)) {
		SendMessage(g_page, TAG("FOCS"), TAG("FOUT"), 0, 0, 0);
		if(msg == TAG("FOCS")) {
			if(a == TAG("RIGT")) {
				if(g_card_valid == 1) {
					close_ed_page(g_page, g_focus, SLIDE_OUT_LEFT);
					new ordered = send_order(g_payment);
					if(ordered == 1) {
						g_page_slide = SLIDE_IN_RIGHT;
					} else {
					}
				}
			} else if(a == TAG("LEFT")) {
				set_next_state(STATE_REGIST_NOTICE);
				close_ed_page(g_page, g_focus, SLIDE_OUT_RIGHT);
				g_page_slide = SLIDE_IN_LEFT;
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

// The payment has refused the card
open_card_reinput_page()
{
	g_payment = PAYMENT_CARD;
	g_card_typed = 1;
	sprintf(g_text, "cardno=%s;period=%s;", g_card_number, g_card_period);
	g_page = open_ed_page("PAGE_CARD_REINPUT", g_focus, g_page_slide, g_text);
	g_card_valid = is_valid_card_number(g_card_number);
	update_page_arrows(g_arrows, 0, 1, g_card_valid, 1);
}

update_card_reinput_page()
{
	new msg;
	new a;
	new b;
	new c;
	new name[64];

	// "PARM" name, then its value
	while(RecvMessageStr(msg, name, 64)) {
		if(msg == TAG("PARM")) {
			if(0 == strcmp("cardno", name)) {
				wait_message_str(TAG("STR"), g_card_number, 5);
				g_card_valid = is_valid_card_number(g_card_number);
				update_page_arrows(g_arrows, 0, 1, g_card_valid, 1);
			} else if(0 == strcmp("period", name)) {
				wait_message_str(TAG("STR"), g_card_period, 2);
			}
		}
	}

	// "FOCS" direction; "PUSH" _, button
	while(RecvMessage(msg, a, b, c)) {
		SendMessage(g_page, TAG("FOCS"), TAG("FOUT"), 0, 0, 0);
		if(msg == TAG("FOCS")) {
			if(a == TAG("RIGT")) {
				if(g_card_valid == 1) {
					close_ed_page(g_page, g_focus, SLIDE_OUT_LEFT);
					g_page_slide = SLIDE_IN_RIGHT;
					check_card();
				}
			} else if(a == TAG("LEFT")) {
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

open_security_code_page()
{
	sprintf(g_text, "securitycode=%s;", g_security_code);
	g_page = open_ed_page("PAGE_SECURITYCODE", g_focus, g_page_slide, g_text);
	update_page_arrows(g_arrows, 1, 1, g_security_code_valid, 1);
}

update_security_code_page()
{
	new msg;
	new a;
	new b;
	new c;
	new name[64];

	// "PARM" name, then its value
	while(RecvMessageStr(msg, name, 64)) {
		if(msg == TAG("PARM")) {
			if(0 == strcmp("securitycode", name)) {
				wait_message_str(TAG("STR"), g_security_code, 2);
				g_security_code_valid = is_valid_security_code(g_security_code);
				update_page_arrows(g_arrows, 1, 1, g_security_code_valid, 1);
			}
		}
	}

	// "FOCS" direction; "PUSH" _, button
	while(RecvMessage(msg, a, b, c)) {
		SendMessage(g_page, TAG("FOCS"), TAG("FOUT"), 0, 0, 0);
		if(msg == TAG("FOCS")) {
			if(a == TAG("RIGT")) {
				if(g_security_code_valid == 1) {
					set_next_state(STATE_CONTENTS);
					close_ed_page(g_page, g_focus, SLIDE_OUT_LEFT);
					g_page_slide = SLIDE_IN_RIGHT;
				}
			} else if(a == TAG("LEFT")) {
				// Back to the last page about the card
				switch(g_payment) {
					case PAYMENT_REGISTERED_CARD: {
						set_next_state(STATE_SELECT_PAYMENT);
					}
					case PAYMENT_CARD: {
						set_next_state(STATE_CARD);
					}
					case PAYMENT_PSBB_ID: {
					}
					case PAYMENT_WEBMONEY: {
					}
					default: {
					}
				}

				close_ed_page(g_page, g_focus, SLIDE_OUT_RIGHT);
				g_page_slide = SLIDE_IN_LEFT;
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

// The code was refused, or the card typed again
open_code_reinput_page()
{
	sprintf(g_text, "securitycode=%s;", g_security_code);
	g_page = open_ed_page("PAGE_SECURITYCODE", g_focus, g_page_slide, g_text);
	update_page_arrows(g_arrows, 0, 1, g_security_code_valid, 1);
}

update_code_reinput_page()
{
	new msg;
	new a;
	new b;
	new c;
	new name[64];

	// "PARM" name, then its value
	while(RecvMessageStr(msg, name, 64)) {
		if(msg == TAG("PARM")) {
			if(0 == strcmp("securitycode", name)) {
				wait_message_str(TAG("STR"), g_security_code, 2);
				g_security_code_valid = is_valid_security_code(g_security_code);
				update_page_arrows(g_arrows, 0, 1, g_security_code_valid, 1);
			}
		}
	}

	// "FOCS" direction; "PUSH" _, button
	while(RecvMessage(msg, a, b, c)) {
		SendMessage(g_page, TAG("FOCS"), TAG("FOUT"), 0, 0, 0);
		if(msg == TAG("FOCS")) {
			if(a == TAG("RIGT")) {
				if(g_security_code_valid == 1) {
					close_ed_page(g_page, g_focus, SLIDE_OUT_NONE);
					send_card_payment();
				}
			} else if(a == TAG("LEFT")) {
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

// The receipt number and the inquiry ID
open_complete_page()
{
	new line[64];

	g_text = "";
	get_tag_attr("TEXT", "msged_buy_receipt_no", "value", line, 64);
	sprintf(line, line, g_order_id);
	sprintf(line, "ticket=%s;", line);
	append_string(g_text, line, 12288);
	{
		new inquiry_head[8];
		new inquiry_tail[8];
		split_inquiry_id(g_inquiry_id, inquiry_head, inquiry_tail, 8, 8);
		get_tag_attr("TEXT", "msged_member_entry_tablelist_inquiry", "value", line, 64);
		sprintf(line, line, inquiry_head, inquiry_tail);
		sprintf(line, "inqid=%s;", line);
		append_string(g_text, line, 12288);
	}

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

	// "FOCS" direction; "PUSH" _, button
	while(RecvMessage(msg, a, b, c)) {
		SendMessage(g_page, TAG("FOCS"), TAG("FOUT"), 0, 0, 0);
		if(msg == TAG("FOCS")) {
			if(a == TAG("RIGT")) {
			} else if(a == TAG("LEFT")) {
			}
		} else if(msg == TAG("PUSH")) {
			if(b == TAG("RRGT")) {
			} else if(b == TAG("RDWN")) {
				play_se(ED_SE_CANCEL);
				quit_page();
			}
		}

		if(IsValidObject(g_page) == 1) {
			SendMessage(g_page, TAG("FOCS"), TAG("RTRN"), 0, 0, 0);
		}
	}
}
