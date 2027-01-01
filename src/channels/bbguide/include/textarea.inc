// A text area: lines that scroll, with a cursor or an index, images and actions

#if defined _textarea_included
	#endinput
#endif
#define _textarea_included

const LINE_MAX = 256;
const INDEX_MAX = 128; // items of the index
const IMAGE_MAX = 4; // at the same time
const KNOWN_IMAGE_MAX = 32;
const ACTION_MAX = 32;

forward Float:get_line_y(obj);

// What the page of the text area has to define
forward on_step();
forward on_index_up();
forward on_index_down();
forward get_step_delay();
forward get_scroll_time();
forward get_scroll_accel();
forward get_fade_lines();

public manager; // gets "DECP" (circle) and "RETP" (cross)
public focus; // the frame of the focus
public padhelp; // not used
public active; // the cursor is on the lines
public cursor; // line; without line_focus the item or the action to start from
public where; // the line to keep in view, without line_focus
new g_line_count; // of the text
public visible = 8; // lines
public Float:width = 400.0; // of the lines
public sb = 1; // with the scroll bar
public line_focus; // a cursor on the lines, else the text scrolls
public Float:interval = 20.0; // between the lines
public font_align; // ALIGN_*
public fontsize = 15;
public Float:meta_alpha = 0.8; // not read
public enable_pad = 1; // 0 while the page changes
public scroll_speed = 1; // of a step, in ms
public action_id = -1; // number of the action with the focus
new g_list_top; // line of the first object
new g_top_line; // the first line that is seen
new g_text_node; // the TEXTAREA
new g_line_node; // the last line that was read
new g_line_node_index;
new g_text_id[32];
new g_scroll_bar;
new g_at_top; // where is the line at the top
new g_at_bottom = 1; // where is the line at the bottom
new g_page_line; // not read
new g_still = 1; // it has not moved yet
new g_images[IMAGE_MAX]; // of the lines
new g_image_lines[IMAGE_MAX]; // -1 for a free place
new Float:g_image_x[IMAGE_MAX]; // not read
new Float:g_image_y[IMAGE_MAX]; // not read
new Float:g_image_h[IMAGE_MAX];
new Float:g_image_shown_h[IMAGE_MAX];
new Float:g_image_trim_y[IMAGE_MAX];
new Float:g_known_image_h[KNOWN_IMAGE_MAX]; // the heights, also of the ones that are gone
new g_known_image_lines[KNOWN_IMAGE_MAX];
new g_action_lines[ACTION_MAX]; // the lines with an action
new g_action_ids[ACTION_MAX]; // and its number
new g_action_count;
new g_action; // the one with the focus, -1 for none
new g_index_steps[INDEX_MAX]; // lines of each item of the index
public intIndexNum; // 0: no index
public intIndexPointer; // the item with the focus
public Float:voffset; // from the top of a line to its center
new g_line_read[LINE_MAX]; // the text is in g_line_texts
new g_line_texts[LINE_MAX][64];
new g_focus_setter; // its script is SetFocusDecWait
new g_list_root; // of the lines: this one moves
new g_last_tick; // the frame before
new g_tick;
new g_scrolling_up;
new g_scrolling_down;
new Float:g_scroll_lag; // how far the list moves in this frame

/* @line 205 */
stock init_text_area()
{
	new i;


	for(i = 0; i < IMAGE_MAX; i++)
	{
		g_images[i] = 0;
		g_image_lines[i] = -1;
	}
	for(i = 0; i < KNOWN_IMAGE_MAX; i++)
	{
		g_known_image_h[i] = 0.0;
		g_known_image_lines[i] = -1;
	}


	for(i = 0; i < ACTION_MAX; i++)
	{
		g_action_lines[i] = -1;
		g_action_ids[i] = 0;
	}
	g_action_count = 0;
	g_action = -1;
	action_id = -1;


	for(i = 0; i < LINE_MAX; i++)
	{
		g_line_read[i] = 0;
	}

	// The middle of the text
	voffset = float(fontsize) / 2.0;


	for(i = 0; i < INDEX_MAX; i++)
	{
		g_index_steps[i] = 1; // a line each
	}
	intIndexNum = 0;
	intIndexPointer = 0;

	// One object for a script, one for all the lines
	g_focus_setter = CreateNull(Self());


	g_list_root = CreateNull(Self());
	SetPos(g_list_root, 0.0, 0.0, 0.0, 0);
}

// From the arguments of the script
/* @line 261 */
stock read_text_area_args()
{
	new value[64];

	// Of the TEXTAREA
	GetArg("id", g_text_id, 32);
	assert g_text_id[0];

	// The public variables are the default
	GetArg("sb", value, 64);
	if(0 != strcmp(value, "")) {
		if(0 == strcmp(value, "true")) {
			sb = 1;
		} else {
			sb = 0;
		}
	}

	GetArg("visible", value, 64);
	if(0 != strcmp(value, "")) {
		visible = atoi(value);
	}
	// Where to start
	GetArg("cursor_pos", value, 64);
	if(0 != strcmp(value, "")) {
		cursor = atoi(value);
	} else {
		cursor = 0;
	}
	// A menu, or a text
	GetArg("line_focus", value, 64);
	if(0 == strcmp(value, "true")) {
		line_focus = 1;
	} else {
		line_focus = 0;
	}
}

