// PSBB/main/slideshow-full.bnx: Small 2.1.0, sc -d1 -t0 -\ -C+ -P+ -;+ KIT=8
// The slides of FIFA (fifa-slide2.xml) on the whole screen: two halves each, with a background

#include <bn>
#include "common/bg.inc"
#include "common/pad_util.inc"
#include "image.inc"

const SLIDE_MAX = 16;

new g_count;
new g_bg_url[128]; // background on the screen
new g_slides[SLIDE_MAX][2]; // upper and lower half
new g_banner;
new g_left; // arrows
new g_right;
new g_page_shadow; // number of the page
new g_page_text;

/* @line 24 */
main()
{
	new i;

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

	// Waits for the next page
	set_pad_help(0);
	wait_xml_load();
	return;
}

// Shows a slide in place of old_page; direction: 1 comes from the right, -1 from the left, 0 without the old one
/* @line 166 */
show_slide(page, old_page, direction)
{
	update_bg(page);
	// Width of the screen
	new Float:distance;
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
		AnimColor(g_slides[old_page][0], 1.0, 1.0, 1.0, 0.0, 180.0, 0.0, ANIM_FUNC_EXPONENT);
		AnimMoveLine(g_slides[old_page][0], 320.0 + distance, 240.0 - 90, 0.0, 200.0, 0.0, ANIM_FUNC_EXPONENT);
		AnimColor(g_slides[old_page][1], 1.0, 1.0, 1.0, 0.0, 180.0, 0.0, ANIM_FUNC_EXPONENT);
		AnimMoveLine(g_slides[old_page][1], 320.0 + distance, 240.0 + 90, 0.0, 200.0, 0.0, ANIM_FUNC_EXPONENT);

		AnimColor(g_page_shadow, 1.0, 1.0, 1.0, 0.0, 180.0, 0.0, ANIM_FUNC_EXPONENT);
		AnimColor(g_page_text, 1.0, 1.0, 1.0, 0.0, 180.0, 0.0, ANIM_FUNC_EXPONENT);
	}

	new key[8];
	sprintf(key, "%d", page);

	g_slides[page][0] = create_half("SLIDE_IMG", key, "-1.png");
	g_slides[page][1] = create_half("SLIDE_IMG", key, "-2.png");

	SetOptionI(g_slides[page][0], TAG("ZSRT"), ZSORT_BACKGROUND);
	SetOptionI(g_slides[page][1], TAG("ZSRT"), ZSORT_BACKGROUND);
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
	SetPos(g_page_shadow, 402.0, 436.0, 0.0, 0);
	SetPos(g_page_text, 400.0, 434.0, 0.0, 0);
	Show(g_page_shadow);
	Show(g_page_text);

	// The first one fades in
	if(0 == direction)
	{
		SetPos(g_slides[page][0], 320.0, 240.0 - 90, 0.0, 0);
		SetPos(g_slides[page][1], 320.0, 240.0 + 90, 0.0, 0);

		SetColor(g_slides[page][0], 1.0, 1.0, 1.0, 0.0);
		SetColor(g_slides[page][1], 1.0, 1.0, 1.0, 0.0);

		AnimColor(g_slides[page][0], 1.0, 1.0, 1.0, 1.0, 360.0, 0.0, ANIM_FUNC_EXPONENT);
		AnimColor(g_slides[page][1], 1.0, 1.0, 1.0, 1.0, 360.0, 0.0, ANIM_FUNC_EXPONENT);

		Show(g_slides[page][0]);
		Show(g_slides[page][1]);
		return;
	}
	// The new one comes in
	SetPos(g_slides[page][0], 320.0 - distance, 240.0 - 90, 0.0, 0);
	SetPos(g_slides[page][1], 320.0 - distance, 240.0 + 90, 0.0, 0);

	SetColor(g_slides[page][0], 1.0, 1.0, 1.0, 0.0);
	SetColor(g_slides[page][1], 1.0, 1.0, 1.0, 0.0);

	AnimColor(g_slides[page][0], 1.0, 1.0, 1.0, 1.0, 240.0, 0.0, ANIM_FUNC_EXPONENT);
	AnimColor(g_slides[page][1], 1.0, 1.0, 1.0, 1.0, 240.0, 0.0, ANIM_FUNC_EXPONENT);

	AnimMoveLine(g_slides[page][0], 320.0, 240.0 - 90, 0.0, 200.0, 0.0, ANIM_FUNC_EXPONENT);
	AnimMoveLine(g_slides[page][1], 320.0, 240.0 + 90, 0.0, 200.0, 0.0, ANIM_FUNC_EXPONENT);

	Show(g_slides[page][0]);
	Show(g_slides[page][1]);
	// NOTE: bug: there is no timer: this does not wait
	while(ANIM_DONE != AnimGetState(g_slides[page][0], ANIM_TIMER))
	{
		sleep;
	}
	// The old one
	Destroy(g_slides[old_page][0]);
	Destroy(g_slides[old_page][1]);

	Destroy(old_shadow);
	Destroy(old_text);

	return;
}

// Background of a slide (BG_IMG), when it changes
/* @line 283 */
update_bg(page)
{
	new url[128] = {0};
	new key[8];

	sprintf(key, "%d", page);
	get_tag_attr("BG_IMG", key, "src", url, 128);
	// Not the one on the screen
	if(strcmp(url, g_bg_url))
	{
		copy_string(g_bg_url, url, 128);

		if(strlen(url))
		{
			send_bg_message_str(TAG("BGIM"), url);
		}
	}
}

// Half of a slide: the suffix goes after the name of its image
/* @line 308 */
create_half(tag[], id[], suffix[])
{
	new url[128];
	get_tag_attr(tag, id, "src", url, 128);

	append_string(url, suffix, 128);

	new texture = load_texture(url);
	new plane = create_texture_plane(texture);
	return plane;
}
