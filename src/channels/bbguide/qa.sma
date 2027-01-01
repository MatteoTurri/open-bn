// qa.bnx: Small 2.1.0, sc -d1 -t0 -\ -C+ -P+ -;+ KIT=9
// A page of questions and answers: the text scrolls, the focus goes through the items of the index

#include <bn>
/* @files 1 */
#include "focus.inc"
#include "terminate.inc"
/* @files 3 */
#include "page.inc"
/* @files 1 */
#include "textarea.inc"

new g_focus;
new g_text_area;
new g_visible; // lines
new Float:g_area_x;
new Float:g_area_y;
new Float:g_area_z;

// At each step of the cursor or of the text
/* @line 23 */
on_step()
{
}

// To the item above
/* @line 77 */
on_index_up()
{
	sndSePlay(SE_CURSOR);
}

// To the item below
/* @line 87 */
on_index_down()
{
	sndSePlay(SE_CURSOR);
}

// Between two steps, in ms
/* @line 97 */
get_step_delay()
{
	return 100;
}

// Of a step, in ms
/* @line 107 */
get_scroll_time()
{
	return 200;
}

// A step gets so much faster while the button is held
/* @line 117 */
get_scroll_accel()
{
	return;
}

// Do the lines fade at the edges?
/* @line 127 */
get_fade_lines()
{
	return;
}

/* @line 142 */
main()
{
	hisClear();































	new camera = Camera(0);
	SetPos(camera, 0.0, 0.0, 300.0, 0);
	LookAt(camera, Scene(0), 0.0, 0.0, 0.0, 0, 0.0, 0.0, 0.0);


	g_focus = create_focus("focus");






	// Not used here
	init_links();



	create_text_area();


	SetSystemParam(SYS_PADHELP, PADHELP_CIRCLE | PADHELP_CROSS);


	for(;;)
	{
		new msg, line, top, entry;
		while(RecvMessage(msg, line, top, entry))
		{

			// Circle
			if(msg == TAG("DECP"))
			{

				SetPubVar(g_text_area, "enable_pad", 0);

				sndSePlay(SE_OPEN);

				new link_id[256];
				new args[256];
				new url[256];


				set_focus(g_focus, 0, 0, 0.5, 60.0, 60.0, 150.0, 1, 1);

				// Out of the screen
				SetPos(g_text_area, g_area_x + 6400, g_area_y + 4800, g_area_z, 0);
				// The items of the index are the links
				sprintf(link_id, "ln_%d", entry + 1);
				// The page of the item
				get_tag_attr("LINK", link_id, "href", url, 256);


				sprintf(args, "LnkNum=0;");






				SetSystemParam(SYS_PADHELP, 0);


				open_child_page(url, args);


				SetPubVar(g_text_area, "enable_pad", 1);
			}


			else if(msg == TAG("RETP")) // cross
			{

				SetPubVar(g_text_area, "enable_pad", 0);

				sndSePlay(SE_CANCEL);

				new args[64];
				new url[64];
				new value[20];


				set_focus(g_focus, 0, 0, 0.5, 60.0, 60.0, 150.0, 1, 1);


				SetPos(g_text_area, g_area_x + 6400, g_area_y + 4800, g_area_z, 0);

				get_tag_attr("LINK", "ln_back", "href", url, 64);
				if(get_tag_attr("LINK", "ln_back", "LnkNum", value, 20)) { // the line of this page in that one
					new link_num = atoi(value);
					sprintf(args, "LnkNum=%d;", link_num);
				}







				SetSystemParam(SYS_PADHELP, 0);


				open_parent_page(url, args);


				SetPubVar(g_text_area, "enable_pad", 1);
			}
		}

		sleep;
	}
	return;
}

// The TEXTAREA element textvalue
/* @line 301 */
create_text_area()
{
	new value[64];
	new cursor_pos;




	// From the page before
	if(GetArg("LnkNum", value, 64)) {
		cursor_pos = max(0, atoi(value) - 1);
	}











	create_page_title(Disp2D(0));
	{




		new args[256];
		new id[16] = "textvalue";
		new scrollbar[16] = "true";
		new line_focus_str[16] = "false";
		new attr[20];
		new Float:area_w = 400.0; // the values without the attributes
		new Float:font_size = 15.0;
		new Float:margin = 5.0;
		new found;




		// What the page wants
		found = get_tag_attr("TEXTAREA", "textvalue", "visible", attr, 20);
		if(found) { g_visible = atoi(attr); }


		found = get_tag_attr("TEXTAREA", "textvalue", "scrollbar", attr, 20);
		if(found) { copy_string(scrollbar, attr, 16); }


		found = get_tag_attr("TEXTAREA", "textvalue", "width", attr, 20);
		if(found) { area_w = float(atoi(attr)); }


		found = get_tag_attr("TEXTAREA", "textvalue", "fontsize", attr, 20);
		if(found) { font_size = float(atoi(attr)); }


		found = get_tag_attr("TEXTAREA", "textvalue", "margin", attr, 20);
		if(found) { margin = float(atoi(attr)); }



		// The place
		g_area_x = g_area_pos[0];
		g_area_y = g_area_pos[1]; // redundant as written
		g_area_z = g_area_pos[2];



		// Not the one of the page
		area_w = g_area_width;




		if(g_area_height < (font_size + margin) * float(g_visible)) {
			new fit_lines = floatround(g_area_height, 1) / floatround(font_size + margin, 1); // not all of them fit
			if(fit_lines < g_visible) { scrollbar = "true"; }
			g_visible = fit_lines;
		}



		// In the middle
		g_area_y = 120.0 + g_area_height / 2.0 - (font_size + margin) * float(g_visible) / 2.0;





		g_text_area = CreateNull(Disp2D(0));
		SetPos(g_text_area, g_area_x, g_area_y, g_area_z, 0);
		SetOptionI(g_text_area, TAG("ZSRT"), ZSORT_OVERLAY);




		// For read_text_area_args
		sprintf(args, "id=%s;line_focus=%s;cursor_pos=%d;", id, line_focus_str, cursor_pos);
		AttachScript(g_text_area, "TextAreaScript", _, args);

		// And these are its public variables
		if(0 == strcmp(scrollbar, "true")) {
			SetPubVar(g_text_area, "sb", 1);
		} else {
			SetPubVar(g_text_area, "sb", 0);
		}
		SetPubVar(g_text_area, "manager", Self());
		SetPubVar(g_text_area, "focus", g_focus);
		SetPubVar(g_text_area, "visible", g_visible);
		SetPubVar(g_text_area, "width", area_w);
		SetPubVar(g_text_area, "fontsize", floatround(font_size, 0));
		SetPubVar(g_text_area, "interval", font_size + margin);
	}
}
