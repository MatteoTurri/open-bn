// A text that scrolls: the lines of a TEXTAREA element, two arrows, and an image

#if defined _text_area_included
	#endinput
#endif
#define _text_area_included

const LABEL_MAX = 25;
const LINE_SIZE = 32;

new Float:g_text_r = 0.3;
new Float:g_text_g = 0.3;
new Float:g_text_b = 0.3;
new Float:g_text_a = 0.8;
new g_area_node; // the TEXTAREA
new g_line_node; // the last line that was read
new g_line_node_index;
new g_line_count;
new g_top_line; // the first line that is seen
new g_visible; // lines of the area
new g_label_lines[LABEL_MAX]; // the line of each label
new g_text_size;
new Float:g_line_height;
new g_text_labels[LABEL_MAX];
new g_label_texts[LABEL_MAX][LINE_SIZE];
new g_label_used[LABEL_MAX];
new g_arrows[2]; // up and down
new g_arrow_glows[2];
new g_glow_timer;
new Float:g_arrow_x[2];
new Float:g_arrow_y[2];
new Float:g_text_x;
new Float:g_text_y; // of the first line
new Float:g_text_width = 640.0;
new g_text_align; // ALIGN_*
new g_scroll_timer;
new g_info_image; // 0: none
new Float:g_info_width;
new Float:g_info_height;
new Float:g_info_x;
new Float:g_info_y;
new g_info_plane;
new g_first_blinks;
new g_blink_on; // -1: the first line is not seen
new Float:g_blink_r;
new Float:g_blink_g;
new Float:g_blink_b;
new Float:g_blink_a;
new g_text_root;

// The lines of the TEXTAREA with that id; width 0.0: the one of its columns
/* @line 115 */
stock create_text_area(parent, id[], Float:x, Float:y, columns, lines, size, Float:line_height, Float:arrow_y, Float:width)
{
	new count;
	new Float:half;









	g_text_root = CreateNull(parent);


	half = float(size * columns / 2);
	if(width > 0.0) // the left side
	{
		g_text_x = x - width / 2.0;
	}
	else
	{
		g_text_x = x - half;
	}

	half = float(lines) * line_height;
	half = half / 2.0;
	g_text_y = y + half; // the first line

	// The center of the lines
	if(g_text_align == ALIGN_CENTER)
	{
		g_text_x = x;
	}
	if(width > 0.0)
	{
		g_text_width = width;
	}
	else
	{
		g_text_width = float(size * columns);
	}


	g_visible = lines;
	g_text_size = size;
	g_line_height = line_height;

	g_arrow_x[0] = x; // NOTE: bug: only the upper one, the other keeps its x



	if(0.0 != arrow_y)
	{
		g_arrow_y[0] = y + arrow_y;
		g_arrow_y[1] = y - arrow_y;
	}


	for(new i; i < g_visible; i++)
	{
		g_label_used[i] = 1;
	}
	g_label_used[g_visible] = 0; // the free one, for the line that comes in

	g_top_line = 0;
	g_line_node_index = 0;
	g_line_count = count_text_lines(id);

	// More lines than places
	if(g_visible < g_line_count) { count = g_visible; } else {
		count = g_line_count;
	}
	g_area_node = domFindTag(domRoot(), "TEXTAREA", id, 1);
	assert g_area_node;
	g_line_node = domFirstChild(g_area_node);
	assert g_line_node;


	for(new j; j < count; j++)
	{
		create_line_label(g_text_root, j, g_text_x, g_text_y - j * g_line_height, j);
	}

	for(new k = g_top_line; k < count; k++)
	{
		read_line_text(g_label_texts[k], k);
		SetOptionS(g_text_labels[k], TAG("UTF8"), g_label_texts[k]);
		fit_line_width(g_text_labels[k]);
		Show(g_text_labels[k]);
	}
	if(g_info_image) // an image before the first line
	{
		SetPos(g_text_labels[0], g_text_x + g_info_x, g_text_y, 1.0, 0);
		create_info_plane(g_text_labels[0]);
	}
	g_scroll_timer = CreateNull(Scene(0));

	create_arrows(g_text_root);
}

