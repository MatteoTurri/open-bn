// index.bnx: Small 1.8.4, sc -d1 -t0 -\ -C+ -P+ -;+ KIT=5
// The first page of the portal (index.xml): a text and the button to enter

#include <bn>
#pragma dynamic 2000
#include "common.inc"
#include "focus.inc"

new g_user[128]; // not read
new g_pass[128]; // not read
new g_bg_type; // answer of bgno, not read
new g_text_ready; // its height is known
new g_focus;
new g_button;

/* @line 33 */
main()
{
	new url[256];
	new same_bg;
	new bg_name[256];
	new wnd_name[256];

	wndGetName(WND_BG, wnd_name, 256);
	sprintf(bg_name, "BIGLOBE");
	same_bg = 0 == strcmp(wnd_name, bg_name); // still there from another page
	get_tag_attr("LINK", "bg1", "href", url, 256);
	new bg_scene = wndGetScene(WND_BG);
	if(bg_scene && same_bg)
	{
		SendMessage(bg_scene, TAG("RELS"), 0, 0, 0, 0); // fades out
		wait_message(TAG("DEAD"));
	}
	xmlLoadStart(url, "BIGLOBETOP", _, XMLLOAD_BG);
	wait_xml_load();

	init_page(0);

	// Arguments of the page
	GetArg("user", g_user, 128);
	GetArg("pass", g_pass, 128);

	// The 3D view
	SetPos(Camera(0), 0.0, 0.0, 300.0, 0);
	LookAt(Camera(0), Scene(0), 0.0, 0.0, 0.0, 0, 0.0, 0.0, 0.0);


	set_pad_help(0);

	g_focus = create_focus("focus");


	new help;
	// The line of help
	help = CreateNull(Disp2D(0));
	AttachScript(help, _, "winhelp");
	SetPubVar(help, "manager", Self());
	SetPos(help, 0.0, 0.0, 0.0, 0);






















	new text;
	{
		new arg[256];
		text = CreateNull(Disp2D(0));
		sprintf(arg, "group=info;wid=420;hei=200"); // group and size
		AttachScript(text, _, "text", arg);
		SetPubVar(text, "manager", Self());
		SetPos(text, 100.0, 64.0 + (200.0 - 280.0 / 2), 0.0, 0);
	}

	new button;
	{
		new label[256];
		new button_arg[256];
		button = CreateNull(Disp2D(0));
		SetPos(button, 320.0, 280.0, 0.0, 0);
		SetOptionI(button, TAG("ZSRT"), ZSORT_OVERLAY);
		get_tag_attr("TEXT", "btn", "value", label, 256);
		sprintf(button_arg, "text=%s", label);
		AttachScript(button, _, "btn1", button_arg);
		SetPubVar(button, "manager", Self());
		SetPubVar(button, "focus", g_focus);
	}
	g_button = button;



	new year, month, day;
	date(year, month, day); // not read


	// The picture behind is there
	read_until(TAG("BGOK"));

	SendMessage(wndGetScene(WND_BG), TAG("WHO"), 0, 0, 0, 0);
	read_until(TAG("IAM"), g_bg_type);

	set_pad_help(PADHELP_CIRCLE | PADHELP_CROSS);


	show_help(help, 0);

	// All of them fade in
	SendMessage(help, TAG("FRST"), 0, 0, 0, 0);
	SendMessage(text, TAG("FRST"), 0, 0, 0, 0);
	SendMessage(button, TAG("FRST"), 0, 0, 0, 0);
	SendMessage(g_button, TAG("FOCS"), TAG("FRST"), 0, 0, 0);


	for(;;) {
		new msg, Float:a, b, c;
		while(RecvMessage(msg, a, b, c)) {
			if(msg == TAG("CMPL")) { // never sent
			}
			else if(msg == TAG("YSIZ")) {
				if(a > 0.0)
				{
					g_text_ready = 1;
				}
			}


			else if(msg == TAG("FOCS"))
			{
			}
		}
		if(!g_text_ready) // asks again
		{
			SendMessage(text, TAG("YSIZ"), 0, 0, 0, 0);
		}

		new pressed, repeated, sticks;
		PadState(_, pressed, _, repeated);
		read_sticks(sticks);
		repeated = repeated | sticks;
		// Nothing to choose
		if(repeated & PAD_DOWN) {
		}
		else if(repeated & PAD_UP) {
		}
		else if(repeated & PAD_RIGHT) {
		}
		else if(repeated & PAD_LEFT)
		{
		}
		if(pressed & PAD_TRIANGLE) {
		}
		else if(pressed & PAD_SQUARE) {
		}
		else if(pressed & PAD_CIRCLE) { // enters
			sndSePlay(SE_DECIDE);

			SendMessage(text, TAG("FADE"), 0, 1000.0, 0, 0);
			SendMessage(button, TAG("FADE"), 0, 1000.0, 0, 0);
			SendMessage(g_focus, TAG("KILL"), 0, 0, 0, 0);

			open_menu_link(0);
		}
		else if(pressed & PAD_CROSS) { // out of the channel
			sndSePlay(SE_CANCEL);

			SendMessage(text, TAG("FADE"), 0, 1000.0, 0, 0);
			SendMessage(button, TAG("FADE"), 0, 1000.0, 0, 0);
			SendMessage(g_focus, TAG("KILL"), 0, 0, 0, 0);
			wait_frames(60);

			load_top_menu();
			wait_xml_load();
			wait_frames(30);
			Destroy(Self());
		}
		else if(pressed & PAD_L1) {
		}
		else if(pressed & PAD_R1) {
		}
		else if(pressed & PAD_L2) {
		}
		else if(pressed & PAD_R2) {
		}
		else if(pressed & PAD_START)
		{
		}
		sleep;
	}
}

// LINK elements l01, l02, ...
/* @line 227 */
open_menu_link(index)
{
	new id[256];

	sprintf(id, "l%02d", index + 1);
	open_link(id, "online");
}
