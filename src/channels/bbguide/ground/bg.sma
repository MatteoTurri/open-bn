// ground/bg.bnx: Small 2.1.0, sc -d1 -t0 -\ -C+ -P+ -;+ KIT=9
// The window behind the guide: a cloud, the window of the pages and four rings of planes

#include <bn>
#include "screen.inc"
#include "terminate.inc"
/* @files 5 */
#include "rings.inc"
#include "read_rings.inc"



/* @line 27 */
main()
{
	for(new ring; ring < RING_MAX; ring++) {
		g_ring_alpha_pow[ring][0] = 0.7; // each plane is fainter than the one before
		g_ring_alpha_pow[ring][1] = 0.5;
		g_ring_alpha_pow[ring][2] = 0.3;
		g_ring_move_tick[ring] = 0;
		g_premove_pending[ring] = 1;
		g_ring_spin[ring] = -0.004;
	}
	g_cloud_color[0] = 0.3;
	g_cloud_color[1] = 0.5;
	g_cloud_color[2] = 1.0;
	g_cloud_color[3] = 0.3;

	g_ring_move_pending = 0;

	new Float:base_pos[3]; // where the camera of the page was, for "LINK"
	base_pos[0] = 0.0;
	base_pos[1] = 0.0;
	base_pos[2] = 0.0;

	new Float:base_quat[4];
	base_quat[0] = 0.0;
	base_quat[1] = 1.0;
	base_quat[2] = 0.0;
	base_quat[3] = 0.0;

	new Float:home_quat[4]; // this camera at rest
	home_quat[0] = 0.0;
	home_quat[1] = 1.0;
	home_quat[2] = 0.0;
	home_quat[3] = 0.0;

	SetPos(Camera(0), 0.0, 0.0, 0.0, 0);
	SetQuat(Camera(0), home_quat[0], home_quat[1], home_quat[2], home_quat[3], 0);
	{
		new Float:screen_w, Float:screen_h, Float:x, Float:y, Float:z;
		get_screen_size(screen_w, screen_h);
		map_screen_point(x, y, z, 0.5 * screen_w, 0.5 * screen_h, Camera(0)); // the middle of the screen
		g_screen_z = z;
	}



	new cover;
	new cover_fading;
	// Black, until "STRT"
	cover = CreatePlane(Disp2D(0));
	SetColor(cover, 0.0, 0.0, 0.0, 1.0);
	SetPos(cover, 320.0, 224.0, 0.0, 0);
	SetLocalScale(cover, 640.0, 480.0, 1.0);
	SetOptionI(cover, TAG("ZSRT"), ZSORT_OVERLAY);





	new cloud_id; // always 0
	g_cloud = CreateCloud(Scene(0)); // the space, far away
	SetPos(g_cloud, 0.0, 0.0, -20000.0 * 1.0, 0);
	LookAt(g_cloud, Scene(0), 0.0, 0.0, 0.0, 0, 0.0, 0.0, 0.0);
	SetLocalScale(g_cloud, 1.5 * 10000.0, 1.5 * 10000.0, 1.5 * 10000.0);

	SetOptionP(g_cloud, TAG("CDW\t"), g_cloud_jitter, 4); // a tab, not "CDW ": this is no option

	SetOptionI(g_cloud, TAG("CLID"), cloud_id);
	SetOptionI(g_cloud, TAG("ZSRT"), ZSORT_BACKGROUND);
	SetOptionI(g_cloud, TAG("NSPR"), 25);
	SetOptionI(g_cloud, TAG("NDSP"), 12);
	SetOptionI(g_cloud, TAG("RAYM"), 0);
	SetColor(g_cloud, g_cloud_color[0], g_cloud_color[1], g_cloud_color[2], g_cloud_color[3]); // redundant as written
	SetColor(g_cloud, g_cloud_color[0], g_cloud_color[1], g_cloud_color[2], 0.5); // it fades out at once
	AnimColor(g_cloud, g_cloud_color[0], g_cloud_color[1], g_cloud_color[2], 0.0, 20.0, 0.0, ANIM_FUNC_LINEAR);



	new layer1;
	// Two layers of stars
	layer1 = CreatePlane(Scene(0));
	SetPos(layer1, 0.0, 0.0, 1.0 * (40.0 * -g_screen_z), 0);
	LookAt(layer1, Scene(0), 0.0, 0.0, 0.0, 0, 0.0, 0.0, 0.0);
	SetColor(layer1, 1.0, 1.0, 1.0, 0.0);
	SetRot(layer1, 0.0, 0.0, 3.141592, 0, 0);
	SetLocalScale(layer1, 1.0 * (1024.0 * 40.0), 1.0 * (512.0 * 40.0), 1.0 * (1.0 * 40.0));








	imgDecStart("../images/space_layer1.tm2", 0, 0, -1, 100, 0);

	if(IMG_DONE != wait_image_decode())
		terminate();
	SetTexture(layer1, imgTexID(), 0, -1);
	SetOptionI(layer1, TAG("ALPH"), BLEND_ADD);
	SetColor(layer1, 1.0, 1.0, 1.0, 1.0);

	new layer3;
	// The nearer one
	layer3 = CreatePlane(Scene(0));
	SetPos(layer3, 0.0, 0.0, 1.0 * (25.0 * -g_screen_z), 0);
	LookAt(layer3, Scene(0), 0.0, 0.0, 0.0, 0, 0.0, 0.0, 0.0);
	SetColor(layer3, 1.0, 1.0, 1.0, 0.0);
	SetLocalScale(layer3, 1.0 * (1024.0 * 25.0), 1.0 * (512.0 * 25.0), 1.0 * (1.0 * 25.0));








	imgDecStart("../images/space_layer3.tm2", 0, 0, -1, 100, 0);

	if(IMG_DONE != wait_image_decode())
		terminate();
	SetTexture(layer3, imgTexID(), 0, -1);
	SetOptionI(layer3, TAG("ALPH"), BLEND_ADD);
	SetColor(layer3, 1.0, 1.0, 1.0, 1.0);

	// The window of the pages
	g_window = CreatePlane(Disp2D(0));
	LookAt(g_window, Camera(0), 0.0, 0.0, 0.0, 0, 0.0, 0.0, 0.0);
	SetColor(g_window, 1.0, 1.0, 1.0, 0.0);
	SetRot(g_window, 0.0, 0.0, 0.0, 0, 0);
	imgDecStart("../images/window.tm2", 0, 0, -1, 100, 0);
	if(IMG_DONE != wait_image_decode()) {
		terminate();
	}
	SetTexture(g_window, imgTexID(), 0, -1);
	SetOptionI(g_window, TAG("ALPH"), BLEND_ALPHA);
	SetColor(g_window, 1.0, 1.0, 1.0, 1.0);
	SetPos(g_window, 319.99493, 223.99399, 497.28986, 0);

	// With the shape of its image
	g_window_h = float(imgTexHeight());
	g_window_w = float(imgTexWidth());
	SetScale(g_window, 3.28, 3.28 * g_window_h / g_window_w, 1.0);

	new linked;
	new main_scene;
	new main_camera;



	new tex;
	new tex_size[2];
	new msg, a;

	// The page has the rest
	read_ring_params();






	// White
	for(new i; i < 4; i++) {
		g_ring_color[RING_WHATSNEW][i] = g_ring_default_color[i];
	}

	for(new ring = RING_GUIDE; ring < RING_MAX; ring++) {
		for(new i; i < 4; i++) {
			g_ring_color[ring][i] = g_ring_default_color[i];
		}
	}
	for(new ring; ring < RING_MAX; ring++) {
		for(new i; i < 4; i++) {
			g_menu_pos[ring][i] = g_default_menu_pos[i];
		}
	}
	{
		new ring_ids[RING_MAX][16];
		copy_string(ring_ids[RING_WHATSNEW], "img_Ring_WNew", 16);
		copy_string(ring_ids[RING_GUIDE], "img_Ring_Guid", 16);
		copy_string(ring_ids[RING_SUPPORT], "img_Ring_Sprt", 16);
		copy_string(ring_ids[RING_README], "img_Ring_Rdme", 16);
		for(new ring; ring < RING_MAX; ring++) {
			for(new i; i < g_menu_num[ring]; i++) {
				g_ring_nodes[ring][i] = CreateNull(Disp2D(0));
				g_ring_planes[ring][i] = CreatePlane(g_ring_nodes[ring][i]);

				SetPos(g_ring_planes[ring][i], g_ring_pos[ring][0], g_ring_pos[ring][1], g_ring_pos[ring][2], 0);



				SetScale(g_ring_planes[ring][i], g_ring_pos[ring][3], g_ring_pos[ring][3], g_ring_pos[ring][3]);



				SetOptionI(g_ring_planes[ring][i], TAG("ZSRT"), ZSORT_NONE);
				SetOptionI(g_ring_planes[ring][i], TAG("ALPH"), BLEND_ALPHA);

















				SetColor(g_ring_planes[ring][i], g_ring_color[ring][0], g_ring_color[ring][1],
						g_ring_color[ring][2], 0.5);




				SetRot(g_ring_planes[ring][i], g_ring_rot[ring][0], g_ring_rot[ring][1], g_ring_rot[ring][2], 0, 0);



				load_image(tex, ring_ids[ring], tex_size[0], tex_size[1]);

				SetTexture(g_ring_planes[ring][i], tex, 0, -1);
				SetLocalScale(g_ring_planes[ring][i], float(tex_size[0]), float(tex_size[1]), 1.0);
			}
		}
	}




	// The music of the guide
	sndBgmPlay(1);









	for(;;)
	{








		// They always turn
		spin_rings();


		// The page that moved the camera is gone
		if(!wndGetScene(WND_MAIN) && main_scene && linked)
		{
			main_scene = 0;
			main_camera = 0;
			goto release; // a is the one of the last message
		}
		main_scene = wndGetScene(WND_MAIN);
		main_camera = Camera(main_scene);

		new Float:b, Float:c;



		while(RecvMessage(msg, a, b, c))
		{


			// The first page: the rings go back, one plane each
			if(msg == TAG("INRG"))
			{


				g_cur_ring = RING_WHATSNEW;
				if(a == TAG("None")) {
				}
				else if(a == TAG("WNew")) {
					g_cur_ring = RING_WHATSNEW; // redundant as written
				} else if(a == TAG("Guid")) {
					g_cur_ring = RING_GUIDE;
				} else if(a == TAG("Sprt")) {
					g_cur_ring = RING_SUPPORT;
				} else if(a == TAG("Rdme")) {
					g_cur_ring = RING_README;
				}
				if(RINGMOVE_RETURN != g_ring_move_pattern) {
					g_ring_move_pattern = RINGMOVE_RETURN;
					g_ring_move_pending = 1;
				}
			}




			// An item is open: its ring is spread
			if(msg == TAG("DRRG"))
			{




				new none; // no item: nothing to open
				if(a == TAG("None")) {
					none = 1;
				} else if(a == TAG("WNew")) {
					g_cur_ring = RING_WHATSNEW;
				} else if(a == TAG("Guid")) {
					g_cur_ring = RING_GUIDE;
				} else if(a == TAG("Sprt")) {
					g_cur_ring = RING_SUPPORT;
				} else if(a == TAG("Rdme")) {
					g_cur_ring = RING_README;
				}


				if(!none && RINGMOVE_OPEN != g_ring_move_pattern) {
					g_ring_move_pattern = RINGMOVE_OPEN;
					g_ring_move_pending = 1;
				}
			}


			// The focus has moved
			if(msg == TAG("FSTR"))
			{



				if(a == TAG("None")) {
				}
				else if(a == TAG("WNew")) {
					g_cur_ring = RING_WHATSNEW;
				} else if(a == TAG("Guid")) {
					g_cur_ring = RING_GUIDE;
				} else if(a == TAG("Sprt")) {
					g_cur_ring = RING_SUPPORT;
				} else if(a == TAG("Rdme")) {
					g_cur_ring = RING_README;
				}
			}



			// It appears, in so much time
			if(msg == TAG("STRT"))
			{
				if(cover) {
					new Float:duration = 2000.0;
					if(Float:a > 0.0) { duration = Float:a; }
					AnimColor(cover, 0.0, 0.0, 0.0, 0.0, duration, 0.0, ANIM_FUNC_LINEAR);

					cover_fading = 1;
				}
			}


			// The camera goes where the one of the page is
			if(msg == TAG("AJST")) // never sent
			{



				new Float:x, Float:y, Float:z, Float:w;

				base_pos[0] = 0.0;
				base_pos[1] = 0.0;
				base_pos[2] = 0.0;
				base_quat[0] = 0.0;
				base_quat[1] = 1.0;
				base_quat[2] = 0.0;
				base_quat[3] = 0.0;

				GetPos(main_camera, x, y, z, main_scene);
				AnimMoveHermite(Camera(0), 1.0 * x * g_pos_follow, 1.0 * y * g_pos_follow,
						1.0 * z * g_pos_follow, 2000.0, 0.0, ANIM_FUNC_EXPONENT, 1.0);




				GetQuat(main_camera, x, y, z, w, main_scene);
				QuatInterp(x, y, z, w, home_quat[0], home_quat[1], home_quat[2], home_quat[3], x, y, z, w,
						g_rot_follow);

				AnimQuat(Camera(0), x, y, z, w, 2000.0, 0.0, ANIM_FUNC_EXPONENT);
			}




			// The one of the page is the new rest
			if(msg == TAG("CRCT")) // never sent
			{
				GetPos(main_camera, base_pos[0], base_pos[1], base_pos[2], main_scene);

				GetQuat(main_camera, base_quat[0], base_quat[1], base_quat[2], base_quat[3], main_scene);


				AnimMoveHermite(Camera(0), 0.0, 0.0, 0.0, 2000.0, 0.0, ANIM_FUNC_EXPONENT, 1.0);

				AnimQuat(Camera(0), home_quat[0], home_quat[1], home_quat[2], home_quat[3], 2000.0, 0.0,
						ANIM_FUNC_EXPONENT);
			}




			// It follows the one of the page
			if(msg == TAG("LINK")) // never sent
			{
				linked = 1;
				g_pos_follow = b;
				g_rot_follow = c;
			}



			// And no more
			if(msg == TAG("RELS")) // never sent
			{
				release:
				g_pos_follow = 0.4;
				g_rot_follow = 0.4;
				base_pos[0] = 0.0; base_pos[1] = 0.0; base_pos[2] = 0.0;
				base_quat[0] = 0.0; base_quat[1] = 1.0;
				base_quat[2] = 0.0; base_quat[3] = 0.0;
				// Back in so much time
				if(a == 1) {
					AnimMoveHermite(Camera(0), 0.0, 0.0, 0.0, b, 0.0, ANIM_FUNC_EXPONENT, 1.0);

					AnimQuat(Camera(0), home_quat[0], home_quat[1], home_quat[2], home_quat[3], b, 0.0,
							ANIM_FUNC_EXPONENT);
				}
				else {
					SetPos(Camera(0), 0.0, 0.0, 0.0, 0);
					SetQuat(Camera(0), home_quat[0], home_quat[1], home_quat[2], home_quat[3], 0);
				}

				linked = 0;
				while(RecvMessage(msg, a, b, c)) // throw away the messages
				{
				}
			}



			// Another cloud
			if(msg == TAG("CPTN")) // never sent
			{
				SetOptionI(g_cloud, TAG("CLID"), a);
			}


			// A level deeper: one plane less
			if(msg == TAG("INCP"))
			{
				new sender = a;
				assert IsValidObject(sender);

				if(RING_WHATSNEW == g_cur_ring || RING_WHATSNEW == g_cur_ring) { // redundant as written
					g_ring_num[RING_WHATSNEW] -= 1;
					if(g_ring_num[RING_WHATSNEW] <= 0) {
						g_ring_num[RING_WHATSNEW] = 1;
					} else if(g_ring_num[RING_WHATSNEW] > g_menu_num[RING_WHATSNEW]) {
						g_ring_num[RING_WHATSNEW] = g_menu_num[RING_WHATSNEW];
					}
				}
				else if(g_cur_ring == RING_GUIDE || g_cur_ring == RING_GUIDE) { // redundant as written
					g_ring_num[RING_GUIDE] -= 1;
					if(g_ring_num[RING_GUIDE] <= 0) {
						g_ring_num[RING_GUIDE] = 1;
					} else if(g_ring_num[RING_GUIDE] > g_menu_num[RING_GUIDE]) {
						g_ring_num[RING_GUIDE] = g_menu_num[RING_GUIDE];
					}
				}
				else if(g_cur_ring == RING_SUPPORT || g_cur_ring == RING_SUPPORT) { // redundant as written
					g_ring_num[RING_SUPPORT] -= 1;
					if(g_ring_num[RING_SUPPORT] <= 0) {
						g_ring_num[RING_SUPPORT] = 1;
					} else if(g_ring_num[RING_SUPPORT] > g_menu_num[RING_SUPPORT]) {
						g_ring_num[RING_SUPPORT] = g_menu_num[RING_SUPPORT];
					}
				} else if(g_cur_ring == RING_README || g_cur_ring == RING_README) { // redundant as written
					g_ring_num[RING_README] -= 1;
					if(g_ring_num[RING_README] <= 0) {
						g_ring_num[RING_README] = 1;
					} else if(g_ring_num[RING_README] > g_menu_num[RING_README]) {
						g_ring_num[RING_README] = g_menu_num[RING_README];
					}
				} else {
					new unused; // never reached
					assert unused;
				}
				SendMessage(sender, TAG("RECV"), 0, 0, 0, 0); // the page can go on
				update_ring_num();
			}


			// A level up: one plane more
			if(msg == TAG("DECP"))
			{
				new sender = a;
				assert IsValidObject(sender);

				if(RING_WHATSNEW == g_cur_ring || RING_WHATSNEW == g_cur_ring) { // redundant as written
					g_ring_num[RING_WHATSNEW] += 1;
					if(g_ring_num[RING_WHATSNEW] <= 0) {
						g_ring_num[RING_WHATSNEW] = 1;
					} else if(g_ring_num[RING_WHATSNEW] > g_menu_num[RING_WHATSNEW]) {
						g_ring_num[RING_WHATSNEW] = g_menu_num[RING_WHATSNEW];
					}
				}
				else if(g_cur_ring == RING_GUIDE || g_cur_ring == RING_GUIDE) { // redundant as written
					g_ring_num[RING_GUIDE] += 1;
					if(g_ring_num[RING_GUIDE] <= 0) {
						g_ring_num[RING_GUIDE] = 1;
					} else if(g_ring_num[RING_GUIDE] > g_menu_num[RING_GUIDE]) {
						g_ring_num[RING_GUIDE] = g_menu_num[RING_GUIDE];
					}
				}
				else if(g_cur_ring == RING_SUPPORT || g_cur_ring == RING_SUPPORT) { // redundant as written
					g_ring_num[RING_SUPPORT] += 1;
					if(g_ring_num[RING_SUPPORT] <= 0) {
						g_ring_num[RING_SUPPORT] = 1;
					} else if(g_ring_num[RING_SUPPORT] > g_menu_num[RING_SUPPORT]) {
						g_ring_num[RING_SUPPORT] = g_menu_num[RING_SUPPORT];
					}
				} else if(g_cur_ring == RING_README || g_cur_ring == RING_README) { // redundant as written
					g_ring_num[RING_README] += 1;
					if(g_ring_num[RING_README] <= 0) {
						g_ring_num[RING_README] = 1;
					} else if(g_ring_num[RING_README] > g_menu_num[RING_README]) {
						g_ring_num[RING_README] = g_menu_num[RING_README];
					}
				} else {
					new unused; // never reached
					assert unused;
				}
				SendMessage(sender, TAG("RECV"), 0, 0, 0, 0); // the page can go on
				update_ring_num();
			}
		}


		// After "INRG" and "DRRG"
		move_rings();
		if(cover && cover_fading)
		{
			if(ANIM_DONE == AnimGetState(cover, ANIM_COLOR)) // it is not seen any more
			{
				Destroy(cover);
				cover = 0;
				cover_fading = 0;
			}
		}
		if(wndGetScene(WND_MAIN))
		{
			if(linked) { // as the camera of the page has moved since "CRCT"
				new Float:x, Float:y, Float:z, Float:w;
				GetOffPos(main_camera, x, y, z, -base_pos[0], -base_pos[1], -base_pos[2], main_scene);


				AnimModMove(Camera(0), 1.0 * x * g_pos_follow, 1.0 * y * g_pos_follow, 1.0 * z * g_pos_follow);



				GetQuat(main_camera, x, y, z, w, main_scene);
				new Float:qx, Float:qy, Float:qz, Float:qw;
				QuatMultiply(qx, qy, qz, qw, x, y, z, w, -base_quat[0], -base_quat[1], -base_quat[2], base_quat[3]);




				QuatMultiply(qx, qy, qz, qw, qx, qy, qz, qw, home_quat[0], home_quat[1], home_quat[2], home_quat[3]);



				QuatInterp(qx, qy, qz, qw, home_quat[0], home_quat[1], home_quat[2], home_quat[3], qx, qy, qz,
						qw, g_rot_follow);


				AnimModQuat(Camera(0), qx, qy, qz, qw);
			}
		}
		sleep;
	}
	return;
}

