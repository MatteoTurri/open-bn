// What a page asks the window behind it, amx/bg: textures, logo, title, stars, sounds, rings

#if defined _background_included
	#endinput
#endif
#define _background_included

// The pages, as they tell the window behind them
const PAGE_NONE = 0; // none yet
const PAGE_TOP = 1;
const PAGE_SOFTWARE = 2;
const PAGE_ACCESSORY = 3;
const PAGE_NOWHOT = 4; // the titles of the moment
const PAGE_COMSOON = 5; // the ones about to come out
const PAGE_GENRE = 6;
const PAGE_HOT = 7; // the page of a title
const PAGE_TEXT = 9; // any page of text or of pictures
const PAGE_INFORMATION = 10;
const PAGE_ACS = 11; // the list of the accessories

// The sounds of the channel
const PSE_RING = 60; // the ring turns
const PSE_RING_AWAY = 61;
const PSE_CUBES = 62;
const PSE_GENRE = 63; // the ring of the genres turns
const PSE_PANEL = 64;
const PSE_CRYSTAL = 66; // the crystal turns
const PSE_ITEMS = 67; // the items of the ring arrive
const PSE_RING_LIGHT = 69;
const PSE_NOTES = 70;
const PSE_CARD = 71;
const PSE_LOGO_SWING = 72;
const PSE_LOGO_AWAY = 73;
const PSE_LOGO_LIGHTS = 75;

new g_bg_name[] = "PS_NOW:CommonBG";

// The page tells which one it is, a PAGE_* number
/* @line 39 */
stock bg_set_page(page)
{
	new bg = wndGetScene(WND_BG);
	SendMessage(bg, TAG("PAGE"), page, 0, 0, 0);
}

// The page that was open before
/* @line 51 */
stock bg_last_page()
{
	new bg = wndGetScene(WND_BG);
	return GetPubVar(bg, "iPageCategory");
}

/* @line 63 */
stock bg_set_title_index(index)
{
	new bg = wndGetScene(WND_BG);
	SendMessage(bg, TAG("TIIN"), index, 0, 0, 0);
}

// Is the window behind the page already the one of the channel?
/* @line 87 */
stock is_bg_loaded()
{
	new name[256];
	if(!wndGetName(WND_BG, name, 256)) {
		return 0;
	}
	if(0 != strcmp(name, g_bg_name)) {
		return 0;
	}
	return 1;
}

// From the LINK bg of the page
/* @line 105 */
stock load_bg()
{
	printf("Load BG\n");
	new url[256];
	get_tag_attr("LINK", "bg", "href", url, 256);
	xmlLoadStart(url, g_bg_name, _, XMLLOAD_BG);
	wait_xml_load();
#if KIT >= 6
	printf("Load BG END\n");
#endif
}

// Are the textures of all the pages loaded?
/* @line 120 */
stock is_bg_ready()
{
	new bg = wndGetScene(WND_BG);
	return GetPubVar(bg, "bLoadStaticTexture");
}

/* @line 132 */
stock bg_ring_texture()
{
	new bg = wndGetScene(WND_BG);
	return GetPubVar(bg, "ringTexId");
}

/* @line 144 */
stock bg_particle_texture()
{
	new bg = wndGetScene(WND_BG);
	return GetPubVar(bg, "particleTexId");
}

// The two ends of the info bar
/* @line 156 */
stock bg_waku_l()
{
	new bg = wndGetScene(WND_BG);
	return GetPubVar(bg, "wakuLTexId");
}

/* @line 168 */
stock bg_waku_r()
{
	new bg = wndGetScene(WND_BG);
	return GetPubVar(bg, "wakuRTexId");
}

/* @line 180 */
stock bg_small_ring_texture()
{
	new bg = wndGetScene(WND_BG);
	return GetPubVar(bg, "ringSmallTexId");
}

/* @line 192 */
stock bg_white_out_texture()
{
	new bg = wndGetScene(WND_BG);
	return GetPubVar(bg, "whiteOutTexId");
}

