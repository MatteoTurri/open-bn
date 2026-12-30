// /opt0/bn/script/utility/browser_confirm_yesno.bnx: Small 2.1.0, sc -d0 -t0 -\ -C+ -P+ -;+ -iinclude
// A question with two buttons, which can watch two memory cards as browser_confirm_d does

#include <core>
#include <bn>

#pragma dynamic 1280

#include "wait.inc"

#include "tag.inc"

#include <float>

#include "imgsync.inc"

#include "imgdec.inc"

#include "text.inc"

send_focus(obj, target, z_offset, Float:sharp, Float:extra_w, Float:extra_h, Float:move_time, smoothing, blinking)
{
	if(!obj) {
		return;
	}
	SendMessage(obj, TAG("FOC0"), target, TAG(""), z_offset, sharp); // TAG(""): no class
	SendMessage(obj, TAG("FOC1"), extra_w, extra_h, move_time, smoothing);
	SendMessage(obj, TAG("FOC2"), blinking, 0, 0, 0);
}

#include "misc.inc"

#include "string.inc"

new g_card_types[4]; // the card last seen in each port
public device_mode; // not used
public mc_port; // not used
public mc_slot; // not used
public manager; // not read
public focus;
public select; // first button, then the answer; -1 cancelled
public mc_eject_flag; // the first card was removed or changed
public mc_eject_flag2; // the second card
public Float:width = 400.0;
public Float:height = 260.0;
public Float:red;
public Float:green = 0.2353;
public Float:blue = 0.3922;
new g_defocus; // blurs the page behind
new g_base; // draws nothing, twice the window
new g_window;
new g_glow; // mirrors the focus
public Float:border_left; // extra width on the left
public option_mode; // 1 for the look of the browser
public alpha_blend = BLEND_ADD; // of the window, the message and the buttons
public window_texture;
public Float:bg_brightness = 0.35; // of the page behind
new g_message;
new g_button_labels[2];
new g_buttons[2];
new g_button_lit; // flashes over the pressed button
new g_message_shown;

create_message_text_blend(parent, text_w, text_h)
{
	new textbox = CreateTextbox(parent);

	SetOptionI(textbox, TAG("ALPH"), alpha_blend);
	SetOptionI(textbox, TAG("ZSRT"), ZSORT_OVERLAY);
	SetOptionI(textbox, TAG("HALN"), ALIGN_CENTER);
	SetOptionI(textbox, TAG("FSIZ"), 15);
	SetOptionI(textbox, TAG("TW64"), text_w << 6);
	SetOptionI(textbox, TAG("TH64"), text_h << 6);
	SetOptionI(textbox, TAG("LS64"), 4 * 64); // line spacing
	return textbox;
}

create_label_blend(parent, Float:x, Float:y)
{
	new label = CreateLabel(parent);

	SetPos(label, x, y, 0.0, 0);
	SetOptionI(label, TAG("ALPH"), alpha_blend);
	SetOptionI(label, TAG("HALN"), ALIGN_CENTER);
	SetOptionI(label, TAG("VALN"), ALIGN_CENTER);
	SetOptionI(label, TAG("FSIZ"), 15);
	SetOptionI(label, TAG("AP64"), 1 * 64); // pitch of ASCII
	SetOptionI(label, TAG("KP64"), 1 * 64); // pitch of kanji
	SetOptionI(label, TAG("ZSRT"), ZSORT_OVERLAY);
	SetOptionF(label, TAG("ZOFS"), 2.0);
	return label;
}

create_button_blend(parent, Float:x, Float:y)
{
	new button = CreatePlane3x3(parent);

	SetPos(button, x, y, 0.0, 0);
	SetScale(button, 80.0, 32.0, 1.0);
	SetColor(button, 0.0, 0.54, 0.78, 0.0); // blue, transparent
	SetOptionI(button, TAG("ZSRT"), ZSORT_OVERLAY);
	SetOptionF(button, TAG("ZOFS"), 1.0);
	SetOptionI(button, TAG("ALPH"), alpha_blend);
	new Float:tex_margins[4] = {0.5, 0.5, 0.5, 0.5}; // margins of the texture
	SetOptionP(button, TAG("MGNT"), tex_margins, 4);
	new Float:scale[3];
	GetScale(button, scale[0], scale[1], scale[2]);
	new Float:margins[4]; // square corners, half the short side
	if(scale[0] > scale[1]) {
		margins[0] = margins[1] = 0.5 * scale[1] / scale[0];
		margins[2] = margins[3] = 0.5;
	} else {
		margins[2] = margins[3] = 0.5 * scale[0] / scale[1];
		margins[0] = margins[1] = 0.5;
	}
	SetOptionP(button, TAG("MGN"), margins, 4);
	return button;
}

