// PSBB/main/fifa-index.bnx: Small 2.1.0, sc -d1 -t0 -\ -C+ -P+ -;+ KIT=8
// The page of FIFA (fifa-index.xml): three buttons in a row

#include <bn>
#include "common/bg.inc"
#include "common/pad_util.inc"

const BUTTON_MAX = 3;

new g_buttons[BUTTON_MAX];
new g_banner;
new g_box; // cover of the game

/* @line 18 */
main()
{
	new i;
	// The first time only
	load_bg("bg", "", "", 340, 90, 0.6);
	new bg_url[256] = {0}; // background
	get_tag_attr("IMG", "bg", "src", bg_url, 256);
	if(strlen(bg_url))
	{
		send_bg_message_str(TAG("BGIM"), bg_url);
	}

	set_pad_help(PAD_CIRCLE | PAD_CROSS);



	g_banner = create_image("banner");
	g_box = create_image("box");

	SetPos(g_banner, 416.0, 200.0, 0.0, 0);
	SetPos(g_box, 120.0, 258.0, 0.0, 0);
	// The buttons start on the right, out of the screen
	g_buttons[0] = create_button(1);
	g_buttons[1] = create_button(2);
	g_buttons[2] = create_button(3);
	SetPos(g_buttons[0], 662.0 + 132.0, 228.0 + 24.0, 0.0, 0);
	SetPos(g_buttons[1], 662.0 + 132.0, 305.0 + 24.0, 0.0, 0);
	SetPos(g_buttons[2], 662.0 + 132.0, 305.0 + 24.0, 0.0, 0);

	new cursor;
	// The first one is selected
	SetScale(g_buttons[0], 1.1, 1.1, 1.0);
	SetColor(g_banner, 1.0, 1.0, 1.0, 0.0);
	SetColor(g_box, 1.0, 1.0, 1.0, 0.0);

	update_buttons(cursor);

	for(i = 0; i < BUTTON_MAX; i++)
	{
		Show(g_buttons[i]);
	}

	Show(g_banner);
	Show(g_box);
	// The buttons come in together: i is BUTTON_MAX
	AnimMoveLine(g_buttons[0], 280.0, 356.0, 0.0, 196.0 + 60.0 * i, 0.0, ANIM_FUNC_EXPONENT);
	AnimMoveLine(g_buttons[1], 415.0, 356.0, 0.0, 196.0 + 60.0 * i, 0.0, ANIM_FUNC_EXPONENT);
	AnimMoveLine(g_buttons[2], 550.0, 356.0, 0.0, 196.0 + 60.0 * i, 0.0, ANIM_FUNC_EXPONENT);

	AnimColor(g_banner, 1.0, 1.0, 1.0, 1.0, 180.0, 0.0, ANIM_FUNC_EXPONENT);
	AnimColor(g_box, 1.0, 1.0, 1.0, 1.0, 180.0, 0.0, ANIM_FUNC_EXPONENT);


	new href[256] = {0};
	new key[256];


	for(;;)
	{
		new pressed;
		PadState(_, pressed, _, _, -1);


		// Opens the page; the button grows and fades out
		if(pressed & PAD_CIRCLE) {
			sndSePlay(SE_DECIDE);

			SetOptionI(g_buttons[cursor], TAG("ZSRT"), ZSORT_OVERLAY);
			AnimScale(g_buttons[cursor], 4.0, 4.0, 4.0, 1500.0, 0.0, ANIM_FUNC_EXPONENT);
			AnimColor(g_buttons[cursor], 1.0, 1.0, 1.0, 0.0, 1500.0, 0.0, ANIM_FUNC_EXPONENT);
			AnimMoveLine(g_buttons[cursor], 320.0, 240.0, 0.0, 1500.0, 0.0, ANIM_FUNC_EXPONENT);


			sprintf(key, "%d", cursor + 1);
			get_tag_attr("LINK", key, "href", href, 256);
			if(strlen(href))
			{
				xmlLoadStart(href, _, _, XMLLOAD_MAIN);
				break;
			}
		}



		// Previous button
		if(pressed & PAD_UP || pressed & PAD_LEFT) {
			cursor--;
			sndSePlay(SE_CURSOR);
			if(cursor < 0) { cursor = BUTTON_MAX - 1; }
			update_buttons(cursor);
		}
		// Next button
		if(pressed & PAD_DOWN || pressed & PAD_RIGHT) {
			cursor++;
			if(cursor >= BUTTON_MAX) { cursor = 0; }
			sndSePlay(SE_CURSOR);
			update_buttons(cursor);
		}

		// Back
		if(pressed & PAD_CROSS)
		{
			sndSePlay(SE_CANCEL);
			get_tag_attr("LINK", "back", "href", href, 256);
			if(strlen(href))
			{
				xmlLoadStart(href, _, _, XMLLOAD_MAIN);
				break;
			}
		}
		// Music on or off
		if(pressed & PAD_SQUARE)
		{
			printf("Sending message BGM0\n");
			send_bg_message(TAG("BGM0"), 0, 0, 0, 0);
		}

		sleep;
	}

	// Waits for the next page
	set_pad_help(0);
	wait_xml_load();
	return;
}

// Lights the button of the cursor
/* @line 145 */
update_buttons(cursor)
{
	for(new i; i < BUTTON_MAX; i++)
	{
		if(cursor == i)
		{
			SetScale(g_buttons[i], 1.05, 1.05, 1.0);
			SetColor(g_buttons[i], 1.1, 1.1, 1.1, 1.0);
		}
		else
		{
			AnimScale(g_buttons[i], 1.0, 1.0, 1.0, 180.0, 0.0, ANIM_FUNC_LINEAR);
			AnimColor(g_buttons[i], 0.875, 0.875, 0.875, 1.0, 180.0, 0.0, ANIM_FUNC_EXPONENT);
		}
	}
}

// Plane of a BUTTON_IMG element
/* @line 166 */
create_button(id)
{
	new url[64];
	new key[64];
	sprintf(key, "%d", id);
	get_tag_attr("BUTTON_IMG", key, "src", url, 64);

	new texture = load_texture(url);
	new plane = create_texture_plane(texture);
	return plane;
}

// Plane of an IMG element
/* @line 201 */
create_image(id[])
{
	new url[64];
	get_tag_attr("IMG", id, "src", url, 64);

	new texture = load_texture(url);
	new plane = create_texture_plane(texture);
	return plane;
}

// Plane of the last texture loaded, as large as the image
/* @line 216 */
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
/* @line 232 */
load_texture(url[])
{
	imgDecStart(url, 0, 0, -1, 100, 0);
	if(wait_image_decode() == IMG_DONE) {
		new texture = imgTexID();
		imgKeepTex(texture);
		return texture;
	}
	return 0;
}