// The picture of a title, over all the screen
/* @line 205 */
stock bg_load_title_back(url[])
{
	new bg = wndGetScene(WND_BG);
	SendMessageStr(bg, TAG("LDBG"), url);


	wait_message(TAG("LDFI"));
}

/* @line 220 */
stock bg_release_title_back()
{
	new bg = wndGetScene(WND_BG);
	SendMessageStr(bg, TAG("RLBG"), "");
}

// The image bg, behind the rings
/* @line 231 */
stock bg_fade_in_back()
{
	new bg = wndGetScene(WND_BG);
	SendMessageStr(bg, TAG("FIBK"), "");
}

/* @line 243 */
stock bg_fade_out_back()
{
	new bg = wndGetScene(WND_BG);
	SendMessageStr(bg, TAG("FOBK"), "");
}

// The logo after the opening
/* @line 255 */
stock bg_fade_in_first_logo()
{
	new bg = wndGetScene(WND_BG);
	SendMessage(bg, TAG("FSFI"), 0, 0, 0, 0);
}

/* @line 267 */
stock bg_fade_out_first_logo()
{
	new bg = wndGetScene(WND_BG);
	SendMessage(bg, TAG("FSFO"), 0, 0, 0, 0);
}

// place: 0 the corner, 1 the center
/* @line 279 */
stock bg_fade_in_logo(place)
{
	new bg = wndGetScene(WND_BG);
	SendMessage(bg, TAG("FIPS"), place, 0, 0, 0);
}

/* @line 291 */
stock bg_fade_out_logo(place)
{
	new bg = wndGetScene(WND_BG);
	SendMessage(bg, TAG("FOPS"), place, 0, 0, 0);
}

/* @line 304 */
stock bg_fade_in_title_back()
{
	new bg = wndGetScene(WND_BG);
	SendMessageStr(bg, TAG("FINT"), "");
}

/* @line 316 */
stock bg_fade_out_title_back()
{
	new bg = wndGetScene(WND_BG);
	SendMessageStr(bg, TAG("FOTT"), "");
}

// A white light comes near
/* @line 327 */
stock bg_white_out()
{
	new bg = wndGetScene(WND_BG);
	SendMessageStr(bg, TAG("FIWH"), "");
}

/* @line 340 */
stock bg_fade_out_white()
{
	new bg = wndGetScene(WND_BG);
	SendMessageStr(bg, TAG("FOWH"), "");
}

/* @line 351 */
stock bg_hide_white()
{
	new bg = wndGetScene(WND_BG);
	SendMessage(bg, TAG("HIWH"), 0, 0, 0, 0);
}

/* @line 364 */
stock bg_load_title_logo(url[])
{
	new bg = wndGetScene(WND_BG);
	SendMessageStr(bg, TAG("LDLG"), url);

	wait_message(TAG("LGFI"));
}

// Kept for when the page comes back
/* @line 378 */
stock bg_set_button(button)
{
	new bg = wndGetScene(WND_BG);
	SendMessage(bg, TAG("SBTN"), button, 0, 0, 0);
	wait_message(TAG("SBFI"));
}

/* @line 391 */
stock bg_get_button()
{
	new bg = wndGetScene(WND_BG);
	return GetPubVar(bg, "iSelectButton");
}

/* @line 402 */
stock bg_play_bgm()
{
	new bg = wndGetScene(WND_BG);
	SendMessage(bg, TAG("DBGM"), 0, 0, 0, 0);
}

/* @line 414 aboutpsn:409 support:409 whatsnew:409 link_00:409 link_01:409 link_02:409 */
stock bg_load_se()
{
	new bg = wndGetScene(WND_BG);
	SendMessage(bg, TAG("LDSE"), 0, 0, 0, 0);


	wait_message(TAG("SEFI"));
}

/* @line 429 aboutpsn:417 support:417 whatsnew:417 link_00:417 link_01:417 link_02:417 hot:430 */
stock bg_play_se(se, volume)
{
	new bg = wndGetScene(WND_BG);
	SendMessage(bg, TAG("PLSE"), se, volume, 0, 0);
}

