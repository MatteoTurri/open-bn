// The buttons

#if defined _pad_included
	#endinput
#endif
#define _pad_included

stock g_pad_held;
stock g_pad_pressed;
stock g_pad_released;
stock g_pad_repeated;

// Buttons just pressed
/* @line 33 */
stock read_pad()
{
	PadState(g_pad_held, g_pad_pressed, g_pad_released, g_pad_repeated);

	return g_pad_pressed;
}
