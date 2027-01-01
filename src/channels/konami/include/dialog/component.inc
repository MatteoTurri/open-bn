// Objects from the elements of a dialog (SPRITE, LABEL, EDIT, TEXT, ...) and from their COMPONENT

#if defined _dialog_component_included
	#endinput
#endif
#define _dialog_component_included

#include <bn>

stock create_component(id[], parent_id[] = "NULL", parent)
{
	new component, obj;
	new tag = domFindTag(domRoot(), "COMPONENT", id, 1);
	new kind[8]; // tag of the element
	new part_id[8];
	if(0 == parent) { parent = Disp2D(0); }
	component = CreateNull(parent);

	// The parts: elements with "tagname" and "partsid"
	for(new part = domFirstChild(tag); part; part = domNext(part)) {
		if(0 == domGetData(part, "tagname", kind, 8)) { break; }
		if(0 == domGetData(part, "partsid", part_id, 8)) { break; }
		if(0 == strcmp(kind, "SPRITE")) {
			obj = create_sprite(part_id, id, component);
		} else if(0 == strcmp(kind, "LABEL")) {
			obj = create_label(part_id, id, component);
		} else if(0 == strcmp(kind, "EDIT")) {
			input_text(part_id, _, component);
		} else if(0 == strcmp(kind, "TEXT")) {
			obj = create_text(part_id, id, component);
		}
		if(0 == strcmp(kind, "TEXTLABEL")) {
			obj = create_text_label(part_id, id, component);
		} else if(0 == strcmp(kind, "MODULE")) {
			obj = create_module(part_id, id, component);
		} else if(0 == strcmp(kind, "BG")) {
			load_bg_page(part_id);
		} else if(0 == strcmp(kind, "NULL")) {
			obj = create_null(part_id, _, 0);
		} else if(0 == strcmp(kind, "COMPONENT")) {
			obj = create_component(part_id, id, component);
		}
		new text[32];

		// The attributes of the component, set again for every part
		if(domGetData(tag, "show", text, 32) == 1) {
			if(0 == strcmp(text, "off")) { HideChildren(component); }
		}
		new x[2];
		new y[2];
		new z[2];
		if(0 == domGetData(tag, "x", x, 2)) { x = "0.0"; }
		if(0 == domGetData(tag, "y", y, 2)) { y = "0.0"; }
		if(0 == domGetData(tag, "z", z, 2)) { z = "0.0"; }
		SetPos(component, atof(x), atof(y), atof(z), parent);
		new func[16];
		new arg[32];
		if(domGetData(tag, "func", func, 16) == 1) {
			sprintf(text, "id=%s;", id);
			if(domGetData(tag, "arg", arg, 32) == 1) { append_string(text, arg, 32); }
			AttachScript(obj, func, _, text); // NOTE: bug: on every part, not on the component
		}
	}
	if(0 != component) { return add_object(component, id, parent_id); }
	return component;
}