// On the left of the text
/* @line 303 */
stock create_scroll_bar()
{
	if(sb == 1)
	{
		g_scroll_bar = CreateNull(Self());

		new Float:x, Float:y, Float:z;
		GetPos(Self(), x, y, z, 0);
		// X is the point of the alignment of the lines
		if(ALIGN_LEFT == font_align) {
			SetPos(g_scroll_bar, -25.0 - 5.0 / 2.0, (interval * float(visible) - (interval - fontsize)) / 2.0, z, 0);
		} else if(font_align == ALIGN_CENTER) {
			SetPos(g_scroll_bar, -25.0 - 5.0 / 2.0 - width / 2.0, (interval * float(visible) - (interval - fontsize)) / 2.0, z, 0);
		} else {
			SetPos(g_scroll_bar, -25.0 - 5.0 / 2.0 - width, (interval * float(visible) - (interval - fontsize)) / 2.0, z, 0);
		}
		SetOptionI(g_scroll_bar, TAG("ZSRT"), ZSORT_NONE);
		AttachScript(g_scroll_bar, _, "scroll_bar");
		SetPubVar(g_scroll_bar, "manager", manager);
		SetPubVar(g_scroll_bar, "focus", focus);
		SetPubVar(g_scroll_bar, "height", interval * visible - (interval - fontsize));
		SetPubVar(g_scroll_bar, "top", 0); // from 0.0 to 1.0
		SetPubVar(g_scroll_bar, "length", float(visible) / float(g_line_count));
	}
}

// Counts the lines and reads the index: the lines of each item, "2;1;4;"
/* @line 334 */
stock read_lines()
{
	new value[64];
	new i;


	g_text_node = domFindTag(domRoot(), "TEXTAREA", g_text_id, 0);
	assert g_text_node;

	// An element for each line
	g_line_count = count_children(g_text_node);
	assert g_line_count;

	// Not more than there are
	visible = clamp(visible, 0, g_line_count);

	// The index
	if(get_tag_attr("TEXTAREA", g_text_id, "value", value, 64))
	{
		for(i = 0; 0 != value{i}; i++) {
			g_index_steps[intIndexNum] = 0;
			while(';' != value{i}) {
				g_index_steps[intIndexNum] = g_index_steps[intIndexNum] * 10 + value{i} - '0';
				i++;
			}
			intIndexNum++;
		}


		g_top_line = 0;
		for(i = 0; i < cursor; i++) { // the cursor is an item
			g_top_line = g_top_line + g_index_steps[i];
			intIndexPointer++;
		}
	}
	else
	{
		// The cursor on the last line
		g_top_line = max(0, cursor - (visible - 1));
	}


	seek_top_line(g_text_node);


	g_list_top = g_top_line;


	g_page_line = g_top_line;


	if(!line_focus) {
		where = g_top_line + (visible - 1); // the last line that is seen
		if(0 < g_top_line) {
			g_still = 0;
		}
	}
}

// One more than the ones that are seen
/* @line 397 */
stock create_lines()
{
	new i;





	// The top line at 0
	SetPos(g_list_root, 0.0, -float(g_top_line) * interval, 0.0, 0);

	for(i = 0; i < visible + 1; i++)
	{
		new line = i + g_list_top;
		if(g_line_count <= line) { break; }

		read_line_text(line, g_line_texts[line]);

		new line_obj = create_line(line, g_line_texts[line], "INIT"); // g_line_read stays 0 for them

		listAddLast(line_obj);
	}
}

// Until the texts are drawn
/* @line 427 */
stock wait_lines_ready()
{
	new i;


	for(;;)
	{
		new busy;

		for(i = 0; i < listSize(); i++)
		{
			new line_obj = listGetAt(i);

			// StrTexDecWait is still there
			if(SCRIPT_NONE != ScriptState(line_obj)) {
				busy = 1;
			}
		}

		if(!busy) {
			break;
		} else {
			sleep;
		}
	}
}

// 1: it has moved
/* @line 465 */
stock cursor_up()
{
	if(cursor > 0)
	{
		cursor--; // the line above

		on_step();

		scroll_to_cursor();
		focus_cursor_line();

		return 1;
	}

	return 0;
}

// The same, without a cursor: where is the line at the top, then
/* @line 489 */
stock scroll_up()
{
	if(where > 0 && !g_still)
	{
		g_page_line--;
		// From the last line to the first
		if(g_at_bottom) {
			where = where - visible;

			g_at_top = 1;
			g_at_bottom = 0;
		}
		else {
			where--;
			g_at_top = 1;
			g_at_bottom = 0;
		}

		on_step();

		scroll_to_cursor();

		update_action_focus("UP");
		return 1;
	}
	// The text does not move, the focus can
	update_action_focus("UP");
	return 0;
}

