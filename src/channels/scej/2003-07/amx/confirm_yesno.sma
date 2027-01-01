// 2003-07/amx/confirm_yesno.bnx: Small 1.8.4, sc -d0 -t0 -\ -C+ -P+ -;+ KIT=5
// A question with two buttons: "msg", "yes" and "no"; the answer is left in select

#include <bn>
#pragma dynamic 1280

const Float:BUTTON_Y = 78.0; // from the middle of the window
const TEXT_SIZE = 15;

is_animating(obj)
{
	return ANIM_DONE != AnimGetState(obj, ANIM_MOVE);
}

// Moves the frame onto target, 0 for none
set_focus(frame, target, zoffs, Float:sharpness, Float:offs_width, Float:offs_height, smooth, Float:move_time)
{
	if(!frame) { return; }

	SetPubVar(frame, "focused", target);
	SetPubVar(frame, "class", TAG("")); // not a label
	SetPubVar(frame, "zoffs", zoffs);
	SetPubVar(frame, "sharpness", sharpness);
	SetPubVar(frame, "offs_width", offs_width);
	SetPubVar(frame, "offs_height", offs_height);
	SetPubVar(frame, "smooth", smooth);
	SetPubVar(frame, "move_time", move_time);
}

public manager; // the page, not read
public focus; // moved onto the buttons
public select; // the button: 0 yes, 1 no; -1 when cancelled
public Float:width = 640.0; // of the window
public Float:height = 200.0;
public Float:red; // its color
public Float:green = 0.2353;
public Float:blue = 0.3922;
new g_backdrop; // the page out of focus
new g_base;
new g_window;
new g_glow; // on the window
public Float:border_left; // wider on the left by this, always 0
new g_message;
new g_button_labels[2]; // on the buttons
new g_buttons[2];
new g_button_lit; // when it is pressed
new g_message_shown;

create_message(parent, w, h)
{
	new textbox = CreateTextbox(parent);
	SetOptionI(textbox, TAG("ALPH"), BLEND_ADD);
	SetOptionI(textbox, TAG("ZSRT"), ZSORT_OVERLAY);
	SetOptionI(textbox, TAG("HALN"), ALIGN_CENTER);
	SetOptionI(textbox, TAG("FSIZ"), TEXT_SIZE);
	SetOptionI(textbox, TAG("TW64"), w << 6);
	SetOptionI(textbox, TAG("TH64"), h << 6);
	SetOptionI(textbox, TAG("LS64"), 4 * 64);
	return textbox;
}

create_label(parent, Float:x, Float:y)
{
	new label = CreateLabel(parent);
	SetPos(label, x, y, 0.0, 0);
	SetOptionI(label, TAG("ALPH"), BLEND_ADD);
	SetOptionI(label, TAG("HALN"), ALIGN_CENTER);
	SetOptionI(label, TAG("VALN"), ALIGN_CENTER);
	SetOptionI(label, TAG("FSIZ"), TEXT_SIZE);
	SetOptionI(label, TAG("AP64"), 1 * 64);
	SetOptionI(label, TAG("KP64"), 1 * 64);
	SetOptionI(label, TAG("ZSRT"), ZSORT_OVERLAY);
	SetOptionF(label, TAG("ZOFS"), 2.0); // over the button
	return label;
}

// Transparent, 80x32, no texture yet
create_button(parent, Float:x, Float:y)
{
	new button = CreatePlane3x3(parent);
	SetPos(button, x, y, 0.0, 0);
	SetScale(button, 80.0, 32.0, 1.0);
	SetColor(button, 0.0, 0.54, 0.78, 0.0);
	SetOptionI(button, TAG("ZSRT"), ZSORT_OVERLAY);
	SetOptionF(button, TAG("ZOFS"), 1.0);
	SetOptionI(button, TAG("ALPH"), BLEND_ADD);

	new Float:tex_margins[4] = {0.5, 0.5, 0.5, 0.5}; // corners in the texture
	SetOptionP(button, TAG("MGNT"), tex_margins);
	new Float:scale[3];
	GetScale(button, scale[0], scale[1], scale[2]);
	new Float:margins[4]; // corners on the plane
	if(scale[0] > scale[1]) { // keep the corners square
		margins[0] = margins[1] = 0.5 * scale[1] / scale[0];
		margins[2] = margins[3] = 0.5;
	} else {
		margins[2] = margins[3] = 0.5 * scale[0] / scale[1];
		margins[0] = margins[1] = 0.5;
	}
	SetOptionP(button, TAG("MGN"), margins);
	return button;
}

