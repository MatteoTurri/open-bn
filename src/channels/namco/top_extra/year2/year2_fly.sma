// top_extra/year2/year2_fly.bnx: Small 2.1.0, sc -d1 -t0 -\ -C+ -P+ -;+ KIT=8
// New year, the second one: flakes that rise

#include <bn>

const TRY_MAX = 10;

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
	SetOptionF(bar, TAG("ZOFS"), 1.1);


	bar = CreatePlane(parent);
	SetPos(bar, 320.0, 418.0, 0.0, 0);
	SetColor(bar, 0.0, 0.0, 0.0, 1.0);
	SetLocalScale(bar, 640.0, 60.0, 1.0);
	SetOptionF(bar, TAG("ZOFS"), 1.1);
}

// Ten attempts, then a message
/* @line 37 */
load_image(url[], flags)
{
	for(new i; i < TRY_MAX; i++) {
		if(0 == flags) { // redundant as written
			imgDecStart(url, 0, 0, -1, 100, 0);
		} else {
			imgDecStart(url, 0, 0, -1, 100, flags);
		}
		if(wait_image_decode() == IMG_DONE) {
			return 1;
		}
		sleep;
	}
	run_msgbox(MSGBOX_ERROR, "イメージの読込みに失敗しました。", "", "", 0);

	return 0;
}

/* @line 58 */
public main()
{
	const FLAKE_MAX = 6;

	new flakes;
	new Float:pos[FLAKE_MAX * 3];
	new Float:axes[FLAKE_MAX * 6];
	new Float:speed[FLAKE_MAX * 2];
	new Float:angle[FLAKE_MAX];
	new Float:spin[FLAKE_MAX];

	create_bars(Self());
	// The image
	if(0 == GetArg("src", g_url, 256)) { Abort(Self()); }
	if(!load_image(g_url, 0)) { Abort(Self()); }

	for(new i; i < FLAKE_MAX; i++) {
		pos[i * 3 + 0] = random(6400) / 10.0; // anywhere in the page
		pos[i * 3 + 1] = -random(4480) / 10.0;
		pos[i * 3 + 2] = 0.0;
		speed[i * 2 + 0] = (random(5) - 2) / 10.0;
		speed[i * 2 + 1] = (random(10) + 3) / 10.0;
		angle[i] = random(1800) / 10.0;
		spin[i] = (random(10) - 5) / 10.0;
		axes[i * 6 + 0] = 0.0;
		axes[i * 6 + 1] = 0.0;
		axes[i * 6 + 2] = 0.0;
		axes[i * 6 + 3] = 0.0;
		axes[i * 6 + 4] = 0.0;
		axes[i * 6 + 5] = 0.0;
	}

	flakes = CreateParticle(Self());
	SetTexture(flakes, imgTexID(), 0, -1);
	SetColor(flakes, 0.75, 0.75, 0.75, 0.0);
	SetOptionI(flakes, TAG("TYPE"), PARTICLE_QUADS);
	SetOptionI(flakes, TAG("PNUM"), FLAKE_MAX);
	SetOptionP(flakes, TAG("PPOS"), pos, FLAKE_MAX * 3);
	SetOptionF(flakes, TAG("ZOFS"), 1.0);

	AnimColor(flakes, 0.75, 0.75, 0.75, 0.3, 500.0, 0.0, ANIM_FUNC_LINEAR);

	for(;;) {
		for(new i; i < FLAKE_MAX; i++) {
			pos[i * 3 + 0] += speed[i * 2 + 0];
			pos[i * 3 + 1] += speed[i * 2 + 1];
			angle[i] += spin[i];
			axes[i * 6 + 0] = cos(angle[i] * g_pi / 180.0) * float(imgTexWidth()); // the two sides, turned
			axes[i * 6 + 1] = sin(angle[i] * g_pi / 180.0) * float(imgTexWidth());
			axes[i * 6 + 3] = cos((90 + angle[i]) * g_pi / 180.0) * float(imgTexHeight());
			axes[i * 6 + 4] = sin((90 + angle[i]) * g_pi / 180.0) * float(imgTexHeight());
			// In again from the other side
			if(pos[i * 3 + 0] < -30.0) { pos[i * 3 + 0] += 700.0; }
			if(pos[i * 3 + 0] > 670.0) { pos[i * 3 + 0] -= 700.0; }
			if(pos[i * 3 + 1] > 0.0) { pos[i * 3 + 1] += -448.0; }

		}
		SetOptionP(flakes, TAG("PPOS"), pos, FLAKE_MAX * 3);
		SetOptionP(flakes, TAG("PAXS"), axes, FLAKE_MAX * 6);

		sleep;
	}

	Destroy(flakes); // never reached
	Abort(Self());
}
