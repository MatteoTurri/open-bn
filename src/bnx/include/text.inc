// The text dialog, substrings, attributes of elements by id or by group, and small helpers

stock is_animating(obj)
{
	return ANIM_DONE != AnimGetState(obj, ANIM_MOVE); // only a move
}

stock start_image_decode(url[])
{
	return imgDecStart(url, 0, 0, -1, 100, 0);
}

stock create_focus_plane(script[])
{
	new plane = CreatePlane3x3(Scene(0));
	SetTexture(plane, imgGetResource(RES_FOCUS), 0, -1);
	SetOptionI(plane, TAG("ALPH"), BLEND_ADD);
	AttachScript(plane, "", script);
	return plane;
}

stock show_msgbox(type, msg[], yes[], no[], flags)
{
	msgboxStart(type, msg, yes, no, flags);
	for(;;) {
		new answer = msgboxSync();
		if(0 != answer) {
			return answer;
		}
		sleep;
	}
	return 0;
}

stock wait_scnf()
{
	new status;

	for(;;) {
		status = scnfSync();
		if(0 != status) {
			return status;
		}
		sleep;
	}
	return 0;
}

new Float:g_screen_width;
new Float:g_screen_height;
new Float:g_screen_depth;
stock get_screen_size(&Float:screen_w, &Float:screen_h)
{
	GetScreen(Camera(0), g_screen_width, g_screen_height, g_screen_depth);
	screen_w = g_screen_width;
	screen_h = g_screen_height;
}

stock count_group_tags(tag[], group[])
{
	new count;
	new dom_root = domRoot();

	for(new node = domFirstChild(dom_root, tag); node; node = domNext(node, tag)) {
		new name[64];
		domGetData(node, "group", name, 64);
		if(0 == strcmp(name, group)) {
			count++;
		}
	}
	return count;
}

// The "mode" of an edit box; 0 is any text
const EDIT_MODE_USER_ID = 1;  // "userid"
const EDIT_MODE_PASSWORD = 2; // "password": shown as asterisks
const EDIT_MODE_KATAKANA = 3;
const EDIT_MODE_NUMBER = 4;
const EDIT_MODE_KATAKANA_FIXED = 7;
const EDIT_MODE_QWERTY = 9;