// Transparent, until the area appears
/* @line 223 */
stock create_line_label(parent, label, Float:x, Float:y, line)
{
	g_text_labels[label] = CreateLabel(parent);
	g_label_lines[label] = line;
	SetPos(g_text_labels[label], x, y, 1.0, 0);
	SetColor(g_text_labels[label], g_text_r, g_text_g, g_text_b, 0.0);
	SetScale(g_text_labels[label], 1.0, 1.0, 1.0);
	SetOptionI(g_text_labels[label], TAG("FONT"), FontID(0));
	SetOptionI(g_text_labels[label], TAG("FSIZ"), g_text_size);
	SetOptionI(g_text_labels[label], TAG("HALN"), g_text_align);
	SetOptionI(g_text_labels[label], TAG("VALN"), ALIGN_TOP);
}

// A line that is too long becomes narrower
/* @line 254 */
stock fit_line_width(label)
{
	new rect[5];

	for(;;)
	{
		GetOptionP(label, TAG("RECT"), rect, 5);
		if(rect[0]) { break; } // it is drawn

		sleep;
		continue;
	}


	if(rect[3] / 64.0 > g_text_width)
	{
		SetLocalScale(label, g_text_width / (rect[3] / 64.0), 1.0, 1.0);
	}
	else {
		SetLocalScale(label, 1.0, 1.0, 1.0);
	}
}

// To be called before create_text_area, like the next two
/* @line 283 */
stock set_text_color(Float:r, Float:g, Float:b, Float:a)
{
	g_text_r = r;
	g_text_g = g;
	g_text_b = b;
	g_text_a = a;
}

/* @line 297 */
stock set_arrow_place(Float:x, Float:up_y, Float:down_y)
{
	g_arrow_x[0] = x;
	g_arrow_x[1] = x;
	g_arrow_y[0] = up_y;
	g_arrow_y[1] = down_y;
}

// ALIGN_*
/* @line 322 */
stock set_text_align(align)
{
	g_text_align = align;
}

// From the last line that was read, up or down
/* @line 333 */
stock read_line_text(text[], line)
{
	line = clamp(line, 0, g_line_count);
	for(;;)
	{
		if(g_line_node_index == line)
		{
			domGetData(g_line_node, _, text, LINE_SIZE);
			return;
		}
		if(g_line_node_index > line)
		{
			g_line_node_index--;
			g_line_node = domPrev(g_line_node, _);
		}
		else if(g_line_node_index < line)
		{
			g_line_node_index++;
			g_line_node = domNext(g_line_node);
		}
	}
}

// A line up or down, if there is one
/* @line 362 */
stock scroll_text(down)
{
	if(down == 1)
	{
		if(g_top_line + g_visible < g_line_count)
		{
			sndSePlay(SE_CURSOR);
			move_lines(1);
			g_top_line++;
		}
	}


	else if(g_top_line > 0)
	{
		sndSePlay(SE_CURSOR);
		move_lines(0);
		g_top_line--;
	}
}

/* @line 390 */
stock find_free_label()
{
	new i;
	new label;

	for(i = 0; i < g_visible + 1; i++)
	{
		if(0 == g_label_used[i])
		{
			label = i;
			break;
		}
	}





	return label;
}

