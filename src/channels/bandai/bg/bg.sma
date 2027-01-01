// bg/bg.bnx: Small 1.8.4, sc -d1 -t0 -\ -C+ -P+ -;+ KIT=5
// The channel of 2002 (bg/bg.xml): rings of triangles, whose corners are the items

#include <bn>
#include "pad.inc"
#include "focus.inc"
#include "download.inc"

// What is on the screen
const STATUS_TOP = 0; // one ring
const STATUS_RINGS = 1; // three rings, one above the other
const STATUS_CHANNEL_TEXT = 2;
const STATUS_INFO_TEXT = 3;
const STATUS_COVERS = 4; // the covers of the games
const STATUS_DETAILS = 5; // the texts of a game
const STATUS_NEWS_TEXT = 6;

const RING_MAX = 3;
const ITEM_MAX = 3;
const COVER_MAX = 5;
const TUNNEL_MAX = 10;
const SPARK_MAX = 3;
const PLACE_MAX = 6;

const SE_COVER = 32; // of the system: to another cover

new g_with_logo = 1; // the logo of BANDAI, first
new g_with_zoom = 1; // R1 on the covers
new g_enabled[RING_MAX][ITEM_MAX] = {{1, 1, 1}, {1, 1}, {1, 1, 1}};
public APP_STATUS; // STATUS_*
new g_zooming;
new g_world;
new g_rings_root;
new g_rings[RING_MAX];
new g_triangles[RING_MAX];
new g_corners[RING_MAX][ITEM_MAX];
new g_small_triangle; // where the camera goes in, never seen
new g_small_corners[ITEM_MAX];
new g_triangle_texture;
new g_corner_texture;
new g_labels[RING_MAX][ITEM_MAX];
new g_top_labels[ITEM_MAX][2]; // two lines
new g_focus;
new g_glow; // of the ring with the focus
new g_small_glow; // never seen
new g_glow_texture;
new g_small_glow_texture;
new g_ring = 1;
new g_top_item;
new g_ring_items[RING_MAX];
new g_small_item; // always 0
new g_busy;
new g_camera_time = 1; // in units of 30 steps, half a second
new g_camera_target;
new Float:g_cover_time = 80.0; // of a move of the covers
new g_sway_up = 1;
new g_turn_up = 1;
new g_cancel_time; // of the last cross
new g_text;
new g_info_text;
new g_covers[COVER_MAX];
new g_cover_textures[COVER_MAX];
new g_title;
new g_title1;
new g_title2;
new g_data_text;
new g_comment_text;
new g_copyright_text;
new g_first_cover;
new g_last_cover = 4;
new Float:g_cover_widths[COVER_MAX];
new Float:g_cover_heights[COVER_MAX];
new g_right_arrow;
new g_left_arrow;
new g_text_scrolls;
new g_sky;
new g_bandai_logo;
new g_channel_logo;
new g_bandai_logo_texture;
new g_channel_logo_texture;
new g_value[32];
new g_comment_arg[32];
new g_text_arg[32];
new g_url[64];
new g_key[16]; // of the list: "game", "ps2_", ...
new g_tunnel;
new g_tunnel_scale;
new g_tunnel_center;
new g_tunnel_nulls[TUNNEL_MAX];
new g_tunnel_on;
new g_tunnel_start;
new g_tunnel_rings[TUNNEL_MAX];
new Float:g_tunnel_time = 30000.0; // of a ring to become the next one
new g_tunnel_times[TUNNEL_MAX]; // not read
new g_tunnel_loop = 1;
new g_sparks[SPARK_MAX];
new g_spark_textures[SPARK_MAX];
new Float:g_spark_x[PLACE_MAX] = {0.0, 155.0, 310.0, 450.0, 570.0, 640.0}; // where they start
new Float:g_spark_y[PLACE_MAX] = {15.0, 0.0, 0.0, 0.0, 0.0, 15.0};
new Float:g_spark_to_x[PLACE_MAX] = {125.0, 185.0, 235.0, 280.0, 325.0, 360.0}; // and where they go
new Float:g_spark_colors[PLACE_MAX * 3] = {
	0.9, 0.9, 0.9, 0.91, 0.0, 0.1, 0.05, 0.86, 0.26, 0.04, 0.73, 0.87, 0.96, 0.9, 0.6, 1.0, 0.46, 0.05
};
new g_spark_chance = 1000; // of each spark: two frames in so many
new g_hour;
new g_minute;
new g_second;
new Float:g_more_red; // of the sky, in the evening
new Float:g_more_green;
new g_last_second;
new g_cover; // always 0 here

#include "menu.inc"

/* @line 306 */
main()
{
	SetSystemParam(SYS_PADHELP, 0);


	SetSystemParam(SYS_FGBAR_ALPHA, 210);


	g_sky = CreatePlane(Disp2D(0));
	SetColor(g_sky, 0.0, 0.0, 0.0, 0.0);
	SetScale(g_sky, 640.0, 448.0, 1.0); // the whole screen
	SetPos(g_sky, 320.0, 224.0, 0.0, 0);
	SetOptionI(g_sky, TAG("ZSRT"), ZSORT_BACKGROUND);

	new url[256];
	new found = get_tag_attr("IMG", "background", "src", url, 256);
	assert found;

	new texture;
	load_texture(texture, url);
	SetTexture(g_sky, texture, 0);


	new floor; // a black strip for the help of the pad
	floor = CreatePlane(Disp2D(0));
	SetColor(floor, 0.0, 0.0, 0.0, 1.0);
	SetScale(floor, 640.0, 60.0, 1.0);
	SetPos(floor, 320.0, 418.0, -1.0, 0);

	// Rings, one inside the other, that come nearer
	g_tunnel = CreateNull(Disp2D(0));
	SetScale(g_tunnel, 1.0, 1.0, 1.0);
	SetPos(g_tunnel, 450.0, 360.0, 0.0, 0);


	g_tunnel_scale = CreateNull(g_tunnel);
	SetScale(g_tunnel_scale, 1.0, 1.0, 1.0);
	SetPos(g_tunnel_scale, 0.0, 0.0, 0.0, 0);
	SetRot(g_tunnel_scale, 90.0 * -g_pi / 180.0, 20.0 * g_pi / 180.0, 0.0, 0, 0);


	g_tunnel_center = CreateNull(g_tunnel_scale);
	SetScale(g_tunnel_center, 1.0, 0.7, 1.0);
	SetPos(g_tunnel_center, 0.0, 0.0, 0.0, 0);



	new ring_url[256];
	new ring_found = get_tag_attr("IMG", "ring", "src", ring_url, 256);
	assert ring_found;
	new ring_texture;
	load_texture(ring_texture, ring_url);

	// Each 1.3 times the one before
	for(new i; i < TUNNEL_MAX; i++)
	{
		new Float:ratio = 1.0;

		for(new j; j < i; j++) { ratio = 1.3 * ratio; }

		new Float:size = 80.0 * ratio;
		new Float:x = -1.0 * (size - size / 1.3 - 2.0);

		g_tunnel_nulls[i] = CreateNull(g_tunnel_center);
		g_tunnel_rings[i] = CreatePlane(g_tunnel_nulls[i]);
		SetColor(g_tunnel_rings[i], 1.0, 1.0, 1.0, 0.0);
		SetScale(g_tunnel_rings[i], size, size, 1.0);
		SetPos(g_tunnel_rings[i], x, 0.0, -float(i), 0);
		SetTexture(g_tunnel_rings[i], ring_texture, 0);
	}

	// Dots of light that go to the middle
	for(new i; i < SPARK_MAX; i++) {
		g_sparks[i] = CreatePlane(Disp2D(0));
		SetColor(g_sparks[i], 1.0, 1.0, 1.0, 0.0);
		SetScale(g_sparks[i], 40.0, 40.0, 1.0);
		SetPos(g_sparks[i], 0.0, -100.0, 0.0, 0);
		g_spark_textures[i] = imgGetResource(RES_DOT);
		SetOptionI(g_sparks[i], TAG("ALPH"), BLEND_ADD);
		SetTexture(g_sparks[i], g_spark_textures[i], 0);
	}


	new self = Self();

	// Not seen yet
	g_focus = create_focus("focus");
	SetColor(g_focus, 0.0, 0.0, 0.0, 0.0);


	g_world = CreateNull(self);

	// The rings lie flat
	g_rings_root = CreateNull(g_world);
	SetRot(g_rings_root, -g_pi / 2.0, 0.0, 0.0, 0, 0);

	// The camera looks at it
	g_camera_target = CreatePlane(g_world);
	SetPos(g_camera_target, 200.0, 0.0, 0.0, 0);

	SetColor(g_camera_target, 0.0, 0.0, 0.0, 0.0);
	new camera = Camera(0);
	SetPos(camera, 600.0, 2000.0, 2400.0, 0);
	LookAt(camera, g_camera_target, 0.0, 0.0, 0.0, 0, 0.0, 0.0, 0.0);


	create_menu();
	play_opening();
	g_cancel_time = tickcount();
	{



		new Float:x = 720.0;
		new Float:y = -420.0;

		// On the first corner of the ring
		g_small_triangle = CreatePlane(g_rings_root);
		SetPos(g_small_triangle, x, y, 0.0, 0);
		SetScale(g_small_triangle, 220.69, 220.69, 1.0);
		SetColor(g_small_triangle, 1.0, 1.0, 1.0, 0.0);
		SetOptionI(g_small_triangle, TAG("ALPH"), BLEND_ADD);
		SetTexture(g_small_triangle, g_triangle_texture, 0);


		for(new i; i < ITEM_MAX; i++) {
			g_small_corners[i] = CreatePlane(g_small_triangle);
			SetScale(g_small_corners[i], 0.1, 0.1, 1.0);
			SetColor(g_small_corners[i], 0.7, 0.7, 0.7, 0.0);
			SetOptionI(g_small_corners[i], TAG("ALPH"), BLEND_ADD);
			SetTexture(g_small_corners[i], g_corner_texture, 0);
		}

		SetPos(g_small_corners[0], 0.285, -0.163, 0.0, 0);
		SetPos(g_small_corners[1], 0.0, 0.329, 0.0, 0);
		SetPos(g_small_corners[2], -0.285, -0.165, 0.0, 0);
	}




	for(;;) {
		new msg;
		// Back from the downloads
		while(RecvMessage(msg)) {
			if(msg == TAG("DFIN"))
			{

				g_busy = 0;
				remove_cover();
			}
		}



		if(APP_STATUS == STATUS_DETAILS || APP_STATUS == STATUS_INFO_TEXT || APP_STATUS == STATUS_CHANNEL_TEXT)
		{

			SetSystemParam(SYS_PADHELP, PADHELP_CROSS);
		} else {
			SetSystemParam(SYS_PADHELP, PADHELP_CIRCLE | PADHELP_CROSS);
		}
		// What moves by itself
		move_sky();


		sway_rings();
		turn_rings();


		new key = -1;
		new held, pressed;

		PadState(held, pressed);
		// Not while something moves
		if(!g_busy) {
			key = get_key();
		}














































		if(pressed & PAD_CIRCLE) {
			push_circle();
		} else if(pressed & PAD_CROSS) {
			if(push_cross())
			{
				// Out of the channel
				load_top_menu();
			}
		}
		else if(key == KEY_DOWN) { push_down(); }
		else if(key == KEY_UP) { push_up(); }
		else if(key == KEY_LEFT) { push_left(); }
		else if(key == KEY_RIGHT) { push_right(); }

		// R1 brings the cover in the middle nearer, while it is held
		if(g_with_zoom) {
			if(APP_STATUS == STATUS_COVERS) {
				new Float:z, Float:y, Float:x;

				if(pressed & PAD_R1) {
					if(!g_zooming) {
						g_zooming = 1;
					}
				}
				else if(held & PAD_R1) {
					if(!g_zooming) { g_zooming = 1; }

					GetPos(g_covers[2], x, y, z, 0);
					if(z < 250.0) {
						z = 10.0 + z;
						SetPos(g_covers[2], x, y, z, 0);
					}
				} else if(g_zooming) { // then it goes back
					GetPos(g_covers[2], x, y, z, 0);
					z = z - 20.0;
					if(z <= 0.0) {
						SetPos(g_covers[2], x, y, 0.0, 0);
						g_zooming = 0;
					} else {
						SetPos(g_covers[2], x, y, z, 0);
					}
				}
			}
			else if(g_zooming) {
				g_zooming = 0;
			}
		}















		sleep;
	}

	return;
}

