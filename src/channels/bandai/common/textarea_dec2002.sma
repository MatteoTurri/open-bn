// common/textarea_dec2002.bnx: Small 1.8.4, sc -d1 -t0 -\ -C+ -P+ -;+ KIT=1
// The first version of textarea, not used by the pages

#include <bn>
#include <float>
#include "focus.inc"

public manager; // gets "FOCS", "PUSH" and "ENDS"
public focus; // the frame of the focus
public padhelp; // not used
public active; // has the focus
public cursor; // line with the focus
public where; // line to keep in view, without a focus on the lines
public max_line_number; // lines of the text
new g_line_count;
public visible = 8; // lines
public Float:width = 400.0;
public sb = 1; // with the scroll bar
public Float:bar_width = 5.0;
public line_focus; // a focus on the lines
public Float:interval = 20.0; // between the lines
public font_align; // ALIGN_*
public fontsize = 15;
public Float:meta_alpha = 0.8; // of "FADE"
public sound = 1; // of the moves
public scroll_speed = 60; // ms
new g_first_item; // line of the first label
new g_first_visible; // line at the top
new g_text; // the TEXTAREA
new g_node; // the last line read
new g_node_line;
new g_id[32];
new g_scroll_bar;
new g_at_top; // where is the line at the top
new g_at_bottom = 1; // where is the line at the bottom
new g_bar_line; // moves down less moves up, for the scroll bar
new g_still = 1; // it has not moved yet
new g_image; // of a line
new g_image_texture;
new g_image_line;
new Float:g_edge_alphas[2] = {1.0, 1.0}; // of the first and of the last line

/* @line 113 */
count_children(parent)
{
	new count;

	for(new node = domFirstChild(parent); node; node = domNext(node)) {
		count++;
	}
	return count;
}