/* @line 526 */
stock step_up()
{
	if(line_focus) {
		return cursor_up();
	}


	return scroll_up();
	// Never reached
	return 0;
}

// A line, or an item of the index
/* @line 544 */
stock move_up()
{
	new moved;

	// A line
	if(!intIndexNum) {
		moved = step_up();
	}
	else
	{

		if(0 < intIndexPointer) {
			on_index_up();
			set_focus(focus, 0, 0, 0.5, 60.0, 60.0, 150.0, 1, 1); // no focus on the way
		}
		// All the lines of the item above
		for(new i; 0 < intIndexPointer && i < g_index_steps[intIndexPointer - 1]; i++) {
			if(step_up()) { moved = 1; }

		}
		if(0 < intIndexPointer)
		{
			intIndexPointer--;

			// The item is at the top
			set_focus_later(g_focus_setter, focus, listGetAt(g_top_line - g_list_top), 150.0, 1);
		}
	}

	return moved;
}

/* @line 589 */
stock cursor_down()
{
	if(cursor < g_line_count - 1)
	{
		cursor++; // the line below

		on_step();

		scroll_to_cursor();
		focus_cursor_line();

		return 1;
	}

	return 0;
}

// where is the line at the bottom, then
/* @line 614 */
stock scroll_down()
{
	if(where < g_line_count - 1)
	{
		g_page_line++;
		// The first move
		if(g_still) {
			g_still = 0;
		}
		if(g_at_top) { // from the first line to the last
			where = where + visible;
			g_at_top = 0;
			g_at_bottom = 1;
		}
		else {
			where++;
			g_at_top = 0;
			g_at_bottom = 1;
		}

		on_step();

		scroll_to_cursor();

		update_action_focus("DOWN");

		return 1;
	}
	// The text does not move, the focus can
	update_action_focus("DOWN");

	return 0;
}

/* @line 655 */
stock step_down()
{
	if(line_focus) {
		return cursor_down();
	}


	return scroll_down();
	// Never reached
	return 0;
}

/* @line 673 */
stock move_down()
{
	new moved;

	// A line
	if(!intIndexNum) {
		moved = step_down();
	}
	else
	{

		if(intIndexPointer < intIndexNum - 1) {
			on_index_down();
			set_focus(focus, 0, 0, 0.5, 60.0, 60.0, 150.0, 1, 1); // no focus on the way
		}
		// All the lines of this item
		for(new i; intIndexPointer < intIndexNum - 1 && i < g_index_steps[intIndexPointer]; i++) {
			if(step_down()) { moved = 1; }

		}
		if(intIndexPointer < intIndexNum - 1)
		{
			intIndexPointer++;

			// The item is at the top
			set_focus_later(g_focus_setter, focus, listGetAt(g_top_line - g_list_top), 150.0, 1);
		}
	}

	return moved;
}

// Once the text of target is drawn
/* @line 719 */
stock set_focus_later(setter, focus_obj, target, Float:move_ms, smooth)
{
	if(SCRIPT_NONE != ScriptState(setter)) { // only the last one counts
		Abort(setter);
	}
	new args[64];
	new smooth_str[16];

	if(smooth) {
		smooth_str = "true";
	} else {
		smooth_str = "false";
	}
	sprintf(args, "focus=%d;focused=%d;move_time=%f;smooth=%s", focus_obj, target, move_ms, smooth_str);
	AttachScript(setter, "SetFocusDecWait", "textarea", args);
}