// Enlarges the buttons to hold a label
fit_buttons_to_label(index, &Float:button_w, &Float:button_h)
{
	for(new rect[5]; ;) {
		GetOptionP(g_button_labels[index], TAG("RECT"), rect, 5);
		if(rect[0]) {
			new Float:extent = float(rect[3] >> 6) + float(30); // text width and a margin
			if(button_w < extent) { button_w = extent; }
			extent = 20.0 + float(rect[4] >> 6);
			if(button_h < extent) { button_h = extent; }
			break;
		}
		sleep;
	}
}

main()
{
	// Arguments
	new message[64];
	GetArg("msg", message, 64);
	new yes_text[8];
	GetArg("yes", yes_text, 8);
	new no_text[8];
	GetArg("no", no_text, 8);
	select = clamp(select, 0, 1);

	SetSystemParam(SYS_ENABLE_NAVIMENU, 0);

	// The page behind goes out of focus
	g_backdrop = CreateDefocus(Self());
	SetColor(g_backdrop, 1.0, 1.0, 1.0, 0.0);
	SetOptionI(g_backdrop, TAG("LEVL"), 3);
	SetOptionI(g_backdrop, TAG("ZSRT"), ZSORT_OVERLAY);
	SetOptionF(g_backdrop, TAG("ZOFS"), -3.0);

	g_base = CreatePlane(g_backdrop);
	SetLocalScale(g_base, 2.0 * width, 2.0 * height, 1.0);
	SetColor(g_base, 1.0, 1.0, 1.0, 0.0);
	SetOptionI(g_base, TAG("ZSRT"), ZSORT_OVERLAY);
	SetOptionF(g_base, TAG("ZOFS"), -2.0);
	SetOptionI(g_base, TAG("ALPH"), BLEND_KEEP);

	// The window
	g_window = CreatePlane3x3(g_base);
	SetScale(g_window, width + border_left, height, 1.0);
	SetPos(g_window, 0.5 * -border_left, 0.0, 0.0, 0);
	SetColor(g_window, red, green, blue, 0.0);
	SetOptionI(g_window, TAG("ZSRT"), ZSORT_OVERLAY);
	SetOptionF(g_window, TAG("ZOFS"), -1.0);
	SetOptionI(g_window, TAG("ALPH"), BLEND_ADD);
	{
		new Float:tex_margins[4] = {0.5, 0.5, 0.5, 0.5};
		SetOptionP(g_window, TAG("MGNT"), tex_margins);
		new Float:margins[4];
		margins[0] = margins[1] = 0.5 * 128.0 / width;
		margins[2] = margins[3] = 0.5 * 128.0 / height;
		SetOptionP(g_window, TAG("MGN"), margins);
	}
	g_glow = CreatePlane(g_window); // stays black here
	SetPos(g_glow, 0.3, -0.2, 0.0, 0);
	SetScale(g_glow, 2.0, 2.0, 1.0);
	SetColor(g_glow, 0.0, 0.0, 0.0, 0.0);
	SetTexture(g_glow, imgGetResource(RES_DOT), 0);
	SetOptionI(g_glow, TAG("ZSRT"), ZSORT_OVERLAY);
	SetOptionI(g_glow, TAG("ALPH"), BLEND_ADD | BLEND_DEST_ALPHA);

	// The message, seen when its size is known
	g_message = create_message(g_backdrop, floatround(width - 64.0, 0), floatround(height - 48.0, 0));
	SetOptionS(g_message, TAG("UTF8"), message);
	SetColor(g_message, 0.7843, 0.7843, 0.7843, 0.0);

	// Yes
	g_buttons[0] = create_button(g_backdrop, -64.0, BUTTON_Y);
	SetTexture(g_buttons[0], imgGetResource(RES_BUTTON0), 0);
	g_button_labels[0] = create_label(g_backdrop, -64.0, BUTTON_Y);
	SetColor(g_button_labels[0], 0.215, 0.708, 0.999, 0.0);
	SetOptionS(g_button_labels[0], TAG("UTF8"), yes_text);
	// No
	g_buttons[1] = create_button(g_backdrop, 64.0, BUTTON_Y);
	SetTexture(g_buttons[1], imgGetResource(RES_BUTTON0), 0);
	g_button_labels[1] = create_label(g_backdrop, 64.0, BUTTON_Y);
	SetColor(g_button_labels[1], 0.215, 0.708, 0.999, 0.0);
	SetOptionS(g_button_labels[1], TAG("UTF8"), no_text);
	// The pressed one
	g_button_lit = create_button(g_backdrop, 0.0, BUTTON_Y);
	SetTexture(g_button_lit, imgGetResource(RES_BUTTON1), 0);
	Hide(g_button_lit);

	{ // Both as large as the longer label
		new Float:w;
		new Float:h;
		new Float:x;
		fit_buttons_to_label(0, w, h);
		fit_buttons_to_label(1, w, h);
		x = -12.0 - 0.5 * w;
		SetPos(g_buttons[0], x, BUTTON_Y, 0.0, 0);
		SetPos(g_button_labels[0], x, BUTTON_Y, 0.0, 0);
		SetScale(g_buttons[0], w, h, 1.0);
		x = 12.0 + 0.5 * w;
		SetPos(g_buttons[1], x, BUTTON_Y, 0.0, 0);
		SetPos(g_button_labels[1], x, BUTTON_Y, 0.0, 0);
		SetScale(g_buttons[1], w, h, 1.0);
		SetScale(g_button_lit, w, h, 1.0);
	}

	// It opens
	sndSePlay(SE_DIALOG_OPEN);
	fade_window(1.0, 300.0);
	AnimColor(g_backdrop, 0.35, 0.35, 0.35, 1.0, 300.0, 0.0, ANIM_FUNC_LINEAR);
	wait_ms(300);
	show_pad_help();
	set_focus(focus, g_buttons[select], 0, 0.5, 60.0, 60.0, 1, 150.0);

	for(;;) {
		{
			new pressed;
			PadState(_, pressed);

			if(pressed & PAD_RIGHT && !select) {
				sndSePlay(SE_CURSOR);
				select++;
				set_focus(focus, g_buttons[select], 0, 0.5, 60.0, 60.0, 1, 150.0);
				fade_window(1.0, 100.0);
			} else if(pressed & PAD_LEFT && select) {
				sndSePlay(SE_CURSOR);
				select--;
				set_focus(focus, g_buttons[select], 0, 0.5, 60.0, 60.0, 1, 150.0);
				fade_window(1.0, 100.0);
			}

			if(pressed & PAD_CIRCLE && !is_animating(focus)) {
				sndSePlay(SE_DECIDE);
				{ // the button flashes
					new Float:x;
					new Float:y;
					GetPos(g_buttons[select], x, y, _, 0);
					SetPos(g_button_lit, x, y, 0.0, 0);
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

		// The light mirrors the focus frame
		if(focus) {
			new Float:pos[3];
			GetPos(focus, pos[0], pos[1], pos[2], g_window);
			SetPos(g_glow, -pos[0], pos[1], 0.0, 0);
			new Float:alpha; // not read
			GetColor(focus, _, _, _, alpha);
		}

		// The message, in the middle
		if(!g_message_shown) {
			new rect[5];
			GetOptionP(g_message, TAG("RECT"), rect, 5);
			if(rect[0]) {
				g_message_shown = 1;
				SetPos(g_message, 0.5 * -float(rect[3] >> 6), -8.0 - 0.5 * float(rect[4] >> 6), 0.0, 0);
				AnimColor(g_message, 0.7843, 0.7843, 0.7843, 1.0, 100.0, 0.0, ANIM_FUNC_LINEAR);
			}
		}
		sleep;
	}

	// It closes
	set_focus(focus, 0, 0, 0.5, 60.0, 60.0, 1, 150.0);
	fade_window(0.0, 300.0);
	AnimColor(g_message, 0.7843, 0.7843, 0.7843, 0.0, 300.0, 0.0, ANIM_FUNC_LINEAR);
	AnimColor(g_backdrop, 1.0, 1.0, 1.0, 0.0, 300.0, 0.0, ANIM_FUNC_LINEAR);
	wait_ms(300);
	SetSystemParam(SYS_ENABLE_NAVIMENU, 1);
	return;
}

// The label of the current one is white
fade_window(Float:alpha, Float:duration)
{
	AnimColor(g_window, red, green, blue, alpha, duration, 0.0, ANIM_FUNC_LINEAR);
	if(select) {
		AnimColor(g_button_labels[0], 0.215, 0.708, 0.999, alpha, duration, 0.0, ANIM_FUNC_LINEAR);
		AnimColor(g_button_labels[1], 1.0, 1.0, 1.0, alpha, duration, 0.0, ANIM_FUNC_LINEAR);
	} else {
		AnimColor(g_button_labels[0], 1.0, 1.0, 1.0, alpha, duration, 0.0, ANIM_FUNC_LINEAR);
		AnimColor(g_button_labels[1], 0.215, 0.708, 0.999, alpha, duration, 0.0, ANIM_FUNC_LINEAR);
	}
	AnimColor(g_buttons[0], 1.0, 1.0, 1.0, alpha, duration, 0.0, ANIM_FUNC_LINEAR);
	AnimColor(g_buttons[1], 1.0, 1.0, 1.0, alpha, duration, 0.0, ANIM_FUNC_LINEAR);
}

// Circle and cross
show_pad_help()
{
	SetSystemParam(SYS_PADHELP, PADHELP_CIRCLE | PADHELP_CROSS);
}
