// 2004-07/mingol/xml/ground/bg3f.bnx: Small 1.8.4, sc -d1 -t0 -\ -C+ -P+ -;+ KIT=5
// The window behind the pages of the golf games: music, and images on the orders of the page

#include <bn>
/* @files 3 */
#include "golf.inc"

const SLOT_MAX = 24;
const COMMAND_MAX = 16;
const TRY_MAX = 3; // for each image

new Float:g_base_fade_time = 400.0; // in ms

// The images in memory
new g_textures[SLOT_MAX];
new g_texture_names[SLOT_MAX][64];
new g_texture_ticks[SLOT_MAX]; // tickcount when it was loaded

// The orders of the page, while their images load
new g_commands[COMMAND_MAX]; // "GETX", "DISP", "LOOP", "NEXT", or "READ", which only loads; no script sends them
new g_command_names[COMMAND_MAX][64];
new g_command; // the last one
new g_command_count;

// Two planes, one while the other goes
new g_screens[2];
new Float:g_screen_pos[3] = {185.0, 222.0, 1.0};
new Float:g_texture_sizes[SLOT_MAX][2];
new g_screen; // the one in front
new g_appearing = 1;

// The images that change by themselves
new g_loop[10]; // slots
new g_loop_count;
new g_loop_pos;
new Float:g_fade_time = 400.0; // of an image, in ms
new Float:g_loop_fade_time = 2000.0;
new Float:g_loop_delay = 2000.0;
new g_page; // the script of the page
new g_shows_to_tell; // the page gets "FDIN" for each one
public ScreenActive;
public ScreenMasked; // hidden by "SCRN" "HIDE"
new g_base; // color behind the page

