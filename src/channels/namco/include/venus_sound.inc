// The music and the effects of the pages of Venus & Braves

#if defined _venus_sound_included
	#endinput
#endif
#define _venus_sound_included

// The effects of the pages
const SE_ITEM_MOVE = 60;
const SE_ITEM_DECIDE = 61;
const SE_QUESTION = 63; // it comes from the side
const SE_VALUE = 64;
const SE_ITEM_CANCEL = 65;
const SE_IMAGE = 67; // an image comes nearer
const SE_VOLUME = 96;

// Unless the page before has left the same music
/* @line 45 */
stock load_sounds()
{
	new bd[256];
	new hd[256];
	new sq[256];
	new current[256];

	get_tag_attr("BGM", "bgm_0", "bd", bd, 256);
	get_tag_attr("BGM", "bgm_0", "hd", hd, 256);
	get_tag_attr("BGM", "bgm_0", "sq", sq, 256);


	xmlMakeFullPath(bd, 256);
	xmlMakeFullPath(hd, 256);
	xmlMakeFullPath(sq, 256);

	new changed;

	soundGetInfo(SNDINFO_BGM_STATE, current, 256);
	// Something is playing
	if(current[0])
	{


		soundGetInfo(SNDINFO_BGM_BD, current, 256);
		if(strcmp(current, bd)) { changed = 1; }
		soundGetInfo(SNDINFO_BGM_HD, current, 256);
		if(strcmp(current, hd)) { changed = 1; }
		soundGetInfo(SNDINFO_BGM_SQ, current, 256);
		if(strcmp(current, sq)) { changed = 1; }

		if(changed)
		{
			soundBgmStop();
		}
	}
	else {
		changed = 1;
	}
	if(changed) {
		soundBgmLoadStart(bd, hd, sq);
		if(wait_bgm_load() > 0)
		{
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

/* @line 111 */
stock play_se(se)
{
	soundSePlay(se, SE_VOLUME);
}

/* @line 120 */
stock stop_bgm()
{
	soundBgmStop();
}
