// /opt0/bn/script/help/label_texture.bnx: Small 2.1.0, sc -d0 -t0 -\ -C+ -P+ -;+ -iinclude
// An item of the help menu: a line of text over its shadow, on the menu's curve

#include <core>
#include <bn>

#pragma dynamic 512

#include "tag.inc"

#include <float>

#include "scroll.inc"

new Float:g_screen_width;
new g_screen_height;
new Float:g_screen_depth;
new g_curve; // the curve of the menu
new g_obj;
new Float:g_pos; // on the curve, 0.0 to 1.0
new Float:g_from_pos; // where the move starts
new Float:g_to_pos; // and where it ends
new g_node_count; // of the curve
new g_index; // below 0 for a blank
new g_update_mask = UPDATE_FADE | UPDATE_SCROLL | UPDATE_FOCUS; // what the item follows, UPDATE_*
new g_fade_pending;
new g_focus_pending;
new g_timer_running; // along the curve
new g_scroll_mode = SCROLL_LINE; // of the last move
new Float:g_duration = 600.0;
new Float:g_delay;
new g_anim_func = ANIM_FUNC_EXPONENT;
new Float:g_alpha;
new Float:g_fade_time = 600.0;
public pad_enable; // buttons the item takes, PAD_*
public padhelp; // the same, as PADHELP_*
public focus; // the focus plane
new g_focused_index = -2;

// Sleeps until msg arrives
wait_message(msg, &a, &b, &c, &d)
{
	while(!FindMessage(msg, a, b, c, d)) {
		sleep;
	}
}

get_screen_size(&Float:screen_w, &screen_h)
{
	GetScreen(Camera(0), g_screen_width, g_screen_height, g_screen_depth);
	screen_w = g_screen_width;
	screen_h = g_screen_height;
}

// Waits for "INIT" and goes to its place
init_item(obj)
{
	g_obj = obj;
	SetOptionI(g_obj, TAG("FLIP"), 0);
	new index;
	new pos;
	new node_count;
	new focus_obj;
	wait_message(TAG("INIT"), index, pos, node_count, focus_obj); // index, place, nodes, focus
	g_curve = Parent(0);
	g_index = index;
	g_to_pos = pos;
	g_pos = g_to_pos;
	g_from_pos = g_to_pos;
	g_node_count = node_count;
	focus = focus_obj;
	{
		new Float:x;
		new Float:y;
		new Float:z;
		get_curve_pos(g_curve, g_pos, g_node_count, x, y, z);
		SetPos(g_obj, x, y, z, 0);
	}

	// The help of its buttons
	if(pad_enable & PAD_CIRCLE) {
		padhelp = PADHELP_CIRCLE;
	}
	if(pad_enable & PAD_SQUARE) {
		padhelp = padhelp | PADHELP_SQUARE;
	}
	if(pad_enable & PAD_TRIANGLE) {
		padhelp = padhelp | PADHELP_TRIANGLE;
	}
	if(pad_enable & PAD_CROSS) {
		padhelp = padhelp | PADHELP_CROSS;
	}
	if(g_index < 0) { // a blank
		Hide(Self());
		HideChildren(Self());
		g_update_mask = 0;
	}

	return g_index;
}

