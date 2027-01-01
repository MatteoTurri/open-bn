// common/ver11/confirm_yesno2.bnx: Small 2.1.0, sc -d1 -t0 -\ -C+ -P+ -;+ KIT=7
// A question with two buttons: "msg", "yes", "no" and "src", the image of its own focus

#define WITH_WND_VAR
#include <bn>
#include "focus.inc"
/* @files 2 */
#include "bgm.inc"

const LABEL_MAX = 8;

public manager; // only checked
new g_focus; // moved onto the buttons
public select; // the button: 0 yes, 1 no; -1 when cancelled
public Float:width = 512.0; // of the window
public Float:height = 220.0;
public Float:red = 0.6; // its color
public Float:green = 0.32;
public Float:blue;
public help_okcancel = 1; // 0: only the circle in the help
new g_backdrop;
new g_base;
new g_window;
new g_message;
new g_labels[2];
new g_buttons[2];
new g_button_lit;
new g_message_shown;

/* @line 39 */
create_message(parent, w, h)
{
	new textbox = CreateTextbox(parent);
	SetOptionI(textbox, TAG("ZSRT"), ZSORT_OVERLAY);
	SetOptionI(textbox, TAG("HALN"), ALIGN_CENTER);

	SetOptionI(textbox, TAG("FSIZ"), 15);
	SetOptionI(textbox, TAG("TW64"), floatround(1.071 * w, 0) << 6);
	SetOptionI(textbox, TAG("TH64"), h << 6);
	SetOptionI(textbox, TAG("LS64"), 9 * 64);
	SetLocalScale(textbox, 0.9333, 0.784, 1.0); // the pixels of a television are not square
	return textbox;
}

/* @line 53 */
create_label(parent, Float:x, Float:y)
{
	new label = CreateLabel(parent);
	SetPos(label, x, y, 0.0, 0);
	SetOptionI(label, TAG("HALN"), ALIGN_CENTER);
	SetOptionI(label, TAG("VALN"), ALIGN_CENTER);
	SetOptionI(label, TAG("FSIZ"), 15);
	SetOptionI(label, TAG("AP64"), 1 * 64);
	SetOptionI(label, TAG("KP64"), 1 * 64);
	SetOptionI(label, TAG("ZSRT"), ZSORT_OVERLAY);
	SetOptionF(label, TAG("ZOFS"), 20.0);
	SetLocalScale(label, 1.0, 0.84, 1.0);
	return label;
}

/* @line 68 */
create_button(parent, Float:x, Float:y)
{
	new button = CreatePlane3x3(parent);
	SetPos(button, x, y, 0.0, 0);
	SetScale(button, 100.0, 32.0, 1.0);
	SetColor(button, 0.0, 0.54, 0.78, 0.0);
	SetOptionI(button, TAG("ZSRT"), ZSORT_OVERLAY);
	SetOptionF(button, TAG("ZOFS"), 10.0);
	SetOptionI(button, TAG("ALPH"), BLEND_ADD);

	new Float:tex_margins[4] = {0.5, 0.5, 0.5, 0.5}; // square ends, half as large as the short side
	SetOptionP(button, TAG("MGNT"), tex_margins);

	new Float:size[3];
	GetScale(button, size[0], size[1], size[2]);

	new Float:margins[4];
	if(size[0] > size[1]) {
		margins[0] = margins[1] = 0.5 * size[1] / size[0];
		margins[2] = margins[3] = 0.5;
	}
	else {
		margins[2] = margins[3] = 0.5 * size[0] / size[1];
		margins[0] = margins[1] = 0.5;
	}
	SetOptionP(button, TAG("MGN"), margins);
	return button;
}

new g_no_text[LABEL_MAX];

