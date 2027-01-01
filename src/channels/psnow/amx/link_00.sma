// amx/link_00.bnx: Small 1.8.4, sc -d1 -t0 -\ -C+ -P+ -;+ KIT=5
// The pictures of a title: cards in a row, with a text on the first one

#include <bn>
/* @files 1 */
#include "image.inc"
#include "camera.inc"
/* @files 1 */
#include "background.inc"

const CARD_MAX = 6;
const LINE_MAX = 8; // of the text of a card

new g_cards[CARD_MAX];
new Float:g_card_pos[CARD_MAX][3] = { // from the first one to the farthest
	{0.0, 0.0, 0.0},
	{-240.0, -100.0, -420.0},
	{-490.0, -210.0, -840.0},
	{-740.0, -320.0, -1260.0},
	{-990.0, -440.0, -1680.0},
	{-1240.0, -580.0, -2100.0}
};
new Float:g_card_colors[CARD_MAX][4] = {
	{1.0, 1.0, 1.0, 1.0},
	{0.7, 0.7, 0.7, 1.0},
	{0.5, 0.6, 0.5, 0.9},
	{0.4, 0.4, 0.4, 0.7},
	{0.3, 0.3, 0.3, 0.4},
	{0.1, 0.1, 0.1, 0.1}
};
new g_image_state[CARD_MAX]; // 0: loading, 1: ready, 2: failed
new g_open_time = 100; // for each card, in ms
new g_card_place[CARD_MAX]; // 0 for the card in front
new Float:g_text_color[4] = {0.0, 0.0, 0.0, 1.0};
new g_card_count;
new g_caption_texts[CARD_MAX][64];
new g_captions[CARD_MAX];
new g_root;
new g_bg;
new g_nodes[CARD_MAX]; // not read
new g_images[CARD_MAX];
new g_shadows[CARD_MAX];
new g_error_labels[CARD_MAX];
new g_messages[2][128]; // only the second one is used
new g_text_labels[CARD_MAX][LINE_MAX];
new g_font_color[12]; // not read
new g_font_size[4];
new g_line_texts[LINE_MAX][16];
new g_line_counts[CARD_MAX];
new Float:g_shadow_w[1];
new Float:g_shadow_h[1];
new Float:g_shadow_color[4] = {0.5, 0.5, 0.5, 0.3};
new g_number_labels[CARD_MAX];
new g_glows[CARD_MAX];

/* @line 151 */
main()
{
	if(is_bg_loaded()) {
		bg_set_page(PAGE_TEXT);
	}
	new held, pressed, released, repeated;
	new msg, a, b, c;

	init_camera();
	g_root = Self();
	if(g_bg = wndGetScene(WND_BG))
	{
		SendMessage(g_bg, TAG("ALPH"), 70, 0, 0, 0); // bg.sma does not read it
	}
	SetSystemParam(SYS_PADHELP, PADHELP_CROSS);

	create_page();

	for(;;)
	{

		while(RecvMessage(msg, a, b, c))
		{
			if(msg == TAG("DEND")) // an image is ready
			{
				g_image_state[a] = 1;
				if(find_card(0) == a)
				{
					show_card(a);
				}
			}
			else if(msg == TAG("DERR")) // or it is not there
			{
				g_image_state[a] = 2;
				if(IsValidObject(g_error_labels[a]))
				{
					SetColor(g_error_labels[a], g_text_color[0], g_text_color[1], g_text_color[2], 0.0);
					Show(g_error_labels[a]);
				}
				if(find_card(0) == a)
				{
					show_card(a);
				}
			}
		}
		PadState(held, pressed, released, repeated);
		on_button(repeated);
		sleep;
	}
	return;
}

/* @line 204 */
on_button(repeated)
{
	if(repeated & PAD_CIRCLE)
	{
	}
	else if(repeated & PAD_RIGHT) // the next card
	{
		next_card();
	}
	else if(repeated & PAD_LEFT) // the one before
	{
		prev_card();
	}
	else if(repeated & PAD_CROSS) // back
	{
		fade_out_page();
		go_back();
	}
}

// To the page before
/* @line 224 */
go_back()
{
	new url[256];

	get_tag_attr("LINK", "link_back", "href", url, 256);
	xmlLoadStart(url, "", "", XMLLOAD_MAIN);
	wait_xml_load();
}

