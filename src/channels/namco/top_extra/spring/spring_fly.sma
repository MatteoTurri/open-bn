// top_extra/spring/spring_fly.bnx: Small 2.1.0, sc -d1 -t0 -\ -C+ -P+ -;+ KIT=8
// Spring: petals that fall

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
	const PETAL_MAX = 14;
	const Float:PETAL_BOTTOM = -460.0;

	new petals;
	new Float:pos[PETAL_MAX * 3];
	new Float:axes[PETAL_MAX * 6];
	new Float:spin[PETAL_MAX];
	new Float:angle[PETAL_MAX];
	new used[PETAL_MAX];
	new age[PETAL_MAX];

	create_bars(Self());

	// The image
	if(0 == GetArg("src", g_url, 256)) { Abort(Self()); }

	do {
		imgDecStart(g_url, 0, 0, -1, 100, 0);
		sleep;
	} while(IMG_DONE != wait_image_decode());

	for(new i; i < PETAL_MAX; i++) {
		used[i] = 0;
	}

	petals = CreateParticle(Self());
	SetTexture(petals, imgTexID(), 0, -1);
	SetColor(petals, 0.75, 0.75, 0.75, 1.0);
	SetPos(petals, 0.0, 0.0, 0.0, 0);
	SetOptionF(petals, TAG("ZOFS"), 1.0);
	SetOptionI(petals, TAG("PNUM"), PETAL_MAX);
	SetOptionP(petals, TAG("PPOS"), pos, PETAL_MAX * 3);
	SetOptionP(petals, TAG("PAXS"), axes, PETAL_MAX * 6);

	AnimColor(petals, 0.75, 0.75, 0.75, 1.0, 1000.0, 0.0, ANIM_FUNC_ANGULER);


	for(;;)
	{
		for(new i; i < PETAL_MAX; i++)
		{
		}
		for(new i; i < PETAL_MAX; i++) {
			if(0 == used[i]) { // again from above
				pos[i * 3 + 0] = float(random(640));
				pos[i * 3 + 1] = float(random(30));
				pos[i * 3 + 2] = float(random(50) - 50);
				used[i] = 1;
				age[i] = random(1000) + 10;

				axes[i * 6 + 0] = float(imgTexWidth());
				axes[i * 6 + 1] = 0.0;
				axes[i * 6 + 2] = 0.0;
				axes[i * 6 + 3] = 0.0;
				axes[i * 6 + 4] = float(imgTexHeight());
				axes[i * 6 + 5] = 0.0;

				angle[i] = 0.0;
				spin[i] = float(random(5) + 1);
			} else {
				pos[i * 3 + 0] += sin(1.0 * age[i] * g_pi / 180.0); // down, swaying and turning
				pos[i * 3 + 1] += cos(1.0 * age[i] * g_pi / 180.0) - 0.8;

				angle[i] += spin[i];
				axes[i * 6 + 0] = cos(angle[i] * g_pi / 180.0) * float(imgTexWidth());
				axes[i * 6 + 1] = sin(angle[i] * g_pi / 180.0) * float(imgTexHeight());
				axes[i * 6 + 2] = 0.0;
				axes[i * 6 + 3] = cos((90.0 + angle[i]) * g_pi / 180.0) * float(imgTexWidth());
				axes[i * 6 + 4] = sin((90.0 + angle[i]) * g_pi / 180.0) * float(imgTexHeight());
				axes[i * 6 + 5] = 0.0;

				age[i]--;
				if(pos[i * 3 + 1] <= PETAL_BOTTOM) {
					used[i] = 0;
				}
			}
		}
		SetOptionP(petals, TAG("PPOS"), pos, PETAL_MAX * 3);
		SetOptionP(petals, TAG("PAXS"), axes, PETAL_MAX * 6);

		sleep;
	}

	Destroy(petals); // never reached
	Abort(Self());
}
