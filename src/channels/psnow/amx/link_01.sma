// amx/link_01.bnx: Small 1.8.4, sc -d1 -t0 -\ -C+ -P+ -;+ KIT=5
// The pictures of a title to download, one behind the other

#include <bn>
#include "download.inc"
/* @files 1 */
#include "image.inc"
#include "camera.inc"
/* @files 1 */
#include "background.inc"
#include "text_area.inc"

const PICTURE_MAX = 4;

new g_root;
new g_notes_open;
new g_first; // the picture in front
new g_cards[PICTURE_MAX];
new g_images[PICTURE_MAX];
new g_shadows[PICTURE_MAX];
new g_light; // behind the first one
new g_button;
new g_answers[2]; // yes and no
new g_turn_sound = 1; // 0: the next turn is silent
new g_button_glows[2]; // of the button and of the answers
new g_notes; // the panel
new Float:g_places[4][3] = {
	{-100.0, 80.0, -630.0},
	{-400.0, -160.0, -1000.0},
	{400.0, -380.0, -1600.0},
	{400.0, 100.0, -1000.0}
};
new g_has_light;
new g_picture_count;
new Float:g_widths[4]; // panel, image, shadow and notes
new Float:g_heights[4];
new g_error_labels[PICTURE_MAX];
new g_captions[PICTURE_MAX];
new Float:g_caption_color[4] = {0.0, 0.0, 0.0, 1.0};
new Float:g_answer_color[4] = {1.0, 1.0, 1.0, 0.5};
new Float:g_glow_color[4] = {1.0, 1.0, 1.0, 0.4};
new g_image_state[PICTURE_MAX] = {1, 1, 1, 1}; // 0: ready, 1: loading, 2: failed
new Float:g_place_colors[4][4] = {
	{1.0, 1.0, 1.0, 1.0},
	{0.5, 0.5, 0.5, 1.0},
	{0.4, 0.4, 0.4, 1.0},
	{0.5, 0.5, 0.5, 1.0}
};
new Float:g_shadow_color[4] = {0.3, 0.3, 0.3, 0.6};
new g_caption_texts[PICTURE_MAX][32];
new g_loading_texts[PICTURE_MAX][32]; // not read
new g_error_texts[PICTURE_MAX][32];
new g_order[PICTURE_MAX]; // the place of each picture
new g_answer = 1; // the cursor: 0 yes, 1 no

/* @line 147 */
main()
{
	if(is_bg_loaded()) {
		bg_set_page(PAGE_TEXT);
	}
	new held, pressed, released, repeated;
	new msg, a, b, c, d;

	SetSystemParam(SYS_PADHELP, PADHELP_CIRCLE | PADHELP_CROSS);

	init_camera();

	g_root = Self();
	create_page();

	open_page();
	for(;;)
	{
		while(RecvMessage(msg, a, b, c, d))
		{
			if(msg == TAG("DEND")) // an image is ready
			{
				new Float:width, Float:height;

				g_image_state[a] = 0;
				width = float(c);
				height = float(d);


				if(0.0 != width && 0.0 != height)
				{
					SetScale(g_images[a], 640.0 / width, 480.0 / height, 1.0);
				}
				if(IsValidObject(g_error_labels[a]) == 1)
				{
					Hide(g_error_labels[a]);
				}
				fade_in_image(a, 0);
				if(a == g_first) // it can be downloaded
				{
					AnimMoveLine(g_button, 0.0, -130.0, 0.0, 200.0, 0.0, ANIM_FUNC_LINEAR);
					Show(g_button);
				}
			}
			else if(msg == TAG("DERR")) // or it is not there
			{
				if(IsValidObject(g_error_labels[a]) == 1)
				{
					AnimColor(g_error_labels[a], 0.0, 0.0, 0.0, 0.8, 300.0, 0.0, ANIM_FUNC_LINEAR);
					Show(g_error_labels[a]);
				}
				g_image_state[a] = 2;
				fade_in_image(a, 1);
			}
		}
		PadState(held, pressed, released, repeated);
		if(0 == g_notes_open)
		{
			on_button(repeated);
		}
		else
		{
			new used;

			if(is_text_still() == 1)
			{
				used = on_notes_button(repeated);
			}
			if(0 == used) { update_arrows(); } // the notes are still open
		}
		update_button_glow();

		sleep;
	}

	return;
}