// Makes the size hold the label, once it is laid out
fit_buttons_to_label(index, &Float:button_w, &Float:button_h)
{
	for(new rect[5];;) {
		GetOptionP(g_button_labels[index], TAG("RECT"), rect, 5);
		if(rect[0]) { // the text is laid out
			new Float:extent = float(rect[3] >> 6) + float(30); // 15 pixels on each side
			if(button_w < extent) {
				button_w = extent;
			}
			extent = 20.0 + float(rect[4] >> 6); // 10 above and below
			if(button_h < extent) {
				button_h = extent;
			}
			break;
		}
		sleep;
	}
}

main()
{
	new message[64];

	GetArg("msg", message, 64);
	new yes_label[8];
	GetArg("yes", yes_label, 8);
	new no_label[8];
	GetArg("no", no_label, 8);
	mc_eject_flag = 0;
	mc_eject_flag2 = 0;
	new check_card;
	new check_card2;
	new check_mode = 1; // 1 closes the box with the card
	new port;
	new slot;
	new port2;
	new slot2;
	new value[8];

	// The first card to watch
	if(GetArg("mcchk", value, 8)) {
		check_card = atoi(value);
	} else {
		check_card = 0;
	}

	// The second one
	if(GetArg("mcchk2", value, 8)) {
		check_card2 = atoi(value);
	} else {
		check_card2 = 0;
	}
	if(check_card) {
		// Without its arguments it is not watched
		if(GetArg("mcport", value, 8)) {
			port = atoi(value);
		} else {
			check_card = 0;
		}
		if(GetArg("mcslot", value, 8)) {
			slot = atoi(value);
		} else {
			check_card = 0;
		}
		if(GetArg("mctype", value, 8)) {
			g_card_types[port] = atoi(value);
		} else {
			check_card = 0;
		}
		if(GetArg("mcchkmode", value, 8)) {
			check_mode = atoi(value);
		} else {
			check_mode = 1;
		}
	}

	if(check_card2) {
		// Without its arguments it is not watched
		if(GetArg("mcport2", value, 8)) {
			port2 = atoi(value);
		} else {
			check_card2 = 0;
		}
		if(GetArg("mcslot2", value, 8)) {
			slot2 = atoi(value);
		} else {
			check_card2 = 0;
		}
		if(GetArg("mctype2", value, 8)) {
			g_card_types[port2] = atoi(value);
		} else {
			check_card2 = 0;
		}
		if(GetArg("mcchkmode", value, 8)) {
			check_mode = atoi(value);
		} else {
			check_mode = 1;
		}
	}

	window_texture = imgGetResource(RES_WINDOW1);

	// The look of the browser
	if(option_mode) {
		alpha_blend = BLEND_ALPHA;
		window_texture = load_kept_texture("file:/opt0/bn/script/utility/texture/window1.tm2");
		bg_brightness = 0.9;
	}

	select = clamp(select, 0, 1);

	// Blur and darken the page
	g_defocus = CreateDefocus(Self());
	SetColor(g_defocus, 1.0, 1.0, 1.0, 0.0);
	SetOptionI(g_defocus, TAG("LEVL"), 3);
	SetOptionI(g_defocus, TAG("ZSRT"), ZSORT_OVERLAY);
	SetOptionF(g_defocus, TAG("ZOFS"), -3.0);
	g_base = CreatePlane(g_defocus);
	SetLocalScale(g_base, 2.0 * width, 2.0 * height, 1.0);
	SetColor(g_base, 1.0, 1.0, 1.0, 0.0);
	SetOptionI(g_base, TAG("ZSRT"), ZSORT_OVERLAY);
	SetOptionF(g_base, TAG("ZOFS"), -2.0);
	SetOptionI(g_base, TAG("ALPH"), BLEND_KEEP);

	// The window
	g_window = CreatePlane3x3(g_base);
	SetScale(g_window, width + border_left, height, 1.0);
	SetPos(g_window, 0.5 * -border_left, 0.0, 0.0, 0); // the right side stays
	SetColor(g_window, red, green, blue, 0.0);
	SetTexture(g_window, window_texture, 0, -1);
	SetOptionI(g_window, TAG("ZSRT"), ZSORT_OVERLAY);
	SetOptionF(g_window, TAG("ZOFS"), -1.0);
	SetOptionI(g_window, TAG("ALPH"), alpha_blend);
	{
		new Float:tex_margins[4] = {0.5, 0.5, 0.5, 0.5};
		SetOptionP(g_window, TAG("MGNT"), tex_margins, 4);
		new Float:margins[4];

		// Corners of 64 pixels
		margins[0] = margins[1] = 0.5 * 128.0 / width;
		margins[2] = margins[3] = 0.5 * 128.0 / height;
		SetOptionP(g_window, TAG("MGN"), margins, 4);
	}

	// The glow of the focus on the window
	g_glow = CreatePlane(g_window);
	SetPos(g_glow, 0.3, -0.2, 0.0, 0);
	SetScale(g_glow, 2.0, 2.0, 1.0);
	SetColor(g_glow, 0.0, 0.0, 0.0, 0.0);
	SetTexture(g_glow, imgGetResource(RES_DOT), 0, -1);
	SetOptionI(g_glow, TAG("ZSRT"), ZSORT_OVERLAY);
	SetOptionI(g_glow, TAG("ALPH"), BLEND_ADD | BLEND_DEST_ALPHA);

	// The message, hidden until it is laid out
	g_message = create_message_text_blend(g_defocus, floatround(width - 64.0, 0), floatround(height - 48.0, 0));
	SetOptionS(g_message, TAG("UTF8"), message);
	SetColor(g_message, 0.7843, 0.7843, 0.7843, 0.0);

	// The two buttons
	g_buttons[0] = create_button_blend(g_defocus, -64.0, 78.0);
	SetTexture(g_buttons[0], imgGetResource(RES_BUTTON0), 0, -1);
	g_button_labels[0] = create_label_blend(g_defocus, -64.0, 78.0);
	SetColor(g_button_labels[0], 0.215, 0.708, 0.999, 0.0);
	SetOptionS(g_button_labels[0], TAG("UTF8"), yes_label);
	g_buttons[1] = create_button_blend(g_defocus, 64.0, 78.0);
	SetTexture(g_buttons[1], imgGetResource(RES_BUTTON0), 0, -1);
	g_button_labels[1] = create_label_blend(g_defocus, 64.0, 78.0);
	SetColor(g_button_labels[1], 0.215, 0.708, 0.999, 0.0);
	SetOptionS(g_button_labels[1], TAG("UTF8"), no_label);
	g_button_lit = create_button_blend(g_defocus, 0.0, 78.0);
	SetTexture(g_button_lit, imgGetResource(RES_BUTTON1), 0, -1);
	Hide(g_button_lit);
	{
		new Float:button_w;
		new Float:button_h;
		new Float:button_x;

		// Both buttons take the larger size
		fit_buttons_to_label(0, button_w, button_h);
		fit_buttons_to_label(1, button_w, button_h);
		button_x = -12.0 - 0.5 * button_w; // 24 pixels between them
		SetPos(g_buttons[0], button_x, 78.0, 0.0, 0);
		SetPos(g_button_labels[0], button_x, 78.0, 0.0, 0);
		SetScale(g_buttons[0], button_w, button_h, 1.0);
		button_x = 12.0 + 0.5 * button_w;
		SetPos(g_buttons[1], button_x, 78.0, 0.0, 0);
		SetPos(g_button_labels[1], button_x, 78.0, 0.0, 0);
		SetScale(g_buttons[1], button_w, button_h, 1.0);
		SetScale(g_button_lit, button_w, button_h, 1.0);
	}

	// Fade in
	sndSePlay(SE_DIALOG_OPEN);
	fade_window(1.0, 300.0);
	AnimColor(g_defocus, bg_brightness, bg_brightness, bg_brightness, 1.0, 300.0, 0.0, ANIM_FUNC_LINEAR);
	wait_ms(300);
	send_focus(focus, g_buttons[select], 0, 0.5, 60.0, 60.0, 150.0, 1, 1);
	set_pad_help(PADHELP_CIRCLE | PADHELP_CROSS);
	new frames; // since the last look at the cards
	for(;;) {
		{
			new pressed;
			PadState(_, pressed, _, _, -1);

			// Left and right pick the button
			if(pressed & PAD_RIGHT && !select) {
				sndSePlay(SE_CURSOR);
				select++;
				send_focus(focus, g_buttons[select], 0, 0.5, 60.0, 60.0, 150.0, 1, 1);
				fade_window(1.0, 100.0);
			} else if(pressed & PAD_LEFT && select) {
				sndSePlay(SE_CURSOR);
				select--;
				send_focus(focus, g_buttons[select], 0, 0.5, 60.0, 60.0, 150.0, 1, 1);
				fade_window(1.0, 100.0);
			}

			if(pressed & PAD_CIRCLE && !is_animating(focus)) { // not while the focus moves
				sndSePlay(SE_DECIDE);
				{
					new Float:x;
					new Float:y;
					GetPos(g_buttons[select], x, y, _, 0);
					SetPos(g_button_lit, x, y, 0.0, 0);

					// Flash the lit button
					Show(g_button_lit);
					AnimColor(g_buttons[select], 0.0, 0.54, 0.78, 0.0, 100.0, 0.0, ANIM_FUNC_LINEAR);
					AnimColor(g_button_lit, 0.0, 0.54, 0.78, 1.0, 100.0, 0.0, ANIM_FUNC_LINEAR);
					wait_ms(100);
					AnimColor(g_buttons[select], 0.0, 0.54, 0.78, 1.0, 100.0, 0.0, ANIM_FUNC_LINEAR);
					AnimColor(g_button_lit, 0.0, 0.54, 0.78, 0.0, 100.0, 0.0, ANIM_FUNC_LINEAR);
					wait_ms(100);
					Hide(g_button_lit);
				}
				break;
			}

			if(pressed & PAD_CROSS && !is_animating(focus)) {
				sndSePlay(SE_CANCEL);
				select = -1;
				break;
			}
		}

		// The glow mirrors the focus
		if(focus) {
			new Float:focus_pos[3];
			GetPos(focus, focus_pos[0], focus_pos[1], focus_pos[2], g_window);
			SetPos(g_glow, -focus_pos[0], focus_pos[1], 0.0, 0);
			new Float:focus_alpha;
			GetColor(focus, _, _, _, focus_alpha);
			AnimColor(g_glow, 0.5 * focus_alpha, 0.5 * focus_alpha, 0.5 * focus_alpha, 1.0, 100.0, 0.0,
					ANIM_FUNC_LINEAR);
		}

		// Center the message once it is laid out
		if(!g_message_shown) {
			new rect[5];
			GetOptionP(g_message, TAG("RECT"), rect, 5);
			if(rect[0]) {
				g_message_shown = 1;

				// 8 pixels higher, for the buttons
				SetPos(g_message, 0.5 * -float(rect[3] >> 6), -8.0 - 0.5 * float(rect[4] >> 6), 0.0, 0);
				AnimColor(g_message, 0.7843, 0.7843, 0.7843, 1.0, 100.0, 0.0, ANIM_FUNC_LINEAR);
			}
		}

		// Look at the cards every 32 frames
		if(check_card || check_card2) {
			if(frames > 30) {
				new unused;
				update_card_info(unused, 0, 0, 0);
				new type;
				new free_blocks;
				new formatted;
				new status;
				if(check_card) {
					get_card_info(port, slot, type, free_blocks, formatted, status);

					// Another card, or none
					if(g_card_types[port] != type || 0 == type || status == MC_CHANGED
							|| status == MC_CHANGED_UNFORMATTED) {
						mc_eject_flag = 1;
						if(check_mode == 1) { // closes the box
							break;
						}
					}
					g_card_types[port] = type;
				}

				if(check_card2) {
					get_card_info(port2, slot2, type, free_blocks, formatted, status);
					if(g_card_types[port2] != type || 0 == type || status == MC_CHANGED
							|| status == MC_CHANGED_UNFORMATTED) {
						mc_eject_flag2 = 1;
						if(check_mode == 1) {
							break;
						}
					}
					g_card_types[port2] = type;
				}

				frames = 0;
			} else {
				frames++;
			}
		}

		sleep;
	}

	set_pad_help(0);

	// Fade out
	send_focus(focus, 0, 0, 0.5, 60.0, 60.0, 150.0, 1, 1);
	fade_window(0.0, 300.0);
	AnimColor(g_message, 0.7843, 0.7843, 0.7843, 0.0, 300.0, 0.0, ANIM_FUNC_LINEAR);
	AnimColor(g_defocus, 1.0, 1.0, 1.0, 0.0, 300.0, 0.0, ANIM_FUNC_LINEAR);
	wait_ms(300);
	return;
}

