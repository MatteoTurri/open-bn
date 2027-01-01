// The buttons, as numbers

#if defined _pad_included
	#endinput
#endif
#define _pad_included

// What get_key gives
const KEY_UP = 1001;
const KEY_DOWN = 1002;
const KEY_LEFT = 1003;
const KEY_RIGHT = 1004;
const KEY_TRIANGLE = 1005;
const KEY_CROSS = 1006;
const KEY_SQUARE = 1007;
const KEY_CIRCLE = 1008;
const KEY_L1 = 1009;
const KEY_L2 = 1010;
const KEY_R1 = 1011;
const KEY_R2 = 1012;
const KEY_START = 1013;
const KEY_SELECT = 1014;

// The first button that is pressed, again and again while it is held; -1 for none
/* @line 26 */
stock get_key()
{
	new repeated;
	PadState(_, _, _, repeated);


	if(repeated & PAD_UP)
		return KEY_UP;
	if(repeated & PAD_DOWN)
		return KEY_DOWN;
	if(repeated & PAD_LEFT)
		return KEY_LEFT;
	if(repeated & PAD_RIGHT)
		return KEY_RIGHT;
	if(repeated & PAD_TRIANGLE)
		return KEY_TRIANGLE;
	if(repeated & PAD_CROSS)
		return KEY_CROSS;
	if(repeated & PAD_SQUARE)
		return KEY_SQUARE;
	if(repeated & PAD_CIRCLE)
		return KEY_CIRCLE;
	if(repeated & PAD_L1)
		return KEY_L1;
	if(repeated & PAD_L2)
		return KEY_L2;
	if(repeated & PAD_R1)
		return KEY_R1;
	if(repeated & PAD_R2)
		return KEY_R2;
	if(repeated & PAD_START)
		return KEY_START;
	if(repeated & PAD_SELECT)
		return KEY_SELECT;

	return -1;
}