// With the notes open: circle on "I agree" starts the download
/* @line 225 */
on_notes_button(repeated)
{
	new used;

	if(repeated & PAD_UP)
	{
		scroll_text(0);
	}
	else if(repeated & PAD_DOWN)
	{
		scroll_text(1);
	}
	else if(repeated & PAD_RIGHT || repeated & PAD_LEFT) // yes or no
	{
		sndSePlay(SE_CURSOR);
		g_answer = g_answer ^ 1;
		new Float:x, Float:y, Float:z;

		GetPos(g_answers[g_answer], x, y, z, 0);
		SetPos(g_button_glows[1], x, y, 2.0 + z, 0);
	}
	else if(repeated & PAD_CIRCLE)
	{
		if(g_answer == 1) // no
		{
			used = 1;
			bg_play_se(PSE_NOTES, 96);
			close_notes();
			open_page();
		}
		else
		{
			bg_play_se(PSE_NOTES, 96);
			download_picture();
		}
	}
	else if(repeated & PAD_CROSS) // the notes shut
	{
		used = 1;
		sndSePlay(SE_CANCEL);

		close_notes();
		g_turn_sound = 0;
		open_page();
	}

	return used;
}

/* @line 274 */
on_button(repeated)
{
	if(repeated & PAD_CIRCLE)
	{
		if(0 == g_image_state[g_first]) // the image is there
		{
			sndSePlay(SE_DECIDE);
			open_notes();
		}
		else
		{
			sndSePlay(SE_CANCEL);
		}
	}
	else if(repeated & PAD_RIGHT)
	{
		turn_pictures(1, 0);
	}
	else if(repeated & PAD_LEFT)
	{
		turn_pictures(-1, 0);
	}
	else if(repeated & PAD_CROSS)
	{
		sndSePlay(SE_CANCEL);
		fade_out_page();
	}
}

// To the page before
/* @line 303 */
go_back()
{
	new url[256];

	get_tag_attr("LINK", "link_back", "href", url, 256);
	xmlLoadStart(url, "", "", XMLLOAD_MAIN);
	wait_xml_load();
}

// With the image of an element, else with the texture
/* @line 318 */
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
	SetOptionI(plane, TAG("VALN"), ALIGN_CENTER); // no option of a plane, as the next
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

