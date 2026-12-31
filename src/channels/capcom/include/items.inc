// The images and the texts of a page: the elements IMG and TEXT, numbered from 0

#if defined _items_included
	#endinput
#endif
#define _items_included

stock Float:g_def_pos[3];
stock Float:g_def_color[4];
stock Float:g_def_scale[3];
stock Float:g_def_rot[3];

stock g_image_planes[IMAGE_MAX];
stock Float:g_image_pos[IMAGE_MAX][3];
stock Float:g_image_color[IMAGE_MAX][4];
stock Float:g_image_scale[IMAGE_MAX][3];
stock Float:g_image_rot[IMAGE_MAX][3];
stock g_image_textures[IMAGE_MAX];
stock g_image_count;

/* @line 22 */
stock reset_defaults()
{
	new i;

	for(i = 0; i < 3; i++) {
		g_def_pos[i] = 1.0;
		g_def_scale[i] = 1.0;
		g_def_rot[i] = 0.0;
	}
	for(i = 0; i < 4; i++) {
		g_def_color[i] = 1.0;
	}
}

// An attribute that is not there keeps the value of the element before
/* @line 37 */
stock set_defaults(Float:pos[], Float:color[], Float:scale[], Float:rot[])
{
	new i;

	for(i = 0; i < 3; i++) {
		g_def_pos[i] = pos[i];
		g_def_scale[i] = scale[i];
		g_def_rot[i] = rot[i];
	}
	for(i = 0; i < 4; i++) {
		g_def_color[i] = color[i];
	}
}

/* @line 53 */
stock get_defaults(Float:pos[], Float:color[], Float:scale[], Float:rot[])
{
	new i;

	for(i = 0; i < 3; i++) {
		pos[i] = g_def_pos[i];
		scale[i] = g_def_scale[i];
		rot[i] = g_def_rot[i];
	}
	for(i = 0; i < 4; i++) {
		color[i] = g_def_color[i];
	}
}

// IMG elements; -1 when one that must be there is not
/* @line 203 */
stock create_images(parent, Float:alpha)
{
	new tag[] = "IMG";
	new id[4];
	new text[64];


	reset_defaults();

	for(new i; i < IMAGE_MAX; i++) {
		sprintf(id, "image_%d", i);
		// No more images
		if(0 == get_tag_attr(tag, id, "src", text, 64)) { break; }

		g_image_planes[i] = CreatePlane(parent);
		g_image_count++;

		g_image_textures[i] = load_texture(g_image_planes[i], text, 10);

		if(0 == g_image_textures[i]) {
			get_tag_attr(tag, id, "imp", text, 64);
			if(atoi(text)) { return -1; } // important: "1"

		}
		get_defaults(g_image_pos[i], g_image_color[i], g_image_scale[i], g_image_rot[i]); // those of the image before


		get_tag_floats(tag, id, "pos", g_image_pos[i], 3);
		SetPos(g_image_planes[i], g_image_pos[i][0], g_image_pos[i][1], g_image_pos[i][2], 0);




		get_tag_floats(tag, id, "scale", g_image_scale[i], 3);
		SetScale(g_image_planes[i], g_image_scale[i][0], g_image_scale[i][1], g_image_scale[i][2]);




		get_tag_floats(tag, id, "rotate", g_image_rot[i], 3);
		SetRot(g_image_planes[i], g_image_rot[i][0], g_image_rot[i][1], g_image_rot[i][2], 0, 0);




		get_tag_floats(tag, id, "color", g_image_color[i], 4);
		SetColor(g_image_planes[i], g_image_color[i][0], g_image_color[i][1], g_image_color[i][2],
				alpha * g_image_color[i][3]);



		SetOptionI(g_image_planes[i], TAG("ZSRT"), ZSORT_NONE);
		SetOptionI(g_image_planes[i], TAG("ALPH"), BLEND_ALPHA);
		// For the next one
		set_defaults(g_image_pos[i], g_image_color[i], g_image_scale[i], g_image_rot[i]);
	}



	return g_image_count;
}

/* @line 268 */
stock fade_images(Float:alpha, Float:duration)
{
	if(0 == g_image_count) { return; }

	for(new i; i < g_image_count; i++) {
		AnimColor(g_image_planes[i], g_image_color[i][0], g_image_color[i][1], g_image_color[i][2],
				alpha * g_image_color[i][3], duration, 0.0, ANIM_FUNC_LINEAR);
	}
}

stock g_text_labels[TEXT_MAX];
stock Float:g_text_pos[TEXT_MAX][3];
stock Float:g_text_color[TEXT_MAX][4];
stock Float:g_text_scale[TEXT_MAX][3];
stock Float:g_text_rot[TEXT_MAX][3];
stock g_text_count;

