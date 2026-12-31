// PSBB/main/interview-sub.bnx: Small 2.1.0, sc -d1 -t0 -\ -C+ -P+ -;+ KIT=8
// An interview without a cover (burnout3.xml)

#include <bn>
#include <float>
#include "common/bg.inc"
#include "common/pad_util.inc"
#include "image.inc"

const PAGE_MAX = 20;

new g_count;
new g_banner;
new g_logo;
new g_chara; // who is interviewed
new g_picbox; // frame of the pictures
new g_left; // arrows
new g_right;
new g_texts[PAGE_MAX];
new g_pics[PAGE_MAX];
new g_page;
new g_page_text; // number of the page

/* @line 27 */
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
	SetPos(g_banner, 316.0, 116.0, 0.0, 0);
	SetColor(g_banner, 2.0, 2.0, 2.0, 0.0);
	Show(g_banner);
	AnimColor(g_banner, 1.0, 1.0, 1.0, 1.0, 240.0, 0.0, ANIM_FUNC_EXPONENT);

	g_logo = create_image("logo");
	SetPos(g_logo, 558.0, 100.0, 0.0, 0);
	SetColor(g_logo, 2.0, 2.0, 2.0, 0.0);
	Show(g_logo);
	AnimColor(g_logo, 1.0, 1.0, 1.0, 1.0, 240.0, 0.0, ANIM_FUNC_EXPONENT);

	g_chara = create_image("chara");
	SetPos(g_chara, 96.0, 310.0, 0.0, 0);
	SetColor(g_chara, 2.0, 2.0, 2.0, 0.0);
	Show(g_chara);
	AnimColor(g_chara, 1.0, 1.0, 1.0, 1.0, 240.0, 0.0, ANIM_FUNC_EXPONENT);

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

	g_page = 0;
	start_interview(); // at once: there is no cover



	for(;;)
	{
		new pressed;
		PadState(_, pressed, _, _, -1);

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

		// Back
		if(pressed & PAD_CROSS)
		{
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
/* @line 167 */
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

// Shows the first page
/* @line 224 */
start_interview()
{
	AnimMoveLine(g_chara, 108.0, 166.0, 0.0, 500.0, 0.0, ANIM_FUNC_EXPONENT);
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