// 0: the page has not got it
/* @line 629 */
load_image(&tex, id[], &width, &height)
{
	new url[64];
	get_tag_attr("IMG", id, "src", url, 64);
	if(0 == strlen(url)) { return 0; } // without a "src"

	imgDecStart(url, 0, 0, -1, 100, 0);
	if(IMG_DONE != wait_image_decode())
		terminate();
	tex = imgTexID();
	if(0 != tex) {
		width = imgTexOrgWidth();
		height = imgTexOrgHeight();
	}
	return 1;
}

/* @line 652 */
spin_rings()
{
	const Float:HALF_TURN = 3.141593;
	const Float:COLOR_TIME = 10.0;
	if(g_ring_move_pattern == RINGMOVE_RETURN &&
			tickcount() > g_ring_move_tick[RING_WHATSNEW] + floatround(RING_TIME, 1) &&
			tickcount() > g_ring_move_tick[RING_GUIDE] + floatround(RING_TIME, 1) &&
			tickcount() > g_ring_move_tick[RING_SUPPORT] + floatround(RING_TIME, 1) &&
			tickcount() > g_ring_move_tick[RING_README] + floatround(RING_TIME, 1)) {
		// All of them are back
		g_ring_move_pattern = RINGMOVE_MAIN;
	}

	for(new ring; ring < RING_MAX; ring++)
	{







		for(new plane; plane < g_menu_num[ring]; plane++)
		{
			if(g_ring_rot[ring][2] > HALF_TURN) { // not needed: it turns the other way
				g_ring_rot[ring][2] -= HALF_TURN * 2.0;
			}
			SetRot(g_ring_planes[ring][plane], g_ring_rot[ring][0], g_ring_rot[ring][1], g_ring_rot[ring][2], 0, 0);
		}




		g_ring_rot[ring][2] += g_ring_spin[ring];
	}
	if(g_ring_move_pattern == RINGMOVE_OPEN) { // the colors are of move_rings
		return;
	}



	new index;
	for(new ring; ring < RING_MAX; ring++) {
		for(index = 0; index < g_menu_num[ring]; index++) {
			if(0 != index && tickcount() > RING_TIME + g_ring_move_tick[ring]) { // only the first plane is seen
				SetColor(g_ring_planes[ring][index], g_ring_color[ring][0], g_ring_color[ring][1],
						g_ring_color[ring][2], 0.0);
			}


			else if(RINGMOVE_MAIN == g_ring_move_pattern) { // brighter with the focus
				if(RING_WHATSNEW == ring && g_cur_ring == ring) // redundant as written
				{











					AnimColor(g_ring_planes[ring][index], g_ring_color[ring][0], g_ring_color[ring][1],
							g_ring_color[ring][2], 1.0, COLOR_TIME, 0.0, ANIM_FUNC_LINEAR);
				}





				else if(g_cur_ring == ring) {
					AnimColor(g_ring_planes[ring][index], g_ring_color[ring][0], g_ring_color[ring][1],
							g_ring_color[ring][2], 1.0, COLOR_TIME, 0.0, ANIM_FUNC_LINEAR);
				}
				else {




					AnimColor(g_ring_planes[ring][index], g_ring_color[ring][0], g_ring_color[ring][1],
							g_ring_color[ring][2], 0.5, COLOR_TIME, 0.0, ANIM_FUNC_LINEAR);
				}
			}
		}
	}
}

