// gui/bgplane.bnx: Small 1.8.4, sc -d1 -t0 -\ -C+ -P+ -;+ KIT=5
// The picture behind the portal, with bands of light that cross it

#include <bn>
#pragma dynamic 2000

const LINE_MAX = 10;

public manager; // the script that started this one
new g_plane;
new g_lines[LINE_MAX];
new Float:g_widths[LINE_MAX];
new Float:g_speeds[LINE_MAX]; // pixels per frame
new Float:g_times[LINE_MAX]; // of a fade, in ms
public Float:width = 320.0; // half of the screen
public Float:height = 240.0;
public Float:meta_alpha = 1.0; // of all of it
public Float:pos_x;
public Float:pos_y;
public Float:pos_z;
public startup = 1; // not shown yet

#include "common.inc"

/* @line 25 */
public main()
{
	new i;



	g_plane = CreatePlane(Self());
	Hide(g_plane);
	new url[256];
	new found = get_tag_attr("IMG", "bgplane", "src", url, 256);
	assert found;
	// The picture
	load_texture(g_plane, url, 0, 256, 256, PSMCT32);

	SetPos(g_plane, pos_x, pos_y, pos_z, 0);
	SetScale(g_plane, 1.0, 1.0, 1.0);
	SetLocalScale(g_plane, 2.0 * width, 2.0 * height, 1.0);
	SetColor(g_plane, 0.0, 0.0, 0.0, 0.0);
	SetOptionI(g_plane, TAG("ZSRT"), ZSORT_BACKGROUND);
	SetOptionF(g_plane, TAG("ZOFS"), -200.0);
	SetOptionI(g_plane, TAG("ALPH"), BLEND_ALPHA);
	// The bands
	found = get_tag_attr("IMG", "bgparts1", "src", url, 256);
	assert found;

	for(i = 0; i < LINE_MAX; i++) {
		g_lines[i] = CreatePlane(g_plane);
		Hide(g_lines[i]);
		load_texture(g_lines[i], url, 0, 64, 240, PSMCT32);
		SetOptionI(g_lines[i], TAG("ZSRT"), 1); // as ZSORT_NONE
		SetOptionF(g_lines[i], TAG("ZOFS"), 30.0);
		SetOptionI(g_lines[i], TAG("ALPH"), BLEND_BRIGHTEN);
		reset_line(i);
	}

	// Ready
	SendMessage(manager, TAG("BGRD"), 0, 0, 0, 0);

	for(;;) {
		new msg, Float:a, Float:b, Float:c;
		while(RecvMessage(msg, a, b, c)) {
			if(msg == TAG("STRT")) { // appears
				if(startup) { // only once
					Show(g_plane);
					for(i = 0; i < LINE_MAX; i++) {
						Show(g_lines[i]);
					}
					startup = 0;
					meta_alpha = 1.0;
					fade(a);
				}
			}
			else if(msg == TAG("FADE")) { // its alpha
				meta_alpha = a;
				printf("*** bgplane fading...(%f)\n", meta_alpha);
				fade(b);
			}
			else if(msg == TAG("MOVE")) { // its place; never sent
				pos_x = a;
				pos_y = b;
				pos_z = c;
				AnimMoveLine(g_plane, pos_x, pos_y, pos_z, 200.0, 0.0, ANIM_FUNC_EXPONENT);
			}




			else if(msg == TAG("LKAT")) { // its angle, in degrees; never sent
				new Float:angle = a * g_pi / 180.0;
				AnimRotate(g_plane, 0.0, angle, 0.0, 800.0, 0.0, ANIM_FUNC_EXPONENT, 0);
			}
		}




		move_lines();

		sleep;
	}
}

// Another place, width and speed
/* @line 108 */
reset_line(i)
{
	SetColor(g_lines[i], 0.0, 0.0, 0.0, 0.0);
	SetPos(g_lines[i], 1.0 * (random(640) - 320), 0.0, 0.0, 0);
	g_widths[i] = 1.0 * (random(24) + 16); // 16 to 39
	SetLocalScale(g_lines[i], g_widths[i], 2.0 * height, 1.0);
	g_speeds[i] = 0.1 * (random(30) - 10); // -1.0 to 1.9
	if(0.0 == g_speeds[i]) { // it must move
		g_speeds[i] = 1.0;
	}
	g_times[i] = 1.0 * (random(600) + 300);
}

/* @line 121 */
move_lines()
{
	new i, state;
	new Float:pos[3];
	new Float:limit;
	new Float:r, Float:g, Float:b, Float:a;

	for(i = 0; i < LINE_MAX; i++) {
		GetPos(g_lines[i], pos[0], pos[1], pos[2], 0);
		limit = 320.0 + g_widths[i] / 2.0; // just out of the screen
		pos[0] += g_speeds[i];
		if(pos[0] > limit || pos[0] < -limit)
		{


			reset_line(i);
		} else {
			SetPos(g_lines[i], pos[0], pos[1], pos[2], 0);
		}
		state = AnimGetState(g_lines[i], ANIM_COLOR);
		if(ANIM_DONE == state) { // a fade is over
			GetColor(g_lines[i], r, g, b, a);
			if(0.0 == a) { // a new line: comes in
				AnimColor(g_lines[i], 1.0, 1.0, 1.0, 0.01 * (random(50) + 50), g_times[i], 0.0, ANIM_FUNC_LINEAR);
			}




			else if(0.01 != a) { // goes out
				AnimColor(g_lines[i], 1.0, 1.0, 1.0, 0.01, g_times[i], 0.0, ANIM_FUNC_LINEAR);
			}
			else
			{



				reset_line(i);
			}
		}
	}
}

/* @line 165 */
fade(Float:duration)
{
	new i;
	new Float:alpha;

	AnimColor(g_plane, 1.0, 1.0, 1.0, meta_alpha, duration, 0.0, ANIM_FUNC_LINEAR);




	for(i = 0; i < LINE_MAX; i++) {
		alpha = 1.0;
		AnimColor(g_lines[i], alpha, alpha, alpha, meta_alpha, duration, 0.0, ANIM_FUNC_LINEAR);
	}
}