// Returns 1 when a text was entered
stock run_edit_dialog(title[], text[], edit_mode, maxlen, max_bytes)
{
	new frame_tex = load_texture("file:/opt0/bn/script/common/texture/textfield.tm2", 0, 0, -1);

	if(maxlen * 4 < max_bytes) { // text has no room for more
		max_bytes = maxlen * 4;
	}

	// Blur and darken the page
	new backdrop = CreateDefocus(Disp2D(0));
	SetOptionI(backdrop, TAG("ZSRT"), ZSORT_OVERLAY);
	SetOptionI(backdrop, TAG("LEVL"), 3);
	SetColor(backdrop, 1.0, 1.0, 1.0, 0.0);
	AnimColor(backdrop, 0.3, 0.3, 0.3, 1.0, 200.0, 0.0, ANIM_FUNC_LINEAR);
	wait_ms(200);
	new title_label = CreateLabel(backdrop);
	SetPos(title_label, 95.0, 85.0, 0.0, 0);
	SetColor(title_label, 1.0, 1.0, 1.0, 1.0);
	SetColor(title_label, 1.0, 1.0, 1.0, 1.0); // redundant as written
	SetOptionI(title_label, TAG("HALN"), ALIGN_LEFT);
	SetOptionI(title_label, TAG("VALN"), ALIGN_CENTER);
	SetOptionI(title_label, TAG("FSIZ"), 16);
	SetOptionS(title_label, TAG("UTF8"), title);
	new edit = CreateEdit(backdrop, 1024);
	if(edit_mode == EDIT_MODE_PASSWORD) {
		SetOptionI(edit, TAG("PWMD"), '*');
	}
	SetPos(edit, 100.0, 110.0, 0.0, 0);
	SetColor(edit, 1.0, 1.0, 1.0, 1.0);
	SetOptionF(edit, TAG("ZOFS"), 2.0);
	SetOptionI(edit, TAG("HALN"), ALIGN_LEFT);
	SetOptionI(edit, TAG("VALN"), ALIGN_CENTER);
	SetOptionI(edit, TAG("FSIZ"), 15);
	SetOptionS(edit, TAG("UTF8"), text);
	SetOptionI(edit, TAG("W64 "), 396 * 64); // 64ths of a pixel
	SetOptionI(edit, TAG("H64 "), 20 * 64);
	SetOptionI(edit, TAG("LM64"), 60 * 64); // 60 pixels on each side
	SetOptionI(edit, TAG("RM64"), 60 * 64);
	{
		new bg_colors[4];
		static bg_bytes[16]; // all 0
		pack_color_bytes(bg_colors, bg_bytes);
		SetOptionP(edit, TAG("BGC4"), bg_colors, 4);
	}

	new frame;

	// The frame of the text
	frame = CreatePlane3x3(backdrop);
	SetPos(frame, 300.0, 120.0, 0.0, 0);
	SetScale(frame, 420.0, 48.0, 1.0);
	SetColor(frame, 1.0, 1.0, 1.0, 1.0);
	SetTexture(frame, frame_tex, 0, -1);
	SetOptionI(frame, TAG("ALPH"), BLEND_ADD);
	SetOptionF(frame, TAG("ZOFS"), 1.0);
	{
		new Float:tex_margins[4] = {0.5, 0.5, 0.5, 0.5}; // margins of the texture
		SetOptionP(frame, TAG("MGNT"), tex_margins, 4);
		new Float:scale[3];
		GetScale(frame, scale[0], scale[1], scale[2]);
		new Float:margins[4]; // square corners, half the short side
		if(scale[0] > scale[1]) {
			margins[0] = margins[1] = 0.5 * scale[1] / scale[0];
			margins[2] = margins[3] = 0.5;
		} else {
			margins[2] = margins[3] = 0.5 * scale[0] / scale[1];
			margins[0] = margins[1] = 0.5;
		}
		SetOptionP(frame, TAG("MGN"), margins, 4);
	}

	save_pad_help();
	new skb;

	switch(edit_mode) {
		case EDIT_MODE_USER_ID: {
			new ascii_chars[96] = {'a', 'b', 'c', 'd', 'e', 'f', 'g', 'h', 'i', 'j', 'k', 'l', 'm', 'n', 'o', 'p', 'q',
					'r', 's', 't', 'u', 'v', 'w', 'x', 'y', 'z', ' ', 'A', 'B', 'C', 'D', 'E', 'F', 'G', 'H', 'I', 'J',
					'K', 'L', 'M', 'N', 'O', 'P', 'Q', 'R', 'S', 'T', 'U', 'V', 'W', 'X', 'Y', 'Z', '1', '2', '3', '4',
					'5', '6', '7', '8', '9', '0', '!', '@', '#', '$', '%', '^', '&', '*', '(', ')', '-', '=', '\\', '`',
					'_', '+', '|', '~', '[', ']', '{', '}', ';', ':', '\'', '"', ',', '.', '<', '>', '/', '?', 0};
			skb = skbStart(edit, SKB_KEYBOARD_QWERTY, SKB_INPUT_DIRECT,
					SKB_LOCK_KEYBOARD | SKB_LOCK_INPUT_MODE | SKB_KANA_LOCK_FIXED, SKB_LENGTH_BYTES, max_bytes,
					ascii_chars, 1); // only these characters
		}
		case EDIT_MODE_PASSWORD: {
			new password_chars[96] = {'a', 'b', 'c', 'd', 'e', 'f', 'g', 'h', 'i', 'j', 'k', 'l', 'm', 'n', 'o', 'p',
					'q', 'r', 's', 't', 'u', 'v', 'w', 'x', 'y', 'z', ' ', 'A', 'B', 'C', 'D', 'E', 'F', 'G', 'H', 'I',
					'J', 'K', 'L', 'M', 'N', 'O', 'P', 'Q', 'R', 'S', 'T', 'U', 'V', 'W', 'X', 'Y', 'Z', '1', '2', '3',
					'4', '5', '6', '7', '8', '9', '0', '!', '@', '#', '$', '%', '^', '&', '*', '(', ')', '-', '=', '\\',
					'`', '_', '+', '|', '~', '[', ']', '{', '}', ';', ':', '\'', '"', ',', '.', '<', '>', '/', '?', 0};
			skb = skbStart(edit, SKB_KEYBOARD_QWERTY, SKB_INPUT_DIRECT,
					SKB_LOCK_KEYBOARD | SKB_LOCK_INPUT_MODE | SKB_KANA_LOCK_FIXED, SKB_LENGTH_BYTES, max_bytes,
					password_chars, 1);
		}
		case EDIT_MODE_KATAKANA: {
			skb = skbStart(edit, SKB_KEYBOARD_KATAKANA, SKB_INPUT_KATAKANA,
					SKB_LOCK_KEYBOARD | SKB_LOCK_INPUT_MODE | SKB_KANA_LOCK_FIXED, SKB_LENGTH_BYTES, max_bytes, _, 0);
		}
		case 5: { // no page asks for it, nor for 6 and 8
			skb = skbStart(edit, SKB_KEYBOARD_KATAKANA, SKB_INPUT_KATAKANA_FIXED,
					SKB_LOCK_KEYBOARD | SKB_LOCK_INPUT_MODE | SKB_KANA_LOCK_FIXED | SKB_FIXED_INPUT, SKB_LENGTH_BYTES,
					max_bytes, _, 0);
		}
		case 6: {
			skb = skbStart(edit, SKB_KEYBOARD_KATAKANA, SKB_INPUT_HALF_KATAKANA_FIXED,
					SKB_LOCK_KEYBOARD | SKB_LOCK_INPUT_MODE | SKB_KANA_LOCK_FIXED | SKB_FIXED_INPUT | SKB_HALF_WIDTH,
					SKB_LENGTH_BYTES, max_bytes, _, 0);
		}
		case EDIT_MODE_KATAKANA_FIXED: {
			skb = skbStart(edit, SKB_KEYBOARD_KATAKANA, SKB_INPUT_KATAKANA_FIXED,
					SKB_LOCK_KEYBOARD | SKB_LOCK_INPUT_MODE | SKB_KANA_LOCK_FIXED | SKB_FIXED_INPUT | SKB_FULL_WIDTH,
					SKB_LENGTH_BYTES, max_bytes, _, 0);
		}
		case 8: {
			skb = skbStart(edit, SKB_KEYBOARD_HIRAGANA, SKB_INPUT_HIRAGANA_FIXED,
					SKB_LOCK_KEYBOARD | SKB_LOCK_INPUT_MODE | SKB_KANA_LOCK_FIXED | SKB_FIXED_INPUT, SKB_LENGTH_BYTES,
					max_bytes, _, 0);
		}
		case EDIT_MODE_NUMBER: {
			new digits[11] = {'1', '2', '3', '4', '5', '6', '7', '8', '9', '0', 0};
			skb = skbStart(edit, SKB_KEYBOARD_NUMBERS, SKB_INPUT_DIRECT,
					SKB_LOCK_KEYBOARD | SKB_LOCK_INPUT_MODE | SKB_KANA_LOCK_FIXED, SKB_LENGTH_BYTES, max_bytes, digits,
					1);
		}
		case EDIT_MODE_QWERTY: {
			printf("_EDIT_MODE_ASCII == option = %x\n", SKB_LOCK_INPUT_MODE | SKB_HALF_WIDTH);
			skb = skbStart(edit, SKB_KEYBOARD_ALPHANUMERIC, SKB_INPUT_DIRECT, SKB_LOCK_INPUT_MODE | SKB_HALF_WIDTH,
					SKB_LENGTH_BYTES, max_bytes, _, 0);
		}
		default: {
			skb = skbStart(edit, SKB_KEYBOARD_DEFAULT, SKB_INPUT_DEFAULT, 0, SKB_LENGTH_BYTES, max_bytes, _, 0);
		}
	}

	new ok;
	if(skb == -1) { // no keyboard: from the console
		printf("edit:");
		getstring(text, maxlen);
		sleep;
		ok = 1;
	} else if(wait_skb() == 1) { // confirmed
		skbGetString(text, maxlen);
		ok = 1;
	} else {
		ok = 0;
	}
	Destroy(title_label);
	Destroy(edit);
	Destroy(frame);

	// Give the page back
	AnimColor(backdrop, 0.3, 0.3, 0.3, 0.0, 200.0, 0.0, ANIM_FUNC_LINEAR);
	wait_ms(200);
	Destroy(backdrop);
	restore_pad_help();
	return ok;
}

