// The music and the effects of a page; "BGM_OK" and "SE_OK" are 1 when loaded

#if defined _bgm_included
	#endinput
#endif
#define _bgm_included

// The effects of the pages, and their volume
const SE_JINGLE = 59;
const SE_ITEM_MOVE = 60;
const SE_ITEM_CANCEL = 61;
const SE_ITEM_DECIDE = 62;
const SE_QUESTION = 64;
const SE_VOLUME = 96;

// The music, unless the same is there, and the effects
/* @line 61 */
stock load_sounds()
{
	new bd[256];
	new hd[256];
	new sq[256];
	new loaded[256];

	if(get_tag_attr("BGM", "bgm_0", "bd", bd, 256) && get_tag_attr("BGM", "bgm_0", "hd", hd, 256) &&
			get_tag_attr("BGM", "bgm_0", "sq", sq, 256)) {


		xmlMakeFullPath(bd, 256);
		xmlMakeFullPath(hd, 256);
		xmlMakeFullPath(sq, 256);

		new changed;

		soundGetInfo(SNDINFO_BGM_STATE, loaded, 256);
		// Some music plays
		if(loaded[0])
		{


			soundGetInfo(SNDINFO_BGM_BD, loaded, 256);
			if(strcmp(loaded, bd)) { changed = 1; }
			soundGetInfo(SNDINFO_BGM_HD, loaded, 256);
			if(strcmp(loaded, hd)) { changed = 1; }
			soundGetInfo(SNDINFO_BGM_SQ, loaded, 256);
			if(strcmp(loaded, sq)) { changed = 1; }

			if(changed)
			{
				soundBgmStop();
			}
			else {
				set_wnd_var_int("BGM_OK", 1); // for start_bgm
			}
		}
		else {
			changed = 1;
		}
		if(changed) {
			set_wnd_var_int("BGM_OK", 0);
			set_wnd_var_int("SE_OK", 0);
			soundBgmLoadStart(bd, hd, sq);
			if(wait_bgm_load() > 0)
			{


				set_wnd_var_int("BGM_OK", 1);
			}
		}
	}

	if(get_tag_attr("SE", "se_0", "bd", bd, 256) && get_tag_attr("SE", "se_0", "hd", hd, 256))
	{
		set_wnd_var_int("SE_OK", 0);
		soundSeLoadStart(bd, hd);
		if(wait_se_load() > 0) {
			set_wnd_var_int("SE_OK", 1);
		}
	}
}

/* @line 130 */
stock load_effects()
{
	new bd[256];
	new hd[256];
	if(get_tag_attr("SE", "se_0", "bd", bd, 256) && get_tag_attr("SE", "se_0", "hd", hd, 256)) {
		set_wnd_var_int("SE_OK", 0);
		soundSeLoadStart(bd, hd);
		if(wait_se_load() > 0) {
			set_wnd_var_int("SE_OK", 1);
		}
	}
}

// When they are loaded
/* @line 146 */
stock play_se(se, volume)
{
	new ok;
	if(get_wnd_var_int("SE_OK", ok) && ok) {
		soundSePlay(se, volume);
	}
}

// From the start
/* @line 158 */
stock start_bgm()
{
	soundBgmStop();
	new ok;
	if(get_wnd_var_int("BGM_OK", ok) && ok) {
		soundBgmSeek(0);
		soundBgmPlay();
	}
}

/* @line 171 */
stock stop_bgm()
{
	soundBgmStop();
}
