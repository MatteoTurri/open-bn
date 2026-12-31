// PSBB/main/menu.bnx: Small 2.1.0, sc -d1 -t0 -\ -C+ -P+ -;+ KIT=8
// The menu of the channel (index.xml): four buttons, each with its picture

#include <bn>
#include "common/bg.inc"
#include "common/pad_util.inc"

const BUTTON_MAX = 4;

new g_buttons[BUTTON_MAX];
new g_descs[BUTTON_MAX]; // picture of each button
new g_box; // frame of the picture
new g_arrow; // beside the selected button
new g_banner;
new g_medal; // turns behind the menu

/* @line 28 */
main()
{
	new i;
	// One of the two medals
	if(random(100) % 2)
	{
		g_medal = create_image("medal1");
	}
	else
	{
		g_medal = create_image("medal2");
	}
	SetPos(g_medal, 320.0, 240.0, 0.0, 0); // it comes from the front, turning
	SetOptionI(g_medal, TAG("ZSRT"), ZSORT_BACKGROUND);
	SetScale(g_medal, 3.0, 3.0, 3.0);
	SetColor(g_medal, 1.0, 1.0, 1.0, 0.0);
	AnimScale(g_medal, 1.5, 1.5, 1.5, 2000.0, 0.0, ANIM_FUNC_EXPONENT);
	SetRot(g_medal, 1.9, 3.14, 1.8, 0, 0);
	AnimRotate(g_medal, 0.0, 0.0, 0.0, 2000.0, 0.0, ANIM_FUNC_EXPONENT, 0);
	AnimColor(g_medal, 1.0, 1.0, 1.0, 0.66, 2000.0, 0.0, ANIM_FUNC_EXPONENT);
	AnimMoveLine(g_medal, 128.0, 128.0, 0.0, 2000.0, 0.0, ANIM_FUNC_EXPONENT);
	Show(g_medal);
	new unused;

	// Background
	new bg_url[256] = {0};
	get_tag_attr("IMG", "bg", "src", bg_url, 256);
	if(strlen(bg_url))
	{
		send_bg_message_str(TAG("BGIM"), bg_url);
	}
	// The music starts here
	send_bg_message(TAG("BGMC"), 0, 0, 0, 0);


	set_pad_help(PAD_CIRCLE | PAD_CROSS | PAD_SQUARE);

	g_box = create_box();
	g_arrow = create_arrow();
	g_banner = create_image("banner");


	// Buttons and pictures
	g_buttons[0] = create_button(1);
	g_buttons[1] = create_button(2);
	g_buttons[2] = create_button(3);
	g_buttons[3] = create_button(4);

	g_descs[0] = create_desc(1);
	g_descs[1] = create_desc(2);
	g_descs[2] = create_desc(3);
	g_descs[3] = create_desc(4);
	// The buttons start on the right, out of the screen
	for(i = 0; i < BUTTON_MAX; i++)
	{
		SetPos(g_buttons[i], 670.0 + 128.0, 114.0 + 32.0 + i * 68, 0.0, 0);
	}

	SetPos(g_descs[0], 42.0 + 128.0, 140.0 + 112.0, 0.0, 0);
	SetPos(g_descs[1], 42.0 + 128.0, 140.0 + 112.0, 0.0, 0);
	SetPos(g_descs[2], 42.0 + 128.0, 140.0 + 112.0, 0.0, 0);
	SetPos(g_descs[3], 42.0 + 128.0, 140.0 + 112.0, 0.0, 0);

	new cursor;

	SetScale(g_buttons[0], 1.1, 1.1, 1.0);

	Show(g_box);
	Show(g_arrow);


	SetPos(g_banner, 480.0, 90.0, 0.0, 0);
	Show(g_banner);


	SetColor(g_descs[0], 1.0, 1.0, 1.0, 0.0);
	update_buttons(cursor);
	for(i = 0; i < BUTTON_MAX; i++)
	{
		Show(g_buttons[i]);
	}
	// And come in one after the other
	for(i = 0; i < BUTTON_MAX; i++)
	{
		AnimMoveLine(g_buttons[i], 370.0 + 128.0, 126.0 + 32.0 + i * 68, 0.0, 180.0 + 60.0 * i, 0.0, ANIM_FUNC_EXPONENT);
	}

	// The rest fades in
	SetColor(g_box, 1.0, 1.0, 1.0, 0.0);
	AnimColor(g_box, 1.0, 1.0, 1.0, 1.0, 300.0, 0.0, ANIM_FUNC_EXPONENT);
	SetColor(g_arrow, 1.0, 1.0, 1.0, 0.0);
	AnimColor(g_arrow, 1.0, 1.0, 1.0, 1.0, 300.0, 0.0, ANIM_FUNC_EXPONENT);
	AnimColor(g_descs[0], 1.0, 1.0, 1.0, 1.0, 300.0, 0.0, ANIM_FUNC_EXPONENT);

	new href[256] = {0};
	new key[256];


	for(;;)
	{
		new pressed;
		PadState(_, pressed, _, _, -1);
		{





			// The medal goes on turning
			new Float:x;
			new Float:y;
			new Float:z;
			GetRot(g_medal, x, y, z, 0, 0);
			AnimRotate(g_medal, 0.0, 0.0, 0.14 + z, 1000.0, 0.0, ANIM_FUNC_LINEAR, 0);
		}




		// Opens the page; the button grows and fades out
		if(pressed & PAD_CIRCLE) {
			sndSePlay(SE_DECIDE);
			sprintf(key, "%d", cursor + 1);
			get_tag_attr("LINK", key, "href", href, 256);

			SetOptionI(g_buttons[cursor], TAG("ZSRT"), ZSORT_OVERLAY);
			AnimScale(g_buttons[cursor], 4.0, 4.0, 4.0, 1500.0, 0.0, ANIM_FUNC_EXPONENT);
			AnimColor(g_buttons[cursor], 1.0, 1.0, 1.0, 0.0, 1500.0, 0.0, ANIM_FUNC_EXPONENT);
			AnimMoveLine(g_buttons[cursor], 320.0, 240.0, 0.0, 1500.0, 0.0, ANIM_FUNC_EXPONENT);

			if(strlen(href))
			{
				xmlLoadStart(href, _, _, XMLLOAD_MAIN);
				break;
			}
		}



		// The cursor goes round
		if(pressed & PAD_UP) {
			cursor--;
			sndSePlay(SE_CURSOR);
			if(cursor < 0) { cursor = BUTTON_MAX - 1; }
			update_buttons(cursor);
		}

		if(pressed & PAD_DOWN) {
			cursor++;
			if(cursor > BUTTON_MAX - 1) { cursor = 0; }
			sndSePlay(SE_CURSOR);
			update_buttons(cursor);
		}


		// Back to PSBBN, the window of the background closes too
		if(pressed & PAD_CROSS)
		{
			sndSePlay(SE_CANCEL);
			load_top_menu();
			send_bg_message(TAG("CLOS"), 0, 0, 0, 0);
			break;
		}

		// Music on or off
		if(pressed & PAD_SQUARE)
		{
			sndSePlay(SE_CURSOR);
			printf("Sending message BGM0\n");
			send_bg_message(TAG("BGM0"), 0, 0, 0, 0);
		}
		// Not in the help
		if(pressed & PAD_TRIANGLE)
		{
			xmlLoadStart("info2.xml", _, _, XMLLOAD_MAIN);
			break;
		}

		sleep;
	}






	// The medal goes as it came
	AnimScale(g_medal, 3.0, 3.0, 3.0, 1000.0, 0.0, ANIM_FUNC_EXPONENT);

	AnimRotate(g_medal, 1.9, 3.14, 1.8, 1000.0, 0.0, ANIM_FUNC_EXPONENT, 0);
	AnimColor(g_medal, 1.0, 1.0, 1.0, 0.0, 1000.0, 0.0, ANIM_FUNC_EXPONENT);
	AnimMoveLine(g_medal, 320.0, 240.0, 0.0, 1000.0, 0.0, ANIM_FUNC_EXPONENT);



	// Waits for the next page
	set_pad_help(0);
	wait_xml_load();
	return;
}

