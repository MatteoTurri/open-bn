// 2003-09/konami.bnx: Small 2.1.0, sc -d0 -t0 -\ -C+ -P+ -;+ KIT=7
// The first page of the channel (konami.xml) in the version of September 2003, which has a mascot on it

#include <bn>
#pragma dynamic 2560
#include "bg.inc"
#include "front.inc"
#include "bg_window.inc"

new g_front;
new g_bg;

main()
{
	SetSystemParam(SYS_PADHELP, 0);

	load_bgm();
	load_se();
	load_bg_window();
	g_front = create_front("front");
	g_bg = create_bg("konamibg");

	// The 3D view
	SetPos(Camera(0), 0.0, 0.0, 300.0, 0);
	LookAt(Camera(0), Scene(0), 0.0, 0.0, 0.0, 0, 0.0, 0.0, 0.0);

	// Its images are there
	wait_front_load();

	new menu;
	menu = CreateNull(Disp2D(0));
	AttachScript(menu, _, "menu", "");
	SetPubVar(menu, "manager", Self());

	// It follows the focus of the menu
	new mascot;
	mascot = CreateNull(Disp2D(0));
	AttachScript(mascot, _, "mascot", "");
	SetPubVar(mascot, "menuobj", menu);
	printf("Mascot Create OK\n");

	new resume[64];
	if(!GetArg("resume", resume, 64)) {
		wait_message(TAG("MNRD"));
		SendMessage(g_bg, TAG("FADE"), TAG("IN"), 0, 0, 0);
		fade_in_front(g_front, 1000.0, 400.0, 400.0);
		wait_front_fade_in();
		SendMessage(menu, TAG("ENTR"), 0, 0, 0, 0);
	} else { // back from a download, "resume" is the item of the main menu
		wait_message(TAG("MNRD"));
		SendMessage(menu, TAG("RSME"), atoi(resume), 0, 0, 0);
		wait_message(TAG("RSME"));
		fade_in_front(g_front, 1000.0, 400.0, 400.0);
		wait_front_fade_in();
		SendMessage(menu, TAG("RRDY"), 0, 0, 0, 0);
	}

	for(;;) {
		new msg, a, b, c;
		while(RecvMessage(msg, a, b, c)) {
			if(msg == TAG("MEND")) { // the menu closes: the frame goes away
				fade_out_front(g_front);
			} else if(msg == TAG("FADE")) { // and the bands
				SendMessage(g_bg, TAG("FADE"), TAG("OUT"), 0, 0, 0);
			} else if(msg == TAG("EXIT")) { // out of the channel
				soundBgmStop();
				load_top_menu();
			} else if(msg == TAG("NEXT")) { // another page: at once
				destroy_front(g_front);
				destroy_bg(g_bg, 1000.0);

				new scene = wndGetScene(WND_BG); // the window behind is no longer needed
				if(scene) { SendMessage(scene, TAG("BG"), TAG("END"), 0, 0, 0); }
			}
		}
		sleep;
	}
	return;
}

// The sounds of the menu
load_se()
{
	new bd[64];
	new hd[64];

	get_tag_attr("SE", "koch_se", "bd", bd, 64);
	get_tag_attr("SE", "koch_se", "hd", hd, 64);
	soundSeLoadStart(bd, hd);
	wait_se_load();
}

// The music of the channel, if it is not playing already
load_bgm()
{
	new bd[256];
	new hd[256];
	new sq[256];

	get_tag_attr("BGM", "koch_bgm", "bd", bd, 256);
	get_tag_attr("BGM", "koch_bgm", "hd", hd, 256);
	get_tag_attr("BGM", "koch_bgm", "sq", sq, 256);
	xmlMakeFullPath(bd, 256);
	xmlMakeFullPath(hd, 256);
	xmlMakeFullPath(sq, 256);

	new current[256]; // the music that is playing
	soundGetInfo(SNDINFO_BGM_STATE, current, 256);
	if(0 != current[0]) {
		new changed;

		soundGetInfo(SNDINFO_BGM_BD, current, 256);
		if(strcmp(current, bd)) { changed = 1; }

		soundGetInfo(SNDINFO_BGM_HD, current, 256);
		if(strcmp(current, hd)) { changed = 1; }

		soundGetInfo(SNDINFO_BGM_SQ, current, 256);
		if(strcmp(current, sq)) { changed = 1; }

		if(!changed) { return; }
	}

	soundBgmLoadStart(bd, hd, sq);
	if(wait_bgm_load() > 0) {
		soundBgmSeek(0);
		soundBgmPlay();
	}
}
