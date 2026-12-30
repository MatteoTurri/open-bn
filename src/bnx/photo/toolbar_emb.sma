// /opt0/bn/script/photo/toolbar_emb.bnx: Small 2.1.0, sc -d0 -t0 -\ -C+ -P+ -;+ -iinclude
// The toolbar of the slide show: embossed buttons that stay pressed until the manager answers

#include <core>
#include <bn>

#pragma dynamic 512

#include "photodb.inc"

// Layers of a button, images btn<n>0 to btn<n>2
enum
{
	LAYER_LIGHT,    // added
	LAYER_SHADOW,   // subtracted
	LAYER_HIGHLIGHT // blue under the focus
};

#include "tag.inc"

#include <float>

#include "imgsync.inc"

#include "imgdec.inc"

const PUSH_PENDING = 0x10000; // the manager has not answered yet

public cursor;
public manager; // told of focus moves and presses
public focus; // not read
public padhelp; // pad help besides the circle
public alpha_blend_mode = BLEND_ALPHA; // not read
new g_padhelp_disable; // always 0
new g_active; // has the focus
new Float:g_meta_alpha = 1.0; // set by "FADE"
new g_layers[10][3]; // button, then layer
new g_enabled[10]; // 0: dimmed, no circle
new g_count;
new Float:g_default_interval = 64.0;
public expand; // 1: the image fits in the button

#include "misc.inc"

