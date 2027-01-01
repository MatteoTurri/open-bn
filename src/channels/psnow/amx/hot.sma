// amx/hot.bnx: Small 1.8.4, sc -d1 -t0 -\ -C+ -P+ -;+ KIT=6
// The page of a title: its picture, some words about it, and a crystal with three buttons

#include <bn>
#pragma dynamic 3072
/* @files 1 */
#include "background.inc"
#include "image.inc"
#include "bgm.inc"

// The sides of the crystal
const BTN_COLLECTION = 0;
const BTN_TITLE = 1;
const BTN_RIGHTS = 2;
const BTN_MAX = 3;

const TITLE_MAX = 2; // lines
const INFO_MAX = 5;

new g_buttons[BTN_MAX];
new g_button_backs[BTN_MAX]; // only under the texts
new g_button_on[BTN_MAX];
new Float:g_line_height = 18.0;
new Float:g_text_time = 500.0; // in ms
new Float:g_text_delay = 400.0; // of the first line
new Float:g_text_next = 280.0; // from a line to the next one
new Float:g_text_pos[3] = {-280.0, -26.0, 1.0};
new g_title_labels[TITLE_MAX];
new g_info_labels[INFO_MAX];
new g_sticker;
new g_has_sticker;
new Float:g_sticker_x;
new Float:g_sticker_y;
new g_cero;
new g_has_cero; // not read
new g_title_glow;
new Float:g_title_glow_pos[3] = {170.0, 300.0};
new Float:g_crystal_color[4] = {0.0, 0.5, 1.0, 0.4};
new Float:g_crystal_rff0 = 0.6;
new Float:g_crystal_rff1 = 0.8;
new g_crystal;
new Float:g_button_angles[BTN_MAX] = {-0.5, -2.0707963, -3.641592};
new Float:g_crystal_pos[3] = {50.0, -100.0};
public bBackTitleErrorFlg; // the picture did not load
new g_last_page;
new g_cursor_texture;
new g_cursor_glow_texture;
new g_cursor_l;
new g_cursor_r;
new g_cursor_glow_l;
new g_cursor_glow_r;
new g_glow_off;
new g_leaving;

// The picture of the title
/* @line 103 */
load_back()
{
	new url[256];
	get_tag_attr("IMG", "back_ground", "src", url, 256);
	bg_load_title_back(url);
	bBackTitleErrorFlg = GetPubVar(wndGetScene(WND_BG), "bBackTitleErrorFlg");
}

// White or black, as the picture needs
/* @line 118 */
load_logo()
{
	new color[256];
	new url[256];
	new url_black[256];
	get_tag_attr("DATA", "logo_color", "value", color, 256);
	get_tag_attr("IMG", "logo_white", "src", url, 256);
	get_tag_attr("IMG", "logo_black", "src", url_black, 256);
	// The background is light
	if(bBackTitleErrorFlg)
	{

		bg_load_title_logo(url_black);
	}


	else if(0 == strcmp(color, "black")) {
		bg_load_title_logo(url_black);
	} else {
		bg_load_title_logo(url);
	}
}

// Only if the page has it on
/* @line 160 */
create_title_glow()
{
	new enabled[256];
	get_tag_attr("IMG", "title_glow", "enabled", enabled, 256);


	if(0 != strcmp(enabled, "on")) {
		return;
	}
	new url[256];
	get_tag_attr("IMG", "title_glow", "src", url, 256);
	new loaded = load_image(g_title_glow, Disp2D(0), url);
	SetPos(g_title_glow, g_title_glow_pos[0], g_title_glow_pos[1], g_title_glow_pos[2], 0);
	SetOptionI(g_title_glow, TAG("ZSRT"), ZSORT_BACKGROUND);


	if(!loaded)
	{
		if(IsValidObject(g_title_glow)) {
			Destroy(g_title_glow);
		}
	}
}

// A sign of the title, white or black
/* @line 190 */
create_sticker()
{
	new url[256];
	get_tag_attr("IMG", "sticker", "src", url, 256);

	new enabled[256];
	get_tag_attr("DATA", "sticker", "enabled", enabled, 256);

	new color[256];
	get_tag_attr("DATA", "sticker", "value", color, 256);

	if(0 == strcmp(color, "white")) {
		get_tag_attr("IMG", "sticker_white", "src", url, 256);
	} else {
		get_tag_attr("IMG", "sticker_black", "src", url, 256);
	}

	if(0 == strcmp(enabled, "on"))
	{
		if(load_image(g_sticker, Scene(0), url)) { // it is shown only if it loads
			g_has_sticker = 1;
		} else {
			g_has_sticker = 0;
		}
		Hide(g_sticker);
		// Unless the page has its place
		g_sticker_x = -140.0;
		g_sticker_y = -100.0;

		new x[256];
		get_tag_attr("DATA", "sticker", "x", x, 256);
		if(0 != strlen(x)) {
			g_sticker_x = atof(x);
		}
		new y[256];
		get_tag_attr("DATA", "sticker", "y", y, 256);
		if(0 != strlen(y)) {
			g_sticker_y = atof(y);
		}
		SetPos(g_sticker, g_sticker_x, g_sticker_y, 100.0, 0);
		SetColor(g_sticker, 1.0, 1.0, 1.0, 0.0);
		SetOptionI(g_sticker, TAG("ZSRT"), ZSORT_OVERLAY);
		return;
	}
	g_has_sticker = 0;
}

