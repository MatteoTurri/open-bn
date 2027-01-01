// The music and the sounds of the channel

#if defined _bgm_included
	#endinput
#endif
#define _bgm_included

/* @line 24 */
stock load_se(bd[], hd[])
{
	xmlMakeFullPath(bd, 256);
	xmlMakeFullPath(hd, 256);

	soundSeLoadStart(bd, hd);

	if(wait_se_load() <= 0) {
		return 0; }
	return 1;
}

// On its own: the page does not wait
/* @line 45 */
stock play_bgm(bd[], hd[], sq[])
{
	xmlMakeFullPath(bd, 256);
	xmlMakeFullPath(hd, 256);
	xmlMakeFullPath(sq, 256);
	new args[1000];
	sprintf(args, "bd=%s;hd=%s;sq=%s", bd, hd, sq);
	new node = CreateNull(Scene(0));
	AttachScript(node, "PlayBgmMain", _, args);
	return 1;
}

// The script that loads the music and starts it
/* @line 63 */
public PlayBgmMain()
{
	new bd[256];
	new hd[256];
	new sq[256];

	GetArg("bd", bd, 256);
	GetArg("hd", hd, 256);
	GetArg("sq", sq, 256);

	soundBgmLoadStart(bd, hd, sq);
	new status = wait_bgm_load();
	if(status <= 0)
	{
		printf("** BGM Load error (%d).\n", status);
		return -1;
	}
	soundBgmSeek(0);
	soundBgmPlay();
	Destroy(Self());
	return 0;
}

// Is this the music that is playing? One equal file is enough
/* @line 94 */
public CheckBGM(bd[], hd[], sq[])
{
	new value[256];
	new same;

	soundGetInfo(SNDINFO_BGM_STATE, value, 256);
	// There is a music
	if(0 != value[0])
	{

		soundGetInfo(SNDINFO_BGM_BD, value, 256);
		if(0 == strcmp(value, bd))
		{
			same = 1;
		}
		else
		{
			soundGetInfo(SNDINFO_BGM_HD, value, 256);
			if(0 == strcmp(value, hd))
			{
				same = 1;
			}
			else
			{
				soundGetInfo(SNDINFO_BGM_SQ, value, 256);
				if(0 == strcmp(value, sq))
				{
					same = 1;
				}
			}
		}
	}


	return same;
}
