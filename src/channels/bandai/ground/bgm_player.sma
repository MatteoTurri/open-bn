// ground/bgm_player.bnx: Small 1.8.4, sc -d1 -t0 -\ -C+ -P+ -;+ KIT=5
// The music: "BGM" with the number of a BGM element, 0 for none

#include <bn>

/* @line 7 */
main()
{
	new done;

	done = 0;
	while(!done) { // it never ends
		sleep;

		new msg, number;
		while(RecvMessage(msg, number)) {
			if(msg == TAG("BGM")) {
				play_bgm(number); // the menu has changed
			}
		}
	}
}

/* @line 24 */
play_bgm(number)
{
	new id[32];
	new info[256];
	new changed;
	// One is playing
	soundGetInfo(SNDINFO_BGM_STATE, info, 256);
	if(0 != info[0]) {
		soundBgmStop();
	}

	if(0 == number) {
		return;
	}

	sprintf(id, "bgm_%d", number);

	new bd[256]; // its three files
	new hd[256];
	new sq[256];
	if(!get_tag_attr("BGM", id, "bd", bd, 256)) {
		return;
	}
	if(!get_tag_attr("BGM", id, "hd", hd, 256)) {
		return;
	}
	if(!get_tag_attr("BGM", id, "sq", sq, 256)) {
		return;
	}
	// The same as before?
	changed = 0;
	soundGetInfo(SNDINFO_BGM_BD, info, 256);
	if(strcmp(info, bd)) {
		changed = 1;
	}
	soundGetInfo(SNDINFO_BGM_HD, info, 256);
	if(strcmp(info, hd)) {
		changed = 1;
	}
	soundGetInfo(SNDINFO_BGM_SQ, info, 256);
	if(strcmp(info, sq)) {
		changed = 1;
	}
	// NOTE: bug: the same one was stopped, and does not start again
	if(changed) {
		soundBgmLoadStart(bd, hd, sq);

		new result = wait_bgm_load();
		if(result > 0) {
			soundBgmSeek(0);
			soundBgmPlay();
		}
	}
}
