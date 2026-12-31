// The buttons of a menu: the MENU elements, each with two pictures

#if defined _menu_included
	#endinput
#endif
#define _menu_included

#include "util.inc"
#include "tags.inc"

stock g_menu_planes[MENU_MAX];
stock Float:g_menu_color[MENU_MAX][4];
stock Float:g_menu_pos[MENU_MAX][3];
stock Float:g_menu_scale[MENU_MAX][3];
stock Float:g_menu_rot[MENU_MAX][3];
stock g_menu_link[MENU_MAX][32]; // id of a LINK element
stock g_menu_crs[MENU_MAX]; // textures
stock g_menu_src[MENU_MAX]; // of the selected one
stock g_menu_count;

/* @line 40 */
stock menu_count()
{
	return g_menu_count;
}

// -1 when an image that must be there is not
/* @line 50 */
stock create_menu(parent, Float:alpha)
{
	new tag[] = "MENU";
	new id[4];
	new text[64];

	for(new i; i < MENU_MAX; i++) {
		sprintf(id, "menu_%d", i);
		if(0 == get_tag_floats(tag, id, "pos", g_menu_pos[i], 3)) { break; } // no more buttons

		g_menu_planes[i] = CreatePlane(parent);
		SetColor(g_menu_planes[i], 0.0, 0.0, 0.0, 0.0); // show_menu lights it

		g_menu_count++;

		get_tag_attr(tag, id, "type", text, 64);
		if(0 != strcmp("none", text)) { // "none": no pictures
			get_tag_attr(tag, id, "src", text, 64);
			g_menu_src[i] = load_texture(g_menu_planes[i], text, 10);
			text[0] = 0;

			get_tag_attr(tag, id, "crs", text, 64);
			if(strlen(text)) { // only one picture without it
				xmlMakeFullPath(text, 64);
				g_menu_crs[i] = load_texture(g_menu_planes[i], text, 10);
			} else {
				g_menu_crs[i] = g_menu_src[i];
			}
			SetTexture(g_menu_planes[i], g_menu_crs[i], 0); // not selected


			if(0 == g_menu_src[i] || 0 == g_menu_crs[i]) {
				get_tag_attr(tag, id, "imp", text, 64);
				if(atoi(text)) { return -1; } // important: "1"

			}
		}

		get_tag_floats(tag, id, "pos", g_menu_pos[i], 3);
		SetPos(g_menu_planes[i], g_menu_pos[i][0], g_menu_pos[i][1], g_menu_pos[i][2], 0);




		get_tag_floats(tag, id, "scale", g_menu_scale[i], 3);
		SetScale(g_menu_planes[i], g_menu_scale[i][0], g_menu_scale[i][1], g_menu_scale[i][2]);




		get_tag_floats(tag, id, "rotate", g_menu_rot[i], 3);
		SetRot(g_menu_planes[i], g_menu_rot[i][0], g_menu_rot[i][1], g_menu_rot[i][2], 0, 0);




		get_tag_floats(tag, id, "color", g_menu_color[i], 4);
		SetColor(g_menu_planes[i], g_menu_color[i][0], g_menu_color[i][1], g_menu_color[i][2],
				alpha * g_menu_color[i][3]);



		get_tag_attr(tag, id, "link", g_menu_link[i], 32);

		SetOptionI(g_menu_planes[i], TAG("ZSRT"), ZSORT_NONE);
		SetOptionI(g_menu_planes[i], TAG("ALPH"), BLEND_ALPHA);
	}

	return g_menu_count;
}

/* @line 124 */
stock fade_menu(Float:alpha, Float:duration)
{
	if(0 == g_menu_count) { return; }

	for(new i; i < g_menu_count; i++) {
		AnimColor(g_menu_planes[i], g_menu_color[i][0], g_menu_color[i][1], g_menu_color[i][2],
				alpha * g_menu_color[i][3], duration, 0.0, ANIM_FUNC_LINEAR);
	}
}
