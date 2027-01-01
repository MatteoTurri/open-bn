// amx/main.bnx: Small 1.8.4, sc -d1 -t0 -\ -C+ -P+ -;+ KIT=5
// The first page: the opening, then the ring with the parts of the channel

#define WITH_MSGBOX // its version of the library has one more file
#include <bn>
#pragma dynamic 2048
#define PLAIN_RADIUS // see effect.inc
/* @files 1 */
#include "image.inc"
#include "background.inc"
#include "ring_menu.inc"
/* @files 1 */
#include "opening_logo.inc"

new g_ring_menu;
new g_group[256];
new g_last_page;
new g_copyright;
new g_leaving;

/* @line 38 */
set_group(group[])
{
	sprintf(g_group, "%s", group);
}

/* @line 50 */
create_copyright()
{
	new text[256];
	get_tag_attr("TEXT", "copy_right", "value", text, 256);

	// Unless the page has another one
	if(0 == strlen(text)) {
		sprintf(text, "%s", "© 2002 SCEI.");
	}
	g_copyright = CreateLabel(Disp2D(0));
	SetOptionI(g_copyright, TAG("FONT"), FontID(0));
	SetOptionS(g_copyright, TAG("UTF8"), text);
	SetOptionI(g_copyright, TAG("FSIZ"), 11);
	SetOptionI(g_copyright, TAG("VALN"), ALIGN_CENTER);
	SetOptionI(g_copyright, TAG("HALN"), ALIGN_CENTER);
	SetColor(g_copyright, 1.0, 1.0, 1.0, 0.0);
	SetPos(g_copyright, 580.0, 380.0, 0.0, 0);
}

/* @line 75 */
fade_in_copyright()
{
	AnimColor(g_copyright, 1.0, 1.0, 1.0, 0.7, 1000.0, 0.0, ANIM_FUNC_LINEAR);
}

/* @line 86 */
fade_out_copyright()
{
	AnimColor(g_copyright, 1.0, 1.0, 1.0, 0.0, 1000.0, 0.0, ANIM_FUNC_LINEAR);
}

/* @line 98 */
main()
{
	g_leaving = 0;

	SetPos(Camera(0), 0.0, 0.0, 600.0, 0);
	LookAt(Camera(0), Scene(0), 0.0, 0.0, 0.0, 0, 0.0, 0.0, 0.0);

	// The first time: the opening
	if(!is_bg_loaded())
	{

		load_bg();


		while(!is_bg_ready()) {
			sleep;
		}

		bg_play_bgm();


		bg_load_se();


		SetupOpeningLogo();


		bg_create_title(0, 120.0, 100.0);

		bg_fade_in_stars();
		wait_ms(3000);
		OpeningExec();


		bg_fade_in_first_logo();
		wait_ms(3000);
	}
	else {
		if(PAGE_NONE == bg_last_page()) { // no page before this one
			bg_fade_in_logo(1);
		}

		bg_create_title(0, 120.0, 100.0);
	}


	g_last_page = bg_last_page();


	bg_set_page(PAGE_TOP);


	bg_stop_shooting_stars();

	create_copyright();


	bg_play_bgm();

	SetSystemParam(SYS_PADHELP, PADHELP_CIRCLE | PADHELP_CROSS);

	new ring = bg_ring_texture(); // the ring and its items
	new particle = bg_particle_texture();
	new waku_l = bg_waku_l();
	new waku_r = bg_waku_r();

	g_ring_menu = create_ring_menu(Scene(0));
	set_ring_texture(g_ring_menu, ring);
	set_ring_particle_texture(g_ring_menu, particle);
	set_ring_waku_textures(g_ring_menu, waku_l, waku_r);

	set_group("top");


	if(PAGE_NONE != g_last_page) {
		bg_fade_in_logo(1);
	}

	load_ring_menu(g_ring_menu, g_group);
	wait_ring_menu(g_ring_menu);

	set_ring_index(g_ring_menu, bg_get_top_index());

	bg_fade_in_back();
	fade_in_ring_menu(g_ring_menu);
	bg_zoom_in();
	bg_stop_stars();
	bg_show_sub_title();
	fade_in_copyright();

	new msg;
	new text[256];

	new held;
	new pressed;
	new released;
	new repeated;

	wait_ms(3500);
	for(;;)
	{
		while(RecvMessageStr(msg, text, 256)) // where to go, once the ring is out of the screen
		{

			if(msg == TAG("LINK"))
			{
				xmlLoadStart(text, "PS_NOW", _, XMLLOAD_MAIN);
				wait_xml_load();
				return;
			}
		}

		if(!g_leaving)
		{
			PadState(held, pressed, released, repeated);


			if(repeated & PAD_CIRCLE)
			{
				if(can_open_item(g_ring_menu, g_group) && !is_ring_menu_fading_in(g_ring_menu) &&
						!is_ring_menu_fading_out(g_ring_menu) && !is_ring_menu_moving(g_ring_menu)) {
					// To the page of an item



					sndSePlay(SE_DECIDE);

					if(PAGE_NONE == g_last_page) {
						bg_fade_out_first_logo();
					} else
						bg_fade_out_logo(1);
					bg_fade_out_back();
					open_ring_item(g_ring_menu);
					bg_set_top_index(get_ring_index(g_ring_menu));
					bg_zoom_out(0);

					bg_set_star_dir(0);
					bg_start_stars();
					bg_fade_out_sub_title();
					fade_out_copyright();
					g_leaving = 1;
				}
			} else {
				if(repeated & PAD_CROSS) { // to the top menu of PSBBN
					sndSePlay(SE_CANCEL);
					bg_fade_out_logo(1);
					bg_fade_out_back();
					bg_fade_out_title(0);
					bg_zoom_out(0);
					fade_out_ring_menu(g_ring_menu);
					bg_set_star_dir(0);
					bg_start_stars();
					bg_fade_out_sub_title();
					fade_out_copyright();
					wait_ms(3000);
					bg_fade_out_stars();
					wait_ms(2000);
					soundBgmStop();
					SetSystemParam(SYS_PADHELP, 0);
					load_top_menu();
					wait_xml_load();
					g_leaving = 1;
					return; }
				if(repeated & PAD_RIGHT) // the next item
				{
					if(!is_ring_menu_fading_in(g_ring_menu) && !is_ring_menu_fading_out(g_ring_menu) &&
							!is_ring_menu_moving(g_ring_menu)) {


						next_ring_item(g_ring_menu);
						bg_play_se(PSE_RING, 96);
					}
				} else if(repeated & PAD_LEFT) // the one before
				{
					if(!is_ring_menu_fading_in(g_ring_menu) && !is_ring_menu_fading_out(g_ring_menu) &&
							!is_ring_menu_moving(g_ring_menu)) {


						prev_ring_item(g_ring_menu);
						bg_play_se(PSE_RING, 96);
					}
				}
			}
		}
		sleep;
	}
}