// The mark of the age rating
/* @line 243 */
create_cero()
{
	new enabled[256];
	get_tag_attr("DATA", "CERO", "enabled", enabled, 256);


	if(0 == strcmp(enabled, "on"))
	{

		new value[256];

		get_tag_attr("DATA", "CERO", "value", value, 256);


		new rating = atoi(value);

		new url[256];
		get_group_tag_attr("IMG", "CERO_IMG", rating, "src", url, 256);

		if(load_image(g_cero, Scene(0), url)) {
			g_has_cero = 1;
		} else
			g_has_cero = 0;
		Hide(g_cero);

		new Float:cx = -205.0; // unless the page has them
		new Float:cy = -105.0;
		new Float:size = 1.0;
		new x[256];
		get_tag_attr("DATA", "CERO", "x", x, 256);
		if(0 != strlen(x)) {
			cx = atof(x);
		}
		new y[256];
		get_tag_attr("DATA", "CERO", "y", y, 256);
		if(0 != strlen(y)) {
			cy = atof(y);
		}
		new scale[256];
		get_tag_attr("DATA", "CERO", "scale", scale, 256);
		if(0 != strlen(scale)) {
			size = atof(scale);
		}
		SetPos(g_cero, cx, cy, 100.0, 0);
		SetScale(g_cero, size, size, size);
		SetColor(g_cero, 1.0, 1.0, 1.0, 0.0);
		SetOptionI(g_cero, TAG("ZSRT"), ZSORT_OVERLAY);


		// The sticker makes room
		if(IsValidObject(g_sticker))
		{
			new Float:pos[3];
			GetPos(g_sticker, pos[0], pos[1], pos[2], 0);
			SetPos(g_sticker, 50 + pos[0], pos[1], pos[2], 0);
		}
	}
	g_has_cero = 0;
}

// One at each side of the crystal, each with a glow
/* @line 309 */
create_cursors()
{
	new width;
	new height;
	new url[256];
	get_tag_attr("IMG", "cursol", "src", url, 256);
	g_cursor_texture = load_kept_texture(url, 256, 256);

	width = imgTexOrgWidth();
	height = imgTexOrgHeight();

	// The left one
	g_cursor_l = CreatePlane(Scene(0));
	SetTexture(g_cursor_l, g_cursor_texture, 0);
	SetLocalScale(g_cursor_l, 0.0 + width, 0.0 + height, 1.0);
	SetRot(g_cursor_l, 0.0, 0.0, 0.5 * g_pi, 0, 0);

	// And the right one
	g_cursor_r = CreatePlane(Scene(0));
	SetTexture(g_cursor_r, g_cursor_texture, 0);
	SetLocalScale(g_cursor_r, 0.0 + width, 0.0 + height, 1.0);
	SetRot(g_cursor_r, 0.0, 0.0, 0.5 * -g_pi, 0, 0);

	SetColor(g_cursor_l, 1.0, 1.0, 1.0, 0.0);
	SetColor(g_cursor_r, 1.0, 1.0, 1.0, 0.0);
	// The glows
	get_tag_attr("IMG", "cursol_glow", "src", url, 256);
	g_cursor_glow_texture = load_kept_texture(url, 256, 256);
	width = imgTexOrgWidth();
	height = imgTexOrgHeight();


	g_cursor_glow_l = CreatePlane(g_cursor_l);
	SetLocalScale(g_cursor_glow_l, 0.0 + width, 0.0 + height, 1.0);
	SetTexture(g_cursor_glow_l, g_cursor_glow_texture, 0);
	SetPos(g_cursor_glow_l, 0.0, 0.0, 0.1, 0);
	SetColor(g_cursor_glow_l, 1.0, 1.0, 1.0, 0.0);

	g_cursor_glow_r = CreatePlane(g_cursor_r);
	SetLocalScale(g_cursor_glow_r, 0.0 + width, 0.0 + height, 1.0);
	SetTexture(g_cursor_glow_r, g_cursor_glow_texture, 0);
	SetPos(g_cursor_glow_r, 0.0, 0.0, 0.1, 0);
	SetColor(g_cursor_glow_r, 1.0, 1.0, 1.0, 0.0);
}

/* @line 361 */
fade_in_sticker()
{
	if(g_has_sticker)
	{
		Show(g_sticker);
		AnimColor(g_sticker, 1.0, 1.0, 1.0, 1.0, 1500.0, 2000.0, ANIM_FUNC_LINEAR);
	}
}

