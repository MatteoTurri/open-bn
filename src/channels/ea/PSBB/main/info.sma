// PSBB/main/info.bnx: Small 2.1.0, sc -d1 -t0 -\ -C+ -P+ -;+ KIT=8
// The notices of the channel (info.xml): a list, and the text of the one that is opened

#include <bn>
#include "common/bg.inc"
#include "common/pad_util.inc"

const TITLE_MAX = 16;

new g_count;
new g_titles[TITLE_MAX * 2]; // shadow and text of each one
new g_banner;
new g_box1; // frame of the list
new g_box2; // not shown
new g_bar; // over the selected title
new g_desc; // text of the open notice
new g_desc_texture;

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

	// The frame opens
	g_box1 = create_image("box1");
	SetOptionI(g_box1, TAG("ZSRT"), ZSORT_BACKGROUND);
	SetPos(g_box1, 320.0, 260.0, 0.0, 0);
	SetColor(g_box1, 1.0, 1.0, 1.0, 0.0);
	AnimColor(g_box1, 1.0, 1.0, 1.0, 1.0, 240.0, 0.0, ANIM_FUNC_EXPONENT);
	SetScale(g_box1, 0.0, 0.0, 0.0);
	AnimScale(g_box1, 1.0, 1.0, 1.0, 240.0, 0.0, ANIM_FUNC_EXPONENT);
	Show(g_box1);

	g_box2 = create_image("box2");
	SetOptionI(g_box2, TAG("ZSRT"), ZSORT_BACKGROUND);

	g_bar = create_image("cursor");
	SetPos(g_bar, 320.0, 152.0, 0.0, 0);

	// The titles, each with its shadow
	i = 0;
	for(;;)
	{
		sprintf(key, "%d", i);
		if(get_tag_attr("TITLE", key, "text", title, 256))
		{
			if(0 == strlen(title)) {
				break;
			}
			g_titles[i * 2] = create_text(title, 20);
			g_titles[i * 2 + 1] = create_text(title, 20);
			SetPos(g_titles[i * 2], 322.0, 154.0 + 32.0 * i, 0.0, 0);
			SetPos(g_titles[i * 2 + 1], 320.0, 152.0 + 32.0 * i, 0.0, 0);
			SetColor(g_titles[i * 2], 0.0, 0.0, 0.0, 0.0);
			SetColor(g_titles[i * 2 + 1], 1.5, 1.5, 1.5, 0.0);
			i++;
		}
		else
		{
			break;
		}
	}
	g_count = i;

	// The list appears
	new cursor;

	SetColor(g_box2, 1.0, 1.0, 1.0, 0.0);
	SetColor(g_bar, 1.0, 1.0, 1.0, 0.0);

	move_bar(cursor);

	Show(g_bar);

	AnimColor(g_bar, 1.0, 1.0, 1.0, 1.0, 240.0, 0.0, ANIM_FUNC_EXPONENT);

	for(i = 0; i < g_count; i++)
	{
		Show(g_titles[i * 2]);
		Show(g_titles[i * 2 + 1]);
		AnimColor(g_titles[i * 2], 0.0, 0.0, 0.0, 0.5, 240.0, 0.0, ANIM_FUNC_EXPONENT);
		AnimColor(g_titles[i * 2 + 1], 1.5, 1.5, 1.5, 1.0, 240.0, 0.0, ANIM_FUNC_EXPONENT);
	}

	// A notice covers the list
	new is_open;


	for(;;)
	{
		new pressed;
		PadState(_, pressed, _, _, -1);

		// In the list
		if(!is_open)
		{

			if(pressed & PAD_CIRCLE) {
				sndSePlay(SE_DECIDE);
				is_open = 1;
				open_desc(cursor);
			}

			// The cursor goes round
			if(pressed & PAD_UP) {
				cursor--;
				sndSePlay(SE_CURSOR);
				if(cursor < 0) { cursor = g_count - 1; }
				move_bar(cursor);
			}

			if(pressed & PAD_DOWN) {
				cursor++;
				if(cursor >= g_count) { cursor = 0; }
				sndSePlay(SE_CURSOR);
				move_bar(cursor);
			}

			// Back
			if(pressed & PAD_CROSS)
			{
				sndSePlay(SE_CANCEL);
				get_tag_attr("LINK", "back", "href", href, 256);
				if(strlen(href))
				{
					xmlLoadStart(href, "", "", XMLLOAD_MAIN);
					break;
				}
			}
		}

		// Closes the notice
		if(pressed & PAD_CROSS)
		{
			sndSePlay(SE_CANCEL);
			close_desc();
			is_open = 0;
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
/* @line 181 */
move_bar(row)
{
	AnimMoveLine(g_bar, 320.0, 152.0 + 32.0 * row, 0.0, 120.0, 0.0, ANIM_FUNC_EXPONENT);
	SetColor(g_bar, 2.0, 2.0, 2.0, 1.0);
	AnimColor(g_bar, 1.2, 1.2, 1.2, 1.0, 120.0, 0.0, ANIM_FUNC_LINEAR);
}

// Opens a notice over the list
/* @line 190 */
open_desc(id)
{
	new key[8];
	new url[64];
	sprintf(key, "%d", id);

	get_tag_attr("DESC_IMG", key, "src", url, 64);

	g_desc_texture = load_texture(url);
	g_desc = create_texture_plane(g_desc_texture);
	SetPos(g_desc, 320.0, 240.0, 0.0, 0);
	SetColor(g_desc, 1.0, 1.0, 1.0, 0.0);
	SetScale(g_desc, 0.0, 0.0, 0.0);
	Show(g_desc);

	// The list fades out
	for(new i; i < g_count; i++)
	{
		AnimColor(g_titles[i * 2], 0.0, 0.0, 0.0, 0.0, 300.0, 0.0, ANIM_FUNC_EXPONENT);
		AnimColor(g_titles[i * 2 + 1], 1.5, 1.5, 1.5, 0.0, 300.0, 0.0, ANIM_FUNC_EXPONENT);
	}
	AnimColor(g_bar, 1.2, 1.2, 1.2, 0.0, 300.0, 0.0, ANIM_FUNC_LINEAR);
	AnimColor(g_box1, 1.0, 1.0, 1.0, 0.0, 300.0, 0.0, ANIM_FUNC_LINEAR);
	AnimColor(g_banner, 1.0, 1.0, 1.0, 0.0, 300.0, 0.0, ANIM_FUNC_LINEAR);
	// The notice opens
	AnimScale(g_desc, 1.0, 1.0, 1.0, 300.0, 0.0, ANIM_FUNC_EXPONENT);
	AnimColor(g_desc, 1.0, 1.0, 1.0, 1.0, 300.0, 0.0, ANIM_FUNC_EXPONENT);

	return;
}

// Closes it
/* @line 222 */
close_desc()
{
	Destroy(g_desc);
	imgReleaseTex(g_desc_texture);


	new unused;

	// The list comes back
	for(new i; i < g_count; i++)
	{
		AnimColor(g_titles[i * 2], 0.0, 0.0, 0.0, 0.5, 300.0, 0.0, ANIM_FUNC_EXPONENT);
		AnimColor(g_titles[i * 2 + 1], 1.5, 1.5, 1.5, 1.0, 300.0, 0.0, ANIM_FUNC_EXPONENT);
	}

	AnimColor(g_bar, 1.2, 1.2, 1.2, 1.0, 300.0, 0.0, ANIM_FUNC_LINEAR);
	AnimColor(g_box1, 1.0, 1.0, 1.0, 1.0, 300.0, 0.0, ANIM_FUNC_LINEAR);
	AnimColor(g_banner, 1.0, 1.0, 1.0, 1.0, 300.0, 0.0, ANIM_FUNC_LINEAR);
}

// Plane of an IMG element
/* @line 252 */
create_image(id[])
{
	new url[64];
	get_tag_attr("IMG", id, "src", url, 64);

	new texture = load_texture(url);
	new plane = create_texture_plane(texture);
	return plane;
}

// Plane of a text
/* @line 280 */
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
/* @line 302 */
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
/* @line 318 */
load_texture(url[])
{
	imgDecStart(url, 0, 0, -1, 100, 0);
	if(wait_image_decode() == IMG_DONE) {
		new texture = imgTexID();
		return texture;
	}
	return 0;
}