/* @line 243 */
create_label(parent, &label, text[], Float:x, Float:y, Float:z, size)
{
	label = CreateLabel(parent);
	SetPos(label, x, y, z, 0);
	SetColor(label, g_text_color[0], g_text_color[1], g_text_color[2], 0.0);
	SetOptionI(label, TAG("FONT"), FontID(0));
	SetOptionI(label, TAG("VALN"), ALIGN_CENTER);
	SetOptionI(label, TAG("HALN"), ALIGN_LEFT);
	SetOptionI(label, TAG("FSIZ"), size);
	SetOptionS(label, TAG("UTF8"), text);
	SetOptionF(label, TAG("ZOFS"), 0.05);
}

/* @line 278 */
create_page_numbers(count)
{
	new text[8];

	for(new i; i < count; i++)
	{
		sprintf(text, "%d/%d", i + 1, count);
		create_label(g_cards[i], g_number_labels[i], text, 220.0, -82.0, 1.0, 12);
		Hide(g_number_labels[i]);
	}
}

// Out of the screen, at the right
/* @line 296 */
create_cards(count)
{
	new texture;

	texture = load_kept_image("panel", 256, 256);


	for(new i; i < count; i++)
	{
		g_cards[i] = CreatePlane(g_root);
		SetColor(g_cards[i], 1.0, 1.0, 1.0, 0.0);
		SetOptionI(g_cards[i], TAG("VALN"), ALIGN_CENTER); // no option of a plane, as the next
		SetOptionI(g_cards[i], TAG("HALN"), ALIGN_CENTER);

		if(texture)
		{
			SetTexture(g_cards[i], texture, 0);

			SetLocalScale(g_cards[i], float(imgTexOrgWidth()), float(imgTexOrgHeight()), 1.0);
		}
		else
		{

			SetLocalScale(g_cards[i], 520.0, 180.0, 1.0);
		}
		SetPos(g_cards[i], 800.0, -50.0 - 10.0 * i, -300.0 - 1.0 * i, 0);
		AnimMoveLine(g_cards[i], 100.0 - 10.0 * i, -50.0 - 10.0 * i, -300.0 - 1.0 * i, 400.0, 150.0 * i, ANIM_FUNC_LINEAR);
		SetScale(g_cards[i], 1.0, 1.0, 1.0);
		SetColor(g_cards[i], 1.0, 1.0, 1.0, 1.0);
		SetOptionI(g_cards[i], TAG("ZSRT"), ZSORT_NONE);
		Hide(g_cards[i]);
	}
}

/* @line 338 */
create_captions(count)
{
	for(new i; i < count; i++)
	{
		get_group_tag_attr("TEXT", "caption", i, "value", g_caption_texts[i], 64);
		g_captions[i] = CreateLabel(g_cards[i]);
		SetPos(g_captions[i], 10.0, 66.0, 0.0, 0);

		SetColor(g_captions[i], g_text_color[0], g_text_color[1], g_text_color[2], g_text_color[3]);
		SetOptionI(g_captions[i], TAG("FONT"), FontID(0));
		SetOptionI(g_captions[i], TAG("VALN"), ALIGN_CENTER);
		SetOptionI(g_captions[i], TAG("HALN"), ALIGN_LEFT);
		SetOptionI(g_captions[i], TAG("FSIZ"), 15);
		SetOptionS(g_captions[i], TAG("UTF8"), g_caption_texts[i]);
		SetOptionF(g_captions[i], TAG("ZOFS"), 0.05);
		Hide(g_captions[i]);
	}
}

/* @line 363 */
create_card_texts(count)
{
	new id[8];

	for(new i; i < count; i++)
	{
		get_group_tag_attr("TEXTAREA", "titleinfo", i, "id", id, 8);
		create_card_text(i, g_cards[i], id, 10.0, 42.0, 0.0, 15.0);
	}
}

// They tell the page when they are ready
/* @line 380 */
create_images(count)
{
	new url[128];

	for(new i; i < count; i++)
	{
		get_group_tag_attr("IMG", "titleinfo", i, "src", url, 128);

		g_image_state[i] = 0;
		g_images[i] = create_image_plane(g_cards[i], url, i, 0);
		SetLocalScale(g_images[i], 240.0, 168.0, 1.0);
		Hide(g_images[i]);
		SetColor(g_images[i], 1.0, 1.0, 1.0, 0.0); // redundant as written
		SetPos(g_images[i], -128.0, 0.0, 1.0, 0);
	}
}