main()
{
	new tex_size = 32;
	{
		new value[32];
		if(GetArg("tex_size", value, 32)) {
			tex_size = atoi(value);
		}
		if(GetArg("interval", value, 32)) {
			g_default_interval = atof(value);
		}
	}

	{
		new i;
		for(; i < 10; i++) {
			g_enabled[i] = 1;
			{
				new layer = LAYER_HIGHLIGHT;
				for(; layer >= 0; layer--) {
					new key[32];
					new url[32];
					sprintf(key, "btn%d%d", i, layer);
					if(GetArg(key, url, 32)) {
						g_layers[i][layer] = CreatePlane(Self());
						SetPos(g_layers[i][layer], 0.0, 0.0, 0.0, 0);
						SetColor(g_layers[i][layer], 1.0, 1.0, 1.0, 0.0);
						if(LAYER_LIGHT == layer) {
							SetOptionI(g_layers[i][layer], TAG("ALPH"), BLEND_ADD);
						} else if(layer == LAYER_SHADOW) {
							SetOptionI(g_layers[i][layer], TAG("ALPH"), BLEND_SUB);
						} else if(layer == LAYER_HIGHLIGHT) {
							SetOptionI(g_layers[i][layer], TAG("ALPH"), BLEND_ALPHA);
							SetOptionF(g_layers[i][layer], TAG("ZOFS"), -2.0);
						}
						load_button_texture(g_layers[i][layer], url, tex_size, tex_size, -1);
						g_count++;
					} else {
						goto buttons_loaded;
					}
				}
			}
		}
	}

	buttons_loaded:
	g_count = g_count / 3;
	{
		// Center the row
		new Float:x;
		for(new i; i < g_count - 1; i++) {
			x = x + get_interval(i);
		}
		x = -0.5 * x;
		for(new i; i < g_count; i++) {
			for(new layer; layer < 3; layer++) {
				SetPos(g_layers[i][layer], x, 0.0, 0.0, 0);
			}
			x = x + get_interval(i);
		}
	}

	// Fade in
	update_color(1.0, 100.0, 0.0, -1);
	new pushed; // PAD_* still held, PUSH_PENDING
	for(;;) {
		new msg;
		new a;
		new b;

		while(RecvMessage(msg, a, b)) {
			if(msg == TAG("FOCS")) { // a direction
				receive_focus(a);
			} else if(msg == TAG("PUSH")) { // the manager is done
				pushed = pushed & ~PUSH_PENDING;
				if(!pushed) {
					release_button();
				}
			} else if(msg == TAG("FADE")) { // alpha, duration
				g_meta_alpha = a;
				update_color(1.0, b, 0.0, -1);
			} else if(msg == TAG("TEX")) { // index, texture of the highlight
				SetTexture(g_layers[a][LAYER_HIGHLIGHT], b, 0, -1);
			} else if(msg == TAG("ENBL")) { // index, enabled
				g_enabled[a] = b;
			}
		}

		new pressed;
		new released;
		PadState(_, pressed, released, _, -1);

		// Left and right move the cursor; past the ends the focus leaves
		if(g_active && 0 == pushed) {
			cursor = clamp(cursor, 0, g_count - 1);
			if(pressed & PAD_LEFT) {
				if(cursor - 1 >= 0) {
					cursor--;
					update_color(1.0, 100.0, 0.0, cursor);
					sndSePlay(SE_CURSOR);
				} else {
					SendMessage(manager, TAG("FOCS"), TAG("LEFT"), 0, 0, 0);
					lose_focus();
					goto next_frame;
				}
			} else if(pressed & PAD_RIGHT) {
				if(cursor + 1 < g_count) {
					cursor++;
					update_color(1.0, 100.0, 0.0, cursor);
					sndSePlay(SE_CURSOR);
				} else {
					SendMessage(manager, TAG("FOCS"), TAG("RIGT"), 0, 0, 0);
					lose_focus();
					goto next_frame;
				}
			} else {
				if(pressed & PAD_UP) {
					SendMessage(manager, TAG("FOCS"), TAG("UP"), 0, 0, 0);
					lose_focus();
					goto next_frame;
				}
				if(pressed & PAD_DOWN) {
					SendMessage(manager, TAG("FOCS"), TAG("DOWN"), 0, 0, 0);
					lose_focus();
					goto next_frame;
				}
			}

			if(pressed & PAD_CIRCLE) {
				if(g_enabled[cursor]) {
					sndSePlay(SE_DECIDE);
					press_button(cursor);
					SendMessage(manager, TAG("PUSH"), cursor, TAG("RRGT"), 0, 0);
					pushed = PUSH_PENDING | PAD_CIRCLE;
				} else {
					sndSePlay(SE_CANCEL);
				}
			} else if(pressed & PAD_CROSS) {
				SendMessage(manager, TAG("PUSH"), cursor, TAG("RDWN"), 0, 0);
				pushed = PUSH_PENDING;
			} else if(pressed & PAD_TRIANGLE) {
				SendMessage(manager, TAG("PUSH"), cursor, TAG("RUP"), 0, 0);
				pushed = PUSH_PENDING;
			} else if(pressed & PAD_SQUARE) {
				SendMessage(manager, TAG("PUSH"), cursor, TAG("RLFT"), 0, 0);
				pushed = PUSH_PENDING;
			} else if(pressed & PAD_SELECT) {
				SendMessage(manager, TAG("PUSH"), cursor, TAG("SLCT"), 0, 0);
				pushed = PUSH_PENDING;
			} else if(pressed & PAD_START) {
				// Start presses the button that it works as
				new mode = GetPubVar(manager, "slide_mode");
				if(mode == SLIDE_PLAY) {
					press_button(BUTTON_PAUSE);
				} else {
					press_button(BUTTON_START);
				}
				SendMessage(manager, TAG("PUSH"), cursor, TAG("STRT"), 0, 0);
				pushed = PUSH_PENDING | PAD_START;
			} else if(pressed & PAD_L1) {
				press_button(BUTTON_BACK);
				SendMessage(manager, TAG("PUSH"), cursor, TAG("L1  "), 0, 0);
				pushed = PUSH_PENDING | PAD_L1;
			} else if(pressed & PAD_R1) {
				press_button(BUTTON_NEXT);
				SendMessage(manager, TAG("PUSH"), cursor, TAG("R1  "), 0, 0);
				pushed = PUSH_PENDING | PAD_R1;
			}

			goto next_frame;
		}

		// Released, and the manager has answered
		if(g_active && pushed) {
			if(released & pushed) {
				pushed = pushed & PUSH_PENDING;
				if(!pushed) {
					release_button();
				}
			}
		}

		next_frame:
		sleep;
	}

	return;
}

new g_pressed_button = -1; // the last button pressed, below 0 for none

// The light and the shadow change place
press_button(button)
{
	g_pressed_button = button;
	if(g_pressed_button != cursor) {
		// NOTE: bug: the alphas are swapped: a disabled button lights up
		new Float:alpha = g_enabled[g_pressed_button] ? 0.15 : 1.0;
		AnimColor(g_layers[g_pressed_button][LAYER_HIGHLIGHT], 0.7843, 0.7843, 0.7843, alpha * g_meta_alpha, 50.0, 0.0,
				ANIM_FUNC_LINEAR);
	}
	if(!g_enabled[g_pressed_button]) {
		return;
	}
	SetOptionI(g_layers[g_pressed_button][LAYER_LIGHT], TAG("ALPH"), BLEND_SUB);
	SetOptionI(g_layers[g_pressed_button][LAYER_SHADOW], TAG("ALPH"), BLEND_ADD);
}

// The light and the shadow go back
release_button()
{
	if(g_pressed_button < 0) {
		return;
	}
	if(g_pressed_button != cursor) {
		AnimColor(g_layers[g_pressed_button][LAYER_HIGHLIGHT], 0.7843, 0.7843, 0.7843, 0.15 * g_meta_alpha, 250.0, 0.0,
				ANIM_FUNC_LINEAR);
	}
	SetOptionI(g_layers[g_pressed_button][LAYER_LIGHT], TAG("ALPH"), BLEND_ADD);
	SetOptionI(g_layers[g_pressed_button][LAYER_SHADOW], TAG("ALPH"), BLEND_SUB);
}

