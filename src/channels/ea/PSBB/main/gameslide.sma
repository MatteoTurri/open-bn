// PSBB/main/gameslide.bnx: Small 2.1.0, sc -d1 -t0 -\ -C+ -P+ -;+ KIT=8
// The slides of Burnout 3 (burnout1.xml, burnout2.xml): a picture, its title and its text

#include <bn>
#include "common/bg.inc"
#include "common/pad_util.inc"

const SLIDE_MAX = 10;

new g_count;
new g_slides[SLIDE_MAX];
new g_descs[SLIDE_MAX]; // titles
new g_boxes[SLIDE_MAX]; // texts
new g_banner;
new g_left; // arrows
new g_right;
new g_page_shadow; // number of the page
new g_page_text;

/* @line 24 */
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

	set_pad_help(PAD_CROSS | PAD_L1 | PAD_R1);



	// How many slides
	i = 0;
	new key[16];
	new url[256];
	for(;;)
	{
		sprintf(key, "%d", i);
		if(get_tag_attr("SLIDE_IMG", key, "src", url, 256))
		{
			if(0 == strlen(url))
				break;
			i++;
		}
		else
		{
			break;
		}
	}
	g_count = i;



	g_banner = create_image("banner");
	g_left = create_image("left");
	g_right = create_image("right");

	SetPos(g_banner, 500.0, 100.0, 0.0, 0);
	SetPos(g_right, 600.0, 240.0, 0.0, 0);
	SetPos(g_left, 40.0, 240.0, 0.0, 0);



	new page;

	SetColor(g_banner, 1.0, 1.0, 1.0, 0.0);
	SetColor(g_right, 1.0, 1.0, 1.0, 0.0);
	SetColor(g_left, 1.0, 1.0, 1.0, 0.0);
	// The first one
	show_slide(page, page, 0);

	Show(g_banner);
	Show(g_left);
	Show(g_right);

	AnimColor(g_banner, 1.0, 1.0, 1.0, 1.0, 240.0, 0.0, ANIM_FUNC_EXPONENT);
	AnimColor(g_right, 1.0, 1.0, 1.0, 1.0, 240.0, 0.0, ANIM_FUNC_EXPONENT);


	new href[256] = {0};

	// Another background for the slides
	get_tag_attr("IMG", "bg2", "src", bg_url, 256);
	if(strlen(bg_url))
	{
		send_bg_message_str(TAG("BGIM"), bg_url);
	}



	for(;;)
	{
		new pressed;
		PadState(_, pressed, _, _, -1);


		// Previous slide
		if(pressed & PAD_L1 || pressed & PAD_LEFT) {
			if(0 != page)
			{
				sndSePlay(SE_CURSOR);
				// The arrow jumps
				SetScale(g_left, 1.25, 1.25, 1.25);
				SetColor(g_left, 2.0, 2.0, 2.0, 1.0);
				AnimColor(g_left, 1.0, 1.0, 1.0, 1.0, 120.0, 0.0, ANIM_FUNC_EXPONENT);
				AnimScale(g_left, 1.0, 1.0, 1.0, 120.0, 0.0, ANIM_FUNC_EXPONENT);

				new old_page = page;
				page--;
				if(page < 0) { page = g_count - 1; } // never reached
				if(0 == page)
				{
					AnimColor(g_left, 1.0, 1.0, 1.0, 0.0, 360.0, 0.0, ANIM_FUNC_EXPONENT); // nothing before
				}

				AnimColor(g_right, 1.0, 1.0, 1.0, 1.0, 360.0, 0.0, ANIM_FUNC_EXPONENT);

				show_slide(page, old_page, -1);
			}
		}


		// Next slide
		if(pressed & PAD_R1 || pressed & PAD_RIGHT) {
			if(page < g_count - 1) {
				sndSePlay(SE_CURSOR);
				// The arrow jumps
				SetScale(g_right, 1.25, 1.25, 1.25);
				SetColor(g_right, 2.0, 2.0, 2.0, 1.0);
				AnimColor(g_right, 1.0, 1.0, 1.0, 1.0, 120.0, 0.0, ANIM_FUNC_EXPONENT);
				AnimScale(g_right, 1.0, 1.0, 1.0, 120.0, 0.0, ANIM_FUNC_EXPONENT);

				new old_page = page;
				page++;
				if(page >= g_count) { page = 0; } // never reached
				if(page == g_count - 1)
				{
					AnimColor(g_right, 1.0, 1.0, 1.0, 0.0, 360.0, 0.0, ANIM_FUNC_EXPONENT); // nothing after
				}

				AnimColor(g_left, 1.0, 1.0, 1.0, 1.0, 360.0, 0.0, ANIM_FUNC_EXPONENT);


				show_slide(page, old_page, 1);
			}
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
		// Music on or off
		if(pressed & PAD_SQUARE)
		{
			printf("Sending message BGM0\n");
			send_bg_message(TAG("BGM0"), 0, 0, 0, 0);
		}

		sleep;
	}
	// Back to the first background
	get_tag_attr("IMG", "bg", "src", bg_url, 256);
	if(strlen(bg_url))
	{
		send_bg_message_str(TAG("BGIM"), bg_url);
	}

	// Waits for the next page
	set_pad_help(0);
	wait_xml_load();
	return;
}