// The pictures, the button, the notes and their two answers
/* @line 355 */
create_page()
{
	new texture;
	new url[128];
	new messages[2][32];
	new count;

	g_picture_count = count_group_tags("IMG", "collection");
	turn_order(0);




	texture = load_kept_image("panel", 256, 256);
	if(texture)
	{
		g_widths[0] = 2.0 * float(imgTexOrgWidth());
		g_heights[0] = 2.6 * float(imgTexOrgHeight());
	}
	else
	{
		g_widths[0] = 700.0;
		g_heights[0] = 550.0;
	}
	for(new i; i < g_picture_count; i++)
	{
		create_plane(g_root, g_cards[i], "", texture, g_widths[0], g_heights[0], 1.0, 1.0, 1.0, 0.0);
		SetPos(g_cards[i], g_places[g_order[i]][0], g_places[g_order[i]][1], g_places[g_order[i]][2], 0);
	}




	texture = load_kept_image("shadow", 256, 256);
	if(texture)
	{
		g_widths[2] = 4.1025 * float(imgTexOrgWidth());
		g_heights[2] = 4.3636 * float(imgTexOrgHeight());
	}
	else
	{
		g_widths[2] = 640.0;
		g_heights[2] = 480.0;
		g_shadow_color[0] = 0.1;
		g_shadow_color[1] = 0.1;
		g_shadow_color[2] = 0.1;
		g_shadow_color[3] = 0.8;
	}
	for(new j; j < g_picture_count; j++)
	{
		create_plane(g_cards[j], g_shadows[j], "", texture, g_widths[2], g_heights[2], g_shadow_color[0], g_shadow_color[1], g_shadow_color[2], 0.0);
		SetPos(g_shadows[j], 12.0, 6.0, 0.5, 0);
	}



	g_widths[1] = 640.0;
	g_heights[1] = 480.0;
	for(new k; k < g_picture_count; k++)
	{
		get_group_tag_attr("IMG", "collection", k, "src", url, 128);
		g_images[k] = create_image_plane(g_cards[k], url, k, 0);
		SetLocalScale(g_images[k], g_widths[1], g_heights[1], 1.0);
		SetColor(g_images[k], g_place_colors[k][0], g_place_colors[k][1], g_place_colors[k][2], 0.0);
		SetPos(g_images[k], 0.0, 16.0, 1.0, 0);
	}



	texture = load_kept_image("whitelight", 256, 256);
	if(texture)
	{
		g_has_light = 1;
		create_plane(Scene(0), g_light, "", texture, float(imgTexOrgWidth()), float(imgTexOrgHeight()), 1.0, 1.0,
				1.0, 0.0);
	}


	if(0 == create_plane(Scene(0), g_button, "downbtn", 0, 0.0, 0.0, 1.0, 1.0, 1.0, 1.0))
	{
		Destroy(g_button);
		g_button = CreateLabel(Scene(0));
		SetColor(g_button, 1.0, 1.0, 1.0, 1.0);
		SetOptionI(g_button, TAG("FONT"), FontID(0));
		SetOptionI(g_button, TAG("VALN"), ALIGN_CENTER);
		SetOptionI(g_button, TAG("HALN"), ALIGN_CENTER);
		SetOptionI(g_button, TAG("FSIZ"), 14);
		SetOptionS(g_button, TAG("UTF8"), "ＤＯＷＮＬＯＡＤ");
	}
	Hide(g_button);




	new has_images = 1;
	if(0 == create_plane(Scene(0), g_answers[0], "agreebtn", 0, 0.0, 0.0, g_answer_color[0], g_answer_color[1], g_answer_color[2], g_answer_color[3]))
	{
		has_images = 0;
		create_answer_label(0);
		create_answer_label(1);
	}
	Hide(g_answers[0]);
	SetPos(g_answers[0], -90.0, -80.0, 1.0, 0);
	if(has_images == 1)
	{
		if(0 == create_plane(Scene(0), g_answers[1], "dontagreebtn", 0, 0.0, 0.0, g_answer_color[0], g_answer_color[1], g_answer_color[2], g_answer_color[3]))
		{
			create_answer_label(1);

			create_answer_label(0);
			Hide(g_answers[0]);
			SetPos(g_answers[0], -90.0, -80.0, 1.0, 0);
		}
	}
	SetPos(g_answers[1], 90.0, -80.0, 1.0, 0);
	Hide(g_answers[1]);



	texture = load_kept_image("btn_glow", 256, 256);
	if(texture)
	{
		create_plane(g_button, g_button_glows[0], "", texture, float(imgTexOrgWidth()), float(imgTexOrgHeight()),
				1.0, 1.0, 1.0, 1.0);
	}
	else {
		g_glow_color[0] = 0.1;
		g_glow_color[1] = 0.1;
		g_glow_color[2] = 0.5;
		g_glow_color[3] = 0.4;
		g_button_glows[0] = CreatePlane(g_button);
		SetLocalScale(g_button_glows[0], 126.0, 20.0, 1.0);
	}
	SetPos(g_button_glows[0], 0.0, 0.0, 1.0, 0);
	Hide(g_button_glows[0]);
	if(texture)
	{
		create_plane(Scene(0), g_button_glows[1], "", texture, float(imgTexOrgWidth()), float(imgTexOrgHeight()),
				1.0, 1.0, 1.0, 1.0);
	}
	else {
		g_button_glows[1] = CreatePlane(Scene(0));
		SetLocalScale(g_button_glows[1], 108.0, 30.0, 1.0);
	}
	Hide(g_button_glows[1]);




	texture = load_kept_image("downpanel", 256, 256);
	if(texture)
	{
		g_widths[3] = float(imgTexOrgWidth());
		g_heights[3] = float(imgTexOrgHeight());
	}
	else
	{
		g_widths[3] = 538.0;
		g_heights[3] = 218.0;
	}
	create_plane(Scene(0), g_notes, "", texture, g_widths[3], g_heights[3], 1.0, 1.0, 1.0, 0.0);

	set_text_color(0.1, 0.1, 0.1, 0.9);
	create_text_area(g_notes, "downnotes", 0.0, 0.0, 30, 5, 15, 18.0, 94.0, 0.0);


	messages[0][0] = 0;
	messages[1][0] = 0;
	get_tag_attr("TEXT", "now_loading", "value", messages[0], 32);
	get_tag_attr("TEXT", "err_loading", "value", messages[1], 32);

	for(new m; m < g_picture_count; m++)
	{
		copy_string(g_loading_texts[m], messages[0], 32);
		copy_string(g_error_texts[m], messages[1], 32);
	}
	if(strlen(messages[1]) > 0)
	{
		for(new n; n < g_picture_count; n++)
		{
			g_error_labels[n] = CreateLabel(g_cards[n]);

			SetPos(g_error_labels[n], 0.0, 0.0, 1.5, 0);
			SetColor(g_error_labels[n], 0.0, 0.0, 0.0, 0.0);
			SetOptionI(g_error_labels[n], TAG("FONT"), FontID(0));
			SetOptionI(g_error_labels[n], TAG("VALN"), ALIGN_CENTER);
			SetOptionI(g_error_labels[n], TAG("HALN"), ALIGN_CENTER);
			SetOptionI(g_error_labels[n], TAG("FSIZ"), 30);
			SetOptionS(g_error_labels[n], TAG("UTF8"), g_error_texts[n]);
			Hide(g_error_labels[n]);
		}
	}



	count = count_group_tags("TEXT", "collection");
	for(new p; p < count; p++)
	{
		g_captions[p] = CreateLabel(g_cards[p]);
		get_group_tag_attr("TEXT", "collection", p, "value", g_caption_texts[p], 32);
		SetPos(g_captions[p], 0.0, -260.0, 10.5, 0);

		SetColor(g_captions[p], g_caption_color[0], g_caption_color[1], g_caption_color[2], g_caption_color[3]);
		SetOptionI(g_captions[p], TAG("FONT"), FontID(0));
		SetOptionI(g_captions[p], TAG("VALN"), ALIGN_CENTER);
		SetOptionI(g_captions[p], TAG("HALN"), ALIGN_CENTER);
		SetOptionI(g_captions[p], TAG("FSIZ"), 34);
		SetOptionS(g_captions[p], TAG("UTF8"), g_caption_texts[p]);
		Show(g_captions[p]);
	}
}

