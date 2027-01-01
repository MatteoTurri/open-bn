// amx/support.bnx: Small 1.8.4, sc -d1 -t0 -\ -C+ -P+ -;+ KIT=5
// A page of text: help and addresses

#define WITH_MSGBOX // its version of the library has one more file
#include <bn>
/* @files 1 */
#include "image.inc"
#include "camera.inc"
/* @files 1 */
#include "background.inc"
#include "text_area.inc"
/* @files 1 */
#include "shooting_star.inc"

new g_panel;
new g_text_font_size = 16;
new g_root;
new g_bg; // only checked
new g_glow; // behind the panel
new Float:g_panel_color[4] = {1.0, 1.0, 1.0, 1.0};

/* @line 55 */
main()
{
	if(is_bg_loaded()) {
		bg_set_page(PAGE_TEXT);
	}

	bg_create_title(0, 120.0, 100.0);


	bg_start_shooting_stars();

	new held, pressed, released, repeated;
	new msg, a, b, c;

	init_camera();

	g_root = Self();
	g_bg = wndGetScene(WND_BG);
	assert g_bg;

	create_page();
	bg_fade_in_title(0);
	SetSystemParam(SYS_PADHELP, PADHELP_CROSS);
	fade_in_page();
	for(;;)
	{
		while(RecvMessage(msg, a, b, c)) // throw away the messages
		{
		}
		if(is_text_still() == 1)
		{
			PadState(held, pressed, released, repeated);
			on_button(repeated);
		}
		update_arrows();
		sleep;
	}

	return;
}

/* @line 102 */
on_button(repeated)
{
	if(repeated & PAD_UP) // the text scrolls
	{
		scroll_text(0);
	}
	else if(repeated & PAD_DOWN)
	{
		scroll_text(1);
	}
	else if(repeated & PAD_CROSS) // back
	{
		bg_fade_out_title(0);
		sndSePlay(SE_CANCEL);
		fade_out_page();
	}
	else if(repeated & PAD_CIRCLE)
	{
	}
}

// The panel, its text with an image, and the light behind
/* @line 130 */
create_page()
{
	new image;
	new id[2] = "support";
	new Float:width, Float:height;

	create_panel();

	set_text_color(0.8, 0.8, 0.8, 0.8);
	set_text_align(ALIGN_CENTER);

	image = load_kept_image("info_logo", 256, 256);
	if(image)
	{
		width = float(imgTexOrgWidth());
		height = float(imgTexOrgHeight());
		// A little smaller
		width = 90.0 * width; width = width / 100.0;
		height = 90.0 * height; height = height / 100.0;

		set_info_image(image, width, height, width - 38.0, height - 58.0);
	}
	create_text_area(g_panel, id, 0.0, 0.0, 30, 7, g_text_font_size, 18.0, 108.0, 0.0);

	create_glow(0.0, 0.0, -2.0);
}

// A blue one, when the image does not load
/* @line 163 */
create_panel()
{
	new texture;

	texture = load_kept_image("panel", 256, 256);
	g_panel = CreatePlane(g_root);
	SetColor(g_panel, g_panel_color[0], g_panel_color[1], g_panel_color[2], 0.0);
	SetOptionI(g_panel, TAG("VALN"), ALIGN_CENTER); // no option of a plane, as the next
	SetOptionI(g_panel, TAG("HALN"), ALIGN_CENTER);
	if(texture)
	{
		SetTexture(g_panel, texture, 0);
		SetLocalScale(g_panel, float(imgTexOrgWidth()), float(imgTexOrgHeight()), 1.0);
	}
	else
	{
		g_panel_color[0] = 0.3;
		g_panel_color[1] = 0.3;
		g_panel_color[2] = 0.8;
		g_panel_color[3] = 0.9;
		SetColor(g_panel, g_panel_color[0], g_panel_color[1], g_panel_color[2], 0.0);
		SetLocalScale(g_panel, 538.0, 188.0, 1.0);
	}
}

// Until the panel is there
/* @line 194 */
fade_in_page()
{
	AnimColor(g_panel, g_panel_color[0], g_panel_color[1], g_panel_color[2], g_panel_color[3], 400.0, 0.0, ANIM_FUNC_LINEAR);
	fade_in_text(600.0);
	fade_in_info(600.0);
	fade_in_glow(400.0);


	for(;;)
	{
		if(ANIM_DONE == AnimGetState(g_panel, ANIM_COLOR))
		{
			break;
		}
		sleep;
	}
}

// The panel shuts and flies away
/* @line 219 */
fade_out_page()
{
	bg_stop_shooting_stars();

	new Float:x, Float:y, Float:z;
	new timer;

	fade_out_text(600.0);
	fade_out_glow(400.0);

	AnimScale(g_panel, 1.0, 0.0, 1.0, 400.0, 300.0, ANIM_FUNC_LINEAR);
	AnimColor(g_panel, g_panel_color[0], g_panel_color[1], g_panel_color[2], 0.0, 400.0, 300.0, ANIM_FUNC_LINEAR);
	GetPos(g_panel, x, y, z, 0);
	AnimMoveLine(g_panel, x, 800.0 + y, z, 800.0, 400.0, ANIM_FUNC_LINEAR);


	timer = CreateNull(g_root);
	AnimMoveLine(timer, 0.0, 0.0, 0.0, 400.0, 0.0, ANIM_FUNC_LINEAR); // for the sound


	for(;;)
	{

		if(IsValidObject(timer))
		{
			if(ANIM_DONE == AnimGetState(timer, ANIM_MOVE))
			{
				bg_play_se(PSE_PANEL, 32);
				Destroy(timer);
			}
		}
		if(ANIM_DONE == AnimGetState(g_panel, ANIM_COLOR))
		{
			break;
		}
		sleep;
	}
	go_back();
}

// To the page before
/* @line 259 */
go_back()
{
	new url[256];

	get_tag_attr("LINK", "link_back", "href", url, 256);
	xmlLoadStart(url, "", "", XMLLOAD_MAIN);
	wait_xml_load();
}

// The light behind the panel
/* @line 276 */
create_glow(Float:x, Float:y, Float:z)
{
	if(IsValidObject(g_glow))
	{
		Destroy(g_glow);
	}
	if(!bg_white_out_texture())
	{
		return;
	}

	g_glow = CreatePlane(g_root);
	SetPos(g_glow, x, y, z, 0);
	SetOptionI(g_glow, TAG("VALN"), ALIGN_CENTER);
	SetOptionI(g_glow, TAG("HALN"), ALIGN_CENTER);
	SetColor(g_glow, 1.0, 1.0, 1.0, 0.0);
	SetTexture(g_glow, bg_white_out_texture(), 0);
	SetLocalScale(g_glow, 240.0, 240.0, 1.0);
	SetScale(g_glow, 2.0, 2.0, 1.0);
	Hide(g_glow);
}

/* @line 305 */
fade_in_glow(Float:time)
{
	if(!IsValidObject(g_glow))
	{
		return;
	}
	Show(g_glow);
	SetColor(g_glow, 1.0, 1.0, 1.0, 0.0);
	AnimColor(g_glow, 1.0, 1.0, 1.0, 0.5, time, 0.0, ANIM_FUNC_LINEAR);
}

/* @line 322 */
fade_out_glow(Float:time)
{
	if(!IsValidObject(g_glow))
	{
		return;
	}
	AnimColor(g_glow, 1.0, 1.0, 1.0, 0.0, time, 0.0, ANIM_FUNC_LINEAR);
}
