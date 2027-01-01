// Objects from the elements SPRITE, LABEL, TEXT and MENU and their COMPONENT, older than include/dialog

#if defined _component_included
	#endinput
#endif
#define _component_included

#include <bn>

// An IMG element, that covers what is behind
stock create_image(id[], parent)
{
	new plane;
	new texture, width, height;

	if(0 == parent) {
		plane = CreatePlane(Disp2D(0));
	} else {
		plane = CreatePlane(parent);
	}

	if(0 != (texture = load_texture(id, width, height))) { SetTexture(plane, texture, 0); }

	SetPos(plane, 0.0, 0.0, 0.0, Disp2D(0));
	SetLocalScale(plane, float(width), float(height), 0.0);
	SetColor(plane, 1.0, 1.0, 1.0, 1.0);
	SetOptionI(plane, TAG("ALPH"), BLEND_COPY);
	SetOptionI(plane, TAG("FDEG"), 0);
	SetOptionI(plane, TAG("ZSRT"), ZSORT_NONE);
	return plane;
}

// A texture that is there already
stock create_plane(texture, width, height, parent)
{
	new plane;

	if(0 == parent) {
		plane = CreatePlane(Disp2D(0));
	} else {
		plane = CreatePlane(parent);
	}

	if(0 != texture) { SetTexture(plane, texture, 0); }

	SetPos(plane, 0.0, 0.0, 0.0, Disp2D(0));
	SetLocalScale(plane, float(width), float(height), 0.0);
	SetColor(plane, 1.0, 1.0, 1.0, 1.0);
	SetOptionI(plane, TAG("ALPH"), BLEND_ALPHA);
	SetOptionI(plane, TAG("FDEG"), 0);
	SetOptionI(plane, TAG("ZSRT"), ZSORT_NONE);
	return plane;
}

stock create_texture_plane(id[], parent)
{
	new width, height;
	new plane;

	printf("%s\n", id);

	new texture = get_texture_size(id, width, height);
	if(0 == texture) { // redundant as written
		plane = create_image(id, parent);
	} else {
		printf("%s(%f,%f)\n", id, float(width), float(height));
		plane = create_plane(texture, width, height, parent);
	}
	return plane;
}

const TEXTURE_MAX = 32;

// The textures loaded; nothing fills them
new g_texture_ids[64][32]; // TEXTURE_MAX are used
new g_texture_sizes[2][TEXTURE_MAX]; // widths and heights
new g_textures[TEXTURE_MAX];

// The texture too, or 0
stock get_texture_size(id[], &width, &height)
{
	new index = find_texture_index(id);
	if(index >= 0 && index < TEXTURE_MAX) {
		width = g_texture_sizes[0][index];
		height = g_texture_sizes[1][index];
		return g_textures[index];
	}
	return 0;
}

stock find_texture_index(id[])
{
	new i;
	for(i = 0; i < TEXTURE_MAX; i++) {
		if(0 == strcmp(g_texture_ids[i], id)) { return i; }
	}
	return -1;
}

// The image of an IMG element, or 0
stock load_texture(id[], &width, &height)
{
	new url[64];
	new path[64]; // packed
	new texture;

	if(0 == get_tag_attr("IMG", id, "src", url, 64)) { return 0; }

	// By its extension
	strpack(path, url);
	if(find_substring(path, ".tm2", 0) >= 0) {
		xmlMakeFullPath(url, 64);
		if(load_tm2_texture(url, width, height, texture) == -1) { return 0; }
	} else {
		if(load_image_texture(url, width, height, texture) == -1) { return 0; }
	}

	printf("SPRITE_LoadTexture SUCCESS\n");
	return texture;
}

// The next three are in image.inc too
stock open_image_error_page()
{
	new url[64];
	get_tag_attr("LINK", "error", "href", url, 64);
	xmlLoadStart(url, _, "LnkNum=2;LnkData=10;LnkData2=30", XMLLOAD_MAIN);
	wait_xml_load();
}

// 0, or -1 after the error page
stock load_image_texture(url[], &width, &height, &texture)
{
	new status;
	imgDecStart(url, 0, 0, -1, 100, 1);
	status = wait_image_decode();

	// A retry when it fails
	for(new i; i < 10; i++) {
		if(status == IMG_DONE) { break; }
		printf("********** img load retry(%d)\n", i + 1);
		imgDecStart(url, 0, 0, -1, 100, 1);
		status = wait_image_decode();
	}
	if(IMG_DONE != status) {
		open_image_error_page(); // no more
		return -1;
	}

	width = imgOrgWidth();
	height = imgOrgHeight();
	imgTrimStart(0, 0, width, height);
	wait_image_trim();
	imgKeepTex(imgTexID());
	texture = imgTexID();
	return 0;
}

