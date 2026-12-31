// Small helpers of every script

#if defined _util_included
	#endinput
#endif
#define _util_included

/* @line 35 */
stock Float:fabs(Float:value)
{
	return float(0) > value ? -value : value;
}

// Does name end with that extension? Upper case or not
/* @line 56 */
stock has_extension(name[], ext[])
{
	new ext_pos = strlen(ext) - 1; // both from the end
	new name_pos = strlen(name) - 1;
	// Too short
	if(name_pos <= ext_pos) { return; }

	do {
		if(toupper(name{name_pos--}) != toupper(ext{ext_pos--})) // not the same
			return;
	} while(0 <= ext_pos);

	// And the dot before it
	return toupper(name{name_pos}) == '.' ? 1 : 0;
}

// Loads an image into a plane as large as it; 0 without the image
/* @line 85 */
stock load_texture(plane, name[], retries)
{
	if(0 == strlen(name)) {
		return 0;
	}
	new status;
	new texture;
	new is_tm2 = has_extension(name, "tm2"); // images of the PS2

	do {
		if(is_tm2) {
			start_tm2_decode(name);
			status = wait_tm2_decode();
		} else {
			imgDecStart(name, 0, 0, -1, 100, 0);
			status = wait_image_decode();
		}
		// Else tries again
		if(status == IMG_DONE) {
			texture = imgTexID();
			if(0 != texture)
			{

				// Or it goes with the next image
				imgKeepTex(texture);
				SetTexture(plane, texture, 0);

				new width = imgTexOrgWidth(); // in its own size
				new height = imgTexOrgHeight();
				SetLocalScale(plane, float(width), float(height), 1.0);

				return texture;
			}
		}
	} while(retries--);

	return 0;
}

// Numbers of a list such as "1.0, 1.0, 1.0"
/* @line 134 */
stock split_floats(text[], Float:values[], separator, count)
{
	new words[8][8]; // numbers of 31 characters at most

	split_text(text, words, separator, 8);
	for(new i; i < count; i++) {
		values[i] = atof(words[i]);
	}
}

/* @line 154 */
stock split_ints(text[], values[], separator, count)
{
	new words[8][8];

	split_text(text, words, separator, 8);
	for(new i; i < count; i++) {
		values[i] = atoi(words[i]);
	}
}

/* @line 174 */
stock split_text(text[], words[][], separator, count)
{
	new len = strlen(text);
	new pos; // in text
	new n; // in the word

	for(new i; i < count; i++) {
		n = 0;
		while(pos < len && separator != text{pos}) {
			words[i]{n++} = text{pos++};
		}
		words[i]{n} = 0;
		if(pos < len) { pos++; } // after the separator

	}
}

// The page to load when an image is missing
/* @line 195 */
stock load_error_page()
{
	new text[64];
	new arg[8]; // argument of its script

	arg{0} = 0;
	if(get_tag_attr("LINK", "error", "dir", text, 64) == 1) { sprintf(arg, "Dir=%s", text); }
	get_tag_attr("LINK", "error", "href", text, 64);

	xmlLoadStart(text, _, arg, XMLLOAD_MAIN);
	wait_xml_load();
}