// A texture
stock create_sprite(id[], parent_id[], parent)
{
	new plane;
	new text[32];
	new tag = domFindTag(domRoot(), "SPRITE", id, 1);
	if(0 == tag) { return 0; }
	if(0 == parent) { parent = Disp2D(0); }
	if(domGetData(tag, "tex", text, 32) == 1) { // a TEXTURE element, or a size
		if(0 == (plane = create_texture_plane(text, parent))) { return 0; }
	} else {
		new local_w[2];
		new local_h[2];
		if(0 == domGetData(tag, "localw", local_w, 2)) { local_w = "0"; }
		if(0 == domGetData(tag, "localh", local_h, 2)) { local_h = "0"; }
		if(0 == (plane = create_plane(0, atoi(local_w), atoi(local_h), parent))) { return 0; }
	}
	new x[2];
	new y[2];
	new z[2];
	if(0 == domGetData(tag, "x", x, 2)) { x = "0.0"; }
	if(0 == domGetData(tag, "y", y, 2)) { y = "0.0"; }
	if(0 == domGetData(tag, "z", z, 2)) { z = "0.0"; }
	SetPos(plane, atof(x), atof(y), atof(z), parent);
	new w[2];
	new h[2];
	if(0 == domGetData(tag, "w", w, 2)) { w = "1.0"; }
	if(0 == domGetData(tag, "h", h, 2)) { h = "1.0"; }
	SetScale(plane, atof(w), atof(h), 0.0);
	new rx[2];
	new ry[2];
	new rz[2];
	if(0 == domGetData(tag, "rx", rx, 2)) { rx = "0.0"; }
	if(0 == domGetData(tag, "ry", ry, 2)) { ry = "0.0"; }
	if(0 == domGetData(tag, "rz", rz, 2)) { rz = "0.0"; }
	SetRot(plane, atof(rx), atof(ry), atof(rz), parent, 0);
	new r[2]; // its color
	new g[2];
	new b[2];
	new a[2];
	if(0 == domGetData(tag, "r", r, 2)) { r = "1.0"; }
	if(0 == domGetData(tag, "g", g, 2)) { g = "1.0"; }
	if(0 == domGetData(tag, "b", b, 2)) { b = "1.0"; }
	if(0 == domGetData(tag, "a", a, 2)) { a = "1.0"; }
	SetColor(plane, atof(r), atof(g), atof(b), atof(a));
	if(domGetData(tag, "atype", text, 32) == 1) { // how it is drawn
		if(0 == strcmp(text, "mix")) {
			SetOptionI(plane, TAG("ALPH"), BLEND_ALPHA);
		} else if(0 == strcmp(text, "add")) {
			SetOptionI(plane, TAG("ALPH"), BLEND_ADD);
		} else if(0 == strcmp(text, "sub")) {
			SetOptionI(plane, TAG("ALPH"), BLEND_SUB);
		} else {
			SetOptionI(plane, TAG("ALPH"), BLEND_COPY);
		}
	}
	if(domGetData(tag, "zofs", text, 32) == 1) { // order in the layer
		SetOptionI(plane, TAG("ZSRT"), ZSORT_NONE);
		SetOptionF(plane, TAG("ZOFS"), atof(text));
	}
	if(domGetData(tag, "show", text, 32) == 1) {
		if(0 == strcmp(text, "off")) { Hide(plane); }
	}
	new func[16];
	new arg[64];
	if(domGetData(tag, "func", func, 16) == 1) {
		sprintf(text, "id=%s;", id);
		if(domGetData(tag, "arg", arg, 64) == 1) { append_string(text, arg, 32); }
		AttachScript(plane, func, _, text);
	}
	if(0 != plane) { return add_object(plane, id, parent_id); }
	return 0;
}

// A line of text
stock create_label(id[], parent_id[], parent)
{
	new label;
	new text[256];
	new tag = domFindTag(domRoot(), "LABEL", id, 1);
	if(0 == tag) { return 0; }
	if(0 == parent) { parent = Disp2D(0); }
	if(0 == (label = CreateLabel(parent))) { return 0; }
	new x[2];
	new y[2];
	if(0 == domGetData(tag, "x", x, 2)) { x = "0.0"; }
	if(0 == domGetData(tag, "y", y, 2)) { y = "0.0"; }
	SetPos(label, atof(x), atof(y), 0.0, parent);
	new r[2];
	new g[2];
	new b[2];
	new a[2];
	if(0 == domGetData(tag, "r", r, 2)) { r = "1.0"; }
	if(0 == domGetData(tag, "g", g, 2)) { g = "1.0"; }
	if(0 == domGetData(tag, "b", b, 2)) { b = "1.0"; }
	if(0 == domGetData(tag, "a", a, 2)) { a = "1.0"; }
	SetColor(label, atof(r), atof(g), atof(b), atof(a));
	if(domGetData(tag, "fontsize", text, 256) == 1) { SetOptionI(label, TAG("FSIZ"), atoi(text)); }
	if(domGetData(tag, _, text, 256) == 1) { SetOptionS(label, TAG("UTF8"), text); }
	if(domGetData(tag, "atype", text, 256) == 1) { // how it is drawn
		if(0 == strcmp(text, "mix")) {
			SetOptionI(label, TAG("ALPH"), BLEND_ALPHA);
		} else if(0 == strcmp(text, "add")) {
			SetOptionI(label, TAG("ALPH"), BLEND_ADD);
		} else if(0 == strcmp(text, "sub")) {
			SetOptionI(label, TAG("ALPH"), BLEND_SUB);
		} else {
			SetOptionI(label, TAG("ALPH"), BLEND_COPY);
		}
	}
	if(domGetData(tag, "zofs", text, 256) == 1) { // order in the layer
		SetOptionI(label, TAG("ZSRT"), ZSORT_NONE);
		SetOptionF(label, TAG("ZOFS"), atof(text));
	}
	if(domGetData(tag, "show", text, 256) == 1) {
		if(0 == strcmp(text, "off")) { Hide(label); }
	}
	new func[16];
	new arg[64];
	if(domGetData(tag, "func", func, 16) == 1) {
		sprintf(text, "id=%s;", id);
		if(domGetData(tag, "arg", arg, 64) == 1) { append_string(text, arg, 256); }
		AttachScript(label, func, _, text);
	}
	if(0 != label) { add_object(label, id, parent_id); }
	return label;
}

