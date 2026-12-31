// amx/bg.bnx: Small 1.8.4, sc -d1 -t0 -\ -C+ -P+ -;+ KIT=5
// The window behind the pages (bg/bg.xml, ...): a picture that can scroll, and others

#include <bn>
#include "capcom.inc"
#include "util.inc"
#include "pad.inc"
#include "tags.inc"

const PLANE_MAX = 4;

// Directions of the picture
const X_STILL = 0;
const X_RIGHT = 1;
const X_LEFT = 2;
const Y_STILL = 3;
const Y_DOWN = 4;
const Y_UP = 5;

const STATE_SCROLL = 2;

new g_tag[] = "PARM";
new g_id[] = "move";
new g_dir_x;
new g_dir_y = Y_STILL;
new g_state;
new Float:g_start[3] = {320.0, 224.0};
new Float:g_pos[3] = {320.0, 224.0};
new Float:g_step[3]; // pixels per frame
new Float:g_max[3]; // then it starts again
new Float:g_moved[3];
new g_planes[PLANE_MAX];
new g_textures[PLANE_MAX]; // not read

/* @line 53 */
create_planes()
{
	new url[256];
	new id[8];
	new i;

	for(i = 0; i < PLANE_MAX; i++) {
		sprintf(id, "image_%d", i);
		if(get_tag_attr("IMG", id, "src", url, 256) == 1) {
			g_planes[i] = CreatePlane(Disp2D(0));
			g_textures[i] = load_texture(g_planes[i], url, 10);
			SetColor(g_planes[i], 1.0, 1.0, 1.0, 0.0);
			SetPos(g_planes[i], 320.0, 224.0, 0.0, 0); // in the middle
		}
		else {
			g_planes[i] = CreateNull(Disp2D(0)); // so that the commands find an object
			SetColor(g_planes[i], 0.0, 0.0, 0.0, 0.0);
			g_textures[i] = 0;
		}
	}
}

/* @line 76 */
main()
{
	create_planes();

	start_scroll();



	for(;;) {
		read_commands();

		switch(g_state) {
			case STATE_SCROLL:
			{
				scroll();
			}
		}

		sleep;
	}
}

// 0 when the page does not ask for it
/* @line 103 */
start_scroll()
{
	new text[64];

	if(0 == get_tag_attr(g_tag, g_id, "act", text, 64)) {
		return 0;
	}
	if(0 != strcmp("scroll", text)) {
		return 0;
	}
	if(0 == get_tag_floats(g_tag, g_id, "vec", g_step, 3)) {
		return 0;
	}
	if(0 == get_tag_floats(g_tag, g_id, "max", g_max, 3)) {
		return 0;
	}
	if(0.0 == g_step[0]) {
		g_dir_x = X_STILL;
	} else if(0.0 < g_step[0]) {
		g_dir_x = X_RIGHT;
	} else {
		g_dir_x = X_LEFT;
	}

	if(0.0 == g_step[1]) {
		g_dir_y = Y_STILL;
	} else if(0.0 < g_step[1]) {
		g_dir_y = Y_DOWN;
	} else {
		g_dir_y = Y_UP;
	}


	new Float:pos; // where the picture starts
	new Float:width, Float:height;
	GetLocalScale(g_planes[0], width, height); // size of the picture
	// One edge on that of the screen
	if(X_STILL != g_dir_x) {
		pos = width / 2.0;
		if(g_dir_x == X_RIGHT) {
			pos = 640.0 - pos;
		}
		g_start[0] = g_pos[0] = pos;
	}


	if(Y_STILL != g_dir_y) {
		pos = height / 2.0;
		if(g_dir_y == Y_DOWN) {
			pos = 448.0 - pos;
		}
		g_start[1] = g_pos[1] = pos;
	}


	SetPos(g_planes[0], g_start[0], g_start[1], g_start[2], 0);
	SetScale(g_planes[0], 1.0, 1.0, 1.0);
	SetRot(g_planes[0], 0.0, 0.0, 0.0, 0, 0);
	AnimColor(g_planes[0], 1.0, 1.0, 1.0, 1.0, 300.0, 0.0, ANIM_FUNC_LINEAR);

	g_state = STATE_SCROLL;

	return 1;
}

/* @line 169 */
scroll()
{
	for(new i; i < 3; i++) {
		if(float(0) != g_step[i]) { // x, y, z
			g_moved[i] += fabs(g_step[i]);
			if(g_moved[i] >= g_max[i]) {
				g_moved[i] = float(0); // from the start
				g_pos[i] = g_start[i];
			} else {
				g_pos[i] += g_step[i];
			}
		}
	}
	SetPos(g_planes[0], g_pos[0], g_pos[1], g_pos[2], 0);
}

/* @line 188 */
read_commands()
{
	new sender, kind, command, param;

	while(RecvMessage(sender, kind, command, param))
	{
		// Not a command
		if(TAG("CAPM") != kind) { continue; }

		if(TAG("SCRL") == command) { // the first picture
			AnimColor(g_planes[0], 1.0, 1.0, 1.0, 1.0, 600.0, 0.0, ANIM_FUNC_LINEAR);
			AnimColor(g_planes[1], 1.0, 1.0, 1.0, 0.0, 600.0, 0.0, ANIM_FUNC_LINEAR);
		}

		else if(TAG("BLAC") == command) { // none
			AnimColor(g_planes[0], 1.0, 1.0, 1.0, 0.0, 600.0, 0.0, ANIM_FUNC_LINEAR);
			AnimColor(g_planes[1], 1.0, 1.0, 1.0, 0.0, 600.0, 0.0, ANIM_FUNC_LINEAR);
		}

		else if(TAG("MVDL") == command) { // the second one; never sent
			AnimColor(g_planes[0], 1.0, 1.0, 1.0, 0.0, 600.0, 0.0, ANIM_FUNC_LINEAR);
			AnimColor(g_planes[1], 1.0, 1.0, 1.0, 1.0, 600.0, 0.0, ANIM_FUNC_LINEAR);
		}
		else
		{
			continue;
		}
		// Done
		SendMessage(sender, TAG("CAPB"), command, TAG("RECV"), 0, 0);
	}
}