/* @line 601 */
create_menu()
{
	get_tag_attr("IMG", "triangle_home", "src", g_url, 64);
	load_texture(g_triangle_texture, g_url);

	get_tag_attr("IMG", "triangle", "src", g_url, 64);
	load_texture(g_corner_texture, g_url);
	{
		new layer = -1;
		// A ring: a triangle and its corners
		for(new ring; ring < RING_MAX; ring++) {
			layer = 0;

			g_rings[ring] = CreateNull(g_rings_root);


			g_triangles[ring] = CreatePlane(g_rings[ring]);
			SetScale(g_triangles[ring], 2560.0, 2560.0, 1.0);
			SetPos(g_triangles[ring], 0.0, 0.0, -130.0 * float(layer), 0);
			SetColor(g_triangles[ring], 1.0, 1.0, 1.0, 0.0);
			SetTexture(g_triangles[ring], g_triangle_texture, 0);


			for(new i; i < ITEM_MAX; i++) {
				g_corners[ring][i] = CreatePlane(g_rings[ring]);
				SetScale(g_corners[ring][i], 220.69, 220.69, 1.0);
				SetColor(g_corners[ring][i], 1.0, 1.0, 1.0, 0.0);
				SetTexture(g_corners[ring][i], g_corner_texture, 0);
			}
			// Right, behind, left
			SetPos(g_corners[ring][0], 720.0, -420.0, -130.0 * float(layer), 0);
			SetPos(g_corners[ring][1], 0.0, 840.0, -130.0 * float(layer), 0);
			SetPos(g_corners[ring][2], -720.0, -420.0, -130.0 * float(layer++), 0);
		}
	}


	// The light around the ring with the focus
	get_tag_attr("IMG", "triangle_glow", "src", g_url, 64);
	load_texture(g_glow_texture, g_url);
	g_glow = CreatePlane(g_rings_root);
	SetScale(g_glow, 2560.0, 2560.0, 1.0);
	SetColor(g_glow, 1.0, 1.0, 1.0, 0.0);
	SetOptionI(g_glow, TAG("ALPH"), BLEND_ADD);
	SetTexture(g_glow, g_glow_texture, 0);

	get_tag_attr("IMG", "small_triangle_glow", "src", g_url, 64);
	load_texture(g_small_glow_texture, g_url);
	g_small_glow = CreatePlane(g_rings_root); // and the one of the small triangle
	SetScale(g_small_glow, 25.6, 25.6, 1.0);
	SetColor(g_small_glow, 1.0, 0.0, 0.0, 0.0);
	SetOptionI(g_small_glow, TAG("ALPH"), BLEND_ADD);
	SetTexture(g_small_glow, g_small_glow_texture, 0);


	// The logos
	g_bandai_logo = CreatePlane(Disp2D(0));
	get_tag_attr("IMG", "bandai_logo", "src", g_url, 64);
	load_texture(g_bandai_logo_texture, g_url);
	SetScale(g_bandai_logo, 59.0, 53.0, 1.0);
	SetPos(g_bandai_logo, 320.0, 224.0, 0.0, 0);
	SetColor(g_bandai_logo, 1.0, 1.0, 1.0, 0.0);
	SetTexture(g_bandai_logo, g_bandai_logo_texture, 0);


	g_channel_logo = CreatePlane(Disp2D(0));
	SetPos(g_channel_logo, 30.0 + 67.0, 80.0, 0.0, 0);
	SetScale(g_channel_logo, 155.0, 26.0, 1.0);
	SetColor(g_channel_logo, 1.0, 1.0, 1.0, 0.0);
	new url[128];
	get_tag_attr("IMG", "channel_logo", "src", url, 128);
	load_texture(g_channel_logo_texture, url);
	SetTexture(g_channel_logo, g_channel_logo_texture, 0);

	// The names of the single ring, on two lines
	for(new i; i < ITEM_MAX; i++) {
		for(new j; j < 2; j++) {
			new id[16];

			sprintf(id, "label%d%d", i, j);
			get_tag_attr("TEXT", id, "value", g_value, 32);
			g_top_labels[i][j] = CreateLabel(Disp2D(0));
			SetOptionS(g_top_labels[i][j], TAG("UTF8"), g_value);

			if(i < 2) {
				SetOptionI(g_top_labels[i][j], TAG("HALN"), ALIGN_LEFT);
			} else
				SetOptionI(g_top_labels[i][j], TAG("HALN"), ALIGN_RIGHT);
			SetOptionI(g_top_labels[i][j], TAG("FSIZ"), 20);
			SetColor(g_top_labels[i][j], 0.0, 0.0, 0.0, 0.0);
		}
	}
	// The names of the three rings
	for(new ring; ring < RING_MAX; ring++) {
		for(new i; i < ITEM_MAX; i++) {
			new id[16];

			sprintf(id, "label%d-%d", ring, i);
			get_tag_attr("TEXT", id, "value", g_value, 32);
			g_labels[ring][i] = CreateLabel(Disp2D(0));
			SetOptionS(g_labels[ring][i], TAG("UTF8"), g_value);




			SetOptionI(g_labels[ring][i], TAG("HALN"), ALIGN_LEFT);
			SetOptionI(g_labels[ring][i], TAG("FSIZ"), 15);
			SetColor(g_labels[ring][i], 0.0, 0.0, 0.0, 0.0);
		}
	}
}