// A text box
stock create_text(id[], parent_id[], parent)
{
	new box;
	new text[256];
	new tag = domFindTag(domRoot(), "TEXT", id, 1);
	if(0 == tag) { return 0; }
	if(0 == parent) { parent = Disp2D(0); }
	if(0 == (box = CreateTextbox(parent))) { return 0; }
	new x[2];
	new y[2];
	if(0 == domGetData(tag, "x", x, 2)) { x = "0.0"; }
	if(0 == domGetData(tag, "y", y, 2)) { y = "0.0"; }
	SetPos(box, atof(x), atof(y), 0.0, parent);
	new r[2];
	new g[2];
	new b[2];
	new a[2];
	if(0 == domGetData(tag, "r", r, 2)) { r = "1.0"; }
	if(0 == domGetData(tag, "g", g, 2)) { g = "1.0"; }
	if(0 == domGetData(tag, "b", b, 2)) { b = "1.0"; }
	if(0 == domGetData(tag, "a", a, 2)) { a = "1.0"; }
	SetColor(box, atof(r), atof(g), atof(b), atof(a));
	if(domGetData(tag, "fontsize", text, 256) == 1) { SetOptionI(box, TAG("FSIZ"), atoi(text)); }
	if(domGetData(tag, _, text, 256) == 1) { SetOptionS(box, TAG("UTF8"), text); }
	SetOptionI(box, TAG("HALN"), ALIGN_LEFT);
	SetOptionI(box, TAG("VALN"), 0); // as ALIGN_BASELINE
	// Space of the lines, then the sizes
	if(domGetData(tag, "ls", text, 256) == 1) { SetOptionI(box, TAG("LS64"), atoi(text) * 64); }
	if(domGetData(tag, "w", text, 256) == 1) { SetOptionI(box, TAG("TW64"), atoi(text) * 64); }
	if(domGetData(tag, "h", text, 256) == 1) { SetOptionI(box, TAG("TH64"), atoi(text) * 64); }
	if(domGetData(tag, "atype", text, 256) == 1) { // how it is drawn
		if(0 == strcmp(text, "mix")) {
			SetOptionI(box, TAG("ALPH"), BLEND_ALPHA);
		} else if(0 == strcmp(text, "add")) {
			SetOptionI(box, TAG("ALPH"), BLEND_ADD);
		} else if(0 == strcmp(text, "sub")) {
			SetOptionI(box, TAG("ALPH"), BLEND_SUB);
		} else {
			SetOptionI(box, TAG("ALPH"), BLEND_COPY);
		}
	}
	if(domGetData(tag, "zofs", text, 256) == 1) { // order in the layer
		SetOptionI(box, TAG("ZSRT"), ZSORT_NONE);
		SetOptionF(box, TAG("ZOFS"), atof(text));
	}
	if(0 != box) { add_object(box, id, parent_id); }
	return box;
}

