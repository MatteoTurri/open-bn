// amx/info.bnx: Small 1.8.4, sc -d1 -t0 -\ -C+ -P+ -;+ KIT=5
// The page of the notices (info.xml): a text in a frame

#include <bn>
#include "capcom.inc"
#include "util.inc"
#include "pad.inc"
#include "tags.inc"
#include "bg.inc"
#include "items.inc"

new g_state;
new g_wait = 16; // frames before the page changes
new g_root;
new g_window; // blurs what is behind
new g_frame;
new g_panel;
new g_textbox;

/* @line 58 */
init()
{
	g_root = CreateNull(Disp2D(0));

	load_bg();
	create_page();
	send_bg_command(TAG("BLAC"), 0); // no picture behind


	SetSystemParam(SYS_PADHELP, PADHELP_CROSS);

	return;
}

/* @line 74 */
main()
{
	init();


	for(;;)
	{
		update_bg_command();
		read_bg_replies();


		switch(g_state) {
			case 0: // waits for the button
			{
				if(read_pad() & PAD_CROSS) {
					sndSePlay(SE_CANCEL);
					g_wait = 1;
					g_state = 1;
				}
			}
			case 1: // a frame or two
			{
				if(--g_wait < 0) {
					g_state = 2;
				}
			}
			case 2: // back
			{
				new url[64];
				new link[64];
				// The picture of the menu again
				send_bg_command(TAG("SCRL"), 0);
				copy_string(link, "back", 64);
				get_tag_attr("LINK", link, "href", url, 64);
				xmlLoadStart(url, "", _, XMLLOAD_MAIN);
				wait_xml_load();
				Destroy(Self());
			}
		}

		sleep;
	}

	return;
}

/* @line 125 */
create_page()
{
	create_images(g_root, 1.0);

	// The window
	g_window = CreateDefocus(g_root);
	SetPos(g_window, 320.0, 250.0, 0.0, 0);
	SetColor(g_window, 0.0, 0.0, 0.0, 0.0);
	SetOptionI(g_window, TAG("LEVL"), 4);
	SetOptionI(g_window, TAG("ZSRT"), ZSORT_OVERLAY);
	SetOptionF(g_window, TAG("ZOFS"), -3.0);
	// Its edge, a system texture
	g_frame = CreatePlane3x3(g_window);
	SetScale(g_frame, 540.0, 280.0, 1.0);
	SetColor(g_frame, 0.4, 0.4, 1.0, 1.0);
	SetTexture(g_frame, imgGetResource(RES_WINDOW1), 0);
	SetOptionI(g_frame, TAG("ZSRT"), ZSORT_OVERLAY);
	SetOptionF(g_frame, TAG("ZOFS"), 1.0);
	SetOptionI(g_frame, TAG("ALPH"), BLEND_ADD);
	{
		new Float:tex_margins[4] = {0.5, 0.5, 0.5, 0.5}; // corners in the texture
		SetOptionP(g_frame, TAG("MGNT"), tex_margins);

		new Float:margins[4];
		margins[0] = margins[1] = 0.5 * 128.0 / 540.0; // and on the screen: 64 pixels
		margins[2] = margins[3] = 0.5 * 128.0 / 280.0;
		SetOptionP(g_frame, TAG("MGN"), margins);

		// Its color
		g_panel = CreatePlane(g_frame);
		SetPos(g_panel, 0.0, 0.0, 0.0, 0);
		SetScale(g_panel, 1.0, 1.0, 1.0);
		SetColor(g_panel, 0.4, 0.4, 1.0, 1.0);

		SetOptionI(g_panel, TAG("ZSRT"), ZSORT_OVERLAY);
		SetOptionI(g_panel, TAG("ALPH"), BLEND_DEST_ALPHA | BLEND_ADD);
	}

	// The text
	g_textbox = create_textbox(g_window, "textbox_0", 0.0);
	if(0 != g_textbox) {
		new rect[5];
		for(;;) {
			GetOptionP(g_textbox, TAG("RECT"), rect, 5);
			// Laid out
			if(rect[0]) { break; }
			sleep;
		}
		new Float:color[4];
		GetColor(g_textbox, color[0], color[1], color[2], color[3]);
		AnimColor(g_textbox, color[0], color[1], color[2], 1.0, 360.0, 0.0, ANIM_FUNC_LINEAR);
	}


	return;
}