// A triangle comes down, turning, and becomes the ring of the menu; circle skips it
/* @line 718 */
play_opening()
{
	new root = CreateNull(g_rings_root);
	SetPos(root, 0.0, 0.0, 5000.0, 0);

	new triangle = CreatePlane(root); // like the ring of the menu
	SetScale(triangle, 2560.0, 2560.0, 1.0);
	SetPos(triangle, 0.0, 0.0, 0.0, 0);
	SetColor(triangle, 1.0, 1.0, 1.0, 0.0);
	SetTexture(triangle, g_triangle_texture, 0);


	new corners[3];

	for(new i; i < 3; i++)
	{
		corners[i] = CreatePlane(root);
		SetScale(corners[i], 220.69, 220.69, 1.0);
		SetColor(corners[i], 1.0, 1.0, 1.0, 0.0);
		SetTexture(corners[i], g_corner_texture, 0);
	}

	SetPos(corners[0], 720.0, -420.0, 0.0, 0);
	SetPos(corners[1], 0.0, 840.0, 0.0, 0);
	SetPos(corners[2], -720.0, -420.0, 0.0, 0);
	// The logo comes and goes
	if(g_with_logo) {
		AnimColor(g_bandai_logo, 1.0, 1.0, 1.0, 1.0, 1000.0, 0.0, ANIM_FUNC_LINEAR);
		while(ANIM_DONE != AnimGetState(g_bandai_logo, ANIM_COLOR)) { wait_ms(50); }

		AnimColor(g_bandai_logo, 1.0, 1.0, 1.0, 0.0, 1000.0, 2000.0, ANIM_FUNC_LINEAR);
		while(ANIM_DONE != AnimGetState(g_bandai_logo, ANIM_COLOR)) { wait_ms(50); }

	}

	new seconds = 5; // of 30 steps, but each is one frame: half of it
	new frames = seconds * 30;
	new Float:from_z = 130.0 * float(seconds - 1);
	new Float:to_z = -130.0;
	new Float:z, Float:last_z = from_z;
	new Float:angle;



	AnimColor(triangle, 1.0, 1.0, 1.0, 0.8, 2000.0, 0.0, ANIM_FUNC_LINEAR);
	AnimColor(corners[0], 1.0, 1.0, 1.0, 0.8, 2000.0, 0.0, ANIM_FUNC_LINEAR);
	AnimColor(corners[1], 1.0, 1.0, 1.0, 0.8, 2000.0, 0.0, ANIM_FUNC_LINEAR);
	AnimColor(corners[2], 1.0, 1.0, 1.0, 0.8, 2000.0, 0.0, ANIM_FUNC_LINEAR);
	// Circle skips it
	SetSystemParam(SYS_PADHELP, PADHELP_CIRCLE);

	for(new frame, arrived; frame <= frames; frame++) {
		new key = -1; // redundant as written
		key = get_key();

		move_sky();
		// The ring at once
		if(key == KEY_CIRCLE)
		{
			sndSePlay(SE_DECIDE);
			SetColor(g_triangles[0], 0.0, 0.0, 0.0, 0.0);
			SetColor(g_corners[0][0], 0.0, 0.0, 0.0, 0.0);
			SetColor(g_corners[0][1], 0.0, 0.0, 0.0, 0.0);
			SetColor(g_corners[0][2], 0.0, 0.0, 0.0, 0.0);
			SetColor(g_triangles[1], 1.0, 1.0, 1.0, 0.8);
			SetColor(g_corners[1][0], 1.0, 1.0, 1.0, 0.8);
			SetColor(g_corners[1][1], 1.0, 1.0, 1.0, 0.8);
			SetColor(g_corners[1][2], 1.0, 1.0, 1.0, 0.8);
			SetColor(g_triangles[2], 0.0, 0.0, 0.0, 0.0);
			SetColor(g_corners[2][0], 0.0, 0.0, 0.0, 0.0);
			SetColor(g_corners[2][1], 0.0, 0.0, 0.0, 0.0);
			SetColor(g_corners[2][2], 0.0, 0.0, 0.0, 0.0);
			SetColor(triangle, 0.0, 0.0, 0.0, 0.0);
			SetColor(corners[0], 0.0, 0.0, 0.0, 0.0);
			SetColor(corners[1], 0.0, 0.0, 0.0, 0.0);
			SetColor(corners[2], 0.0, 0.0, 0.0, 0.0);


			g_busy = 1;
			break;
		}
		// Down, and four degrees of turn
		z = from_z + (to_z - from_z) * float(frame) / float(frames);
		if(0 == arrived) {
			SetPos(root, 0.0, 0.0, z, 0);

			GetRot(root, _, _, angle, 0, 0);
			angle = angle + 120.0 * (2.0 * g_pi) / 360.0 / 30.0;
			if(angle > g_pi) { angle = angle - 2.0 * g_pi; }
			SetRot(root, 0.0, 0.0, angle, 0, 0);
		}





















		// Arrived: the ring takes its place
		if(last_z > 0 && z <= 0) {
			arrived = 1;
			sndSePlay(SE_DECIDE);
			SetColor(g_triangles[0], 0.0, 0.0, 0.0, 0.0);
			SetColor(g_corners[0][0], 0.0, 0.0, 0.0, 0.0);
			SetColor(g_corners[0][1], 0.0, 0.0, 0.0, 0.0);
			SetColor(g_corners[0][2], 0.0, 0.0, 0.0, 0.0);
			SetColor(g_triangles[1], 1.0, 1.0, 1.0, 0.8);
			SetColor(g_corners[1][0], 1.0, 1.0, 1.0, 0.8);
			SetColor(g_corners[1][1], 1.0, 1.0, 1.0, 0.8);
			SetColor(g_corners[1][2], 1.0, 1.0, 1.0, 0.8);
			SetColor(g_triangles[2], 0.0, 0.0, 0.0, 0.0);
			SetColor(g_corners[2][0], 0.0, 0.0, 0.0, 0.0);
			SetColor(g_corners[2][1], 0.0, 0.0, 0.0, 0.0);
			SetColor(g_corners[2][2], 0.0, 0.0, 0.0, 0.0);
			SetColor(triangle, 0.0, 0.0, 0.0, 0.0);
			SetColor(corners[0], 0.0, 0.0, 0.0, 0.0);
			SetColor(corners[1], 0.0, 0.0, 0.0, 0.0);
			SetColor(corners[2], 0.0, 0.0, 0.0, 0.0);
		}











		last_z = z;
		wait_ms(33);
	}
	// The menu appears
	Destroy(root);



	g_tunnel_start = 1;


	AnimColor(g_channel_logo, 1.0, 1.0, 1.0, 1.0, 1000.0, 0.0, ANIM_FUNC_LINEAR);





















	new row = -1; // the names around the ring

	for(new i; i < RING_MAX; i++) {
		SetPos(g_labels[i][0], 430.0, 300.0 + 25.0 * row, 0.0, 0);
		SetScale(g_labels[i][0], 1.2, 1.2, 1.0);
		SetPos(g_labels[i][1], 345.0, 150.0 + 15.0 * row, 0.0, 0);
		SetScale(g_labels[i][1], 0.6, 0.6, 1.0);
		SetPos(g_labels[i][2], 130.0, 255.0 + 20.0 * row, 0.0, 0);
		SetScale(g_labels[i][2], 0.8, 0.8, 1.0);
		row++;
	}



















	// The item with the focus is the largest
	SetPos(g_top_labels[0][0], 430.0, 300.0, 0.0, 0);
	SetScale(g_top_labels[0][0], 1.2, 1.2, 1.0);
	SetPos(g_top_labels[0][1], 430.0, 300.0 + 25.0, 0.0, 0);
	SetScale(g_top_labels[0][1], 1.2, 1.2, 1.0);

	SetPos(g_top_labels[1][0], 345.0, 150.0, 0.0, 0);
	SetScale(g_top_labels[1][0], 0.6, 0.6, 1.0);
	SetPos(g_top_labels[1][1], 345.0, 150.0 + 15.0, 0.0, 0);
	SetScale(g_top_labels[1][1], 0.6, 0.6, 1.0);

	SetPos(g_top_labels[2][0], 130.0, 255.0, 0.0, 0);
	SetScale(g_top_labels[2][0], 0.8, 0.8, 1.0);
	SetPos(g_top_labels[2][1], 130.0, 255.0 + 20.0, 0.0, 0);
	SetScale(g_top_labels[2][1], 0.8, 0.8, 1.0);

	AnimColor(g_top_labels[0][0], 0.7843, 0.7843, 0.7843, 1.0, 1000.0, 0.0, ANIM_FUNC_LINEAR);
	AnimColor(g_top_labels[0][1], 0.7843, 0.7843, 0.7843, 1.0, 1000.0, 0.0, ANIM_FUNC_LINEAR);
	AnimColor(g_top_labels[1][0], 0.7843, 0.7843, 0.7843, 0.35, 1000.0, 0.0, ANIM_FUNC_LINEAR);
	AnimColor(g_top_labels[1][1], 0.7843, 0.7843, 0.7843, 0.35, 1000.0, 0.0, ANIM_FUNC_LINEAR);
	AnimColor(g_top_labels[2][0], 0.7843, 0.7843, 0.7843, 0.5, 1000.0, 0.0, ANIM_FUNC_LINEAR);
	AnimColor(g_top_labels[2][1], 0.7843, 0.7843, 0.7843, 0.5, 1000.0, 0.0, ANIM_FUNC_LINEAR);

	// Then small, down on the right
	while(ANIM_DONE != AnimGetState(g_bandai_logo, ANIM_COLOR)) { wait_ms(50); }


	SetScale(g_bandai_logo, 37.0, 33.0, 1.0);
	SetPos(g_bandai_logo, 593.0, 367.0, 0.0, 0);
	AnimColor(g_bandai_logo, 1.0, 1.0, 1.0, 1.0, 1000.0, 0.0, ANIM_FUNC_LINEAR);
	SetTexture(g_bandai_logo, g_bandai_logo_texture, 0);

	AnimColor(g_glow, 1.0, 1.0, 1.0, 1.0, 1000.0, 0.0, ANIM_FUNC_LINEAR);


	g_busy = 0;
}

// Out of the channel
/* @line 968 */
close_menu()
{
	SetSystemParam(SYS_PADHELP, 0);

	// No names
	for(new ring; ring < RING_MAX; ring++) {
		for(new i; i < ITEM_MAX; i++) {
			AnimColor(g_labels[ring][i], 0.7843, 0.7843, 0.7843, 0.0, 2000.0, 0.0, ANIM_FUNC_LINEAR);
		}
	}



	AnimColor(g_channel_logo, 1.0, 1.0, 1.0, 0.0, 2000.0, 0.0, ANIM_FUNC_LINEAR);


	AnimColor(g_bandai_logo, 1.0, 1.0, 1.0, 0.0, 2000.0, 0.0, ANIM_FUNC_LINEAR);


	AnimColor(g_glow, 1.0, 1.0, 1.0, 0.0, 2000.0, 0.0, ANIM_FUNC_LINEAR);

	// The rings fall away
	sndSePlay(SE_ICON_MOVE);
	AnimMoveLine(g_world, 0.0, -4000.0, -4000.0, 2000.0, 0.0, ANIM_FUNC_LINEAR);
	AnimMoveLine(Camera(0), 0.0, 1500.0, 0.0, 2000.0, 0.0, ANIM_FUNC_FASTER);
	AnimScale(g_world, 0.0, 0.0, 0.0, 1500.0, 0.0, ANIM_FUNC_LINEAR);

	AnimColor(g_triangles[0], 1.0, 1.0, 1.0, 0.0, 2000.0, 0.0, ANIM_FUNC_LINEAR);
	AnimColor(g_corners[0][0], 1.0, 1.0, 1.0, 0.0, 2000.0, 0.0, ANIM_FUNC_LINEAR);
	AnimColor(g_corners[0][1], 1.0, 1.0, 1.0, 0.0, 2000.0, 0.0, ANIM_FUNC_LINEAR);
	AnimColor(g_corners[0][2], 1.0, 1.0, 1.0, 0.0, 2000.0, 0.0, ANIM_FUNC_LINEAR);
	AnimColor(g_triangles[1], 1.0, 1.0, 1.0, 0.0, 2000.0, 0.0, ANIM_FUNC_LINEAR);
	AnimColor(g_corners[1][0], 1.0, 1.0, 1.0, 0.0, 2000.0, 0.0, ANIM_FUNC_LINEAR);
	AnimColor(g_corners[1][1], 1.0, 1.0, 1.0, 0.0, 2000.0, 0.0, ANIM_FUNC_LINEAR);
	AnimColor(g_corners[1][2], 1.0, 1.0, 1.0, 0.0, 2000.0, 0.0, ANIM_FUNC_LINEAR);
	AnimColor(g_triangles[2], 1.0, 1.0, 1.0, 0.0, 2000.0, 0.0, ANIM_FUNC_LINEAR);
	AnimColor(g_corners[2][0], 1.0, 1.0, 1.0, 0.0, 2000.0, 0.0, ANIM_FUNC_LINEAR);
	AnimColor(g_corners[2][1], 1.0, 1.0, 1.0, 0.0, 2000.0, 0.0, ANIM_FUNC_LINEAR);
	AnimColor(g_corners[2][2], 1.0, 1.0, 1.0, 0.0, 2000.0, 0.0, ANIM_FUNC_LINEAR);

	// And the tunnel fades
	for(new i; i < TUNNEL_MAX; i++) {
		AnimColor(g_tunnel_rings[i], 1.0, 1.0, 1.0, 0.0, 2000.0, 0.0, ANIM_FUNC_LINEAR);
	}
	g_tunnel_loop = 0;


	new frames = 120; // two seconds, turning
	new Float:angle;

	for(new i; i < frames; i++)
	{
		GetRot(g_world, _, angle, _, 0, 0);
		angle = angle + 2.0 * g_pi * (1.5 / 360.0);


		if(angle > g_pi) {
			angle = angle - 2.0 * g_pi;
		}
		SetRot(g_world, 0.0, angle, 0.0, 0, 0);

		wait_ms(33);
	}

	// The last corner
	while(ANIM_DONE != AnimGetState(g_corners[2][2], ANIM_COLOR)) {
		wait_ms(50);
	}
}