// The new line comes in, and one goes out at the other side
/* @line 417 */
stock move_lines(down)
{
	new Float:shift;
	new Float:x, Float:y, Float:z;
	new label;
	new line;

	label = find_free_label();


	if(0 == down)
	{
		shift = -1.0 * g_line_height;
		line = g_top_line - 1;
	}
	else
	{
		shift = g_line_height;
		line = g_top_line + g_visible;
	}
	read_line_text(g_label_texts[label], line);
	show_new_line(g_label_texts[label], down, line, label);

	// The image comes with it
	if(0 == g_label_lines[label] && g_info_image)
	{
		SetPos(g_text_labels[label], g_text_x + g_info_x, g_text_y + g_line_height, 1.0, 0);
		create_info_plane(g_text_labels[label]);
		fade_in_info(600.0);
	}
	if(g_first_blinks && 0 == g_label_lines[label]) // it blinks again
	{
		g_blink_on = 0;
	}

	for(new i; i < g_visible + 1; i++)
	{
		GetPos(g_text_labels[i], x, y, z, 0);
		AnimMoveLine(g_text_labels[i], x, y + shift, z, 400.0, 0.0, ANIM_FUNC_LINEAR);
	}

	// The line that goes out
	label = find_last_label(down);
	g_label_used[label] = 0;

	AnimColor(g_text_labels[label], g_text_r, g_text_g, g_text_b, 0.0, 400.0, 0.0, ANIM_FUNC_LINEAR);


	if(0 == g_label_lines[label] && g_info_image) { fade_out_info(600.0); }
	if(g_first_blinks && 0 == g_label_lines[label]) { g_blink_on = -1; }

	// The scroll ends with it, see is_text_still
	AnimMoveLine(g_scroll_timer, 0.0, 0.0, 0.0, 400.0, 0.0, ANIM_FUNC_LINEAR);
}

// The highest one going down, else the lowest one
/* @line 478 */
stock find_last_label(down)
{
	new line;
	new label;


	for(new i; i < g_visible + 1; i++)
	{
		if(g_label_used[i] == 1)
		{
			label = i;
			line = g_label_lines[i];
			break;
		}
	}

	for(new j = label + 1; j < g_visible + 1; j++)
	{
		if(g_label_used[j] == 1)
		{
			if((0 == down && line < g_label_lines[j]) || (down == 1 && line > g_label_lines[j]))
			{

				line = g_label_lines[j];
				label = j;
			}
		}
	}

	return label;
}

/* @line 516 */
stock count_text_lines(id[])
{
	new count;
	new area = domFindTag(domRoot(), "TEXTAREA", id, 1);
	assert area;

	new node = domFirstChild(area);
	for(; node; node = domNext(node))
	{
		count++;
	}

	return count;
}

// An image at the left of the first line
/* @line 537 */
stock set_info_image(texture, Float:width, Float:height, Float:x, Float:y)
{
	g_info_image = texture;
	g_info_width = width;
	g_info_height = height;
	g_info_x = x;
	g_info_y = y;
}

// The first line blinks, between its color and this one
/* @line 552 */
stock set_first_line_blink(Float:r, Float:g, Float:b, Float:a)
{
	g_first_blinks = 1;
	g_blink_r = r;
	g_blink_g = g;
	g_blink_b = b;
	g_blink_a = a;
}

/* @line 567 */
stock blink_first_line()
{
	if(g_blink_on < 0) { return; } // it is not seen

	if(ANIM_DONE == AnimGetState(g_text_labels[0], ANIM_COLOR))
	{
		g_blink_on = g_blink_on ^ 1;
		if(g_blink_on)
		{
			AnimColor(g_text_labels[0], g_blink_r, g_blink_g, g_blink_b, g_blink_a, 500.0, 0.0, ANIM_FUNC_LINEAR);
		}
		else
		{
			AnimColor(g_text_labels[0], g_text_r, g_text_g, g_text_b, g_blink_a, 500.0, 0.0, ANIM_FUNC_LINEAR);
		}
	}
}

// At the left of the label of the first line
/* @line 591 */
stock create_info_plane(label)
{
	new Float:x, Float:y, Float:z;
	new rect[5];
	new Float:half;

	GetPos(label, x, y, z, 0); // not read

	for(;;)
	{
		GetOptionP(label, TAG("RECT"), rect, 5);
		if(rect[0]) { break; } // the text is drawn
		sleep;
		continue;
	}
	half = rect[3] / 64.0;
	half = half / 2.0;

	if(IsValidObject(g_info_plane))
	{
		Destroy(g_info_plane);
	}
	g_info_plane = CreatePlane(label);
	SetTexture(g_info_plane, g_info_image, 0);
	SetPos(g_info_plane, -half - g_info_x, g_info_y / 2.0, 1.0, 0);
	SetLocalScale(g_info_plane, g_info_width, g_info_height, 1.0);
	SetOptionI(g_info_plane, TAG("VALN"), ALIGN_CENTER); // no option of a plane, as the next
	SetOptionI(g_info_plane, TAG("HALN"), ALIGN_CENTER);
	SetOptionI(g_info_plane, TAG("VALN"), ALIGN_CENTER); // redundant as written, as the next
	SetOptionI(g_info_plane, TAG("HALN"), ALIGN_CENTER);
	SetColor(g_info_plane, 1.0, 1.0, 1.0, 0.0);
}