// TEXT elements, of one line
/* @line 308 */
stock create_texts(parent, Float:alpha)
{
	new tag[] = "TEXT";
	new id[4];
	new text[64];


	new size = 10; // font, in pixels
	new align = ALIGN_CENTER;

	reset_defaults();

	for(new i; i < TEXT_MAX; i++) {
		sprintf(id, "text_%d", i);
		// No more texts
		if(0 == get_tag_attr(tag, id, "value", text, 64)) { break; }

		g_text_labels[i] = CreateLabel(parent);
		g_text_count++;

		SetOptionS(g_text_labels[i], TAG("UTF8"), text);
		// Those of the text before
		get_defaults(g_text_pos[i], g_text_color[i], g_text_scale[i], g_text_rot[i]);


		get_tag_floats(tag, id, "pos", g_text_pos[i], 3);
		SetPos(g_text_labels[i], g_text_pos[i][0], g_text_pos[i][1], g_text_pos[i][2], 0);




		get_tag_floats(tag, id, "scale", g_text_scale[i], 3);
		SetScale(g_text_labels[i], g_text_scale[i][0], g_text_scale[i][1], g_text_scale[i][2]);




		get_tag_floats(tag, id, "rotate", g_text_rot[i], 3);
		SetRot(g_text_labels[i], g_text_rot[i][0], g_text_rot[i][1], g_text_rot[i][2], 0, 0);




		get_tag_floats(tag, id, "color", g_text_color[i], 4);
		SetColor(g_text_labels[i], g_text_color[i][0], g_text_color[i][1], g_text_color[i][2],
				alpha * g_text_color[i][3]);




		if(get_tag_attr(tag, id, "size", text, 64) == 1) { size = atoi(text); }
		SetOptionI(g_text_labels[i], TAG("FSIZ"), size);


		if(get_tag_attr(tag, id, "align", text, 64) == 1) {
			if(0 == strcmp("left", text)) {
				align = ALIGN_LEFT;
			} else if(0 == strcmp("center", text)) {
				align = ALIGN_CENTER;
			} else if(0 == strcmp("right", text)) {
				align = ALIGN_RIGHT;
			}
		}
		SetOptionI(g_text_labels[i], TAG("HALN"), align);
		SetOptionI(g_text_labels[i], TAG("FONT"), FontID(0));
		SetOptionI(g_text_labels[i], TAG("ZSRT"), ZSORT_NONE);
		SetOptionI(g_text_labels[i], TAG("ALPH"), BLEND_ALPHA);
		// For the next one
		set_defaults(g_text_pos[i], g_text_color[i], g_text_scale[i], g_text_rot[i]);
	}



	return g_text_count;
}

/* @line 387 */
stock fade_texts(Float:alpha, Float:duration)
{
	if(0 == g_text_count) { return; }

	for(new i; i < g_text_count; i++) {
		AnimColor(g_text_labels[i], g_text_color[i][0], g_text_color[i][1], g_text_color[i][2],
				alpha * g_text_color[i][3], duration, 0.0, ANIM_FUNC_LINEAR);
	}
}

// A TEXTBOX element; -1 when it must be there and is not
/* @line 418 */
stock create_textbox(parent, id[], Float:alpha)
{
	new tag[] = "TEXTBOX";
	new ints[] = {10, 1, 0, 0}; // size of the font and space between the lines
	new Float:floats[4];
	new text[256];
	new textbox;





	// No text
	if(0 == xmlGetText(tag, id, text, 256))
	{



		get_tag_attr(tag, id, "imp", text, 256);
		if(atoi(text)) { return -1; } // important: "1"

		return 0;
	}


	textbox = CreateTextbox(parent);


	get_tag_ints(tag, id, "size", ints, 4);
	SetOptionI(textbox, TAG("FSIZ"), ints[0]);
	SetOptionI(textbox, TAG("LS64"), ints[1] << 6); // 1/64 pixel


	get_tag_ints(tag, id, "box", ints, 4);
	SetOptionI(textbox, TAG("TW64"), ints[0] << 6);
	SetOptionI(textbox, TAG("TH64"), ints[1] << 6);


	get_tag_floats(tag, id, "pos", floats, 4);
	SetPos(textbox, floats[0], floats[1], floats[2], 0);


	get_tag_floats(tag, id, "color", floats, 4);
	SetColor(textbox, floats[0], floats[1], floats[2], floats[3] * alpha);


	SetRot(textbox, 0.0, 0.0, 0.0, 0, 0);
	SetScale(textbox, 1.0, 1.0, 1.0);
	SetOptionI(textbox, TAG("ZSRT"), ZSORT_OVERLAY);
	SetOptionI(textbox, TAG("ALPH"), BLEND_ADD);



	// The text last
	SetOptionS(textbox, TAG("UTF8"), text);





	return textbox;
}