// At every frame: the tunnel, the sparks, and the color of the hour
/* @line 1042 */
move_sky()
{
	if(g_tunnel_on)
	{
		if(g_tunnel_loop && ANIM_DONE == AnimGetState(g_tunnel_scale, ANIM_SCALE))
		{
			// Every ring again where it was
			SetScale(g_tunnel_scale, 1.0, 1.0, 1.0);
			SetColor(g_tunnel_rings[0], 1.0, 1.0, 1.0, 0.0);

			for(new i; i < TUNNEL_MAX; i++)
			{

				new Float:ratio = 1.0;

				for(new j; j < i; j++) {
					ratio = 1.3 * ratio;
				}
				new Float:size = 80.0 * ratio;
				new Float:x = -1.0 * (size - size / 1.3 - 2.0);

				if(0 != i) {
					SetColor(g_tunnel_rings[i], 1.0, 1.0, 1.0, 1.0 - 0.1 * float(i));
				}
				SetPos(g_tunnel_rings[i], x, 0.0, -float(i), 0);
			}

			// Each one becomes the next one
			AnimScale(g_tunnel_scale, 1.3, 1.3, 1.0, g_tunnel_time, 0.0, ANIM_FUNC_LINEAR);
			AnimColor(g_tunnel_rings[0], 1.0, 1.0, 1.0, 1.0, g_tunnel_time, 0.0, ANIM_FUNC_LINEAR);
			g_tunnel_times[0] = tickcount();

			for(new i; i < 9; i++)
			{

				new Float:ratio = 1.0;

				for(new j; j < i; j++) {
					ratio = 1.3 * ratio;
				}
				new Float:size = 80.0 * ratio;
				new Float:x = -1.0 * (size - size / 1.3 - 2.0);

				if(0 != i)
				{
					AnimColor(g_tunnel_rings[i], 1.0, 1.0, 1.0, 1.0 - 0.1 * float(i + 1), g_tunnel_time, 0.0, ANIM_FUNC_LINEAR);
					g_tunnel_times[i] = tickcount();
				}

				AnimMoveLine(g_tunnel_rings[i], x, 0.0, -float(i + 1), g_tunnel_time, 0.0, ANIM_FUNC_LINEAR);
			}
			// The largest one goes away
			AnimColor(g_tunnel_rings[9], 1.0, 1.0, 1.0, 0.0, g_tunnel_time, 0.0, ANIM_FUNC_LINEAR);
			g_tunnel_times[9] = tickcount();
		}


		for(new i; i < SPARK_MAX; i++)
		{
			new chance = random(g_spark_chance + 1); // 0 and g_spark_chance start it

			if(0 == chance % g_spark_chance && ANIM_DONE == AnimGetState(g_sparks[i], ANIM_MOVE))
			{
				new place = random(7) % 6;
				new color = random(7) % 6;

				new Float:time = 500.0 + float(random(501));
				// From the border of the screen to the middle
				SetScale(g_sparks[i], 40.0, 40.0, 1.0);
				SetPos(g_sparks[i], g_spark_x[place], g_spark_y[place], 0.0, 0);
				SetColor(g_sparks[i], g_spark_colors[color * 3], g_spark_colors[color * 3 + 1], g_spark_colors[color * 3 + 2], 0.5);
				AnimScale(g_sparks[i], 1.0, 1.0, 1.0, time, 0.0, ANIM_FUNC_SLOWER);
				AnimMoveLine(g_sparks[i], g_spark_to_x[place], 120.0, 0.0, time, 0.0, ANIM_FUNC_SLOWER);
				AnimColor(g_sparks[i], g_spark_colors[color * 3], g_spark_colors[color * 3 + 1],
						g_spark_colors[color * 3 + 2], 0.0, time, 0.0, ANIM_FUNC_SLOWER);
			}
		}
	}


	else if(g_tunnel_start)
	{
		g_tunnel_start = 0; // the first time: the sky and the rings appear

		new Float:r, Float:g, Float:b;
		GetColor(g_sky, r, g, b);
		AnimColor(g_sky, r, g, b, 1.0, 2000.0, 0.0, ANIM_FUNC_LINEAR);

		SetColor(g_tunnel_rings[0], 1.0, 1.0, 1.0, 0.0);

		for(new i = 1; i < TUNNEL_MAX; i++) {
			AnimColor(g_tunnel_rings[i], 1.0, 1.0, 1.0, 1.0 - 0.1 * float(i), 2000.0, 0.0, ANIM_FUNC_LINEAR);
		}
		for(new i; i < SPARK_MAX; i++) {
			AnimColor(g_sparks[i], 1.0, 1.0, 1.0, 1.0, 2000.0, 0.0, ANIM_FUNC_LINEAR);
		}
		while(ANIM_DONE != AnimGetState(g_sky, ANIM_COLOR)) { // the menu waits too
			wait_ms(50);
		}
		g_tunnel_on = 1;
	}






	// The color of the sky follows the clock
	time(g_hour, g_minute, g_second);

	new Float:alpha;

	if(g_tunnel_on) {
		alpha = 1.0;
	}





	if(g_last_second != g_second)
	{


		// Two hours late
		g_hour = g_hour - 2;

		if(g_hour < 0) {
			g_hour = g_hour + 24;
		}

		new Float:seconds = 3600.0 * float(g_hour) + 60.0 * float(g_minute) + float(g_second);



		// Orange, more and more
		if(15 <= g_hour && g_hour <= 16)
		{

			SetColor(g_sky, 1.1 + g_more_red - seconds / 86400.0, 1.1 + g_more_green - seconds / 86400.0,
					1.1 - seconds / 86400.0, alpha);
			if(g_last_second != g_second) // redundant as written
			{
				g_more_red = 0.2 / 3600.0 * (seconds - 15.0 * 3600.0);
				g_more_green = 0.025 / 3600.0 * (seconds - 15.0 * 3600.0);
			}
		}


		else if(g_hour == 17) // then less and less
		{

			SetColor(g_sky, 1.1 + g_more_red - seconds / 86400.0, 1.1 + g_more_green - seconds / 86400.0,
					1.1 - seconds / 86400.0, alpha);
			if(g_last_second != g_second) // redundant as written
			{

				g_more_red = 0.4 - 0.4 / 3600.0 * (seconds - 17.0 * 3600.0);
				clamp(g_more_red, 0, 1.0); // not read
				g_more_green = 0.05 - 0.05 / 3600.0 * (seconds - 17.0 * 3600.0);
				clamp(g_more_green, 0, 1.0); // not read
			}
		}


		else if(18 <= g_hour && g_hour <= 23) // the evening
		{
			SetColor(g_sky, 1.1 - seconds / 86400.0, 1.1 - seconds / 86400.0, 1.1 - seconds / 86400.0, alpha);
		}


		else if(0 <= g_hour && g_hour <= 12) // lighter until noon
		{
			SetColor(g_sky, 0.1 + 0.9 * seconds / 86400.0, 0.1 + 0.9 * seconds / 86400.0,
					0.1 + 0.9 * seconds / 86400.0, alpha);
		}

		else if(g_hour == 13 || g_hour == 14)
		{
			SetColor(g_sky, 1.1 - seconds / 86400.0, 1.1 - seconds / 86400.0, 1.1 - seconds / 86400.0, alpha);
		}

		g_last_second = g_second;


		g_hour = g_hour + 2; // the right hour again

		if(g_hour >= 24) {
			g_hour = g_hour - 24;
		}
	}
}

// From the rings to the small triangle
/* @line 1260 */
move_camera_in(Float:x, Float:y, Float:z, Float:at_x, Float:at_y, Float:at_z)
{
	for(new ring; ring < RING_MAX; ring++) // the rings fade
	{
		new Float:r, Float:g, Float:b;
		GetColor(g_triangles[ring], r, g, b);
		AnimColor(g_triangles[ring], r, g, b, 0.0, 1000.0 * float(g_camera_time) / 2.0, 0.0, ANIM_FUNC_LINEAR);

		for(new i; i < ITEM_MAX; i++)
		{
			GetColor(g_corners[ring][i], r, g, b);
			AnimColor(g_corners[ring][i], r, g, b, 0.0, 1000.0 * float(g_camera_time) / 2.0, 0.0, ANIM_FUNC_LINEAR);
		}
	}
	// They stop moving
	if(STATUS_TOP == APP_STATUS)
	{
		AnimMoveLine(g_world, 0.0, 0.0, 0.0, 100.0, 0.0, ANIM_FUNC_LINEAR);
		AnimRotate(g_world, 0.0, 0.0, 0.0, 100.0, 0.0, ANIM_FUNC_LINEAR, 0);


		AnimColor(g_glow, 1.0, 1.0, 1.0, 0.0, 100.0, 0.0, ANIM_FUNC_LINEAR);
	} else if(APP_STATUS == STATUS_RINGS)
	{
		AnimMoveLine(g_world, 0.0, 0.0, 0.0, 100.0, 0.0, ANIM_FUNC_LINEAR);
		AnimRotate(g_world, 0.0, 0.0, 0.0, 100.0, 0.0, ANIM_FUNC_LINEAR, 0);


		if(0 == g_ring_items[g_ring])
		{
			AnimColor(g_small_triangle, 1.0, 1.0, 1.0, 0.2, 1000.0 * float(g_camera_time) / 2.0, 0.0, ANIM_FUNC_LINEAR);

			AnimColor(g_small_corners[0], 0.7, 0.7, 0.7, 0.8, 1000.0 * float(g_camera_time) / 2.0, 0.0,
					ANIM_FUNC_LINEAR);
			AnimColor(g_small_corners[1], 0.7, 0.7, 0.7, 0.2, 1000.0 * float(g_camera_time) / 2.0, 0.0, ANIM_FUNC_LINEAR);
			AnimColor(g_small_corners[2], 0.7, 0.7, 0.7, 0.2, 1000.0 * float(g_camera_time) / 2.0, 0.0,
					ANIM_FUNC_LINEAR);

			SetColor(g_small_triangle, 0.7, 0.7, 0.7, 0.0); // NOTE: bug: ends the animation, it never appears
			SetColor(g_small_corners[0], 0.7, 0.7, 0.7, 0.0);
			SetColor(g_small_corners[1], 0.7, 0.7, 0.7, 0.0);
			SetColor(g_small_corners[2], 0.7, 0.7, 0.7, 0.0);
		}


		AnimColor(g_glow, 1.0, 1.0, 1.0, 0.0, 100.0, 0.0, ANIM_FUNC_LINEAR);
	}


	new Float:from_x, Float:from_y, Float:from_z; // from where the camera is
	GetPos(Camera(0), from_x, from_y, from_z, 0);
	new Float:now_x, Float:now_y, Float:now_z;


	new Float:from_at_x, Float:from_at_y, Float:from_at_z;
	GetPos(g_camera_target, from_at_x, from_at_y, from_at_z, 0);
	new Float:now_at_x, Float:now_at_y, Float:now_at_z;

	new frames = g_camera_time * 30; // wait_ms(33) is one frame


	for(new frame; frame <= frames; frame++) {
		now_x = from_x + float(frame) * (x - from_x) / float(frames);
		now_y = from_y + float(frame) * (y - from_y) / float(frames);
		now_z = from_z + float(frame) * (z - from_z) / float(frames);


		now_at_x = from_at_x + float(frame) * (at_x - from_at_x) / float(frames);
		now_at_y = from_at_y + float(frame) * (at_y - from_at_y) / float(frames);
		now_at_z = from_at_z + float(frame) * (at_z - from_at_z) / float(frames);

		SetPos(Camera(0), now_x, now_y, now_z, 0);
		SetPos(g_camera_target, now_at_x, now_at_y, now_at_z, 0);
		LookAt(Camera(0), g_camera_target, 0.0, 0.0, 0.0, 0, 0.0, 0.0, 0.0);
		wait_ms(33);
	}

	// Exactly there
	SetPos(Camera(0), x, y, z, 0);
	LookAt(Camera(0), g_camera_target, 0.0, 0.0, 0.0, 0, 0.0, 0.0, 0.0);
}