// Behind the images
/* @line 403 */
create_shadows(count)
{
	new texture;

	texture = load_kept_image("shadow", 256, 256);
	if(texture)
	{

		// Around the image
		g_shadow_w[0] = 1.5384 * float(imgTexOrgWidth());
		g_shadow_h[0] = 1.5272 * float(imgTexOrgHeight());
		printf("[%f][%f]\n", g_shadow_w[0], g_shadow_h[0]);
	}
	else
	{
		g_shadow_w[0] = 240.0;
		g_shadow_h[0] = 168.0;
		g_shadow_color[0] = 0.1;
		g_shadow_color[1] = 0.1;
		g_shadow_color[2] = 0.1;
		g_shadow_color[3] = 0.6;
	}

	for(new i; i < count; i++)
	{
		create_plane(g_cards[i], g_shadows[i], "", texture, g_shadow_w[0], g_shadow_h[0], g_shadow_color[0],
				g_shadow_color[1], g_shadow_color[2], 0.0);
		SetPos(g_shadows[i], -122.0, -6.0, 0.5, 0);
	}
}

// The cards, and the message of the images that do not load
/* @line 440 */
create_page()
{
	g_card_count = count_group_tags("IMG", "titleinfo");

	for(new i; i < g_card_count; i++)
	{
		g_nodes[i] = CreateNull(g_root);
	}


	create_cards(g_card_count);
	create_captions(g_card_count);
	create_card_texts(g_card_count);
	create_images(g_card_count);
	create_shadows(g_card_count);
	create_page_numbers(g_card_count);


	g_messages[0][0] = 0;
	g_messages[1][0] = 0;

	get_tag_attr("TEXT", "err_loading", "value", g_messages[1], 128);

	if(strlen(g_messages[1]) > 0)
	{
		for(new j; j < g_card_count; j++)
		{
			g_error_labels[j] = CreateLabel(g_cards[j]);

			SetPos(g_error_labels[j], -128.0, 0.0, 2.0, 0);
			SetOptionI(g_error_labels[j], TAG("FONT"), FontID(0));
			SetOptionI(g_error_labels[j], TAG("VALN"), ALIGN_CENTER);
			SetOptionI(g_error_labels[j], TAG("HALN"), ALIGN_CENTER);
			SetOptionI(g_error_labels[j], TAG("FSIZ"), 12);
			SetOptionS(g_error_labels[j], TAG("UTF8"), g_messages[1]);

			Hide(g_error_labels[j]);
		}
	}

	for(new k; k < g_card_count; k++)
	{
		create_glow(k);
	}

	open_cards();
}

/* @line 488 */
count_children(parent)
{
	new count;
	for(new node = domFirstChild(parent); node; node = domNext(node))
	{
		count++;
	}
	return count;
}

// The lines of a TEXTAREA
/* @line 516 */
create_card_text(card, parent, id[], Float:x, Float:y, Float:z, Float:line_height)
{
	new area;
	new node;


	get_tag_attr("FONT", "infomation", "size", g_font_size, 4);
	get_tag_attr("FONT", "infomation", "color", g_font_color, 12);
	area = domFindTag(domRoot(), "TEXTAREA", id, 0);
	assert area;

	g_line_counts[card] = count_children(area);
	node = domFirstChild(area);


	for(new i; i < g_line_counts[card]; i++)
	{
		g_line_texts[i][0] = 0;
		domGetData(node, "", g_line_texts[i], 16);
		node = domNext(node);
	}

	new size = atoi(g_font_size);

	for(new k; k < g_line_counts[card]; k++)
	{
		g_text_labels[card][k] = CreateLabel(parent);

		SetPos(g_text_labels[card][k], x, y - line_height * k, z, 0);
		SetColor(g_text_labels[card][k], g_text_color[0], g_text_color[1], g_text_color[2], g_text_color[3]);
		SetOptionI(g_text_labels[card][k], TAG("FONT"), FontID(0));
		SetOptionI(g_text_labels[card][k], TAG("VALN"), ALIGN_CENTER);
		SetOptionI(g_text_labels[card][k], TAG("HALN"), ALIGN_LEFT);
		SetOptionI(g_text_labels[card][k], TAG("FSIZ"), size);
		SetOptionS(g_text_labels[card][k], TAG("UTF8"), g_line_texts[k]);
		SetOptionF(g_text_labels[card][k], TAG("ZOFS"), 0.1);
		Hide(g_text_labels[card][k]);
	}
}

