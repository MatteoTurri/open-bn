// 2003-04/dispbg.bnx: Small 1.8.4, sc -d1 -t0 -\ -C+ -P+ -;+ KIT=4
// Five bands behind the page, that turn around its right side

#include <bn>
#include "image.inc"
#include "konami.inc"

const BAND_MAX = 5;

// Half a turn of each band, in ms
const LLL_TIME = 35000;
const LL_TIME = 30000;
const L_TIME = 20000;
const M_TIME = 15000;
const S_TIME = 25000;
const FLIP_TIME = 5500; // half a turn over

new g_texture;
new g_width;
new g_height;
new g_unused1[BAND_MAX]; // not read
new g_roots[BAND_MAX];
new g_bands[BAND_MAX]; // from the largest
new g_unused2[BAND_MAX]; // not read
new Float:g_from[BAND_MAX][2]; // where they come from
new Float:g_scales[BAND_MAX];
new Float:g_alphas[BAND_MAX];

// The largest band comes to its place and turns
/* @line 36 */
public round_most_large()
{
	new self = Self();
	for(;;) {
		AnimRotate(self, 0.0, 0.0, g_pi, float(LLL_TIME), 0.0, ANIM_FUNC_LINEAR, 0);
		AnimMoveLine(self, float(BAND_X), float(BAND_Y), 0.0, 2000.0, 0.0, ANIM_FUNC_SLOWER);
		AnimColor(self, 1.0, 1.0, 1.0, 0.04, 2000.0, 0.0, ANIM_FUNC_LINEAR);
		wait_ms(LLL_TIME);

		AnimRotate(self, 0.0, 0.0, 2.0 * g_pi, float(LLL_TIME), 0.0, ANIM_FUNC_LINEAR, 0);
		wait_ms(LLL_TIME);

		AnimRotate(self, 0.0, 0.0, 0.0, 0.0, 0.0, ANIM_FUNC_LINEAR, 0);
	}
}

// It turns over too: the bands do it one after the other
/* @line 51 */
public round_LLL_other()
{
	new self = Self();
	for(;;) {
		wait_ms(8 * FLIP_TIME);
		AnimRotate(self, 0.0, g_pi, 0.0, float(FLIP_TIME), 0.0, ANIM_FUNC_LINEAR, 0);
		wait_ms(FLIP_TIME);

		AnimRotate(self, 0.0, 2.0 * g_pi, 0.0, float(FLIP_TIME), 0.0, ANIM_FUNC_LINEAR, 0);
		wait_ms(FLIP_TIME);

		AnimRotate(self, 0.0, 0.0, 0.0, 0.0, 0.0, ANIM_FUNC_LINEAR, 0);
	}
}

/* @line 67 */
public round_more_large()
{
	new self = Self();
	for(;;) {
		AnimRotate(self, 0.0, 0.0, -g_pi, float(LL_TIME), 0.0, ANIM_FUNC_LINEAR, 0);
		AnimMoveLine(self, float(BAND_X), float(BAND_Y), 0.0, 2000.0, 0.0, ANIM_FUNC_SLOWER);
		AnimColor(self, 1.0, 1.0, 1.0, 0.07, 2000.0, 0.0, ANIM_FUNC_LINEAR);
		wait_ms(LL_TIME);

		AnimRotate(self, 0.0, 0.0, 2.0 * -g_pi, float(LL_TIME), 0.0, ANIM_FUNC_LINEAR, 0);
		wait_ms(LL_TIME);

		AnimRotate(self, 0.0, 0.0, 0.0, 0.0, 0.0, ANIM_FUNC_LINEAR, 0);
	}
}

/* @line 82 */
public round_LL_other()
{
	new self = Self();
	for(;;) {
		wait_ms(6 * FLIP_TIME);
		AnimRotate(self, 0.0, g_pi, 0.0, float(FLIP_TIME), 0.0, ANIM_FUNC_LINEAR, 0);
		wait_ms(FLIP_TIME);

		AnimRotate(self, 0.0, 2.0 * g_pi, 0.0, float(FLIP_TIME), 0.0, ANIM_FUNC_LINEAR, 0);
		wait_ms(FLIP_TIME);

		AnimRotate(self, 0.0, 0.0, 0.0, 0.0, 0.0, ANIM_FUNC_LINEAR, 0);
		wait_ms(2 * FLIP_TIME);
	}
}

/* @line 99 */
public round_large()
{
	new self = Self();
	for(;;) {
		AnimRotate(self, 0.0, 0.0, g_pi, float(L_TIME), 0.0, ANIM_FUNC_LINEAR, 0);
		AnimMoveLine(self, float(BAND_X), float(BAND_Y), 0.0, 2000.0, 0.0, ANIM_FUNC_SLOWER);
		AnimColor(self, 1.0, 1.0, 1.0, 0.1, 2000.0, 0.0, ANIM_FUNC_LINEAR);
		wait_ms(L_TIME);

		AnimRotate(self, 0.0, 0.0, 2.0 * g_pi, float(L_TIME), 0.0, ANIM_FUNC_LINEAR, 0);
		wait_ms(L_TIME);

		AnimRotate(self, 0.0, 0.0, 0.0, 0.0, 0.0, ANIM_FUNC_LINEAR, 0);
	}
}

