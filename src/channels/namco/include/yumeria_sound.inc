// The music and the effects of the pages of Yumeria

#if defined _yumeria_sound_included
	#endinput
#endif
#define _yumeria_sound_included

/* @files 1 */

const SYSTEM_SE_MAX = 8;

// The SOUND element se gives other numbers; -1 to -8 are sounds of the system
public _SE_DECIDE = -1;
public _SE_CANCEL = -2;
public _SE_COMPLETE = -3;
public _SE_FAILED = -4;
public _SE_DLG_OPEN = -5;
public _SE_DLG_OK = -6;
public _SE_DLG_CANCEL = -7;
public _SE_CURSOR = -8;
public _SE_OTHER_1 = -100; // no sound, as the next four
public _SE_OTHER_2 = -101;
public _SE_OTHER_3 = -102;
public _SE_OTHER_4 = -103;
public _SE_OTHER_5 = -104;
new g_system_se[SYSTEM_SE_MAX] = {SE_DECIDE, SE_CANCEL, SE_PAGE, 10, SE_DIALOG_OPEN, SE_DECIDE, SE_CANCEL, SE_CURSOR};

// Unless the page before has left the same music
/* @line 28 */
stock load_bgm()
{
	new bd[256];
	new hd[256];
	new sq[256];
	new info[256];

	if(get_tag_attr("SOUND", "bgm", "bd", bd, 256) && get_tag_attr("SOUND", "bgm", "hd", hd, 256) &&
			get_tag_attr("SOUND", "bgm", "sq", sq, 256)) {



		xmlMakeFullPath(bd, 256);
		xmlMakeFullPath(hd, 256);
		xmlMakeFullPath(sq, 256);


		soundGetInfo(SNDINFO_BGM_STATE, info, 256);

		new changed;

		// Something is playing
		if(info[0])
		{
			soundGetInfo(SNDINFO_BGM_BD, info, 256);
			if(0 != strcmp(info, bd)) { changed = 1; }
			soundGetInfo(SNDINFO_BGM_HD, info, 256);
			if(0 != strcmp(info, hd)) { changed = 1; }
			soundGetInfo(SNDINFO_BGM_SQ, info, 256);
			if(0 != strcmp(info, sq)) { changed = 1; }


			if(changed) {
				soundBgmStop();
			}
		} else {
			changed = 1;
		}
		if(changed) {
			set_wnd_var_int("BGM_OK", 0);
			soundBgmLoadStart(bd, hd, sq);
			if(wait_bgm_load() > 0)
			{
				soundBgmSeek(0); // from the beginning
				set_wnd_var_int("BGM_OK", 1);
				soundBgmPlay();
			} else {
				printf("BGMInit Failed(at soundBgmLoadWait).\n");
				return -1;
			}
		}
		printf("BGMInit OK.\n");
		return 0;
	}
	printf("BGMInit Failed(No BGM Attribute).\n");
	return -1;
}

/* @line 92 */
stock load_se()
{
	new bd[256];
	new hd[256];
	new value[256];

	if(get_tag_attr("SOUND", "se", "decide", value, 256)) { _SE_DECIDE = atoi(value); }
	if(get_tag_attr("SOUND", "se", "cancel", value, 256)) { _SE_CANCEL = atoi(value); }
	if(get_tag_attr("SOUND", "se", "complete", value, 256)) { _SE_COMPLETE = atoi(value); }
	if(get_tag_attr("SOUND", "se", "failed", value, 256)) { _SE_FAILED = atoi(value); }
	if(get_tag_attr("SOUND", "se", "dlg_open", value, 256)) { _SE_DLG_OPEN = atoi(value); }
	if(get_tag_attr("SOUND", "se", "dlg_ok", value, 256)) { _SE_DLG_OK = atoi(value); }
	if(get_tag_attr("SOUND", "se", "dlg_cancel", value, 256)) { _SE_DLG_CANCEL = atoi(value); }
	if(get_tag_attr("SOUND", "se", "cursor", value, 256)) { _SE_CURSOR = atoi(value); }
	if(get_tag_attr("SOUND", "se", "other1", value, 256)) { _SE_OTHER_1 = atoi(value); }
	if(get_tag_attr("SOUND", "se", "other2", value, 256)) { _SE_OTHER_2 = atoi(value); }
	if(get_tag_attr("SOUND", "se", "other3", value, 256)) { _SE_OTHER_3 = atoi(value); }
	if(get_tag_attr("SOUND", "se", "other4", value, 256)) { _SE_OTHER_4 = atoi(value); }
	if(get_tag_attr("SOUND", "se", "other5", value, 256)) { _SE_OTHER_5 = atoi(value); }

	set_wnd_var_int("SE_OK", 1);
	if(get_tag_attr("SOUND", "se", "bd", bd, 256) && get_tag_attr("SOUND", "se", "hd", hd, 256))
	{
		soundSeLoadStart(bd, hd);
		if(wait_se_load() > 0) {
			printf("SEInit OK.");
			return 0;
		}
	}

	printf("SEInit Failed.\n");
	return -1;
}

/* @line 131 */
stock play_se(se, volume)
{
	if(se >= 0) {
		soundSePlay(se, volume); // of the page
		printf("PlaySound(Original,no=%d,vel=%d) OK.\n", se, volume);
	} else if(se >= -SYSTEM_SE_MAX) {
		sndSePlay(g_system_se[-1 - se]); // of the system
		printf("PlaySound(Include,no=%d) OK.\n", se);
	} else {
		printf("PlaySound(no=%d,vel=%d) Failed.\n", se, volume);
	}
}
