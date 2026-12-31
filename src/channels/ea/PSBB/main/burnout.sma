// PSBB/main/burnout.bnx: Small 2.1.0, sc -d1 -t0 -\ -C+ -P+ -;+ KIT=8
// The page of Burnout 3 (burnout.xml): five buttons

#include <bn>
#include "common/bg.inc"
#include "common/pad_util.inc"
#include "image.inc"

const BUTTON_MAX = 5;

new g_buttons[BUTTON_MAX]; // 0 to 2 on the left, 3 and 4 on the right
new g_banner;
new g_box; // cover of the game

/* @line 19 */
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

	SetPos(g_banner, 424.0, 132.0, 0.0, 0);
	SetPos(g_box, 120.0, 244.0, 0.0, 0);
	// The buttons start on the right, out of the screen
	for(i = 0; i < BUTTON_MAX; i++)
	{
		g_buttons[i] = create_button(i);
		SetPos(g_buttons[i], 640.0 + 640.0, 320.0, 0.0, 0);
	}

	SetColor(g_banner, 1.0, 1.0, 1.0, 0.0);
	SetColor(g_box, 1.0, 1.0, 1.0, 0.0);

	for(i = 0; i < BUTTON_MAX; i++)
	{
		Show(g_buttons[i]);
	}

	Show(g_banner);
	Show(g_box);
	// The buttons come in together: i is BUTTON_MAX
	AnimMoveLine(g_buttons[0], 332.0, 238.0, 0.0, 180.0 + 60.0 * i, 0.0, ANIM_FUNC_EXPONENT);
	AnimMoveLine(g_buttons[1], 332.0, 288.0, 0.0, 180.0 + 60.0 * i, 0.0, ANIM_FUNC_EXPONENT);
	AnimMoveLine(g_buttons[2], 332.0, 338.0, 0.0, 180.0 + 60.0 * i, 0.0, ANIM_FUNC_EXPONENT);
	AnimMoveLine(g_buttons[3], 522.0, 288.0, 0.0, 180.0 + 60.0 * i, 0.0, ANIM_FUNC_EXPONENT);
	AnimMoveLine(g_buttons[4], 522.0, 338.0, 0.0, 180.0 + 60.0 * i, 0.0, ANIM_FUNC_EXPONENT);

	AnimColor(g_banner, 1.0, 1.0, 1.0, 1.0, 180.0, 0.0, ANIM_FUNC_EXPONENT);
	AnimColor(g_box, 1.0, 1.0, 1.0, 1.0, 180.0, 0.0, ANIM_FUNC_EXPONENT);

	new cursor;
	update_buttons(cursor);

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


			sprintf(key, "%d", cursor);
			get_tag_attr("LINK", key, "href", href, 256);
			if(strlen(href))
			{
				xmlLoadStart(href, _, _, XMLLOAD_MAIN);
				break;
			}
		}

		// Up in the column
		if(pressed & PAD_UP)
		{
			if(0 == cursor) { cursor = 2; }
			else if(cursor == 1) { cursor = 0; }
			else if(cursor == 2) { cursor = 1; }
			else if(cursor == 3) { cursor = 4; }
			else if(cursor == 4) { cursor = 3; }
			sndSePlay(SE_CURSOR);
			update_buttons(cursor);
		}
		if(pressed & PAD_DOWN) { // down in the column
			if(0 == cursor) { cursor = 1; }
			else if(cursor == 1) { cursor = 2; }
			else if(cursor == 2) { cursor = 0; }
			else if(cursor == 3) { cursor = 4; }
			else if(cursor == 4) { cursor = 3; }
			sndSePlay(SE_CURSOR);
			update_buttons(cursor);
		}
		// To the other column
		if(pressed & PAD_LEFT || pressed & PAD_RIGHT) {
			if(0 == cursor) { cursor = 0; } // redundant as written
			else if(cursor == 1) { cursor = 3; }
			else if(cursor == 2) { cursor = 4; }
			else if(cursor == 3) { cursor = 1; }
			else if(cursor == 4) { cursor = 2; }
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
/* @line 159 */
update_buttons(cursor)
{
	for(new i; i < BUTTON_MAX; i++)
	{
		if(cursor == i)
		{
			SetScale(g_buttons[i], 1.05, 1.05, 1.0);
			SetColor(g_buttons[i], 1.0, 1.0, 1.0, 1.0);
		}
		else
		{
			AnimScale(g_buttons[i], 1.0, 1.0, 1.0, 180.0, 0.0, ANIM_FUNC_LINEAR);
			AnimColor(g_buttons[i], 0.875, 0.875, 0.875, 1.0, 180.0, 0.0, ANIM_FUNC_EXPONENT);
		}
	}
}

// Plane of a BUTTON_IMG element
/* @line 180 */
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