/* @line 376 */
fade_out_sticker()
{
	if(g_has_sticker) {
		AnimColor(g_sticker, 1.0, 1.0, 1.0, 0.0, 1000.0, 0.0, ANIM_FUNC_LINEAR);
	}
}

/* @line 388 */
fade_in_cero()
{
	if(IsValidObject(g_cero))
	{
		Show(g_cero);
		AnimColor(g_cero, 1.0, 1.0, 1.0, 1.0, 1500.0, 2000.0, ANIM_FUNC_LINEAR);
	}
}

/* @line 403 */
fade_out_cero()
{
	if(IsValidObject(g_cero))
	{
		AnimColor(g_cero, 1.0, 1.0, 1.0, 0.0, 1000.0, 0.0, ANIM_FUNC_LINEAR);
	}
}

// From the list of the titles: the crystal comes down from the left
/* @line 431 */
open_page()
{
	bg_fade_out_white();
	bg_fade_in_title_back();


	Show(g_crystal);
	SetPos(g_crystal, -250.0, 200.0, 0.0, 0);
	AnimMoveLine(g_crystal, -150.0, 0.0, 0.0, 2000.0, 0.0, ANIM_FUNC_SLOWER);

	wait_ms(1000);








	AnimMoveHermite(g_crystal, g_crystal_pos[0], g_crystal_pos[1], g_crystal_pos[2], 2000.0, 0.0,
			ANIM_FUNC_EXPONENT, 0.5);

	fade_in_texts();
	fade_in_sticker();
	fade_in_cero();
	fade_in_title_glow();


	new timer = CreateNull(Scene(0));
	AnimTimerManager(timer, 5000.0, 0.0, ANIM_FUNC_LINEAR);
	while(AnimDoTimer(timer, ANIM_TIMER) <= 0.9) {
		sleep;
	}
}

// From a page of the title: the crystal comes from the right
/* @line 472 */
open_page_again()
{
	Show(g_crystal);
	SetPos(g_crystal, 500.0, 200.0, 0.0, 0);
	AnimMoveLine(g_crystal, g_crystal_pos[0], g_crystal_pos[1], g_crystal_pos[2], 1000.0, 0.0, ANIM_FUNC_EXPONENT);

	fade_in_texts();
	fade_in_sticker();
	fade_in_cero();
	fade_in_title_glow();


	new timer = CreateNull(Scene(0));
	AnimTimerManager(timer, 5000.0, 0.0, ANIM_FUNC_LINEAR);
	while(AnimDoTimer(timer, ANIM_TIMER) <= 0.9) {
		sleep;
	}
}

// The first two lines, in the first font
/* @line 496 */
create_title_texts()
{
	new size[128];
	new color[128];
	get_group_tag_attr("FONT", "font_param", 0, "size", size, 128);
	get_group_tag_attr("FONT", "font_param", 0, "color", color, 128);

	new font_size = atoi(size);
	new Float:rgba[4];

	new part[16];

	// Four numbers of three digits
	for(new i; i < 4; i++)
	{
		for(new j; j < 4; j++)
		{
			part{j} = color{i * 4 + j};
			if(j == 3) { part{j} = 0; }
		}
		rgba[i] = 1.0 * atoi(part);
		rgba[i] /= 255.0;
	}



	new text[256];
	for(new k; k < TITLE_MAX; k++)
	{
		get_group_tag_attr("TEXT", "title_info", k, "value", text, 256);
		g_title_labels[k] = CreateLabel(Scene(0));

		SetOptionI(g_title_labels[k], TAG("VALN"), 0); // as ALIGN_BASELINE
		SetOptionI(g_title_labels[k], TAG("HALN"), ALIGN_LEFT);
		SetOptionS(g_title_labels[k], TAG("UTF8"), text);
		SetColor(g_title_labels[k], rgba[0], rgba[1], rgba[2], 0.0);
		SetOptionI(g_title_labels[k], TAG("FSIZ"), font_size);
		SetPos(g_title_labels[k], g_text_pos[0], g_text_pos[1] - g_line_height * k, g_text_pos[2], 0);
		SetOptionI(g_title_labels[k], TAG("ZSRT"), ZSORT_OVERLAY);
	}
}