// And back
/* @line 1349 */
move_camera_out(Float:x, Float:y, Float:z, Float:at_x, Float:at_y, Float:at_z)
{
	for(new ring; ring < RING_MAX; ring++) {
		new Float:r, Float:g, Float:b;
		GetColor(g_triangles[ring], r, g, b);


		if(APP_STATUS == STATUS_COVERS || APP_STATUS == STATUS_INFO_TEXT || APP_STATUS == STATUS_CHANNEL_TEXT ||
				APP_STATUS == STATUS_NEWS_TEXT) {


			// The ring with the focus is brighter
			if(ring == g_ring) {
				AnimColor(g_triangles[ring], r, g, b, 0.8, 1000.0 * float(g_camera_time) / 2.0, 200.0,
						ANIM_FUNC_LINEAR);
			} else {
				AnimColor(g_triangles[ring], r, g, b, 0.2, 1000.0 * float(g_camera_time) / 2.0, 200.0,
						ANIM_FUNC_LINEAR);
			}
			for(new i; i < ITEM_MAX; i++) {
				GetColor(g_corners[ring][i], r, g, b);

				if(ring == g_ring) {
					AnimColor(g_corners[ring][i], r, g, b, 0.8, 1000.0 * float(g_camera_time) / 2.0, 0.0,
							ANIM_FUNC_LINEAR);
				} else {
					AnimColor(g_corners[ring][i], r, g, b, 0.2, 1000.0 * float(g_camera_time) / 2.0, 0.0,
							ANIM_FUNC_LINEAR);
				}
			}
		}
	}

	if(APP_STATUS == STATUS_COVERS || APP_STATUS == STATUS_INFO_TEXT || APP_STATUS == STATUS_CHANNEL_TEXT ||
			APP_STATUS == STATUS_NEWS_TEXT) {


		// The small triangle goes away
		AnimColor(g_small_triangle, 1.0, 1.0, 1.0, 0.0, 1000.0 * float(g_camera_time) / 2.0, 0.0, ANIM_FUNC_LINEAR);
		AnimColor(g_small_corners[0], 0.7, 0.7, 0.7, 0.0, 1000.0 * float(g_camera_time) / 2.0, 0.0, ANIM_FUNC_LINEAR);
		AnimColor(g_small_corners[1], 0.7, 0.7, 0.7, 0.0, 1000.0 * float(g_camera_time) / 2.0, 0.0, ANIM_FUNC_LINEAR);
		AnimColor(g_small_corners[2], 0.7, 0.7, 0.7, 0.0, 1000.0 * float(g_camera_time) / 2.0, 0.0, ANIM_FUNC_LINEAR);
		AnimColor(g_glow, 1.0, 1.0, 1.0, 1.0, 100.0, 0.0, ANIM_FUNC_LINEAR);
	}


	new Float:from_x, Float:from_y, Float:from_z; // from where the camera is
	GetPos(Camera(0), from_x, from_y, from_z, 0);
	new Float:now_x, Float:now_y, Float:now_z;


	new Float:from_at_x, Float:from_at_y, Float:from_at_z;
	GetPos(g_camera_target, from_at_x, from_at_y, from_at_z, 0);
	new Float:now_at_x, Float:now_at_y, Float:now_at_z;

	new frames = g_camera_time * 30;


	for(new frame; frame <= frames; frame++) {
		now_x = from_x + float(frame) * (x - from_x) / float(frames);
		now_y = from_y + float(frame) * (y - from_y) / float(frames);
		now_z = from_z + float(frame) * (z - from_z) / float(frames);

		now_at_x = from_at_x + float(frame) * (at_x - from_at_x) / float(frames);
		now_at_y = from_at_y + float(frame) * (at_y - from_at_y) / float(frames);
		now_at_z = from_at_z + float(frame) * (at_z - from_at_z) / float(frames);

		SetPos(Camera(0), now_x, now_y, now_z, 0);
		SetPos(g_camera_target, now_at_x, now_at_y, now_at_z, 0);
		LookAt(Camera(0), g_camera_target, 0.0, 0.0, 0.0, 0, 0.0, 0.0, 0.0);
		wait_ms(33);
	}

	// Exactly there
	SetPos(Camera(0), x, y, z, 0);
	LookAt(Camera(0), g_camera_target, 0.0, 0.0, 0.0, 0, 0.0, 0.0, 0.0);
}

/* @line 1432 */
show_labels()
{
	for(new ring; ring < RING_MAX; ring++)
	{
		for(new i; i < ITEM_MAX; i++) { // faint
			SetColor(g_labels[ring][i], 0.7843, 0.7843, 0.7843, 0.2);
		}

		// With the focus, behind it, on the left
		if(ring == g_ring) {
			if(0 == g_ring_items[g_ring]) {
				SetColor(g_labels[g_ring][0], 0.7843, 0.7843, 0.7843, 1.0);

				SetColor(g_labels[g_ring][1], 0.7843, 0.7843, 0.7843, 0.35);

				SetColor(g_labels[g_ring][2], 0.7843, 0.7843, 0.7843, 0.5);
			}
			else if(g_ring_items[g_ring] == 1) {
				SetColor(g_labels[g_ring][0], 0.7843, 0.7843, 0.7843, 0.5);

				SetColor(g_labels[g_ring][1], 0.7843, 0.7843, 0.7843, 1.0);

				SetColor(g_labels[g_ring][2], 0.7843, 0.7843, 0.7843, 0.35);
			}
			else if(g_ring_items[g_ring] == 2) {
				SetColor(g_labels[g_ring][0], 0.7843, 0.7843, 0.7843, 0.35);

				SetColor(g_labels[g_ring][1], 0.7843, 0.7843, 0.7843, 0.5);

				SetColor(g_labels[g_ring][2], 0.7843, 0.7843, 0.7843, 1.0);
			}
		}
	}


	align_labels();
}

/* @line 1471 */
fade_in_labels(Float:time)
{
	for(new ring; ring < RING_MAX; ring++)
	{
		for(new i; i < ITEM_MAX; i++) {
			SetColor(g_labels[ring][i], 0.7843, 0.7843, 0.7843, 0.2);
		}


		if(ring == g_ring) {
			if(0 == g_ring_items[g_ring]) {
				AnimColor(g_labels[g_ring][0], 0.7843, 0.7843, 0.7843, 1.0, time, 0.0, ANIM_FUNC_LINEAR);
				AnimColor(g_labels[g_ring][1], 0.7843, 0.7843, 0.7843, 0.35, time, 0.0, ANIM_FUNC_LINEAR);
				AnimColor(g_labels[g_ring][2], 0.7843, 0.7843, 0.7843, 0.5, time, 0.0, ANIM_FUNC_LINEAR);
			} else if(g_ring_items[g_ring] == 1) {
				AnimColor(g_labels[g_ring][0], 0.7843, 0.7843, 0.7843, 0.5, time, 0.0, ANIM_FUNC_LINEAR);
				AnimColor(g_labels[g_ring][1], 0.7843, 0.7843, 0.7843, 1.0, time, 0.0, ANIM_FUNC_LINEAR);
				AnimColor(g_labels[g_ring][2], 0.7843, 0.7843, 0.7843, 0.35, time, 0.0, ANIM_FUNC_LINEAR);
			} else if(g_ring_items[g_ring] == 2) {
				AnimColor(g_labels[g_ring][0], 0.7843, 0.7843, 0.7843, 0.35, time, 0.0, ANIM_FUNC_LINEAR);
				AnimColor(g_labels[g_ring][1], 0.7843, 0.7843, 0.7843, 0.5, time, 0.0, ANIM_FUNC_LINEAR);
				AnimColor(g_labels[g_ring][2], 0.7843, 0.7843, 0.7843, 1.0, time, 0.0, ANIM_FUNC_LINEAR);
			}
		}
	}

	align_labels();
}

/* @line 1501 */
align_labels()
{
	for(new ring; ring < RING_MAX; ring++) {
		if(0 == g_ring_items[ring]) {
			SetOptionI(g_labels[ring][0], TAG("HALN"), ALIGN_LEFT);
			SetOptionI(g_labels[ring][1], TAG("HALN"), ALIGN_LEFT);
			SetOptionI(g_labels[ring][2], TAG("HALN"), ALIGN_RIGHT); // the one on the left
		} else if(g_ring_items[ring] == 1) {
			SetOptionI(g_labels[ring][0], TAG("HALN"), ALIGN_RIGHT);
			SetOptionI(g_labels[ring][1], TAG("HALN"), ALIGN_LEFT);
			SetOptionI(g_labels[ring][2], TAG("HALN"), ALIGN_LEFT);
		} else {
			SetOptionI(g_labels[ring][0], TAG("HALN"), ALIGN_LEFT);
			SetOptionI(g_labels[ring][1], TAG("HALN"), ALIGN_RIGHT);
			SetOptionI(g_labels[ring][2], TAG("HALN"), ALIGN_LEFT);
		}
	}
}

/* @line 1524 */
hide_labels()
{
	for(new ring; ring < RING_MAX; ring++) {
		for(new i; i < ITEM_MAX; i++) {
			SetColor(g_labels[ring][i], 0.7843, 0.7843, 0.7843, 0.0);
		}
	}
}