// The first card goes away, and comes back as the last one
/* @line 562 */
next_card()
{
	new card, i;
	new place;
	new first;

	if(g_card_count == 1) { return; }

	card = find_card(0);
	first = card;

	bg_play_se(PSE_PANEL, 96);


	fade_out_glow(first, 200.0);
	AnimScale(g_cards[first], 1.0, 0.03, 1.0, 100.0, 0.0, ANIM_FUNC_LINEAR); // it shuts
	AnimMoveLine(g_cards[first], 800.0 + g_card_pos[0][0], g_card_pos[0][1], g_card_pos[0][2], 280.0 / 2.0, 100.0, ANIM_FUNC_LINEAR);
	AnimColor(g_cards[first], 1.0, 1.0, 1.0, 0.1, 200.0, 0.0, ANIM_FUNC_LINEAR);
	hide_card(first);


	g_card_place[first] = g_card_count - 1;
	for(i = 0, card++; i < g_card_count - 1; i++, card++) // the others come forward
	{
		if(card == g_card_count) { card = 0; }
		place = --g_card_place[card];
		AnimMoveLine(g_cards[card], g_card_pos[place][0], g_card_pos[place][1], g_card_pos[place][2], 280.0, 0.0,
				ANIM_FUNC_EXPONENT);
		AnimColor(g_cards[card], g_card_colors[place][0], g_card_colors[place][1], g_card_colors[place][2], g_card_colors[place][3], 280.0, 0.0, ANIM_FUNC_LINEAR);
	}
	for(;;) // until it is out of the screen
	{
		if(ANIM_DONE == AnimGetState(g_cards[first], ANIM_MOVE)) { break; }
		sleep;
	}

	card = g_card_count - 1;

	SetScale(g_cards[first], 1.0, 1.0, 1.0);
	SetPos(g_cards[first], g_card_pos[card][0], g_card_pos[card][1], g_card_pos[card][2], 0);
	AnimColor(g_cards[first], g_card_colors[card][0], g_card_colors[card][1], g_card_colors[card][2],
			g_card_colors[card][3], 280.0, 0.0, ANIM_FUNC_LINEAR);

	card = find_card(0);
	show_card(card);
	fade_in_glow(card, 250.0);
}

// The last card goes away, and comes back as the first one
/* @line 616 */
prev_card()
{
	new card, i;
	new place;
	new first;
	new last;

	if(g_card_count == 1) { return; }
	bg_play_se(PSE_PANEL, 96);

	first = find_card(0);
	last = find_card(1);


	place = g_card_place[last];
	AnimColor(g_cards[last], g_card_colors[place][0], g_card_colors[place][1], g_card_colors[place][2], 0.0, 280.0, 0.0, ANIM_FUNC_LINEAR);
	g_card_place[last] = 0;

	fade_out_card(first, 0.0, 280.0, 0);
	// The others go back
	for(i = 0, card = last - 1; i < g_card_count - 1; i++, card--)
	{
		if(card < 0) { card = g_card_count - 1; }
		place = ++g_card_place[card];
		AnimMoveLine(g_cards[card], g_card_pos[place][0], g_card_pos[place][1], g_card_pos[place][2], 280.0, 0.0,
				ANIM_FUNC_EXPONENT);

		AnimColor(g_cards[card], g_card_colors[place][0], g_card_colors[place][1], g_card_colors[place][2],
				g_card_colors[place][3], 280.0, 0.0, ANIM_FUNC_LINEAR);
	}

	SetScale(g_cards[last], 1.0, 0.03, 1.0);
	AnimScale(g_cards[last], 1.0, 1.0, 1.0, 100.0, 100.0 + 280.0 / 2.0, ANIM_FUNC_LINEAR); // it opens
	SetPos(g_cards[last], 800.0 + g_card_pos[0][0], g_card_pos[0][1], g_card_pos[0][2], 0);
	AnimMoveLine(g_cards[last], g_card_pos[0][0], g_card_pos[0][1], g_card_pos[0][2], 280.0 / 2.0, 100.0, ANIM_FUNC_LINEAR);
	SetColor(g_cards[last], 1.0, 1.0, 1.0, 0.1);
	AnimColor(g_cards[last], 1.0, 1.0, 1.0, 1.0, 200.0, 0.0, ANIM_FUNC_LINEAR);
	for(;;)
	{
		if(ANIM_DONE == AnimGetState(g_cards[last], ANIM_MOVE)) { break; }
		sleep;
	}
	hide_card(first);
	fade_in_glow(last, 250.0);
	show_card(last);
}

// The first card, or the last one
/* @line 670 */
find_card(last)
{
	new card;
	new place;

	if(0 == last) { place = 0; } else {
		place = g_card_count - 1;
	}
	for(card = 0; card < g_card_count; card++)
	{
		if(g_card_place[card] == place) { break; }

	}
	return card;
}