fade_window(Float:alpha, Float:duration)
{
	AnimColor(g_window, red, green, blue, alpha, duration, 0.0, ANIM_FUNC_LINEAR);
	if(select) { // the selected label is white
		AnimColor(g_button_labels[0], 0.215, 0.708, 0.999, alpha, duration, 0.0, ANIM_FUNC_LINEAR);
		AnimColor(g_button_labels[1], 1.0, 1.0, 1.0, alpha, duration, 0.0, ANIM_FUNC_LINEAR);
	} else {
		AnimColor(g_button_labels[0], 1.0, 1.0, 1.0, alpha, duration, 0.0, ANIM_FUNC_LINEAR);
		AnimColor(g_button_labels[1], 0.215, 0.708, 0.999, alpha, duration, 0.0, ANIM_FUNC_LINEAR);
	}
	AnimColor(g_buttons[0], 1.0, 1.0, 1.0, alpha, duration, 0.0, ANIM_FUNC_LINEAR);
	AnimColor(g_buttons[1], 1.0, 1.0, 1.0, alpha, duration, 0.0, ANIM_FUNC_LINEAR);
}

set_pad_help(buttons)
{
	SetSystemParam(SYS_PADHELP, buttons);
}

// Returns the texture, which stays loaded, 0 if it fails
load_kept_texture(url[])
{
	start_image_decode2(url);
	if(IMG_DONE != finish_image_decode()) {
		return 0;
	}
	new texture = imgTexID();

	// Not freed with the next image
	imgKeepTex(texture);
	return texture;
}