// The text area: attached by the page, with arguments
/* @line 743 */
public TextAreaScript()
{
	assert manager; // the page has set it already


	init_text_area();



	read_text_area_args();


	read_lines();


	create_lines();


	trim_images();


	wait_lines_ready();


	create_scroll_bar();


	update_scroll_bar();

	// The lines appear
	update_line_alpha(0, 1);

	// The first one
	while(ANIM_DONE != AnimGetState(listGetAt(0), ANIM_COLOR)) {
		sleep;
	}
	// The cursor
	if(line_focus) {
		active = 1;
		focus_cursor_line();
	}
	else
	{
		// The first action, then as many as the page wants
		update_action_focus("INIT");

		for(new i; i < cursor; i++) {
			update_action_focus("DOWN");
		}
	}

	// The frame on the item
	if(intIndexNum) {
		set_focus_later(g_focus_setter, focus, listGetAt(g_top_line - g_list_top), 150.0, 1);
	}












	new step_tick = tickcount();
	new now = step_tick; // redundant as written, as hold_now
	new hold_tick = tickcount();
	new hold_now = hold_tick;
	new can_step;
	new held_long;

	new step_time = get_scroll_time();
	new holding_down;
	new holding_up;

	const REPEAT_WAIT = 200; // of a button that is held, in ms
	const SCROLL_TIME_MIN = 40;


	g_tick = tickcount();

	for(;;)
	{

		g_last_tick = g_tick;

		sleep;


		g_tick = tickcount();



		new held;
		new pressed;
		new released;
		new repeated;
		PadState(held, pressed, released, repeated, -1);

		// The page can change them
		if(line_focus) {
			cursor = clamp(cursor, 0, g_line_count - 1);
		}
		else if(g_at_top == 1) {
			where = clamp(where, 0, g_line_count - 1 - visible);
		} else {
			where = clamp(where, visible - 1, g_line_count - 1);
		}

		now = tickcount();
		if(get_step_delay() <= now - step_tick) { // time for another step
			can_step = 1;
		}
		// Released
		if(!(held & PAD_UP)) {
			holding_up = 0;
		}
		if(!(held & PAD_DOWN)) {
			holding_down = 0;
		}


		hold_now = tickcount();
		if(holding_up || holding_down) {
			if(REPEAT_WAIT <= hold_now - hold_tick) { // held
				held_long = 1;
			}
		} else {
			step_time = get_scroll_time(); // a new button: slow again
			scroll_speed = step_time;
			hold_tick = hold_now;
			held_long = 0;
		}

		// The page changes: no more buttons
		if(can_step) {
			can_step = enable_pad;
		}
		// At once, then again and again
		if(held & PAD_UP && holding_up == held_long && can_step)
		{
			can_step = 0;
			step_tick = now;


			if(held_long && holding_up && SCROLL_TIME_MIN < step_time) {
				if(SCROLL_TIME_MIN < step_time) { // redundant as written
					step_time = step_time - get_scroll_accel(); // faster
					if(step_time <= SCROLL_TIME_MIN - 1) { step_time = SCROLL_TIME_MIN; }
				}
			}
			scroll_speed = step_time;

			holding_up = 1;
			holding_down = 0;
			g_scrolling_up = move_up();
			g_scrolling_down = 0;
		}


		else if(held & PAD_DOWN && holding_down == held_long && can_step)
		{
			can_step = 0;
			step_tick = now;


			if(held_long && holding_down && SCROLL_TIME_MIN < step_time) {
				if(SCROLL_TIME_MIN < step_time) { // redundant as written
					step_time = step_time - get_scroll_accel();
					if(step_time <= SCROLL_TIME_MIN - 1) { step_time = SCROLL_TIME_MIN; }
				}
			}
			scroll_speed = step_time;

			holding_down = 1;
			holding_up = 0;
			g_scrolling_down = move_down();
			g_scrolling_up = 0;
		}


		else if(pressed & PAD_CIRCLE && can_step) // for the page
		{
			can_step = 0;
			step_tick = now;

			SendMessage(manager, TAG("DECP"), cursor, g_top_line, intIndexPointer, 0);
		}












		else if(pressed & PAD_CROSS && can_step)
		{
			can_step = 0;
			step_tick = now;

			SendMessage(manager, TAG("RETP"), cursor, g_top_line, intIndexPointer, 0);
		}










		// Arrived
		if(ANIM_DONE == AnimGetState(g_list_root, ANIM_MOVE)) {
			g_scrolling_up = 0;
			g_scrolling_down = 0;
			g_scroll_lag = 0.0;
		}

		// The lines on the other side
		if(g_scrolling_up) {
			drop_lines_below();
		} else if(g_scrolling_down) {
			drop_lines_above();
		}
		// As it is in this frame
		trim_images();


		update_scroll_bar();


		update_line_alpha(1, get_fade_lines());


		new msg, a, b;
		while(RecvMessage(msg, a, b)) // throw away the messages
		{
		}
	}
	return;
}

/* @line 997 */
stock count_children(node)
{
	new count;

	new child = domFirstChild(node);
	for(; child; child = domNext(child)) {
		count++;
	}

	return count;
}

// From the first element to the one of the top line
/* @line 1012 */
stock seek_top_line(node)
{
	new index;

	new child = domFirstChild(node);
	g_line_node = child;
	for(; child; child = domNext(child)) {
		if(g_top_line == index) {
			g_line_node = child;
			g_line_node_index = index;
			break;
		}
		index++;
	}
}

// How far the list moves in this frame
/* @line 1033 */
stock update_scroll_lag()
{
	new Float:x, Float:y, Float:z;
	GetPos(g_list_root, x, y, z, 0);
	// What is left of the way
	g_scroll_lag = float(g_top_line) * interval + y;
	g_scroll_lag = g_scroll_lag / float(scroll_speed);
	g_scroll_lag = g_scroll_lag * (g_tick - g_last_tick);
}

// After this frame
/* @line 1048 */
stock Float:get_line_y(obj)
{
	new Float:x, Float:y, Float:z;
	new Float:obj_x, Float:obj_y, Float:obj_z;
	GetPos(obj, obj_x, obj_y, obj_z, 0);
	GetOffPos(g_list_root, x, y, z, obj_x, obj_y - g_scroll_lag, obj_z, Self());

	return y;
}