// When the images of the two answers do not load
/* @line 573 */
create_answer_label(answer)
{
	g_answer_color[0] = 0.0;
	g_answer_color[1] = 0.0;
	g_answer_color[2] = 0.0;
	g_answer_color[3] = 1.0;

	if(IsValidObject(g_answers[answer]))
	{
		Destroy(g_answers[answer]);
	}
	g_answers[answer] = CreateLabel(Scene(0));
	SetColor(g_answers[answer], g_answer_color[0], g_answer_color[1], g_answer_color[2], g_answer_color[3]);
	SetOptionI(g_answers[answer], TAG("FONT"), FontID(0));
	SetOptionI(g_answers[answer], TAG("VALN"), ALIGN_CENTER);
	SetOptionI(g_answers[answer], TAG("HALN"), ALIGN_CENTER);
	SetOptionI(g_answers[answer], TAG("FSIZ"), 16);
	if(0 == answer) { SetOptionS(g_answers[answer], TAG("UTF8"), "同意する"); } else {
		SetOptionS(g_answers[answer], TAG("UTF8"), "同意しない");
	}
}

new Float:g_exits1[4][3] = { // how each place moves as it goes away, with one picture
	{200.0, 0.0, 0.0},
	{0.0, 0.0, 0.0},
	{0.0, 0.0, 0.0},
	{0.0, 0.0, 0.0}
};
new Float:g_exits2[4][4] = { // two
	{200.0, 0.0, 0.0, 0.0},
	{0.0, 0.0, 0.0, 0.0},
	{-200.0, 0.0, 0.0, 0.0},
	{0.0, 0.0, 0.0, 0.0}
};
new Float:g_exits3[4][3] = {
	{-200.0, 0.0, 0.0},
	{-200.0, 0.0, 0.0},
	{0.0, 0.0, 0.0},
	{200.0, 0.0, 0.0}
};
new Float:g_exits4[4][3] = {
	{-200.0, 200.0, 0.0},
	{-200.0, -200.0, 0.0},
	{200.0, -200.0, 0.0},
	{200.0, 200.0, 0.0}
};
new g_first_order[PICTURE_MAX][4] = { // by number of pictures
	{0, -1, -1, -1},
	{2, 0, -1, -1},
	{1, 3, 0, -1},
	{1, 2, 3, 0}
};
new g_next_order[PICTURE_MAX][4] = { // the new place of each place
	{-1, -1, -1, -1},
	{2, -1, 0, -1},
	{1, 3, -1, 0},
	{1, 2, 3, 0}
};
new g_prev_order[PICTURE_MAX][4] = {
	{-1, -1, -1, -1},
	{2, -1, 0, -1},
	{3, 0, -1, 1},
	{3, 0, 1, 2}
};