// The other lines, in the second font
/* @line 544 */
create_info_texts()
{
	new size[128];
	new color[128];
	get_group_tag_attr("FONT", "font_param", 1, "size", size, 128);
	get_group_tag_attr("FONT", "font_param", 1, "color", color, 128);

	new font_size = atoi(size);
	new Float:rgba[4];

	new part[16];

	// Four numbers of three digits
	for(new i; i < 4; i++)
	{
		for(new j; j < 4; j++)
		{
			part{j} = color{i * 4 + j};
			if(j == 3) { part{j} = 0; }
		}
		rgba[i] = 1.0 * atoi(part);
		rgba[i] /= 255.0;
	}

	new text[256];
	new count;
	for(new k; k < INFO_MAX; k++)
	{
		if(get_group_tag_attr("TEXT", "title_info", k + 2, "value", text, 256)) // the empty ones are left out
		{
			if(strlen(text) > 0)
			{
				g_info_labels[k] = CreateLabel(Scene(0));

				SetOptionI(g_info_labels[k], TAG("VALN"), 0); // as ALIGN_BASELINE
				SetOptionI(g_info_labels[k], TAG("HALN"), ALIGN_LEFT);
				SetOptionS(g_info_labels[k], TAG("UTF8"), text);
				SetColor(g_info_labels[k], rgba[0], rgba[1], rgba[2], 0.0);
				SetOptionI(g_info_labels[k], TAG("FSIZ"), font_size);



				SetPos(g_info_labels[k], g_text_pos[0], g_text_pos[1] - g_line_height * (count + 2),
						g_text_pos[2], 0);
				SetOptionI(g_info_labels[k], TAG("ZSRT"), ZSORT_OVERLAY);
				count++;
			}
		}
	}

	// The lines over the third one
	count = count - 3;
	if(count > 0) // all the texts go up
	{
		for(new n; n < TITLE_MAX; n++)
		{
			if(IsValidObject(g_title_labels[n]))
			{
				new Float:pos[3];
				GetPos(g_title_labels[n], pos[0], pos[1], pos[2], 0);
				pos[1] += 18.0 * count;
				SetPos(g_title_labels[n], pos[0], pos[1], pos[2], 0);
			}
		}
		for(new m; m < INFO_MAX; m++)
		{
			if(IsValidObject(g_info_labels[m]))
			{
				new Float:pos2[3];
				GetPos(g_info_labels[m], pos2[0], pos2[1], pos2[2], 0);
				pos2[1] += 18.0 * count;
				SetPos(g_info_labels[m], pos2[0], pos2[1], pos2[2], 0);
			}
		}
	}
}

/* @line 630 */
fade_in_title_glow()
{
	if(IsValidObject(g_title_glow)) {
		AnimColor(g_title_glow, 1.0, 1.0, 1.0, 1.0, 1000.0, 0.0, ANIM_FUNC_LINEAR);
	}
}

/* @line 643 */
fade_out_title_glow()
{
	if(IsValidObject(g_title_glow)) {
		AnimColor(g_title_glow, 1.0, 1.0, 1.0, 0.0, 1000.0, 0.0, ANIM_FUNC_LINEAR);
	}
}

// One after the other
/* @line 656 */
fade_in_texts()
{
	new labels[TITLE_MAX + INFO_MAX];
	new count;
	for(new i; i < TITLE_MAX; i++)
	{
		labels[count] = g_title_labels[i];
		count++;
	}
	for(new j; j < INFO_MAX; j++)
	{
		labels[count] = g_info_labels[j];
		count++;
	}
	// Black on the light background
	if(bBackTitleErrorFlg)
	{

		for(new k; k < TITLE_MAX + INFO_MAX; k++)
		{
			if(IsValidObject(labels[k]))
			{
				Show(labels[k]);
				SetColor(labels[k], 0.0, 0.0, 0.0, 0.0);
				AnimColor(labels[k], 0.0, 0.0, 0.0, 1.0, g_text_time, g_text_delay + g_text_next * k, ANIM_FUNC_LINEAR); }
		}
	}
	else
	{
		new Float:color[4];
		for(new n; n < TITLE_MAX + INFO_MAX; n++)
		{
			if(IsValidObject(labels[n]))
			{
				Show(labels[n]);
				GetColor(labels[n], color[0], color[1], color[2], color[3]);
				AnimColor(labels[n], color[0], color[1], color[2], 1.0, g_text_time,
						g_text_delay + g_text_next * n, ANIM_FUNC_LINEAR);
			}
		}
	}
}

/* @line 705 */
fade_out_texts()
{
	new labels[TITLE_MAX + INFO_MAX];
	new count;
	for(new i; i < TITLE_MAX; i++)
	{
		labels[count] = g_title_labels[i];
		count++;
	}
	for(new j; j < INFO_MAX; j++)
	{
		labels[count] = g_info_labels[j];
		count++;
	}

	new Float:color[4];
	for(new k; k < TITLE_MAX + INFO_MAX; k++)
	{
		if(IsValidObject(labels[k]))
		{
			GetColor(labels[k], color[0], color[1], color[2], color[3]);
			AnimColor(labels[k], color[0], color[1], color[2], 0.0, 1000.0, 0.0, ANIM_FUNC_LINEAR);
		}
	}
}

