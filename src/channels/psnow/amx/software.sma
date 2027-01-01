// amx/software.bnx: Small 1.8.4, sc -d1 -t0 -\ -C+ -P+ -;+ KIT=5
// The ring with the kinds of software

#define WITH_MSGBOX // its version of the library has one more file
#include <bn>
#pragma dynamic 2048
/* @files 1 */
#include "background.inc"
#include "image.inc"
#include "ring_menu.inc"

new g_ring_menu;
new g_group[256];
new g_last_page;
new g_leaving;

/* @line 37 */
set_group(group[])
{
	sprintf(g_group, "%s", group);
}

/* @line 50 */
main()
{
	g_leaving = 0;

	// The page can be opened alone
	if(!is_bg_loaded())
	{
		load_bg();

		while(!is_bg_ready()) {
			sleep;
		}
	}

	bg_play_bgm();


	g_last_page = bg_last_page();


	bg_set_page(PAGE_SOFTWARE);


	bg_create_title(0, 120.0, 100.0);


	bg_play_bgm(); // redundant as written

	SetPos(Camera(0), 0.0, 0.0, 600.0, 0);
	LookAt(Camera(0), Scene(0), 0.0, 0.0, 0.0, 0, 0.0, 0.0, 0.0);

	SetSystemParam(SYS_PADHELP, PADHELP_CIRCLE | PADHELP_CROSS);

	new ring = bg_ring_texture(); // the ring and its items
	new particle = bg_particle_texture();
	new waku_l = bg_waku_l();
	new waku_r = bg_waku_r();

	g_ring_menu = create_ring_menu(Scene(0));
	set_ring_texture(g_ring_menu, ring);
	set_ring_particle_texture(g_ring_menu, particle);
	set_ring_waku_textures(g_ring_menu, waku_l, waku_r);

	set_group("software");
	load_ring_menu(g_ring_menu, g_group);
	wait_ring_menu(g_ring_menu);
	set_ring_index(g_ring_menu, bg_get_software_index());

	bg_fade_in_back();
	bg_fade_in_logo(0);
	fade_in_ring_menu(g_ring_menu);
	bg_zoom_out(0);
	// Back from a list
	if(g_last_page == PAGE_NOWHOT || g_last_page == PAGE_SOFTWARE || g_last_page == PAGE_COMSOON)
	{

		bg_show_stars();
		bg_fade_in_stars();
		bg_set_star_max_speed();
		bg_set_star_dir(0);
		bg_stop_stars();
	} else {
		bg_stop_stars();
	}

	// The title is a new one
	if(g_last_page == PAGE_TOP) {
		bg_fade_in_title(0);
	} else {
		bg_fade_in_title(1);
	}
	bg_show_sub_title();


	bg_stop_shooting_stars();

	new msg;
	new text[256];

	new held;
	new pressed;
	new released;
	new repeated;

	wait_ms(4000);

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
					// To a list of titles


					sndSePlay(SE_DECIDE);
					bg_fade_out_logo(0);
					bg_fade_out_back();
					open_ring_item(g_ring_menu);
					bg_set_software_index(get_ring_index(g_ring_menu));
					bg_zoom_in();
					bg_fade_out_title(0);
					bg_set_star_dir(1);
					bg_start_stars();
					bg_fade_out_stars();
					bg_fade_out_sub_title();
					g_leaving = 1;
				}
			} else if(repeated & PAD_CROSS)
			{
				// To the top page
				if(can_go_back(g_group) && !is_ring_menu_fading_in(g_ring_menu) &&
						!is_ring_menu_fading_out(g_ring_menu) && !is_ring_menu_moving(g_ring_menu)) {



					sndSePlay(SE_CANCEL);
					bg_fade_out_logo(0);
					bg_fade_out_back();
					close_ring_menu(g_ring_menu);
					bg_set_software_index(0);
					bg_fade_out_title(0);
					bg_zoom_in();
					bg_set_star_dir(1);
					bg_start_stars();
					bg_fade_out_sub_title();
					g_leaving = 1;
				}
			}
			else if(repeated & PAD_RIGHT) // the next item
			{

				if(!is_ring_menu_fading_in(g_ring_menu) && !is_ring_menu_fading_out(g_ring_menu) &&
						!is_ring_menu_moving(g_ring_menu)) {


					next_ring_item(g_ring_menu);
					bg_play_se(PSE_RING, 96);
				}
			}
			else if(repeated & PAD_LEFT) // the one before
			{

				if(!is_ring_menu_fading_in(g_ring_menu) && !is_ring_menu_fading_out(g_ring_menu) &&
						!is_ring_menu_moving(g_ring_menu)) {


					prev_ring_item(g_ring_menu);
					bg_play_se(PSE_RING, 96);
				}
			}
		}
		sleep;
	}
}