// The pictures come to their places
/* @line 600 */
open_page()
{
	for(new i; i < g_picture_count; i++)
	{
		SetColor(g_cards[i], 0.0, 0.0, 0.0, 0.0);
		SetColor(g_shadows[i], 0.0, 0.0, 0.0, 0.0);
		SetColor(g_images[i], 0.0, 0.0, 0.0, 0.0);
		SetColor(g_captions[i], 0.0, 0.0, 0.0, 0.0);
	}
	turn_pictures(1, 1);
}

// Each picture goes away from its place, in its own direction
/* @line 647 */
fade_out_page()
{
	new Float:x, Float:y, Float:z;


	new place;

	new Float:time = 200.0;

	new wait = 200;

	bg_play_se(PSE_PANEL, 32);
	if(g_picture_count == 1)
	{
		for(new i; i < g_picture_count; i++)
		{
			GetPos(g_cards[i], x, y, z, 0);
			fade_out_pictures(time, 1);
			place = g_order[i];
			AnimMoveLine(g_cards[i], x + g_exits1[place][0], y + g_exits1[place][1], z + g_exits1[place][2], time, 0.0, ANIM_FUNC_SLOWER);
		}
	}
	else if(g_picture_count == 2)
	{
		for(new j; j < g_picture_count; j++)
		{
			GetPos(g_cards[j], x, y, z, 0);
			fade_out_pictures(time, 1);
			place = g_order[j];
			AnimMoveLine(g_cards[j], x + g_exits2[place][0], y + g_exits2[place][1], z + g_exits2[place][2], time, 0.0, ANIM_FUNC_SLOWER);
		}
	}
	else if(g_picture_count == 3)
	{
		for(new k; k < g_picture_count; k++)
		{
			GetPos(g_cards[k], x, y, z, 0);
			fade_out_pictures(time, 1);
			place = g_order[k];
			AnimMoveLine(g_cards[k], x + g_exits3[place][0], y + g_exits3[place][1], z + g_exits3[place][2], time, 0.0, ANIM_FUNC_SLOWER);
		}
	}
	else if(g_picture_count == 4)
	{
		for(new n; n < g_picture_count; n++)
		{
			GetPos(g_cards[n], x, y, z, 0);
			fade_out_pictures(time, 1);
			place = g_order[n];
			AnimMoveLine(g_cards[n], x + g_exits4[place][0], y + g_exits4[place][1], z + g_exits4[place][2], time, 0.0, ANIM_FUNC_SLOWER);
		}
	}
	AnimColor(g_button, 1.0, 1.0, 1.0, 0.0, time, 0.0, ANIM_FUNC_LINEAR);
	AnimColor(g_button_glows[g_notes_open], g_glow_color[0], g_glow_color[1], g_glow_color[2], 0.0, time, 0.0,
			ANIM_FUNC_LINEAR);





	wait_ms(wait);

	go_back();
}