/* @line 128 */
main()
{
	assert manager;





	// The TEXTAREA element
	GetArg("id", g_id, 32);
	assert g_id[0];


	new arg[8]; // the arguments replace the public variables
	GetArg("sb", arg, 8);



	if(0 != strcmp(arg, ""))
	{
		if(0 == strcmp(arg, "true"))
		{

			sb = 1;
		}
		else
		{

			sb = 0;
		}
	}


	GetArg("visible", arg, 8);



	if(0 != strcmp(arg, ""))
	{
		visible = atoi(arg);
	}


	GetArg("bar_width", arg, 8);

	if(0 != strcmp(arg, "")) {
		bar_width = atof(arg);
	}

	GetArg("line_focus", arg, 8);

	if(0 == strcmp(arg, "true"))
	{

		line_focus = 1;
	}
	else
	{

		line_focus = 0;
	}



	g_text = domFindTag(domRoot(), "TEXTAREA", g_id, 0);
	assert g_text;

	g_line_count = count_children(g_text);
	assert g_line_count;

	g_node = domFirstChild(g_text);
	assert g_node;

	g_node_line = 0;



	visible = clamp(visible, 0, g_line_count);

	// The line of cursor among them
	g_first_visible = clamp(cursor - 4, 0, g_line_count - visible);
	g_first_item = g_first_visible;

	if(!line_focus) {
		where = visible - 1;
	}





	for(new i; i < visible; i++)
	{
		new line = i + g_first_item; // one label for each line

		new text[64];
		read_line_text(line, text);
		new item = create_line(interval * i, text, "INIT");

		listAddLast(item);
	}






	if(sb == 1)
	{
		g_scroll_bar = CreateNull(Self()); // on the left of the lines

		new Float:x, Float:y, Float:z;
		GetPos(Self(), x, y, z, 0);



		// The lines start from another place
		if(ALIGN_LEFT == font_align) {
			SetPos(g_scroll_bar, -20.0, interval * float(visible) / 2.0 - interval, z, 0);
		} else if(font_align == ALIGN_CENTER) {
			SetPos(g_scroll_bar, -20.0 - width / 2.0, interval * float(visible) / 2.0 - interval, z, 0);
		} else {
			SetPos(g_scroll_bar, -20.0 - width, interval * float(visible) / 2.0 - interval, z, 0);
		}
		SetOptionI(g_scroll_bar, TAG("ZSRT"), ZSORT_OVERLAY);
		AttachScript(g_scroll_bar, _, "scroll_bar");
		SetPubVar(g_scroll_bar, "manager", manager);
		SetPubVar(g_scroll_bar, "focus", focus);
		SetPubVar(g_scroll_bar, "height", interval * visible);
		SetPubVar(g_scroll_bar, "bar_width", bar_width);
		SetPubVar(g_scroll_bar, "top", 0);
		SetPubVar(g_scroll_bar, "length", float(visible) / float(g_line_count));
		SetPubVar(g_scroll_bar, "y_offset", interval - fontsize);
	}





	fade_lines(float(scroll_speed), 0.0, "INIT");

	new ended; // after a button nothing else is read
	new last_time = tickcount();
	new repeat_time;

	if(line_focus) {
		repeat_time = scroll_speed;
	} else {
		repeat_time = scroll_speed; // redundant as written
	}
	max_line_number = g_line_count;





	for(;;)
	{
		sleep;


		if(!ended)
		{

			if(line_focus) {
				cursor = clamp(cursor, 0, g_line_count - 1);
			}

			else if(g_at_top == 1) { // without a focus where is the line at one of the ends
				where = clamp(where, 0, g_line_count - 1 - visible);
			}
			else
			{
				where = clamp(where, visible - 1, g_line_count - 1);
			}





			new msg, a, b;
			new left = -1; // messages of a group still to come

			while(RecvMessage(msg, a, b))
			{


				new now = tickcount();
				// A group: its length, and whether it makes no sound
				if(msg == TAG("NMES") && left == -1)
				{

					left = a + 1;

					if(b == TAG("NOSD")) {
						sound = 0;
					}
					continue;
				}
				else if(msg == TAG("NMES") && -1 != left && 0 != left)
				{

					// A second group: drop everything
					while(RecvMessage(msg, a, b))
					{
					}





					break;
				}
				else if(left > 0)
				{

					left--;
				}

				else if(msg == TAG("FOCS"))
				{
					if(a == TAG("FRST"))
					{
					}

					else if(now - last_time > repeat_time) // not faster than the lines move
					{

						last_time = now;
					}
					else
					{

						while(RecvMessage(msg, a, b)) // throw away the messages
						{
						}
					}
				}






				if(msg == TAG("FOCS"))
				{
					if(line_focus && ((0 == cursor && a != TAG("LUP")) || (cursor == g_line_count - 1 && a != TAG("LDWN")))) { // from outside
						focus_in(a);
					}
					if(a == TAG("LUP")) // the line above
					{
						if(line_focus)
						{
							if(cursor > 0)
							{
								cursor--;

								if(sound) {
									sndSePlay(SE_SCROLL);
								}
								fade_lines(float(scroll_speed), 0.0, "UP");
								scroll_to_cursor();
								move_focus_to_cursor();
							}





							else if(left > 0) { // nothing more to do: end the group
								left = 1;
							}
						}




						else if(where > 0 && !g_still)
						{

							g_bar_line--;
							// To the other end of the page
							if(g_at_bottom)
							{
								where = where - visible;


								g_at_top = 1;
								g_at_bottom = 0;
							}
							else
							{
								where--;

								g_at_top = 1;
								g_at_bottom = 0;
							}

							if(sound) {
								sndSePlay(SE_SCROLL);
							}
							fade_lines(float(scroll_speed), 0.0, "UP");
							scroll_to_where();
						}






						else if(left > 0) {
							left = 1;
						}
					}



					else if(a == TAG("LDWN")) // the line below
					{
						if(line_focus)
						{
							if(cursor < g_line_count - 1)
							{
								cursor++;

								if(sound) {
									sndSePlay(SE_SCROLL);
								}

								fade_lines(float(scroll_speed), 0.0, "DOWN");
								scroll_to_cursor();
								move_focus_to_cursor();
							}





							else if(left > 0) {
								left = 1;
							}
						}




						else if(where < g_line_count - 1)
						{
							g_bar_line++;
							// Only down at the start
							if(g_still) {
								g_still = 0;
							}
							if(g_at_top) // to the other end of the page
							{
								where = where + visible;
								g_at_top = 0;
								g_at_bottom = 1;
							}
							else
							{
								where++;

								g_at_top = 0;
								g_at_bottom = 1;
							}

							if(sound) {
								sndSePlay(SE_SCROLL);
							}

							fade_lines(float(scroll_speed), 0.0, "DOWN");
							scroll_to_where();
						}








						else if(left > 0) {
							left = 1;
						}
					}



					else if(a == TAG("LLFT")) // out of the lines, left or right
					{
						SendMessage(manager, TAG("FOCS"), TAG("LLFT"), 0, 0, 0);

						if(line_focus) {
							focus_out();
						}
						continue;
					}
					else if(a == TAG("LRHT"))
					{
						SendMessage(manager, TAG("FOCS"), TAG("LRHT"), 0, 0, 0);

						if(line_focus) {
							focus_out();
						}
						continue;
					}
					else if(a == TAG("FRST")) // the first focus
					{


						if(line_focus) {
							focus_in(a);
						}
					}
				}


				else if(msg == TAG("PUSH"))
				{
					ended = 0;

					if(a == TAG("RRHT"))
					{

						// "RRHT" elsewhere
						SendMessage(manager, TAG("PUSH"), TAG("RRGT"), cursor, 0, 0);

						break;
					}
					else if(a == TAG("RDWN")) // the other buttons end it
					{
						SendMessage(manager, TAG("PUSH"), TAG("RDWN"), cursor, 0, 0);
						ended = 1;
					}
					else if(a == TAG("RUP"))
					{
						SendMessage(manager, TAG("PUSH"), TAG("RUP"), cursor, 0, 0);
						ended = 1;
					}
					else if(a == TAG("RLFT"))
					{
						SendMessage(manager, TAG("PUSH"), TAG("RLFT"), cursor, 0, 0);
						ended = 1;
					}
					else if(a == TAG("SLCT"))
					{
						SendMessage(manager, TAG("PUSH"), TAG("SLCT"), cursor, 0, 0);
						ended = 1;
					}
					else if(a == TAG("STRT"))
					{
						SendMessage(manager, TAG("PUSH"), TAG("STRT"), cursor, 0, 0);
						ended = 1;
					}
				}
				else if(msg == TAG("FADE")) // brightness and time
				{

					meta_alpha = a;
					fade_lines(b, 0.0, "FADE");
				}

				if(sb == 1) {
					update_scroll_bar();
				}
				if(left == 1) // the end of the group
				{

					left = -1;

					// The ones that came in the meantime
					while(RecvMessage(msg, a, b))
					{
					}


					sound = 1;
					SendMessage(manager, TAG("ENDS"), 0, 0, 0, 0);
				}



				// The ones that went out
				remove_hidden_lines();
			}
		}
	}

	return;
}