// Spreads or gathers the planes of the rings
/* @line 758 */
update_ring_num()
{
	new Float:x;
	new Float:y;
	new Float:z;
	new Float:end_x;
	new Float:end_y;
	new Float:end_z;
	if(g_ring_move_pattern == RINGMOVE_RETURN) { // all of them go back anyway
		return;
	}
	for(new ring; ring < RING_MAX; ring++) {
		if(g_ring_num[ring] < g_ring_num_backup[ring]) { // a level deeper
			assert g_menu_num[ring] - g_ring_num[ring] >= 0;
			AnimColor(g_window, g_window_r[ring][g_menu_num[ring] - g_ring_num[ring]], g_window_g[ring][g_menu_num[ring] - g_ring_num[ring]], g_window_b[ring][g_menu_num[ring] - g_ring_num[ring]], g_window_a[ring][g_menu_num[ring] - g_ring_num[ring]], RING_TIME, 0.0, ANIM_FUNC_LINEAR); // the window takes the color of the level





			GetPos(g_ring_nodes[ring][0], x, y, z, Disp2D(0));
			end_x = x + g_ring_extension[ring][0] / float(g_menu_num[ring]) * float(g_ring_num[ring] - 1); // the place of the last plane that is seen
			end_y = y + g_ring_extension[ring][1] / float(g_menu_num[ring]) * float(g_ring_num[ring] - 1);
			end_z = z + g_ring_extension[ring][2] / float(g_menu_num[ring]) * float(g_ring_num[ring] - 1);
			for(new i; i < g_ring_num[ring]; i++) { // the others get fainter
				AnimColor(g_ring_planes[ring][i], g_ring_color[ring][0], g_ring_color[ring][1],
						g_ring_color[ring][2], g_ring_color[ring][3] * g_ring_alpha_pow[ring][i + (g_menu_num[ring] - g_ring_num[ring])], RING_TIME, 0.0, ANIM_FUNC_LINEAR);
			}




			// This one goes there and disappears
			for(new i = g_ring_num[ring]; i < g_menu_num[ring]; i++) {
				g_ring_move_tick[ring] = tickcount();
				AnimMoveLine(g_ring_nodes[ring][i], end_x, end_y, end_z, RING_TIME, 0.0, ANIM_FUNC_EXPONENT);








				AnimColor(g_ring_planes[ring][i], g_ring_color[ring][0], g_ring_color[ring][1],
						g_ring_color[ring][2], 0.0, RING_TIME, 0.0, ANIM_FUNC_LINEAR);
			}




			g_ring_num_backup[ring]--;
			printf("iRingNumStateBackup[%d] = [%d]\n", ring, g_ring_num_backup[ring]);
		}
		// A level up
		if(g_ring_num[ring] > g_ring_num_backup[ring])
		{
			assert g_menu_num[ring] - g_ring_num[ring] >= 0;
			GetPos(g_ring_nodes[ring][0], x, y, z, Disp2D(0));
			AnimColor(g_window, g_window_r[ring][g_menu_num[ring] - g_ring_num[ring]],
					g_window_g[ring][g_menu_num[ring] - g_ring_num[ring]],
					g_window_b[ring][g_menu_num[ring] - g_ring_num[ring]],
					g_window_a[ring][g_menu_num[ring] - g_ring_num[ring]], RING_TIME, 0.0, ANIM_FUNC_LINEAR);


			new i;
			for(; i < g_ring_num[ring]; i++) { // back along the line
				g_ring_move_tick[ring] = tickcount();
				AnimMoveLine(g_ring_nodes[ring][i],
						x + g_ring_extension[ring][0] / float(g_menu_num[ring]) * float(i),
						y + g_ring_extension[ring][1] / float(g_menu_num[ring]) * float(i),
						z + g_ring_extension[ring][2] / float(g_menu_num[ring]) * float(i), RING_TIME, 0.0,
						ANIM_FUNC_EXPONENT);




				AnimColor(g_ring_planes[ring][i], g_ring_color[ring][0], g_ring_color[ring][1],
						g_ring_color[ring][2], g_ring_color[ring][3] * g_ring_alpha_pow[ring][i + (g_menu_num[ring] - g_ring_num[ring])], RING_TIME, 0.0, ANIM_FUNC_LINEAR);
			}



			// The ones that are not seen
			for(; i < g_menu_num[ring]; i++) {
				g_ring_move_tick[ring] = tickcount();
				AnimMoveLine(g_ring_nodes[ring][i],
						x + g_ring_extension[ring][0] / float(g_menu_num[ring]) * float(g_ring_num[ring] - 1),
						y + g_ring_extension[ring][1] / float(g_menu_num[ring]) * float(g_ring_num[ring] - 1),
						z + g_ring_extension[ring][2] / float(g_menu_num[ring]) * float(g_ring_num[ring] - 1),
						RING_TIME, 0.0, ANIM_FUNC_EXPONENT);




				AnimColor(g_ring_planes[ring][i], g_ring_color[ring][0], g_ring_color[ring][1],
						g_ring_color[ring][2], 0.0, RING_TIME, RING_TIME / 3.2, ANIM_FUNC_LINEAR);
			}





			g_ring_num_backup[ring]++;
			printf("iRingNumStateBackup[%d] = [%d]\n", ring, g_ring_num_backup[ring]);
		}
	}
}

