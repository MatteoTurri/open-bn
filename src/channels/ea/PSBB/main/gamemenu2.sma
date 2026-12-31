// PSBB/main/gamemenu2.bnx: Small 2.1.0, sc -d1 -t0 -\ -C+ -P+ -;+ KIT=8
// The menu of the games (gamemenu.xml): four buttons, two by two, each with the cover of its game

#include <bn>
#include "common/bg.inc"
#include "common/pad_util.inc"
#include "image.inc"

const BUTTON_MAX = 4;

new g_buttons[BUTTON_MAX];
new g_boxes[BUTTON_MAX]; // covers, one over the other
new g_banner;

/* @line 19 */
main()
{
	new i;
	// Background
	new bg_url[256] = {0};
	get_tag_attr("IMG", "bg", "src", bg_url, 256);
	if(strlen(bg_url))
	{
		send_bg_message_str(TAG("BGIM"), bg_url);
	}

	set_pad_help(PAD_CIRCLE | PAD_CROSS);



	g_banner = create_image("banner");
	SetPos(g_banner, 320.0, 106.0, 0.0, 0);

	for(i = 0; i < BUTTON_MAX; i++)
	{
		g_buttons[i] = create_button(i);
		g_boxes[i] = create_box(i);
		SetPos(g_boxes[i], 550.0, 274.0, 0.0, 0);
		SetColor(g_boxes[i], 1.0, 1.0, 1.0, 0.0);
		Show(g_boxes[i]);
	}
	// Each button starts out of a corner
	SetPos(g_buttons[0], 124.0 - 640.0, 204.0 - 480.0, 0.0, 0);
	SetPos(g_buttons[1], 344.0 + 640.0, 204.0 - 480.0, 0.0, 0);
	SetPos(g_buttons[2], 124.0 - 640.0, 328.0 + 480.0, 0.0, 0);
	SetPos(g_buttons[3], 344.0 + 640.0, 328.0 + 480.0, 0.0, 0);

	for(i = 0; i < BUTTON_MAX; i++)
	{
		Show(g_buttons[i]);
	}

	Show(g_banner);
	AnimColor(g_banner, 1.0, 1.0, 1.0, 1.0, 180.0, 0.0, ANIM_FUNC_EXPONENT);
	// The buttons come in together: i is BUTTON_MAX
	AnimMoveLine(g_buttons[0], 124.0, 214.0, 0.0, 180.0 + 60.0 * i, 0.0, ANIM_FUNC_EXPONENT);
	AnimMoveLine(g_buttons[1], 344.0, 214.0, 0.0, 180.0 + 60.0 * i, 0.0, ANIM_FUNC_EXPONENT);
	AnimMoveLine(g_buttons[2], 124.0, 338.0, 0.0, 180.0 + 60.0 * i, 0.0, ANIM_FUNC_EXPONENT);
	AnimMoveLine(g_buttons[3], 344.0, 338.0, 0.0, 180.0 + 60.0 * i, 0.0, ANIM_FUNC_EXPONENT);
	// Waits a moment
	for(i = 0; i < 20; i++) {
		sleep;
	}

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


		// To the other row
		if(pressed & PAD_UP || pressed & PAD_DOWN) {
			if(0 == cursor) { cursor = 2; }
			else if(cursor == 1) { cursor = 3; }
			else if(cursor == 2) { cursor = 0; }
			else if(cursor == 3) { cursor = 1; }
			sndSePlay(SE_CURSOR);
			update_buttons(cursor);
		}
		// To the other column
		if(pressed & PAD_LEFT || pressed & PAD_RIGHT) {
			if(0 == cursor) { cursor = 1; }
			else if(cursor == 1) { cursor = 0; }
			else if(cursor == 2) { cursor = 3; }
			else if(cursor == 3) { cursor = 2; }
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

// Lights the button of the cursor and shows its cover
/* @line 147 */
update_buttons(cursor)
{
	for(new i; i < BUTTON_MAX; i++)
	{
		if(cursor == i)
		{
			SetScale(g_buttons[i], 1.05, 1.05, 1.05);
			SetColor(g_buttons[i], 1.0, 1.0, 1.0, 1.0);
			AnimColor(g_boxes[i], 1.0, 1.0, 1.0, 1.0, 180.0, 0.0, ANIM_FUNC_EXPONENT);
		}
		else
		{
			AnimScale(g_buttons[i], 1.0, 1.0, 1.0, 180.0, 0.0, ANIM_FUNC_LINEAR);
			AnimColor(g_buttons[i], 0.8, 0.8, 0.8, 1.0, 180.0, 0.0, ANIM_FUNC_EXPONENT);
			AnimColor(g_boxes[i], 1.0, 1.0, 1.0, 0.0, 180.0, 0.0, ANIM_FUNC_EXPONENT);
		}
	}
}

// Plane of a BUTTON_IMG element
/* @line 167 */
create_button(id)
{
	new url[128];
	new key[8];
	sprintf(key, "%d", id);
	get_tag_attr("BUTTON_IMG", key, "src", url, 128);

	new texture = load_texture(url);
	new plane = create_texture_plane(texture);
	return plane;
}

// Plane of a BOX_IMG element
/* @line 179 */
create_box(id)
{
	new url[128];
	new key[8];
	sprintf(key, "%d", id);
	get_tag_attr("BOX_IMG", key, "src", url, 128);

	new texture = load_texture(url);
	new plane = create_texture_plane(texture);
	return plane;
}