/* @line 629 */
move_focus_to_cursor()
{
	if(line_focus) // redundant as written: its callers test it
	{
		new Float:r, Float:g, Float:b, Float:a;
		// The line with the focus is lit at once
		GetColor(listGetAt(cursor - g_first_item), r, g, b, a);
		SetColor(listGetAt(cursor - g_first_item), r, g, b, 1.0);
	}


	set_label_focus(focus, listGetAt(cursor - g_first_item), 0, 0.5, 60.0, 60.0, 50.0, 1, 1);







	SetScale(focus, 10.0, 1.0, 1.0);
}

// mode changes nothing
/* @line 660 */
fade_lines(Float:duration, Float:delay, mode[] = "TEMP")
{
	strcmp(mode, "TEMP"); // not read

	for(new i; i < listSize(); i++)
	{
		new line = i + g_first_item;
		{


			new Float:alpha = 1.0; // the same for all the lines

			if(active)
			{
				if(line_focus)
				{
					if(cursor == line) {
						alpha = 1.0;
					} else {
						alpha = 1.0; // redundant as written
					}
				} else {
					alpha = 0.8;
				}
			}

			else if(line_focus) {
				alpha = 1.0;
			}

			new Float:r, Float:g, Float:b, Float:a;
			GetColor(listGetAt(i), r, g, b, a);
			// Above the page
			if(line < g_first_visible)
			{
				alpha = 0.0;

				if(!line_focus) {
					SetColor(listGetAt(i), r, g, b, 0.0);
				} else {
					SetColor(listGetAt(i), r, g, b, 0.0); // redundant as written
				}
			}
			if(line >= g_first_visible + visible) // below the page
			{
				alpha = 0.0;

				if(!line_focus) {
					SetColor(listGetAt(i), r, g, b, 0.0);
				} else {
					SetColor(listGetAt(i), r, g, b, 0.0); // redundant as written
				}
			}
			AnimColor(listGetAt(i), r, g, b, alpha, duration, delay, ANIM_FUNC_LINEAR);
		}
	}
}