/* @line 63 */
main()
{
	new msg, a;
	new unused;
	new unused2[2];
	new name[64];


	g_base = CreatePlane(Disp2D(0));












	// The color behind all, clear until "BGSC"
	SetColor(g_base, 0.0, 0.5, 0.0, 0.0);
	SetPos(g_base, 320.0, 224.0, 0.0, 0);
	SetLocalScale(g_base, 640.0, 448.0, 1.0);
	SetScale(g_base, 1.0, 1.0, 1.0);


	for(new i; i < 2; i++) {
		g_screens[i] = CreatePlane(Disp2D(0));
		SetColor(g_screens[i], 1.0, 1.0, 1.0, 0.0);
		SetPos(g_screens[i], g_screen_pos[0], g_screen_pos[1], g_screen_pos[2], 0);
		SetOptionI(g_screens[i], TAG("ALPH"), BLEND_ALPHA);
		SetOptionI(g_screens[i], TAG("ZSRT"), ZSORT_NONE);
	}

	// The images are read by a script of their own
	new reader = CreatePlane(Disp2D(0));
	AttachScript(reader, "ReadAndDecode", "", "");

	new slot, w, h;
	new b;
	new command;
	{

		new now = tickcount();
		for(new i; i < SLOT_MAX; i++) { g_texture_ticks[i] = now; } // all of them free

	}

	start_bgm();

	for(;;) {
		while(RecvMessageStr(msg, name, 64)) {
			if(msg == TAG("GETX") || msg == TAG("DISP") || msg == TAG("READ") || msg == TAG("LOOP") || msg == TAG("NEXT")) {
				printf("Find %s\n", name); // the image is in memory?
				if(g_command_count < COMMAND_MAX)
				{
					g_command_count++;
					g_command = (g_command + 1) % COMMAND_MAX;
					g_commands[g_command] = msg;
					copy_string(g_command_names[g_command], name, strlen(name));

					for(slot = 0; slot < SLOT_MAX; slot++) {
						if(0 == strcmp(g_texture_names[slot], name))
						{
							printf("--> [%2d]\n", slot);

							SendMessage(Self(), TAG("FIND"), g_command, slot, 0, 0); // as if it were read now
							goto next_command;
						}
					}


					printf("%2d Read[%2d] %s\n", g_command, g_command_count, name);
					SendMessageStr(reader, g_command, name); // it answers "DONE" or "FAIL"
				}
				else { printf("ERROR:bg3e CMD table overflow !!!\n"); }
			}

			next_command:
		}

		while(RecvMessage(msg, a, b, w, h)) {
			if(msg == TAG("FIND") || msg == TAG("DONE"))
			{
				// The image of an order is ready
				g_command_count--;
				command = g_commands[a];
				if(msg == TAG("FIND")) {
					slot = b;
				}
				else if(msg == TAG("DONE"))
				{

					imgKeepTex(b); // b is the texture
					slot = free_slot();
					g_textures[slot] = b;
					g_texture_ticks[slot] = tickcount();
					g_texture_sizes[slot][0] = float(w);
					g_texture_sizes[slot][1] = float(h);
					copy_string(g_texture_names[slot], g_command_names[a], strlen(g_command_names[a]));
					printf("%2d TexID[%2d] = %s\n", a, slot, g_texture_names[slot]);
				}




				if(command == TAG("GETX")) { // the page wants the texture
					if(IsValidObject(g_page)) {
						SendMessage(g_page, TAG("GETX"), g_textures[slot],
								floatround(g_texture_sizes[slot][0], 0), floatround(g_texture_sizes[slot][1], 0), 0);
						goto next_message;
					}
					printf("+++++ 230\n");
				}
				else if(command == TAG("DISP") || command == TAG("LOOP")) { // it is shown, "LOOP" starts a loop
					ScreenActive = 1;
					g_shows_to_tell++;
					// The one in front goes, the other comes
					AnimColor(g_screens[g_screen], 1.0, 1.0, 1.0, 0.0, g_fade_time, 0.0, ANIM_FUNC_LINEAR);

					g_loop_count = 0;

					g_screen = (g_screen + 1) % 2;
					SetTexture(g_screens[g_screen], g_textures[slot], 0);
					SetLocalScale(g_screens[g_screen], g_texture_sizes[slot][0], g_texture_sizes[slot][1], 1.0);
					g_appearing = 1;
					AnimColor(g_screens[g_screen], 1.0, 1.0, 1.0, 1.0, g_fade_time, 0.0, ANIM_FUNC_LINEAR);
					if(command == TAG("LOOP"))
					{
						printf("Loop[%d] = %d for %s\n", g_loop_count, slot, g_texture_names[slot]);
						g_loop[g_loop_count++] = slot;
						g_loop_pos = 0;
					}
				}
				else if(command == TAG("NEXT")) // one more for the loop
				{
					if(g_loop_count > 0)
					{
						printf("Next[%d] = %d for %s\n", g_loop_count, slot, g_texture_names[slot]);
						g_loop[g_loop_count++] = slot;
					}
					else {
						printf("Next IGNORED %d for %s\n", slot, g_texture_names[slot]); }
				}
			}

			else if(msg == TAG("FAIL"))
			{
				// It could not be read
				g_command_count--;
				command = g_commands[a];
				if(IsValidObject(g_page)) {
					SendMessage(g_page, TAG("SCRN"), TAG("FAIL"), command, 0, 0);
					printf("Send FAIL for %s\n", g_command_names[a]);
				} else {
					printf("+++++ 260\n"); }
			}
			else if(msg == TAG("MYID"))
			{
				g_page = a; // from connect_bg of the page
				if(IsValidObject(g_page)) {
					SendMessage(g_page, TAG("SCRN"), TAG("REDY"), 0, 0, 0);
					g_shows_to_tell = 0;
					printf("bg Send REDY\n");
				} else {
					printf("+++++ 280\n"); }
			}
			else if(msg == TAG("SCRN")) {
				new chars[2];
				// The images: hidden and seen again, no more, times of the fades
				tag_to_string(chars, a);
				printf("bg Rcv SCRN:%s\n", chars);
				if(a == TAG("HIDE")) {
					if(ScreenActive)
					{
						ScreenMasked = 1;
						for(new i; i < 2; i++) {
							Hide(g_screens[i]);
						}
					}
				} else if(a == TAG("SHOW")) // never sent
				{
					ScreenMasked = 0;
					for(new i; i < 2; i++) {
						Show(g_screens[i]);
					}
				} else if(a == TAG("OFF")) // never sent
				{
					ScreenActive = 0;
					ScreenMasked = 0;
					clear_screens();
				}

				else if(a == TAG("FDT0")) // never sent, as the next two
				{
					g_fade_time = float(b);
				}

				else if(a == TAG("FDT1"))
				{
					g_loop_fade_time = float(b);
				}

				else if(a == TAG("FDT2"))
				{
					g_loop_delay = float(b);
				}
			}

			else if(msg == TAG("BGSC")) {
				if(a == TAG("ON"))
				{
					// The color behind them
					AnimColor(g_base, 0.837, 0.882, 0.63, 1.0, g_base_fade_time, 0.0, ANIM_FUNC_LINEAR);

				}
				else if(a == TAG("OFF")) { // never sent
					AnimColor(g_base, 0.837, 0.882, 0.63, 0.0, g_base_fade_time, 0.0, ANIM_FUNC_LINEAR);
				}
				else if(a == TAG("EXIT")) {
					printf("exit proc[%f]\n", b);

					close_base(g_base_fade_time);

					printf("return to game channel\n");
					soundBgmStop();
					return xmlLoadStart("$$BUILDIN_TOPMENU$$", "", "", XMLLOAD_MAIN);
				}
			}
			next_message:
		}

		update_loop();

		sleep;
	}

	return 0;
}

