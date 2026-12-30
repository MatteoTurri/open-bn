// /opt0/bn/script/edclient/author.bnx: Small 2.1.0, sc -d0 -t0 -\ -C+ -P+ -;+ -iinclude
// The authentication page: checks the game, takes the PSBB ID and opens a service of the member

#include <core>
#include <bn>

#pragma dynamic 1280

#include "edpage.inc"

// g_state: the page shown
const STATE_INFORMATION = 0;    // the information of the game
const STATE_CERTIFICATE = 1;    // the PSBB ID is typed
const STATE_DEVICE = 2;         // the device to read it from
const STATE_SELECT_SERVICE = 3; // the services of the member
const STATE_SERVICE_DETAIL = 4; // the inquiry ID and the end of one
const STATE_NONE = 5;           // no page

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

// Opens the page that runs the queued downloads
open_download_page()
{
	return xmlLoadStart("$$BUILDIN_DOWNLOAD$$", _, _, XMLLOAD_MAIN);
}

#include "text.inc"

// Copies src with every from replaced by to
replace_all(dest[], src[], from[], to[], maxlen)
{
	new count; // always 0
	new from_len = strlen(from);
	new to_len = strlen(to);
	new src_pos;
	new dest_pos;

	for(;;) {
		new found = find_substring(src, from, src_pos);
		if(found < 0) { // the rest of the text
			copy_substring(dest, dest_pos, src, src_pos, -1, maxlen);
			return count;
		}
		copy_substring(dest, dest_pos, src, src_pos, found - src_pos, maxlen);
		dest_pos = dest_pos + (found - src_pos);
		append_string(dest, to, maxlen);
		dest_pos = dest_pos + to_len;
		src_pos = found + from_len;
	}

	return 0;
}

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

// Opens the download page for the content of node
open_download2_page(node)
{
	new args[512];
	new value[300];

	value[0] = 0;
	domGetData(node, "title", value, 300);
	append_string(args, "title=", 512);
	append_string(args, value, 512);
	value[0] = 0;
	domGetData(node, "album", value, 300);
	append_string(args, ";album=", 512);
	append_string(args, value, 512);
	value[0] = 0;
	domGetData(node, "cref", value, 300);
	if(0 == value[0]) {
		printf("cref must be set.\n");
		return 0;
	}
	xmlMakeFullPath(value, 300);
	append_string(args, ";cref=", 512);
	append_string(args, value, 512);
	value[0] = 0;
	domGetData(node, "thumbnail_image", value, 300);
	xmlMakeFullPath(value, 300);
	append_string(args, ";thumbnail_image=", 512);
	append_string(args, value, 512);
	value[0] = 0;
	domGetData(node, "nextref", value, 300);
	if(0 == value[0]) { // by default this page
		xmlGetURI(value, 300);
	}
	xmlMakeFullPath(value, 300);
	append_string(args, ";nextref=", 512);
	append_string(args, value, 512);
	xmlLoadStart("$$BUILDIN_DOWNLOAD2$$", "", args, XMLLOAD_MAIN);
	wait_xml_load();
	return 1;
}

// Returns 0 without an argument "ret" or "ref"
set_download_refs(node)
{
	new value[64];

	if(GetArg("ret", value, 64)) {
		domSetData(node, "nextref", value);
		if(GetArg("ref", value, 64)) {
			domSetData(node, "cref", value);
			if(GetArg("image", value, 64)) {
				domSetData(node, "thumbnail_image", value);
			}
			return 1;
		}
	}
	return 0;
}

// The arguments that become attributes of a DNAS download
new g_dnas_attrs[13][] = {
	"ver",
	"type",
	"title",
	"title_id",
	"dldata_size",
	"inst_size",
	"content_type",
	"pat_name",
	"pat_size",
	"inst_alloc_type",
	"do_id",
	"application_name",
	"jump_flag"
};

copy_args_to_tag(node, names[][], count)
{
	new value[64];

	while(--count >= 0) {
		if(GetArg(names[count], value, 64)) {
			domSetData(node, names[count], value);
		}
	}
	return 1;
}

// Queues a DNAS download and opens the download page
start_dnas_download(tag[])
{
	new node;

	if(node = domAddTag(domRoot(), tag)) {
		if(set_download_refs(node)) {
			if(copy_args_to_tag(node, g_dnas_attrs, 13)) {
				new sub_id[64];
				if(GetArg("title_sub_id", sub_id, 64)) {
					new sub_ids[64];
					replace_all(sub_ids, sub_id, ".", ";", 64); // "a.b" becomes "a;b"
					domSetData(node, "title_sub_id", sub_ids);
				}
				cdlQueAdd(node, -1);
				open_download_page();
				wait_xml_load();
			}
		}
	}
}

// The arguments that become attributes of a download
new g_download_attrs[2][2] = {"title", "album"};

start_download(tag[])
{
	new node;

	if(node = domAddTag(domRoot(), tag)) {
		if(set_download_refs(node)) {
			if(copy_args_to_tag(node, g_download_attrs, 2)) {
				open_download2_page(node);
			}
		}
	}
}

// Appends src URL encoded, or returns -1 without room
append_url_encoded(dest[], src[], maxlen)
{
	new c;
	new len = strlen(dest);

	for(new i; 0 != (c = src{i}); i++) {
		if(len >= maxlen << 2) { // four characters in a cell
			return -1;
		}
		if(c == ' ') { // a space becomes +
			dest{len++} = '+';
		} else if('a' <= c <= 'z' || 'A' <= c <= 'Z' || '0' <= c <= '9' || c == '*' || c == '-' || c == '.' || c == '@'
				|| c == '_') {
			dest{len++} = c;
		} else if(len + 3 < maxlen << 2) { // the others as %xx
			new hex[1];
			sprintf(hex, "%02x", c);
			dest{len++} = '%';
			dest{len++} = hex{0};
			dest{len++} = hex{1};
		} else {
			return -1;
		}
	}

	dest{len} = 0;
	return len;
}