/* @line 727 */
focus_in(from)
{
	active = 1;
	// It goes out
	if(from == TAG("FOUT"))
	{
		if(line_focus) {
			focus_out();
		}
		return;
	}
	if(from == TAG("LLFT") && sound) { // the sound of the move
		sndSePlay(SE_SCROLL);
	} else if(from == TAG("LRHT") && sound) {
		sndSePlay(SE_SCROLL);
	} else if(from == TAG("LUP") && sound)
	{
		if(cursor > 0) {
			sndSePlay(SE_SCROLL);
		}
	} else if(from == TAG("LDWN") && sound)
	{
		if(cursor < g_line_count - 1) {
			sndSePlay(SE_SCROLL);
		}
	}



	// The frame comes with it
	if(line_focus) {
		move_focus_to_cursor();
	}

	fade_lines(float(scroll_speed), 20.0);
}

/* @line 770 */
focus_out()
{
	active = 0;
	fade_lines(float(scroll_speed), 20.0);
}

// A label; the text can begin with its color, "@@F ...@@", or with an image, "@@I ...@@" (no page has them)
/* @line 783 */
create_line(Float:y, text[], mode[])
{
	new item = CreateLabel(Self());

	SetColor(item, 0.0, 0.0, 0.0, 0.0);

	SetPos(item, 0.0, y, 0.0, 0);

	if(0 == strcmp(mode, "INIT"))
	{
		if(line_focus) {
			SetColor(item, 0.215, 0.708, 0.999, 1.0);
		} else {
			SetColor(item, 0.7843, 0.7843, 0.7843, 0.8);
		}
	}

	else if(line_focus) { // a line that comes in starts dark
		SetColor(item, 0.215, 0.708, 0.999, 0.0);
	} else {
		SetColor(item, 0.7843, 0.7843, 0.7843, 0.0);
	}

	SetOptionI(item, TAG("HALN"), font_align);
	SetOptionI(item, TAG("VALN"), ALIGN_CENTER);
	SetOptionI(item, TAG("FSIZ"), fontsize);


	new Float:r, Float:g, Float:b, Float:a; // the color, unless the text has its own

	if(line_focus)
	{
		r = 0.215;
		g = 0.708;
		b = 0.999;

		if(active && 0 == strcmp(mode, "INIT") && 0 == listSize()) {
			a = 1.0;
		} else if(0 == strcmp(mode, "INIT")) {
			a = 0.2;
		} else {
			a = 1.0;
		}
	}
	else {
		r = 0.7843;
		g = 0.7843;
		b = 0.7843;
		a = 0.8;
	}

	if(0 == strncmp(text, "@@", 2))
	{

		new shown[256]; // each attribute is read by its place
		new ch[256];
		new pos = 2, count, len;
		new done; // always 0


		new image[256]; // the attributes of IMG
		new x_text[8];
		new y_text[8];
		new Float:x, Float:y;
		new width_text[8];
		new height_text[8];
		new Float:width, Float:height;


		new red, green, blue; // the attributes of FONT
		new red_text[8], green_text[8], blue_text[8], alpha_text[8]; // alpha_text is not read

		ch{0} = text{pos};

		while(0 != strncmp(ch, "@", 1) && 0 == done)
		{


			// IMG src x y width height
			if(0 == strncmp(ch, "I", 1))
			{
				len = 0;
				pos = pos + 9;

				ch{0} = text{pos};

				while(0 != strncmp(ch, "\"", 1))
				{
					image{len} = text{pos};
					len++;
					pos++;
					ch{0} = text{pos};
				}



				len = 0;
				pos = pos + 5;

				ch{0} = text{pos};

				while(0 != strncmp(ch, "\"", 1))
				{
					x_text{len} = text{pos};
					len++;
					pos++;
					ch{0} = text{pos};
				}

				x = atof(x_text);


				len = 0;
				pos = pos + 5;

				ch{0} = text{pos};

				while(0 != strncmp(ch, "\"", 1))
				{
					y_text{len} = text{pos};
					len++;
					pos++;
					ch{0} = text{pos};
				}

				y = atof(y_text);


				len = 0;
				pos = pos + 9;

				ch{0} = text{pos};

				while(0 != strncmp(ch, "\"", 1))
				{
					width_text{len} = text{pos};
					len++;
					pos++;
					ch{0} = text{pos};
				}

				width = atof(width_text);


				len = 0;
				pos = pos + 10;

				ch{0} = text{pos};

				while(0 != strncmp(ch, "\"", 1))
				{
					height_text{len} = text{pos};
					len++;
					pos++;
					ch{0} = text{pos};
				}

				height = atof(height_text);


				// The image goes from the line to its place
				g_image = CreatePlane(Disp2D(0));

				SetOptionI(g_image, TAG("ZSRT"), ZSORT_OVERLAY);
				load_image(g_image, g_image_texture, image, 64, 64, 0, -1);
				SetTexture(g_image, g_image_texture, 0);


				new Float:item_x, Float:item_y, Float:item_z;
				GetPos(item, item_x, item_y, item_z, 0);


				new Float:self_x, Float:self_y, Float:self_z;
				GetPos(Self(), self_x, self_y, self_z, 0);


				SetPos(g_image, self_x + item_x, self_y + item_y, 0.0, 0);
				SetScale(g_image, 1.0, 1.0, 1.0);
				AnimScale(g_image, width / float(imgTexOrgWidth()), height / float(imgTexOrgHeight()), 1.0, 100.0, 0.0, ANIM_FUNC_LINEAR);
				AnimMoveLine(g_image, x + width / 2.0, y + height / 2.0, 0.0, 100.0, 0.0, ANIM_FUNC_LINEAR);
				AnimColor(g_image, 1.0, 1.0, 1.0, 1.0, 100.0, 0.0, ANIM_FUNC_LINEAR);

				g_image_line = item;
			}
			else if(0 == strncmp(ch, "F", 1)) // FONT r g b a, from 0 to 255
			{



				len = 0;
				pos = pos + 8;


				ch{0} = text{pos};

				while(0 != strncmp(ch, "\"", 1))
				{
					red_text{len} = text{pos};
					len++;
					pos++;
					ch{0} = text{pos};
				}

				red = atoi(red_text);
				r = float(red) / 255.0;
				clamp(r, 0, 1.0); // not read


				len = 0;
				pos = pos + 5;


				ch{0} = text{pos};

				while(0 != strncmp(ch, "\"", 1))
				{
					green_text{len} = text{pos};
					len++;
					pos++;
					ch{0} = text{pos};
				}

				green = atoi(green_text);
				g = float(green) / 255.0;
				clamp(g, 0, 1.0); // not read


				len = 0;
				pos = pos + 5;


				ch{0} = text{pos};

				while(0 != strncmp(ch, "\"", 1))
				{
					blue_text{len} = text{pos};
					len++;
					pos++;
					ch{0} = text{pos};
				}

				blue = atoi(blue_text);
				b = blue / 255.0;
				clamp(b, 0, 1.0); // not read


				len = 0;
				pos = pos + 5;


				ch{0} = text{pos};

				while(0 != strncmp(ch, "\"", 1))
				{
					alpha_text{len} = text{pos};
					len++;
					pos++;
					ch{0} = text{pos};
				}

				// alpha_text is not converted
				clamp(a, 0, 1.0); // not read

































				SetColor(item, r, g, b, a);
			}
			else {
				pos++;
			}

			ch{0} = text{pos};

			// No end
			if(pos > 256 || 0 == strncmp(ch, "", 1))
			{

				break;
			}
		}
		// After the last "@@"
		if(0 == done) {
			pos = pos + 2;
		} else {
			done = 1;
		}
		ch{0} = text{pos};
		// The text itself
		for(; 0 != strncmp(ch, "", 1); pos++, count++, ch{0} = text{pos})
		{
			shown{count} = text{pos};
		}




		SetOptionS(item, TAG("UTF8"), shown);
	}
	else {
		SetOptionS(item, TAG("UTF8"), text);
	}
	if(0 == strcmp(mode, "INIT"))
	{
		if(listSize() == visible - 1) { // the last line of the page
			g_edge_alphas[1] = a;
		}
	}
	else if(0 == strcmp(mode, "DOWN"))
	{
		new Float:last_alpha; // not read: of the line before the new one
		GetColor(listGetLast(), _, _, _, last_alpha);



		new fading;

		if(ANIM_DONE != AnimGetState(listGetLast(), ANIM_COLOR)) {
			fading = 1;
		}
		if(!fading) // it is dark until it is in the page
		{

			g_edge_alphas[1] = a;
			a = 0.0;
		}
		else
		{








			new Float:last_r, Float:last_g, Float:last_b; // its color at once
			GetColor(listGetLast(), last_r, last_g, last_b);
			AnimColor(listGetLast(), last_r, last_g, last_b, g_edge_alphas[1], 10.0, 0.0, ANIM_FUNC_LINEAR);







			g_edge_alphas[1] = a;
			a = 0.0;
		}
	}
	else if(0 == strcmp(mode, "UP"))
	{
		new Float:first_alpha; // not read: of the line after the new one
		GetColor(listGetAt(0), _, _, _, first_alpha);



		new fading;

		if(ANIM_DONE != AnimGetState(listGetLast(), ANIM_COLOR)) {
			fading = 1;
		}
		if(!fading)
		{

			g_edge_alphas[0] = a;
			a = 0.0;
		}
		else
		{



			new Float:first_r, Float:first_g, Float:first_b; // its color at once
			GetColor(listGetAt(0), first_r, first_g, first_b);
			AnimColor(listGetAt(0), first_r, first_g, first_b, g_edge_alphas[0], 10.0, 0.0, ANIM_FUNC_LINEAR);

			g_edge_alphas[0] = a;
			a = 0.0;
		}
	}

	SetOptionI(item, TAG("ALPH"), BLEND_ADD);



	rescale_label(item, width);
	sleep;

	SetColor(item, r, g, b, a);

	return item;
}