// Lights the button of the cursor and shows its picture
/* @line 230 */
update_buttons(cursor)
{
	for(new i; i < BUTTON_MAX; i++)
	{
		if(cursor == i)
		{
			SetScale(g_buttons[i], 1.1, 1.1, 1.0);
			SetColor(g_buttons[i], 1.0, 1.0, 1.0, 1.0);
			Show(g_descs[i]);
		}
		else
		{
			AnimScale(g_buttons[i], 1.0, 1.0, 1.0, 180.0, 0.0, ANIM_FUNC_LINEAR);
			AnimColor(g_buttons[i], 0.875, 0.875, 0.875, 1.0, 180.0, 0.0, ANIM_FUNC_EXPONENT);
			Hide(g_descs[i]);
		}
	}
	AnimMoveLine(g_arrow, 334.0, 156.0 + cursor * 68, 0.0, 120.0, 0.0, ANIM_FUNC_EXPONENT);
}

// Plane of a BUTTON_IMG element
/* @line 254 */
create_button(id)
{
	new url[64];
	new key[64];
	sprintf(key, "%d", id);
	get_tag_attr("BUTTON_IMG", key, "src", url, 64);

	new texture = load_texture(url);
	new plane = create_texture_plane(texture);

	SetLocalScale(plane, 241.0, 57.0, 0.0);
	return plane;
}

// Plane of a DESC_IMG element
/* @line 273 */
create_desc(id)
{
	new url[64];
	new key[64];
	sprintf(key, "%d", id);
	get_tag_attr("DESC_IMG", key, "src", url, 64);

	new texture = load_texture(url);
	new plane = create_texture_plane(texture);

	return plane;
}

// Frame of the picture
/* @line 291 */
create_box()
{
	new url[64];
	get_tag_attr("IMG", "box", "src", url, 64);

	new texture = load_texture(url);
	new plane = create_texture_plane(texture);

	SetPos(plane, 30.0 + 141.0, 126.0 + 132.0, 0.0, 0);
	return plane;
}

// Arrow beside the buttons
/* @line 306 */
create_arrow()
{
	new url[64];
	get_tag_attr("IMG", "arrow", "src", url, 64);

	new texture = load_texture(url);
	new plane = create_texture_plane(texture);

	SetPos(plane, 330.0, 136.0, 0.0, 0);
	return plane;
}

// Plane of an IMG element
/* @line 323 */
create_image(id[])
{
	new url[64];
	get_tag_attr("IMG", id, "src", url, 64);

	new texture = load_texture(url);
	new plane = create_texture_plane(texture);
	return plane;
}

// Plane of the last texture loaded, as large as the image
/* @line 339 */
create_texture_plane(texture)
{
	new plane = CreatePlane(Disp2D(0));
	Hide(plane);
	SetTexture(plane, texture, 0, -1);
	new Float:width = float(imgTexOrgWidth());
	new Float:height = float(imgTexOrgHeight());
	SetLocalScale(plane, width, height, 0.0);
	return plane;
}

// 0 without the image
/* @line 356 */
load_texture(url[])
{
	imgDecStart(url, 0, 0, -1, 100, 0);
	if(wait_image_decode() == IMG_DONE) {
		new texture = imgTexID();
		return texture;
	}
	return 0;
}
