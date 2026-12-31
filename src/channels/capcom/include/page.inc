// The images and the texts of one page of a document: the elements whose "group" is its name

#if defined _page_included
	#endinput
#endif
#define _page_included

/* @line 28 */
stock get_group_floats(tag[], group[], index, attr[], Float:values[], count)
{
	new text[64];
	new found;


	found = get_group_tag_attr(tag, group, index, attr, text, 64);
	if(0 == found) { copy_string(text, "0.0, 0.0, 0.0, 0.0", 64); } // without the attribute

	split_floats(text, values, ',', count);

	return found;
}

/* @line 58 */
stock get_group_ints(tag[], group[], index, attr[], values[], count)
{
	new text[64];
	new found;


	found = get_group_tag_attr(tag, group, index, attr, text, 64);
	if(0 == found) { copy_string(text, "0, 0, 0, 0", 64); }

	split_ints(text, values, ',', count);

	return found;
}

stock g_page_planes[PAGE_IMAGE_MAX];
stock Float:g_page_image_pos[PAGE_IMAGE_MAX][3];
stock Float:g_page_image_color[PAGE_IMAGE_MAX][4];
stock Float:g_page_image_scale[PAGE_IMAGE_MAX][3];
stock Float:g_page_image_rot[PAGE_IMAGE_MAX][3];
stock g_page_textures[PAGE_IMAGE_MAX];
stock g_page_image_count;

// IMG elements; -1 when one that must be there is not
/* @line 94 */
stock create_page_images(parent, page[], Float:alpha)
{
	new tag[] = "IMG";
	new text[64];

	for(new i; i < PAGE_IMAGE_MAX; i++) {
		if(0 == get_group_tag_attr(tag, page, i, "src", text, 64)) { break; } // no more images

		g_page_planes[i] = CreatePlane(parent);
		g_page_image_count++;

		g_page_textures[i] = load_texture(g_page_planes[i], text, 10);

		if(0 == g_page_textures[i]) {
			get_group_tag_attr(tag, page, i, "imp", text, 64);
			if(atoi(text)) { return -1; } // important: "1"

		}

		get_group_floats(tag, page, i, "pos", g_page_image_pos[i], 3);
		SetPos(g_page_planes[i], g_page_image_pos[i][0], g_page_image_pos[i][1], g_page_image_pos[i][2], 0);




		get_group_floats(tag, page, i, "scale", g_page_image_scale[i], 3);
		SetScale(g_page_planes[i], g_page_image_scale[i][0], g_page_image_scale[i][1], g_page_image_scale[i][2]);




		get_group_floats(tag, page, i, "rotate", g_page_image_rot[i], 3);
		SetRot(g_page_planes[i], g_page_image_rot[i][0], g_page_image_rot[i][1], g_page_image_rot[i][2], 0, 0);




		get_group_floats(tag, page, i, "color", g_page_image_color[i], 4);
		SetColor(g_page_planes[i], g_page_image_color[i][0], g_page_image_color[i][1], g_page_image_color[i][2],
				alpha * g_page_image_color[i][3]);



		SetOptionI(g_page_planes[i], TAG("ZSRT"), ZSORT_NONE);
		SetOptionI(g_page_planes[i], TAG("ALPH"), BLEND_ALPHA);
	}



	return g_page_image_count;
}

/* @line 149 */
stock fade_page_images(Float:alpha, Float:duration)
{
	if(0 == g_page_image_count) { return; }

	for(new i; i < g_page_image_count; i++) {
		AnimColor(g_page_planes[i], g_page_image_color[i][0], g_page_image_color[i][1], g_page_image_color[i][2],
				alpha * g_page_image_color[i][3], duration, 0.0, ANIM_FUNC_LINEAR);
	}
}

stock g_page_labels[PAGE_TEXT_MAX];
stock Float:g_page_text_pos[PAGE_TEXT_MAX][3];
stock Float:g_page_text_color[PAGE_TEXT_MAX][4];
stock Float:g_page_text_scale[PAGE_TEXT_MAX][3];
stock Float:g_page_text_rot[PAGE_TEXT_MAX][3];
stock g_page_text_count;

