// PSBB/main/open.bnx: Small 2.1.0, sc -d1 -t0 -\ -C+ -P+ -;+ KIT=8
// The opening of the channel (menu1.xml): the logo of EA, then the menu

#include <bn>
#include "common/bg.inc"
#include "common/pad_util.inc"

/* @line 13 */
main()
{
	new white; // the screen turns white
	white = CreatePlane(Disp2D(0));
	Hide(white);
	SetPos(white, 320.0, 240.0, 0.0, 0);
	SetScale(white, 640.0, 480.0, 0.0);
	SetColor(white, 1.0, 1.0, 1.0, 0.0);
	AnimColor(white, 1.0, 1.0, 1.0, 1.0, 500.0, 0.0, ANIM_FUNC_LINEAR);
	Show(white);

	new i;
	for(i = 0; i < 50; i++) { sleep; } // waits a moment
	// Then the logo
	new logo;
	logo = create_image("logo");


	SetPos(logo, 320.0, 240.0, 0.0, 0);
	SetColor(logo, 1.0, 1.0, 1.0, 0.0);
	AnimColor(logo, 1.0, 1.0, 1.0, 1.0, 1000.0, 0.0, ANIM_FUNC_LINEAR);
	Show(logo);
	// The window with the background and the music
	load_bg("bg", "", "", 340, 90, 0.6);
	new bg_url[256] = {0}; // background
	get_tag_attr("IMG", "bg", "src", bg_url, 256);
	if(strlen(bg_url))
	{
		send_bg_message_str(TAG("BGIM"), bg_url);
	}
	// The logo stays a while
	for(i = 0; i < 100; i++) { sleep; }

	xmlLoadStart("index.xml", "", _, XMLLOAD_MAIN);
	set_pad_help(0); // waits for the next page
	wait_xml_load();

	return;
}

// Plane of an IMG element
/* @line 57 */
create_image(id[])
{
	new url[64];
	get_tag_attr("IMG", id, "src", url, 64);

	new texture = load_texture(url);
	new plane = create_texture_plane(texture);
	return plane;
}

// Plane of the last texture loaded, as large as the image
/* @line 72 */
create_texture_plane(texture)
{
	new plane = CreatePlane(Disp2D(0));
	Hide(plane);
	SetTexture(plane, texture, 0, -1);
	new Float:width = float(imgTexOrgWidth());
	new Float:height = float(imgTexOrgHeight());
	SetLocalScale(plane, width, height, 0.0);
	return plane;
}

// 0 without the image
/* @line 88 */
load_texture(url[])
{
	imgDecStart(url, 0, 0, -1, 100, 0);
	if(wait_image_decode() == IMG_DONE) {
		new texture = imgTexID();
		return texture;
	}
	return 0;
}