// A label for each line of the text, with a color for each corner
stock create_text_label(id[], parent_id[], parent)
{
	new group;
	new text[256];
	new tag = domFindTag(domRoot(), "TEXTLABEL", id, 1);
	if(0 == tag) { return 0; }
	if(0 == parent) { parent = Disp2D(0); }
	if(0 == (group = CreateNull(parent))) { return 0; }
	new x[2];
	new y[2];
	if(0 == domGetData(tag, "x", x, 2)) { x = "0.0"; }
	if(0 == domGetData(tag, "y", y, 2)) { y = "0.0"; }
	SetPos(group, atof(x), atof(y), 0.0, parent);
	new size[1];
	new font_size;
	if(domGetData(tag, "fontsize", size, 1) == 1) { font_size = atoi(size); }
	static colors[4] = {-1, -1, -1, -1}; // white; the ones of the element before, when this has none
	if(domGetData(tag, "col0", text, 256) == 1) { colors[0] = parse_hex(text); }
	if(domGetData(tag, "col1", text, 256) == 1) { colors[1] = parse_hex(text); }
	if(domGetData(tag, "col2", text, 256) == 1) { colors[2] = parse_hex(text); }
	if(domGetData(tag, "col3", text, 256) == 1) { colors[3] = parse_hex(text); }
	if(domGetData(tag, _, text, 256) == 1) {
		new start, end, row;
		new line[64];
		new label;
		while(-1 != (end = find_substring(text, "\n", start))) { // line by line
			if(end > 0) {
				copy_substring(line, 0, text, start, end - start, 256);
				label = create_line(line, 0, row * font_size, font_size, group);
				if(0 != label) { SetOptionP(label, TAG("COL4"), colors, 4); }
			}
			start = end + 1;
			row++;
		}
		copy_substring(line, 0, text, start, -1, 64); // the last one
		label = create_line(line, 0, row * font_size, font_size, group);
		if(0 != label) { SetOptionP(label, TAG("COL4"), colors, 4); }
	}
	if(domGetData(tag, "zofs", text, 256) == 1) {
		SetOptionI(group, TAG("ZSRT"), ZSORT_NONE);
		SetOptionF(group, TAG("ZOFS"), atof(text));
	}
	if(0 != group) { add_object(group, id, parent_id); }
	return group;
}

