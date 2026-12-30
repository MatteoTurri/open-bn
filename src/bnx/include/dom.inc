// Child elements of the document, textures, focus messages and Base64 digits

// Returns 0 if the image cannot be decoded
stock load_texture(url[], tex_w, tex_h, dec_mode)
{
	if(0 == strlen(url)) {
		return 0;
	}
	new path[256];
	sprintf(path, url);
	imgDecStart(path, tex_w, tex_h, dec_mode, 100, 0); // priority 100
	new status = wait_image_decode();
	if(IMG_DONE != status) {
		return 0;
	}
	return imgTexID();
}

stock send_focus(obj, target, z_offset, Float:sharp, Float:extra_w, Float:extra_h, Float:move_time, smoothing, blinking)
{
	if(!obj) {
		return;
	}
	SendMessage(obj, TAG("FOC0"), target, TAG(""), z_offset, sharp); // TAG(""): no class
	SendMessage(obj, TAG("FOC1"), extra_w, extra_h, move_time, smoothing);
	SendMessage(obj, TAG("FOC2"), blinking, 0, 0, 0);
}

// A point of the display in the space of rel
stock map_screen_point(&Float:x, &Float:y, &Float:z, Float:screen_x, Float:screen_y, rel)
{
	if(!rel) { // by default the parent
		rel = Parent(0);
	}
	if(!rel) { // without a parent, this object
		rel = Self();
	}
	GetOffPos(Disp2D(0), x, y, z, screen_x, screen_y, 0.0, rel);
}

new g_any_child[1]; // empty: any element
new g_any_next[1]; // empty: any element

// Returns the first tag child whose attr is value, 0 if there is none
stock find_child_tag(parent, tag[], attr[], value[])
{
	new name[64];
	new node;
	new len;

	for(node = domFirstChild(parent, g_any_child); node; node = domNext(node, g_any_next)) {
		domGetTagName(node, name, 64);
		if(0 != strcmp(tag, name)) {
			continue;
		}
		if(0 == strlen(attr) && 0 == strlen(value)) { // any child will do
			return node;
		}
		len = domGetData(node, attr, name, 64);
		if(0 == len) { // no such attribute
			continue;
		}
		if(0 == strcmp(value, name)) {
			return node;
		}
	}

	return 0;
}

stock get_base64_char(value)
{
	if(0 <= value <= 25) {
		return value - 0 + 'A';
	}
	if(26 <= value <= 51) {
		return value - 26 + 'a';
	}
	if(52 <= value <= 61) {
		return value - 52 + '0';
	}
	if(value == 62) {
		return '+';
	}
	if(value == 63) {
		return '/';
	}
	return 0; // more than 6 bits
}

#if !defined g_any_child2
new g_any_child2[1]; // empty: any element
#endif
#if !defined g_any_next2
new g_any_next2[1]; // empty: any element
#endif

// find_child_tag with globals of its own
stock find_child_tag2(parent, tag[], attr[], value[])
{
	new name[64];
	new node;
	new len;

	for(node = domFirstChild(parent, g_any_child2); node; node = domNext(node, g_any_next2)) {
		domGetTagName(node, name, 64);
		if(0 != strcmp(tag, name)) {
			continue;
		}
		if(0 == strlen(attr) && 0 == strlen(value)) { // any child will do
			return node;
		}
		len = domGetData(node, attr, name, 64);
		if(0 == len) { // no such attribute
			continue;
		}
		if(0 == strcmp(value, name)) {
			return node;
		}
	}

	return 0;
}

// index counts from 0
stock find_nth_child_tag(parent, tag[], index)
{
	new count;
	new node;
	new name[64];

	for(node = domFirstChild(parent, g_any_child2); node; node = domNext(node, g_any_next2)) {
		domGetTagName(node, name, 64);
		if(0 != strcmp(tag, name)) {
			continue;
		}
		if(count == index) {
			return node;
		}
		count++;
	}
	return 0;
}

#if !defined g_any_child3
new g_any_child3[1]; // empty: any element
#endif
#if !defined g_any_next3
new g_any_next3[1]; // empty: any element
#endif

// find_nth_child_tag with globals of its own
stock find_nth_child_tag2(parent, tag[], index)
{
	new count;
	new node;
	new name[64];

	for(node = domFirstChild(parent, g_any_child3); node; node = domNext(node, g_any_next3)) {
		domGetTagName(node, name, 64);
		if(0 != strcmp(tag, name)) {
			continue;
		}
		if(count == index) {
			return node;
		}
		count++;
	}
	return 0;
}

stock wait_xml_idle()
{
	for(new status;;) {
		sleep; // at least one frame
		status = xmlLoadSync();
		if(0 != status) { // loaded or failed
			break;
		}
	}
}