/* @line 1062 */
stock focus_cursor_line()
{
	if(line_focus) // redundant as written: its callers test it
	{
		new Float:r, Float:g, Float:b, Float:a;

		GetColor(listGetAt(cursor - g_list_top), r, g, b, a);
		SetColor(listGetAt(cursor - g_list_top), r, g, b, 1.0); // lit at once
	}

	set_focus_later(g_focus_setter, focus, listGetAt(cursor - g_list_top), 50.0, 1);
	// It opens from a point
	SetScale(focus, 1.0, 1.0, 1.0);
}

// The lines appear and disappear at the edges
/* @line 1084 */
stock update_line_alpha(animate, fade)
{
	for(new i; i < listSize(); i++)
	{
		new line = i + g_list_top;
		new Float:r;
		new Float:g;
		new Float:b;
		new Float:alpha;

		new line_obj = listGetAt(i);

		GetColor(line_obj, r, g, b, alpha);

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
		} else {
			alpha = 1.0; // redundant as written
		}


		new Float:y = get_line_y(line_obj);

		new Float:duration = float(scroll_speed) < 50.0 ? 50.0 : float(scroll_speed); // at least 50 ms
		new Float:margin = 1.0;

		// Over the first line
		if(y < 0.0 + voffset - margin - margin)
		{
			// Out of the area
			if(y < -1.0 * interval + voffset - margin - margin || !animate || !fade) {
				SetColor(line_obj, r, g, b, 0.0);
			}
			else
			{
				AnimColor(line_obj, r, g, b, 0.0, duration, 0.0, ANIM_FUNC_LINEAR);
			}
		}


		else if(interval * float(visible) - voffset + margin < y) // under the last one
		{
			// Out of the area
			if(interval * float(visible + 1) - voffset + margin < y || !animate || !fade) {
				SetColor(line_obj, r, g, b, 0.0);
			}
			else
			{
				AnimColor(line_obj, r, g, b, 0.0, duration, 0.0, ANIM_FUNC_LINEAR);
			}
		}





		else if(interval + voffset - margin - margin < y && y < interval * float(visible - 1) - voffset + margin && animate && fade) { // far from the edges
			AnimColor(line_obj, r, g, b, 1.0, 50.0, 0.0, ANIM_FUNC_LINEAR);
		}

		else if(fade) {
			AnimColor(line_obj, r, g, b, alpha, duration, 0.0, ANIM_FUNC_LINEAR);
		}
		else
		{
			SetColor(line_obj, r, g, b, alpha);
		}
	}
}

