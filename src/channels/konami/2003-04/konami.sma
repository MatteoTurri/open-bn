// 2003-04/konami.bnx: Small 1.8.4, sc -d1 -t0 -\ -C+ -P+ -;+ KIT=4
// The first page of the channel (konami.xml): the music, the window behind it and the other scripts

#include <bn>
#pragma dynamic 2560
#include "konami.inc"
#include "bg.inc"
#include "image.inc"
#include "front.inc"
#include "common/bg.inc"
#include "common/pad_util.inc"
#include "bg_window.inc"

new g_front;
new g_bg;

/* @line 19 */
main()
{
	SetSystemParam(SYS_PADHELP, 0);




	new bd[256]; // the music of the channel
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
	// Another music, or none
	if(0 != current[0])
	{
		new changed;

		soundGetInfo(SNDINFO_BGM_BD, current, 256);
		if(strcmp(current, bd)) { changed = 1; }

		soundGetInfo(SNDINFO_BGM_HD, current, 256);
		if(strcmp(current, hd)) { changed = 1; }

		soundGetInfo(SNDINFO_BGM_SQ, current, 256);
		if(strcmp(current, sq)) { changed = 1; }

		if(changed)
		{
			soundBgmStop();
			soundBgmLoadStart(bd, hd, sq);
			wait_bgm_load();
			soundBgmSeek(0);
			soundBgmPlay();
		}
	}
	else {
		soundBgmStop();
		soundBgmLoadStart(bd, hd, sq);
		wait_bgm_load();
		soundBgmSeek(0);
		soundBgmPlay();
	}











	load_bg_window();
	g_front = create_front("front");
	g_bg = create_bg("konamibg", 1000.0);
	// The 3D view
	SetPos(Camera(0), 0.0, 0.0, 300.0, 0);
	LookAt(Camera(0), Scene(0), 0.0, 0.0, 0.0, 0, 0.0, 0.0, 0.0);

	// Its images are there
	wait_front_load();

	new menu;

	menu = CreateNull(Disp2D(0));
	AttachScript(menu, _, "menu", "");
	SetPubVar(menu, "manager", Self());








	new resume[64];
	if(!GetArg("resume", resume, 64)) {
		wait_message(TAG("MNRD"));

		SendMessage(g_bg, TAG("FADE"), TAG("IN"), 0, 0, 0);
		fade_in_front(g_front, 1000.0, 400.0, 400.0);
		wait_front_fade_in(g_front);
		SendMessage(menu, TAG("ENTR"), 0, 0, 0, 0);
	}
	else { // back from a download, "resume" is the item of the main menu
		wait_message(TAG("MNRD"));
		SendMessage(menu, TAG("RSME"), atoi(resume), 0, 0, 0);
		wait_message(TAG("RSME"));
		fade_in_front(g_front, 1000.0, 400.0, 400.0);
		wait_front_fade_in(g_front);
		SendMessage(menu, TAG("RRDY"), 0, 0, 0, 0);
	}


	for(;;)
	{
		new msg, a, b, c;
		while(RecvMessage(msg, a, b, c))
		{
			if(msg == TAG("MEND")) // the menu closes: the frame goes away
			{

				fade_out_front(g_front);
			}



			else if(msg == TAG("FADE")) // and the bands
			{
				SendMessage(g_bg, TAG("FADE"), TAG("OUT"), 0, 0, 0);
			}
			else if(msg == TAG("EXIT")) // out of the channel
			{

				soundBgmStop();

				load_top_menu();
			}
		}














		sleep;
	}
	return;
}