stock find_substring(str[], sub[], start)
{
	new len = strlen(str);
	new sub_len = strlen(sub);

	for(new i = start; i < len; i++) {
		for(new j; j < sub_len; j++) {
			if(str{i + j} != sub{j}) {
				break;
			} else if(j == sub_len - 1) { // all of sub
				return i;
			}
		}
	}
	return -1;
}

// Returns the place of the first of chars, or -1
stock find_any_char(str[], chars[], start)
{
	new len = strlen(str);
	new chars_len = strlen(chars);

	for(new i = start; i < len; i++) {
		for(new j; j < chars_len; j++) {
			if(str{i} == chars{j}) {
				return i;
			}
		}
	}
	return -1;
}

// From start back, or from the end for -1
stock find_last_any_char(str[], chars[], start)
{
	new len = strlen(str);
	new chars_len = strlen(chars);

	for(new i = start == -1 ? len - 1 : start; i >= 0; i--) {
		for(new j; j < chars_len; j++) {
			if(str{i} == chars{j}) {
				return i;
			}
		}
	}
	return -1;
}

// dest_pos and src_pos are in characters, maxlen in cells
stock copy_substring(dest[], dest_pos, src[], src_pos, count, maxlen)
{
	new src_len = strlen(src);

	if(count == -1) { // to the end of src
		count = src_len - src_pos;
	}
	if(count + src_pos > src_len) {
		count = src_len - src_pos;
	}
	if(count + dest_pos > maxlen * 4 - 1) { // dest is too small
		count = maxlen * 4 - 1 - dest_pos;
	}
	for(new i; i < count; i++) {
		dest{dest_pos + i} = src{src_pos + i};
	}
	new pad = 4 - (dest_pos + count) % 4; // ends the last cell with zeros
	for(new j; j < pad; j++) {
		dest{dest_pos + count + j} = 0;
	}
}