// The light behind a card
/* @line 692 */
create_glow(card)
{
	if(!bg_white_out_texture())
	{
		return;
	}
	g_glows[card] = CreatePlane(g_cards[card]);
	SetPos(g_glows[card], 0.0, 0.0, -2.0, 0);
	SetOptionI(g_glows[card], TAG("VALN"), ALIGN_CENTER);
	SetOptionI(g_glows[card], TAG("HALN"), ALIGN_CENTER);
	SetColor(g_glows[card], 1.0, 1.0, 1.0, 0.0);
	SetTexture(g_glows[card], bg_white_out_texture(), 0);
	SetLocalScale(g_glows[card], 200.0, 200.0, 1.0);
	SetScale(g_glows[card], 1.0, 1.0, 1.0);
	Hide(g_glows[card]);
}

/* @line 715 */
fade_in_glow(card, Float:time)
{
	if(!IsValidObject(g_glows[card]))
	{
		return;
	}
	Show(g_glows[card]);
	SetScale(g_glows[card], 2.5, 2.5, 1.0);
	SetColor(g_glows[card], 1.0, 1.0, 1.0, 0.0);
	AnimColor(g_glows[card], 1.0, 1.0, 1.0, 0.5, time, 0.0, ANIM_FUNC_LINEAR);
}

/* @line 733 */
fade_out_glow(card, Float:time)
{
	if(!IsValidObject(g_glows[card]))
	{
		return;
	}
	AnimColor(g_glows[card], 1.0, 1.0, 1.0, 0.0, time, 0.0, ANIM_FUNC_LINEAR);
}

// What is on the card appears, one thing after the other
/* @line 749 */
show_card(card)
{
	if(0 != g_image_state[card])
	{
		Show(g_images[card]);
		SetColor(g_images[card], 1.0, 1.0, 1.0, 0.0);
		AnimColor(g_images[card], 1.0, 1.0, 1.0, 1.0, 1000.0, 0.0, ANIM_FUNC_LINEAR);

		Show(g_shadows[card]);
		SetColor(g_shadows[card], g_shadow_color[0], g_shadow_color[1], g_shadow_color[2], 0.0);
		AnimColor(g_shadows[card], g_shadow_color[0], g_shadow_color[1], g_shadow_color[2], g_shadow_color[3],
				500.0, 500.0, ANIM_FUNC_LINEAR);
	}
	for(new i; i < g_line_counts[card]; i++)
	{
		Show(g_text_labels[card][i]);
		AnimColor(g_text_labels[card][i], g_text_color[0], g_text_color[1], g_text_color[2], g_text_color[3],
				600.0, 400.0, ANIM_FUNC_LINEAR);
	}
	Show(g_captions[card]);
	AnimColor(g_captions[card], g_text_color[0], g_text_color[1], g_text_color[2], g_text_color[3], 600.0, 400.0,
			ANIM_FUNC_LINEAR);
	Show(g_number_labels[card]);
	AnimColor(g_number_labels[card], g_text_color[0], g_text_color[1], g_text_color[2], g_text_color[3], 600.0,
			400.0, ANIM_FUNC_LINEAR);
	if(g_image_state[card] == 2)
	{
		AnimColor(g_error_labels[card], g_text_color[0], g_text_color[1], g_text_color[2], g_text_color[3],
				600.0, 400.0, ANIM_FUNC_LINEAR);
	}
}

// panel: the card too, not only what is on it
/* @line 806 */
fade_out_card(card, Float:delay, Float:time, panel)
{
	new Float:third;

	third = time / 3.0;

	fade_out_glow(card, third);
	AnimColor(g_images[card], 1.0, 1.0, 1.0, 0.0, third, delay, ANIM_FUNC_LINEAR);
	for(new i; i < g_line_counts[card]; i++)
	{
		AnimColor(g_text_labels[card][i], g_text_color[0], g_text_color[1], g_text_color[2], 0.0, third, delay, ANIM_FUNC_LINEAR);
	}
	AnimColor(g_captions[card], g_text_color[0], g_text_color[1], g_text_color[2], 0.0, third, delay, ANIM_FUNC_LINEAR);
	AnimColor(g_shadows[card], g_shadow_color[0], g_shadow_color[1], g_shadow_color[2], 0.0, third, delay, ANIM_FUNC_LINEAR);
	if(panel)
	{
		AnimColor(g_cards[card], 1.0, 1.0, 1.0, 0.0, time, delay, ANIM_FUNC_LINEAR);
	}
	AnimColor(g_number_labels[card], g_text_color[0], g_text_color[1], g_text_color[2], 0.0, third, delay,
			ANIM_FUNC_LINEAR);
	if(IsValidObject(g_error_labels[card]))
	{
		AnimColor(g_error_labels[card], g_text_color[0], g_text_color[1], g_text_color[2], 0.0, third, delay,
				ANIM_FUNC_LINEAR);
	}
}

