// main.bnx: Small 2.1.0, sc -d1 -t0 -\ -C+ -P+ -;+ KIT=9
// The first page of the guide: four items; the window behind it shows the one with the focus

#include <bn>
#include "focus.inc"
/* @files 1 */
#include "background.inc"
/* @files 2 */
#include "links.inc"
#include "layout.inc"
#include "terminate.inc"

const ITEM_MAX = 5; // with the title

new g_focus;
new g_focused;
new g_items[ITEM_MAX]; // 0 is the title
new g_update_labels[4]; // only the first is used
new g_args[256];
new g_first_item = 1; // from the page that was open
new g_cursor = 1;
new g_bg_scene; // of the script ground/bg
new g_item_tags[ITEM_MAX-1][2] = {"WNew", "Guid", "Sprt", "Rdme"}; // for the messages to the background

/* @line 87 */
open_item(item)
{
	new link;

	if(item == 1) { link = LINK_WHATSNEW; }
	if(item == 2) { link = LINK_GUIDE; }
	if(item == 3) { link = LINK_SUPPORT; }
	if(item == 4) { link = LINK_README; }

	new url[64];
	get_tag_attr("LINK", g_links[link], "href", url, 64); // the address of the page
	sprintf(g_args, "LnkNum=0;");






	xmlLoadStart(url, _, g_args, XMLLOAD_MAIN);
	wait_xml_load();
	Destroy(Self()); // the new page is there
}

// The background goes first
/* @line 118 */
select_item(item)
{
	if(IsValidObject(g_bg_scene)) {
		SendMessage(g_bg_scene, TAG("DRRG"), TAG(g_item_tags[item - 1]), 0, 0, 0); // its ring opens
	}


	open_item(item);
}

/* @line 138 */
main()
{
	hisClear();






	// The window, which stays for all the pages
	load_bg("bg");

	start_bg(2000.0);




	g_bg_scene = wndGetScene(WND_BG);

	if(IsValidObject(g_bg_scene))
	{
		SendMessage(g_bg_scene, TAG("DRRG"), TAG("None"), 0, 0, 0); // no ring opens
	}
	else
	{
		printf("objBg Making was Incompleted. \n");
	}
































	SetPos(Camera(0), 0.0, 0.0, 300.0, 0);
	LookAt(Camera(0), Scene(0), 0.0, 0.0, 0.0, 0, 0.0, 0.0, 0.0);


	g_focus = create_focus("focus");

	// Back from a page: its item
	if(GetArg("LnkNum", g_args, 256)) {
		g_cursor = g_first_item = atoi(g_args);
	}
















	init_links();




	create_menu();



	SetSystemParam(SYS_PADHELP, PADHELP_CIRCLE | PADHELP_CROSS);

	// The focus on it
	g_focused = g_items[g_first_item];

	set_focus(g_focus, g_focused, 0, 0.5, 60.0, 60.0, 100.0, 1, 1);






	if(IsValidObject(g_bg_scene)) {
		SendMessage(g_bg_scene, TAG("INRG"), TAG(g_item_tags[g_first_item - 1]), 0, 0, 0); // the rings go back to their places

	}

	new scroll_tick;
	new scrolling;




	for(;;)
	{
		new pressed;
		new repeated;
		PadState(_, pressed, _, repeated, -1);
		// Not faster than ten items in a second
		if(scrolling == 1) {
			if(tickcount() - scroll_tick >= 100) { scrolling = 0; }

		}


		// The next item
		if(repeated & PAD_DOWN && 0 == scrolling)
		{
			if(g_cursor < ITEM_MAX - 1)
			{
				g_cursor++;

				scrolling = 1;

				scroll_tick = tickcount();
				sndSePlay(SE_CURSOR);







				SetSystemParam(SYS_PADHELP, PADHELP_CIRCLE | PADHELP_CROSS);


				g_focused = g_items[g_cursor];



				if(IsValidObject(g_bg_scene)) {
					SendMessage(g_bg_scene, TAG("FSTR"), TAG(g_item_tags[g_cursor - 1]), 0, 0, 0); // its ring gets brighter
				}
				set_focus(g_focus, g_focused, 0, 0.5, 60.0, 60.0, 100.0, 1, 1);
			}
		}





		else if(repeated & PAD_UP && 0 == scrolling) // the item before
		{
			if(1 < g_cursor)
			{
				g_cursor--;

				scrolling = 1;

				scroll_tick = tickcount();
				sndSePlay(SE_CURSOR);







				SetSystemParam(SYS_PADHELP, PADHELP_CIRCLE | PADHELP_CROSS);


				g_focused = g_items[g_cursor];



				if(IsValidObject(g_bg_scene)) {
					SendMessage(g_bg_scene, TAG("FSTR"), TAG(g_item_tags[g_cursor - 1]), 0, 0, 0); // the same
				}
				set_focus(g_focus, g_focused, 0, 0.5, 60.0, 60.0, 100.0, 1, 1);
			}
		}









		else if(pressed & PAD_CIRCLE) // opens the item
		{


			sndSePlay(SE_OPEN);


			for(new i; i < ITEM_MAX; i++) {
				SetPos(g_items[i], 6400 + g_item_pos[0], 4800 + g_item_pos[1], g_item_pos[2], 0); // out of the screen
			}






			SetPos(g_update_labels[0], 6400 + g_update_pos[0], 4800 + g_update_pos[1], g_update_pos[2], 0);






			SetSystemParam(SYS_PADHELP, 0);

			select_item(g_cursor);
		}




		else if(pressed & PAD_CROSS) // back to the top menu
		{

			sndSePlay(SE_CANCEL);

			// The music of the guide
			sndBgmStop(1);


			SetSystemParam(SYS_PADHELP, 0);





			return xmlLoadStart("$$BUILDIN_TOPMENU$$", _, _, XMLLOAD_MAIN);
		}





		new msg, a, b, c;
		while(RecvMessage(msg, a, b, c)) // throw away the messages
		{
		}

		sleep;
	}

	return 0;
}