// Opens the keyboard on an EDIT element; what is typed is lost
stock input_text(id[], value[] = "NULL", parent)
{
	new edit;
	new text[32];
	new tag = domFindTag(domRoot(), "EDIT", id, 1);
	if(0 == tag) { return; }
	if(0 == parent) { parent = Disp2D(0); }
	if(0 == (edit = CreateEdit(parent))) { return; }
	new x[2];
	new y[2];
	if(0 == domGetData(tag, "x", x, 2)) { x = "0.0"; }
	if(0 == domGetData(tag, "y", y, 2)) { y = "0.0"; }
	SetPos(edit, atof(x), atof(y), 0.0, parent);
	new w[2];
	new h[2];
	if(domGetData(tag, "w", w, 2) == 1) {
		if(domGetData(tag, "h", h, 2) == 1) { SetLocalScale(edit, atof(w), atof(h), 0.0); }
	}
	new r[2];
	new g[2];
	new b[2];
	new a[2];
	if(0 == domGetData(tag, "r", r, 2)) { r = "1.0"; }
	if(0 == domGetData(tag, "g", g, 2)) { g = "1.0"; }
	if(0 == domGetData(tag, "b", b, 2)) { b = "1.0"; }
	if(0 == domGetData(tag, "a", a, 2)) { a = "1.0"; }
	SetColor(edit, atof(r), atof(g), atof(b), atof(a));
	if(domGetData(tag, "fontsize", text, 32) == 1) { SetOptionI(edit, TAG("FSIZ"), atoi(text)); }
	SetOptionI(edit, TAG("HALN"), ALIGN_LEFT);
	SetOptionI(edit, TAG("VALN"), 0); // as ALIGN_BASELINE
	SetOptionI(edit, TAG("CX64"), 200);
	{
		new packed[4]; // no background
		static bg_colors[16];
		pack_color_bytes(packed, bg_colors);
		SetOptionP(edit, TAG("BGC4"), packed, 4);
	}
	if(0 != strcmp(value, "NULL")) { SetOptionS(edit, TAG("UTF8"), value); }

	// What the keyboard shows
	new keyboard;
	if(domGetData(tag, "skbmode", text, 32) == 1) {
		if(0 == strcmp(text, "SKB_MODE_HIRAGANA")) {
			keyboard = SKB_KEYBOARD_HIRAGANA;
		} else if(0 == strcmp(text, "SKB_MODE_KATAKANA")) {
			keyboard = SKB_KEYBOARD_KATAKANA;
		} else if(0 == strcmp(text, "SKB_MODE_ALPHABET")) {
			keyboard = SKB_KEYBOARD_ABC;
		} else if(0 == strcmp(text, "SKB_MODE_QWERTY")) {
			keyboard = SKB_KEYBOARD_QWERTY;
		} else if(0 == strcmp(text, "SKB_MODE_NUMBER")) {
			keyboard = SKB_KEYBOARD_NUMBERS;
		} else if(0 == strcmp(text, "SKB_MODE_CHARLIST")) {
			keyboard = SKB_KEYBOARD_SYMBOLS;
		}
	}
	new input_mode;
	if(domGetData(tag, "inputmode", text, 32) == 1) {
		if(0 == strcmp(text, "SKB_INPPUT_MODE_FEPOFF")) {
			input_mode = SKB_INPUT_DIRECT;
		} else if(0 == strcmp(text, "SKB_INPPUT_MODE_HIRAGANA")) {
			input_mode = SKB_INPUT_HIRAGANA;
		} else if(0 == strcmp(text, "SKB_INPPUT_MODE_KATAKANA")) {
			input_mode = SKB_INPUT_KATAKANA;
		} else if(0 == strcmp(text, "SKB_INPPUT_MODE_KATAKANA_HALF")) {
			input_mode = SKB_INPUT_HALF_KATAKANA;
		} else if(0 == strcmp(text, "SKB_INPPUT_MODE_ALPHABET")) {
			input_mode = SKB_INPUT_ALNUM;
		} else if(0 == strcmp(text, "SKB_INPPUT_MODE_ALPHABET_HALF")) {
			input_mode = SKB_INPUT_HALF_ALNUM;
		} else if(0 == strcmp(text, "SKB_INPPUT_MODE_HIRAGANA_L")) {
			input_mode = SKB_INPUT_HIRAGANA_FIXED;
		} else if(0 == strcmp(text, "SKB_INPPUT_MODE_KATAKANA_L")) {
			input_mode = SKB_INPUT_KATAKANA_FIXED;
		} else if(0 == strcmp(text, "SKB_INPPUT_MODE_KATAKANA_HALF_L")) {
			input_mode = SKB_INPUT_HALF_KATAKANA_FIXED;
		} else if(0 == strcmp(text, "SKB_INPPUT_MODE_ALPHABET_L")) {
			input_mode = SKB_INPUT_ALNUM_FIXED;
		} else if(0 == strcmp(text, "SKB_INPPUT_MODE_ALPHABET_HALF_L")) {
			input_mode = SKB_INPUT_HALF_ALNUM_FIXED;
		}
	}
	new flags; // one only
	if(domGetData(tag, "option", text, 32) == 1) {
		if(0 == strcmp(text, "SKB_OPTION_LOCK_SKB")) {
			flags = SKB_LOCK_KEYBOARD;
		} else if(0 == strcmp(text, "SKB_OPTION_LOCK_FEP")) {
			flags = SKB_LOCK_INPUT_MODE;
		} else if(0 == strcmp(text, "SKB_OPTION_SHOW_SKB")) {
			flags = SKB_SHOW_KEYBOARD;
		} else if(0 == strcmp(text, "SKB_OPTION_KANALOCK")) {
			flags = SKB_KANA_LOCK;
		} else if(0 == strcmp(text, "SKB_OPTION_KANALOCK_FIX")) {
			flags = SKB_KANA_LOCK_FIXED;
		} else if(0 == strcmp(text, "SKB_OPTION_LOCK_FIXED")) {
			flags = SKB_FIXED_INPUT;
		} else if(0 == strcmp(text, "SKB_OPTION_HALF")) {
			flags = SKB_HALF_WIDTH;
		} else if(0 == strcmp(text, "SKB_OPTION_DOUBLE")) {
			flags = SKB_FULL_WIDTH;
		}
	}
	new length_unit;
	if(domGetData(tag, "limit_type", text, 32) == 1) {
		if(0 == strcmp(text, "SKB_LIMIT_CHAR")) { length_unit = SKB_LENGTH_CHARS; }
	}
	new max_length = 256;
	if(domGetData(tag, "limit", text, 32) == 1) { max_length = atoi(text); }
	// Forbidden
	new chars[28] = {'!', '#', '$', '%', '^', '&', '*', '(', ')', '=', '\\', '`', '+', '|', '~', '[', ']', '{',
			'}', ';', ':', '\'', '"', '<', '>', '/', '?', 0};
	new allow_only; // always 0
	skbStart(edit, keyboard, input_mode, flags, length_unit, max_length, chars, allow_only);
	wait_skb();
	Destroy(edit); // NOTE: bug: without skbGetString
}

