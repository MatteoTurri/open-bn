// The frame of the channel: the script front, which answers when each step is done

#if defined _front_included
	#endinput
#endif
#define _front_included

#include <bn>

/* @line 11 */
stock create_front(script[])
{
	new front = CreateNull(Disp2D(0));
	AttachScript(front, _, script);

	SendMessage(front, TAG("LOAD"), TAG("STRT"), Self(), 0, 0);

	return front;
}

#if KIT >= 7
stock destroy_front(front)
{
	SendMessage(front, TAG("KILL"), 0, 0, 0, 0);
}

#endif
// The images appear in fade_time, after wait_time; cover_time is not read
/* @line 31 */
stock fade_in_front(front, Float:cover_time, Float:wait_time, Float:fade_time)
{
	SendMessage(front, TAG("FDIN"), TAG("STRT"), cover_time, Self(), 0);
	SendMessage(front, TAG("FDIN"), TAG("TAME"), wait_time, 0, 0);
	SendMessage(front, TAG("FDIN"), TAG("OPEN"), fade_time, 0, 0);
}

/* @line 39 */
stock wait_front_load()
{
	new answer;


	do {
		wait_message(TAG("LOAD"), answer);
	} while(answer != TAG("FIN"));
}

/* @line 52 */
#if KIT < 7
stock wait_front_fade_in(front)
#endif
#if KIT >= 7
stock wait_front_fade_in()
#endif
{
	new answer;

	do {
		wait_message(TAG("FDIN"), answer);
	} while(answer != TAG("FIN"));
}

/* @line 62 */
stock fade_out_front(front)
{
	SendMessage(front, TAG("FDOT"), TAG("STRT"), Self(), 0, 0);
}
