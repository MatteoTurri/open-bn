// PSBB/main/catalog.bnx: Small 2.1.0, sc -d1 -t0 -\ -C+ -P+ -;+ KIT=8
// The list of the games (catalog.xml), with the cover of the selected one

#include <bn>
#include "common/bg.inc"
#include "common/pad_util.inc"

const TITLE_MAX = 30;
const ROW_MAX = 6; // on the screen

new g_count;
new g_titles[TITLE_MAX][128];
new g_labels[ROW_MAX]; // titles on the screen
new g_boxes[ROW_MAX]; // and their covers
new g_banner;
new g_list; // frame of the list
new g_bar; // over the selected title
new g_cursor;
new g_top; // title on the first row
new g_rows = ROW_MAX;

/* @line 25 */
main()
{
	new i;
	new href[256] = {0};
	new key[256];
	new title[256];

	// Background
	new bg_url[256] = {0};
	get_tag_attr("IMG", "bg", "src", bg_url, 256);
	if(strlen(bg_url))
	{
		send_bg_message_str(TAG("BGIM"), bg_url);
	}

	set_pad_help(PAD_CIRCLE | PAD_CROSS);



	g_banner = create_image("banner");
	SetPos(g_banner, 230.0, 100.0, 0.0, 0);
	SetColor(g_banner, 1.0, 1.0, 1.0, 0.0);
	Show(g_banner);
	AnimColor(g_banner, 1.0, 1.0, 1.0, 1.0, 180.0, 0.0, ANIM_FUNC_EXPONENT);


	g_list = create_image("list");
	g_bar = create_image("cursor");

	SetPos(g_list, 230.0, 264.0, 0.0, 0);
	SetPos(g_bar, 228.0, 166.0, 0.0, 0);

	// Reads the titles; the first ones go on the screen
	i = 0;
	for(;;)
	{
		sprintf(key, "%d", i);
		if(get_tag_attr("TITLE", key, "text", title, 256))
		{
			if(0 == strlen(title)) {
				break;
			}
			copy_string(g_titles[i], title, 128);

			if(i < ROW_MAX)
			{
				g_labels[i] = create_text(title, 20);
				SetPos(g_labels[i], 222.0, 166.0 + 40.0 * i, 0.0, 0);
				SetColor(g_labels[i], 0.0, 0.0, 0.0, 0.0);
				g_boxes[i] = create_tag_image("BOX_IMG", key);
				SetPos(g_boxes[i], 540.0, 250.0, 0.0, 0);
			}

			i++;
		}
		else
		{
			break;
		}
	}
	g_count = i;

	SetColor(g_boxes[0], 1.0, 1.0, 1.0, 0.0);
	SetColor(g_list, 1.0, 1.0, 1.0, 0.0);
	SetColor(g_bar, 1.0, 1.0, 1.0, 0.0);

	move_bar(g_cursor);
	show_box(0);

	Show(g_list);
	Show(g_bar);

	AnimColor(g_boxes[0], 1.0, 1.0, 1.0, 1.0, 240.0, 0.0, ANIM_FUNC_EXPONENT);
	AnimColor(g_list, 1.0, 1.0, 1.0, 1.0, 240.0, 0.0, ANIM_FUNC_EXPONENT);
	AnimColor(g_bar, 1.0, 1.0, 1.0, 1.0, 240.0, 0.0, ANIM_FUNC_EXPONENT);
	// The titles fade in
	for(i = 0; i < min(g_count, ROW_MAX); i++)
	{
		Show(g_labels[i]);
		AnimColor(g_labels[i], 0.0, 0.0, 0.0, 1.0, 240.0, 0.0, ANIM_FUNC_EXPONENT);
	}




	for(;;)
	{
		new pressed;
		PadState(_, pressed, _, _, -1);


		// Page of the game: the links count from 1
		if(pressed & PAD_CIRCLE) {
			sndSePlay(SE_DECIDE);

			sprintf(key, "%d", g_cursor + 1);
			get_tag_attr("LINK", key, "href", href, 256);
			if(strlen(href))
			{
				xmlLoadStart(href, _, _, XMLLOAD_MAIN);
				break;
			}
		}



		// The list scrolls when the cursor leaves it
		if(pressed & PAD_UP) {
			move_cursor(-1);
		}

		if(pressed & PAD_DOWN) {
			move_cursor(1);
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
			send_bg_message(TAG("BGM0"), 0, 0, 0, 0);
		}

		sleep;
	}

	// Waits for the next page
	set_pad_help(0);
	wait_xml_load();
	return;
}

