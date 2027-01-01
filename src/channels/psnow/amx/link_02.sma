// amx/link_02.bnx: Small 1.8.4, sc -d1 -t0 -\ -C+ -P+ -;+ KIT=5
// A page of text of a title: who has the rights

#include <bn>
/* @files 1 */
#include "image.inc"
#include "camera.inc"
/* @files 1 */
#include "background.inc"
#include "text_area.inc"

new g_panel;
new g_text_font_size = 16;
new g_root;
new g_bg; // only checked
new g_glow; // behind the panel

/* @line 50 */
main()
{
	if(is_bg_loaded()) {
		bg_set_page(PAGE_TEXT);
	}
	new held, pressed, released, repeated;
	new msg, a, b, c;

	init_camera();

	g_root = Self();
	g_bg = wndGetScene(WND_BG);
	assert g_bg;

	create_page();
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

/* @line 90 */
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

		fade_out_page();
	}
	else if(repeated & PAD_CIRCLE)
	{
	}
}

// The panel, its text and the light behind
/* @line 117 */
create_page()
{
	new id[3] = "copyright";

	create_panel();

	set_text_color(0.1, 0.1, 0.1, 0.9);

	create_text_area(g_panel, id, 0.0, 0.0, 30, 5, g_text_font_size, 18.0, 93.0, 380.0);

	g_glow = CreatePlane(g_root);
	SetOptionI(g_glow, TAG("VALN"), ALIGN_CENTER); // no option of a plane, as the next
	SetOptionI(g_glow, TAG("HALN"), ALIGN_CENTER);
	SetColor(g_glow, 1.0, 1.0, 1.0, 0.0);
	SetPos(g_glow, 0.0, 0.0, -5.0, 0);
	if(bg_white_out_texture())
	{
		SetTexture(g_glow, bg_white_out_texture(), 0);
		SetLocalScale(g_glow, 240.0, 240.0, 1.0);
		Hide(g_glow);
	}
}

/* @line 146 */
create_panel()
{
	new texture;

	texture = load_kept_image("panel", 256, 256);
	g_panel = CreatePlane(g_root);
	SetColor(g_panel, 1.0, 1.0, 1.0, 0.0);
	SetOptionI(g_panel, TAG("VALN"), ALIGN_CENTER);
	SetOptionI(g_panel, TAG("HALN"), ALIGN_CENTER);
	if(texture)
	{
		SetTexture(g_panel, texture, 0);
		SetLocalScale(g_panel, float(imgTexOrgWidth()), float(imgTexOrgHeight()), 1.0);
	}
	else
	{
		SetLocalScale(g_panel, 520.0, 176.0, 1.0);
	}
}

// Until the panel is there
/* @line 172 */
fade_in_page()
{
	AnimColor(g_panel, 1.0, 1.0, 1.0, 1.0, 400.0, 0.0, ANIM_FUNC_LINEAR);
	fade_in_text(600.0);

	Show(g_glow);
	AnimColor(g_glow, 1.0, 1.0, 1.0, 0.5, 400.0, 140.0, ANIM_FUNC_SLOWER);
	SetScale(g_glow, 2.0, 2.0, 1.0);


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
/* @line 198 */
fade_out_page()
{
	new Float:x, Float:y, Float:z;
	new timer;

	fade_out_text(600.0);

	AnimScale(g_panel, 1.0, 0.0, 1.0, 400.0, 300.0, ANIM_FUNC_LINEAR);
	AnimColor(g_panel, 1.0, 1.0, 1.0, 0.0, 400.0, 300.0, ANIM_FUNC_LINEAR);
	GetPos(g_panel, x, y, z, 0);
	AnimMoveLine(g_panel, x, 800.0 + y, z, 800.0, 400.0, ANIM_FUNC_LINEAR);


	timer = CreateNull(g_root);
	AnimMoveLine(timer, 0.0, 0.0, 0.0, 400.0, 0.0, ANIM_FUNC_LINEAR); // for the sound

	AnimColor(g_glow, 1.0, 1.0, 1.0, 0.0, 300.0, 0.0, ANIM_FUNC_LINEAR);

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
/* @line 237 */
go_back()
{
	new url[256];

	get_tag_attr("LINK", "link_back", "href", url, 256);
	xmlLoadStart(url, "", "", XMLLOAD_MAIN);
	wait_xml_load();
}