// The text becomes a texture
/* @line 412 */
create_text_plane(text[], font_size, Float:x, Float:y, Float:z)
{
	new plane = CreatePlane(Disp2D(0));


	imgDecStringStart(text, font_size, 64, 64, 640);
	if(IMG_DONE != wait_image_decode()) { // no texture: back to the top menu
		terminate();
	}

	SetTexture(plane, imgTexID(), 0, -1);


	SetLocalScale(plane, float(imgTexWidth()), float(imgTexHeight()), 1.0);

	// X is the left side
	x = x + float(imgTexWidth()) / 2.0;


	SetPos(plane, x, y, z, 0);

	// The caller gives the color
	SetColor(plane, 0.0, 0.0, 0.0, 0.0);

	return plane;
}

/* @line 444 */
create_menu()
{
	new text[256];
	new item;




	// The title
	get_group_tag_attr("TEXT", "menu_item", item, "value", text, 256);

	g_items[0] = create_text_plane(text, g_title_font_size, g_title_pos[0], g_title_pos[1], g_title_pos[2]);














	for(item = 1; item < ITEM_MAX; item++)
	{
		get_group_tag_attr("TEXT", "menu_item", item, "value", text, 256);

		g_items[item] = create_text_plane(text, g_item_font_size, g_item_pos[0],
				g_item_pos[1] + (28.0 + 16) * (item - 1), g_item_pos[2]);
	}








	// The last one again, smaller: the one of before is never seen
	get_group_tag_attr("TEXT", "menu_item", 4, "value", text, 256);

	g_items[ITEM_MAX - 1] = create_text_plane(text, g_last_font_size, g_item_pos[0], g_item_pos[1] + 3 * (28.0 + 16) + (g_item_font_size - g_last_font_size) / 2, g_item_pos[2]);
	{















		new Float:item_w, Float:item_h, Float:item_d;
		GetLocalScale(g_items[1], item_w, item_h, item_d);
		// When the page was updated, on the right of the first item
		get_group_tag_attr("TEXT", "update_item", 0, "value", text, 256);

		g_update_labels[0] = create_text_plane(text, g_update_font_size, g_item_pos[0] + g_update_gap + item_w,
				g_update_pos[1] + (g_item_font_size - g_update_font_size) / 2, g_update_pos[2]);
	}









	// The title
	SetColor(g_items[0], g_title_color[0], g_title_color[1], g_title_color[2], g_title_color[3]);


	for(new i = 1; i < ITEM_MAX; i++) {
		SetColor(g_items[i], g_item_color[0], g_item_color[1], g_item_color[2], g_item_color[3]);
	}





	// Redundant as written: the last one again, to the same color
	SetColor(g_items[ITEM_MAX - 1], g_item_color[0], g_item_color[1], g_item_color[2], g_item_color[3]);


	SetColor(g_update_labels[0], g_update_color[0], g_update_color[1], g_update_color[2], g_update_color[3]);
}
