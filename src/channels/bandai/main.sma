// main.bnx: Small 1.8.4, sc -d1 -t0 -\ -C+ -P+ -;+ KIT=3
// The first page of the channel: opens the window behind it, where everything is

#define NO_STRUTIL // not in this version of the library
#include <bn>
#include "bg_window.inc"

/* @line 42 */
main()
{
	new scene = wndGetScene(WND_BG);
	new downloading;
	new name[32];



	// The window is there already
	if(wndGetName(WND_BG, name, 32) && 0 == strcmp(name, "BANDAI:CommonBG"))
	{
		downloading = GetPubVar(scene, "download_started");

		// Open it again, from the start
		if(!downloading)
		{

			SetSystemParam(SYS_PADHELP, 0);


			load_bg("bg");
			start_bg(2000.0);
		}
		else
		{
			// Back from the downloads
			SendMessage(scene, TAG("DFIN"), 0, 0, 0, 0);
		}
	}
	else
	{

		// The first time
		load_bg("bg");
		start_bg(2000.0);
	}



	// The window does the rest
	for(;;)
	{
		sleep;
	}
}
