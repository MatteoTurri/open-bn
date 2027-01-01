// ground/opening.bnx: Small 1.8.4, sc -d1 -t0 -\ -C+ -P+ -;+ KIT=5
// The opening: a cube that comes near, turning, and becomes the logo

#include <bn>

const POINT_MAX = 4;
const SIDE_MAX = 4;
const Float:CUBE_SIZE = 80.0;

new g_root;
new g_cube;
new g_front; // its front
new g_logo;
new g_cube_texture;
new g_front_texture;
new g_logo_texture;
new Float:g_path[POINT_MAX][4] = { // x, y, z and the time to go there
	{320.0, -40.0, -960.0}, {320.0, 300.0, -800.0, 1000.0}, {320.0, 240.0, -580.0, 400.0}, {320.0, 240.0, -40.0,
	1200.0}
};

/* @line 22 */
main()
{
	new url[64];
	// The images
	get_tag_attr("IMG", "open_cube1", "src", url, 64);
	load_texture(g_cube_texture, url);

	get_tag_attr("IMG", "open_cube2", "src", url, 64);
	load_texture(g_front_texture, url);

	get_tag_attr("IMG", "logo1", "src", url, 64);
	load_texture(g_logo_texture, url);

	g_root = CreateNull(Self());

	g_cube = CreatePrim(g_root);
	Hide(g_cube);
	SetOptionI(g_cube, TAG("TYPE"), PRIM_CUBE);
	SetScale(g_cube, CUBE_SIZE, CUBE_SIZE, CUBE_SIZE);
	SetPos(g_cube, 0.0, 0.0, 0.0, 0);
	SetTexture(g_cube, g_cube_texture, 0);
	// Just in front of its side
	g_front = CreatePlane(g_root);
	Hide(g_front);
	SetScale(g_front, CUBE_SIZE, CUBE_SIZE, 1.0);
	SetPos(g_front, 0.0, 0.0, 40.01, 0);
	SetTexture(g_front, g_front_texture, 0);
	// Not seen until the end
	g_logo = CreatePlane(Self());
	Hide(g_logo);
	SetScale(g_logo, CUBE_SIZE, CUBE_SIZE, 1.0);
	SetPos(g_logo, 320.0, 240.0, 0.0, 0);
	SetTexture(g_logo, g_logo_texture, 0);

	new Float:turn_time;
	new point;
	new side;

	side = 0;
	turn_time = 80.0;

	SetPos(g_root, g_path[0][0], g_path[0][1], g_path[0][2], 0);
	Show(g_cube);
	Show(g_front);
	// A quarter of a turn at a time
	AnimRotate(g_root, 0.0, -g_pi * side / 2.0, 0.0, turn_time, 0.0, ANIM_FUNC_LINEAR, 0);
	point = 0;
	// Along the path
	for(;;) {
		sleep;

		if(ANIM_DONE == AnimGetState(g_root, ANIM_MOVE)) {
			point++;
			if(point == POINT_MAX) { // arrived
				break;
			}
			AnimMoveLine(g_root, g_path[point][0], g_path[point][1], g_path[point][2], g_path[point][3], 0.0,
					ANIM_FUNC_LINEAR);
		}
		if(ANIM_DONE == AnimGetState(g_root, ANIM_ROTATE)) {
			side++;
			if(side >= SIDE_MAX) {
				side = 0;
			}
			// Slower at the end of the path
			if(point == 3) {
				turn_time = turn_time + turn_time / 5.0;
			}
			AnimRotate(g_root, 0.0, -g_pi * side / 2.0, 0.0, turn_time, 0.0, ANIM_FUNC_LINEAR, 0);
		}
	}
	// It stays there, faster and faster
	for(point = 0; point < 20; point++) {
		sleep;

		while(ANIM_DONE != AnimGetState(g_root, ANIM_ROTATE)) {
			wait_ms(20);
		}

		side++;
		if(side >= SIDE_MAX) {
			side = 0;
		}
		AnimRotate(g_root, 0.0, -g_pi * side / 2.0, 0.0, turn_time, 0.0, ANIM_FUNC_LINEAR, 0);

		turn_time = turn_time - turn_time / 20.0;
	}

	while(ANIM_DONE != AnimGetState(g_root, ANIM_ROTATE)) {
		sleep;
		wait_ms(20);
	}
	// The logo in its place
	Show(g_logo);
	Hide(g_cube);
	Hide(g_front);

	sleep;
	wait_ms(2000); // for two seconds

	Hide(g_logo);
	Destroy(g_root);
}

// Tried up to three times, then the texture of the grid
/* @line 126 */
load_texture(&texture, url[])
{
	if(0 == strlen(url)) {
		return;
	}
	new path[64];
	sprintf(path, url); // NOTE: bug: url is the format: the copy ends at a %
	new tries;

	while(0 == texture)
	{
		if(tries == 3) {
			break;
		}

		imgDecStart(path, 0, 0, -1, 100, 0);


		new status = imgDecSync(); // one image at a time

		while(IMG_BUSY == status)
		{
			status = imgDecSync();
			sleep;
		}

		texture = imgTexID();
		tries++;
	}
	// Not found
	if(tries == 3) // NOTE: bug: the third try is lost even when it works
	{
		texture = 0; // redundant as written
		texture = imgGetResource(RES_GRID);
	}
	else {
		imgKeepTex(texture); // else the next image takes its place
	}
	return;
}