// A line of text; it can begin with an image, a color or an action
/* @line 1176 */
stock create_line(line, text[], how[])
{
	new plane = CreatePlane(g_list_root);

	if(0 == strcmp(how, "INIT")) {
		if(line_focus) {
			SetColor(plane, 0.215, 0.708, 0.999, 0.0);
		} else {
			SetColor(plane, 0.7843, 0.7843, 0.7843, 0.0);
		}
	}
	else if(line_focus) { // redundant as written
		SetColor(plane, 0.215, 0.708, 0.999, 0.0);
	} else {
		SetColor(plane, 0.7843, 0.7843, 0.7843, 0.0);
	}





	new Float:r, Float:g, Float:b, Float:alpha; // the values set here are not read

	if(line_focus)
	{
		r = 0.215;
		g = 0.708;
		b = 0.999;

		if(active && 0 == strcmp(how, "INIT") && 0 == listSize()) {
			alpha = 1.0;
		} else if(0 == strcmp(how, "INIT")) {
			alpha = 0.2;
		} else {
			alpha = 1.0;
		}
	}
	else {
		r = 0.7843;
		g = 0.7843;
		b = 0.7843;
		alpha = 0.8;
	}



	// First a mark, @@I..., @@F... or @@A..., then @@ and the text
	if(0 == strncmp(text, "@@", 2))
	{
		new body[256];
		new ch[256];
		new pos = 2, body_len, len;
		new stop; // always 0


		new value[256];
		new x_str[8];
		new y_str[8];
		new Float:x, Float:y;
		new w_str[8];
		new h_str[8];
		new Float:w, Float:h;


		new red, green, blue;
		new red_str[8], green_str[8], blue_str[8], alpha_str[8]; // alpha_str is not read
		// One character at a time
		ch{0} = text{pos};

		while(0 != strncmp(ch, "@", 1) && 0 == stop)
		{


			// An image: src, x, y, w and h
			if(0 == strncmp(ch, "I", 1))
			{
				len = 0;
				pos = pos + 9;

				ch{0} = text{pos};

				while(0 != strncmp(ch, "\"", 1))
				{
					value{len} = text{pos};
					len++;
					pos++;
					ch{0} = text{pos};
				}


				len = 0;
				pos = pos + 5;

				ch{0} = text{pos};

				while(0 != strncmp(ch, "\"", 1))
				{
					x_str{len} = text{pos};
					len++;
					pos++;
					ch{0} = text{pos};
				}

				x = atof(x_str);

				len = 0;
				pos = pos + 5;

				ch{0} = text{pos};

				while(0 != strncmp(ch, "\"", 1))
				{
					y_str{len} = text{pos};
					len++;
					pos++;
					ch{0} = text{pos};
				}

				y = atof(y_str);
				if(y < 0.5 * -interval) { y = 0.5 * -interval; } // not more than half a line away
				if(y > 0.5 * interval) { y = 0.5 * interval; }

				len = 0;
				pos = pos + 5;

				ch{0} = text{pos};

				while(0 != strncmp(ch, "\"", 1))
				{
					w_str{len} = text{pos};
					len++;
					pos++;
					ch{0} = text{pos};
				}

				w = atof(w_str);

				len = 0;
				pos = pos + 5;

				ch{0} = text{pos};

				while(0 != strncmp(ch, "\"", 1))
				{
					h_str{len} = text{pos};
					len++;
					pos++;
					ch{0} = text{pos};
				}

				h = atof(h_str);

				new i;
				new slot = -1; // a free place, or none if the line has its image
				for(i = 0; i < IMAGE_MAX; i++)
				{
					if(g_image_lines[i] == line)
					{
						slot = -1;
						break;
					}
					if(g_image_lines[i] < 0)
					{
						slot = i;
					}
				}

				if(slot >= 0)
				{
					// Over the lines, moves with them
					g_images[slot] = CreateNull(g_list_root);
					SetPos(g_images[slot], x, float(line) * interval + y, 0.0, 0);

					g_image_lines[slot] = line;

					sprintf(value, "src=%s", value);
					AttachScript(g_images[slot], _, "trim_tex", value);
					SetPubVar(g_images[slot], "iTexWidth", floatround(w, 0));
					SetPubVar(g_images[slot], "iTexHeight", floatround(h, 0));
					SetPubVar(g_images[slot], "iTrimW", floatround(w, 0));
					SetPubVar(g_images[slot], "iTrimH", floatround(h, 0));
					SetPubVar(g_images[slot], "iHAlign", ALIGN_LEFT);
					SetPubVar(g_images[slot], "iVAlign", ALIGN_LEFT); // 0: the top
					SetPubVar(g_images[slot], "iZType", ZSORT_OVERLAY);


					g_image_h[slot] = h;
					g_image_shown_h[slot] = h;
					g_image_trim_y[slot] = 0.0;
					g_image_x[slot] = x;
					g_image_y[slot] = y;

					// Its height, for show_images_over
					for(i = 0; i < KNOWN_IMAGE_MAX; i++)
					{
						if(g_known_image_lines[i] < 0 && g_known_image_lines[i] != line) // redundant as written
						{


							g_known_image_lines[i] = line;
							g_known_image_h[i] = h;
							break;
						}
						else if(g_known_image_lines[i] == line)
						{

							break;
						}
					}
				}
			}




			else if(0 == strncmp(ch, "F", 1)) // a color: r, g, b and a, from 0 to 255
			{



				len = 0;
				pos = pos + 8;


				ch{0} = text{pos};

				while(0 != strncmp(ch, "\"", 1))
				{
					red_str{len} = text{pos};
					len++;
					pos++;
					ch{0} = text{pos};
				}

				red = atoi(red_str);
				r = float(red) / 255.0;
				clamp(r, 0, 1.0); // not read

				len = 0;
				pos = pos + 5;


				ch{0} = text{pos};

				while(0 != strncmp(ch, "\"", 1))
				{
					green_str{len} = text{pos};
					len++;
					pos++;
					ch{0} = text{pos};
				}

				green = atoi(green_str);
				g = float(green) / 255.0;
				clamp(g, 0, 1.0); // not read

				len = 0;
				pos = pos + 5;


				ch{0} = text{pos};

				while(0 != strncmp(ch, "\"", 1))
				{
					blue_str{len} = text{pos};
					len++;
					pos++;
					ch{0} = text{pos};
				}

				blue = atoi(blue_str);
				b = blue / 255.0;
				clamp(b, 0, 1.0); // not read

				len = 0;
				pos = pos + 5;


				ch{0} = text{pos};

				while(0 != strncmp(ch, "\"", 1))
				{
					alpha_str{len} = text{pos};
					len++;
					pos++;
					ch{0} = text{pos};
				}

				// alpha_str is not converted
				clamp(alpha, 0, 1.0); // not read

				SetColor(plane, r, g, b, 0.0);
			}



			else if(0 == strncmp(ch, "A", 1)) // an action: its number
			{
				len = 0;
				pos = pos + 15;

				ch{0} = text{pos};

				while(0 != strncmp(ch, "\"", 1))
				{
					value{len} = text{pos};
					len++;
					pos++;
					ch{0} = text{pos};
				}

				// As a link
				SetColor(plane, 0.2156, 0.7058, 1.0, 0.0);


				new i;
				for(i = 0; i < ACTION_MAX; i++)
					if(g_action_lines[i] < 0 && g_action_lines[i] != line) { // redundant as written
						g_action_lines[i] = line;
						g_action_ids[i] = atoi(value);
						g_action_count++;
						break;
					}
					else if(g_action_lines[i] == line) { break; }
			}
			else
			{
				pos++;
			}

			ch{0} = text{pos};
			// The text has ended
			if(pos > 256 || 0 == strncmp(ch, "", 1))
			{
				break;
			}
		}

		if(0 == stop) {
			pos = pos + 2;
		} else {
			stop = 1;
		}
		ch{0} = text{pos};
		// The rest is the text
		for(; 0 != strncmp(ch, "", 1); pos++, body_len++, ch{0} = text{pos})
		{
			body{body_len} = text{pos};
		}
		{


			new args[64];
			sprintf(args, "fontsize=%d;align=%d;width=%f", fontsize, font_align, width);
			AttachScript(plane, "StrTexDecWait", "textarea", args); // it draws the text
			SendMessageStr(plane, TAG("TEXT"), body);


			SetPos(plane, 0.0, float(line) * interval + voffset, 0.0, 0);
			SetLocalScale(plane, 0.0, 0.0, 0.0); // nothing until then
		}
	}
	else
	{

		new args[64];
		sprintf(args, "fontsize=%d;align=%d;width=%f", fontsize, font_align, width);
		AttachScript(plane, "StrTexDecWait", "textarea", args);
		SendMessageStr(plane, TAG("TEXT"), text);


		SetPos(plane, 0.0, float(line) * interval + voffset, 0.0, 0);
		SetLocalScale(plane, 0.0, 0.0, 0.0);
	}


	SetOptionI(plane, TAG("ALPH"), BLEND_ADD);

	return plane;
}