// Each title has its own
/* @line 738 */
play_title_bgm()
{
	new bd[256];
	new hd[256];
	new sq[256];

	get_tag_attr("BGM", "bgm", "bd", bd, 256);
	get_tag_attr("BGM", "bgm", "hd", hd, 256);
	get_tag_attr("BGM", "bgm", "sq", sq, 256);


	if(0 != strlen(bd) && 0 != strlen(hd) && 0 != strlen(sq)) {
		play_bgm(bd, hd, sq);
	}
}

// On three sides of the crystal
/* @line 759 */
create_buttons()
{
	new url_title[256];
	new url_collection[256];
	new url_right[256];
	get_tag_attr("IMG", "btn_title", "src", url_title, 256);
	get_tag_attr("IMG", "btn_tokuten", "src", url_collection, 256);
	get_tag_attr("IMG", "btn_right", "src", url_right, 256);


	new enabled[256];
	get_tag_attr("IMG", "btn_title", "enabled", enabled, 256);
	if(0 == strcmp(enabled, "on")) {
		g_button_on[BTN_TITLE] = 1;
	} else {
		g_button_on[BTN_TITLE] = 0;
	}
	get_tag_attr("IMG", "btn_tokuten", "enabled", enabled, 256);
	if(0 == strcmp(enabled, "on")) {
		g_button_on[BTN_COLLECTION] = 1;
	} else {
		g_button_on[BTN_COLLECTION] = 0;
	}
	get_tag_attr("IMG", "btn_right", "enabled", enabled, 256);
	if(0 == strcmp(enabled, "on")) {
		g_button_on[BTN_RIGHTS] = 1;
	} else {
		g_button_on[BTN_RIGHTS] = 0;
	}
	new failed;
	if(!load_image(g_buttons[BTN_COLLECTION], g_crystal, url_collection)) { failed = 1; }
	if(!load_image(g_buttons[BTN_TITLE], g_crystal, url_title)) { failed = 1; }
	if(!load_image(g_buttons[BTN_RIGHTS], g_crystal, url_right)) { failed = 1; }


	SetScale(g_buttons[BTN_COLLECTION], 0.7, 0.7, 1.0);
	SetScale(g_buttons[BTN_TITLE], 0.7, 0.7, 1.0);
	SetScale(g_buttons[BTN_RIGHTS], 0.7, 0.7, 1.0);

	// Texts, if one does not load
	if(failed)
	{
		Destroy(g_buttons[BTN_COLLECTION]);
		Destroy(g_buttons[BTN_TITLE]);
		Destroy(g_buttons[BTN_RIGHTS]);


		g_buttons[BTN_COLLECTION] = CreateLabel(g_crystal);

		SetOptionI(g_buttons[BTN_COLLECTION], TAG("VALN"), ALIGN_CENTER);
		SetOptionI(g_buttons[BTN_COLLECTION], TAG("HALN"), ALIGN_CENTER);
		SetOptionS(g_buttons[BTN_COLLECTION], TAG("UTF8"), "COLLECTION");
		SetColor(g_buttons[BTN_COLLECTION], 0.0, 0.0, 1.0, 0.0);
		SetOptionI(g_buttons[BTN_COLLECTION], TAG("FSIZ"), 10);


		g_buttons[BTN_TITLE] = CreateLabel(g_crystal);

		SetOptionI(g_buttons[BTN_TITLE], TAG("VALN"), ALIGN_CENTER);
		SetOptionI(g_buttons[BTN_TITLE], TAG("HALN"), ALIGN_CENTER);
		SetOptionS(g_buttons[BTN_TITLE], TAG("UTF8"), "TAITLE INFO");
		SetColor(g_buttons[BTN_TITLE], 0.0, 0.0, 1.0, 0.0);
		SetOptionI(g_buttons[BTN_TITLE], TAG("FSIZ"), 10);


		g_buttons[BTN_RIGHTS] = CreateLabel(g_crystal);

		SetOptionI(g_buttons[BTN_RIGHTS], TAG("VALN"), ALIGN_CENTER);
		SetOptionI(g_buttons[BTN_RIGHTS], TAG("HALN"), ALIGN_CENTER);
		SetOptionS(g_buttons[BTN_RIGHTS], TAG("UTF8"), "COPY RIGHT");
		SetColor(g_buttons[BTN_RIGHTS], 0.0, 0.0, 1.0, 0.0);
		SetOptionI(g_buttons[BTN_RIGHTS], TAG("FSIZ"), 10);



		g_button_backs[BTN_COLLECTION] = CreatePlane(g_buttons[BTN_COLLECTION]);
		g_button_backs[BTN_TITLE] = CreatePlane(g_buttons[BTN_TITLE]);
		g_button_backs[BTN_RIGHTS] = CreatePlane(g_buttons[BTN_RIGHTS]);

		SetPos(g_button_backs[BTN_COLLECTION], 0.0, 0.0, -1.0, 0);
		SetPos(g_button_backs[BTN_TITLE], 0.0, 0.0, -1.0, 0);
		SetPos(g_button_backs[BTN_RIGHTS], 0.0, 0.0, -1.0, 0);

		SetLocalScale(g_button_backs[BTN_COLLECTION], 100.0, 17.0, 1.0);
		SetLocalScale(g_button_backs[BTN_TITLE], 100.0, 17.0, 1.0);
		SetLocalScale(g_button_backs[BTN_RIGHTS], 100.0, 17.0, 1.0);

		SetColor(g_button_backs[BTN_COLLECTION], 0.0, 0.0, 0.9, 0.0);
		SetColor(g_button_backs[BTN_TITLE], 0.0, 0.0, 0.9, 0.0);
		SetColor(g_button_backs[BTN_RIGHTS], 0.0, 0.0, 0.9, 0.0);
	}
	// In front, right and behind
	SetPos(g_buttons[BTN_COLLECTION], 0.0, 0.0, 60.0, 0);
	SetPos(g_buttons[BTN_TITLE], 60.0, 0.0, 0.0, 0);
	SetPos(g_buttons[BTN_RIGHTS], 0.0, 0.0, -60.0, 0);

	SetRot(g_buttons[BTN_COLLECTION], 0.0, 0.0, 0.0, 0, 0);
	SetRot(g_buttons[BTN_TITLE], 0.0, 0.5 * g_pi, 0.0, 0, 0);
	SetRot(g_buttons[BTN_RIGHTS], 0.0, g_pi, 0.0, 0, 0);

	SetColor(g_buttons[BTN_COLLECTION], 1.0, 1.0, 1.0, 0.0);
	SetColor(g_buttons[BTN_TITLE], 1.0, 1.0, 1.0, 0.0);
	SetColor(g_buttons[BTN_RIGHTS], 1.0, 1.0, 1.0, 0.0);
}

