// PSBB/main/interview.bnx: Small 2.1.0, sc -d1 -t0 -\ -C+ -P+ -;+ KIT=8
// An interview (interview.xml, interview2.xml): its cover, then its pages

#include <bn>
#include <float>
#include "common/bg.inc"
#include "common/pad_util.inc"

const PAGE_MAX = 20;

new g_count;
new g_banner;
new g_magazine; // where it came out
new g_chara; // who is interviewed
new g_chara_desc;
new g_intro;
new g_start; // "start" button
new g_picbox; // frame of the pictures
new g_left; // arrows
new g_right;
new g_name;
new g_texts[PAGE_MAX];
new g_pics[PAGE_MAX];
new g_page;
new g_page_text; // number of the page

/* @line 30 */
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

	set_pad_help(PAD_CIRCLE | PAD_CROSS);



	g_banner = create_image("banner");
	SetPos(g_banner, 494.0, 84.0, 0.0, 0);
	SetColor(g_banner, 2.0, 2.0, 2.0, 0.0);
	Show(g_banner);
	AnimColor(g_banner, 1.0, 1.0, 1.0, 1.0, 240.0, 0.0, ANIM_FUNC_EXPONENT);

	g_magazine = create_image("famitsu");
	SetPos(g_magazine, 238.0, 252.0, 0.0, 0);
	SetColor(g_magazine, 2.0, 2.0, 2.0, 0.0);
	Show(g_magazine);
	AnimColor(g_magazine, 1.0, 1.0, 1.0, 1.0, 240.0, 0.0, ANIM_FUNC_EXPONENT);

	g_chara = create_image("chara");
	SetPos(g_chara, 88.0, 310.0, 0.0, 0);
	SetColor(g_chara, 2.0, 2.0, 2.0, 0.0);
	Show(g_chara);
	AnimColor(g_chara, 1.0, 1.0, 1.0, 1.0, 240.0, 0.0, ANIM_FUNC_EXPONENT);

	g_chara_desc = create_image("charadesc");
	SetPos(g_chara_desc, 360.0, 354.0, 0.0, 0);
	SetColor(g_chara_desc, 2.0, 2.0, 2.0, 0.0);
	Show(g_chara_desc);
	AnimColor(g_chara_desc, 1.0, 1.0, 1.0, 1.0, 240.0, 0.0, ANIM_FUNC_EXPONENT);

	g_intro = create_image("intro");
	SetPos(g_intro, 320.0, 156.0, 0.0, 0);
	SetColor(g_intro, 2.0, 2.0, 2.0, 0.0);
	Show(g_intro);
	AnimColor(g_intro, 1.0, 1.0, 1.0, 1.0, 240.0, 0.0, ANIM_FUNC_EXPONENT);

	g_start = create_image("start");
	SetPos(g_start, 500.0, 264.0, 0.0, 0);
	SetColor(g_start, 2.0, 2.0, 2.0, 0.0);
	Show(g_start);
	AnimColor(g_start, 1.0, 1.0, 1.0, 1.0, 240.0, 0.0, ANIM_FUNC_EXPONENT);

	// How many pages
	new i;
	new key[16];
	new url[256];
	for(;;)
	{
		sprintf(key, "%d", i);
		if(get_tag_attr("TEXT_IMG", key, "src", url, 256))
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
	// The pages are on the screen
	new started;





	for(;;)
	{
		new pressed;
		PadState(_, pressed, _, _, -1);
		// In the pages
		if(started)
		{
			// Previous page
			if(pressed & PAD_L1 || pressed & PAD_LEFT) {
				if(0 != g_page)
				{
					sndSePlay(SE_CURSOR);
					// The arrow jumps
					SetScale(g_left, 1.25, 1.25, 1.25);
					SetColor(g_left, 2.0, 2.0, 2.0, 1.0);
					AnimColor(g_left, 1.0, 1.0, 1.0, 1.0, 120.0, 0.0, ANIM_FUNC_EXPONENT);
					AnimScale(g_left, 1.0, 1.0, 1.0, 120.0, 0.0, ANIM_FUNC_EXPONENT);

					new old_page = g_page;
					g_page--;
					if(g_page < 0) { g_page = g_count - 1; } // never reached
					if(0 == g_page)
					{
						AnimColor(g_left, 1.0, 1.0, 1.0, 0.0, 360.0, 0.0, ANIM_FUNC_EXPONENT); // nothing before
					}

					AnimColor(g_right, 1.0, 1.0, 1.0, 1.0, 360.0, 0.0, ANIM_FUNC_EXPONENT);

					show_page(g_page, old_page, -1);
				}
			}


			// Next page
			if(pressed & PAD_R1 || pressed & PAD_RIGHT) {
				if(g_page < g_count - 1) {
					sndSePlay(SE_CURSOR);
					// The arrow jumps
					SetScale(g_right, 1.25, 1.25, 1.25);
					SetColor(g_right, 2.0, 2.0, 2.0, 1.0);
					AnimColor(g_right, 1.0, 1.0, 1.0, 1.0, 120.0, 0.0, ANIM_FUNC_EXPONENT);
					AnimScale(g_right, 1.0, 1.0, 1.0, 120.0, 0.0, ANIM_FUNC_EXPONENT);

					new old_page = g_page;
					g_page++;
					if(g_page >= g_count) { g_page = 0; } // never reached
					if(g_page == g_count - 1)
					{
						AnimColor(g_right, 1.0, 1.0, 1.0, 0.0, 360.0, 0.0, ANIM_FUNC_EXPONENT); // nothing after
					}

					AnimColor(g_left, 1.0, 1.0, 1.0, 1.0, 360.0, 0.0, ANIM_FUNC_EXPONENT);


					show_page(g_page, old_page, 1);
				}
			}
		}


		// From the cover to the pages
		if(pressed & PAD_CIRCLE)
		{
			if(!started)
			{
				sndSePlay(SE_DECIDE);
				started = 1;
				g_page = 0;
				start_interview();
			}
		}

		// Back to the cover, or to the list
		if(pressed & PAD_CROSS)
		{
			sndSePlay(SE_CANCEL);
			if(started)
			{
				stop_interview();
				started = 0;
			}
			else
			{
				get_tag_attr("LINK", "back", "href", href, 256);
				if(strlen(href))
				{
					xmlLoadStart(href, "", "", XMLLOAD_MAIN);
					break;
				}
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

// Shows a page, text and picture, in place of old_page; direction 0: there is no old one
/* @line 217 */
show_page(page, old_page, direction)
{
	if(0 != direction) // the old page fades out
	{
		AnimColor(g_texts[old_page], 1.0, 1.0, 1.0, 0.0, 360.0, 0.0, ANIM_FUNC_EXPONENT);
		AnimColor(g_pics[old_page], 1.0, 1.0, 1.0, 0.0, 360.0, 0.0, ANIM_FUNC_EXPONENT);
		AnimColor(g_page_text, 0.0, 0.0, 0.0, 0.0, 180.0, 0.0, ANIM_FUNC_EXPONENT);
	}

	new key[8];
	sprintf(key, "%d", page);
	g_texts[page] = create_tag_image("TEXT_IMG", key); // the new one
	SetOptionI(g_texts[page], TAG("ZSRT"), ZSORT_BACKGROUND);

	g_pics[page] = create_tag_image("PIC_IMG", key);
	SetOptionI(g_pics[page], TAG("ZSRT"), ZSORT_OVERLAY);


	SetPos(g_texts[page], 424.0, 294.0, 0.0, 0);
	SetColor(g_texts[page], 1.0, 1.0, 1.0, 0.0);
	AnimColor(g_texts[page], 1.0, 1.0, 1.0, 1.0, 360.0, 0.0, ANIM_FUNC_EXPONENT);
	Show(g_texts[page]);

	SetPos(g_pics[page], 127.0, 340.0, 0.0, 0);
	SetColor(g_pics[page], 1.0, 1.0, 1.0, 0.0);
	AnimColor(g_pics[page], 1.0, 1.0, 1.0, 1.0, 360.0, 0.0, ANIM_FUNC_EXPONENT);
	Show(g_pics[page]);

	// Still on the screen
	new old_text = g_page_text;


	new text[16];
	sprintf(text, "%d/%d", page + 1, g_count); // number of the page
	g_page_text = create_text(text, 16);
	SetColor(g_page_text, 0.0, 0.0, 0.0, 0.0);
	AnimColor(g_page_text, 0.0, 0.0, 0.0, 0.75, 360.0, 0.0, ANIM_FUNC_EXPONENT);
	SetPos(g_page_text, 418.0, 378.0, 0.0, 0);
	Show(g_page_text);

	// Nothing to wait for
	if(0 == direction) {
		return;
	}
	while(ANIM_DONE != AnimGetState(g_texts[page], ANIM_TIMER)) // NOTE: bug: there is no timer: this does not wait
	{
		sleep;
	}
	// The old page
	Destroy(old_text);
	Destroy(g_texts[old_page]);
	Destroy(g_pics[old_page]);
	return;
}

// From the cover to the first page
/* @line 274 */
start_interview()
{
	Destroy(g_intro); // the cover goes
	Destroy(g_chara_desc);
	Destroy(g_start);

	g_name = create_image("name");
	SetPos(g_name, 234.0, 316.0, 0.0, 0);
	SetColor(g_name, 2.0, 2.0, 2.0, 0.0);
	Show(g_name);
	AnimColor(g_name, 1.0, 1.0, 1.0, 1.0, 100.0, 0.0, ANIM_FUNC_EXPONENT);

	// These three go up
	AnimMoveLine(g_magazine, 238.0, 100.0, 0.0, 500.0, 0.0, ANIM_FUNC_EXPONENT);
	AnimMoveLine(g_chara, 88.0, 166.0, 0.0, 500.0, 0.0, ANIM_FUNC_EXPONENT);
	AnimMoveLine(g_name, 234.0, 152.0, 0.0, 500.0, 0.0, ANIM_FUNC_EXPONENT);
	// The arrows
	g_left = create_image("left");
	SetPos(g_left, 258.0, 380.0, 0.0, 0);
	SetColor(g_left, 2.0, 2.0, 2.0, 0.0);
	Show(g_left);


	g_right = create_image("right");
	SetPos(g_right, 582.0, 380.0, 0.0, 0);
	SetColor(g_right, 2.0, 2.0, 2.0, 0.0);
	Show(g_right);
	AnimColor(g_right, 1.0, 1.0, 1.0, 1.0, 240.0, 0.0, ANIM_FUNC_EXPONENT);


	g_picbox = create_image("picbox");
	SetPos(g_picbox, 130.0, 344.0, 0.0, 0);
	SetColor(g_picbox, 2.0, 2.0, 2.0, 0.0);
	Show(g_picbox);
	AnimColor(g_picbox, 1.0, 1.0, 1.0, 1.0, 240.0, 0.0, ANIM_FUNC_EXPONENT);
	// The first page
	show_page(0, 0, 0);

	set_pad_help(PAD_CROSS | PAD_L1 | PAD_R1);


	return;
}

// Back to the cover
/* @line 318 */
stop_interview()
{
	AnimMoveLine(g_magazine, 238.0, 252.0, 0.0, 500.0, 0.0, ANIM_FUNC_EXPONENT);
	AnimMoveLine(g_chara, 88.0, 310.0, 0.0, 500.0, 0.0, ANIM_FUNC_EXPONENT);
	AnimMoveLine(g_name, 234.0, 316.0, 0.0, 500.0, 0.0, ANIM_FUNC_EXPONENT);
	AnimColor(g_name, 1.0, 1.0, 1.0, 0.0, 500.0, 0.0, ANIM_FUNC_EXPONENT);
	// The pages go
	Destroy(g_texts[g_page]);
	Destroy(g_pics[g_page]);
	Destroy(g_page_text);
	Destroy(g_left);
	Destroy(g_right);
	Destroy(g_picbox);
	// The cover again
	g_chara_desc = create_image("charadesc");
	SetPos(g_chara_desc, 360.0, 354.0, 0.0, 0);
	SetColor(g_chara_desc, 2.0, 2.0, 2.0, 0.0);
	Show(g_chara_desc);
	AnimColor(g_chara_desc, 1.0, 1.0, 1.0, 1.0, 300.0, 0.0, ANIM_FUNC_EXPONENT);

	g_intro = create_image("intro");
	SetPos(g_intro, 320.0, 156.0, 0.0, 0);
	SetColor(g_intro, 2.0, 2.0, 2.0, 0.0);
	Show(g_intro);
	AnimColor(g_intro, 1.0, 1.0, 1.0, 1.0, 300.0, 0.0, ANIM_FUNC_EXPONENT);

	g_start = create_image("start");
	SetPos(g_start, 500.0, 264.0, 0.0, 0);
	SetColor(g_start, 2.0, 2.0, 2.0, 0.0);
	Show(g_start);
	AnimColor(g_start, 1.0, 1.0, 1.0, 1.0, 300.0, 0.0, ANIM_FUNC_EXPONENT);

	Destroy(g_name);

	set_pad_help(PAD_CIRCLE | PAD_CROSS);

	return;
}

// Plane of an IMG element
/* @line 361 */
create_image(id[])
{
	new url[64];
	get_tag_attr("IMG", id, "src", url, 64);

	new texture = load_texture(url);
	new plane = create_texture_plane(texture);
	return plane;
}

// The same for another element
/* @line 375 */
create_tag_image(tag[], id[])
{
	new url[64];
	get_tag_attr(tag, id, "src", url, 64);

	new texture = load_texture(url);
	new plane = create_texture_plane(texture);
	return plane;
}

// Plane of a text
/* @line 389 */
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
/* @line 411 */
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
/* @line 427 */
load_texture(url[])
{
	imgDecStart(url, 0, 0, -1, 100, 0);
	if(wait_image_decode() == IMG_DONE) {
		new texture = imgTexID();
		return texture;
	}
	return 0;
}