// Narrows it, when its text is laid out
/* @line 1207 */
rescale_label(label, Float:max_width)
{
	new rect[5];
	for(;;)
	{
		GetOptionP(label, TAG("RECT"), rect, 5); // until the text is laid out
		if(rect[0]) { break; }
		sleep;
		continue;
	}

	// In 1/64 of a pixel
	if(rect[3] / 64.0 > max_width)
	{
		SetLocalScale(label, max_width / (rect[3] / 64.0), 1.0, 1.0);
		rect[3] = floatround(64.0 * max_width, 0); // redundant as written
	}
}

/* @line 1232 */
scroll_to_cursor()
{
	new moved;
	new mode[4];

	if(cursor < g_first_visible)
	{
		g_first_visible--;


		if(g_first_item - 1 >= 0)
		{


			new text[64]; // one more line above
			read_line_text(g_first_item - 1, text);
			new item = create_line(-1.0 * interval, text, "UP");

			listInsert(0, item);
			g_first_item--;
		}
		else
		{
		}



		moved = 1;
		mode = "UP";
	}
	else if(cursor >= g_first_visible + visible)
	{
		g_first_visible++;


		if(g_first_item + listSize() < g_line_count)
		{


			new text[64]; // one more line below
			read_line_text(g_first_item + listSize(), text);
			new item = create_line(interval * visible, text, "DOWN");

			listAddLast(item);
		}
		else
		{
		}



		moved = 1;
		mode = "DOWN";
	}

	if(moved)
	{
		fade_lines(float(scroll_speed), 0.0, mode);

		for(new i; i < listSize(); i++)
		{
			new line = i + g_first_item; // all of them move
			new Float:y = interval * (line - g_first_visible);

			AnimMoveLine(listGetAt(i), 0.0, y, 0.0, float(scroll_speed), 0.0, ANIM_FUNC_LINEAR);
		}

		// Until they are there
		while(ANIM_DONE != AnimGetState(listGetLast(), ANIM_MOVE)) {
			wait_ms(20);
		}
	}
}