stock load_tm2_texture(url[], &width, &height, &texture)
{
	new status;
	start_tm2_decode(url);
	status = wait_tm2_decode();

	// A retry when it fails
	for(new i; i < 10; i++) {
		if(status == IMG_DONE) { break; }
		printf("********** img load retry(%d)\n", i + 1);
		start_tm2_decode(url);
		status = wait_tm2_decode();
	}
	if(IMG_DONE != status) {
		open_image_error_page(); // no more
		return -1;
	}

	width = imgTexWidth();
	height = imgTexHeight();
	imgKeepTex(imgTexID());
	texture = imgTexID();
	return 0;
}

// The object that holds the parts; they go in the list of the script too
stock create_component(id[], parent)
{
	new component;
	new tag = domFindTag(domRoot(), "COMPONENT", id, 1);
	new kind[8]; // tag of the element
	new part_id[8];

	if(0 == parent) {
		component = CreateNull(Disp2D(0));
	} else {
		component = CreateNull(parent);
	}

	// The parts: elements with "tagname" and "partsid"
	for(new part = domFirstChild(tag); part; part = domNext(part)) {
		new obj;
		if(0 == domGetData(part, "tagname", kind, 8)) { break; }
		if(0 == domGetData(part, "partsid", part_id, 8)) { break; }

		if(0 == strcmp(kind, "TEXT")) {
			obj = create_text(part_id, component);
		} else if(0 == strcmp(kind, "SPRITE")) {
			obj = create_sprite(part_id, component);
		} else if(0 == strcmp(kind, "LABEL")) {
			obj = create_label(part_id, component);
		} else if(0 == strcmp(kind, "MENU")) {
			obj = create_menu(part_id, component);
		} else if(0 == strcmp(kind, "BG")) {
			load_bg_page(part_id);
		}
		if(0 != obj) { listAddLast(obj); }
	}
	return component;
}

// An image
stock create_sprite(id[], parent)
{
	new plane;
	new text[64];
	new image_id[4];

	if(0 == get_tag_attr("SPRITE", id, "imgid", image_id, 4)) { return 0; }

	if(0 == parent) {
		plane = create_texture_plane(image_id, 0);
		parent = Disp2D(0); // not read
	} else {
		plane = create_texture_plane(image_id, parent);
	}

	new x[1];
	new y[1];
	if(0 == get_tag_attr("SPRITE", id, "x", x, 1)) { x = "0.0"; }
	if(0 == get_tag_attr("SPRITE", id, "y", y, 1)) { y = "0.0"; }
	SetPos(plane, atof(x), atof(y), 0.0, Disp2D(0));

	// Without them, the size of the image
	new w[2];
	new h[2];
	if(get_tag_attr("SPRITE", id, "w", w, 2) == 1) {
		if(get_tag_attr("SPRITE", id, "h", h, 2) == 1) { SetLocalScale(plane, atof(w), atof(h), 0.0); }
	}

	new r[1]; // its color
	new g[1];
	new b[1];
	new a[1];
	if(0 == get_tag_attr("SPRITE", id, "r", r, 1)) { r = "1.0"; }
	if(0 == get_tag_attr("SPRITE", id, "g", g, 1)) { g = "1.0"; }
	if(0 == get_tag_attr("SPRITE", id, "b", b, 1)) { b = "1.0"; }
	if(0 == get_tag_attr("SPRITE", id, "a", b, 1)) { a = "1.0"; } // NOTE: bug: in b, not in a
	SetColor(plane, atof(r), atof(g), atof(b), atof(a));

	if(get_tag_attr("SPRITE", id, "zofs", text, 64) == 1) { SetOptionF(plane, TAG("ZOFS"), atof(text)); }
	return plane;
}

// A line of text
stock create_label(id[], parent)
{
	new label;
	new text[64];

	if(0 == parent) {
		label = CreateLabel(Disp2D(0));
	} else {
		label = CreateLabel(parent);
	}

	new x[1];
	new y[1];
	if(0 == get_tag_attr("LABEL", id, "x", x, 1)) { x = "0.0"; }
	if(0 == get_tag_attr("LABEL", id, "y", y, 1)) { y = "0.0"; }
	SetPos(label, atof(x), atof(y), 0.0, Disp2D(0));

	new r[1];
	new g[1];
	new b[1];
	if(0 == get_tag_attr("LABEL", id, "r", r, 1)) { r = "1.0"; }
	if(0 == get_tag_attr("LABEL", id, "g", g, 1)) { g = "1.0"; }
	if(0 == get_tag_attr("LABEL", id, "b", b, 1)) { b = "1.0"; }
	SetColor(label, atof(r), atof(g), atof(b), 1.0);

	if(get_tag_attr("LABEL", id, "fontsize", text, 64) == 1) { SetOptionI(label, TAG("FSIZ"), atoi(text)); }
	if(xmlGetText("LABEL", id, text, 64) == 1) { SetOptionS(label, TAG("UTF8"), text); }
	// NOTE: bug: of the TEXT with this id
	if(get_tag_attr("TEXT", id, "zofs", text, 64) == 1) { SetOptionF(label, TAG("ZOFS"), atof(text)); }
	return label;
}

