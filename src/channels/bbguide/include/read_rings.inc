// The rings as the page has them

/* @line 4 */
stock read_ring_params()
{
	new Float:value;
	new text[64];
	new index;
	get_tag_attr("IMG", "win_WNew", "color_r1", text, 64); // the colors of the window: a set for each level
	g_window_r[RING_WHATSNEW][index] = atof(text);
	get_tag_attr("IMG", "win_WNew", "color_g1", text, 64);
	g_window_g[RING_WHATSNEW][index] = atof(text);
	get_tag_attr("IMG", "win_WNew", "color_b1", text, 64);
	g_window_b[RING_WHATSNEW][index] = atof(text);
	get_tag_attr("IMG", "win_WNew", "color_a1", text, 64);
	g_window_a[RING_WHATSNEW][index] = atof(text);
	index = 0;
	get_tag_attr("IMG", "win_Guid", "color_r1", text, 64);
	g_window_r[RING_GUIDE][index] = atof(text);
	get_tag_attr("IMG", "win_Guid", "color_g1", text, 64);
	g_window_g[RING_GUIDE][index] = atof(text);
	get_tag_attr("IMG", "win_Guid", "color_b1", text, 64);
	g_window_b[RING_GUIDE][index] = atof(text);
	get_tag_attr("IMG", "win_Guid", "color_a1", text, 64);
	g_window_a[RING_GUIDE][index] = atof(text);
	index++;
	get_tag_attr("IMG", "win_Guid", "color_r2", text, 64);
	g_window_r[RING_GUIDE][index] = atof(text);
	get_tag_attr("IMG", "win_Guid", "color_g2", text, 64);
	g_window_g[RING_GUIDE][index] = atof(text);
	get_tag_attr("IMG", "win_Guid", "color_b2", text, 64);
	g_window_b[RING_GUIDE][index] = atof(text);
	get_tag_attr("IMG", "win_Guid", "color_a2", text, 64);
	g_window_a[RING_GUIDE][index] = atof(text);
	index++;
	get_tag_attr("IMG", "win_Guid", "color_r3", text, 64);
	g_window_r[RING_GUIDE][index] = atof(text);
	get_tag_attr("IMG", "win_Guid", "color_g3", text, 64);
	g_window_g[RING_GUIDE][index] = atof(text);
	get_tag_attr("IMG", "win_Guid", "color_b3", text, 64);
	g_window_b[RING_GUIDE][index] = atof(text);
	get_tag_attr("IMG", "win_Guid", "color_a3", text, 64);
	g_window_a[RING_GUIDE][index] = atof(text);

	index = 0;
	get_tag_attr("IMG", "win_Sprt", "color_r1", text, 64);
	g_window_r[RING_SUPPORT][index] = atof(text);
	get_tag_attr("IMG", "win_Sprt", "color_g1", text, 64);
	g_window_g[RING_SUPPORT][index] = atof(text);
	get_tag_attr("IMG", "win_Sprt", "color_b1", text, 64);
	g_window_b[RING_SUPPORT][index] = atof(text);
	get_tag_attr("IMG", "win_Sprt", "color_a1", text, 64);
	g_window_a[RING_SUPPORT][index] = atof(text);
	index++;
	get_tag_attr("IMG", "win_Sprt", "color_r2", text, 64);
	g_window_r[RING_SUPPORT][index] = atof(text);
	get_tag_attr("IMG", "win_Sprt", "color_g2", text, 64);
	g_window_g[RING_SUPPORT][index] = atof(text);
	get_tag_attr("IMG", "win_Sprt", "color_b2", text, 64);
	g_window_b[RING_SUPPORT][index] = atof(text);
	get_tag_attr("IMG", "win_Sprt", "color_a2", text, 64);
	g_window_a[RING_SUPPORT][index] = atof(text);
	index++;
	get_tag_attr("IMG", "win_Sprt", "color_r3", text, 64);
	g_window_r[RING_SUPPORT][index] = atof(text);
	get_tag_attr("IMG", "win_Sprt", "color_g3", text, 64);
	g_window_g[RING_SUPPORT][index] = atof(text);
	get_tag_attr("IMG", "win_Sprt", "color_b3", text, 64);
	g_window_b[RING_SUPPORT][index] = atof(text);
	get_tag_attr("IMG", "win_Sprt", "color_a3", text, 64);
	g_window_a[RING_SUPPORT][index] = atof(text);

	index = 0;
	get_tag_attr("IMG", "win_Rdme", "color_r1", text, 64);
	g_window_r[RING_README][index] = atof(text);
	get_tag_attr("IMG", "win_Rdme", "color_g1", text, 64);
	g_window_g[RING_README][index] = atof(text);
	get_tag_attr("IMG", "win_Rdme", "color_b1", text, 64);
	g_window_b[RING_README][index] = atof(text);
	get_tag_attr("IMG", "win_Rdme", "color_a1", text, 64);
	g_window_a[RING_README][index] = atof(text);
	index++;
	get_tag_attr("IMG", "win_Rdme", "color_r2", text, 64);
	g_window_r[RING_README][index] = atof(text);
	get_tag_attr("IMG", "win_Rdme", "color_g2", text, 64);
	g_window_g[RING_README][index] = atof(text);
	get_tag_attr("IMG", "win_Rdme", "color_b2", text, 64);
	g_window_b[RING_README][index] = atof(text);
	get_tag_attr("IMG", "win_Rdme", "color_a2", text, 64);
	g_window_a[RING_README][index] = atof(text);


	// What's new
	get_tag_attr("IMG", "img_Ring_WNew", "x", text, 64);
	value = atof(text);
	g_ring_pos[RING_WHATSNEW][0] = value;
	get_tag_attr("IMG", "img_Ring_WNew", "y", text, 64);
	value = atof(text);
	g_ring_pos[RING_WHATSNEW][1] = value;
	get_tag_attr("IMG", "img_Ring_WNew", "z", text, 64);
	value = atof(text);
	g_ring_pos[RING_WHATSNEW][2] = value;
	get_tag_attr("IMG", "img_Ring_WNew", "scale", text, 64);
	value = atof(text);
	g_ring_pos[RING_WHATSNEW][3] = value;

	get_tag_attr("IMG", "img_Ring_WNew", "moveSpeedTo", text, 64);
	g_move_speed_to[RING_WHATSNEW] = atof(text);
	get_tag_attr("IMG", "img_Ring_WNew", "moveSpeedRet", text, 64);
	g_move_speed_ret[RING_WHATSNEW] = atof(text);

	get_tag_attr("IMG", "img_Ring_WNew", "menunum", text, 64);
	value = atof(text);
	g_menu_num[RING_WHATSNEW] = floatround(value, 1); // as many planes as levels
	g_ring_num[RING_WHATSNEW] = g_menu_num[RING_WHATSNEW];
	g_ring_num_backup[RING_WHATSNEW] = g_menu_num[RING_WHATSNEW];
	if(g_menu_num[RING_WHATSNEW] >= PLANE_MAX) { // "make the number smaller"
		printf("XMLの[IMG]\t[img_Ring_WNew]\t[offset\t]\tの数値を小さくしてください");
		assert g_menu_num[RING_WHATSNEW] < PLANE_MAX;
	}
	if(g_menu_num[RING_WHATSNEW] >= PLANE_MAX) { // never reached
		printf("XMLの[IMG]\t[img_Ring_WNew]\t[menunum]\tの数値を小さくしてください");
		assert g_menu_num[RING_WHATSNEW] < PLANE_MAX;
	}
	// The line of the planes
	get_tag_attr("IMG", "img_Ring_WNew", "extension_x", text, 64);
	g_ring_extension[RING_WHATSNEW][0] = atof(text) + g_ring_pos[RING_WHATSNEW][0] / float(g_menu_num[RING_WHATSNEW]);
	get_tag_attr("IMG", "img_Ring_WNew", "extension_y", text, 64);
	g_ring_extension[RING_WHATSNEW][1] = atof(text) + g_ring_pos[RING_WHATSNEW][1] / float(g_menu_num[RING_WHATSNEW]);
	get_tag_attr("IMG", "img_Ring_WNew", "extension_z", text, 64);
	g_ring_extension[RING_WHATSNEW][2] = atof(text) + g_ring_pos[RING_WHATSNEW][2] / float(g_menu_num[RING_WHATSNEW]);
	// In radians
	get_tag_attr("IMG", "img_Ring_WNew", "rotx", text, 64);
	g_ring_rot[RING_WHATSNEW][0] = atof(text);
	get_tag_attr("IMG", "img_Ring_WNew", "roty", text, 64);
	g_ring_rot[RING_WHATSNEW][1] = atof(text);
	get_tag_attr("IMG", "img_Ring_WNew", "rotz", text, 64);
	g_ring_rot[RING_WHATSNEW][2] = atof(text);

	// The guide
	get_tag_attr("IMG", "img_Ring_Guid", "x", text, 64);
	value = atof(text);
	g_ring_pos[RING_GUIDE][0] = value;
	get_tag_attr("IMG", "img_Ring_Guid", "y", text, 64);
	value = atof(text);
	g_ring_pos[RING_GUIDE][1] = value;
	get_tag_attr("IMG", "img_Ring_Guid", "z", text, 64);
	value = atof(text);
	g_ring_pos[RING_GUIDE][2] = value;
	get_tag_attr("IMG", "img_Ring_Guid", "scale", text, 64);
	value = atof(text);
	g_ring_pos[RING_GUIDE][3] = value;

	get_tag_attr("IMG", "img_Ring_Guid", "moveSpeedTo", text, 64);
	g_move_speed_to[RING_GUIDE] = atof(text);
	get_tag_attr("IMG", "img_Ring_Guid", "moveSpeedRet", text, 64);
	g_move_speed_ret[RING_GUIDE] = atof(text);
	get_tag_attr("IMG", "img_Ring_Guid", "menunum", text, 64);
	value = atof(text);
	g_menu_num[RING_GUIDE] = floatround(value, 1);
	g_ring_num[RING_GUIDE] = g_menu_num[RING_GUIDE];
	g_ring_num_backup[RING_GUIDE] = g_menu_num[RING_GUIDE];
	if(g_menu_num[RING_GUIDE] >= PLANE_MAX) {
		printf("XMLの[IMG]\t[img_Ring_Guid]\t[offset\t]\tの数値を小さくしてください");
		assert g_menu_num[RING_GUIDE] < PLANE_MAX;
	}
	if(g_menu_num[RING_GUIDE] >= PLANE_MAX) { // never reached
		printf("XMLの[IMG]\t[img_Ring_Guid]\t[menunum]\tの数値を小さくしてください");
		assert g_menu_num[RING_GUIDE] < PLANE_MAX;
	}
	get_tag_attr("IMG", "img_Ring_Guid", "extension_x", text, 64);
	g_ring_extension[RING_GUIDE][0] = atof(text) + g_ring_pos[RING_GUIDE][0] / float(g_menu_num[RING_GUIDE]);
	get_tag_attr("IMG", "img_Ring_Guid", "extension_y", text, 64);
	g_ring_extension[RING_GUIDE][1] = atof(text) + g_ring_pos[RING_GUIDE][1] / float(g_menu_num[RING_GUIDE]);
	get_tag_attr("IMG", "img_Ring_Guid", "extension_z", text, 64);
	g_ring_extension[RING_GUIDE][2] = atof(text) + g_ring_pos[RING_GUIDE][2] / float(g_menu_num[RING_GUIDE]);


	get_tag_attr("IMG", "img_Ring_Guid", "rotx", text, 64);
	g_ring_rot[RING_GUIDE][0] = atof(text);
	get_tag_attr("IMG", "img_Ring_Guid", "roty", text, 64);
	g_ring_rot[RING_GUIDE][1] = atof(text);
	get_tag_attr("IMG", "img_Ring_Guid", "rotz", text, 64);
	g_ring_rot[RING_GUIDE][2] = atof(text);

	// The support
	get_tag_attr("IMG", "img_Ring_Sprt", "x", text, 64);
	value = atof(text);
	g_ring_pos[RING_SUPPORT][0] = value;
	get_tag_attr("IMG", "img_Ring_Sprt", "y", text, 64);
	value = atof(text);
	g_ring_pos[RING_SUPPORT][1] = value;
	get_tag_attr("IMG", "img_Ring_Sprt", "z", text, 64);
	value = atof(text);
	g_ring_pos[RING_SUPPORT][2] = value;
	get_tag_attr("IMG", "img_Ring_Sprt", "scale", text, 64);
	value = atof(text);
	g_ring_pos[RING_SUPPORT][3] = value;

	get_tag_attr("IMG", "img_Ring_Sprt", "moveSpeedTo", text, 64);
	g_move_speed_to[RING_SUPPORT] = atof(text);
	get_tag_attr("IMG", "img_Ring_Sprt", "moveSpeedRet", text, 64);
	g_move_speed_ret[RING_GUIDE] = atof(text); // not read; RING_SUPPORT is meant
	get_tag_attr("IMG", "img_Ring_Sprt", "menunum", text, 64);
	value = atof(text);
	g_menu_num[RING_SUPPORT] = floatround(value, 1);
	g_ring_num[RING_SUPPORT] = g_menu_num[RING_SUPPORT];
	g_ring_num_backup[RING_SUPPORT] = g_menu_num[RING_SUPPORT];
	if(g_menu_num[RING_SUPPORT] >= PLANE_MAX) {
		printf("XMLの[IMG]\t[img_Ring_Sprt]\t[offset\t]\tの数値を小さくしてください");
		assert g_menu_num[RING_SUPPORT] < PLANE_MAX;
	}
	if(g_menu_num[RING_SUPPORT] >= PLANE_MAX) { // never reached
		printf("XMLの[IMG]\t[img_Ring_Sprt]\t[menunum]\tの数値を小さくしてください");
		assert g_menu_num[RING_SUPPORT] < PLANE_MAX;
	}

	get_tag_attr("IMG", "img_Ring_Sprt", "extension_x", text, 64);
	g_ring_extension[RING_SUPPORT][0] = atof(text) + g_ring_pos[RING_SUPPORT][0] / float(g_menu_num[RING_SUPPORT]);
	get_tag_attr("IMG", "img_Ring_Sprt", "extension_y", text, 64);
	g_ring_extension[RING_SUPPORT][1] = atof(text) + g_ring_pos[RING_SUPPORT][1] / float(g_menu_num[RING_SUPPORT]);
	get_tag_attr("IMG", "img_Ring_Sprt", "extension_z", text, 64);
	g_ring_extension[RING_SUPPORT][2] = atof(text) + g_ring_pos[RING_SUPPORT][2] / float(g_menu_num[RING_SUPPORT]);

	get_tag_attr("IMG", "img_Ring_Sprt", "rotx", text, 64);
	g_ring_rot[RING_SUPPORT][0] = atof(text);
	get_tag_attr("IMG", "img_Ring_Sprt", "roty", text, 64);
	g_ring_rot[RING_SUPPORT][1] = atof(text);
	get_tag_attr("IMG", "img_Ring_Sprt", "rotz", text, 64);
	g_ring_rot[RING_SUPPORT][2] = atof(text);

	// The readme
	get_tag_attr("IMG", "img_Ring_Rdme", "x", text, 64);
	value = atof(text);
	g_ring_pos[RING_README][0] = value;
	get_tag_attr("IMG", "img_Ring_Rdme", "y", text, 64);
	value = atof(text);
	g_ring_pos[RING_README][1] = value;
	get_tag_attr("IMG", "img_Ring_Rdme", "z", text, 64);
	value = atof(text);
	g_ring_pos[RING_README][2] = value;
	get_tag_attr("IMG", "img_Ring_Rdme", "scale", text, 64);
	value = atof(text);
	g_ring_pos[RING_README][3] = value;

	get_tag_attr("IMG", "img_Ring_Rdme", "moveSpeedTo", text, 64);
	g_move_speed_to[RING_README] = atof(text);
	get_tag_attr("IMG", "img_Ring_Rdme", "moveSpeedRet", text, 64);
	g_move_speed_ret[RING_README] = atof(text);

	get_tag_attr("IMG", "img_Ring_Rdme", "menunum", text, 64);
	value = atof(text);
	g_menu_num[RING_README] = floatround(value, 1);
	g_ring_num[RING_README] = g_menu_num[RING_README];
	g_ring_num_backup[RING_README] = g_menu_num[RING_README];
	if(g_menu_num[RING_README] >= PLANE_MAX) {
		printf("XMLの[IMG]\t[img_Ring_Rdme]\t[offset\t]\tの数値を小さくしてください");
		assert g_menu_num[RING_README] < PLANE_MAX;
	}
	if(g_menu_num[RING_README] >= PLANE_MAX) { // never reached
		printf("XMLの[IMG]\t[img_Ring_Rdme]\t[menunum]\tの数値を小さくしてください");
		assert g_menu_num[RING_README] < PLANE_MAX;
	}

	get_tag_attr("IMG", "img_Ring_Rdme", "extension_x", text, 64);
	g_ring_extension[RING_README][0] = atof(text) + g_ring_pos[RING_README][0] / float(g_menu_num[RING_README]);
	get_tag_attr("IMG", "img_Ring_Rdme", "extension_y", text, 64);
	g_ring_extension[RING_README][1] = atof(text) + g_ring_pos[RING_README][1] / float(g_menu_num[RING_README]);
	get_tag_attr("IMG", "img_Ring_Rdme", "extension_z", text, 64);
	g_ring_extension[RING_README][2] = atof(text) + g_ring_pos[RING_README][2] / float(g_menu_num[RING_README]);

	get_tag_attr("IMG", "img_Ring_Rdme", "rotx", text, 64);
	g_ring_rot[RING_README][0] = atof(text);
	get_tag_attr("IMG", "img_Ring_Rdme", "roty", text, 64);
	g_ring_rot[RING_README][1] = atof(text);
	get_tag_attr("IMG", "img_Ring_Rdme", "rotz", text, 64);
	g_ring_rot[RING_README][2] = atof(text);

	get_tag_attr("IMG", "img_Ring_WNew", "premovex", text, 64);
	if(0 == strcmp(text, "")) {
		g_ring_premove[RING_WHATSNEW][0] = 0.0;
	} else {
		g_ring_premove[RING_WHATSNEW][0] = atof(text);
	}
	get_tag_attr("IMG", "img_Ring_WNew", "premovey", text, 64);
	if(0 == strcmp(text, "")) {
		g_ring_premove[RING_WHATSNEW][1] = 0.0;
	} else {
		g_ring_premove[RING_WHATSNEW][1] = atof(text);
	}
	get_tag_attr("IMG", "img_Ring_WNew", "premovez", text, 64);
	if(0 == strcmp(text, "")) {
		g_ring_premove[RING_WHATSNEW][2] = 0.0;
	} else {
		g_ring_premove[RING_WHATSNEW][2] = atof(text);
	}
	get_tag_attr("IMG", "img_Ring_Guid", "premovex", text, 64);
	if(0 == strcmp(text, "")) {
		g_ring_premove[RING_GUIDE][0] = 0.0;
	} else {
		g_ring_premove[RING_GUIDE][0] = atof(text);
	}
	get_tag_attr("IMG", "img_Ring_Guid", "premovey", text, 64);
	if(0 == strcmp(text, "")) {
		g_ring_premove[RING_GUIDE][1] = 0.0;
	} else {
		g_ring_premove[RING_GUIDE][1] = atof(text);
	}
	get_tag_attr("IMG", "img_Ring_Guid", "premovez", text, 64);
	if(0 == strcmp(text, "")) {
		g_ring_premove[RING_GUIDE][2] = 0.0;
	} else {
		g_ring_premove[RING_GUIDE][2] = atof(text);
	}
	get_tag_attr("IMG", "img_Ring_Sprt", "premovex", text, 64);
	if(0 == strcmp(text, "")) {
		g_ring_premove[RING_SUPPORT][0] = 0.0;
	} else {
		g_ring_premove[RING_SUPPORT][0] = atof(text);
	}
	get_tag_attr("IMG", "img_Ring_Sprt", "premovey", text, 64);
	if(0 == strcmp(text, "")) {
		g_ring_premove[RING_SUPPORT][1] = 0.0;
	} else {
		g_ring_premove[RING_SUPPORT][1] = atof(text);
	}
	get_tag_attr("IMG", "img_Ring_Sprt", "premovez", text, 64);
	if(0 == strcmp(text, "")) {
		g_ring_premove[RING_SUPPORT][2] = 0.0;
	} else {
		g_ring_premove[RING_SUPPORT][2] = atof(text);
	}
	get_tag_attr("IMG", "img_Ring_Rdme", "premovex", text, 64);
	if(0 == strcmp(text, "")) {
		g_ring_premove[RING_README][0] = 0.0;
	} else {
		g_ring_premove[RING_README][0] = atof(text);
	}
	get_tag_attr("IMG", "img_Ring_Rdme", "premovey", text, 64);
	if(0 == strcmp(text, "")) {
		g_ring_premove[RING_README][1] = 0.0;
	} else {
		g_ring_premove[RING_README][1] = atof(text);
	}
	get_tag_attr("IMG", "img_Ring_Rdme", "premovez", text, 64);
	if(0 == strcmp(text, "")) {
		g_ring_premove[RING_README][2] = 0.0;
	} else {
		g_ring_premove[RING_README][2] = atof(text);
	}

	for(new ring; ring < RING_MAX; ring++) { // redundant as written
		g_ring_num[ring] = g_menu_num[ring];
		g_ring_num_backup[ring] = g_menu_num[ring];
	}
}