// Moves the bar to a row, with a flash
/* @line 167 */
move_bar(row)
{
	AnimMoveLine(g_bar, 228.0, 166.0 + 40.0 * row, 0.0, 120.0, 0.0, ANIM_FUNC_EXPONENT);
	SetColor(g_bar, 2.0, 2.0, 2.0, 1.0);
	AnimColor(g_bar, 1.2, 1.2, 1.2, 1.0, 120.0, 0.0, ANIM_FUNC_LINEAR);
}

// Shows the cover of a row
/* @line 175 */
show_box(row)
{
	for(new i; i < min(g_count, ROW_MAX); i++)
	{
		if(row == i)
		{
			Show(g_boxes[i]);
		}
		else
		{
			Hide(g_boxes[i]);
		}
	}
	return;
}

// Up (-1) or down (1)
/* @line 192 */
move_cursor(direction)
{
	switch(direction)
	{
		case 1:
		{
			if(g_cursor >= g_count - 1) {
				return;
			}
			g_cursor++;
			sndSePlay(SE_CURSOR);
			if(g_cursor >= g_top + g_rows) {
				scroll_list(1);
			}
			move_bar(g_cursor - g_top);
			show_box(g_cursor - g_top);
			return;
		}
		case -1:
		{
			if(g_cursor <= 0) {
				return;
			}
			g_cursor--;
			sndSePlay(SE_CURSOR);
			if(g_cursor < g_top) {
				scroll_list(-1);
			}
			move_bar(g_cursor - g_top);
			show_box(g_cursor - g_top);
			return;
		}
	}
}

// Scrolls the list by a title, for a cursor that went up (-1) or down (1)
/* @line 237 */
scroll_list(direction)
{
	new label;
	new box;
	new key[4];
	new i;
	// The title that comes in
	sprintf(key, "%d", g_cursor);
	label = create_text(g_titles[g_cursor], 20);
	SetColor(label, 0.0, 0.0, 0.0, 1.0);
	box = create_tag_image("BOX_IMG", key);
	SetPos(box, 540.0, 250.0, 0.0, 0);
	Show(box);


	switch(direction)
	{
		case 1:
		{
			SetPos(label, 222.0, 166.0 + 40.0 * (ROW_MAX - 1), 0.0, 0);
			Show(label);
			Destroy(g_labels[0]); // the first one goes
			Destroy(g_boxes[0]);
			for(i = 1; i < g_rows; i++)
			{
				SetPos(g_labels[i], 222.0, 166.0 + 40.0 * (i - 1), 0.0, 0);
				g_labels[i - 1] = g_labels[i];
				g_boxes[i - 1] = g_boxes[i];
			}
			g_labels[g_rows - 1] = label;
			g_boxes[g_rows - 1] = box;
			g_top++;
			return;
		}
		case -1:
		{

			SetPos(label, 222.0, 166.0 + 0 * 40.0, 0.0, 0);
			Show(label);
			Destroy(g_labels[g_rows - 1]); // the last one goes
			Destroy(g_boxes[g_rows - 1]);
			for(i = g_rows - 2; i >= 0; i--)
			{
				SetPos(g_labels[i], 222.0, 166.0 + 40.0 * (i + 1), 0.0, 0);
				g_labels[i + 1] = g_labels[i];
				g_boxes[i + 1] = g_boxes[i];
				next: // nobody jumps here
			}
			g_labels[0] = label;
			g_boxes[0] = box;
			g_top--;
			return;
		}
	}
}

// Plane of an IMG element
/* @line 299 */
create_image(id[])
{
	new url[64];
	get_tag_attr("IMG", id, "src", url, 64);

	new texture = load_texture(url);
	new plane = create_texture_plane(texture);
	return plane;
}

// The same for another element
/* @line 313 */
create_tag_image(tag[], id[])
{
	new url[64];
	get_tag_attr(tag, id, "src", url, 64);

	new texture = load_texture(url);
	new plane = create_texture_plane(texture);
	return plane;
}

// Plane of a text
/* @line 327 */
create_text(text[], size)
{
	imgDecStringStart(text, size, 64, 64, 0);
	if(IMG_DONE != wait_image_decode()) {
		return 0;
	}
	new texture = imgTexID();
	new plane = CreatePlane(Disp2D(0));
	Hide(plane);

	SetTexture(plane, texture, 0, -1);
	new Float:width = float(imgTexOrgWidth());
	new Float:height = float(imgTexOrgHeight());
	SetLocalScale(plane, width, height, 0.0);
	return plane;
}

// Plane of the last texture loaded, as large as the image
/* @line 349 */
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
/* @line 365 */
load_texture(url[])
{
	imgDecStart(url, 0, 0, -1, 100, 0);
	if(wait_image_decode() == IMG_DONE) {
		new texture = imgTexID();
		return texture;
	}
	return 0;
}