// A text box
stock create_text(id[], parent)
{
	new box;
	new text[64];

	if(0 == parent) {
		box = CreateTextbox(Disp2D(0));
	} else {
		box = CreateTextbox(parent);
	}

	new x[1];
	new y[1];
	if(0 == get_tag_attr("TEXT", id, "x", x, 1)) { x = "0.0"; }
	if(0 == get_tag_attr("TEXT", id, "y", y, 1)) { y = "0.0"; }
	SetPos(box, atof(x), atof(y), 0.0, Disp2D(0));

	new r[1];
	new g[1];
	new b[1];
	if(0 == get_tag_attr("TEXT", id, "r", r, 1)) { r = "1.0"; }
	if(0 == get_tag_attr("TEXT", id, "g", g, 1)) { g = "1.0"; }
	if(0 == get_tag_attr("TEXT", id, "b", b, 1)) { b = "1.0"; }
	SetColor(box, atof(r), atof(g), atof(b), 1.0);

	if(get_tag_attr("TEXT", id, "fontsize", text, 64) == 1) { SetOptionI(box, TAG("FSIZ"), atoi(text)); }
	if(xmlGetText("TEXT", id, text, 64) == 1) { SetOptionS(box, TAG("UTF8"), text); }
	SetOptionI(box, TAG("HALN"), ALIGN_LEFT);
	SetOptionI(box, TAG("VALN"), 0); // as ALIGN_BASELINE
	SetOptionI(box, TAG("TW64"), 35000); // attributes "w" and "h" are not read
	SetOptionI(box, TAG("LS64"), 4 * 64);
	if(get_tag_attr("TEXT", id, "zofs", text, 64) == 1) { SetOptionF(box, TAG("ZOFS"), atof(text)); }
	return box;
}

// A label for each element in it, one below the other
stock create_menu(id[], parent)
{
	new menu;
	new root = domRoot();
	new tag = domFindTag(root, "MENU", id, 1);
	new text[64];

	if(0 == parent) {
		menu = CreateNull(Disp2D(0));
	} else {
		menu = CreateNull(parent);
	}

	new x[1];
	new y[1];
	if(0 == get_tag_attr("MENU", id, "x", x, 1)) { x = "0.0"; }
	if(0 == get_tag_attr("MENU", id, "y", y, 1)) { y = "0.0"; }

	new r[1];
	new g[1];
	new b[1];
	if(0 == get_tag_attr("MENU", id, "r", r, 1)) { r = "1.0"; }
	if(0 == get_tag_attr("MENU", id, "g", g, 1)) { g = "1.0"; }
	if(0 == get_tag_attr("MENU", id, "b", b, 1)) { b = "1.0"; }

	new font_size[2];
	if(0 == get_tag_attr("MENU", id, "fontsize", font_size, 2)) { font_size = "12"; }
	new zoffs[2];
	if(0 == get_tag_attr("MENU", id, "zofs", zoffs, 2)) { zoffs = "0.0"; }

	for(new item = domFirstChild(tag); item; item = domNext(item)) {
		new label = CreateLabel(menu);
		// Below all that is in the list
		SetPos(label, atof(x), atof(y) + 1.1 * float(listSize() * atoi(font_size)), 0.0, Disp2D(0));
		SetColor(label, atof(r), atof(g), atof(b), 1.0);
		SetOptionI(label, TAG("FSIZ"), atoi(font_size));
		SetOptionF(label, TAG("ZOFS"), atof(zoffs));
		if(domGetData(item, "", text, 64) == 1) { SetOptionS(label, TAG("UTF8"), text); }
		listAddLast(label);
	}
	return menu;
}

new g_script_part = 1; // not read

// Writes the text of a TEXTSCRIPT element one character at a time; not used
public COMP_MoveTextScript()
{
	new pressed;
	new shown[256] = {0};
	new id[8];
	new text[256];
	new step, pos, frame; // 0: writes, 1: waits for circle

	if(0 == GetArg("id", id, 8)) { return; }
	if(xmlGetText("TEXTSCRIPT", id, shown, 256) == 1) {
		strpack(text, shown);
		shown = "";
	}

	for(;;) {
		PadState(_, pressed);
		switch(step) {
			case 0:
			{
				if(0 == frame % 40) {
					new letter[1];
					copy_substring(letter, 0, text, pos, 3, 1); // the characters are of 3 bytes
					append_string(shown, letter, 256);
					SetOptionS(Self(), TAG("UTF8"), shown);
					pos = pos + 3;
				}
				if(pos > strlen(text)) { step = 1; } // the end
				frame++;
			}
			case 1:
			{
				if(pressed & PAD_CIRCLE) {
					g_script_part++;
					step = 0;
				}
			}
		}
		sleep;
	}

	Abort(Self()); // never reached
	printf("COMP_MoveTextScript Abort\n");
}

// The page of a BG element, in the window behind
stock load_bg_page(id[])
{
	new url[32];
	get_tag_attr("BG", id, "href", url, 32);
	xmlLoadStart(url, _, _, XMLLOAD_BG);
	wait_xml_load();
}