/* @line 624 */
stock fade_in_info(Float:time)
{
	if(IsValidObject(g_info_plane))
	{
		AnimColor(g_info_plane, 1.0, 1.0, 1.0, 1.0, time, 0.0, ANIM_FUNC_LINEAR);
	}
}

/* @line 632 */
stock fade_out_info(Float:time)
{
	if(IsValidObject(g_info_plane))
	{
		AnimColor(g_info_plane, 1.0, 1.0, 1.0, 0.0, time, 0.0, ANIM_FUNC_LINEAR);
	}
}

// Up and down, each with a glow that blinks
/* @line 646 */
stock create_arrows(parent)
{
	new texture;


	texture = load_kept_image("scroll", 256, 256);
	for(new i; i < 2; i++)
	{
		g_arrows[i] = CreatePlane(parent);
		SetOptionI(g_arrows[i], TAG("VALN"), ALIGN_CENTER);
		SetOptionI(g_arrows[i], TAG("HALN"), ALIGN_CENTER);
		SetPos(g_arrows[i], g_arrow_x[i], g_arrow_y[i], 0.0, 0);
		SetRot(g_arrows[i], 0.0, 0.0, i * g_pi, 0, 0);
		if(texture)
		{
			SetTexture(g_arrows[i], texture, 0);
			SetLocalScale(g_arrows[i], float(imgTexOrgWidth()), float(imgTexOrgHeight()), 1.0);
		}
		else
		{
			SetLocalScale(g_arrows[i], 0.0, 0.0, 1.0);
		}
		SetColor(g_arrows[i], 1.0, 1.0, 1.0, 0.0);
		Hide(g_arrows[i]);
	}

	texture = load_kept_image("scroll_glow", 256, 256);
	for(new j; j < 2; j++)
	{
		g_arrow_glows[j] = CreatePlane(parent);
		SetOptionI(g_arrow_glows[j], TAG("VALN"), ALIGN_CENTER);
		SetOptionI(g_arrow_glows[j], TAG("HALN"), ALIGN_CENTER);
		SetPos(g_arrow_glows[j], g_arrow_x[j], g_arrow_y[j], 1.0, 0);
		SetRot(g_arrow_glows[j], 0.0, 0.0, j * g_pi, 0, 0);
		if(texture)
		{
			SetTexture(g_arrow_glows[j], texture, 0);
			SetLocalScale(g_arrow_glows[j], float(imgTexOrgWidth()), float(imgTexOrgHeight()), 1.0);
		}
		else
		{
			SetLocalScale(g_arrow_glows[j], 0.0, 0.0, 1.0);
		}
		SetColor(g_arrow_glows[j], 1.0, 1.0, 1.0, 0.0);
		Hide(g_arrow_glows[j]);
	}
	g_glow_timer = CreateNull(Scene(0));
	SetColor(g_glow_timer, 1.0, 1.0, 1.0, 0.0);
	Hide(g_glow_timer);
	reset_glow();
}

new g_glow_on;

