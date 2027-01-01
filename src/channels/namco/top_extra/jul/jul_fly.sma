// top_extra/jul/jul_fly.bnx: Small 2.1.0, sc -d1 -t0 -\ -C+ -P+ -;+ KIT=8
// July: stars that blink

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
	SetOptionI(bar, TAG("ZSRT"), ZSORT_OVERLAY);


	bar = CreatePlane(parent);
	SetPos(bar, 320.0, 418.0, 0.0, 0);
	SetColor(bar, 0.0, 0.0, 0.0, 1.0);
	SetLocalScale(bar, 640.0, 60.0, 1.0);
	SetOptionI(bar, TAG("ZSRT"), ZSORT_OVERLAY);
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
	const STAR_MAX = 10;
	const Float:STAR_STEP = 0.05;

	new stars;
	new Float:pos[3];
	new Float:color[4];
	new Float:size;

	create_bars(Self());
	// The image
	if(0 == GetArg("src", g_url, 256)) { Abort(Self()); }
	if(!load_image(g_url, 0)) { Abort(Self()); }

	stars = CreateParticle(Self());
	SetTexture(stars, imgTexID(), 0, -1);
	SetPos(stars, 0.0, 0.0, 0.0, 0);
	SetOptionF(stars, TAG("ZOFS"), 1.0);
	SetOptionI(stars, TAG("PNUM"), STAR_MAX);
	SetOptionI(stars, TAG("ALPH"), BLEND_ADD);

	AnimColor(stars, 0.75, 0.75, 0.75, 1.0, 600.0, 0.0, ANIM_FUNC_LINEAR);

	pos[2] = 0.0;
	color[0] = 1.0;
	color[1] = 1.0;
	color[2] = 1.0;

	for(new i; i < STAR_MAX; i++) {
		pos[0] = float(random(640)); // each one with its place, light and size
		pos[1] = -float(random(328) + 60);
		color[3] = 0.5 * float(random(6) + 5);
		size = 0.01 * float(random(50) + 50);
		SetOptionI(stars, TAG("PIDX"), i);
		SetOptionF(stars, TAG("PAXS"), float(imgTexWidth()) * size, 0, 0, 0, float(imgTexHeight()) * size, 0);
		SetOptionP(stars, TAG("PPOS"), pos, 3);
		SetOptionP(stars, TAG("PCOL"), color, 4);
	}


	for(;;)
	{
		new n = random(STAR_MAX); // one at a time blinks
		new Float:alpha;

		if(n < STAR_MAX) { // redundant as written
			SetOptionI(stars, TAG("PIDX"), n);

			GetOptionP(stars, TAG("PCOL"), color, 4);
			alpha = color[3]; // back to this

			while(color[3] > 0.2) {
				color[3] -= STAR_STEP;
				SetOptionP(stars, TAG("PCOL"), color, 4);
				sleep;
			}
			while(color[3] < alpha) {
				color[3] += STAR_STEP;
				SetOptionP(stars, TAG("PCOL"), color, 4);
				sleep;
			}
			color[3] = alpha;
			SetOptionP(stars, TAG("PCOL"), color, 4);

			wait_ms(random(500));
		}

		sleep;
	}

	Destroy(stars); // never reached
	Abort(Self());
}