// The same, without a focus
/* @line 1314 */
scroll_to_where()
{
	new moved;
	new mode[4];






	if(where < g_first_visible)
	{
		g_first_visible--;


		if(g_first_item - 1 >= 0)
		{


			new text[64]; // one more line above
			read_line_text(g_first_item - 1, text);
			new item = create_line(-1.0 * interval, text, "UP");

			listInsert(0, item);
			g_first_item--;
		}
		else
		{
		}



		moved = 1;
		mode = "UP";
	}



	else if(where >= g_first_visible + visible)
	{
		g_first_visible++;


		if(g_first_item + listSize() < g_line_count)
		{


			new text[64]; // one more line below
			read_line_text(g_first_item + listSize(), text);
			new item = create_line(interval * visible, text, "DOWN");

			listAddLast(item);
		}
		else
		{
		}



		moved = 1;
		mode = "DOWN";
	}

	if(moved)
	{
		fade_lines(float(scroll_speed), 0.0, mode);

		for(new i; i < listSize(); i++)
		{
			new line = i + g_first_item; // all of them move
			new Float:y = interval * (line - g_first_visible);


			AnimMoveLine(listGetAt(i), 0.0, y, 0.0, float(scroll_speed), 0.0, ANIM_FUNC_LINEAR);
		}



		// Until they are there
		while(ANIM_DONE != AnimGetState(listGetLast(), ANIM_MOVE)) {
			wait_ms(20);
		}
	}
}