/* @line 870 */
show_buttons()
{
	update_buttons();
}

/* @line 881 */
fade_out_buttons()
{
	for(new i; i < BTN_MAX; i++)
	{
		AnimColor(g_buttons[i], 1.0, 1.0, 1.0, 0.0, 1000.0, 0.0, ANIM_FUNC_LINEAR);
	}
}

/* @line 895 */
fade_out_cursors()
{
	AnimColor(g_cursor_l, 1.0, 1.0, 1.0, 0.0, 1000.0, 0.0, ANIM_FUNC_LINEAR);
	AnimColor(g_cursor_r, 1.0, 1.0, 1.0, 0.0, 1000.0, 0.0, ANIM_FUNC_LINEAR);

	AnimColor(g_cursor_glow_l, 1.0, 1.0, 1.0, 0.0, 1000.0, 0.0, ANIM_FUNC_LINEAR);
	AnimColor(g_cursor_glow_r, 1.0, 1.0, 1.0, 0.0, 1000.0, 0.0, ANIM_FUNC_LINEAR);
}

// The one in front is seen, less if it is off
/* @line 910 */
update_buttons()
{
	new button = bg_get_button();
	for(new i; i < BTN_MAX; i++)
	{
		if(i == button)
		{
			if(g_button_on[i])
			{
				AnimColor(g_buttons[i], 1.0, 1.0, 1.0, 1.0, 500.0, 0.0, ANIM_FUNC_LINEAR);
				if(IsValidObject(g_button_backs[i])) {
					AnimColor(g_button_backs[i], 0.0, 0.0, 1.0, 1.0, 500.0, 0.0, ANIM_FUNC_LINEAR);
				}
			}
			else {
				AnimColor(g_buttons[i], 1.0, 1.0, 1.0, 0.2, 500.0, 0.0, ANIM_FUNC_LINEAR);
				if(IsValidObject(g_button_backs[i])) {
					AnimColor(g_button_backs[i], 0.0, 0.0, 1.0, 0.2, 500.0, 0.0, ANIM_FUNC_LINEAR); } }
		}
		else
		{
			AnimColor(g_buttons[i], 1.0, 1.0, 1.0, 0.0, 500.0, 0.0, ANIM_FUNC_LINEAR);
			if(IsValidObject(g_button_backs[i])) {
				AnimColor(g_button_backs[i], 0.0, 0.0, 1.0, 0.0, 500.0, 0.0, ANIM_FUNC_LINEAR);
			}
		}
	}
	// The first and the last one have one cursor
	switch(button)
	{
		case BTN_COLLECTION:
		{
			AnimColor(g_cursor_l, 1.0, 1.0, 1.0, 0.0, 500.0, 0.0, ANIM_FUNC_LINEAR);
			AnimColor(g_cursor_r, 1.0, 1.0, 1.0, 1.0, 500.0, 0.0, ANIM_FUNC_LINEAR);
			Hide(g_cursor_glow_l);
			Show(g_cursor_glow_r);
		}
		case BTN_TITLE:
		{

			AnimColor(g_cursor_l, 1.0, 1.0, 1.0, 1.0, 500.0, 0.0, ANIM_FUNC_LINEAR);
			AnimColor(g_cursor_r, 1.0, 1.0, 1.0, 1.0, 500.0, 0.0, ANIM_FUNC_LINEAR);
			Show(g_cursor_glow_l);
			Show(g_cursor_glow_r);
		}
		case BTN_RIGHTS:
		{

			AnimColor(g_cursor_l, 1.0, 1.0, 1.0, 1.0, 500.0, 0.0, ANIM_FUNC_LINEAR);
			AnimColor(g_cursor_r, 1.0, 1.0, 1.0, 0.0, 500.0, 0.0, ANIM_FUNC_LINEAR);
			Show(g_cursor_glow_l);
			Hide(g_cursor_glow_r);
		}
	}
}

