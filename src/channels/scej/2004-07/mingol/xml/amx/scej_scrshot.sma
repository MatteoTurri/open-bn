// 2004-07/mingol/xml/amx/scej_scrshot.bnx: Small 1.8.4, sc -d1 -t0 -\ -C+ -P+ -;+ KIT=5
// Pictures of a game, one after the other

#include <bn>

const SHOT_MAX = 5;

new g_shown; // the current one
new g_count = SHOT_MAX; // argument "n"
new Float:g_fade_time = 2000.0; // argument "fade"
new Float:g_delay = 2000.0; // argument "delay"
new g_planes[SHOT_MAX];
new Float:g_pos[3] = {168.0, 228.0, 1.0};
new g_path[128]; // of the image to load

/* @line 42 */
main()
{
	new appearing = 1;
	new value[8];
	if(GetArg("n", value, 8)) {
		g_count = atoi(value); }
	if(GetArg("fade", value, 8)) {
		g_fade_time = atof(value); }
	if(GetArg("delay", value, 8)) {
		g_delay = atof(value);
	}

	// One plane for each, only the first is seen
	for(new i; i < g_count; i++)
	{
		g_planes[i] = CreatePlane(Disp2D(0));

		SetPos(g_planes[i], g_pos[0], g_pos[1], g_pos[2], 0);
		sprintf(value, "scr_shot%d", i + 1); // the IMG element
		get_tag_attr("IMG", value, "src", g_path, 128);
		load_image(g_planes[i]);
		if(0 == i) {
			AnimColor(g_planes[i], 1.0, 1.0, 1.0, 1.0, g_fade_time, 0.0, ANIM_FUNC_LINEAR);
		} else {
			SetColor(g_planes[i], 1.0, 1.0, 1.0, 0.0);
		}
	}

	for(;;)
	{
		if(appearing && ANIM_DONE == AnimGetState(g_planes[g_shown], ANIM_COLOR))
		{
			appearing = 0; // it stays, then it goes
			AnimColor(g_planes[g_shown], 1.0, 1.0, 1.0, 0.0, g_fade_time, g_fade_time + g_delay, ANIM_FUNC_LINEAR);
		}
		else if(!appearing && AnimGetState(g_planes[g_shown], ANIM_COLOR) == ANIM_RUN)
		{
			g_shown = (g_shown + 1) % g_count;
			appearing = 1; // the next one, while this goes
			AnimColor(g_planes[g_shown], 1.0, 1.0, 1.0, 1.0, g_fade_time, 0.0, ANIM_FUNC_LINEAR);
		}

		sleep;
	}
}

new g_tries = 10; // for each image
new g_texture;

// The one in g_path
/* @line 95 */
load_image(plane)
{
	new status;



	for(new i; i < g_tries; i++) {
		imgDecStart(g_path, 0, 0, -1, 100, 0);
		status = wait_image_decode();
		if(status == IMG_DONE) {
			g_texture = imgTexID();
			if(0 != g_texture) {
				new Float:w = float(imgTexOrgWidth());
				new Float:h = float(imgTexOrgHeight());
				new Float:scale = 250.0 / w; // all 250 wide


				SetTexture(plane, g_texture, 0);

				SetLocalScale(plane, scale * w, scale * h, 1.0);
				return;
			}
		}
		sleep;
	}
}