/* @line 1534 */
fade_out_labels(Float:time)
{
	for(new ring; ring < RING_MAX; ring++) {
		for(new i; i < ITEM_MAX; i++) {
			AnimColor(g_labels[ring][i], 0.7843, 0.7843, 0.7843, 0.0, time, 0.0, ANIM_FUNC_LINEAR);
		}
	}
}

/* @line 1545 */
show_top_labels()
{
	if(0 == g_top_item) { // the one with the focus is the brightest
		SetColor(g_top_labels[0][0], 0.7843, 0.7843, 0.7843, 1.0);
		SetColor(g_top_labels[0][1], 0.7843, 0.7843, 0.7843, 1.0);
		SetColor(g_top_labels[1][0], 0.7843, 0.7843, 0.7843, 0.35);
		SetColor(g_top_labels[1][1], 0.7843, 0.7843, 0.7843, 0.35);
		SetColor(g_top_labels[2][0], 0.7843, 0.7843, 0.7843, 0.5);
		SetColor(g_top_labels[2][1], 0.7843, 0.7843, 0.7843, 0.5);
	} else if(g_top_item == 1) {
		SetColor(g_top_labels[0][0], 0.7843, 0.7843, 0.7843, 0.5);
		SetColor(g_top_labels[0][1], 0.7843, 0.7843, 0.7843, 0.5);
		SetColor(g_top_labels[1][0], 0.7843, 0.7843, 0.7843, 1.0);
		SetColor(g_top_labels[1][1], 0.7843, 0.7843, 0.7843, 1.0);
		SetColor(g_top_labels[2][0], 0.7843, 0.7843, 0.7843, 0.35);
		SetColor(g_top_labels[2][1], 0.7843, 0.7843, 0.7843, 0.35);
	} else if(g_top_item == 2) {
		SetColor(g_top_labels[0][0], 0.7843, 0.7843, 0.7843, 0.35);
		SetColor(g_top_labels[0][1], 0.7843, 0.7843, 0.7843, 0.35);
		SetColor(g_top_labels[1][0], 0.7843, 0.7843, 0.7843, 0.5);
		SetColor(g_top_labels[1][1], 0.7843, 0.7843, 0.7843, 0.5);
		SetColor(g_top_labels[2][0], 0.7843, 0.7843, 0.7843, 1.0);
		SetColor(g_top_labels[2][1], 0.7843, 0.7843, 0.7843, 1.0);
	}
}

/* @line 1627 */
create_covers()
{
	new type[3];

	for(new i; i < COVER_MAX; i++)
	{
		sprintf(g_value, "%s%d", g_key, i); // the first five of the list
		get_tag_attr("IMG", g_value, "src", g_url, 64);
		load_texture(g_cover_textures[i], g_url);

		get_tag_attr("IMG", g_value, "type", type, 3);
		// The boxes of PS2 are taller
		if(0 == strcmp(type, "PS2"))
		{
			g_cover_widths[i] = 123.0;
			g_cover_heights[i] = 158.0;
		} else {
			g_cover_widths[i] = 150.0;
			g_cover_heights[i] = 136.0;
		}

		g_covers[i] = CreatePlane(Disp2D(0));
		SetTexture(g_covers[i], g_cover_textures[i], 0);

		// The one in the middle has its title
		if(i == 2) {
			new title[64];
			new title1[64];
			new title2[64];

			get_tag_attr("IMG", g_value, "title", title, 64);
			get_tag_attr("IMG", g_value, "title1", title1, 64);
			get_tag_attr("IMG", g_value, "title2", title2, 64);

			g_title = CreateLabel(Disp2D(0));
			SetPos(g_title, 320.0, 100.0, 0.0, 0);
			SetColor(g_title, 0.7843, 0.7843, 0.7843, 0.8 * 0.8);
			SetScale(g_title, 0.3, 0.3, 0.3);
			SetOptionI(g_title, TAG("HALN"), ALIGN_CENTER);
			SetOptionS(g_title, TAG("UTF8"), title);

			g_title1 = CreateLabel(Disp2D(0));
			SetPos(g_title1, 320.0, 120.0, 0.0, 0);
			SetColor(g_title1, 0.7843, 0.7843, 0.7843, 0.8 * 0.8);
			SetScale(g_title1, 0.3, 0.3, 0.3);
			SetOptionI(g_title1, TAG("HALN"), ALIGN_CENTER);
			SetOptionS(g_title1, TAG("UTF8"), title1);

			g_title2 = CreateLabel(Disp2D(0));
			SetPos(g_title2, 320.0, 140.0, 0.0, 0);
			SetColor(g_title2, 0.7843, 0.7843, 0.7843, 0.8 * 0.8);
			SetScale(g_title2, 0.3, 0.3, 0.3);
			SetOptionI(g_title2, TAG("HALN"), ALIGN_CENTER);
			SetOptionS(g_title2, TAG("UTF8"), title2);
		}
	}

	// Smaller and fainter towards the sides
	SetScale(g_covers[0], 0.4 * g_cover_widths[0], 0.4 * g_cover_heights[0], 1.0);
	SetPos(g_covers[0], 50.0, 135.0, 0.0, 0);
	SetColor(g_covers[0], 1.0, 1.0, 1.0, 0.4);

	SetScale(g_covers[1], 0.7 * g_cover_widths[1], 0.7 * g_cover_heights[1], 1.0);
	SetPos(g_covers[1], 130.0, 200.0, 0.0, 0);
	SetColor(g_covers[1], 1.0, 1.0, 1.0, 0.7);

	SetScale(g_covers[2], g_cover_widths[2], g_cover_heights[2], 1.0);
	SetPos(g_covers[2], 320.0, 224.0, 0.0, 0);
	SetColor(g_covers[2], 1.0, 1.0, 1.0, 1.0);

	SetScale(g_covers[3], 0.7 * g_cover_widths[3], 0.7 * g_cover_heights[3], 1.0);
	SetPos(g_covers[3], 510.0, 200.0, 0.0, 0);
	SetColor(g_covers[3], 1.0, 1.0, 1.0, 0.7);

	SetScale(g_covers[4], 0.4 * g_cover_widths[4], 0.4 * g_cover_heights[4], 1.0);
	SetPos(g_covers[4], 590.0, 135.0, 0.0, 0);
	SetColor(g_covers[4], 1.0, 1.0, 1.0, 0.4);

	// On the sides of the one in the middle
	g_right_arrow = CreatePlane(Disp2D(0));
	SetTexture(g_right_arrow, g_corner_texture, 0);
	SetScale(g_right_arrow, 30.0, 30.0, 1.0);
	SetPos(g_right_arrow, 410.0, 224.0, 1.0, 0);
	SetRot(g_right_arrow, 0.0, 0.0, -g_pi / 2.0, 0, 0);
	SetColor(g_right_arrow, 0.7843, 0.7843, 0.7843, 0.8);

	g_left_arrow = CreatePlane(Disp2D(0));
	SetTexture(g_left_arrow, g_corner_texture, 0);
	SetScale(g_left_arrow, 30.0, 30.0, 1.0);
	SetPos(g_left_arrow, 230.0, 224.0, 1.0, 0);
	SetRot(g_left_arrow, 0.0, 0.0, g_pi / 2.0, 0, 0);
	SetColor(g_left_arrow, 0.7843, 0.7843, 0.7843, 0.2); // none before the first
}

/* @line 1726 */
destroy_covers()
{
	for(new i; i < COVER_MAX; i++)
	{
		Destroy(g_covers[i]);
		imgReleaseTex(g_cover_textures[i]);
		g_cover_textures[i] = 0;
	}

	Destroy(g_title);
	Destroy(g_title1);
	Destroy(g_title2);
	Destroy(g_right_arrow);
	Destroy(g_left_arrow);
	// For the next list
	g_first_cover = 0;
	g_last_cover = 4;
}

// All but the one in the middle
/* @line 1750 */
fade_in_covers()
{
	AnimColor(g_covers[0], 1.0, 1.0, 1.0, 0.4, 200.0, 0.0, ANIM_FUNC_LINEAR);
	AnimColor(g_covers[1], 1.0, 1.0, 1.0, 0.7, 200.0, 0.0, ANIM_FUNC_LINEAR);
	AnimColor(g_covers[3], 1.0, 1.0, 1.0, 0.7, 200.0, 0.0, ANIM_FUNC_LINEAR);
	AnimColor(g_covers[4], 1.0, 1.0, 1.0, 0.4, 200.0, 0.0, ANIM_FUNC_LINEAR);
	// The arrow is faint at the end of the list
	sprintf(g_value, "%s%d", g_key, g_last_cover + 1);


	if(1 != get_tag_attr("IMG", g_value, "src", g_url, 64)) {
		AnimColor(g_right_arrow, 0.7843, 0.7843, 0.7843, 0.2, 200.0, 0.0, ANIM_FUNC_LINEAR);
	} else {
		AnimColor(g_right_arrow, 0.7843, 0.7843, 0.7843, 0.8, 200.0, 0.0, ANIM_FUNC_LINEAR);
	}

	if(0 == g_first_cover) {
		AnimColor(g_left_arrow, 0.7843, 0.7843, 0.7843, 0.2, 200.0, 0.0, ANIM_FUNC_LINEAR);
	} else {
		AnimColor(g_left_arrow, 0.7843, 0.7843, 0.7843, 0.8, 200.0, 0.0, ANIM_FUNC_LINEAR);
	}
}

/* @line 1777 */
fade_out_covers()
{
	for(new i; i < COVER_MAX; i++) {
		if(2 != i)
		{
			AnimColor(g_covers[i], 1.0, 1.0, 1.0, 0.0, 200.0, 0.0, ANIM_FUNC_LINEAR);
		}
	}

	AnimColor(g_right_arrow, 0.7843, 0.7843, 0.7843, 0.0, 200.0, 0.0, ANIM_FUNC_LINEAR);
	AnimColor(g_left_arrow, 0.7843, 0.7843, 0.7843, 0.0, 200.0, 0.0, ANIM_FUNC_LINEAR);
}