// What is on the pictures goes first, unless all
/* @line 719 */
fade_out_pictures(Float:time, all)
{
	new Float:r, Float:g, Float:b, Float:a;
	new Float:half;
	half = time / 2.0;

	for(new i; i < g_picture_count; i++)
	{
		GetColor(g_cards[i], r, g, b, a);
		AnimColor(g_cards[i], r, g, b, 0.0, time, 0.0, ANIM_FUNC_SLOWER);
		GetColor(g_shadows[i], r, g, b, a);
		if(all) { AnimColor(g_shadows[i], r, g, b, 0.0, time, 0.0, ANIM_FUNC_SLOWER); } else {
			AnimColor(g_shadows[i], r, g, b, 0.0, half, 0.0, ANIM_FUNC_SLOWER); }
		GetColor(g_images[i], r, g, b, a);
		if(all) { AnimColor(g_images[i], r, g, b, 0.0, time, 0.0, ANIM_FUNC_SLOWER); } else {
			AnimColor(g_images[i], r, g, b, 0.0, half, 0.0, ANIM_FUNC_SLOWER); }
		GetColor(g_captions[i], r, g, b, a);
		if(all) { AnimColor(g_captions[i], r, g, b, 0.0, time, 0.0, ANIM_FUNC_SLOWER); } else {
			AnimColor(g_captions[i], r, g, b, 0.0, half, 0.0, ANIM_FUNC_SLOWER);
		}
		if(all) { AnimColor(g_error_labels[i], 0.0, 0.0, 0.0, 0.0, time, 0.0, ANIM_FUNC_SLOWER); } else {
			AnimColor(g_error_labels[i], 0.0, 0.0, 0.0, 0.0, half, 0.0, ANIM_FUNC_SLOWER);
		}
	}




	if(g_has_light)
	{
		AnimColor(g_light, 1.0, 1.0, 1.0, 0.0, time, 0.0, ANIM_FUNC_LINEAR);
	}
}

// dir: 0 the first order, 1 and -1 a place forward and back
/* @line 784 */
turn_order(dir)
{
	if(g_picture_count == 1) { return 0; }

	for(new i; i < g_picture_count; i++)
	{
		if(0 == dir) { g_order[i] = g_first_order[g_picture_count - 1][i]; g_first = g_picture_count - 1; }
		else if(dir > 0) { g_order[i] = g_prev_order[g_picture_count - 1][g_order[i]]; } else {
			g_order[i] = g_next_order[g_picture_count - 1][g_order[i]];
		}
	}
	return 1;
}

// The first picture goes away on a side, and comes back to its new place
/* @line 798 */
turn_pictures(dir, opening)
{
	new Float:x, Float:y, Float:z;



	turn_order(dir);
	// The light behind it
	if(g_has_light)
	{
		AnimColor(g_light, 1.0, 1.0, 1.0, 0.0, 200.0, 0.0, ANIM_FUNC_LINEAR);
	}
	AnimColor(g_button, 1.0, 1.0, 1.0, 0.0, 200.0, 0.0, ANIM_FUNC_LINEAR);
	AnimColor(g_button_glows[g_notes_open], g_glow_color[0], g_glow_color[1], g_glow_color[2], 0.0, 200.0, 0.0,
			ANIM_FUNC_LINEAR);
	if(g_turn_sound == 1)
	{
		bg_play_se(PSE_PANEL, 96);
	}
	g_turn_sound = 1;

	// The first one shuts
	if(0 == opening)
	{
		GetPos(g_cards[g_first], x, y, z, 0);
		AnimMoveLine(g_cards[g_first], x + 2000.0 * dir, y, z, 300.0, 100.0, ANIM_FUNC_LINEAR);
		AnimScale(g_cards[g_first], 1.0, 0.0, 1.0, 200.0, 0.0, ANIM_FUNC_LINEAR);
		AnimColor(g_cards[g_first], 1.0, 1.0, 1.0, 0.0, 200.0, 0.0, ANIM_FUNC_LINEAR);
		AnimColor(g_shadows[g_first], 0.0, 0.0, 0.0, 0.0, 200.0, 0.0, ANIM_FUNC_LINEAR);
		AnimColor(g_images[g_first], 1.0, 1.0, 1.0, 0.0, 200.0, 0.0, ANIM_FUNC_LINEAR);
		AnimColor(g_captions[g_first], 0.0, 0.0, 0.0, 0.0, 200.0, 0.0, ANIM_FUNC_LINEAR);
	}
	for(new i; i < g_picture_count; i++)
	{
		if(i == g_first && 0 == opening) { continue; } // later

		fade_in_picture(i, g_order[i]);
		AnimMoveHermite(g_cards[i], g_places[g_order[i]][0], g_places[g_order[i]][1], g_places[g_order[i]][2],
				800.0, 0.0, ANIM_FUNC_LINEAR, 1.0);
	}




	if(0 == opening)
	{
		for(;;)
		{
			if(ANIM_DONE == AnimGetState(g_cards[g_first], ANIM_MOVE))
			{
				AnimMoveHermite(g_cards[g_first], g_places[g_order[g_first]][0], g_places[g_order[g_first]][1],
						g_places[g_order[g_first]][2], 300.0, 100.0, ANIM_FUNC_LINEAR, 1.0);

				AnimScale(g_cards[g_first], 1.0, 1.0, 1.0, 300.0, 0.0, ANIM_FUNC_SLOWER);
				fade_in_picture(g_first, g_order[g_first]);
				break;
			}
			sleep;
		}
	}



	for(;;)
	{
		if(ANIM_DONE == AnimGetState(g_cards[g_first], ANIM_MOVE))
		{
			break;
		}
		sleep;
	}

	g_first = g_first + dir;
	// The new first one
	if(g_first < 0) { g_first = g_picture_count - 1; }
	if(g_first >= g_picture_count) { g_first = 0; }


	GetPos(g_cards[g_first], x, y, z, 0);
	if(g_has_light)
	{
		SetPos(g_light, x, y, z - 1.0, 0);
		SetScale(g_light, 7.0, 7.0, 7.0);
		AnimColor(g_light, 1.0, 1.0, 1.0, 0.8, 240.0, 0.0, ANIM_FUNC_LINEAR);
	}

	SetPos(g_button, 0.0, -260.0, 0.0, 0);
	SetColor(g_button, 0.5, 0.5, 0.5, 1.0);
	AnimColor(g_button, 1.0, 1.0, 1.0, 1.0, 200.0, 300.0, ANIM_FUNC_LINEAR);

	if(0 == g_image_state[g_first])
	{
		AnimMoveLine(g_button, 0.0, -130.0, 0.0, 200.0, 0.0, ANIM_FUNC_LINEAR);
		Show(g_button);
	}
}