/* @line 974 */
create_crystal()
{
	g_crystal = CreateCrystal(Scene(0));
	Hide(g_crystal);
	SetLocalScale(g_crystal, 70.0, 70.0, 70.0);


	SetRot(g_crystal, 0.0, g_button_angles[bg_get_button()], 0.0, 0, 0);











	SetColor(g_crystal, g_crystal_color[0], g_crystal_color[1], g_crystal_color[2], g_crystal_color[3]);
	SetOptionF(g_crystal, TAG("RFF0"), g_crystal_rff0); // the refraction
	SetOptionF(g_crystal, TAG("RFF1"), g_crystal_rff1);
}

// The crystal turns
/* @line 1006 */
next_button()
{
	new button = bg_get_button();
	if(button >= BTN_RIGHTS) {
		return;
	}
	bg_play_se(PSE_CRYSTAL, 96);

	button++;
	bg_set_button(button);
	AnimRotate(g_crystal, 0.0, g_button_angles[button], 0.0, 500.0, 0.0, ANIM_FUNC_EXPONENT, 0);
	update_buttons();

	new timer = CreateNull(Scene(0));
	AnimTimerManager(timer, 1000.0, 0.0, ANIM_FUNC_LINEAR);
	while(AnimDoTimer(timer, ANIM_TIMER) < 0.9)
	{
		float_crystal();
		sleep;
	}
}

/* @line 1035 */
prev_button()
{
	new button = bg_get_button();
	if(button <= BTN_COLLECTION) {
		return;
	}
	bg_play_se(PSE_CRYSTAL, 96);

	button--;
	bg_set_button(button);

	new Float:rot[3];
	GetRot(g_crystal, rot[0], rot[1], rot[2], Scene(0), 0);
	rot[1] -= 0.5 * g_pi; // not read
	AnimRotate(g_crystal, 0.0, g_button_angles[button], 0.0, 500.0, 0.0, ANIM_FUNC_EXPONENT, 0);
	update_buttons();

	new timer = CreateNull(Scene(0));
	AnimTimerManager(timer, 1000.0, 0.0, ANIM_FUNC_LINEAR);
	while(AnimDoTimer(timer, ANIM_TIMER) < 0.9)
	{
		float_crystal();
		sleep;
	}
}

// It moves slowly around its place, and the cursors with it
/* @line 1067 */
float_crystal()
{
	static Float:phase_y;
	static Float:phase_x;
	new Float:y = g_crystal_pos[1] + 10.0 * sin(phase_y);
	new Float:x = g_crystal_pos[0] + 10.0 * sin(phase_x);
	SetPos(g_crystal, x, y, g_crystal_pos[2], Scene(0));
	phase_x = 0.025 + phase_x;
	phase_y = 0.05 + phase_y;



	new Float:pos[3];
	GetPos(g_crystal, pos[0], pos[1], pos[2], 0);

	SetPos(g_cursor_l, pos[0] - 90.0, pos[1], pos[2], Scene(0));
	SetPos(g_cursor_r, 90.0 + pos[0], pos[1], pos[2], Scene(0));

	// The glows blink
	if(!g_leaving)
	{
		if(ANIM_DONE == AnimGetState(g_cursor_glow_l, ANIM_COLOR))
		{
			g_glow_off = g_glow_off ^ 1;
			if(0 == g_glow_off)
			{
				AnimColor(g_cursor_glow_l, 1.0, 1.0, 1.0, 1.0, 600.0, 0.0, ANIM_FUNC_LINEAR);
				AnimColor(g_cursor_glow_r, 1.0, 1.0, 1.0, 1.0, 600.0, 0.0, ANIM_FUNC_LINEAR);
			} else {
				AnimColor(g_cursor_glow_l, 1.0, 1.0, 1.0, 0.0, 600.0, 0.0, ANIM_FUNC_LINEAR);
				AnimColor(g_cursor_glow_r, 1.0, 1.0, 1.0, 0.0, 600.0, 0.0, ANIM_FUNC_LINEAR);
			}
		}
	}
}

