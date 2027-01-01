// A shooting star that crosses the screen

#if defined _shooting_star_included
	#endinput
#endif
#define _shooting_star_included

public bStarActive;
new g_star_fading;
new Float:g_star_dir[3]; // not read
public texShootingStar;

// Hidden until it is started
/* @line 30 aboutpsn:27 support:27 whatsnew:27 */
stock create_shooting_star(texture)
{
	new plane = CreatePlane(Scene(0));


	SetTexture(plane, texture, 0);
	SetLocalScale(plane, 16.0, 16.0, 16.0);
	SetOptionI(plane, TAG("ZSRT"), ZSORT_OVERLAY);
	SetOptionI(plane, TAG("ALPH"), BLEND_ADD);

	Hide(plane);
	AttachScript(plane, "ShootingStarMain");
	SetPubVar(plane, "texShootingStar", texture);
	SendMessage(plane, TAG("STRT"), 0, 0, 0, 0);
	return plane;
}

/* @line 53 aboutpsn:43 support:43 whatsnew:43 */
stock start_shooting_star(star)
{
	SendMessage(star, TAG("ACTV"), 0, 0, 0, 0);
}

// The script of the star
/* @line 64 aboutpsn:47 support:47 whatsnew:47 */
public ShootingStarMain()
{
	new msg, a, b;
	new text[256]; // not used

	wait_message(TAG("STRT"), a);


	for(;;)
	{

		while(RecvMessage(msg, a, b))
		{
			if(msg == TAG("ACTV")) { // a new one
				launch_shooting_star();
			} else if(msg == TAG("FOUT")) { // never sent
				AnimColor(Self(), 1.0, 1.0, 1.0, 0.0, 1000.0, 0.0, ANIM_FUNC_LINEAR); }
		}
		update_shooting_star();
		sleep;
	}
}

// Until the star arrives, with its tail
/* @line 93 aboutpsn:70 support:70 whatsnew:70 */
stock update_shooting_star()
{
	if(bStarActive)
	{
		while(ANIM_DONE != AnimGetState(Self(), ANIM_MOVE))
		{
			if(ANIM_DONE == AnimGetState(Self(), ANIM_COLOR) && !g_star_fading) // it appeared: now it goes out
			{
				AnimColor(Self(), 1.0, 1.0, 1.0, 0.0, 1000.0, 0.0, ANIM_FUNC_LINEAR);
				g_star_fading = 1;
			}
			create_star_tail();

			sleep;
		}
		bStarActive = 0;
	}
}

// From a random place, in a random direction
/* @line 118 aboutpsn:89 support:89 whatsnew:89 */
stock launch_shooting_star()
{
	if(bStarActive)
	{

		return;
	}

	bStarActive = 1;


	new Float:start[3];
	start[0] = random(500) - 250.0;
	start[1] = random(500) - 200.0;
	start[2] = random(100) - 300.0; // far from the camera
	SetPos(Self(), start[0], start[1], start[2], Scene(0));



	new Float:rot[3];

	rot[0] = g_pi / 360.0 * random(180);


	rot[1] = g_pi * 2 / 360 * random(360);
	rot[2] = g_pi * 2 / 360 * random(360);

	new Float:end[3];
	new node = CreateNull(Scene(0));
	SetPos(node, 0.0, 0.0, 0.0, Self());
	SetRot(node, rot[0], rot[1], rot[2], 0, 0);
	SetPos(node, 0.0, 0.0, 400.0, node); // where it ends
	GetPos(node, end[0], end[1], end[2], 0);
	Destroy(node);



	g_star_dir[0] = start[0] - end[0];
	g_star_dir[1] = start[1] - end[1];
	g_star_dir[2] = start[2] - end[2];
	// Not read
	Normalize(g_star_dir[0], g_star_dir[1], g_star_dir[2]);

	Show(Self());

	SetColor(Self(), 1.0, 1.0, 1.0, 0.0);
	AnimColor(Self(), 1.0, 1.0, 1.0, 1.0, 400.0, 0.0, ANIM_FUNC_LINEAR);
	AnimMoveLine(Self(), end[0], end[1], end[2], 1600.0, 0.0, ANIM_FUNC_LINEAR);
	g_star_fading = 0;
}

// A light that stays where the star was
/* @line 175 aboutpsn:140 support:140 whatsnew:140 */
stock create_star_tail()
{
	new plane = CreatePlane(Scene(0));

	SetTexture(plane, texShootingStar, 0);
	SetLocalScale(plane, 14.0, 14.0, 14.0);
	SetOptionI(plane, TAG("ZSRT"), ZSORT_OVERLAY);
	SetOptionI(plane, TAG("ALPH"), BLEND_ADD);

	new Float:color[4];
	GetColor(Self(), color[0], color[1], color[2], color[3]);
	SetColor(plane, color[0], color[1], color[2], color[3]);

	AnimColor(plane, color[0], color[1], color[2], 0.0, 1000.0, 0.0, ANIM_FUNC_LINEAR);
	SetPos(plane, 0.0, 0.0, 0.0, Self());
	TimerDie(plane, 60);
}
