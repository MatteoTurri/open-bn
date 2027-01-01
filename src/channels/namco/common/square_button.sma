// common/square_button.bnx: Small 1.8.4, sc -d1 -t0 -\ -C+ -P+ -;+ KIT=6
// A square button, lit when it has the focus. Messages, never sent: "FOCS", "FADE", "EXFD"

#include <bn>
#include "focus.inc"

public manager; // only checked
public focus; // moved onto the button
public active; // it has the focus
public checked; // not used
public Float:meta_alpha = 1.0; // of the button
public img_id_on;
public img_id_off;
new g_button;
new Float:g_x; // always 0
new Float:g_size = 20.0;

/* @line 25 */
main()
{
	assert manager;

	// Unless the page gives others
	if(0 == img_id_on) { img_id_on = imgGetResource(RES_CHECK1); }
	if(0 == img_id_off) { img_id_off = imgGetResource(RES_CHECK0); }



	g_button = CreatePlane(Self());
	SetPos(g_button, g_x, 0.0, 0.0, 0);
	SetScale(g_button, g_size, g_size, 1.0);
	SetColor(g_button, 1.0, 1.0, 1.0, 0.0);
	SetOptionI(g_button, TAG("ALPH"), BLEND_ADD);


	SetTexture(g_button, img_id_off, 0);


	fade_button(100.0, 0.0);
	wait_ms(100);

	for(;;)
	{
		new msg, a, b, Float:c, Float:d;
		while(RecvMessage(msg, a, b, c, d))
		{
			if(msg == TAG("FOCS"))
			{
				take_focus(a);
			}
			else if(msg == TAG("FADE"))
			{
				meta_alpha = a;
				fade_button(b, 0.0);
			} else if(msg == TAG("EXFD")) {
				fade_button_from(a, b, c, d);
			} else {
				leave_focus();
			}
		}

		sleep;
	}

	return;
}

/* @line 74 */
fade_button(Float:duration, Float:delay)
{
	AnimColor(g_button, 1.0, 1.0, 1.0, meta_alpha, duration, delay, ANIM_FUNC_LINEAR);
}

/* @line 78 */
fade_button_from(Float:from, Float:to, Float:duration, Float:delay)
{
	SetColor(g_button, 1.0, 1.0, 1.0, from);
	AnimColor(g_button, 1.0, 1.0, 1.0, to, duration, delay, ANIM_FUNC_LINEAR);
	meta_alpha = to;
}

/* @line 85 */
take_focus(side)
{
	active = 1;

	if(side == TAG("FOUT"))
	{
		leave_focus();
		return;
	}
	if(side == TAG("LEFT")) // where it comes from makes no difference
	{
	}

	if(side == TAG("RIGT"))
	{
	}

	if(side == TAG("UP"))
	{
	}

	if(side == TAG("DOWN"))
	{
	}

	if(side == TAG("FRST"))
	{
	}

	SetTexture(g_button, img_id_on, 0);

	set_focus(focus, g_button, 0, 0.5, 40.0, 40.0, 1);
	fade_button(100.0, 300.0);
}

/* @line 120 */
leave_focus()
{
	active = 0;
	fade_button(100.0, 40.0);
	SetTexture(g_button, img_id_off, 0);
}