/* @line 838 */
hide_card(card)
{
	Hide(g_captions[card]);
	SetColor(g_captions[card], g_text_color[0], g_text_color[1], g_text_color[2], 0.0);
	Hide(g_images[card]);
	SetColor(g_images[card], 1.0, 1.0, 1.0, 0.0);

	Hide(g_shadows[card]);
	SetColor(g_shadows[card], g_shadow_color[0], g_shadow_color[1], g_shadow_color[2], 0.0);

	for(new i; i < g_line_counts[card]; i++)
	{
		Hide(g_text_labels[card][i]);
		SetColor(g_text_labels[card][i], g_text_color[0], g_text_color[1], g_text_color[2], 0.0);
	}
	Hide(g_number_labels[card]);
	SetColor(g_number_labels[card], g_text_color[0], g_text_color[1], g_text_color[2], 0.0);
}

// From the farthest place to their own
/* @line 858 */
open_cards()
{
	new last;


	g_card_place[0] = CARD_MAX - 1;

	last = g_card_place[0];

	for(new i; i < g_card_count; i++)
	{
		SetPos(g_cards[i], g_card_pos[last][0], g_card_pos[last][1], g_card_pos[last][2], 0);
		hide_card(i);
		Hide(g_cards[i]);
	}
	Show(g_cards[0]);




	new wait = g_open_time * 6;
	new Float:time = 100.0 * 6;


	bg_play_se(PSE_CARD, 96);
	for(new k; k < g_card_count; k++)
	{
		AnimMoveLine(g_cards[k], g_card_pos[k][0], g_card_pos[k][1], g_card_pos[k][2], time, 0.0, ANIM_FUNC_EXPONENT);
		AnimColor(g_cards[k], g_card_colors[k][0], g_card_colors[k][1], g_card_colors[k][2], g_card_colors[k][3], time, 0.0, ANIM_FUNC_LINEAR);
		g_card_place[k] = k;
		Show(g_cards[k]);
	}
	wait_ms(wait);


	fade_in_glow(0, 250.0);
	show_card(0);
}

// The cards go away to the right and to the left
/* @line 898 */
fade_out_page()
{
	new i, card;
	new Float:shift = 200.0;
	new Float:x, Float:y, Float:z;

	bg_play_se(PSE_PANEL, 32);
	card = find_card(0);
	for(i = 0; i < g_card_count; i++, card++)
	{
		if(card == g_card_count) { card = 0; }
		GetPos(g_cards[card], x, y, z, 0);
		AnimMoveLine(g_cards[card], x + shift, y, z, 200.0 * (i + 1), 0.0, ANIM_FUNC_LINEAR);
		shift = -1.0 * shift;
		fade_out_card(card, 0.0, 180.0, 1);
	}
	for(;;)
	{
		if(ANIM_DONE == AnimGetState(g_cards[card - 1], ANIM_COLOR))
		{
			break;
		}
		sleep;
	}
}

// With the image of an element, else with the texture
/* @line 931 */
create_plane(parent, &plane, id[], texture, Float:width, Float:height, Float:r, Float:g, Float:b, Float:a)
{
	new image;


	if(strlen(id) > 0)
	{
		image = load_kept_image(id, 256, 256);
		width = float(imgTexOrgWidth());
		height = float(imgTexOrgHeight());
	}
	plane = CreatePlane(parent);
	SetColor(plane, r, g, b, a);
	SetOptionI(plane, TAG("VALN"), ALIGN_CENTER);
	SetOptionI(plane, TAG("HALN"), ALIGN_CENTER);
	SetOptionI(plane, TAG("VALN"), ALIGN_CENTER); // redundant as written, as the next
	SetOptionI(plane, TAG("HALN"), ALIGN_CENTER);
	if(strlen(id) > 0)
	{
		if(image) { SetTexture(plane, image, 0); } else {
			return 0;
		}
	}

	else if(texture) { SetTexture(plane, texture, 0); }

	SetLocalScale(plane, width, height, 1.0);

	return 1;
}