/* @line 114 */
public round_L_other()
{
	new self = Self();
	for(;;) {
		wait_ms(4 * FLIP_TIME);
		AnimRotate(self, 0.0, g_pi, 0.0, float(FLIP_TIME), 0.0, ANIM_FUNC_LINEAR, 0);
		wait_ms(FLIP_TIME);

		AnimRotate(self, 0.0, 2.0 * g_pi, 0.0, float(FLIP_TIME), 0.0, ANIM_FUNC_LINEAR, 0);
		wait_ms(FLIP_TIME);

		AnimRotate(self, 0.0, 0.0, 0.0, 0.0, 0.0, ANIM_FUNC_LINEAR, 0);
		wait_ms(4 * FLIP_TIME);
	}
}

/* @line 131 */
public round_middle()
{
	new self = Self();
	for(;;) {
		AnimRotate(self, 0.0, 0.0, -g_pi, float(M_TIME), 0.0, ANIM_FUNC_LINEAR, 0);
		AnimMoveLine(self, float(BAND_X), float(BAND_Y), 0.0, 2000.0, 0.0, ANIM_FUNC_SLOWER);
		AnimColor(self, 1.0, 1.0, 1.0, 0.15, 2000.0, 0.0, ANIM_FUNC_LINEAR);
		wait_ms(M_TIME);

		AnimRotate(self, 0.0, 0.0, 2.0 * -g_pi, float(M_TIME), 0.0, ANIM_FUNC_LINEAR, 0);
		wait_ms(M_TIME);

		AnimRotate(self, 0.0, 0.0, 0.0, 0.0, 0.0, ANIM_FUNC_LINEAR, 0);
	}
}

/* @line 147 */
public round_M_other()
{
	new self = Self();
	for(;;) {
		wait_ms(2 * FLIP_TIME);
		AnimRotate(self, 0.0, g_pi, 0.0, float(FLIP_TIME), 0.0, ANIM_FUNC_LINEAR, 0);
		wait_ms(FLIP_TIME);

		AnimRotate(self, 0.0, 2.0 * g_pi, 0.0, float(FLIP_TIME), 0.0, ANIM_FUNC_LINEAR, 0);
		wait_ms(FLIP_TIME);

		AnimRotate(self, 0.0, 0.0, 0.0, 0.0, 0.0, ANIM_FUNC_LINEAR, 0);
		wait_ms(6 * FLIP_TIME);
	}
}

/* @line 164 */
public round_small()
{
	new self = Self();
	for(;;) {
		AnimRotate(self, 0.0, 0.0, g_pi, float(S_TIME), 0.0, ANIM_FUNC_LINEAR, 0);
		AnimMoveLine(self, float(BAND_X), float(BAND_Y), 0.0, 2000.0, 0.0, ANIM_FUNC_SLOWER);
		AnimColor(self, 1.0, 1.0, 1.0, 0.2, 2000.0, 0.0, ANIM_FUNC_LINEAR);
		wait_ms(S_TIME);

		AnimRotate(self, 0.0, 0.0, 2.0 * g_pi, float(S_TIME), 0.0, ANIM_FUNC_LINEAR, 0);
		wait_ms(S_TIME);

		AnimRotate(self, 0.0, 0.0, 0.0, 0.0, 0.0, ANIM_FUNC_LINEAR, 0);
	}
}

/* @line 180 */
public round_S_other()
{
	new self = Self();
	for(;;) {
		AnimRotate(self, 0.0, g_pi, 0.0, float(FLIP_TIME), 0.0, ANIM_FUNC_LINEAR, 0);
		wait_ms(FLIP_TIME);

		AnimRotate(self, 0.0, 2.0 * g_pi, 0.0, float(FLIP_TIME), 0.0, ANIM_FUNC_LINEAR, 0);
		wait_ms(FLIP_TIME);

		AnimRotate(self, 0.0, 0.0, 0.0, 0.0, 0.0, ANIM_FUNC_LINEAR, 0);
		wait_ms(8 * FLIP_TIME);
	}
}

// Not used
/* @line 194 */
public set_round_default()
{
	new self = Self();

	AnimRotate(self, 0.0, 0.0, 0.0, 200.0, 0.0, ANIM_FUNC_LINEAR, 0);
}

// They go away
/* @line 202 */
public exit_round_LLL()
{
	new self = Self();
	AnimMoveLine(self, float(BAND_X), float(BAND_Y), 300.0, 1000.0, 0.0, ANIM_FUNC_LINEAR);
}