/* @line 1796 */
next_cover()
{
	sprintf(g_value, "%s%d", g_key, g_last_cover + 1);

	// Already the last
	if(1 != get_tag_attr("IMG", g_value, "src", g_url, 64)) { return; }


	g_busy = 1;

	sndSePlay(SE_COVER);


	new Float:x, Float:y; // the arrow shows the way
	GetPos(g_right_arrow, x, y, _, 0);
	AnimMoveLine(g_right_arrow, 10.0 + x, y, 0.0, 20.0, 0.0, ANIM_FUNC_LINEAR);

	new cover = g_covers[0]; // the one that goes out
	new texture = g_cover_textures[0];













	while(ANIM_DONE != AnimGetState(g_right_arrow, ANIM_MOVE)) { wait_ms(20); }

	AnimMoveLine(g_right_arrow, x, y, 0.0, 20.0, 0.0, ANIM_FUNC_LINEAR);

	// Each of the others takes the place before
	g_first_cover++;
	g_last_cover++;


	for(new i; i < 4; i++)
	{
		g_covers[i] = g_covers[i + 1];
		g_cover_textures[i] = g_cover_textures[i + 1];
		g_cover_widths[i] = g_cover_widths[i + 1];
		g_cover_heights[i] = g_cover_heights[i + 1];
	}

	Destroy(g_title);
	Destroy(g_title1);
	Destroy(g_title2);


	new type[3]; // the new one
	imgReleaseTex(g_cover_textures[4]);
	g_cover_textures[4] = 0;
	load_texture(g_cover_textures[4], g_url);

	get_tag_attr("IMG", g_value, "type", type, 3);

	if(0 == strcmp(type, "PS2"))
	{
		g_cover_widths[4] = 123.0;
		g_cover_heights[4] = 158.0;
	}
	else
	{
		g_cover_widths[4] = 150.0;
		g_cover_heights[4] = 136.0;
	}

	g_covers[4] = CreatePlane(Disp2D(0));
	SetPos(g_covers[4], 640.0, 0.0, 0.0, 0); // from the corner of the screen
	SetTexture(g_covers[4], g_cover_textures[4], 0);

	// The old one goes away, and the others move
	AnimScale(cover, 0.0, 0.0, 1.0, g_cover_time, 0.0, ANIM_FUNC_LINEAR);
	AnimColor(cover, 1.0, 1.0, 1.0, 0.0, g_cover_time, 0.0, ANIM_FUNC_LINEAR);
	AnimMoveLine(cover, 0.0, 0.0, 0.0, g_cover_time, 0.0, ANIM_FUNC_LINEAR);

	AnimScale(g_covers[0], 0.4 * g_cover_widths[0], 0.4 * g_cover_heights[0], 1.0, g_cover_time, 0.0, ANIM_FUNC_LINEAR);
	AnimMoveLine(g_covers[0], 50.0, 135.0, 0.0, g_cover_time, 0.0, ANIM_FUNC_LINEAR);
	AnimColor(g_covers[0], 1.0, 1.0, 1.0, 0.4, g_cover_time, 0.0, ANIM_FUNC_LINEAR);

	AnimScale(g_covers[1], 0.7 * g_cover_widths[1], 0.7 * g_cover_heights[1], 1.0, g_cover_time, 0.0, ANIM_FUNC_LINEAR);
	AnimMoveLine(g_covers[1], 130.0, 200.0, 0.0, g_cover_time, 0.0, ANIM_FUNC_LINEAR);
	AnimColor(g_covers[1], 1.0, 1.0, 1.0, 0.7, g_cover_time, 0.0, ANIM_FUNC_LINEAR);

	AnimScale(g_covers[2], g_cover_widths[2], g_cover_heights[2], 1.0, g_cover_time, 0.0, ANIM_FUNC_LINEAR);
	AnimMoveLine(g_covers[2], 320.0, 224.0, 0.0, g_cover_time, 0.0, ANIM_FUNC_LINEAR);
	AnimColor(g_covers[2], 1.0, 1.0, 1.0, 1.0, g_cover_time, 0.0, ANIM_FUNC_LINEAR);

	AnimScale(g_covers[3], 0.7 * g_cover_widths[3], 0.7 * g_cover_heights[3], 1.0, g_cover_time, 0.0, ANIM_FUNC_LINEAR);
	AnimMoveLine(g_covers[3], 510.0, 200.0, 0.0, g_cover_time, 0.0, ANIM_FUNC_LINEAR);
	AnimColor(g_covers[3], 1.0, 1.0, 1.0, 0.7, g_cover_time, 0.0, ANIM_FUNC_LINEAR);

	AnimScale(g_covers[4], 0.4 * g_cover_widths[4], 0.4 * g_cover_heights[4], 1.0, g_cover_time, 0.0, ANIM_FUNC_LINEAR);
	AnimMoveLine(g_covers[4], 590.0, 135.0, 0.0, g_cover_time, 0.0, ANIM_FUNC_LINEAR);
	AnimColor(g_covers[4], 1.0, 1.0, 1.0, 0.4, g_cover_time, 0.0, ANIM_FUNC_LINEAR);


	new title[64]; // the title of the one in the middle
	new title1[64];
	new title2[64];

	sprintf(g_value, "%s%d", g_key, g_first_cover + 2);
	get_tag_attr("IMG", g_value, "title", title, 64);
	get_tag_attr("IMG", g_value, "title1", title1, 64);
	get_tag_attr("IMG", g_value, "title2", title2, 64);

	g_title = CreateLabel(Disp2D(0));
	SetPos(g_title, 320.0, 100.0, 0.0, 0);
	SetColor(g_title, 0.7843, 0.7843, 0.7843, 0.8 * 0.8);
	SetScale(g_title, 0.3, 0.3, 0.3);
	SetOptionI(g_title, TAG("HALN"), ALIGN_CENTER);
	SetOptionS(g_title, TAG("UTF8"), title);
	SetOptionI(g_title, TAG("ALPH"), BLEND_ADD);

	g_title1 = CreateLabel(Disp2D(0));
	SetPos(g_title1, 320.0, 120.0, 0.0, 0);
	SetColor(g_title1, 0.7843, 0.7843, 0.7843, 0.8 * 0.8);
	SetScale(g_title1, 0.3, 0.3, 0.3);
	SetOptionI(g_title1, TAG("HALN"), ALIGN_CENTER);
	SetOptionS(g_title1, TAG("UTF8"), title1);
	SetOptionI(g_title1, TAG("ALPH"), BLEND_ADD);

	g_title2 = CreateLabel(Disp2D(0));
	SetPos(g_title2, 320.0, 140.0, 0.0, 0);
	SetColor(g_title2, 0.7843, 0.7843, 0.7843, 0.8 * 0.8);
	SetScale(g_title2, 0.3, 0.3, 0.3);
	SetOptionI(g_title2, TAG("HALN"), ALIGN_CENTER);
	SetOptionS(g_title2, TAG("UTF8"), title2);
	SetOptionI(g_title2, TAG("ALPH"), BLEND_ADD);

	// And its copyright
	Destroy(g_copyright_text);
	sprintf(g_text_arg, "id=%s_copy_right%d;line_focus=false", g_key, g_first_cover + 2);
	g_copyright_text = CreateNull(Disp2D(0));
	SetPos(g_copyright_text, 320.0, 340.0, 0.0, 0);

	AttachScript(g_copyright_text, _, "textarea", g_text_arg);

	SetPubVar(g_copyright_text, "manager", Self());
	SetPubVar(g_copyright_text, "focus", g_focus);
	SetPubVar(g_copyright_text, "visible", 4);
	SetPubVar(g_copyright_text, "width", 500.0);
	SetPubVar(g_copyright_text, "sb", 0);
	SetPubVar(g_copyright_text, "font_align", ALIGN_CENTER);
	SetScale(g_copyright_text, 0.6, 0.6, 1.0);

	// There is one before now
	AnimColor(g_left_arrow, 0.7843, 0.7843, 0.7843, 0.8, 200.0, 0.0, ANIM_FUNC_LINEAR);

	sprintf(g_value, "%s%d", g_key, g_last_cover + 1);
	// And none after the last
	if(1 != get_tag_attr("IMG", g_value, "src", g_url, 64)) {
		AnimColor(g_right_arrow, 0.7843, 0.7843, 0.7843, 0.2, 100.0, 0.0, ANIM_FUNC_LINEAR);
	}
	while(ANIM_DONE != AnimGetState(g_covers[4], ANIM_SCALE) ||
			ANIM_DONE != AnimGetState(g_covers[4], ANIM_COLOR) ||
			ANIM_DONE != AnimGetState(g_covers[4], ANIM_MOVE)) { // until the last one is there
		wait_ms(20);
	}
	Destroy(cover);
	imgReleaseTex(texture);


	g_busy = 0;
}

