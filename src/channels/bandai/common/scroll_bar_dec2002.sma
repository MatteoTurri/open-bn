// common/scroll_bar_dec2002.bnx: Small 1.8.4, sc -d1 -t0 -\ -C+ -P+ -;+ KIT=1
// The first version of scroll_bar

#include <bn>

public manager; // only checked
public focus; // not read
public Float:meta_alpha = 1.0; // of the whole bar
new g_back;
new g_track;
new g_thumb;
public Float:height = 300.0;
public Float:top; // of the thumb, in pixels
public Float:length = 1.0; // of the thumb, as a part of the height
public Float:bar_width = 5.0;
public Float:y_offset; // of the track, not of the thumb

/* @line 31 */
public main()
{
	assert manager;





	g_back = CreatePlane(Self());
	SetPos(g_back, 22.0, 0.0, 0.0, 0); // the light behind the bar
	SetScale(g_back, 48.0, height, 1.0);
	SetColor(g_back, 1.0, 1.0, 1.0, 0.0);
	SetTexture(g_back, imgGetResource(RES_SCRBAR1), 0);
	SetOptionI(g_back, TAG("ALPH"), BLEND_ADD);
	SetOptionF(g_back, TAG("ZOFS"), -2.0);



	// The whole length
	g_track = CreatePlane3x3(Self());
	SetScale(g_track, 10.0, height, 1.0);
	SetPos(g_track, 3.0, y_offset, 0.0, 0);
	SetColor(g_track, 1.0, 1.0, 1.0, 0.0);
	SetTexture(g_track, imgGetResource(RES_SCRBAR2), 0);
	SetOptionI(g_track, TAG("ALPH"), BLEND_ADD);
	SetOptionF(g_track, TAG("ZOFS"), -1.0);
	{
		new Float:track_tex_margins[4] = {0.5, 0.5, 0.5, 0.5};
		SetOptionP(g_track, TAG("MGNT"), track_tex_margins);

		new Float:track_margins[4] = {0.5, 0.5, 0.5, 0.5};
		SetOptionP(g_track, TAG("MGN"), track_margins);
	}


	// The part that is seen
	g_thumb = CreatePlane3x3(Self());
	SetColor(g_thumb, 1.0, 1.0, 1.0, 0.0);
	SetTexture(g_thumb, imgGetResource(RES_SCRBAR3), 0);
	SetOptionI(g_thumb, TAG("ALPH"), BLEND_ADD);
	SetOptionF(g_thumb, TAG("ZOFS"), 0.0);
	{
		new Float:thumb_tex_margins[4] = {0.5, 0.5, 0.5, 0.5};
		SetOptionP(g_thumb, TAG("MGNT"), thumb_tex_margins);

		new Float:thumb_margins[4] = {0.5, 0.5, 0.5, 0.5};
		SetOptionP(g_thumb, TAG("MGN"), thumb_margins);
	}



	fade(100.0, 0.0);


	SetPos(g_thumb, 0.0, top, 0.0, 0);

	SetScale(g_thumb, 10.0, height * length, 1.0);

	new Float:last_height = height; // the height can change

	for(;;)
	{
		new msg, Float:a, Float:b; // "FADE": brightness and time
		while(RecvMessage(msg, a, b))
		{
			if(msg == TAG("FADE"))
			{
				meta_alpha = a;
				fade(b, 0.0);
			}
		}

		AnimScale(g_thumb, bar_width, height * length, 1.0, 100.0, 0.0, ANIM_FUNC_LINEAR);
		SetPos(g_thumb, 0.0, top - 0.5 * height + height * length / 2.0, 0.0, 0); // top is counted from the upper end

		if(_:last_height != height) { // redundant as written: bits of a Float as a number
			AnimScale(g_back, 48.0, height, 1.0, 100.0, 0.0, ANIM_FUNC_LINEAR);
			AnimScale(g_track, 10.0, height, 1.0, 100.0, 0.0, ANIM_FUNC_LINEAR);
			last_height = height;
		}
		{

			new Float:size[3]; // the corners keep their shape
			GetScale(g_thumb, size[0], size[1], size[2]);

			new Float:margins[4];

			if(size[0] > size[1])
			{
				margins[0] = margins[1] = 0.5 * size[1] / size[0];
				margins[2] = margins[3] = 0.5;
			}
			else
			{
				margins[2] = margins[3] = 0.5 * size[0] / size[1];
				margins[0] = margins[1] = 0.5;
			}
			SetOptionP(g_thumb, TAG("MGN"), margins);
		}

		sleep;
		// The text is shorter than the page
		if(length > 1.0) { length = 1.0; }

	}
	return;
}

/* @line 139 */
fade(Float:duration, Float:delay)
{
	AnimColor(g_back, 1.0, 1.0, 1.0, meta_alpha, duration, delay, ANIM_FUNC_LINEAR);
	AnimColor(g_track, 1.0, 1.0, 1.0, meta_alpha, duration, delay, ANIM_FUNC_LINEAR);
	AnimColor(g_thumb, 1.0, 1.0, 1.0, meta_alpha, duration, delay, ANIM_FUNC_LINEAR);
}