// The item of each ring, for when its page comes back
/* @line 441 */
stock bg_set_top_index(index)
{
	new bg = wndGetScene(WND_BG);
	SendMessage(bg, TAG("IND1"), index, 0, 0, 0);
}

/* @line 453 */
stock bg_get_top_index()
{
	new bg = wndGetScene(WND_BG);
	return GetPubVar(bg, "iTopIndex");
}

/* @line 465 */
stock bg_set_software_index(index)
{
	new bg = wndGetScene(WND_BG);
	SendMessage(bg, TAG("IND2"), index, 0, 0, 0);
}

/* @line 477 */
stock bg_get_software_index()
{
	new bg = wndGetScene(WND_BG);
	return GetPubVar(bg, "iSoftwareIndex");
}

/* @line 489 */
stock bg_set_nowhot_index(index)
{
	new bg = wndGetScene(WND_BG);
	SendMessage(bg, TAG("IND3"), index, 0, 0, 0);
}

/* @line 501 */
stock bg_get_nowhot_index()
{
	new bg = wndGetScene(WND_BG);
	return GetPubVar(bg, "iNowhotIndex");
}

/* @line 513 */
stock bg_set_genre_index(index)
{
	new bg = wndGetScene(WND_BG);
	SendMessage(bg, TAG("IND4"), index, 0, 0, 0);
}

/* @line 525 */
stock bg_get_genre_index()
{
	new bg = wndGetScene(WND_BG);
	return GetPubVar(bg, "iGenreIndex");
}

/* @line 537 */
stock bg_set_accessory_index(index)
{
	new bg = wndGetScene(WND_BG);
	SendMessage(bg, TAG("IND5"), index, 0, 0, 0);
}

/* @line 549 */
stock bg_get_accessory_index()
{
	new bg = wndGetScene(WND_BG);
	return GetPubVar(bg, "iAccessoryIndex");
}

/* @line 561 */
stock bg_set_information_index(index)
{
	new bg = wndGetScene(WND_BG);
	SendMessage(bg, TAG("IND6"), index, 0, 0, 0);
}

/* @line 573 aboutpsn:571 support:571 whatsnew:571 */
stock bg_get_information_index()
{
	new bg = wndGetScene(WND_BG);
	return GetPubVar(bg, "iInformationIndex");
}

// The title of the page: an image, or its text
/* @line 588 aboutpsn:576 support:576 whatsnew:576 */
stock bg_create_title(x, Float:y, Float:z)
{
	new url[256];
	new title[256];
	get_tag_attr("IMG", "title_img", "src", url, 256);
	get_tag_attr("IMG", "title_img", "title", title, 256);

	new bg = wndGetScene(WND_BG);
	SendMessageStr(bg, TAG("TIT1"), url);
	SendMessageStr(bg, TAG("TIT2"), title);
	SendMessage(bg, TAG("TIT3"), x, y, z, 0);


	wait_message(TAG("TIFN"));
}

// type: 0 it comes from the left, 1 it stays there
/* @line 610 aboutpsn:598 support:598 whatsnew:598 */
stock bg_fade_in_title(type)
{
	new bg = wndGetScene(WND_BG);
	SendMessage(bg, TAG("FITL"), type, 0, 0, 0);
}

/* @line 622 aboutpsn:610 support:610 whatsnew:610 */
stock bg_fade_out_title(type)
{
	new bg = wndGetScene(WND_BG);
	SendMessage(bg, TAG("FOTL"), type, 0, 0, 0);
}

/* @line 634 */
stock bg_zoom_in()
{
	new bg = wndGetScene(WND_BG);
	SendMessage(bg, TAG("ZMIN"), 0, 0, 0, 0);
}

// type is not read
/* @line 658 */
stock bg_zoom_out(type)
{
	new bg = wndGetScene(WND_BG);
	SendMessage(bg, TAG("ZMOT"), 0, 0, 0, 0);
}

/* @line 670 */
stock bg_fade_in_stars()
{
	new bg = wndGetScene(WND_BG);
	SendMessage(bg, TAG("FIST"), 0, 0, 0, 0);
}