/* @line 1973 */
previous_cover()
{
	sprintf(g_value, "%s%d", g_key, g_first_cover - 1);

	// Already the first
	if(1 != get_tag_attr("IMG", g_value, "src", g_url, 64)) { return; }


	g_busy = 1;

	sndSePlay(SE_COVER);


	new Float:x, Float:y; // the arrow shows the way
	GetPos(g_left_arrow, x, y, _, 0);
	AnimMoveLine(g_left_arrow, x - 10.0, y, 0.0, 20.0, 0.0, ANIM_FUNC_LINEAR);

	new cover = g_covers[4]; // the one that goes out
	new texture = g_cover_textures[4];













	while(ANIM_DONE != AnimGetState(g_left_arrow, ANIM_MOVE)) { wait_ms(20); }

	AnimMoveLine(g_left_arrow, x, y, 0.0, 20.0, 0.0, ANIM_FUNC_LINEAR);

	// Each of the others takes the place after
	g_first_cover--;
	g_last_cover--;


	for(new i = 4; i > 0; i--)
	{
		g_covers[i] = g_covers[i - 1];
		g_cover_textures[i] = g_cover_textures[i - 1];
		g_cover_widths[i] = g_cover_widths[i - 1];
		g_cover_heights[i] = g_cover_heights[i - 1];
	}

	Destroy(g_title);
	Destroy(g_title1);
	Destroy(g_title2);


	new type[3]; // the new one
	imgReleaseTex(g_cover_textures[0]);
	g_cover_textures[0] = 0;
	load_texture(g_cover_textures[0], g_url);

	get_tag_attr("IMG", g_value, "type", type, 3);

	if(0 == strcmp(type, "PS2"))
	{
		g_cover_widths[0] = 123.0;
		g_cover_heights[0] = 158.0;
	}
	else
	{
		g_cover_widths[0] = 150.0;
		g_cover_heights[0] = 136.0;
	}

	g_covers[0] = CreatePlane(Disp2D(0));
	SetTexture(g_covers[0], g_cover_textures[0], 0);

	// The old one goes away, and the others move
	AnimScale(cover, 0.0, 0.0, 1.0, g_cover_time, 0.0, ANIM_FUNC_LINEAR);
	AnimColor(cover, 1.0, 1.0, 1.0, 0.0, g_cover_time, 0.0, ANIM_FUNC_LINEAR);
	AnimMoveLine(cover, 640.0, 0.0, 0.0, g_cover_time, 0.0, ANIM_FUNC_LINEAR);

	AnimScale(g_covers[4], 0.4 * g_cover_widths[4], 0.4 * g_cover_heights[4], 1.0, g_cover_time, 0.0, ANIM_FUNC_LINEAR);
	AnimMoveLine(g_covers[4], 590.0, 135.0, 0.0, g_cover_time, 0.0, ANIM_FUNC_LINEAR);
	AnimColor(g_covers[4], 1.0, 1.0, 1.0, 0.4, g_cover_time, 0.0, ANIM_FUNC_LINEAR);

	AnimScale(g_covers[3], 0.7 * g_cover_widths[3], 0.7 * g_cover_heights[3], 1.0, g_cover_time, 0.0, ANIM_FUNC_LINEAR);
	AnimMoveLine(g_covers[3], 510.0, 200.0, 0.0, g_cover_time, 0.0, ANIM_FUNC_LINEAR);
	AnimColor(g_covers[3], 1.0, 1.0, 1.0, 0.7, g_cover_time, 0.0, ANIM_FUNC_LINEAR);

	AnimScale(g_covers[2], g_cover_widths[2], g_cover_heights[2], 1.0, g_cover_time, 0.0, ANIM_FUNC_LINEAR);
	AnimMoveLine(g_covers[2], 320.0, 224.0, 0.0, g_cover_time, 0.0, ANIM_FUNC_LINEAR);
	AnimColor(g_covers[2], 1.0, 1.0, 1.0, 1.0, g_cover_time, 0.0, ANIM_FUNC_LINEAR);

	AnimScale(g_covers[1], 0.7 * g_cover_widths[1], 0.7 * g_cover_heights[1], 1.0, g_cover_time, 0.0, ANIM_FUNC_LINEAR);
	AnimMoveLine(g_covers[1], 130.0, 200.0, 0.0, g_cover_time, 0.0, ANIM_FUNC_LINEAR);
	AnimColor(g_covers[1], 1.0, 1.0, 1.0, 0.7, g_cover_time, 0.0, ANIM_FUNC_LINEAR);

	AnimScale(g_covers[0], 0.4 * g_cover_widths[0], 0.4 * g_cover_heights[0], 1.0, g_cover_time, 0.0, ANIM_FUNC_LINEAR);
	AnimMoveLine(g_covers[0], 50.0, 135.0, 0.0, g_cover_time, 0.0, ANIM_FUNC_LINEAR);
	AnimColor(g_covers[0], 1.0, 1.0, 1.0, 0.4, g_cover_time, 0.0, ANIM_FUNC_LINEAR);


	new title[64]; // the title of the one in the middle
	new title1[64];
	new title2[64];

	sprintf(g_value, "%s%d", g_key, g_first_cover + 2);
	get_tag_attr("IMG", g_value, "title", title, 64);
	get_tag_attr("IMG", g_value, "title1", title1, 64);
	get_tag_attr("IMG", g_value, "title2", title2, 64);

	g_title = CreateLabel(Disp2D(0));
	SetPos(g_title, 320.0, 100.0, 0.0, 0);
	SetColor(g_title, 0.7843, 0.7843, 0.7843, 0.8 * 0.8);
	SetScale(g_title, 0.3, 0.3, 0.3);
	SetOptionI(g_title, TAG("HALN"), ALIGN_CENTER);
	SetOptionS(g_title, TAG("UTF8"), title);
	SetOptionI(g_title, TAG("ALPH"), BLEND_ADD);

	g_title1 = CreateLabel(Disp2D(0));
	SetPos(g_title1, 320.0, 120.0, 0.0, 0);
	SetColor(g_title1, 0.7843, 0.7843, 0.7843, 0.8 * 0.8);
	SetScale(g_title1, 0.3, 0.3, 0.3);
	SetOptionI(g_title1, TAG("HALN"), ALIGN_CENTER);
	SetOptionS(g_title1, TAG("UTF8"), title1);
	SetOptionI(g_title1, TAG("ALPH"), BLEND_ADD);

	g_title2 = CreateLabel(Disp2D(0));
	SetPos(g_title2, 320.0, 140.0, 0.0, 0);
	SetColor(g_title2, 0.7843, 0.7843, 0.7843, 0.8 * 0.8);
	SetScale(g_title2, 0.3, 0.3, 0.3);
	SetOptionI(g_title2, TAG("HALN"), ALIGN_CENTER);
	SetOptionS(g_title2, TAG("UTF8"), title2);
	SetOptionI(g_title2, TAG("ALPH"), BLEND_ADD);

	// And its copyright
	Destroy(g_copyright_text);
	sprintf(g_text_arg, "id=%s_copy_right%d;line_focus=false", g_key, g_first_cover + 2);
	g_copyright_text = CreateNull(Disp2D(0));
	SetPos(g_copyright_text, 320.0, 340.0, 0.0, 0);

	AttachScript(g_copyright_text, _, "textarea", g_text_arg);

	SetPubVar(g_copyright_text, "manager", Self());
	SetPubVar(g_copyright_text, "focus", g_focus);
	SetPubVar(g_copyright_text, "visible", 4);
	SetPubVar(g_copyright_text, "width", 500.0);
	SetPubVar(g_copyright_text, "sb", 0);
	SetPubVar(g_copyright_text, "font_align", ALIGN_CENTER);
	SetScale(g_copyright_text, 0.6, 0.6, 1.0);

	// There is one after now
	AnimColor(g_right_arrow, 0.7843, 0.7843, 0.7843, 0.8, 200.0, 0.0, ANIM_FUNC_LINEAR);

	if(0 == g_first_cover) {
		AnimColor(g_left_arrow, 0.7843, 0.7843, 0.7843, 0.2, 100.0, 0.0, ANIM_FUNC_LINEAR);
	}
	while(ANIM_DONE != AnimGetState(g_covers[0], ANIM_SCALE) ||
			ANIM_DONE != AnimGetState(g_covers[0], ANIM_COLOR) ||
			ANIM_DONE != AnimGetState(g_covers[0], ANIM_MOVE)) { // until the first one is there
		wait_ms(20);
	}
	Destroy(cover);
	imgReleaseTex(texture);


	g_busy = 0;
}

/* @line 2146 */
open_details(no)
{
	sprintf(g_value, "id=%s_data%d;line_focus=false", g_key, no);
	sprintf(g_comment_arg, "id=%s_comment%d;line_focus=false", g_key, no);
	sprintf(g_text_arg, "id=%s_copy_right%d;line_focus=false", g_key, no);


	// On the left of the cover
	g_data_text = CreateNull(Disp2D(0));
	SetPos(g_data_text, 70.0, 164.0, 0.0, 0);
	SetOptionI(g_data_text, TAG("ZSRT"), ZSORT_OVERLAY);
	AttachScript(g_data_text, _, "textarea", g_value);

	SetPubVar(g_data_text, "manager", Self());
	SetPubVar(g_data_text, "focus", g_focus);
	SetPubVar(g_data_text, "visible", 8);
	SetPubVar(g_data_text, "width", 150.0);
	SetPubVar(g_data_text, "sb", 0);

	// Under it
	g_copyright_text = CreateNull(Disp2D(0));
	SetPos(g_copyright_text, 320.0, 340.0, 0.0, 0);

	AttachScript(g_copyright_text, _, "textarea", g_text_arg);

	SetPubVar(g_copyright_text, "manager", Self());
	SetPubVar(g_copyright_text, "focus", g_focus);
	SetPubVar(g_copyright_text, "visible", 4);
	SetPubVar(g_copyright_text, "width", 500.0);
	SetPubVar(g_copyright_text, "sb", 0);
	SetPubVar(g_copyright_text, "font_align", ALIGN_CENTER);
	SetScale(g_copyright_text, 0.6, 0.6, 1.0);

	// And on the right, with a scroll bar
	g_comment_text = CreateNull(Disp2D(0));
	SetPos(g_comment_text, 430.0, 164.0, 0.0, 0);
	SetOptionI(g_comment_text, TAG("ZSRT"), ZSORT_OVERLAY);
	AttachScript(g_comment_text, _, "textarea", g_comment_arg);

	SetPubVar(g_comment_text, "manager", Self());
	SetPubVar(g_comment_text, "focus", g_focus);
	SetPubVar(g_comment_text, "visible", 8);
	SetPubVar(g_comment_text, "width", 150.0);
	SetPubVar(g_comment_text, "sound", 0);

	sprintf(g_comment_arg, "%s_comment%d", g_key, no);
	get_tag_attr("TEXTAREA", g_comment_arg, "sb", g_value, 32);
	// The text fits
	if(0 == strcmp(g_value, "false")) {
		SetPubVar(g_comment_text, "sb", 0);
	} else {
		g_text_scrolls = 1;
	}
}

/* @line 2205 */
close_details()
{
	Destroy(g_data_text);
	Destroy(g_comment_text);
	Destroy(g_copyright_text);
}

/* @line 2217 */
sway_rings()
{
	if(STATUS_RINGS != APP_STATUS && STATUS_TOP != APP_STATUS) { return; }
	if(ANIM_DONE != AnimGetState(g_world, ANIM_MOVE)) { return; } // still on the way

	new Float:side = 1.0;

	if(g_sway_up)
	{
		side = -1.0;
		g_sway_up = 0;
	}
	else {
		g_sway_up = 1;
	}
	new Float:time = 4000.0 + float(random(2001)); // four to six seconds
	AnimMoveLine(g_world, 0.0, 30.0 * side, 0.0, time, 0.0, ANIM_FUNC_ANGULER);
}

/* @line 2241 */
turn_rings()
{
	if(STATUS_RINGS != APP_STATUS && STATUS_TOP != APP_STATUS) { return; }
	if(ANIM_DONE != AnimGetState(g_world, ANIM_MOVE)) { return; } // NOTE: bug: always after sway_rings: they never turn

	new Float:side = 1.0;

	if(g_turn_up)
	{
		side = -1.0;
		g_turn_up = 0;
	}
	else
	{
		g_turn_up = 1;
	}

	new Float:time = 5000.0 + float(random(3001));
	AnimRotate(g_world, 2.0 * (side * g_pi) / 180.0, 2.0 * (side * g_pi) / 180.0, 2.0 * (side * g_pi) / 180.0,
			time, 0.0, ANIM_FUNC_ANGULER, 0);
}

/* @line 2419 */
remove_cover()
{
	if(0 != g_cover)
	{

		AnimColor(g_cover, 0.0, 0.0, 0.0, 0.0, 500.0, 0.0, ANIM_FUNC_LINEAR);

		while(ANIM_DONE != AnimGetState(g_cover, ANIM_COLOR))
		{
			wait_ms(20);
		}


		Destroy(g_cover);
		g_cover = 0;
	}
}

// Tried up to three times, then the texture of the grid
/* @line 2447 */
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