// A script of its own file
stock create_module(id[], parent_id[], parent)
{
	new obj;
	new tag = domFindTag(domRoot(), "MODULE", id, 1);
	if(0 == tag) { return 0; }
	if(0 == parent) { parent = Disp2D(0); }
	if(0 == (obj = CreateNull(parent))) { return 0; }
	new x[2];
	new y[2];
	if(0 == domGetData(tag, "x", x, 2)) { x = "0.0"; }
	if(0 == domGetData(tag, "y", y, 2)) { y = "0.0"; }
	SetPos(obj, atof(x), atof(y), 0.0, parent);
	new src[16];
	new arg[64];
	new text[64];
	if(domGetData(tag, "src", src, 16) == 1) {
		sprintf(text, "id=%s;", id);
		if(domGetData(tag, "arg", arg, 64) == 1) { append_string(text, arg, 64); }
		AttachScript(obj, "", src, text);
	}
	if(0 != obj) { add_object(obj, id, parent_id); }
	return obj;
}

stock create_null(id[], parent_id[] = "NULL", parent)
{
	new obj;
	new text[64];
	new tag = domFindTag(domRoot(), "NULL", id, 1);
	if(0 == tag) { return 0; }
	if(0 == parent) { parent = Disp2D(0); }
	if(0 == (obj = CreateNull(parent))) { return 0; }
	new func[8];
	new arg[64];
	if(domGetData(tag, "func", func, 8) == 1) {
		sprintf(text, "id=%s;", id);
		if(domGetData(tag, "arg", arg, 64) == 1) { append_string(text, arg, 64); }
		AttachScript(obj, func, _, text);
	}
	if(0 != obj) { return add_object(obj, id, parent_id); }
	return obj;
}

// The page of a BG element, in the window behind
stock load_bg_page(id[])
{
	new url[32];
	if(get_tag_attr("BG", id, "href", url, 32) == 1) {
		xmlLoadStart(url, "", "", XMLLOAD_BG);
		wait_xml_load();
	}
}

stock create_texture_plane(texture_id[], parent)
{
	new plane, texture;
	if(0 != (texture = get_texture(texture_id))) {
		new width, height;
		if(0 != get_texture_size(texture_id, width, height)) {
			plane = create_plane(texture, width, height, parent);
			return plane;
		}
	} else {
		plane = create_plane(0, 0, 0, parent); // without its texture
		return plane;
	}
	return 0;
}

stock create_plane(texture, width, height, parent)
{
	new plane;
	if(0 == parent) { parent = Disp2D(0); }
	plane = CreatePlane(parent);
	if(0 == plane) { return 0; }
	SetColor(plane, 1.0, 1.0, 1.0, 0.0);
	SetPos(plane, 0.0, 0.0, 0.0, parent);
	SetLocalScale(plane, float(width), float(height), 0.0);
	if(0 != texture) { SetTexture(plane, texture, 0, -1); }
	SetColor(plane, 1.0, 1.0, 1.0, 1.0);
	return plane;
}

stock create_line(text[], x, y, font_size, parent)
{
	new label;
	if(0 == parent) { parent = Disp2D(0); }
	label = CreateLabel(parent);
	if(0 != label) {
		SetPos(label, float(x), float(y), 0.0, parent);
		SetOptionI(label, TAG("FSIZ"), font_size);
		SetOptionS(label, TAG("UTF8"), text);
	}
	return label;
}