/* @line 305 */
is_not_in_loop(slot)
{
	for(new i; i < g_loop_count; i++) {
		if(slot == g_loop[i]) { return 0; }
	}
	return 1;
}

// Never one of the loop
/* @line 315 */
find_oldest_slot()
{
	new oldest;
	new time = tickcount();
	for(new i; i < SLOT_MAX; i++) {
		if(g_texture_ticks[i] < time && is_not_in_loop(i)) {
			time = g_texture_ticks[i];
			oldest = i;
		}
	}
	g_texture_ticks[oldest] = tickcount();
	return oldest;
}

/* @line 331 */
free_slot()
{
	new slot = find_oldest_slot();
	imgReleaseTex(g_textures[slot]);
	printf("bg: relese tex:%2d for %s\n", slot, g_texture_names[slot]);

	return slot;
}

// The images of the loop, one after the other
/* @line 340 */
update_loop()
{
	if(g_appearing && ANIM_DONE == AnimGetState(g_screens[g_screen], ANIM_COLOR))
	{
		if(g_shows_to_tell > 0) {
			g_shows_to_tell--;
			if(IsValidObject(g_page)) {
				SendMessage(g_page, TAG("SCRN"), TAG("FDIN"), 0, 0, 0);
			}
			else
			{
				g_shows_to_tell = 0;
				printf("+++++ 422\n");
			}
		}


		if(g_loop_count <= 1) { return; } // nothing to change
		AnimColor(g_screens[g_screen], 1.0, 1.0, 1.0, 0.0, g_loop_fade_time, g_loop_delay, ANIM_FUNC_LINEAR);
		g_appearing = 0; // it stays, then it goes
	}
	else if(!g_appearing && AnimGetState(g_screens[g_screen], ANIM_COLOR) == ANIM_RUN)
	{
		g_screen = (g_screen + 1) % 2;
		if(0 == g_loop_count) { return; }
		g_loop_pos = (g_loop_pos + 1) % g_loop_count;
		SetTexture(g_screens[g_screen], g_textures[g_loop[g_loop_pos]], 0);
		SetLocalScale(g_screens[g_screen], g_texture_sizes[g_loop[g_loop_pos]][0], g_texture_sizes[g_loop[g_loop_pos]][1], 1.0);
		g_appearing = 1;
		AnimColor(g_screens[g_screen], 1.0, 1.0, 1.0, 1.0, g_loop_fade_time, 0.0, ANIM_FUNC_LINEAR);
	}
}