/* @line 1405 */
remove_hidden_lines()
{
	new Float:y;




	GetPos(listGetAt(0), _, y, _, 0);
	// Above the page
	if(y < -1.0 * interval)
	{


		new item = listGetAt(0);

		if(item == g_image_line) {
			close_image(); // with its image
		}
		Destroy(item);
		listRemoveAt(0);
		g_first_item++;
	}




	GetPos(listGetLast(), _, y, _, 0);
	// Below the page
	if(y > interval * visible)
	{


		new item = listGetLast();

		if(item == g_image_line) {
			close_image();
		}
		Destroy(item);
		listRemoveLast();
	}
}

// It goes back into its line
/* @line 1454 */
close_image()
{
	new Float:item_x, Float:item_y, Float:item_z;
	GetPos(g_image_line, item_x, item_y, item_z, 0);


	new Float:self_x, Float:self_y, Float:self_z;
	GetPos(Self(), self_x, self_y, self_z, 0);


	AnimScale(g_image, 0.001, 0.001, 0.001, 100.0, 0.0, ANIM_FUNC_LINEAR);
	AnimMoveLine(g_image, self_x + item_x, self_y + item_y, 0.0, 100.0, 0.0, ANIM_FUNC_LINEAR);
	AnimColor(g_image, 1.0, 1.0, 1.0, 0.0, 100.0, 0.0, ANIM_FUNC_LINEAR);

	while(ANIM_DONE != AnimGetState(g_image, ANIM_MOVE) && ANIM_DONE != AnimGetState(g_image, ANIM_SCALE))
	{

		wait_ms(20);
	}


	Destroy(g_image);
}

