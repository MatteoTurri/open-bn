// text_nofocus.bnx: Small 2.1.0, sc -d1 -t0 -\ -C+ -P+ -;+ KIT=9
// A page of text, with images and actions that open a box or another page

#include <bn>
/* @files 1 */
#include "focus.inc"
#include "terminate.inc"
/* @files 3 */
#include "page.inc"
/* @files 1 */
#include "textarea.inc"
/* @files 1 */
#include "dialog.inc"

new g_focus;
new g_text_area;
new g_visible; // lines
new Float:g_area_x;
new Float:g_area_y;
new Float:g_area_z;
new g_align; // ALIGN_*
new g_valign = -5; // ALIGN_CENTER: in the middle

// At each step of the cursor or of the text
/* @line 26 */
on_step()
{
}

// To the item above
/* @line 30 */
on_index_up()
{
}

// To the item below
/* @line 34 */
on_index_down()
{
}

// Between two steps, in ms
/* @line 101 */
get_step_delay()
{
	return 30;
}

// Of a step, in ms
/* @line 111 */
get_scroll_time()
{
	return 200;
}

// A step gets so much faster while the button is held
/* @line 121 */
get_scroll_accel()
{
	return 10;
}

// Do the lines fade at the edges?
/* @line 131 */
get_fade_lines()
{
	return 1;
}

/* @line 146 */
main()
{
	hisClear();































	new camera = Camera(0);
	SetPos(camera, 0.0, 0.0, 300.0, 0);
	LookAt(camera, Scene(0), 0.0, 0.0, 0.0, 0, 0.0, 0.0, 0.0);


	g_focus = create_focus("focus");





	new value[10];






	// Not used here
	init_links();


	create_text_area();


	SetPos(g_text_area, g_area_x, g_area_y, g_area_z, 0);


	SetPubVar(g_text_area, "scroll_speed", 200);


	SetSystemParam(SYS_PADHELP, PADHELP_CROSS);





	for(;;)
	{
		new msg, line, top, entry;
		new i;
		{




			new action = GetPubVar(g_text_area, "action_id"); // circle only with an action

			if(0 <= action) {
				SetSystemParam(SYS_PADHELP, PADHELP_CIRCLE | PADHELP_CROSS);
			} else {
				SetSystemParam(SYS_PADHELP, PADHELP_CROSS);
			}
		}



		while(RecvMessage(msg, line, top, entry))
		{

			// Circle
			if(msg == TAG("DECP"))
			{
				new action = GetPubVar(g_text_area, "action_id");


				if(0 <= action)
				{
					sndSePlay(SE_OPEN);

					new number[64];
					new dialog_count = count_group_tags("ACTION", "dialogbox");
					new link_count = count_group_tags("ACTION", "link");


					// An image in a box
					if(dialog_count)
					{
						new image[64];
						new label[64];
						new label_y[64];

						for(i = 0; i < dialog_count; i++) {
							get_group_tag_attr("ACTION", "dialogbox", i, "number", number, 64);
							// This is the one
							if(action == atoi(number))
							{

								SetPubVar(g_text_area, "enable_pad", 0);


								SetSystemParam(SYS_PADHELP, PADHELP_CIRCLE);


								get_group_tag_attr("ACTION", "dialogbox", i, "src", image, 64);
								get_group_tag_attr("ACTION", "dialogbox", i, "close", label, 64);
								if(!get_group_tag_attr("ACTION", "dialogbox", i, "close_y", label_y, 64)) {
									label_y = "63";
								}
								show_dialog_box(image, label, label_y);


								SetPubVar(g_text_area, "enable_pad", 1);

								break;
							}
						}
					}


					// Another page
					if(link_count)
					{
						new args[64];
						new url[64];
						new link_num_str[64];
						new has_link_num;

						for(i = 0; i < link_count; i++) {
							get_group_tag_attr("ACTION", "link", i, "number", number, 64);

							if(action == atoi(number))
							{
								get_group_tag_attr("ACTION", "link", i, "href", url, 64);
								has_link_num = get_group_tag_attr("ACTION", "link", i, "LnkNum", link_num_str, 64);


								set_focus(g_focus, 0, 0, 0.5, 60.0, 60.0, 150.0, 1, 1);
								SetPos(g_text_area, g_area_x + 6400, g_area_y + 4800, g_area_z, 0); // out of the screen


								SetSystemParam(SYS_PADHELP, 0);

								if(has_link_num) {
									sprintf(args, "LnkNum=%s;", link_num_str);
								} else {
									sprintf(args, "LnkNum=0;");
								}




								open_child_page(url, args);

								break;
							}
						}
					}
				}
			}



			else if(msg == TAG("RETP")) // cross
			{
				sndSePlay(SE_CANCEL);

				new args[64];
				new url[64];

				get_tag_attr("LINK", "ln_back", "href", url, 64);
				if(get_tag_attr("LINK", "ln_back", "LnkNum", value, 10)) { // the line of this page in that one
					new link_num = atoi(value);
					sprintf(args, "LnkNum=%d;", link_num);
				}







				SetPos(g_text_area, g_area_x + 6400, g_area_y + 4800, g_area_z, 0);


				SetSystemParam(SYS_PADHELP, 0);


				open_parent_page(url, args);
			}
		}



		sleep;
	}

	return;
}

// The TEXTAREA element textvalue
/* @line 381 */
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


		g_align = ALIGN_LEFT;
		g_valign = ALIGN_CENTER;
		if(g_area_height < (font_size + margin) * float(g_visible)) {
			new fit_lines = floatround(g_area_height, 1) / floatround(font_size + margin, 1); // not all of them fit
			if(fit_lines < g_visible) { scrollbar = "true"; }
			g_visible = fit_lines;
		}




		g_text_area = CreateNull(Disp2D(0));

		// X is the point of the alignment
		if(g_align == ALIGN_CENTER) { // never reached, as the other: g_align is set above
			g_area_x = g_area_x + area_w / 2;
		} else if(g_align == ALIGN_RIGHT) {
			g_area_x = g_area_x + area_w;
		}
		// In the middle
		if(g_valign == ALIGN_CENTER) { // redundant as written
			g_area_y = 120.0 + g_area_height / 2.0 - (font_size + margin) * float(g_visible) / 2.0;
		}
		SetOptionI(g_text_area, TAG("ZSRT"), ZSORT_OVERLAY);



		// For read_text_area_args
		sprintf(args, "id=%s;line_focus=%s;visible=%d;cursor_pos=%d;", id, line_focus_str, g_visible, cursor_pos);
		AttachScript(g_text_area, "TextAreaScript", _, args);
		// And these are its public variables
		if(0 == strcmp(scrollbar, "true")) {
			SetPubVar(g_text_area, "sb", 1);
		} else {
			SetPubVar(g_text_area, "sb", 0);
		}
		SetPubVar(g_text_area, "font_align", g_align);
		SetPubVar(g_text_area, "manager", Self());
		SetPubVar(g_text_area, "focus", g_focus);
		SetPubVar(g_text_area, "width", area_w);
		SetPubVar(g_text_area, "fontsize", floatround(font_size, 0));
		SetPubVar(g_text_area, "interval", font_size + margin);


		SetPubVar(g_text_area, "scroll_speed", 1);


		SetPos(g_text_area, g_area_x + 6400, g_area_y + 4800, g_area_z, 0);
	}
}
