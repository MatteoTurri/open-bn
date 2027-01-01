// top_extra/valen/valen_fly.bnx: Small 2.1.0, sc -d1 -t0 -\ -C+ -P+ -;+ KIT=8
// Valentine's day: hearts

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
	const HEART_MAX = 10;
	const Float:HEART_PATH = 460.0; // from the bottom to the top

	new hearts;
	new Float:pos[HEART_MAX][3];
	new used[HEART_MAX];
	new age[HEART_MAX];

	create_bars(Self());

	// The image
	if(0 == GetArg("src", g_url, 256)) { Abort(Self()); }
	do {
		imgDecStart(g_url, 0, 0, -1, 100, 0);
		sleep;
	} while(IMG_DONE != wait_image_decode());

	hearts = CreateParticle(Self());
	SetTexture(hearts, imgTexID(), 0, -1);
	SetColor(hearts, 0.75, 0.75, 0.75, 0.5);
	SetPos(hearts, 0.0, HEART_PATH, 0.0, 0);
	SetOptionF(hearts, TAG("ZOFS"), 1.0);
	SetOptionI(hearts, TAG("PNUM"), HEART_MAX);

	for(new i; i < HEART_MAX; i++) {
		used[i] = 0;
		SetOptionI(hearts, TAG("PIDX"), i);
		SetOptionF(hearts, TAG("PAXS"), 0.75 * float(imgTexWidth()), 0, 0, 0, 0.75 * float(imgTexHeight()), 0);
	}


	for(;;)
	{
		for(new i; i < HEART_MAX; i++) {
			if(0 == used[i]) { // starts from the bottom
				pos[i][0] = float(random(640));
				pos[i][1] = 0.0;
				pos[i][2] = float(random(50) - 50);
				used[i] = 1;
				age[i] = random(1000) + 10;
			} else {
				pos[i][0] += sin(1.0 * age[i] * g_pi / 180.0); // up, swaying
				pos[i][1] += 1.0 + cos(1.0 * age[i] * g_pi / 180.0);
				age[i]--;
				if(pos[i][1] >= HEART_PATH) {
					used[i] = 0;
				}
			}
			SetOptionI(hearts, TAG("PIDX"), i);
			SetOptionP(hearts, TAG("PPOS"), pos[i], 3);
		}

		sleep;
	}

	Destroy(hearts); // never reached
	Abort(Self());
}