new g_button_glow_on;

// It blinks
/* @line 911 */
update_button_glow()
{
	Show(g_button_glows[g_notes_open]);
	if(ANIM_DONE == AnimGetState(g_button_glows[g_notes_open], ANIM_COLOR))
	{
		g_button_glow_on = g_button_glow_on ^ 1;
		AnimColor(g_button_glows[g_notes_open], g_glow_color[0], g_glow_color[1], g_glow_color[2],
				g_glow_color[3] * g_button_glow_on, 600.0, 0.0, ANIM_FUNC_LINEAR);
	}
}

// As bright as its place
/* @line 927 */
fade_in_picture(picture, place)
{
	if(0 == g_image_state[picture] || g_image_state[picture] == 2)
	{
		AnimColor(g_images[picture], g_place_colors[place][0], g_place_colors[place][1], g_place_colors[place][2], g_place_colors[place][3], 800.0, 0.0, ANIM_FUNC_SLOWER);
		AnimColor(g_shadows[picture], g_shadow_color[0], g_shadow_color[1], g_shadow_color[2], g_shadow_color[3],
				800.0, 0.0, ANIM_FUNC_SLOWER);
		if(g_image_state[picture] == 2)
		{
			AnimColor(g_error_labels[picture], 0.0, 0.0, 0.0, g_place_colors[place][3], 800.0, 0.0, ANIM_FUNC_SLOWER);
		}
	}
	AnimColor(g_cards[picture], g_place_colors[place][0], g_place_colors[place][1], g_place_colors[place][2], g_place_colors[place][3], 800.0, 0.0, ANIM_FUNC_SLOWER);
	AnimColor(g_captions[picture], g_caption_color[0], g_caption_color[1], g_caption_color[2],
			g_place_colors[place][3], 800.0, 0.0, ANIM_FUNC_SLOWER);
}

// When it is loaded, or it will never be
/* @line 949 */
fade_in_image(picture, failed)
{
	new place;

	place = g_order[picture];
	if(0 == g_image_state[picture] && 0 == failed)
	{
		AnimColor(g_images[picture], g_place_colors[place][0], g_place_colors[place][1], g_place_colors[place][2], g_place_colors[place][3], 800.0, 0.0, ANIM_FUNC_SLOWER);
		AnimColor(g_shadows[picture], g_shadow_color[0], g_shadow_color[1], g_shadow_color[2], g_shadow_color[3], 200.0, 600.0, ANIM_FUNC_SLOWER);
	}
	else if(failed == 1)
	{
		AnimColor(g_images[picture], g_place_colors[place][0], g_place_colors[place][1], g_place_colors[place][2], g_place_colors[place][3], 800.0, 0.0, ANIM_FUNC_SLOWER);
		AnimColor(g_shadows[picture], g_shadow_color[0], g_shadow_color[1], g_shadow_color[2], g_shadow_color[3],
				200.0, 600.0, ANIM_FUNC_SLOWER);
	}
}