// To the page of the button in front, if it is on
/* @line 1109 */
open_button_page()
{
	printf("NextPage\n");

	new button = bg_get_button();


	if(!g_button_on[button]) {
		return;
	}
	g_leaving = 1;

	sndSePlay(SE_DECIDE);
	leave_page();

	switch(button)
	{
		case BTN_TITLE:
		{
			open_link("LINKS", "link_00");
		}
		case BTN_COLLECTION:
		{

			open_link("LINKS", "link_01");
		}
		case BTN_RIGHTS:
		{

			open_link("LINKS", "link_02");
		}
	}
}

// To the list, at the genre of this title
/* @line 1151 */
go_back()
{
	printf("PreviewPage\n");



	g_leaving = 1;

	sndSePlay(SE_CANCEL);
	fade_out_page();




	bg_release_title_back();


	new genre[256];
	get_tag_attr("LINK", "link_back", "genru", genre, 256);

	new args[256];
	sprintf(args, "MENU_GROUP=%s", genre);

	printf("PARAM=%s", args);
	new url[256];
	get_tag_attr("LINK", "link_back", "href", url, 256);
	xmlLoadStart(url, "PS NOW", args, XMLLOAD_MAIN);
	wait_xml_load();
}

/* @line 1203 */
open_link(name[], id[])
{
	new url[256];
	get_tag_attr("LINK", id, "href", url, 256);
	xmlLoadStart(url, name, _, XMLLOAD_MAIN);
	wait_xml_load();
}

// Everything goes out
/* @line 1219 */
fade_out_page()
{
	fade_out_texts();
	fade_out_buttons();
	fade_out_crystal();
	bg_fade_out_title_back();
	fade_out_sticker();
	fade_out_cero();
	fade_out_cursors();
	fade_out_title_glow();


	new timer = CreateNull(Scene(0));
	AnimTimerManager(timer, 5000.0, 0.0, ANIM_FUNC_LINEAR);
	while(AnimDoTimer(timer, ANIM_TIMER) <= 0.9)
	{
		float_crystal();
		sleep;
	}
}

// The crystal flies away, the picture stays
/* @line 1247 */
leave_page()
{
	fade_out_texts();
	fade_out_buttons();
	move_crystal_away();
	fade_out_sticker();
	fade_out_cero();

	fade_out_cursors();
	fade_out_title_glow();


	new timer = CreateNull(Scene(0));
	AnimTimerManager(timer, 5000.0, 0.0, ANIM_FUNC_LINEAR);
	while(AnimDoTimer(timer, ANIM_TIMER) <= 0.9)
	{



		new Float:pos[3];
		GetPos(g_crystal, pos[0], pos[1], pos[2], 0);

		SetPos(g_cursor_l, pos[0] - 90.0, pos[1], pos[2], Scene(0));
		SetPos(g_cursor_r, 90.0 + pos[0], pos[1], pos[2], Scene(0));

		sleep;
	}
}

/* @line 1282 */
move_crystal_away()
{
	AnimMoveHermite(g_crystal, 800.0, 200.0, 0.0, 2000.0, 0.0, ANIM_FUNC_FASTER, 1.0);
}

/* @line 1302 */
fade_out_crystal()
{
	AnimColor(g_crystal, g_crystal_color[0], g_crystal_color[1], g_crystal_color[2], 0.0, 1000.0, 0.0,
			ANIM_FUNC_LINEAR);
}

/* @line 1314 */
main()
{
	if(!is_bg_loaded()) {
		load_bg();
	}
	SetPos(Camera(0), 0.0, 0.0, 500.0, 0);
	LookAt(Camera(0), Scene(0), 0.0, 0.0, 0.0, 0, 0.0, 0.0, 0.0);


	g_last_page = bg_last_page();


	bg_set_page(PAGE_HOT);
	// From the list
	if(PAGE_TEXT != g_last_page)
	{
		load_back();

		create_title_glow();
		create_title_texts();
		create_info_texts();
		create_sticker();
		create_cero();
		load_logo();
		play_title_bgm();
		bg_set_button(BTN_TITLE);
		create_crystal();
		create_buttons();
		create_cursors();
		open_page();
	} else {
		create_title_glow();
		create_title_texts();
		create_info_texts();
		create_sticker();
		create_cero();
		create_cursors();
		create_crystal();
		create_buttons();
		open_page_again();
	}


	show_buttons();

	SetSystemParam(SYS_PADHELP, PADHELP_CIRCLE | PADHELP_CROSS);




	new held;
	new pressed;
	new released;
	new repeated;

	for(;;)
	{
		PadState(held, pressed, released, repeated);

		if(repeated & PAD_RIGHT) {
			next_button();
		} else if(repeated & PAD_LEFT) {
			prev_button();
		} else if(repeated & PAD_CIRCLE) {
			open_button_page();
		} else if(repeated & PAD_CROSS) {
			go_back(); }
		float_crystal();
		sleep;
	}
}
