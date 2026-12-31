// amx/pickup.bnx: Small 1.8.4, sc -d1 -t0 -\ -C+ -P+ -;+ KIT=5
// The page of a game, or a list of them (pickup.xml, release.xml, catan.xml, ...)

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
new g_textboxes[BOX_MAX];
new g_pressed;
new g_decided; // 0: back
new g_state;
new g_cursor;

/* @line 60 */
init()
{
	load_bg();

	send_bg_command(TAG("SCRL"), 0);

	create_page();


	SetSystemParam(SYS_PADHELP, PADHELP_CIRCLE | PADHELP_CROSS);

	return;
}

/* @line 75 */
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
				if(g_pressed & PAD_CROSS) {
					sndSePlay(SE_CANCEL);
					g_decided = 0;
					g_state = 2;
				} else if(read_menu_keys() == 1) {
					g_decided = 1;
					g_state = 2;
				}
			}
			case 2: // nothing more here
			{





				g_state++;
			}
			case 3: // the next page
			{


				new link[8]; // id of a LINK element
				if(0 == g_decided) {
					copy_string(link, "_back", 8);
				} else {
					copy_string(link, g_menu_link[g_cursor], 8);
				}
				new url[64];
				get_tag_attr("LINK", link, "href", url, 64);
				xmlLoadStart(url, _, _, XMLLOAD_MAIN);
				wait_xml_load();
				Destroy(Self());
			}
		}


		sleep;
	}

	return;
}

// 1 when the user decides
/* @line 144 */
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

/* @line 182 */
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
/* @line 209 */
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

/* @line 251 */
create_page()
{
	new id[8];
	new i;
	new ready;

	g_root = CreateNull(Disp2D(0));

	if(create_texts(g_root, 0.0) == -1) { load_error_page(); } // never reached
	fade_texts(1.0, 300.0);

	if(create_images(g_root, 0.0) == -1) { load_error_page(); }
	fade_images(1.0, 300.0);


	for(i = 0; i < BOX_MAX; i++) {
		sprintf(id, "textbox_%d", i);
		g_textboxes[i] = create_textbox(g_root, id, 0.0);
	}

	if(create_menu(g_root, 0.0) == -1) { load_error_page(); }
	show_menu(1.0, 300.0);
	// Until the texts are laid out
	for(;;) {
		ready = 1;
		for(i = 0; i < BOX_MAX; i++) {
			if(0 < g_textboxes[i]) {
				new rect[5]; // the first cell: valid
				GetOptionP(g_textboxes[i], TAG("RECT"), rect, 5);
				if(0 == rect[0]) { ready = 0; }
			}
		}
		if(ready == 1) { break; }

		sleep;
	}

	for(i = 0; i < BOX_MAX; i++) {
		if(0 < g_textboxes[i]) {
			new Float:color[4];
			GetColor(g_textboxes[i], color[0], color[1], color[2], color[3]); // then they fade in
			AnimColor(g_textboxes[i], color[0], color[1], color[2], 1.0, 120.0, 0.0, ANIM_FUNC_LINEAR);
		}
	}

	return;
}