// Follows the messages of the menu
handle_messages(index)
{
	g_fade_pending = 0;
	g_focus_pending = 0;
	new msg;
	new a;
	new b;
	new c;
	new d;
	if(PeekMessage(msg, a, b, c)) {
		while(FindMessage(TAG("TIME"), a, b, c)) { // duration, delay, curve
			g_duration = a;
			g_delay = b;
			g_anim_func = c;
		}

		while(FindMessage(TAG("SCRL"), a, b, c)) { // position, _, mode
			if(!(g_update_mask & UPDATE_SCROLL)) {
				continue;
			}
			g_to_pos = a;
			g_from_pos = g_pos;
			new Float:x;
			new Float:y;
			new Float:z;
			get_curve_pos(g_curve, g_to_pos, g_node_count, x, y, z);
			switch(c) {
				case SCROLL_ALONG_CURVE: {
					AnimTimerManager(g_obj, g_duration, g_delay, g_anim_func);
					g_timer_running = 1;
					AnimDoTimer(g_obj, ANIM_TIMER, 1.0);
					g_scroll_mode = SCROLL_ALONG_CURVE;
				}
				case SCROLL_LINE: {
					AnimMoveLine(g_obj, x, y, z, g_duration, g_delay, g_anim_func);
					g_scroll_mode = SCROLL_LINE;
				}
				case SCROLL_HERMITE: {
					AnimMoveHermite(g_obj, x, y, z, g_duration, g_delay, g_anim_func, 1.0);
					g_scroll_mode = SCROLL_HERMITE;
				}
			}
		}

		while(FindMessage(TAG("ACTN"), a, b, c)) {
		}
		while(FindMessage(TAG("FOCS"), a, b, c, d)) { // focused item, alpha, duration, active
			g_focused_index = a;
			g_alpha = b;
			if(g_index == g_focused_index && g_focused_index >= 0 && d) { // the focus comes here
				g_focus_pending = UPDATE_FOCUS;
				if(pad_enable & PAD_CIRCLE) {
					padhelp = PADHELP_CIRCLE;
				}
				if(pad_enable & PAD_SQUARE) {
					padhelp = padhelp | PADHELP_SQUARE;
				}
				if(pad_enable & PAD_TRIANGLE) {
					padhelp = padhelp | PADHELP_TRIANGLE;
				}
				if(pad_enable & PAD_CROSS) {
					padhelp = padhelp | PADHELP_CROSS;
				}
				SetSystemParam(SYS_PADHELP, GetSystemParam(SYS_PADHELP) | padhelp);
			} else {
				g_focus_pending = 0;
			}
			g_duration = c;
			g_fade_time = c;
			g_fade_pending = UPDATE_FADE;
		}

		while(FindMessage(TAG("FADE"), a, b, c)) {
			g_alpha = a;
			g_fade_time = b;
			g_fade_pending = UPDATE_FADE;
		}
	}

	// Moving along the curve
	if(SCROLL_ALONG_CURVE == g_scroll_mode && g_update_mask & UPDATE_SCROLL && g_timer_running) {
		new Float:t = AnimGetCurrTime(g_obj, ANIM_TIMER);
		if(ANIM_RUN != AnimGetState(g_obj, ANIM_TIMER)) {
			g_timer_running = 0;
			t = 1.0;
		}
		g_pos = g_from_pos + (g_to_pos - g_from_pos) * t;
		new Float:x;
		new Float:y;
		new Float:z;
		get_curve_pos(g_curve, g_pos, g_node_count, x, y, z);
		SetPos(g_obj, x, y, z, 0);
	}

	if(g_fade_pending & g_update_mask) {
		if(g_index < 0) {
			g_alpha = 0.0;
		}
		new Float:red;
		new Float:green;
		new Float:blue;
		new Float:alpha;
		GetColor(g_obj, red, green, blue, alpha);
		AnimColor(g_obj, red, green, blue, g_alpha, g_fade_time, 0.0, ANIM_FUNC_LINEAR);
	}

	if(g_focus_pending & g_update_mask) {
	}
	index = index * 0; // redundant as written
}

#include "misc.inc"

send_focus(obj, target, z_offset, Float:sharp, Float:extra_w, Float:extra_h, Float:move_time, smoothing, blinking)
{
	if(!obj) {
		return;
	}
	SendMessage(obj, TAG("FOC0"), target, TAG(""), z_offset, sharp); // TAG(""): no class
	SendMessage(obj, TAG("FOC1"), extra_w, extra_h, move_time, smoothing);
	SendMessage(obj, TAG("FOC2"), blinking, 0, 0, 0);
}

public label_texture()
{
	new obj = Self();
	new index;
	new loaded;

	index = init_item(obj);
	{
		new Float:screen_w;
		new screen_h;
		get_screen_size(screen_w, screen_h);
		new text[128];
		GetArg("string", text, 128);
		imgDecStringStart(text, 15, 64, 64, floatround(0.3844 * screen_w / 0.6, 0)); // the widest that fits at 60%
	}

	for(;;) {
		handle_messages(index);

		// Hidden until the text is drawn
		if(!loaded) {
			new Float:red;
			new Float:green;
			new Float:blue;
			new Float:alpha;
			GetColor(obj, red, green, blue, alpha);
			SetColor(obj, red, green, blue, 0.0);
			if(imgDecSync() == IMG_DONE) {
				new Float:screen_w;
				new screen_h;
				get_screen_size(screen_w, screen_h);
				new Float:max_w = 0.3844 * screen_w;
				new Float:tex_w = float(imgTexWidth());
				new Float:tex_h = float(imgTexHeight());
				new Float:clip[4] = {2.0, 2.0, 1.0, 1.0};
				if(tex_w > max_w) {
					tex_w = max_w;
				}
				clip[0] /= tex_w;
				clip[1] /= tex_h;
				SetTexture(obj, imgTexID(), 0, -1);
				SetOptionI(obj, TAG("NUM"), 2); // the shadow and the text
				SetLocalScale(obj, tex_w, tex_h, 1.0);

				// The text
				new Float:color[4] = {1.0, 1.0, 1.0, 1.0};
				SetItemOptionP(obj, 1, TAG("COLR"), color, 4);
				SetItemOptionI(obj, 1, TAG("ALPH"), BLEND_ADD);

				// The shadow, 2 pixels off
				color[0] = 0.0;
				color[1] = 0.0;
				color[2] = 0.0;
				color[3] = 0.371;
				SetItemOptionP(obj, 0, TAG("CLIP"), clip, 4);
				SetItemOptionP(obj, 0, TAG("COLR"), color, 4);
				SetItemOptionI(obj, 0, TAG("ALPH"), BLEND_ALPHA);
				AnimColor(obj, red, green, blue, g_alpha, g_fade_time, 0.0, ANIM_FUNC_LINEAR);
				loaded = 1;
			}
		}

		if(g_focus_pending) {
			if(focus) {
				send_focus(focus, obj, 0, 0.5, 60.0, 60.0, 0.8 * g_duration, 1, 1);
			}
			g_focus_pending = 0;
		}

		sleep;
	}

	return;
}