/* @line 100 */
main()
{
	assert manager;




	new message[256];
	GetArg("msg", message, 256);
	new yes_text[LABEL_MAX];
	GetArg("yes", yes_text, LABEL_MAX);
	if(!GetArg("no", g_no_text, LABEL_MAX))
	{
		sprintf(g_no_text, "");
	}
	if(0 == strlen(g_no_text)) { select = 0; } // only one button

	new focus_image[256];
	GetArg("src", focus_image, 256); // image of the focus


	select = clamp(select, 0, 1);





	g_focus = create_focus("focus", focus_image, 0.8);
	SetOptionI(g_focus, TAG("ZSRT"), ZSORT_OVERLAY);

	// The page behind, out of focus
	g_backdrop = CreateDefocus(Self());
	SetColor(g_backdrop, 1.0, 1.0, 1.0, 0.0);
	SetOptionI(g_backdrop, TAG("LEVL"), 2);
	SetOptionI(g_backdrop, TAG("ZSRT"), ZSORT_OVERLAY);
	SetOptionF(g_backdrop, TAG("ZOFS"), -3.0);



	g_base = CreatePlane(g_backdrop);
	SetLocalScale(g_base, 2.0 * width, 2.0 * height, 1.0);
	SetColor(g_base, 1.0, 1.0, 1.0, 0.0);
	SetOptionI(g_base, TAG("ZSRT"), ZSORT_OVERLAY);
	SetOptionF(g_base, TAG("ZOFS"), -2.0);
	SetOptionI(g_base, TAG("ALPH"), BLEND_KEEP);




	// The window
	g_window = CreatePlane(g_base);
	SetScale(g_window, width, height, 1.0);
	SetColor(g_window, red, green, blue, 0.0);

	SetOptionI(g_window, TAG("ZSRT"), ZSORT_OVERLAY);
	SetOptionF(g_window, TAG("ZOFS"), -1.0);
	SetOptionI(g_window, TAG("ALPH"), BLEND_ALPHA);
	{
		new Float:tex_margins[4] = {0.5, 0.5, 0.5, 0.5};
		SetOptionP(g_window, TAG("MGNT"), tex_margins);

		new Float:margins[4];
		margins[0] = margins[1] = 0.5 * 128.0 / width;
		margins[2] = margins[3] = 0.5 * 128.0 / height;
		SetOptionP(g_window, TAG("MGN"), margins);
	}


	// Seen when its size is known
	g_message = create_message(g_backdrop, floatround(width - 48.0, 0), floatround(height - 48.0, 0));

	SetOptionS(g_message, TAG("UTF8"), message);
	SetColor(g_message, 1.0, 1.0, 1.0, 0.0);




	new rect[5];
	new Float:button_w;
	new Float:button_y = height / 2.0 - 32.0;



	// Yes
	g_buttons[0] = create_button(g_backdrop, strlen(g_no_text) ? -64.0 : 0.0, button_y);
	SetTexture(g_buttons[0], imgGetResource(RES_BUTTON0), 0);
	g_labels[0] = create_label(g_backdrop, strlen(g_no_text) ? -64.0 : 0.0, button_y);
	SetColor(g_labels[0], 0.902, 0.588, 0.235, 0.0);
	SetOptionS(g_labels[0], TAG("UTF8"), yes_text);
	SetOptionI(g_labels[0], TAG("ALPH"), BLEND_ADD);
	for(;;)
	{
		GetOptionP(g_labels[0], TAG("RECT"), rect, 5);
		if(rect[0]) { break; }
		sleep;
	}
	button_w = 20.0 + rect[3] / 64.0; // as large as the longer label
	SetScale(g_buttons[0], button_w, 32.0, 1.0);



	if(strlen(g_no_text))
	{
		g_buttons[1] = create_button(g_backdrop, 64.0, button_y); // no
		SetTexture(g_buttons[1], imgGetResource(RES_BUTTON0), 0);
		g_labels[1] = create_label(g_backdrop, 64.0, button_y);
		SetColor(g_labels[1], 0.902, 0.588, 0.235, 0.0);
		SetOptionS(g_labels[1], TAG("UTF8"), g_no_text);
		SetOptionI(g_labels[1], TAG("ALPH"), BLEND_ADD);
		for(;;)
		{
			GetOptionP(g_labels[1], TAG("RECT"), rect, 5);
			if(rect[0]) { break; }
			sleep;
		}
		if(button_w < 20.0 + rect[3] / 64.0)
		{
			button_w = 20.0 + rect[3] / 64.0;
			SetScale(g_buttons[0], button_w, 32.0, 1.0);
		}
		SetScale(g_buttons[1], button_w, 32.0, 1.0);
	}


	// The pressed one
	g_button_lit = create_button(g_backdrop, 0.0, button_y);
	SetScale(g_button_lit, button_w, 32.0, 1.0);
	SetTexture(g_button_lit, imgGetResource(RES_BUTTON1), 0);
	Hide(g_button_lit);



	// It opens
	play_se(SE_QUESTION, SE_VOLUME);


	fade_window(1.0, 300.0);
	AnimColor(g_backdrop, 0.35, 0.35, 0.35, 1.0, 300.0, 0.0, ANIM_FUNC_LINEAR);
	wait_ms(300);


	while(!g_message_shown)
	{
		GetOptionP(g_message, TAG("RECT"), rect, 5);
		if(rect[0]) {
			g_message_shown = 1;
			SetPos(g_message, 0.467 * -float(rect[3] >> 6), 0.467 * -float(rect[4] >> 6), 0.0, 0);
			AnimColor(g_message, 1.0, 1.0, 1.0, 1.0, 100.0, 0.0, ANIM_FUNC_LINEAR);
		}
		sleep;
	}

	new start = tickcount();


	show_pad_help();


	set_focus(g_focus, g_buttons[select], 0, 0.5, 60.0, 60.0, 1);

	for(;;)
	{
		{





















































			new pressed;
			PadState(_, pressed);

			if(strlen(g_no_text))
			{

				if(pressed & PAD_RIGHT && !select)
				{
					play_se(SE_ITEM_MOVE, SE_VOLUME);
					select++;
					set_focus(g_focus, g_buttons[select], 0, 0.5, 60.0, 60.0, 1);
					fade_window(1.0, 100.0);
				}
				else if(pressed & PAD_LEFT && select)
				{
					play_se(SE_ITEM_MOVE, SE_VOLUME);
					select--;
					set_focus(g_focus, g_buttons[select], 0, 0.5, 60.0, 60.0, 1);
					fade_window(1.0, 100.0);
				}
			}

			assert select >= 0;
			assert select < 2;

			// Not yet
			if(tickcount() - start < 300) {
				pressed = 0;
			}


			if(pressed & PAD_CIRCLE && !is_animating(g_focus)) {
				play_se(SE_ITEM_DECIDE, SE_VOLUME);



				// The button flashes
				SetPos(g_button_lit, strlen(g_no_text) ? select ? 66.0 : -62.0 : 2.0, 2.0 + button_y, 0.0, 0);
				Show(g_button_lit);
				AnimColor(g_buttons[select], 0.0, 0.54, 0.78, 0.0, 100.0, 0.0, ANIM_FUNC_LINEAR);
				AnimColor(g_button_lit, 0.0, 0.54, 0.78, 1.0, 100.0, 0.0, ANIM_FUNC_LINEAR);
				wait_ms(100);
				AnimColor(g_buttons[select], 0.0, 0.54, 0.78, 1.0, 100.0, 0.0, ANIM_FUNC_LINEAR);
				AnimColor(g_button_lit, 0.0, 0.54, 0.78, 0.0, 100.0, 0.0, ANIM_FUNC_LINEAR);
				wait_ms(100);
				Hide(g_button_lit);

				break;
			}


			if(strlen(g_no_text)) {
				if(pressed & PAD_CROSS && !is_animating(g_focus)) {
					play_se(SE_ITEM_CANCEL, SE_VOLUME);
					select = -1;
					break;
				}
			}
		}


		new msg, a, b;
		RecvMessage(msg, a, b); // throw away the messages
		sleep;
	}

	hide_pad_help();

	// It closes
	set_focus(g_focus, 0, 0, 0.5, 60.0, 60.0, 1);


	fade_window(0.0, 300.0);
	AnimColor(g_message, 1.0, 1.0, 1.0, 0.0, 300.0, 0.0, ANIM_FUNC_LINEAR);
	AnimColor(g_backdrop, 1.0, 1.0, 1.0, 0.0, 300.0, 0.0, ANIM_FUNC_LINEAR);
	wait_ms(300);


	kill_focus(g_focus);

	return;
}

