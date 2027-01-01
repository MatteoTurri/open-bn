// The music and the effects of the pages of Death by Degrees

#if defined _nina_sound_included
	#endinput
#endif
#define _nina_sound_included

const SE_ITEM_MOVE = 60;
const SE_ITEM_CANCEL = 61;
const SE_ITEM_DECIDE = 62;

// Unless the page before has left the same music
/* @line 11 */
stock load_sounds()
{
	new bd[128];
	new hd[128];
	new sq[128];
	new info[128];
	new changed;


	get_tag_attr("BGM", "bgm", "bd", bd, 128);
	get_tag_attr("BGM", "bgm", "hd", hd, 128);
	get_tag_attr("BGM", "bgm", "sq", sq, 128);


	xmlMakeFullPath(bd, 128);
	xmlMakeFullPath(hd, 128);
	xmlMakeFullPath(sq, 128);

	soundGetInfo(SNDINFO_BGM_STATE, info, 128);
	// Something is playing
	if(info[0])
	{

		soundGetInfo(SNDINFO_BGM_BD, info, 128); if(strcmp(info, bd)) { changed = 1; }
		soundGetInfo(SNDINFO_BGM_HD, info, 128); if(strcmp(info, hd)) { changed = 1; }
		soundGetInfo(SNDINFO_BGM_SQ, info, 128); if(strcmp(info, sq)) { changed = 1; }

		if(changed) { soundBgmStop(); }
	} else {
		changed = 1;
	}

	if(changed) {
		soundBgmLoadStart(bd, hd, sq);
		if(wait_bgm_load() > 0) {
			soundBgmSeek(0); // from the beginning
			soundBgmPlay();
		}
	}

	get_tag_attr("SE", "se", "bd", bd, 128);
	get_tag_attr("SE", "se", "hd", hd, 128);


	if(changed) {
		soundSeLoadStart(bd, hd);
		wait_se_load();
	}
}

/* @line 62 */
stock play_se(se)
{
	soundSePlay(se, 255);
}