// Shows a slide in place of old_page; direction: 1 comes from the right, -1 from the left, 0 without the old one
/* @line 192 */
show_slide(page, old_page, direction)
{
	new Float:distance; // width of the screen
	if(direction == -1)
	{
		distance = 640.0;
	}
	if(direction == 1)
	{
		distance = -640.0;
	}
	// The old one goes out
	if(0 != direction)
	{
		AnimColor(g_slides[old_page], 1.0, 1.0, 1.0, 0.0, 180.0, 0.0, ANIM_FUNC_EXPONENT);
		AnimColor(g_boxes[old_page], 1.0, 1.0, 1.0, 0.0, 180.0, 0.0, ANIM_FUNC_EXPONENT);
		AnimColor(g_descs[old_page], 1.0, 1.0, 1.0, 0.0, 180.0, 0.0, ANIM_FUNC_EXPONENT);
		AnimMoveLine(g_slides[old_page], 208.0 + distance, 268.0, 0.0, 200.0, 0.0, ANIM_FUNC_EXPONENT);
		AnimMoveLine(g_descs[old_page], 175.0 + distance, 120.0, 0.0, 280.0, 0.0, ANIM_FUNC_EXPONENT);
		AnimMoveLine(g_boxes[old_page], 454.0 + distance, 268.0, 0.0, 360.0, 0.0, ANIM_FUNC_EXPONENT);
		AnimColor(g_page_shadow, 1.0, 1.0, 1.0, 0.0, 180.0, 0.0, ANIM_FUNC_EXPONENT);
		AnimColor(g_page_text, 1.0, 1.0, 1.0, 0.0, 180.0, 0.0, ANIM_FUNC_EXPONENT);
	}

	new key[8];
	sprintf(key, "%d", page);
	g_slides[page] = create_tag_image("SLIDE_IMG", key);
	g_descs[page] = create_tag_image("DESC_IMG", key);
	g_boxes[page] = create_tag_image("BOX_IMG", key);
	// Still on the screen
	new old_shadow = g_page_shadow;
	new old_text = g_page_text;


	new text[16];
	sprintf(text, "%d/%d", page + 1, g_count); // number of the page
	g_page_shadow = create_text(text, 20);
	g_page_text = create_text(text, 20);
	SetColor(g_page_shadow, 0.0, 0.0, 0.0, 0.0);
	SetColor(g_page_text, 1.0, 1.0, 1.0, 0.0);
	AnimColor(g_page_shadow, 0.0, 0.0, 0.0, 0.75, 360.0, 0.0, ANIM_FUNC_EXPONENT);
	AnimColor(g_page_text, 1.0, 1.0, 1.0, 1.0, 360.0, 0.0, ANIM_FUNC_EXPONENT);
	SetPos(g_page_shadow, 210.0, 390.0, 0.0, 0);
	SetPos(g_page_text, 208.0, 388.0, 0.0, 0);
	Show(g_page_shadow);
	Show(g_page_text);


	// The first one fades in
	if(0 == direction)
	{
		SetPos(g_slides[page], 208.0, 268.0, 0.0, 0);
		SetPos(g_boxes[page], 454.0, 268.0, 0.0, 0);
		SetPos(g_descs[page], 175.0, 120.0, 0.0, 0);
		SetColor(g_slides[page], 1.0, 1.0, 1.0, 0.0);
		SetColor(g_boxes[page], 1.0, 1.0, 1.0, 0.0);
		SetColor(g_descs[page], 1.0, 1.0, 1.0, 0.0);
		AnimColor(g_slides[page], 1.0, 1.0, 1.0, 1.0, 360.0, 0.0, ANIM_FUNC_EXPONENT);
		AnimColor(g_boxes[page], 1.0, 1.0, 1.0, 1.0, 360.0, 0.0, ANIM_FUNC_EXPONENT);
		AnimColor(g_descs[page], 1.0, 1.0, 1.0, 1.0, 360.0, 0.0, ANIM_FUNC_EXPONENT);
		Show(g_slides[page]);
		Show(g_boxes[page]);
		Show(g_descs[page]);
		return;
	}

	// The new one comes in
	SetPos(g_slides[page], 208.0 - distance, 268.0, 0.0, 0);
	SetPos(g_boxes[page], 454.0 - distance, 268.0, 0.0, 0);
	SetPos(g_descs[page], 175.0 - distance, 120.0, 0.0, 0);
	SetColor(g_slides[page], 1.0, 1.0, 1.0, 0.0);
	SetColor(g_boxes[page], 1.0, 1.0, 1.0, 0.0);
	SetColor(g_descs[page], 1.0, 1.0, 1.0, 0.0);
	AnimColor(g_slides[page], 1.0, 1.0, 1.0, 1.0, 240.0, 0.0, ANIM_FUNC_EXPONENT);
	AnimColor(g_boxes[page], 1.0, 1.0, 1.0, 1.0, 240.0, 0.0, ANIM_FUNC_EXPONENT);
	AnimColor(g_descs[page], 1.0, 1.0, 1.0, 1.0, 240.0, 0.0, ANIM_FUNC_EXPONENT);
	AnimMoveLine(g_slides[page], 208.0, 268.0, 0.0, 200.0, 0.0, ANIM_FUNC_EXPONENT);
	AnimMoveLine(g_descs[page], 175.0, 120.0, 0.0, 280.0, 0.0, ANIM_FUNC_EXPONENT);
	AnimMoveLine(g_boxes[page], 454.0, 268.0, 0.0, 360.0, 0.0, ANIM_FUNC_EXPONENT);
	Show(g_slides[page]);
	Show(g_boxes[page]);
	Show(g_descs[page]);
	// NOTE: bug: there is no timer: this does not wait
	while(ANIM_DONE != AnimGetState(g_slides[page], ANIM_TIMER))
	{
		sleep;
	}
	// The old one
	Destroy(g_slides[old_page]);
	Destroy(g_boxes[old_page]);
	Destroy(g_descs[old_page]);
	Destroy(old_shadow);
	Destroy(old_text);



	return;
}

// Plane of a text
/* @line 295 */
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

// Plane of an IMG element
/* @line 316 */
create_image(id[])
{
	new url[64];
	get_tag_attr("IMG", id, "src", url, 64);

	new texture = load_texture(url);
	new plane = create_texture_plane(texture);
	return plane;
}

// The same for another element
/* @line 330 */
create_tag_image(tag[], id[])
{
	new url[64];
	get_tag_attr(tag, id, "src", url, 64);

	new texture = load_texture(url);
	new plane = create_texture_plane(texture);
	return plane;
}

// Plane of the last texture loaded, as large as the image
/* @line 345 */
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
/* @line 361 */
load_texture(url[])
{
	imgDecStart(url, 0, 0, -1, 100, 0);
	if(wait_image_decode() == IMG_DONE) {
		new texture = imgTexID();
		return texture;
	}
	return 0;
}