append_post_field(post[], name[], value[], maxlen)
{
	if(strlen(post)) {
		append_string(post, "&", maxlen);
	}
	append_string(post, name, maxlen);
	append_string(post, "=", maxlen);
	append_url_encoded(post, value, maxlen);
}

// Opens the page of "ref" with a POST of the service
post_service_link(now_date[], service_id[], end_date[], inquiry_id[], ticket[])
{
	new url[64];

	if(GetArg("ref", url, 64)) {
		new post[128] = {0};
		append_post_field(post, "NowDate", now_date, 128);
		append_post_field(post, "CommonInqID", inquiry_id, 128);
		append_post_field(post, "ServiceID", service_id, 128);
		append_post_field(post, "EndDate", end_date, 128);
		append_post_field(post, "Ticket", ticket, 128);
		xmlLoadSetPost(1, post, strlen(post)); // 1: a form
		if(GetArg("refarg", post, 128)) {
			xmlLoadStart(url, _, post, XMLLOAD_MAIN);
		} else {
			xmlLoadStart(url, _, _, XMLLOAD_MAIN);
		}
		wait_xml_load();
	}
}

// Opens the service as the argument "tag" says
start_service(now_date[], service_id[], end_date[], inquiry_id[], ticket[])
{
	new tag[8];

	if(GetArg("tag", tag, 8)) {
		if(!strcmp(tag, "LINK")) {
			post_service_link(now_date, service_id, end_date, inquiry_id, ticket);
		} else if(!strcmp(tag, "Download")) {
			start_download(tag);
		} else if(!strcmp(tag, "DNAS_Download_nokey")) {
			start_dnas_download(tag);
		}
	}
	Destroy(Self());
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

new g_any_child3[1]; // empty: any element
new g_any_next3[1];

// Returns the first tag child whose attr is value, 0 if there is none
find_child_tag3(parent, tag[], attr[], value[])
{
	new name[64];
	new node;
	new len;

	for(node = domFirstChild(parent, g_any_child3); node; node = domNext(node, g_any_next3)) {
		domGetTagName(node, name, 64);
		if(0 != strcmp(tag, name)) {
			continue;
		}
		if(0 == strlen(attr) && 0 == strlen(value)) {
			return node;
		}
		len = domGetData(node, attr, name, 64);
		if(0 == len) {
			continue;
		}
		if(0 == strcmp(value, name)) {
			return node;
		}
	}

	return 0;
}

#include "dom.inc"

// Opens the next page and ends the script; direct ignores "retflag"
load_page(link_id[], args[] = "", direct)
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
	xmlLoadStart(url, _, page_args, XMLLOAD_MAIN);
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
	new node;

	// The one on the right
	node = domFindTag(domRoot(), "IMG_RESOURCE", "IMG_NEXT", 0);
	domGetData(node, "texture", buf, 64);
	texture = atoi(buf);
	domGetData(node, "w", buf, 64);
	tex_w = atof(buf);
	domGetData(node, "h", buf, 64);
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
	node = domFindTag(domRoot(), "IMG_RESOURCE", "IMG_NEXT_HI", 0);
	domGetData(node, "texture", buf, 64);
	texture = atoi(buf);
	domGetData(node, "w", buf, 64);
	tex_w = atof(buf);
	domGetData(node, "h", buf, 64);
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
	node = domFindTag(domRoot(), "IMG_RESOURCE", "IMG_PREV", 0);
	domGetData(node, "texture", buf, 64);
	texture = atoi(buf);
	domGetData(node, "w", buf, 64);
	tex_w = atof(buf);
	domGetData(node, "h", buf, 64);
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
	node = domFindTag(domRoot(), "IMG_RESOURCE", "IMG_PREV_HI", 0);
	domGetData(node, "texture", buf, 64);
	texture = atoi(buf);
	domGetData(node, "w", buf, 64);
	tex_w = atof(buf);
	domGetData(node, "h", buf, 64);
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
	xmlLoadStart(buf, bg_name, _, XMLLOAD_BG);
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

	for(node = domFirstChild(domRoot(), g_any_child3); node; node = domNext(node, g_any_next3)) {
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
		imgDecStart(buf, 0, 0, -1, 100, 0);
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
					break;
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

// Loads the sound effects of the element se_<index>
load_se(index)
{
	new id[32];

	sprintf(id, "se_%d", index);
	new bd[256];
	new hd[256];
	get_tag_attr("SE", id, "bd", bd, 256);
	get_tag_attr("SE", id, "hd", hd, 256);
	soundSeLoadStart(bd, hd);
	new ret = wait_se_load();
	return ret;
}

#include "background.inc"

// Plays the BGM of the element bgm_<index> from the start, unless it is loaded already
play_bgm(index)
{
	printf("MIDI No. = %d\n", index);
	new id[32];
	sprintf(id, "bgm_%d", index);
	new bd[256];
	new hd[256];
	new sq[256];
	get_tag_attr("BGM", id, "bd", bd, 256);
	get_tag_attr("BGM", id, "hd", hd, 256);
	get_tag_attr("BGM", id, "sq", sq, 256);
	xmlMakeFullPath(bd, 256);
	xmlMakeFullPath(hd, 256);
	xmlMakeFullPath(sq, 256);
	new info[256];
	soundGetInfo(SNDINFO_BGM_STATE, info, 256);
	if(0 != info[0]) {
		new changed;
		soundGetInfo(SNDINFO_BGM_BD, info, 256);
		if(strcmp(info, bd)) {
			changed = 1;
		}
		soundGetInfo(SNDINFO_BGM_HD, info, 256);
		if(strcmp(info, hd)) {
			changed = 1;
		}
		soundGetInfo(SNDINFO_BGM_SQ, info, 256);
		if(strcmp(info, sq)) {
			changed = 1;
		}
		if(!changed) { // the same files
			printf("same bgm files has already been loaded.\n");
			return;
		}
	}

	new ret;
	soundBgmLoadStart(bd, hd, sq);
	ret = wait_bgm_load();
	printf("soundBgmLoadWait::ret = %d\n", ret);
	soundBgmSeek(0);
	soundBgmPlay();
}

#include "sysconf.inc"

// The server of the paid services, by https
new g_server_host[] = "lib.feega.sonyfinance.co.jp";
new g_server_port = 14020;
new g_client_name[] = "BBnavi"; // never sent
new g_client_version[] = "1.0.0";

// Sends a request and waits; with cancelable 1 cross cancels it
run_eds_request(request, page_id[], focus_obj, arrows[], cancelable)
{
	new msg;
	new a;
	new b;
	new c;
	new start_tick;
	new ret;
	new page;
	new slide_in;
	new slide_dir;

	slide_in = SLIDE_IN_NONE; // redundant as written
	slide_in = 0; // acts as SLIDE_IN_NONE
	if(0 != arrows[PAGE_ARROW_NEXT]) {
		update_page_arrows(arrows, 0, 0, 1, 1); // no arrows while it waits
	}
	ret = edsClientRequest(request);
	if(ret < 0) {
		printf("@@@ failed edsClientRequest [%d]\n", ret);
		return ret;
	}
	SystemCommand(SYSCMD_BUSY, 1);
	if(cancelable == 1) {
		new label[16]; // "Abort", for the cross button
		label{0} = 0xE4;
		label{1} = 0xB8;
		label{2} = 0xAD;
		label{3} = 0xE6;
		label{4} = 0x96;
		label{5} = 0xAD;
		label{6} = 0;
		SetSystemParam(SYS_PADHELP, PADHELP_CROSS);
		SetSystemParamStr(SYS_STR_PADHELP_RD, label);
	} else {
		SetSystemParam(SYS_PADHELP, 0);
	}
	start_tick = tickcount();
	new busy = 1;
	for(;;) {
		while(RecvMessage(msg, a, b, c)) { // throw away the messages
		}
		new pressed;
		PadState(_, pressed, _, _, -1);
		if(pressed & PAD_CROSS) {
			if(cancelable == 1) {
				if(0 == busy) { // the answer has come already
					if(0 != page) {
						close_ed_page(page, focus_obj, slide_dir);
					}
					ret = EDS_CANCELED;
					break;
				} else {
					edsClientCancel(); // ret becomes EDS_CANCELED
					printf("@@@@ edsClientCancel()\n");
				}
			}
		}

		if(busy == 1) {
			busy = edsClientSync(ret);
		}
		if(busy == 1) {
			if(0 == page) {
				start_tick = tickcount() < start_tick ? tickcount() : start_tick;
				if(tickcount() - start_tick > 5000) { // the wait page opens after 5 seconds
					page = open_ed_page(page_id, focus_obj, slide_in);
					SetPubVar(page, "g_iOpenSE", ED_SE_WAIT_OPEN);
					SetPubVar(page, "g_iCloseSE", ED_SE_WAIT_CLOSE);
					SendMessage(page, TAG("FOCS"), TAG("FOUT"), 0, 0, 0);
					start_tick = tickcount();
				}
			} else {
			}
		} else if(0 != page) {
			start_tick = tickcount() < start_tick ? tickcount() : start_tick;
			if(tickcount() - start_tick > 3000) { // and stays for 3 seconds
				close_ed_page(page, focus_obj, slide_dir);
				break;
			}
		} else {
			break;
		}
		sleep;
	}

	while(RecvMessage(msg, a, b, c)) { // throw away the messages
	}
	SystemCommand(SYSCMD_BUSY, 0);
	if(ret < 0) {
		printf("@@@ request failed [%d]\n", ret);
		if(ret == EDS_CANCELED) {
		} else if(ret <= EDS_NETWORK_ERROR && ret > -3000) { // an error of the connection
			ret = EDS_NETWORK_ERROR;
		}
		return ret;
	}

	return 0;
}

#include "validate.inc"

#include "pfs.inc"

new g_no_inquiry_head[1]; // empty: the inquiry ID is too short
new g_no_inquiry_tail[1];
new g_default_game_id[1]; // empty: no game without the arguments
new g_default_game_passwd[1];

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

get_game_id(id[], maxlen)
{
	new found;
	found = GetArg(g_arg_game_id, id, maxlen);
	if(0 == found) { // no argument
		copy_string(id, g_default_game_id, maxlen);
	}
}

get_game_passwd(passwd[], maxlen)
{
	new found;
	found = GetArg(g_arg_game_passwd, passwd, maxlen);
	if(0 == found) {
		copy_string(passwd, g_default_game_passwd, maxlen);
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

get_unload_bgm_arg()
{
	new unload;
	new value[32];
	new found;

	found = GetArg(g_arg_unload_bgm, value, 32);
	if(0 == found) {
		return;
	}
	unload = atoi(value);
	return 0 == unload || unload == 1 ? unload : 0;
}

// At the top left of the page
create_title2(text_id[])
{
	new font_size;
	new Float:x;
	new Float:y;
	new Float:tex_w;
	new Float:tex_h;
	new text[64];
	new plane;
	new tex;
	new node = domFindTag(domRoot(), "TEXT", text_id, 0);

	domGetData(node, "value", text, 64);
	font_size = 16;
	imgDecStringStart(text, font_size, 64, 64, 0);
	while(IMG_DONE != wait_image_decode()) {
		imgDecStringStart(text, font_size, 64, 64, 0);
	}
	x = 64.0;
	y = 88.0 + 20.0;
	tex = imgTexID();
	tex_w = float(imgTexWidth());
	tex_h = float(imgTexHeight());
	x = x + 0.5 * tex_w;
	plane = CreatePlane(Disp2D(0));
	SetTexture(plane, tex, 0, -1);
	SetPos(plane, x, y, 0.0, 0);
	SetColor(plane, 1.0, 1.0, 1.0, 0.0);
	SetScale(plane, tex_w, tex_h, 1.0);
	AnimColor(plane, 1.0, 1.0, 1.0, 1.0, 200.0, 0.0, ANIM_FUNC_LINEAR);
	return plane;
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
	dialog_node = find_child_tag3(domRoot(), "dialog", "id", dialog_id);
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
		red = 0.549;
		green = 0.0784;
		blue = 0.1961;
		se_open = ED_SE_ERROR_OPEN;
		se_close = ED_SE_ERROR_CLOSE;
	} else if(0 == strcmp("moment", buf)) { // closes by itself
		wait_time = 3000;
	} else {
		printf("@@@@@ Unknow PopDialog type : [%s]\n", buf);
	}
	set_pad_help_labels2(buttons);
	for(node = domFirstChild(dialog_node, g_any_child3); node; node = domNext(node, g_any_next3)) {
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
	for(node = domFirstChild(dialog_node, g_any_child3); node; node = domNext(node, g_any_next3)) {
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
	for(node = domFirstChild(dialog_node, g_any_child3); node; node = domNext(node, g_any_next3)) {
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

// Fills the menu of the devices; returns how many it has
build_device_menu(&menu)
{
	new i;
	new status;
	new count;
	new buf[64];
	new devices[3] = {EDS_DEVICE_CARD1, EDS_DEVICE_CARD2, EDS_DEVICE_HDD};
	new text_ids[3][6] = {"msged_savemc_device_mc1", "msged_savemc_device_mc2", "msged_savemc_device_hdd"};

	// The state of the memory cards
	edsClientPoll();
	while(edsClientSync(status)) {
		sleep;
	}
	if(0 != menu) { // the menu of the last time
		domRemoveTag(menu);
		menu = 0;
	}
	menu = domAddTag(domRoot(), "menu");
	domSetData(menu, "id", "menu_device");
	for(i = 0; i < 3; i++) {
		if(0 == is_device_ready(devices[i], status)) {
			continue;
		}
		new item = domAddTag(menu, "item");
		sprintf(buf, "%d", count);
		domSetData(item, "id", buf);
		get_tag_attr("TEXT", text_ids[i], "value", buf, 64);
		domSetData(item, "value", buf);
		sprintf(buf, "%d", devices[i]);
		domSetData(item, "device", buf); // read by get_item_device
		count++;
	}

	return count;
}

get_item_device(menu, index)
{
	new device;
	new text[64];
	new node;
	sprintf(text, "%d", index);
	node = domFindTag(menu, "item", text, 0); // index is the id of the item
	domGetData(node, "device", text, 64);
	device = atoi(text);
	return device;
}

new g_dialog_tag2[] = "dialog";
new g_type_attr2[4] = {0x74797065, 0, 0x64657669, 0x63650000}; // "type", then "device"

wait_eds_with_dialog2(focus_obj, dialog_id[])
{
	new ret;
	new buf[128];
	new args[512];
	new dialog_node;
	new node;
	new len;

	dialog_node = domFindTag(domRoot(), g_dialog_tag2, dialog_id, 0);
	len = domGetData(dialog_node, g_type_attr2, buf, 128);

	// The message, a line for each text element
	args = "";
	append_string(args, "msg=", 512);
	for(node = domFirstChild(dialog_node, g_any_child3); node; node = domNext(node, g_any_next3)) {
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
		append_string(args, buf, 512);
		append_string(args, "\n", 512);
	}

	append_string(args, ";", 512);
	new dialog = CreateNull(Disp2D(0));
	SetPos(dialog, 320.0, 260.0, 0.0, 0);
	AttachScript(dialog, _, "dialog", args);
	SetPubVar(dialog, "manager", Self());
	SetPubVar(dialog, "focus", focus_obj);
	SetPubVar(dialog, "se_open", ED_SE_WAIT_OPEN);
	SetPubVar(dialog, "se_ok", ED_SE_DECIDE);
	SetPubVar(dialog, "se_cancel", ED_SE_CANCEL);
	SetPubVar(dialog, "se_cursor", ED_SE_CURSOR);

	// Wait for the operation
	while(edsClientSync(ret)) {
		sleep;
	}

	// Close the dialog
	SetPubVar(dialog, "canceled", 1);
	for(;;) {
		if(ScriptState(dialog) == SCRIPT_FINISHED) {
			break;
		}
		sleep;
	}

	Destroy(dialog);
	play_se(ED_SE_WAIT_CLOSE);
	return ret;
}

#include "card.inc"

// The devices ready, a bit for each, the cards first
get_ready_devices()
{
	new i;
	new status;
	new mask;
	new devices[3] = {EDS_DEVICE_CARD1, EDS_DEVICE_CARD2, EDS_DEVICE_HDD};

	edsClientPoll();
	while(edsClientSync(status)) {
		sleep;
	}
	for(i = 0; i < 3; i++) {
		if(0 == is_device_ready(devices[i], status)) {
			continue;
		}
		mask = mask | 1 << i;
	}

	return mask;
}

// Deletes the ID on a device; returns 1 when done
run_eds_remove(focus_obj, device, dialog_id[], &status)
{
	new ok;

	status = edsClientRemove(device);
	if(status < 0) {
		printf("@@@ Error edsClientRemove() : [%d]\n", status);
		return 0;
	}
	status = wait_eds_with_dialog2(focus_obj, dialog_id);
	switch(status) {
		case 0: {
			ok = 1;
		}
		case EDS_INVALID_PARAM: { // the caller tells the errors
		}
		case EDS_NO_CARD: {
		}
		case EDS_FILE_STATE: {
		}
		case EDS_CARD_CHANGED: {
		}
		default: {
			printf("@@@@ Error : Unknown delete status. : [%d]\n", status);
		}
	}

	return ok;
}

new g_focus;
new g_state = STATE_NONE;
new g_next_state = STATE_NONE; // opened by the next enter_state
new g_page;
new g_page_slide = SLIDE_IN_NONE; // how the next page slides in
new g_arrows[4]; // PAGE_ARROW_*
new g_psbb_id[16]; // typed, or read from a device
new g_password[8];
new g_now_date[64];
new g_inquiry_id[64];
new g_service_id[32]; // the service chosen, as the next two
new g_end_date[32];
new g_ticket[64];
new g_service_cursor; // the item in its menu
new g_device; // where the ID was read from
new g_text[12288]; // the arguments of a page, or the information
new g_service_menu;
new g_device_cursor;
new g_device_menu; // the menu element of the devices
new g_game_id[64];
new g_game_passwd[64];
new g_has_services;
new g_has_devices;
new g_input_valid; // 1 lights the arrow to the next page
new g_ready_devices; // when the device page opened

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
	if(0 == get_unload_bgm_arg()) {
		play_bgm(0);
	}
	load_se(0);
	g_focus = create_focus_plane2("focus");
	load_image_resources2();
	create_page_arrows(g_arrows);

	// The client of the shop server
	ret = edsClientInit(g_server_host, g_server_port);
	if(ret < 0) {
		printf("@@@@ Error : client init fail.\n");
		load_page("LINK_TOP", _, 0);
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
	pop_dialog(g_focus, "DIALOG_SSL");
	create_title2("dummy_msged_author_title");
	fetch_information();
	g_next_state = STATE_INFORMATION;
}

enter_state()
{
	if(g_state == g_next_state) {
		return;
	}
	g_state = g_next_state;
	switch(g_state) {
		case STATE_INFORMATION: {
			open_information_page();
		}
		case STATE_CERTIFICATE: {
			open_certificate_page();
		}
		case STATE_DEVICE: {
			open_device_page();
		}
		case STATE_SELECT_SERVICE: {
			open_select_service_page();
		}
		case STATE_SERVICE_DETAIL: {
			open_service_detail_page();
		}
		default: {
		}
	}
}

update_state()
{
	switch(g_state) {
		case STATE_INFORMATION: {
			update_information_page();
		}
		case STATE_CERTIFICATE: {
			update_certificate_page();
		}
		case STATE_DEVICE: {
			update_device_page();
		}
		case STATE_SELECT_SERVICE: {
			update_select_service_page();
		}
		case STATE_SERVICE_DETAIL: {
			update_service_detail_page();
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
	fade_ed_background(0.0, 600.0);
	stop_bgm();
	load_page("LINK_TOP", _, 0);
}

// Checks the game and gets its information
fetch_information()
{
	new ret;
	new buf[64];

	edsClientSetStr(EDS_FIELD_GROUP_ID, g_game_id);
	edsClientSetStr(EDS_FIELD_GROUP_PASSWD, g_game_passwd);
	ret = run_eds_request(EDS_REQ_GET_GROUP_CHARGE_INFO, "PAGE_SERVER_CONNECT", g_focus, g_arrows, 1);
	if(ret < 0) {
		if(ret == EDS_CANCELED) { // leaves without a dialog
		} else if(ret == EDS_NETWORK_ERROR) {
			pop_dialog(g_focus, "ERR_DIALOG_NETWORK_DISCONNECT");
		} else {
			pop_dialog(g_focus, "ERR_DIALOG_ED_SYSTEM");
		}
		quit_page();
		return 0;
	}

	ret = edsClientGetInt(GROUP_CHARGE_GROUP_AUTH_STATUS);
	if(0 != ret) { // the game is refused
		pop_dialog(g_focus, "ERR_DIALOG_GROUP_AUTHNG");
		quit_page();
		return 0;
	}

	ret = edsClientGetInt(GROUP_CHARGE_SERVICE_STATUS);
	if(0 != ret) { // the service cannot be used
		pop_dialog(g_focus, "ERR_DIALOG_SERVICE_NG");
		quit_page();
		return 0;
	}

	// Free or charged
	ret = edsClientGetInt(GROUP_CHARGE_CHARGE_STATUS);
	switch(ret) {
		case CHARGE_STATUS_FREE: {
			pop_dialog(g_focus, "DIALOG_FREE");
		}
		case CHARGE_STATUS_CHARGED: {
			pop_dialog(g_focus, "DIALOG_CHARGE");
		}
		default: {
		}
	}

	ret = edsClientGetStr(GROUP_CHARGE_MSG_CODE, buf, 64); // not read
	edsClientGetStr(GROUP_CHARGE_MESSAGE, g_text, 12288);
	set_text_value("mess_infomation", g_text);
	return 1;
}

// Logs in and gets the services of the member
fetch_services()
{
	new ret;
	new buf[64];

	edsClientSetStr(EDS_FIELD_GROUP_ID, g_game_id);
	edsClientSetStr(EDS_FIELD_AUTH_SYSTEM_ID, "001");
	edsClientSetStr(EDS_FIELD_AUTH_ID, g_psbb_id);
	edsClientSetStr(EDS_FIELD_AUTH_PASSWD, g_password);
	ret = run_eds_request(EDS_REQ_AUTH_GROUP, "PAGE_SERVER_CONNECT", g_focus, g_arrows, 1);
	if(ret < 0) {
		if(ret == EDS_CANCELED) {
			set_next_state(g_state); // opens the same page again
		} else if(ret == EDS_NETWORK_ERROR) {
			pop_dialog(g_focus, "ERR_DIALOG_NETWORK_DISCONNECT");
			quit_page();
		} else {
			pop_dialog(g_focus, "ERR_DIALOG_ED_SYSTEM");
			quit_page();
		}
		return 0;
	}

	ret = edsClientGetInt(AUTH_GROUP_GROUP_AUTH_STATUS);
	if(0 != ret) { // the game is refused
		pop_dialog(g_focus, "ERR_DIALOG_GROUP_AUTHNG");
		quit_page();
		return 0;
	}

	ret = edsClientGetInt(AUTH_GROUP_SERVICE_STATUS);
	if(0 != ret) { // the service cannot be used
		pop_dialog(g_focus, "ERR_DIALOG_SERVICE_NG");
		quit_page();
		return 0;
	}

	ret = edsClientGetInt(AUTH_GROUP_PURCHASE_STATUS);
	if(0 != ret) { // the member cannot buy
		pop_dialog(g_focus, "ERR_DIALOG_BUY_NG");
		quit_page();
		return 0;
	}

	ret = edsClientGetInt(AUTH_GROUP_AUTH_STATUS);
	if(0 != ret) { // the ID is refused
		pop_dialog(g_focus, "ERR_DIALOG_AUTHNG");
		set_next_state(STATE_CERTIFICATE); // type the ID again
		return 0;
	}

	ret = edsClientGetStr(EDS_SERVER_DATE, g_now_date, 64);
	ret = edsClientGetStr(AUTH_GROUP_COMMON_INQ_ID, g_inquiry_id, 64);
	if(0 != g_service_menu) { // the menu of the last log in
		domRemoveTag(g_service_menu);
		g_service_menu = 0;
	}
	g_service_menu = domAddTag(domRoot(), "menu");
	domSetData(g_service_menu, "id", "select_game");
	new count = edsClientGetInt(AUTH_GROUP_COUNT);
	new n;
	for(new i; i < count; i++) {
		if(edsClientEnter(i) < 0) {
			continue;
		}
		new item;
		item = domAddTag(g_service_menu, "item");
		ret = edsClientGetStr(SERVICE_SERVICE_ID, buf, 64);
		domSetData(item, "id", buf);
		ret = edsClientGetStr(SERVICE_NAME, buf, 64);
		domSetData(item, "value", buf);
		ret = edsClientGetStr(SERVICE_PARENT_SERVICE_ID, buf, 64);
		domSetData(item, "parent", buf);
		ret = edsClientGetInt(SERVICE_SERVICE_STATUS);
		sprintf(buf, "%d", ret);
		domSetData(item, "status", buf);
		ret = edsClientGetStr(SERVICE_END_DATE, buf, 64);
		domSetData(item, "enddate", buf);
		ret = edsClientGetStr(SERVICE_TICKET, buf, 64);
		domSetData(item, "ticket", buf);
		edsClientLeave();
		n++;
	}

	g_has_services = n > 0 ? 1 : 0;
	return 1;
}

open_information_page()
{
	g_text = "";
	g_page = open_ed_page("PAGE_INFOMATION", g_focus, g_page_slide, g_text);
}

// Circle goes on with an ID, cross leaves
update_information_page()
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
			if(b == TAG("RRGT")) { // circle
				play_se(ED_SE_DECIDE);
				close_ed_page(g_page, g_focus, SLIDE_OUT_NONE);
				new choice = pop_dialog(g_focus, "DIALOG_USE_IDPASSWORD");
				if(0 == choice) { // read a saved ID
					set_next_state(STATE_DEVICE);
				} else {
					set_next_state(STATE_CERTIFICATE); // type it
				}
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
	g_input_valid = is_id_input_valid();
	update_page_arrows(g_arrows, 0, 1, g_input_valid, 1); // lit when the ID is well formed
}

// Right logs in, triangle registers, cross leaves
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
				update_page_arrows(g_arrows, 0, 1, g_input_valid, 1);
			} else if(0 == strcmp("password", name)) {
				wait_message_str(TAG("STR"), g_password, 8);
				g_input_valid = is_id_input_valid();
				update_page_arrows(g_arrows, 0, 1, g_input_valid, 1);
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
					new ok = fetch_services();
					if(ok == 1) {
						set_next_state(STATE_SELECT_SERVICE);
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
				play_se(ED_SE_CANCEL);
				quit_page();
			}
			if(b == TAG("RUP")) { // triangle: the registration
				edsClientExit();
				kill_object(g_focus);
				g_text = "";
				append_member_args(g_text, 12288);
				sprintf(name, "%s=2;", g_arg_retflag); // RETFLAG_AUTHOR
				append_string(g_text, name, 12288);
				load_page("LINK_REGIST", g_text, 1);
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

open_device_page()
{
	new count;

	g_ready_devices = get_ready_devices();
	count = build_device_menu(g_device_menu);
	g_has_devices = count > 0 ? 1 : 0;
	g_text = "";
	g_page = open_ed_page("PAGE_SELECT_DEVICE", g_focus, g_page_slide, g_text);
	update_page_arrows(g_arrows, 0, 1, 1, 1);
}

// Circle reads the ID from the device chosen, cross leaves
update_device_page()
{
	new msg;
	new a;
	new b;
	new c;
	new name[64];
	new devices = get_ready_devices();

	if(g_ready_devices != devices) { // a card was put in or taken out
		set_next_state(STATE_DEVICE);
		close_ed_page(g_page, g_focus, SLIDE_OUT_NONE);
		while(RecvMessageStr(msg, name, 64)) { // throw away the messages
		}
		while(RecvMessage(msg, a, b, c)) { // throw away the messages
		}
		return;
	}

	// "FOCS" direction; "PUSH" _, button; "PARM"
	while(RecvMessage(msg, a, b, c)) {
		if(msg == TAG("FOCS")) {
			SendMessage(g_page, TAG("FOCS"), TAG("FOUT"), 0, 0, 0);
			if(a == TAG("RIGT")) {
			} else if(a == TAG("LEFT")) {
			}
			if(IsValidObject(g_page) == 1) {
				SendMessage(g_page, TAG("FOCS"), TAG("RTRN"), 0, 0, 0);
			}
		} else if(msg == TAG("PUSH")) {
			SendMessage(g_page, TAG("FOCS"), TAG("FOUT"), 0, 0, 0);
			if(b == TAG("RRGT")) { // circle
				if(g_has_devices == 1) {
					load_saved_id(g_device_cursor);
				}
			} else if(b == TAG("RDWN")) { // cross
				play_se(ED_SE_CANCEL);
				new choice = pop_dialog(g_focus, "DIALOG_ABORT");
				if(0 == choice) { // yes
					quit_page();
				} else {
				}
			}

			if(IsValidObject(g_page) == 1) {
				SendMessage(g_page, TAG("FOCS"), TAG("RTRN"), 0, 0, 0);
			}
		} else if(msg == TAG("PARM")) { // the item, sent before the button
			wait_message_str(TAG("ID"), name, 64);
			if(0 == strcmp("item0", name)) {
				wait_message(TAG("VAL"), a);
				g_device_cursor = a;
			}
		}
	}
}

// Logs in with the ID saved on a device
load_saved_id(item)
{
	new ok;

	close_ed_page(g_page, g_focus, SLIDE_OUT_LEFT);
	g_device = get_item_device(g_device_menu, item);
	switch(g_device) {
		case EDS_DEVICE_CARD1: {
			ok = load_card_id(EDS_DEVICE_CARD1);
		}
		case EDS_DEVICE_CARD2: {
			ok = load_card_id(EDS_DEVICE_CARD2);
		}
		case EDS_DEVICE_HDD: {
			ok = load_hdd_id(EDS_DEVICE_HDD);
		}
		default: {
		}
	}

	if(ok == 1) {
		ok = fetch_services();
		if(ok == 1) {
			set_next_state(STATE_SELECT_SERVICE);
			g_page_slide = SLIDE_IN_RIGHT;
		} else {
			g_page_slide = SLIDE_IN_LEFT;
		}
	} else {
		set_next_state(STATE_DEVICE);
		g_page_slide = SLIDE_IN_LEFT;
	}
}

open_select_service_page()
{
	{
		// The cursor goes back to the last choice
		new node;
		node = find_child_tag3(domRoot(), "page", "id", "PAGE_SELECT_SERVICE");
		node = find_child_tag3(node, "item", "id", "item0");
		domRemoveData(node, "current");
		sprintf(g_text, "%d", g_service_cursor);
		domSetData(node, "current", g_text);
	}
	g_text = "";
	g_page = open_ed_page("PAGE_SELECT_SERVICE", g_focus, g_page_slide, g_text);
	update_page_arrows(g_arrows, 0, 0, 1, 1);
}

// Right opens the service, circle shows it, cross leaves
update_select_service_page()
{
	new msg;
	new a;
	new b;
	new c;
	new name[64];

	// "FOCS" direction; "PUSH" _, button; "PARM"
	while(RecvMessage(msg, a, b, c)) {
		if(msg == TAG("FOCS")) {
			SendMessage(g_page, TAG("FOCS"), TAG("FOUT"), 0, 0, 0);
			if(a == TAG("RIGT")) {
				if(g_has_services == 1) {
					close_ed_page(g_page, g_focus, SLIDE_OUT_NONE);
					new item;
					item = find_nth_child_tag2(g_service_menu, "item", g_service_cursor);
					domGetData(item, "id", g_service_id, 32);
					domGetData(item, "enddate", g_end_date, 32);
					domGetData(item, "ticket", g_ticket, 64);
					start_service(g_now_date, g_service_id, g_end_date, g_inquiry_id, g_ticket);
				}
			} else if(a == TAG("LEFT")) {
			}
			if(IsValidObject(g_page) == 1) {
				SendMessage(g_page, TAG("FOCS"), TAG("RTRN"), 0, 0, 0);
			}
		} else if(msg == TAG("PUSH")) {
			SendMessage(g_page, TAG("FOCS"), TAG("FOUT"), 0, 0, 0);
			if(b == TAG("RRGT")) {
				if(g_has_services == 1) {
					set_next_state(STATE_SERVICE_DETAIL);
					close_ed_page(g_page, g_focus, SLIDE_OUT_NONE);
				}
			} else if(b == TAG("RDWN")) {
				play_se(ED_SE_CANCEL);
				quit_page();
			}
			if(IsValidObject(g_page) == 1) {
				SendMessage(g_page, TAG("FOCS"), TAG("RTRN"), 0, 0, 0);
			}
		} else if(msg == TAG("PARM")) {
			wait_message_str(TAG("ID"), name, 64);
			if(0 == strcmp("item0", name)) {
				wait_message(TAG("VAL"), a);
				g_service_cursor = a;
			}
		}
	}
}

// Shows the inquiry ID and the end of the service
open_service_detail_page()
{
	new buf[64];
	new end_date[64];
	new item;

	item = find_nth_child_tag2(g_service_menu, "item", g_service_cursor);
	g_text = "";
	{
		new head[8];
		new tail[8];
		split_inquiry_id(g_inquiry_id, head, tail, 8, 8);
		get_tag_attr("TEXT", "msged_member_entry_tablelist_inquiry", "value", buf, 64);
		sprintf(buf, buf, head, tail); // the text is the format
		sprintf(buf, "inqid=%s;", buf);
		append_string(g_text, buf, 12288);
	}

	// The end of the service
	domGetData(item, "enddate", end_date, 64);
	get_tag_attr("TEXT", "msged_buy_contents_expire", "value", buf, 64);
	sprintf(buf, buf, end_date);
	sprintf(buf, "expire=%s;", buf);
	append_string(g_text, buf, 12288);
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

// Reads the ID of a memory card; returns 1 when read
load_card_id(device)
{
	new status;
	new ok;

	status = edsClientLoad(device);
	if(status < 0) {
		printf("@@@ Error edsClientLoad() : [%d]\n", status);
		pop_dialog(g_focus, "ERR_DIALOG_LOAD_FAIL");
		quit_page();
	}

	while(edsClientSync(status)) {
		sleep;
	}
	switch(status) {
		case 0: {
			edsClientGetParam(EDS_FIELD_AUTH_ID, g_psbb_id, 16);
			edsClientGetParam(EDS_FIELD_AUTH_PASSWD, g_password, 8);
			ok = 1;
		}
		case EDS_INVALID_PARAM: {
			new choice = pop_dialog(g_focus, "DIALOG_MC_INVALID_PARAM");
			if(0 == choice) { // delete it
				ok = remove_bad_card_id(device);
			} else {
			}
		}
		case EDS_INVALID_ID: { // cannot be decrypted
			new choice = pop_dialog(g_focus, "DIALOG_MC_INVALID_ID");
			if(0 == choice) {
				ok = remove_bad_card_id(device);
			} else {
			}
		}
		case EDS_NO_CARD: {
			pop_dialog(g_focus, "DIALOG_NO_CARD");
		}
		case EDS_UNFORMATTED: {
			pop_dialog(g_focus, "DIALOG_UNFORMAT");
		}
		case EDS_NO_SPACE: {
			pop_dialog(g_focus, "DIALOG_NO_SPACE");
		}
		case EDS_FILE_STATE: { // no ID there
			pop_dialog(g_focus, "DIALOG_NO_EXIST_FILE");
			quit_page();
		}
		case EDS_BAD_VERSION: {
			new choice = pop_dialog(g_focus, "DIALOG_MC_NOSUPPORT_VERSION");
			if(0 == choice) {
				ok = remove_bad_card_id(device);
			} else {
			}
		}
		case EDS_CARD_CHANGED: {
			pop_dialog(g_focus, "DIALOG_CHANGE_CARD");
		}
		default: {
		}
	}

	return ok;
}

// Deletes an ID that cannot be read; stays if the card is out or changed
remove_bad_card_id(device)
{
	new status;
	new ok;

	ok = run_eds_remove(g_focus, device, "DIALOG_DELETE_MEMORY_CARD", status);
	if(ok == 1) {
		pop_dialog(g_focus, "DIALOG_DELETE_COMPLETE");
		quit_page();
	} else if(status == EDS_NO_CARD) {
		pop_dialog(g_focus, "DIALOG_NO_CARD");
	} else if(status == EDS_CARD_CHANGED) {
		pop_dialog(g_focus, "DIALOG_CHANGE_CARD");
	} else {
		pop_dialog(g_focus, "ERR_DIALOG_DELETE_FAIL");
		quit_page();
	}
	return ok;
}

// Reads the ID of the hard disk; returns 1 when read
load_hdd_id(device)
{
	new status;
	new ok;

	status = edsClientLoad(device);
	if(status < 0) {
		printf("@@@ Error edsClientLoad() : [%d]\n", status);
		pop_dialog(g_focus, "ERR_DIALOG_LOAD_FAIL");
		quit_page();
	}

	while(edsClientSync(status)) {
		sleep;
	}
	switch(status) {
		case 0: {
			edsClientGetParam(EDS_FIELD_AUTH_ID, g_psbb_id, 16);
			edsClientGetParam(EDS_FIELD_AUTH_PASSWD, g_password, 8);
			ok = 1;
		}
		case EDS_INVALID_PARAM: {
			new choice = pop_dialog(g_focus, "DIALOG_HDD_INVALID_PARAM");
			if(0 == choice) {
				ok = remove_bad_hdd_id(device);
			} else {
			}
		}
		case EDS_INVALID_ID: {
			new choice = pop_dialog(g_focus, "DIALOG_HDD_INVALID_ID");
			if(0 == choice) {
				ok = remove_bad_hdd_id(device);
			} else {
			}
		}
		case EDS_NO_SPACE: {
			pop_dialog(g_focus, "DIALOG_NO_SPACE");
		}
		case EDS_FILE_STATE: {
			pop_dialog(g_focus, "DIALOG_NO_EXIST_FILE");
			quit_page();
		}
		case EDS_BAD_VERSION: {
			new choice = pop_dialog(g_focus, "DIALOG_HDD_NOSUPPORT_VERSION");
			if(0 == choice) {
				ok = remove_bad_hdd_id(device);
			} else {
			}
		}
		default: {
			printf("@@@@ Error edsClientLoad() : Unknown status : [%d]\n", status);
		}
	}

	return ok;
}

// Deletes the ID of the hard disk and leaves the page
remove_bad_hdd_id(device)
{
	new status;
	new ok;

	ok = run_eds_remove(g_focus, device, "DIALOG_DELETE_HDD", status);
	if(ok == 1) {
		pop_dialog(g_focus, "DIALOG_DELETE_COMPLETE");
		quit_page();
	} else {
		pop_dialog(g_focus, "ERR_DIALOG_DELETE_FAIL");
		quit_page();
	}
	return ok;
}

#include "edsid.inc"
