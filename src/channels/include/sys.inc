/*
 * The buttons of the pads, the parameters of the system and the time, in frames and milliseconds.
 */

// Buttons of PadState
const PAD_SELECT = 0x0001;
const PAD_L3 = 0x0002;
const PAD_R3 = 0x0004;
const PAD_START = 0x0008;
const PAD_UP = 0x0010;
const PAD_RIGHT = 0x0020;
const PAD_DOWN = 0x0040;
const PAD_LEFT = 0x0080;
const PAD_L2 = 0x0100;
const PAD_R2 = 0x0200;
const PAD_L1 = 0x0400;
const PAD_R1 = 0x0800;
const PAD_TRIANGLE = 0x1000;
const PAD_CIRCLE = 0x2000;
const PAD_CROSS = 0x4000;
const PAD_SQUARE = 0x8000;

// System parameters; the last is closed to the network
const SYS_SCREEN_WIDTH = 0;  // read only
const SYS_SCREEN_HEIGHT = 1; // read only
const SYS_PADHELP = 500;     // PADHELP_*
const SYS_FG_ALPHA = 503;
const SYS_FGBAR_ALPHA = 504;
const SYS_ENABLE_NAVIMENU = 602;
const SYS_ALERT_ILLEGAL_DISC = 603;

// Buttons of the pad help
const PADHELP_CIRCLE = 1;
const PADHELP_CROSS = 2;
const PADHELP_TRIANGLE = 4;
const PADHELP_SQUARE = 8;
const PADHELP_L1 = 16;
const PADHELP_R1 = 32;

// Text of the help of a button, and its default, closed to the network
const SYS_STR_PADHELP_RR = 500;
const SYS_STR_PADHELP_RD = 501;
const SYS_STR_PADHELP_RU = 502;
const SYS_STR_PADHELP_RL = 503;
const SYS_STR_PADHELP_DEF_RL = 600;
const SYS_STR_PADHELP_DEF_RD = 601;
const SYS_STR_PADHELP_DEF_RR = 602;
const SYS_STR_PADHELP_DEF_RU = 603;

#if KIT < 8
// Buttons of the active pad
native PadState(&held=0, &pressed=0, &released=0, &repeated=0);
#else
// port: 0, 1 or -1 for the active one
native PadState(&held=0, &pressed=0, &released=0, &repeated=0, port = -1);
#endif

#if KIT < 8
// Sticks from -100 to 100, pressure of 12 buttons from 0 to 256
native PadAnalog(&left_y=0, &left_x=0, &right_y=0, &right_x=0, &press_right=0, &press_left=0, &press_up=0,
		&press_down=0, &press_circle=0, &press_square=0, &press_triangle=0, &press_cross=0, &press_l1=0,
		&press_l2=0, &press_r1=0, &press_r2=0);
#else
// port: 0, 1 or -1 for both
native PadAnalog(&left_y=0, &left_x=0, &right_y=0, &right_x=0, &press_right=0, &press_left=0, &press_up=0,
		&press_down=0, &press_circle=0, &press_square=0, &press_triangle=0, &press_cross=0, &press_l1=0,
		&press_l2=0, &press_r1=0, &press_r2=0, port);
#endif

native GetSystemParam(id);
native SetSystemParam(id, value);
native GetSystemParamStr(id, value[], maxlength);
native SetSystemParamStr(id, const value[]);

native FrameRate();
native Float:FrameRateF();
// Destroys obj after some frames
native TimerDie(obj, frames);

// Milliseconds to frames
/* @line 6:104 8:105 9:246 */
stock ms_to_frames(ms)
{
	return ms * FrameRate() / 1000;
}

/* @line 5:205 6:108 8:109 9:250 */
stock abs(value)
{
	return value > 0 ? value : -value;
}

/* @line 1:184 3:210 5:211 6a:216 6:114 8:115 9:256 */
stock wait_ms(ms)
{
	new frames = ms * FrameRate() / 1000;
	for(new i; i < frames; i++) { sleep; }
}

// Sleeps forever
/* @line 6a:222 6:120 8:121 9:262 */
stock wait_forever()
{
	for(;;) { sleep; }
}
