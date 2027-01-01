// dialogbox.bnx: Small 2.1.0, sc -d1 -t0 -\ -C+ -P+ -;+ KIT=9
// A box over the page, with an image and a text, until a button is pressed

#include <bn>
#include "focus.inc"
/* @files 1 */
#include "terminate.inc"

public Float:width = 300.0; // not read
public Float:height = 300.0; // not read
public Float:meta_alpha = 1.0; // not read
public dialogboxObj; // the box
new g_open;
new g_text;
new g_focus;
new g_backdrop; // the page out of focus

/* @line 52 */
public main()
{
	g_backdrop = CreateDefocus(Self()); // the page behind it
	SetPos(g_backdrop, 0.0, 0.0, 0.0, 0);
	SetOptionI(g_backdrop, TAG("ALPH"), BLEND_ALPHA);
	SetOptionI(g_backdrop, TAG("ZSRT"), ZSORT_OVERLAY);
	SetColor(g_backdrop, 0.95, 0.95, 0.95, 0.0);
	SetOptionI(g_backdrop, TAG("LEVL"), 8);



	// The box
	dialogboxObj = CreatePlane(Disp2D(0));

	SetColor(dialogboxObj, 1.0, 1.0, 1.0, 0.0);

	SetPos(dialogboxObj, 312.0, 240.0, 0.0, 0);
	SetOptionI(dialogboxObj, TAG("ALPH"), BLEND_ALPHA);
	SetOptionI(dialogboxObj, TAG("ZSRT"), ZSORT_OVERLAY);
	SetOptionF(dialogboxObj, TAG("ZOFS"), -2.0);



	new msg, text_y0; // text_y0 is always 0
	new waiting = 1; // always 1
	new url[256];
	new packed[256];
	new text[256];
	new tex;
	new sender;
	new pressed;
	new repeated;
	new Float:text_y;


	g_focus = create_focus("focus");
	SetOptionI(g_focus, TAG("ZSRT"), ZSORT_OVERLAY);
	SetColor(g_focus, 0.0, 0.0, 0.0, 0.0);


	for(;;)
	{
		// From show_dialog_box
		wait_message(TAG("INIT"), sender);
		text_y = float(text_y0); // redundant as written
		SendMessage(sender, TAG("RECV"), 0, 0, 0, 0); // the next message, please


		while(waiting) {
			if(RecvMessageStr(msg, packed, 256) && msg == TAG("POSY")) { break; }
			sleep;
		}
		strunpack(text, packed); // the place of the text
		text_y = float(atoi(text));
		SendMessage(sender, TAG("RECV"), 0, 0, 0, 0);

		while(waiting) {
			if(RecvMessageStr(msg, packed, 256) && msg == TAG("STRI")) { break; }
			sleep;
		}
		strunpack(text, packed); // the text


		imgDecStringStart(text, 15, 64, 64, 640);
		if(IMG_DONE != wait_image_decode()) {
			terminate();
		}
		g_text = CreatePlane(dialogboxObj);
		SetTexture(g_text, imgTexID(), 0, -1);
		SetPos(g_text, 0.0, text_y, 0.0, 0);
		SetScale(g_text, float(imgTexWidth()), float(imgTexHeight()), 1.0);
		SetColor(g_text, 1.0, 1.0, 1.0, 0.0);
		SetOptionI(g_text, TAG("ZSRT"), ZSORT_OVERLAY);

		SendMessage(sender, TAG("RECV"), 0, 0, 0, 0);

		while(waiting) {
			if(RecvMessageStr(msg, packed, 256) && msg == TAG("OPEN")) { break; } sleep;
		}
		strunpack(url, packed); // the image of the box

		imgDecStart(url, 0, 0, -1, 100, 0);
		if(IMG_DONE != wait_image_decode()) {
			terminate();
		}
		tex = imgTexID(); // as large as its image
		SetLocalScale(dialogboxObj, float(imgTexWidth()), float(imgTexHeight()), 1.0);
		SetTexture(dialogboxObj, tex, 0, -1);

		// All of it appears
		AnimColor(g_text, 1.0, 1.0, 1.0, 1.0, 400.0, 0.0, ANIM_FUNC_LINEAR);
		AnimColor(dialogboxObj, 1.0, 1.0, 1.0, 1.0, 400.0, 0.0, ANIM_FUNC_LINEAR);
		AnimColor(g_backdrop, 0.95, 0.95, 0.95, 1.0, 400.0, 0.0, ANIM_FUNC_LINEAR);
		while(ANIM_DONE != AnimGetState(dialogboxObj, ANIM_COLOR)) { sleep; }
		g_open = 1;
		// As if the text were a button
		set_focus(g_focus, g_text, 0, 0.5, 60.0, 60.0, 0.0, 1, 1);

		while(g_open)
		{

			PadState(_, pressed, _, repeated, -1);
			if(repeated & PAD_CIRCLE) { // closes it
				g_open = 0;
				sndSePlay(SE_OPEN);
			}
			sleep;
		}
		AnimColor(dialogboxObj, 1.0, 1.0, 1.0, 0.0, 400.0, 0.0, ANIM_FUNC_LINEAR);
		AnimColor(g_text, 1.0, 1.0, 1.0, 0.0, 400.0, 0.0, ANIM_FUNC_LINEAR);
		AnimColor(g_backdrop, 0.95, 0.95, 0.95, 0.0, 400.0, 0.0, ANIM_FUNC_LINEAR);
		set_focus(g_focus, 0, 0, 0.5, 60.0, 60.0, 150.0, 1, 1); // no focus
		while(ANIM_DONE != AnimGetState(dialogboxObj, ANIM_COLOR)) { sleep; }
		SetTexture(dialogboxObj, 0, 0, -1); // gone: now the image can go too
		imgReleaseTex(tex);
		SendMessage(sender, TAG("RECV"), 0, 0, 0, 0); // the page goes on
	}

	return;
}
