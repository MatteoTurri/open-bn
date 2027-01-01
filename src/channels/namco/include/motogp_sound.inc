// The music and the effects of the pages of MotoGP

#if defined _motogp_sound_included
	#endinput
#endif
#define _motogp_sound_included

// The effects of the pages
const SE_ITEM_MOVE = 60;
const SE_ITEM_CANCEL = 61;
const SE_ITEM_DECIDE = 62;
const SE_ITEM_LIMIT = 63; // no more items

// Unless the page before has left the same music
/* @line 15 */
stock load_sounds()
{
	new bd[256];
	new hd[256];
	new sq[256];
	new current[256];
	new changed;


	get_tag_attr("BGM", "bgm_0", "bd", bd, 256);
	get_tag_attr("BGM", "bgm_0", "hd", hd, 256);
	get_tag_attr("BGM", "bgm_0", "sq", sq, 256);


	xmlMakeFullPath(bd, 256);
	xmlMakeFullPath(hd, 256);
	xmlMakeFullPath(sq, 256);

	soundGetInfo(SNDINFO_BGM_STATE, current, 256);
	// Something is playing
	if(current[0])
	{

		soundGetInfo(SNDINFO_BGM_BD, current, 256); if(strcmp(current, bd)) { changed = 1; }
		soundGetInfo(SNDINFO_BGM_HD, current, 256); if(strcmp(current, hd)) { changed = 1; }
		soundGetInfo(SNDINFO_BGM_SQ, current, 256); if(strcmp(current, sq)) { changed = 1; }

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

	get_tag_attr("SE", "se_0", "bd", bd, 256);
	get_tag_attr("SE", "se_0", "hd", hd, 256);


	if(changed) {
		soundSeLoadStart(bd, hd);
		wait_se_load();
	}
}

/* @line 66 */
stock play_se(se)
{
	soundSePlay(se, 255);
}

/* @line 72 */
stock stop_bgm()
{
	soundBgmStop();
}