/* @line 682 */
stock bg_fade_out_stars()
{
	new bg = wndGetScene(WND_BG);
	SendMessage(bg, TAG("FOST"), 0, 0, 0, 0);
}

// They go faster and faster
/* @line 694 */
stock bg_start_stars()
{
	new bg = wndGetScene(WND_BG);
	SendMessage(bg, TAG("SPUP"), 0, 0, 0, 0);
}

// They slow down
/* @line 706 */
stock bg_stop_stars()
{
	new bg = wndGetScene(WND_BG);
	SendMessage(bg, TAG("SPDW"), 0, 0, 0, 0);
}

// dir: 1 towards the camera, 0 away
/* @line 718 */
stock bg_set_star_dir(dir)
{
	new bg = wndGetScene(WND_BG);
	SendMessage(bg, TAG("CHDI"), dir, 0, 0, 0);
}

/* @line 730 */
stock bg_set_star_max_speed()
{
	new bg = wndGetScene(WND_BG);
	SendMessage(bg, TAG("STMX"), 0, 0, 0, 0);
}

/* @line 742 */
stock bg_delete_stars()
{
	new bg = wndGetScene(WND_BG);
	SendMessage(bg, TAG("HIDS"), 0, 0, 0, 0);
}

/* @line 754 */
stock bg_show_stars()
{
	new bg = wndGetScene(WND_BG);
	SendMessage(bg, TAG("SHWS"), 0, 0, 0, 0);
}

// The info bar with the "sub_title" of the page
/* @line 766 */
stock bg_show_sub_title()
{
	new text[256];
	get_tag_attr("IMG", "title_img", "sub_title", text, 256);

	new value[256];


	new Float:x;
	new Float:y = 125.0;
	new Float:z;
	new font_size = 15;
	new width = 80;
	new Float:scale_x = 10.0;
	new Float:scale_y = 30.0;


	get_tag_attr("IMG", "title_img", "sub_title_px", value, 256);
	if(0 != strlen(value)) {
		x = atof(value); }
	get_tag_attr("IMG", "title_img", "sub_title_py", value, 256);
	if(0 != strlen(value)) {
		y = atof(value); }
	get_tag_attr("IMG", "title_img", "sub_title_pz", value, 256);
	if(0 != strlen(value)) {
		z = atof(value);
	}

	get_tag_attr("IMG", "title_img", "sub_title_font", value, 256);
	if(0 != strlen(value)) {
		font_size = atoi(value);
	}

	get_tag_attr("IMG", "title_img", "sub_title_width", value, 256);
	if(0 != strlen(value)) {
		width = atoi(value);
	}

	get_tag_attr("IMG", "title_img", "sub_title_sx", value, 256);
	if(0 != strlen(value)) {
		scale_x = atof(value); }
	get_tag_attr("IMG", "title_img", "sub_title_sy", value, 256);
	if(0 != strlen(value)) {
		scale_y = atof(value);
	}
	new bg = wndGetScene(WND_BG);
	SendMessageStr(bg, TAG("FSBT"), text);
	SendMessage(bg, TAG("FSB1"), x, y, z, 0);
	SendMessage(bg, TAG("FSB2"), font_size, width, 0, 0);
	SendMessage(bg, TAG("FSB3"), scale_x, scale_y, 0, 0);
}

/* @line 824 aboutpsn:819 support:819 whatsnew:819 */
stock bg_fade_out_sub_title()
{
	SendMessageStr(wndGetScene(WND_BG), TAG("FOSB"), "");
}

/* @line 835 aboutpsn:823 support:823 whatsnew:823 */
stock bg_start_shooting_stars()
{
	SendMessage(wndGetScene(WND_BG), TAG("SHSS"), 0, 0, 0, 0);
}

/* @line 846 aboutpsn:834 support:834 whatsnew:834 */
stock bg_stop_shooting_stars()
{
	SendMessage(wndGetScene(WND_BG), TAG("HISS"), 0, 0, 0, 0);
}