/* @line 209 */
public exit_round_LL()
{
	new self = Self();
	AnimMoveLine(self, float(BAND_X), 800.0, 300.0, 1000.0, 0.0, ANIM_FUNC_LINEAR);
}

/* @line 215 */
public exit_round_large()
{
	new self = Self();
	AnimMoveLine(self, -480.0, float(BAND_Y), 300.0, 1000.0, 0.0, ANIM_FUNC_LINEAR);
}

/* @line 221 */
public exit_round_middle()
{
	new self = Self();
	AnimMoveLine(self, 960.0, float(BAND_Y), 300.0, 1000.0, 0.0, ANIM_FUNC_LINEAR);
}

/* @line 227 */
public exit_round_small()
{
	new self = Self();
	AnimMoveLine(self, float(BAND_X), -320.0, 300.0, 1000.0, 0.0, ANIM_FUNC_LINEAR);
}

/* @line 234 */
main()
{
	new i;
	new url[64];
	new msg, a, b, c;


	// The largest first
	g_from[0][0] = float(BAND_X);
	g_from[0][1] = float(BAND_Y);
	g_scales[0] = 1.5;
	g_alphas[0] = 0.04;


	g_from[1][0] = float(BAND_X);
	g_from[1][1] = 800.0;
	g_scales[1] = 1.25;
	g_alphas[1] = 0.07;


	g_from[2][0] = -480.0;
	g_from[2][1] = float(BAND_Y);
	g_scales[2] = 1.0;
	g_alphas[2] = 0.1;


	g_from[3][0] = 960.0;
	g_from[3][1] = float(BAND_Y);
	g_scales[3] = 0.78;
	g_alphas[3] = 0.15;


	g_from[4][0] = float(BAND_X);
	g_from[4][1] = -320.0;
	g_scales[4] = 0.6;
	g_alphas[4] = 0.2;


	// The same image for all
	get_tag_attr("IMG", "bg_00", "src", url, 64);
	if(load_tm2(url, g_width, g_height, g_texture) == -1) { return -1; }



	for(i = 0; i < BAND_MAX; i++) {
		g_roots[i] = CreateNull(Disp2D(0)); // the root moves and turns, the plane in it turns over
		g_bands[i] = CreatePlane(g_roots[i]);

		SetPos(g_roots[i], g_from[i][0], g_from[i][1], 300.0, 0);
		SetScale(g_roots[i], 1.0, 1.0, 1.0);

		SetTexture(g_bands[i], g_texture, 0);
		SetPos(g_bands[i], 0.0, 0.0, 0.0, 0);
		SetScale(g_bands[i], float(g_width) * g_scales[i], float(g_height) * g_scales[i], 1.0);
		SetColor(g_bands[i], 1.0, 1.0, 1.0, g_alphas[i]);

		SetOptionI(g_bands[i], TAG("ALPH"), BLEND_ALPHA);
		SetOptionI(g_bands[i], TAG("FDEG"), 0);
		SetOptionI(g_bands[i], TAG("ZSRT"), ZSORT_NONE);
		SetOptionF(g_bands[i], TAG("ZOFS"), -100.0);

		g_unused1[i] = 0;
		g_unused2[i] = 0;
	}
	// They come in
	AttachScript(g_roots[0], "round_most_large");
	AttachScript(g_roots[1], "round_more_large");
	AttachScript(g_roots[2], "round_large");
	AttachScript(g_roots[3], "round_middle");
	AttachScript(g_roots[4], "round_small");

	// From konami
	do {
		wait_message(TAG("FADE"), b, c);
	} while(b != TAG("IN"));
	// They turn over, one after the other
	AttachScript(g_bands[0], "round_LLL_other");
	AttachScript(g_bands[1], "round_LL_other");
	AttachScript(g_bands[2], "round_L_other");
	AttachScript(g_bands[3], "round_M_other");
	AttachScript(g_bands[4], "round_S_other");


	for(;;)
	{
		while(RecvMessage(msg, a, b, c))
		{


			if(msg == TAG("FADE") && a == TAG("OUT"))
			{








				AttachScript(g_roots[0], "exit_round_LLL");
				AttachScript(g_roots[1], "exit_round_LL");
				AttachScript(g_roots[2], "exit_round_large");
				AttachScript(g_roots[3], "exit_round_middle");
				AttachScript(g_roots[4], "exit_round_small");

				wait_ms(2000);


				for(i = 0; i < BAND_MAX; i++) {
					Destroy(g_bands[i]);
				}

				break;
			}
#if KIT >= 7
			else if(msg == TAG("KILL")) // the page is another one
			{
				for(i = 0; i < BAND_MAX; i++) {
					Destroy(g_bands[i]);
				}
				break;
			}
#endif
		}
		sleep;
	}

	return 0;
}