// Fades the buttons; highlighted is the blue one, below 0 for none
update_color(Float:alpha, Float:duration, Float:delay, highlighted)
{
	for(new i; i < g_count; i++) {
		new Float:button_alpha = alpha;
		AnimColor(g_layers[i][LAYER_LIGHT], 1.0, 1.0, 1.0, button_alpha * g_meta_alpha, duration, delay,
				ANIM_FUNC_LINEAR);
		AnimColor(g_layers[i][LAYER_SHADOW], 1.0, 1.0, 1.0, button_alpha * g_meta_alpha, duration, delay,
				ANIM_FUNC_LINEAR);
		if(highlighted >= 0 && i == highlighted) {
			AnimColor(g_layers[highlighted][LAYER_HIGHLIGHT], 0.215, 0.708, 0.999, 0.8 * g_meta_alpha, duration, delay,
					ANIM_FUNC_LINEAR);
		} else if(g_enabled[i]) {
			AnimColor(g_layers[i][LAYER_HIGHLIGHT], 0.7843, 0.7843, 0.7843, 0.15 * g_meta_alpha, duration, delay,
					ANIM_FUNC_LINEAR);
		} else {
			AnimColor(g_layers[i][LAYER_HIGHLIGHT], 0.7843, 0.7843, 0.7843, 0.0 * g_meta_alpha, duration, delay,
					ANIM_FUNC_LINEAR);
		}
	}
}

// Takes the focus from direction, "FOUT" gives it up
receive_focus(direction)
{
	g_active = 1;
	if(direction == TAG("FOUT")) {
		lose_focus();
		return;
	}
	if(direction == TAG("LEFT")) {
		cursor = 0;
		sndSePlay(SE_CURSOR);
	} else if(direction == TAG("RIGT")) {
		cursor = g_count - 1;
		sndSePlay(SE_CURSOR);
	} else if(direction == TAG("UP")) {
		sndSePlay(SE_CURSOR);
	} else if(direction == TAG("DOWN")) {
		sndSePlay(SE_CURSOR);
	} else if(direction == TAG("FRST")) {
	}
	update_color(1.0, 100.0, 0.0, -1);
	AnimColor(g_layers[cursor][LAYER_HIGHLIGHT], 0.215, 0.708, 0.999, 0.8 * g_meta_alpha, 100.0, 0.0, ANIM_FUNC_LINEAR);
	show_pad_help();
}

lose_focus()
{
	g_active = 0;
	update_color(1.0, 100.0, 0.0, -1);
}

has_extension(name[], ext[])
{
	new len = strlen(name);
	new ext_len = strlen(ext);

	for(new i; i < ext_len; i++) {
		if(toupper(name{len - 1 - i}) != toupper(ext{ext_len - 1 - i})) {
			return 0;
		}
	}
	if('.' != toupper(name{len - 1 - ext_len})) { // and the dot before it
		return 0;
	}
	return 1;
}

// Decodes the image at url as the texture of obj
load_button_texture(obj, url[], tex_w, tex_h, dec_mode)
{
	if(0 == strlen(url)) {
		return;
	}
	new path[256];
	sprintf(path, url);
	printf("toolbar_emb load tex %s\n", url);
	if(has_extension(path, "tm2")) {
		start_image_decode2(path);
		new status = finish_image_decode();
		if(IMG_DONE != status) {
			return;
		}
	} else {
		imgDecStart(path, tex_w, tex_h, dec_mode, 100, 0);
		new status = wait_image_decode();
		if(IMG_DONE != status) {
			return;
		}
	}

	SetTexture(obj, imgTexID(), 0, -1);
	new Float:aspect = 1.0 * imgTexOrgWidth() / imgTexOrgHeight();
	if(expand) { // inside the button
		new Float:scale[3];
		GetLocalScale(obj, scale[0], scale[1], scale[2]);
		if(aspect > 1.0) {
			SetLocalScale(obj, scale[0], scale[1] / aspect, scale[2]);
		} else {
			SetLocalScale(obj, scale[0] * aspect, scale[1], scale[2]);
		}
	} else { // the button takes the size of the image
		SetLocalScale(obj, float(imgTexOrgWidth()), float(imgTexOrgHeight()), 1.0);
	}
	return;
}

// Less the buttons of g_padhelp_disable
show_pad_help()
{
	new buttons = padhelp;
	buttons = buttons | PADHELP_CIRCLE;
	buttons = buttons & ~g_padhelp_disable;
	SetSystemParam(SYS_PADHELP, buttons);
}