// To the places of the new state
/* @line 874 */
move_rings()
{
	if(0 == g_ring_move_pending) { return; }
	g_ring_move_pending = 0;
	new Float:x;
	new Float:y;
	new Float:z;
	new step;
	if(RINGMOVE_MAIN == g_ring_move_pattern) { // never reached: a warning, "the state is DEF_RINGMOVE_MAIN"
		printf("[BG]\tNote----------------------------------------------------\n");
		printf("[BG]\tした状態です。intRingMovePattern\t==\tDEF_RINGMOVE_MAIN\n");
		printf("[BG]\tintRingMovePattern\t==\t[%d]\n", g_ring_move_pattern);
		assert g_never;
	}

	else if(g_ring_move_pattern == RINGMOVE_OPEN) {
		for(new ring; ring < RING_MAX; ring++) {
			if(g_cur_ring == ring) { // the ring of the page
				AnimColor(g_window, g_window_r[ring][0], g_window_g[ring][0], g_window_b[ring][0],
						g_window_a[ring][0], RING_TIME, 0.0, ANIM_FUNC_LINEAR);




				// The first move, if the page has one
				if(g_premove_pending[ring] == 1 && (0.0 != g_ring_premove[ring][0] ||
						0.0 != g_ring_premove[ring][1] || 0.0 != g_ring_premove[ring][2])) {


					for(new i; i < g_menu_num[ring]; i++) {
						g_ring_move_tick[ring] = tickcount(); // redundant as written
						AnimMoveLine(g_ring_nodes[ring][i], g_ring_premove[ring][0], g_ring_premove[ring][1],
								g_ring_premove[ring][2], RING_TIME, 0.0, ANIM_FUNC_EXPONENT);
					}






					g_ring_move_tick[ring] = tickcount();
					g_ring_move_pending = 1; // the rest when it has ended
					g_premove_pending[ring] = 0;
					return;
				}
				// Not yet
				if(tickcount() < g_ring_move_tick[ring] + floatround(RING_TIME, 1)) {
					g_ring_move_pending = 1;
					g_premove_pending[ring] = 0;
					return;
				}
				for(new index; index < g_menu_num[ring]; index++) // one plane after the other, along the line
				{
					if(g_menu_num[ring] > 1) {
						step = index;
					} else {
						step = 1; // a single plane moves too
					}
					GetPos(g_ring_nodes[ring][index], x, y, z, Disp2D(0));
					printf("fltRingCol[tmpRing][\tDEF_COLOR_A\t]\t*\tcolPow_a[tmpRing][\tindex\t] == [%f]\n", g_ring_color[ring][3] * g_ring_alpha_pow[ring][index]);
					AnimColor(g_ring_planes[ring][index], g_ring_color[ring][0], g_ring_color[ring][1],
							g_ring_color[ring][2], g_ring_color[ring][3] * g_ring_alpha_pow[ring][index],
							RING_TIME, float(index) * g_move_speed_to[ring], ANIM_FUNC_EXPONENT);





					g_ring_move_tick[ring] = tickcount();
					AnimMoveLine(g_ring_nodes[ring][index], x + g_ring_extension[ring][0] / float(g_menu_num[ring]) * float(step), y + g_ring_extension[ring][1] / float(g_menu_num[ring]) * float(step), z + g_ring_extension[ring][2] / float(g_menu_num[ring]) * float(step), RING_TIME, float(index) * g_move_speed_to[ring], ANIM_FUNC_EXPONENT);
				}
			}
			else
			{



				// The other rings disappear
				for(new i; i < g_menu_num[ring]; i++) {
					AnimColor(g_ring_planes[ring][i], g_ring_color[ring][0], g_ring_color[ring][1],
							g_ring_color[ring][2], 0.0, RING_TIME, float(i) * g_move_speed_to[ring], ANIM_FUNC_EXPONENT);
				}
			}






			g_premove_pending[ring] = 1;
		}
	}
	else if(g_ring_move_pattern == RINGMOVE_RETURN) {
		AnimColor(g_window, 1.0, 1.0, 1.0, 0.0, RING_TIME, 0.0, ANIM_FUNC_LINEAR); // no window on the first page







		for(new ring; ring < RING_MAX; ring++) {
			for(new i; i < g_menu_num[ring]; i++) {
				GetPos(g_ring_nodes[ring][i], x, y, z, 0);
				if(0.0 != x || 0.0 != y || 0.0 != z) { // back to its place
					g_ring_move_tick[ring] = tickcount();
					AnimMoveLine(g_ring_nodes[ring][i], 0.0, 0.0, 0.0, RING_TIME, 0.0, ANIM_FUNC_EXPONENT);
				}






				// Only the first plane is seen
				if(0 != i)
				{
					AnimColor(g_ring_planes[ring][i], g_ring_color[ring][0], g_ring_color[ring][1],
							g_ring_color[ring][2], 0.0, RING_TIME, 0.0, ANIM_FUNC_LINEAR);





					continue;
				}
				if(RING_WHATSNEW == g_cur_ring && g_cur_ring == ring) // redundant as written
				{











					AnimColor(g_ring_planes[RING_WHATSNEW][i], g_ring_color[RING_WHATSNEW][0],
							g_ring_color[RING_WHATSNEW][1], g_ring_color[RING_WHATSNEW][2], 1.0, RING_TIME, 0.0, ANIM_FUNC_LINEAR);
				}





				else if(RING_WHATSNEW != g_cur_ring && RING_WHATSNEW == ring) // redundant as written
				{











					AnimColor(g_ring_planes[RING_WHATSNEW][i], g_ring_color[RING_WHATSNEW][0],
							g_ring_color[RING_WHATSNEW][1], g_ring_color[RING_WHATSNEW][2], 0.5, RING_TIME, 0.0, ANIM_FUNC_LINEAR);
				}





				else if(g_cur_ring == ring) { // brighter with the focus
					AnimColor(g_ring_planes[ring][i], g_ring_color[ring][0], g_ring_color[ring][1],
							g_ring_color[ring][2], 1.0, RING_TIME, 0.0, ANIM_FUNC_LINEAR);
				}
				else {




					AnimColor(g_ring_planes[ring][i], g_ring_color[ring][0], g_ring_color[ring][1],
							g_ring_color[ring][2], 0.5, RING_TIME, 0.0, ANIM_FUNC_LINEAR);
				}
			}
		}
	}
}