// TEXT elements, of one line
/* @line 190 */
stock create_page_texts(parent, page[], Float:alpha)
{
	new tag[] = "TEXT";
	new text[64];

	new size = 10; // font, in pixels
	new align = ALIGN_CENTER;

	for(new i; i < PAGE_TEXT_MAX; i++) {
		if(0 == get_group_tag_attr(tag, page, i, "value", text, 64)) { break; } // no more texts

		g_page_labels[i] = CreateLabel(parent);
		g_page_text_count++;

		SetOptionS(g_page_labels[i], TAG("UTF8"), text);


		get_group_floats(tag, page, i, "pos", g_page_text_pos[i], 3);
		SetPos(g_page_labels[i], g_page_text_pos[i][0], g_page_text_pos[i][1], g_page_text_pos[i][2], 0);




		get_group_floats(tag, page, i, "scale", g_page_text_scale[i], 3);
		SetScale(g_page_labels[i], g_page_text_scale[i][0], g_page_text_scale[i][1], g_page_text_scale[i][2]);




		get_group_floats(tag, page, i, "rotate", g_page_text_rot[i], 3);
		SetRot(g_page_labels[i], g_page_text_rot[i][0], g_page_text_rot[i][1], g_page_text_rot[i][2], 0, 0);




		get_group_floats(tag, page, i, "color", g_page_text_color[i], 4);
		SetColor(g_page_labels[i], g_page_text_color[i][0], g_page_text_color[i][1], g_page_text_color[i][2],
				alpha * g_page_text_color[i][3]);




		if(get_group_tag_attr(tag, page, i, "size", text, 64) == 1) { size = atoi(text); }
		SetOptionI(g_page_labels[i], TAG("FSIZ"), size);


		if(get_group_tag_attr(tag, page, i, "align", text, 64) == 1) {
			if(0 == strcmp("left", text)) {
				align = ALIGN_LEFT;
			} else if(0 == strcmp("center", text)) {
				align = ALIGN_CENTER;
			} else if(0 == strcmp("right", text)) {
				align = ALIGN_RIGHT;
			}
		}
		SetOptionI(g_page_labels[i], TAG("HALN"), align);
		SetOptionI(g_page_labels[i], TAG("FONT"), FontID(0));
		SetOptionI(g_page_labels[i], TAG("ZSRT"), ZSORT_NONE);
		SetOptionI(g_page_labels[i], TAG("ALPH"), BLEND_ALPHA);
	}



	return g_page_text_count;
}

/* @line 261 */
stock page_texts_ready()
{
	new i;

	for(i = 0; i < g_page_text_count; i++) {
		if(0 < g_page_labels[i]) {
			new rect[5]; // valid once the text is laid out
			GetOptionP(g_page_labels[i], TAG("RECT"), rect, 5);
			if(0 == rect[0]) { return 0; }

		}
	}
	return 1;
}

/* @line 279 */
stock fade_page_texts(Float:alpha, Float:duration)
{
	if(0 == g_page_text_count) { return; }

	for(new i; i < g_page_text_count; i++) {
		AnimColor(g_page_labels[i], g_page_text_color[i][0], g_page_text_color[i][1], g_page_text_color[i][2],
				alpha * g_page_text_color[i][3], duration, 0.0, ANIM_FUNC_LINEAR);
	}
}

stock g_page_boxes[PAGE_BOX_MAX];
stock g_page_box_count;

// TEXTBOX elements
/* @line 320 */
stock create_page_textboxes(parent, page[], Float:alpha)
{
	new tag[] = "TEXTBOX";
	new ints[] = {10, 1, 0, 0}; // size of the font and space between the lines
	new Float:floats[4];
	new text[256];

	for(new i; i < PAGE_BOX_MAX; i++)
	{
		// No more texts
		if(0 == get_group_text(tag, page, i, text, 256)) { break; }


		g_page_boxes[i] = CreateTextbox(parent);
		g_page_box_count++;


		get_group_ints(tag, page, i, "size", ints, 4);
		SetOptionI(g_page_boxes[i], TAG("FSIZ"), ints[0]);
		SetOptionI(g_page_boxes[i], TAG("LS64"), ints[1] << 6); // 1/64 pixel


		get_group_ints(tag, page, i, "box", ints, 4);
		SetOptionI(g_page_boxes[i], TAG("TW64"), ints[0] << 6);
		SetOptionI(g_page_boxes[i], TAG("TH64"), ints[1] << 6);


		get_group_floats(tag, page, i, "pos", floats, 4);
		SetPos(g_page_boxes[i], floats[0], floats[1], floats[2], 0);


		get_group_floats(tag, page, i, "color", floats, 4);
		SetColor(g_page_boxes[i], floats[0], floats[1], floats[2], floats[3] * alpha);


		SetRot(g_page_boxes[i], 0.0, 0.0, 0.0, 0, 0);
		SetScale(g_page_boxes[i], 1.0, 1.0, 1.0);
		SetOptionI(g_page_boxes[i], TAG("ZSRT"), ZSORT_OVERLAY);
		SetOptionI(g_page_boxes[i], TAG("ALPH"), BLEND_ADD);


		SetOptionS(g_page_boxes[i], TAG("UTF8"), text);
	}


	return g_page_box_count;
}

/* @line 372 */
stock page_textboxes_ready()
{
	new i;


	for(i = 0; i < g_page_box_count; i++) {
		if(0 < g_page_boxes[i]) {
			new rect[5]; // valid once the text is laid out
			GetOptionP(g_page_boxes[i], TAG("RECT"), rect, 5);

			if(0 == rect[0]) { return 0; }

		}
	}
	return 1;
}

// Text of element index of the group
/* @line 395 */
stock get_group_text(tag[], group[], index, text[], maxlen)
{
	new dom_root = domRoot();

	for(new node = domFirstChild(dom_root, tag); node; node = domNext(node, tag)) {
		new name[64];
		domGetData(node, "group", name, 64);
		if(0 == strcmp(name, group)) {
			if(0 == index--) { return domGetData(node, "", text, maxlen); } // this one

		}
	}
	return 0;
}