// Only towards the lines that are not seen
/* @line 706 */
stock update_arrows()
{
	new Float:r, Float:g, Float:b, Float:a;


	if(g_top_line > 0)
	{
		Show(g_arrows[0]);
		Show(g_arrow_glows[0]);
		AnimColor(g_arrows[0], 1.0, 1.0, 1.0, 1.0, 400.0, 0.0, ANIM_FUNC_LINEAR);
	}
	else
	{
		AnimColor(g_arrows[0], 1.0, 1.0, 1.0, 0.0, 400.0, 0.0, ANIM_FUNC_LINEAR);
		AnimColor(g_arrow_glows[0], 1.0, 1.0, 1.0, 0.0, 400.0, 0.0, ANIM_FUNC_LINEAR);
	}

	if(g_top_line + g_visible < g_line_count)
	{
		Show(g_arrows[1]);
		Show(g_arrow_glows[1]);
		AnimColor(g_arrows[1], 1.0, 1.0, 1.0, 1.0, 400.0, 0.0, ANIM_FUNC_LINEAR);
	}
	else
	{
		AnimColor(g_arrows[1], 1.0, 1.0, 1.0, 0.0, 400.0, 0.0, ANIM_FUNC_LINEAR);
		AnimColor(g_arrow_glows[1], 1.0, 1.0, 1.0, 0.0, 400.0, 0.0, ANIM_FUNC_LINEAR);
	}
	// The two glows blink together
	if(ANIM_DONE == AnimGetState(g_glow_timer, ANIM_COLOR))
	{
		g_glow_on = g_glow_on ^ 1;
		AnimColor(g_glow_timer, 1.0, 1.0, 1.0, 1.0 * g_glow_on, 600.0, 0.0, ANIM_FUNC_LINEAR);
	}
	GetColor(g_glow_timer, r, g, b, a);

	if(g_top_line > 0)
	{
		SetColor(g_arrow_glows[0], r, g, b, a);
	}
	if(g_top_line + g_visible < g_line_count)
	{
		SetColor(g_arrow_glows[1], r, g, b, a);
	}
}

// The same, for a list that is not of this file
/* @line 758 */
stock update_list_arrows(count, top, bottom)
{
	new Float:r, Float:g, Float:b, Float:a;


	if(top > 0)
	{
		Show(g_arrows[0]);
		Show(g_arrow_glows[0]);
		AnimColor(g_arrows[0], 1.0, 1.0, 1.0, 1.0, 400.0, 0.0, ANIM_FUNC_LINEAR);
	}
	else
	{
		AnimColor(g_arrows[0], 1.0, 1.0, 1.0, 0.0, 400.0, 0.0, ANIM_FUNC_LINEAR);
		AnimColor(g_arrow_glows[0], 1.0, 1.0, 1.0, 0.0, 400.0, 0.0, ANIM_FUNC_LINEAR);
	}

	if(count - 1 > bottom)
	{
		Show(g_arrows[1]);
		Show(g_arrow_glows[1]);
		AnimColor(g_arrows[1], 1.0, 1.0, 1.0, 1.0, 400.0, 0.0, ANIM_FUNC_LINEAR);
	}
	else
	{
		AnimColor(g_arrows[1], 1.0, 1.0, 1.0, 0.0, 400.0, 0.0, ANIM_FUNC_LINEAR);
		AnimColor(g_arrow_glows[1], 1.0, 1.0, 1.0, 0.0, 400.0, 0.0, ANIM_FUNC_LINEAR);
	}

	if(ANIM_DONE == AnimGetState(g_glow_timer, ANIM_COLOR))
	{
		g_glow_on = g_glow_on ^ 1;
		AnimColor(g_glow_timer, 1.0, 1.0, 1.0, 1.0 * g_glow_on, 600.0, 0.0, ANIM_FUNC_LINEAR);
	}
	GetColor(g_glow_timer, r, g, b, a);
	if(top > 0)
	{
		SetColor(g_arrow_glows[0], r, g, b, a);
	}
	if(count - 1 > bottom)
	{
		SetColor(g_arrow_glows[1], r, g, b, a);
	}
}

/* @line 810 */
stock reset_glow()
{
	SetColor(g_glow_timer, 1.0, 1.0, 1.0, 0.0);
	g_glow_on = 1;
}

// Can it scroll again? It also makes the first line blink
/* @line 822 */
stock is_text_still()
{
	if(g_first_blinks)
	{
		if(0 == g_top_line)
		{
			blink_first_line();
		}
	}

	if(ANIM_DONE == AnimGetState(g_scroll_timer, ANIM_MOVE))
	{


		return 1;
	}

	return 0;
}

