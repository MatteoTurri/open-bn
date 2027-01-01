// top_extra/jun/jun_fly.bnx: Small 2.1.0, sc -d1 -t0 -\ -C+ -P+ -;+ KIT=8
// June: rain

#include <bn>

new g_url[256];

// Black, above and below the page
/* @line 15 */
create_bars(parent)
{
	new bar;


	bar = CreatePlane(parent);
	SetPos(bar, 320.0, 30.0, 0.0, 0);
	SetColor(bar, 0.0, 0.0, 0.0, 1.0);
	SetLocalScale(bar, 640.0, 60.0, 1.0);
	SetOptionI(bar, TAG("ZSRT"), ZSORT_OVERLAY);


	bar = CreatePlane(parent);
	SetPos(bar, 320.0, 418.0, 0.0, 0);
	SetColor(bar, 0.0, 0.0, 0.0, 1.0);
	SetLocalScale(bar, 640.0, 60.0, 1.0);
	SetOptionI(bar, TAG("ZSRT"), ZSORT_OVERLAY);
}

/* @line 37 */
public main()
{
	const DROP_MAX = 15;
	const Float:DROP_BOTTOM = -430.0;
	const Float:DROP_SPEED = 1.0;

	new rain;
	new Float:drops[DROP_MAX][3];
	new Float:size;

	create_bars(Self());

	// The image
	if(0 == GetArg("src", g_url, 256)) { Abort(Self()); }
	do {
		imgDecStart(g_url, 0, 0, -1, 100, 0);
		sleep;
	} while(IMG_DONE != wait_image_decode());

	rain = CreateParticle(Self());
	SetTexture(rain, imgTexID(), 0, -1);
	SetColor(rain, 0.75, 0.75, 0.75, 0.6);
	SetPos(rain, 0.0, 0.0, 0.0, 0);
	SetOptionF(rain, TAG("ZOFS"), 9.9);
	SetOptionI(rain, TAG("PNUM"), DROP_MAX);

	for(new i; i < DROP_MAX; i++) {
		drops[i][1] = DROP_BOTTOM;
	}


	for(;;)
	{
		for(new i; i < DROP_MAX; i++) {
			if(drops[i][1] <= DROP_BOTTOM) { // again from above, with another size
				drops[i][0] = float(random(320) + 320);
				drops[i][1] = -float(random(300) - 300);
				size = 0.01 * float(random(50) + 50);
				SetOptionI(rain, TAG("PIDX"), i);
				SetOptionF(rain, TAG("PAXS"), float(imgTexWidth()) * size, 0, 0, 0, float(imgTexHeight()) * size, 0);
			} else {
				drops[i][1] -= DROP_SPEED;
			}
			SetOptionI(rain, TAG("PIDX"), i);
			SetOptionP(rain, TAG("PPOS"), drops[i], 3);
		}

		sleep;
	}

	Destroy(rain); // never reached
	Abort(Self());
}