// Scrolls by a line when the cursor, or where, is outside, and creates the line that comes in
/* @line 1562 */
stock scroll_to_cursor()
{
	new moved;
	// Up
	if((line_focus && cursor < g_top_line) || (!line_focus && where < g_top_line))
	{
		g_top_line--;


		if(g_list_top - 1 >= 0)
		{
			if(!g_line_read[g_list_top - 1]) {
				read_line_text(g_list_top - 1, g_line_texts[g_list_top - 1]); // the first time
				g_line_read[g_list_top - 1] = 1;
			}

			new line_obj = create_line(g_list_top - 1, g_line_texts[g_list_top - 1], "UP");

			listInsert(0, line_obj);
			g_list_top--;
			// An image can begin over it
			show_images_over(g_list_top - 1);
		}

		moved = 1;
	}
	else if((line_focus && cursor >= g_top_line + visible) || (!line_focus && where >= g_top_line + visible)) // down
	{
		g_top_line++;


		if(g_list_top + listSize() < g_line_count)
		{
			if(!g_line_read[g_list_top + listSize()]) {
				read_line_text(g_list_top + listSize(), g_line_texts[g_list_top + listSize()]);
				g_line_read[g_list_top + listSize()] = 1;
			}

			new line_obj = create_line(g_list_top + listSize(), g_line_texts[g_list_top + listSize()], "DOWN");

			listAddLast(line_obj);
		}

		moved = 1;
	}

	if(moved)
	{

		update_scroll_lag();

		// All the lines together
		AnimMoveLine(g_list_root, 0.0, -float(g_top_line) * interval, 0.0, float(scroll_speed), 0.0,
				ANIM_FUNC_LINEAR);
	}
}

/* @line 1624 */
stock destroy_image(slot)
{
	Destroy(g_images[slot]);
	g_image_lines[slot] = -1;
}

// The ones out of the area, when their line is gone
/* @line 1635 */
stock destroy_hidden_images()
{
	new slot;

	for(slot = 0; slot < IMAGE_MAX; slot++) {
		if(0 <= g_image_lines[slot]) {
			if(g_image_lines[slot] < g_list_top || g_list_top + listSize() - 1 < g_image_lines[slot]) // its line is gone
			{
				new Float:y = get_line_y(g_images[slot]);
				// Over the area
				if(y < 0 && g_image_h[slot] + y <= -interval) {
					destroy_image(slot);
					continue;
				}
				// Under it
				if(y + g_image_h[slot] > interval * visible && y > interval * visible) {
					destroy_image(slot);
					continue;
				}
			}
		}
	}
}

/* @line 1666 */
stock drop_lines_above()
{
	for(;;)
	{
		new line_obj = listGetAt(0);
		new Float:y = get_line_y(line_obj);
		// Two lines over the area
		if(y <= -2.0 * interval + voffset) {
			Destroy(line_obj);
			listRemoveAt(0);
			g_list_top++;
		}
		else {
			break;
		}
	}


	destroy_hidden_images();
}

/* @line 1694 */
stock drop_lines_below()
{
	for(;;)
	{
		new line_obj = listGetLast();
		new Float:y = get_line_y(line_obj);
		// A line under the area
		if(interval * float(visible + 1) + voffset <= y) {
			Destroy(line_obj);
			listRemoveLast();
		}
		else {
			break;
		}
	}


	destroy_hidden_images();
}