// Returns the length of the attribute, 0 without the element
stock get_tag_attr2(tag[], id[], attr[], value[], maxlen)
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

// As get_tag_attr2, for one element of a group
stock get_group_tag_attr(tag[], group[], index, attr[], value[], maxlen)
{
	new count;
	new dom_root = domRoot();

	for(new node = domFirstChild(dom_root, tag); node; node = domNext(node, tag)) {
		new name[64];
		domGetData(node, "group", name, 64);
		if(0 == strcmp(name, group)) {
			if(count == index) { // the one of index
				new len = domGetData(node, attr, value, maxlen);
				if(0 == strcmp(attr, "src") || 0 == strcmp(attr, "href")) { // made full paths
					xmlMakeFullPath(value, maxlen);
				}
				return len;
			}
			count++;
		}
	}

	return 0;
}

stock get_group_tag_attr2(tag[], group[], index, attr[], value[], maxlen)
{
	new count;
	new dom_root = domRoot();

	for(new node = domFirstChild(dom_root, tag); node; node = domNext(node, tag)) {
		new name[64];
		domGetData(node, "group", name, 64);
		if(0 == strcmp(name, group)) {
			if(count == index) { // the one of index
				new len = domGetData(node, attr, value, maxlen);
				if(0 == strcmp(attr, "src") || 0 == strcmp(attr, "href")) { // made full paths
					xmlMakeFullPath(value, maxlen);
				}
				return len;
			}
			count++;
		}
	}

	return 0;
}

stock set_wnd_var_int(name[], value)
{
	new vars = domFindTag(domRoot(), "__wndvar__", _, 0);

	if(!vars) { // the first variable of the window
		vars = domInsertTag(domFirstChild(domRoot(), ""), "__wndvar__");
	}
	new node = domFindTag(vars, "__wndvar_int__", name, 0);
	if(!node) { // a new one
		node = domAddTag(vars, "__wndvar_int__");
		domSetData(node, "id", name);
	}
	new text[8];
	sprintf(text, "%d", value);
	domSetData(node, "value", text);
}