// Walks from the last line read to this one
/* @line 1485 */
read_line_text(line, text[])
{
	for(;;)
	{
		if(line == g_node_line)
		{
			domGetData(g_node, _, text, 64);
			return;
		}
		if(line > g_node_line)
		{
			g_node = domNext(g_node);
			g_node_line++;
		}
		else
		{
			g_node = domPrev(g_node);
			g_node_line--;
		}
	}
}

/* @line 1512 */
update_scroll_bar()
{
	if(SCRIPT_FINISHED != ScriptState(g_scroll_bar))
	{

		if(line_focus)
		{
			new Float:top = interval - fontsize + float(cursor) * (interval * float(visible) *
					((float(g_line_count) - float(visible)) / float(g_line_count))) / float(g_line_count); // place of cursor
			SetPubVar(g_scroll_bar, "top", top);
		}
		else
		{
			new Float:top = interval - fontsize + float(g_bar_line) * ((interval * float(visible) -
					float(visible) / float(g_line_count)) / float(g_line_count)); // or how many lines it has moved
			SetPubVar(g_scroll_bar, "top", top);
		}
	}
}

// 1 if the path ends with a dot and the extension
/* @line 1543 */
has_extension(path[], extension[])
{
	new path_len = strlen(path);
	new len = strlen(extension);

	for(new i; i < len; i++) {
		if(toupper(path{path_len - 1 - i}) != toupper(extension{len - 1 - i}))
			return 0;
	}
	if('.' != toupper(path{path_len - 1 - len})) {
		return 0;
	}
	return 1;
}

/* @line 1563 */
load_image(plane, &texture, url[], width, height, keep_shape, mode)
{
	if(0 == strlen(url))
	{
		return;
	}

	new path[256];
	sprintf(path, url); // NOTE: bug: url is the format: the copy ends at a %

	if(has_extension(path, "tm2"))
	{

		imgLoadTim2Start(path);


		new status = wait_tm2_load();

		if(IMG_DONE != status) {
			return;
		}
	}
	else
	{

		imgDecStart(path, width, height, mode, 100, 0);


		new status = wait_image_decode();

		if(IMG_DONE != status) {
			return;
		}
	}
	texture = imgTexID();
	imgKeepTex(texture); // else the next image takes its place

	new Float:aspect = 1.0 * imgTexOrgWidth() / imgTexOrgHeight();


	if(keep_shape)
	{
		new Float:scale[3]; // it fits in the object
		GetLocalScale(plane, scale[0], scale[1], scale[2]);

		if(aspect > 1.0) {
			SetLocalScale(plane, scale[0], scale[1] / aspect, scale[2]);
		} else {
			SetLocalScale(plane, scale[0] * aspect, scale[1], scale[2]);
		}
	} else {
		SetLocalScale(plane, float(imgTexOrgWidth()), float(imgTexOrgHeight()), 1.0); // as large as it is
	}
	return;
}
