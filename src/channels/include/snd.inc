/*
 * The music and the sound effects.
 */

// Sounds of the system (sndSePlay)
const SE_ICON_MOVE = 0;      // top menu
const SE_CURSOR = 5;
const SE_OPEN = 6;           // option menu, text field
const SE_DECIDE = 7;         // circle
const SE_CANCEL = 8;         // cross
const SE_PAGE = 9;           // to another page
const SE_WINDOW_OPEN = 15;   // message box, menu
const SE_WINDOW_CLOSE = 16;
const SE_DIALOG_OPEN = 17;
const SE_SCROLL = 20;        // a line or a page
const SE_ZOOM_OUT = 22;
const SE_ZOOM_IN = 23;
const SE_KEYBOARD_OPEN = 30;
const SE_MAIL_ARRIVED = 40;

// soundGetInfo: the path of a file, or the state in one cell
const SNDINFO_BGM_BD = 0;
const SNDINFO_BGM_HD = 1;
const SNDINFO_BGM_SQ = 2;
const SNDINFO_SE_BD = 3;
const SNDINFO_SE_HD = 4;
const SNDINFO_BGM_STATE = 5; // 0: not playing

native sndSePlay(se);
// The music of the system
native sndBgmPlay(bgm);
native sndBgmStop(bgm);
native soundBgmLoadStart(const bd[], const hd[], const sq[]);
native soundBgmLoadSync();
native soundBgmPlay();
native soundBgmSeek(position);
native soundBgmStop();
native soundSeLoadStart(const bd[], const hd[]);
native soundSeLoadSync();
native soundSePlay(se, volume);
native soundGetInfo(what, value[], maxlength);

// Waits for the music
/* @line 4:20 6:21 8:22 */
stock wait_bgm_load()
{
	for(;;) {
		new status = soundBgmLoadSync();
		if(0 != status) { return status; }
		sleep;
	}
	return 0;
}

// Waits for the effects
/* @line 5:33 6:34 8:35 */
stock wait_se_load()
{
	for(;;) {
		new status = soundSeLoadSync();
		if(0 != status) { return status; }
		sleep;
	}
	return 0;
}
