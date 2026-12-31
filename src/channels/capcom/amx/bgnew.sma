// amx/bgnew.bnx: Small 1.8.4, sc -d1 -t0 -\ -C+ -P+ -;+ KIT=5
// The window behind the pages with a list of pictures (catan/bg.xml, ...): the page chooses one

#include <bn>
#include "capcom.inc"
#include "util.inc"
#include "pad.inc"
#include "tags.inc"

const PICTURE_MAX = 8;

new g_planes[PICTURE_MAX];
new g_textures[PICTURE_MAX]; // loaded when first shown
new Float:g_colors[PICTURE_MAX][4];
new g_urls[PICTURE_MAX][64];
new g_current;

/* @line 23 */
create_planes()
{
	new tag[] = "IMG";
	new id[8];
	new Float:floats[4];
	new i;

	for(i = 0; i < PICTURE_MAX; i++) {
		sprintf(id, "image_%d", i);
		g_textures[i] = 0;

		if(get_tag_attr(tag, id, "src", g_urls[i], 64) == 1) {
			g_planes[i] = CreatePlane(Disp2D(0));


			get_tag_floats(tag, id, "pos", floats, 4);
			SetPos(g_planes[i], floats[0], floats[1], floats[2], 0);

			get_tag_floats(tag, id, "scale", floats, 4);
			SetScale(g_planes[i], floats[0], floats[1], floats[2]);

			get_tag_floats(tag, id, "color", g_colors[i], 4);


			SetOptionI(g_planes[i], TAG("ZSRT"), ZSORT_NONE);
			SetOptionI(g_planes[i], TAG("ALPH"), BLEND_ALPHA);
		} else {
			g_planes[i] = CreateNull(Disp2D(0));
			g_urls[i][0] = 0; // no picture
			g_colors[i][0] = g_colors[i][1] = g_colors[i][2] = g_colors[i][3] = 0.0;
		}
		SetColor(g_planes[i], 0.0, 0.0, 0.0, 0.0);
		SetRot(g_planes[i], 0.0, 0.0, 0.0, 0, 0);
	}
	g_current = PICTURE_MAX; // none
	show_picture(0);

	return;
}

/* @line 68 */
show_picture(index)
{
	if(PICTURE_MAX <= index) { // none: the old one goes
		if(PICTURE_MAX > g_current) {
			AnimColor(g_planes[g_current], 0.0, 0.0, 0.0, 0.0, 300.0, 0.0, ANIM_FUNC_LINEAR);
		}
		return;
	}

	if(index == g_current) { return; }

	// The first time
	if(0 != g_urls[index][0] && 0 == g_textures[index]) {
		g_textures[index] = load_texture(g_planes[index], g_urls[index], 10);
	}


	if(PICTURE_MAX > g_current) {
		AnimColor(g_planes[g_current], 0.0, 0.0, 0.0, 0.0, 300.0, 0.0, ANIM_FUNC_LINEAR);
	}
	// Fades in over the old one
	AnimColor(g_planes[index], g_colors[index][0], g_colors[index][1], g_colors[index][2], g_colors[index][3],
			300.0, 0.0, ANIM_FUNC_LINEAR);
	g_current = index;

	return;
}

/* @line 97 */
main()
{
	create_planes();

	for(;;) {
		read_commands();
		sleep;
	}
}

/* @line 110 */
read_commands()
{
	new sender, kind, command, param;

	while(RecvMessage(sender, kind, command, param))
	{
		// Not a command
		if(TAG("CAPM") != kind) { continue; }

		if(TAG("CHNG") == command) {
			show_picture(param);
		}
		else
		{
			continue;
		}
		// Done
		SendMessage(sender, TAG("CAPB"), command, TAG("RECV"), 0, 0);
	}


	return;
}