// Out of the area, at the side it comes from
/* @line 868 */
stock show_new_line(text[], down, line, label)
{
	new Float:y;

	if(IsValidObject(g_text_labels[label]))
	{
		Destroy(g_text_labels[label]);
	}

	g_label_used[label] = 1;


	if(0 == down) { y = g_text_y + g_line_height; } else {
		y = g_text_y - g_visible * g_line_height;
	}
	create_line_label(g_text_root, label, g_text_x, y, line);
	SetOptionS(g_text_labels[label], TAG("UTF8"), text);
	fit_line_width(g_text_labels[label]);
	g_label_lines[label] = line; // redundant as written
	Show(g_text_labels[label]);
	SetColor(g_text_labels[label], g_text_r, g_text_g, g_text_b, 0.0); // redundant as written
	AnimColor(g_text_labels[label], g_text_r, g_text_g, g_text_b, g_text_a, 400.0, 0.0, ANIM_FUNC_LINEAR);
	Show(g_text_labels[label]); // redundant as written

	if(0 == g_label_lines[label] && g_info_image)
	{
		if(IsValidObject(g_info_plane)) { Destroy(g_info_plane); }

	}
}

/* @line 905 */
stock fade_out_text(Float:time)
{
	for(new i; i < g_visible + 1; i++)
	{
		if(IsValidObject(g_text_labels[i]))
		{
			AnimColor(g_text_labels[i], g_text_r, g_text_g, g_text_b, 0.0, time, 0.0, ANIM_FUNC_LINEAR);
		}
	}
	fade_out_info(time);
	fade_out_arrows(time);
}

// Faster than the text
/* @line 924 */
stock fade_out_arrows(Float:time)
{
	for(new i; i < 2; i++)
	{
		AnimColor(g_arrows[i], 1.0, 1.0, 1.0, 0.0, time / 3.0, 0.0, ANIM_FUNC_LINEAR);
		AnimColor(g_arrow_glows[i], 1.0, 1.0, 1.0, 0.0, time / 3.0, 0.0, ANIM_FUNC_LINEAR);
	}
	AnimColor(g_glow_timer, 1.0, 1.0, 1.0, 0.0, time / 3.0, 0.0, ANIM_FUNC_LINEAR);
}

/* @line 940 */
stock fade_in_text(Float:time)
{
	new count;

	if(g_visible < g_line_count) { count = g_visible; } else {
		count = g_line_count;
	}

	for(new i; i < count; i++)
	{
		AnimColor(g_text_labels[i], g_text_r, g_text_g, g_text_b, g_text_a, time, 0.0, ANIM_FUNC_LINEAR);
	}

	if(g_visible < g_line_count)
	{
		fade_in_arrows(time);
	}
}

/* @line 965 */
stock fade_in_arrows(Float:time)
{
	for(new i; i < 2; i++)
	{
		SetColor(g_arrows[i], 1.0, 1.0, 1.0, 0.0);
		AnimColor(g_arrows[i], 1.0, 1.0, 1.0, 1.0, time, 0.0, ANIM_FUNC_LINEAR);
		SetColor(g_arrow_glows[i], 1.0, 1.0, 1.0, 0.0);
		AnimColor(g_arrow_glows[i], 1.0, 1.0, 1.0, 1.0, time, 0.0, ANIM_FUNC_LINEAR);
	}
}

/* @line 982 */
stock destroy_text()
{
	for(new i; i < g_visible + 1; i++)
	{
		if(IsValidObject(g_text_labels[i]))
		{
			Destroy(g_text_labels[i]);
		}
	}
	destroy_arrows();
}

/* @line 1017 */
stock destroy_arrows()
{
	for(new i; i < 2; i++)
	{
		if(IsValidObject(g_arrows[i])) { Destroy(g_arrows[i]); }
		if(IsValidObject(g_arrow_glows[i])) { Destroy(g_arrow_glows[i]); }
	}
	if(IsValidObject(g_glow_timer))
	{
		Destroy(g_glow_timer);
	}
}