// Walks from the last line read to this one
/* @line 1718 */
stock read_line_text(line, text[])
{
	for(;;)
	{

		if(line == g_line_node_index) {
			domGetData(g_line_node, _, text, 64);
			return;
		}


		if(line > g_line_node_index)
		{
			g_line_node = domNext(g_line_node);
			g_line_node_index++;
		}
		else
		{

			g_line_node = domPrev(g_line_node);
			g_line_node_index--;
		}
	}
}

/* @line 1746 */
stock update_scroll_bar()
{
	if(sb == 1)
	{
		if(SCRIPT_FINISHED != ScriptState(g_scroll_bar)) // the script is still there
		{
			new Float:top;

			if(line_focus) {
				top = float(g_top_line) / float(g_line_count);
			} else {
				top = float(g_top_line) / float(g_line_count); // redundant as written
			}
			SetPubVar(g_scroll_bar, "top", top);
		}
	}
}

// To the part inside the area
/* @line 1767 */
stock trim_images()
{
	new slot;

	for(slot = 0; slot < IMAGE_MAX; slot++)
	{
		if(g_image_lines[slot] >= 0)
		{

			new Float:y = get_line_y(g_images[slot]);

			g_image_shown_h[slot] = g_image_h[slot];
			g_image_trim_y[slot] = 0.0;
			// Over the area
			if(y < 0) {
				g_image_shown_h[slot] = g_image_h[slot] + y;
				g_image_trim_y[slot] = -y;
			}
			// Under it
			if(y + g_image_h[slot] > interval * visible) {
				g_image_shown_h[slot] = interval * visible - y - g_image_trim_y[slot];
			}


			SetPubVar(g_images[slot], "iTrimH", floatround(g_image_shown_h[slot], 0));
			SetPubVar(g_images[slot], "iTrimY", floatround(g_image_trim_y[slot], 0));
		}
	}
}

// Images are higher than a line: the ones that reach this one
/* @line 1802 */
stock show_images_over(line)
{
	new i;
	for(i = 0; i < KNOWN_IMAGE_MAX; i++) {
		if(g_known_image_lines[i] < 0) { // no more images
			break;
		}
		else {
			new span = floatround(g_known_image_h[i] / interval, 0); // its height in lines

			if(g_known_image_lines[i] + span > line && g_known_image_lines[i] < line)
			{


				new text[64];
				read_line_text(g_known_image_lines[i], text);
				new line_obj = create_line(g_known_image_lines[i], text, "UP"); // only for the image


				Destroy(line_obj);
			}
		}
	}
}

/* @line 1833 */
stock focus_action()
{
	new Float:r, Float:g, Float:b, Float:a;
	GetColor(listGetAt(g_action_lines[g_action] - g_list_top), r, g, b, a);
	SetColor(listGetAt(g_action_lines[g_action] - g_list_top), r, g, b, 1.0);

	set_focus_later(g_focus_setter, focus, listGetAt(g_action_lines[g_action] - g_list_top), 500.0, 0);
	// It opens from a point
	SetScale(focus, 1.0, 1.0, 1.0);
}

// The first action that is seen, or the next one up or down
/* @line 1849 */
stock update_action_focus(dir[])
{
	new i;
	new found;


	// None has the focus
	if(g_action < 0)
	{
		for(i = 0; i < g_action_count; i++) {
			if(g_top_line <= g_action_lines[i] && g_action_lines[i] <= g_top_line + visible - 1)
			{

				g_action = i;
				action_id = g_action_ids[g_action];


				focus_action();
				break;
			}
		}
	}



	else if(!strcmp(dir, "UP"))
	{
		for(i = g_action_count - 1; 0 <= i; i--) { // the first one over it
			if(g_top_line <= g_action_lines[i] && g_action_lines[i] < g_action_lines[g_action])
			{

				g_action = i;
				action_id = g_action_ids[g_action];
				found = 1;


				focus_action();
				break;
			}
		}


		if(g_action_lines[g_action] <= g_top_line + visible - 1) {
			found = 1;
		}

		// Out of the area
		if(!found) {
			g_action = -1;
			action_id = -1;

			set_focus(focus, 0, 0, 0.5, 60.0, 60.0, 150.0, 1, 1);
		}
	}


	else if(!strcmp(dir, "DOWN"))
	{
		for(i = 0; i < g_action_count; i++) { // the first one under it
			if(g_action_lines[g_action] < g_action_lines[i] && g_action_lines[i] <= g_top_line + visible - 1)
			{

				g_action = i;
				action_id = g_action_ids[g_action];

				found = 1;


				focus_action();
				break;
			}
		}


		if(g_top_line <= g_action_lines[g_action]) {
			found = 1;
		}

		// Out of the area
		if(!found) {
			g_action = -1;
			action_id = -1;

			set_focus(focus, 0, 0, 0.5, 60.0, 60.0, 150.0, 1, 1);
		}
	}
}
