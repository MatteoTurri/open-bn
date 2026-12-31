// PSBB/main/catalogpage.bnx: Small 2.1.0, sc -d1 -t0 -\ -C+ -P+ -;+ KIT=8
// The page of a game in the catalog (catalog_bo3.xml, ...): the cover and the pages of its text

#include <bn>
#include <float>
#include "common/bg.inc"
#include "common/pad_util.inc"

const DESC_MAX = 10;

new g_count;
new g_banner;
new g_box; // cover
new g_descs[DESC_MAX]; // pages of the text
new g_button; // to the screenshots
new g_left; // arrows
new g_right;
new g_online; // "online" mark, on the first page
new g_has_next;

/* @line 20 */
main()
{
	new href[256] = {0};
	// Background
	new bg_url[256] = {0};
	get_tag_attr("IMG", "bg", "src", bg_url, 256);
	if(strlen(bg_url))
	{
		send_bg_message_str(TAG("BGIM"), bg_url);
	}


	g_banner = create_image("banner");
	SetPos(g_banner, 510.0, 100.0, 0.0, 0);
	SetColor(g_banner, 1.0, 1.0, 1.0, 0.0);
	Show(g_banner);
	AnimColor(g_banner, 1.0, 1.0, 1.0, 1.0, 240.0, 0.0, ANIM_FUNC_EXPONENT);

	g_box = create_image("box");
	SetPos(g_box, 96.0, 240.0, 0.0, 0);
	SetColor(g_box, 1.0, 1.0, 1.0, 0.0);
	Show(g_box);
	AnimColor(g_box, 1.0, 1.0, 1.0, 1.0, 240.0, 0.0, ANIM_FUNC_EXPONENT);

	g_button = create_image("button");
	// The page has screenshots
	if(get_tag_attr("LINK", "next", "href", href, 256)) {
		g_has_next = 1;
	}
	if(g_has_next)
		set_pad_help(PAD_CIRCLE | PAD_CROSS | PAD_L1 | PAD_R1);
	else
		set_pad_help(PAD_CROSS | PAD_L1 | PAD_R1);
	// White panel behind the text
	new panel = CreatePlane(Disp2D(0));
	Hide(panel);
	SetPos(panel, 390.0, 264.0, 0.0, 0);
	SetOptionI(panel, TAG("ZSRT"), ZSORT_BACKGROUND);
	SetScale(panel, 440.0, 256.0, 0.0);
	SetColor(panel, 1.0, 1.0, 1.0, 0.0);
	AnimColor(panel, 1.0, 1.0, 1.0, 0.75, 240.0, 0.0, ANIM_FUNC_EXPONENT);
	Show(panel);
	// The arrows of the text
	g_left = create_image("left");
	g_right = create_image("right");
	g_online = create_image("onlinebanner");

	SetPos(g_button, 96.0, 356.0, 0.0, 0);
	SetColor(g_button, 1.0, 1.0, 1.0, 0.0);
	AnimColor(g_button, 1.0, 1.0, 1.0, 1.0, 240.0, 0.0, ANIM_FUNC_EXPONENT);
	Show(g_button);

	SetPos(g_left, 190.0, 262.0, 0.0, 0);
	SetColor(g_left, 1.0, 1.0, 1.0, 0.0);
	AnimColor(g_left, 1.0, 1.0, 1.0, 0.0, 240.0, 0.0, ANIM_FUNC_EXPONENT);
	Show(g_left);

	SetPos(g_right, 586.0, 262.0, 0.0, 0);
	SetColor(g_right, 1.0, 1.0, 1.0, 0.0);
	AnimColor(g_right, 1.0, 1.0, 1.0, 1.0, 240.0, 0.0, ANIM_FUNC_EXPONENT);
	Show(g_right);

	SetPos(g_online, 550.0, 162.0, 0.0, 0);
	SetColor(g_online, 1.0, 1.0, 1.0, 0.0);
	AnimColor(g_online, 1.0, 1.0, 1.0, 1.0, 240.0, 0.0, ANIM_FUNC_EXPONENT);
	SetOptionI(g_online, TAG("ZSRT"), ZSORT_OVERLAY);
	Show(g_online);





	// How many pages
	new i;
	new key[16];
	new url[256];
	for(;;)
	{
		sprintf(key, "%d", i);
		if(get_tag_attr("DESC_IMG", key, "src", url, 256))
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
	printf("NUM_SLIDES=%d\n", i);

	// The first one
	new page;
	show_desc(page, page, 0);




	for(;;)
	{
		new pressed;
		PadState(_, pressed, _, _, -1);

		// Previous page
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

				show_desc(page, old_page, -1);
			}
		}

		// Next page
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


				show_desc(page, old_page, 1);
			}
		}









		// The screenshots
		if(g_has_next && pressed & PAD_CIRCLE)
		{
			sndSePlay(SE_CANCEL); // NOTE: bug: the sound of cross
			get_tag_attr("LINK", "next", "href", href, 256);
			if(strlen(href))
			{
				xmlLoadStart(href, _, _, XMLLOAD_MAIN);
				break;
			}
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

// Shows a page of the text in place of old_page; direction 0: there is no old one
/* @line 224 */
show_desc(page, old_page, direction)
{
	if(0 != direction) // the old page fades out
	{
		AnimColor(g_descs[old_page], 1.0, 1.0, 1.0, 0.0, 360.0, 0.0, ANIM_FUNC_EXPONENT);
	}
	// The mark is on the first page only
	if(0 != page)
	{
		AnimColor(g_online, 1.0, 1.0, 1.0, 0.0, 360.0, 0.0, ANIM_FUNC_EXPONENT);
	}
	else
	{
		AnimColor(g_online, 1.0, 1.0, 1.0, 1.0, 360.0, 0.0, ANIM_FUNC_EXPONENT);
	}

	new key[8];
	sprintf(key, "%d", page);
	g_descs[page] = create_tag_image("DESC_IMG", key);
	SetOptionI(g_descs[page], TAG("ZSRT"), ZSORT_OVERLAY);

	// Nothing to wait for
	if(0 == direction)
	{
		SetPos(g_descs[page], 390.0, 264.0, 0.0, 0);
		SetColor(g_descs[page], 1.0, 1.0, 1.0, 0.0);
		AnimColor(g_descs[page], 1.0, 1.0, 1.0, 1.0, 360.0, 0.0, ANIM_FUNC_EXPONENT);
		Show(g_descs[page]);
		return;
	}

	SetPos(g_descs[page], 390.0, 264.0, 0.0, 0);
	SetColor(g_descs[page], 1.0, 1.0, 1.0, 0.0);
	AnimColor(g_descs[page], 1.0, 1.0, 1.0, 1.0, 360.0, 0.0, ANIM_FUNC_EXPONENT);
	Show(g_descs[page]);
	// NOTE: bug: there is no timer: this does not wait
	while(ANIM_DONE != AnimGetState(g_descs[page], ANIM_TIMER))
	{
		sleep;
	}

	Destroy(g_descs[old_page]);
	return;
}

// Plane of an IMG element
/* @line 276 */
create_image(id[])
{
	new url[64];
	get_tag_attr("IMG", id, "src", url, 64);

	new texture = load_texture(url);
	new plane = create_texture_plane(texture);
	return plane;
}

// The same for another element
/* @line 290 */
create_tag_image(tag[], id[])
{
	new url[64];
	get_tag_attr(tag, id, "src", url, 64);

	new texture = load_texture(url);
	new plane = create_texture_plane(texture);
	return plane;
}

// Plane of the last texture loaded, as large as the image
/* @line 306 */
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
/* @line 322 */
load_texture(url[])
{
	imgDecStart(url, 0, 0, -1, 100, 0);
	if(wait_image_decode() == IMG_DONE) {
		new texture = imgTexID();
		return texture;
	}
	return 0;
}
