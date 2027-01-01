// The bands behind the pages: the script konamibg

#if defined _konami_bg_included
	#endinput
#endif
#define _konami_bg_included

#if KIT < 7
// zoffs is not read
/* @line 29 */
stock create_bg(script[], Float:zoffs)
#endif
#if KIT >= 7
stock create_bg(script[])
#endif
{
	new obj = CreateNull(Disp2D(0));
	AttachScript(obj, _, script);



	return obj;
}
#if KIT >= 7

// The script does not read the time
stock destroy_bg(bg, Float:time)
{
	SendMessage(bg, TAG("KILL"), time, 0, 0, 0);
	return bg;
}
#endif