/* @line 373 */
clear_screens()
{
	g_loop_count = 0;
	g_loop_pos = 0;
	for(new i; i < 2; i++) {
		AnimColor(g_screens[i], 1.0, 1.0, 1.0, 0.0, g_base_fade_time, 0.0, ANIM_FUNC_LINEAR);
	}
}

/* @line 385 */
close_base(time)
{
	wait_ms(time); // NOTE: bug: a Float taken for an integer: it does not wait







	Destroy(g_base);
}

// The script that loads the images, on an object of its own. At the end of a for that declares its variable the
// compiler also forgets a label that a goto in the loop has named and that comes later: the two goto jump to address 0,
// the first function of the module
/* @line 401 */
public ReadAndDecode()
{
	new number; // of the order
	new status;
	new texture;
	new w, h;
	new path[64];
	new bg = wndGetScene(WND_BG); // it gets the answers

	for(;;) {
		while(RecvMessageStr(number, path, 64)) {
			for(new i; i < TRY_MAX; i++) // NOTE: bug: its end forgets next_image, see above
			{
				imgDecStart(path, 0, 0, -1, 100, 0);

				status = wait_image_decode();
				if(IMG_DONE != status) {
					printf("????? imgDecWait error:%d in bg3e4.sma line:432\n", status);
					goto next_try;
				}


				texture = imgTexID();
				if(0 != texture)
				{
					w = imgTexOrgWidth();
					h = imgTexOrgHeight();

					if(IsValidObject(bg)) {
						SendMessage(bg, TAG("DONE"), number, texture, w, h);
						goto next_image;
					}
					printf("+++++ 486\n");
				}



				else if(IsValidObject(bg)) {
					SendMessage(bg, TAG("FAIL"), number, 0, 0, 0);
					goto next_image;
				}
				else { printf("+++++ 495\n"); }


				next_try:
			}
			printf("ERROR : bg3e4 trycount over !!!\n");
			if(IsValidObject(bg)) {
				SendMessage(bg, TAG("FAIL"), number, 0, 0, 0);
			}
			else { printf("+++++ 504\n"); }

			next_image:
		}

		sleep;
	}
}

// Unless the same music plays already
/* @line 464 */
start_bgm()
{
	new bd[256];
	new hd[256];
	new sq[256];
	get_tag_attr("BGM", "bgm00", "bd", bd, 256);
	get_tag_attr("BGM", "bgm00", "hd", hd, 256);
	get_tag_attr("BGM", "bgm00", "sq", sq, 256);


	xmlMakeFullPath(bd, 256);
	xmlMakeFullPath(hd, 256);
	xmlMakeFullPath(sq, 256);


	new loaded[256];
	soundGetInfo(SNDINFO_BGM_STATE, loaded, 256);
	if(0 != loaded[0]) // something plays
	{
		new changed;

		soundGetInfo(SNDINFO_BGM_BD, loaded, 256);
		if(strcmp(loaded, bd)) { changed = 1; }

		soundGetInfo(SNDINFO_BGM_HD, loaded, 256);
		if(strcmp(loaded, hd)) { changed = 1; }

		soundGetInfo(SNDINFO_BGM_SQ, loaded, 256);
		if(strcmp(loaded, sq)) { changed = 1; }

		if(!changed) { return; }

	}

	soundBgmLoadStart(bd, hd, sq);
	if(wait_bgm_load() > 0)
	{

		soundBgmSeek(0);
		soundBgmPlay();
	}
}
