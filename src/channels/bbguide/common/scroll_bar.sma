// common/scroll_bar.bnx: Small 2.1.0, sc -d1 -t0 -\ -C+ -P+ -;+ KIT=9
// The scroll bar of a text

#include <bn>

public manager; // only checked
public focus; // not read
public Float:meta_alpha = 1.0; // of the whole bar
new g_back; // the light behind it
new g_track;
new g_thumb; // the part that is seen
public Float:height = 300.0;
public Float:top; // from 0.0 to 1.0
public Float:length = 1.0; // the same

/* @line 24 */
public main()
{
	assert manager;




	// The light behind the bar
	g_back = CreatePlane(Self());
	SetPos(g_back, 22.0, 0.0, 0.0, 0);
	SetScale(g_back, 48.0, height, 1.0);
	SetColor(g_back, 1.0, 1.0, 1.0, 0.0);
	SetTexture(g_back, imgGetResource(RES_SCRBAR1), 0, -1);
	SetOptionI(g_back, TAG("ALPH"), BLEND_ADD);
	SetOptionF(g_back, TAG("ZOFS"), -2.0);



	// The bar
	g_track = CreatePlane3x3(Self());
	SetPos(g_track, 2.0, 0.0, 0.0, 0);
	SetScale(g_track, 5.0, height, 1.0);
	SetColor(g_track, 1.0, 1.0, 1.0, 0.0);
	SetTexture(g_track, imgGetResource(RES_SCRBAR2), 0, -1);
	SetOptionI(g_track, TAG("ALPH"), BLEND_ADD);
	SetOptionF(g_track, TAG("ZOFS"), -1.0);
	{
		new Float:track_tex_margins[4] = {0.5, 0.5, 0.5, 0.5};
		SetOptionP(g_track, TAG("MGNT"), track_tex_margins, 4);


		new Float:track_margins[4] = {0.5, 0.5, 0.5, 0.5};
		SetOptionP(g_track, TAG("MGN"), track_margins, 4);
	}


	// The part that is seen
	g_thumb = CreatePlane3x3(Self());
	SetColor(g_thumb, 1.0, 1.0, 1.0, 0.0);
	SetTexture(g_thumb, imgGetResource(RES_SCRBAR3), 0, -1);
	SetOptionI(g_thumb, TAG("ALPH"), BLEND_ADD);
	SetOptionF(g_thumb, TAG("ZOFS"), 0.0);
	{
		new Float:thumb_tex_margins[4] = {0.5, 0.5, 0.5, 0.5};
		SetOptionP(g_thumb, TAG("MGNT"), thumb_tex_margins, 4);

		new Float:thumb_margins[4] = {0.5, 0.5, 0.5, 0.5};
		SetOptionP(g_thumb, TAG("MGN"), thumb_margins, 4);
	}



	fade(100.0, 0.0);



	SetScale(g_thumb, 5.0, height * length, 1.0);
	SetPos(g_thumb, 0.0, -0.5 * height + height * (top + length / 2.0), 0.0, 0);


	new Float:shown_height = height;

	for(;;)
	{
		new msg, Float:alpha, Float:duration;
		while(RecvMessage(msg, alpha, duration))
		{
			if(msg == TAG("FADE")) // the alpha and the time
			{
				meta_alpha = alpha;
				fade(duration, 0.0);
			}
		}
		// Where the text is now
		AnimScale(g_thumb, 5.0, height * length, 1.0, 100.0, 0.0, ANIM_FUNC_LINEAR);
		AnimMoveLine(g_thumb, 0.0, -0.5 * height + height * (top + length / 2.0), 0.0, 100.0, 0.0, ANIM_FUNC_LINEAR);
		if(_:shown_height != height) { // redundant as written: bits of a Float as a number
			AnimScale(g_back, 48.0, height, 1.0, 100.0, 0.0, ANIM_FUNC_LINEAR);
			AnimScale(g_track, 5.0, height, 1.0, 100.0, 0.0, ANIM_FUNC_LINEAR);
			shown_height = height;
		}
		{


			new Float:thumb_scale[3]; // its ends keep their shape
			GetScale(g_thumb, thumb_scale[0], thumb_scale[1], thumb_scale[2]);

			new Float:margins[4];

			margins[2] = margins[3] = 0.5 * 20.0 / thumb_scale[1];
			margins[0] = margins[1] = 0.5;

			SetOptionP(g_thumb, TAG("MGN"), margins, 4);
		}

		sleep;
		// All of the text is seen
		if(length > 1.0) { length = 1.0; }

	}
	return;
}

/* @line 127 */
fade(Float:duration, Float:delay)
{
	AnimColor(g_back, 1.0, 1.0, 1.0, meta_alpha, duration, delay, ANIM_FUNC_LINEAR);
	AnimColor(g_track, 1.0, 1.0, 1.0, meta_alpha, duration, delay, ANIM_FUNC_LINEAR);
	AnimColor(g_thumb, 1.0, 1.0, 1.0, meta_alpha, duration, delay, ANIM_FUNC_LINEAR);
}