// The notes before a download, with the cursor on "no"
/* @line 973 */
open_notes()
{
	new Float:x, Float:y, Float:z;

	g_notes_open = 1;
	g_answer = 1;
	fade_out_pictures(800.0, 0);
	fade_in_text(800.0);
	SetScale(g_notes, 1.0, 1.0, 1.0);
	SetPos(g_notes, 0.0, 0.0, 0.0, 0);
	AnimColor(g_notes, 1.0, 1.0, 1.0, 1.0, 800.0, 0.0, ANIM_FUNC_LINEAR);
	AnimColor(g_button, 1.0, 1.0, 1.0, 0.0, 500.0, 0.0, ANIM_FUNC_LINEAR);
	AnimColor(g_button_glows[0], g_glow_color[0], g_glow_color[1], g_glow_color[2], 0.0, 500.0, 0.0,
			ANIM_FUNC_LINEAR);
	for(new i; i < 2; i++)
	{
		SetColor(g_answers[i], g_answer_color[0], g_answer_color[1], g_answer_color[2], 0.0);
		AnimColor(g_answers[i], g_answer_color[0], g_answer_color[1], g_answer_color[2], g_answer_color[3], 800.0, 0.0, ANIM_FUNC_LINEAR);
		Show(g_answers[i]);
	}
	GetPos(g_answers[g_answer], x, y, z, 0);
	Show(g_button_glows[1]);
	SetPos(g_button_glows[1], x, y, 1.0 + z, 0);
	SetColor(g_button_glows[1], g_glow_color[0], g_glow_color[1], g_glow_color[2], 0.0);
	g_button_glow_on = 0;
	reset_glow();
	wait_anim(g_notes, ANIM_COLOR);
}

/* @line 1008 */
close_notes()
{
	new Float:x, Float:y, Float:z;
	new timer;

	g_notes_open = 0;
	fade_out_text(600.0);
	AnimScale(g_notes, 1.0, 0.0, 1.0, 400.0, 300.0, ANIM_FUNC_LINEAR);
	AnimColor(g_notes, 1.0, 1.0, 1.0, 0.0, 400.0, 300.0, ANIM_FUNC_LINEAR);
	GetPos(g_notes, x, y, z, 0);
	AnimMoveLine(g_notes, x, 800.0 + y, z, 800.0, 400.0, ANIM_FUNC_LINEAR);

	AnimColor(g_answers[0], g_answer_color[0], g_answer_color[1], g_answer_color[2], 0.0, 300.0, 0.0, ANIM_FUNC_LINEAR);
	AnimColor(g_answers[1], g_answer_color[0], g_answer_color[1], g_answer_color[2], 0.0, 300.0, 0.0, ANIM_FUNC_LINEAR);
	AnimColor(g_button_glows[1], g_glow_color[0], g_glow_color[1], g_glow_color[2], 0.0, 300.0, 0.0,
			ANIM_FUNC_LINEAR);

	timer = CreateNull(g_root);
	AnimMoveLine(timer, 0.0, 0.0, 0.0, 400.0, 0.0, ANIM_FUNC_LINEAR); // for the sound


	for(;;)
	{


		if(IsValidObject(timer))
		{
			if(ANIM_DONE == AnimGetState(timer, ANIM_MOVE))
			{
				bg_play_se(PSE_PANEL, 96);
				Destroy(timer);
			}
		}
		if(ANIM_DONE == AnimGetState(g_notes, ANIM_COLOR))
		{
			break;
		}
		sleep;
	}
}

// The Download element with the number of the picture
/* @line 1055 */
download_picture()
{
	new id[64];

	sprintf(id, "pct_%02d", g_first);

	new node = domFindTag(domRoot(), "Download", id, 0);
	open_download(node);
}

/* @line 1072 */
wait_anim(obj, anim)
{
	for(;;)
	{
		if(ANIM_DONE == AnimGetState(obj, anim))
		{
			break;
		}
		sleep;
	}
}