// The label of the current button is white
/* @line 399 */
fade_window(Float:alpha, Float:duration)
{
	AnimColor(g_window, red, green, blue, 0.8 * alpha, duration, 0.0, ANIM_FUNC_LINEAR);
	if(select) {
		AnimColor(g_labels[0], 0.902, 0.588, 0.235, 0.2 * alpha, duration, 0.0, ANIM_FUNC_LINEAR);
		if(strlen(g_no_text)) { AnimColor(g_labels[1], 1.0, 1.0, 1.0, alpha, duration, 0.0, ANIM_FUNC_LINEAR); }

} else {
		AnimColor(g_labels[0], 1.0, 1.0, 1.0, alpha, duration, 0.0, ANIM_FUNC_LINEAR);
		if(strlen(g_no_text)) { AnimColor(g_labels[1], 0.902, 0.588, 0.235, 0.2 * alpha, duration, 0.0, ANIM_FUNC_LINEAR); }
	}
	AnimColor(g_buttons[0], 1.0, 1.0, 1.0, alpha, duration, 0.0, ANIM_FUNC_LINEAR);
	if(strlen(g_no_text)) { AnimColor(g_buttons[1], 1.0, 1.0, 1.0, alpha, duration, 0.0, ANIM_FUNC_LINEAR); }
}

/* @line 414 */
show_pad_help()
{
	if(help_okcancel) {
		SetSystemParam(SYS_PADHELP, PADHELP_CIRCLE | PADHELP_CROSS);
	} else {
		SetSystemParam(SYS_PADHELP, PADHELP_CIRCLE);
	}
}

/* @line 422 */
hide_pad_help()
{
	SetSystemParam(SYS_PADHELP, 0);
}
