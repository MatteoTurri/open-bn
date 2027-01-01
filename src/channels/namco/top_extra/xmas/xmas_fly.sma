// top_extra/xmas/xmas_fly.bnx: Small 2.1.0, sc -d1 -t0 -\ -C+ -P+ -;+ KIT=8
// Christmas: snow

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
	SetOptionF(bar, TAG("ZOFS"), 100.2);


	bar = CreatePlane(parent);
	SetPos(bar, 320.0, 418.0, 0.0, 0);
	SetColor(bar, 0.0, 0.0, 0.0, 1.0);
	SetLocalScale(bar, 640.0, 60.0, 1.0);
	SetOptionF(bar, TAG("ZOFS"), 100.2);
}

/* @line 37 */
public main()
{
	const FLAKE_MAX = 12;
	const Float:TOP = 0.0;

	new flakes;
	new Float:start[3];
	new Float:pos[FLAKE_MAX * 3];
	new Float:axes[FLAKE_MAX * 6];
	new Float:colors[FLAKE_MAX * 4];
	new Float:speed[FLAKE_MAX * 3];
	new used[FLAKE_MAX];
	new left[FLAKE_MAX];
	new life[FLAKE_MAX];

	new Float:angle;

	create_bars(Self());

	// The image
	if(0 == GetArg("src", g_url, 256)) { Abort(Self()); }

	do {
		imgDecStart(g_url, 0, 0, -1, 100, 0);
		sleep;
	} while(IMG_DONE != wait_image_decode());


	start[0] = 0.0;
	start[1] = 0.0;
	start[2] = 0.0;


	for(new i; i < FLAKE_MAX; i++) {
		pos[i * 3 + 0] = start[0];
		pos[i * 3 + 1] = start[1];
		pos[i * 3 + 2] = start[2];
		// The two sides of each one
		axes[i * 6 + 0] = float(imgTexWidth());
		axes[i * 6 + 1] = 0.0;
		axes[i * 6 + 2] = 0.0;
		axes[i * 6 + 3] = 0.0;
		axes[i * 6 + 4] = float(imgTexHeight());
		axes[i * 6 + 5] = 0.0;

		colors[i * 4 + 0] = 1.0;
		colors[i * 4 + 1] = 1.0;
		colors[i * 4 + 2] = 1.0;
		colors[i * 4 + 3] = 0.5;

		used[i] = 0;
	}

	flakes = CreateParticle(Self());
	SetTexture(flakes, imgTexID(), 0, -1);
	SetColor(flakes, 0.75, 0.75, 0.75, 0.0);
	SetPos(flakes, 0.0, TOP, 0.0, 0);
	SetOptionF(flakes, TAG("ZOFS"), 1.0);
	SetOptionI(flakes, TAG("ALPH"), BLEND_ADD);
	SetOptionI(flakes, TAG("PNUM"), FLAKE_MAX);
	SetOptionP(flakes, TAG("PPOS"), pos, FLAKE_MAX * 3);
	SetOptionP(flakes, TAG("PAXS"), axes, FLAKE_MAX * 6);
	SetOptionP(flakes, TAG("PCOL"), colors, FLAKE_MAX * 4);

	AnimColor(flakes, 0.75, 0.75, 0.75, 1.0, 1000.0, 0.0, ANIM_FUNC_ANGULER);


	for(;;)
	{
		angle = 0.5 + angle; // they turn together
		axes[0] = cos(angle * g_pi / 180.0) * float(imgTexWidth());
		axes[1] = sin(angle * g_pi / 180.0) * float(imgTexHeight());
		axes[2] = 0.0;
		axes[3] = cos((90.0 + angle) * g_pi / 180.0) * float(imgTexWidth());
		axes[4] = sin((90.0 + angle) * g_pi / 180.0) * float(imgTexHeight());
		axes[5] = 0.0;

		for(new i; i < FLAKE_MAX; i++) {
			if(0 == used[i]) { // starts again, for a time of its own
				new Float:drift = random(3600) / 10.0;

				pos[i * 3 + 0] = float(random(640));
				pos[i * 3 + 1] = start[1];
				pos[i * 3 + 2] = float(random(50) - 50);
				speed[i * 3 + 2] = 0.5 * sin(drift * g_pi / 180.0);
				used[i] = 1;
				life[i] = random(1000) + 30;
				left[i] = life[i];
			}
			else {
				pos[i * 3 + 0] += sin(1.0 * left[i] * g_pi / 180.0); // swaying
				pos[i * 3 + 1] += cos(1.0 * left[i] * g_pi / 180.0) - 0.8;
				pos[i * 3 + 2] += speed[i * 3 + 2];
				colors[i * 4 + 3] = float(left[i]) / life[i]; // and fading
				left[i]--;
				if(0 == left[i]) { used[i] = 0; }

			}
			axes[i * 6 + 0] = axes[0]; // the first one has the angle of all
			axes[i * 6 + 1] = axes[1];
			axes[i * 6 + 2] = axes[2];
			axes[i * 6 + 3] = axes[3];
			axes[i * 6 + 4] = axes[4];
			axes[i * 6 + 5] = axes[5];
		}
		SetOptionP(flakes, TAG("PPOS"), pos, FLAKE_MAX * 3);
		SetOptionP(flakes, TAG("PCOL"), colors, FLAKE_MAX * 4);
		SetOptionP(flakes, TAG("PAXS"), axes, FLAKE_MAX * 6);

		sleep;
	}

	Destroy(flakes); // never reached
	Abort(Self());
}
