// amx/top.bnx: Small 1.8.4, sc -d1 -t0 -\ -C+ -P+ -;+ KIT=5
// The menu of the channel (top.xml)

#include <bn>
#include "capcom.inc"
#include "util.inc"
#include "pad.inc"
#include "tags.inc"
#include "page.inc"
#include "bg.inc"
#include "menu.inc"
#include "items.inc"

new g_root;
new g_pressed;
new g_state;
new g_cursor;

/* @line 50 */
init()
{
	load_bg();

	send_bg_command(TAG("SCRL"), 0);

	create_page();

	// No way back but the button with g_exit_link
	SetSystemParam(SYS_PADHELP, PADHELP_CIRCLE);

	return;
}

/* @line 65 */
main()
{
	init();


	for(;;)
	{
		update_bg_command();
		read_bg_replies();


		switch(g_state) {
			case 0: // fades in
			{
				if(ANIM_DONE == AnimGetState(g_menu_planes[0], ANIM_COLOR)) {
					g_state++;
				}
			}
			case 1: // waits for a button
			{
				g_pressed = read_pad();
				if(read_menu_keys() == 1) {
					g_state = 2;
				}
			}
			case 2: // fades out
			{

				fade_menu(0.0, 300.0);
				fade_images(0.0, 300.0);
				fade_texts(0.0, 300.0);

				g_state++;
			}
			case 3: // the next page
			{

				if(ANIM_DONE == AnimGetState(g_menu_planes[0], ANIM_COLOR)) {
					if(0 == strcmp(g_menu_link[g_cursor], g_exit_link)) { // out of the channel
						load_top_menu();
					} else {
						new url[64];
						get_tag_attr("LINK", g_menu_link[g_cursor], "href", url, 64);
						xmlLoadStart(url, _, _, XMLLOAD_MAIN);
					}
					wait_xml_load();
					Destroy(Self());
				}
			}
		}

		sleep;
	}

	return;
}

// 1 when the user decides
/* @line 127 */
read_menu_keys()
{
	new key = g_pressed & (PAD_UP | PAD_RIGHT | PAD_DOWN | PAD_LEFT | PAD_CIRCLE);

	switch(key) {
		case PAD_CIRCLE:
		{
			sndSePlay(SE_DECIDE);
			return 1;
		}
		case PAD_LEFT: // nothing beside
		{
		}
		case PAD_RIGHT:
		{
		}
		case PAD_UP:
		{







			// The one above
			move_cursor(-1);
		}
		case PAD_DOWN:
		{
			move_cursor(1);
		}
	}

	return 0;
}

/* @line 165 */
move_cursor(step)
{
	new count, old_cursor;

	old_cursor = g_cursor;
	g_cursor = g_cursor + step;
	count = menu_count();
	if(count <= g_cursor) { // stops at the ends
		g_cursor = count - 1;
	} else if(0 > g_cursor) {
		g_cursor = 0;
	}

	if(old_cursor != g_cursor) {
		sndSePlay(SE_CURSOR); // only when it moves
	}

	show_menu(1.0, 60.0);

	return;
}

// Lights the button of the cursor
/* @line 192 */
show_menu(Float:alpha, Float:duration)
{
	new count = menu_count();

	for(new i; i < count; i++) {
		if(g_cursor == i) { // the selected one, larger
			SetTexture(g_menu_planes[i], g_menu_src[i], 0);
			AnimColor(g_menu_planes[i], g_menu_color[i][0], g_menu_color[i][1], g_menu_color[i][2],
					alpha * g_menu_color[i][3], duration, 0.0, ANIM_FUNC_LINEAR);




			AnimScale(g_menu_planes[i], 1.05 * g_menu_scale[i][0], 1.05 * g_menu_scale[i][1],
					1.05 * g_menu_scale[i][2], duration, 0.0, ANIM_FUNC_LINEAR);
		} else {


			SetTexture(g_menu_planes[i], g_menu_crs[i], 0);
			AnimColor(g_menu_planes[i], g_menu_color[i][0], g_menu_color[i][1], g_menu_color[i][2],
					alpha * g_menu_color[i][3], duration, 0.0, ANIM_FUNC_LINEAR);




			AnimScale(g_menu_planes[i], g_menu_scale[i][0], g_menu_scale[i][1], g_menu_scale[i][2], duration, 0.0,
					ANIM_FUNC_LINEAR);
		}
	}



	return;
}

/* @line 234 */
create_page()
{
	g_root = CreateNull(Disp2D(0));
	// All of it from alpha 0
	if(create_images(g_root, 0.0) == -1) { load_error_page(); }
	fade_images(1.0, 300.0);

	if(create_texts(g_root, 0.0) == -1) { load_error_page(); } // never reached
	fade_texts(1.0, 300.0);

	if(create_menu(g_root, 0.0) == -1) { load_error_page(); }

	show_menu(1.0, 300.0);

	return;
}
