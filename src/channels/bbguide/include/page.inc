// What the pages have in common: their place, the title and the ways to the others

#if defined _page_included
	#endinput
#endif
#define _page_included

#include "links.inc"

new Float:g_title_pos[4] = {40.0, 87.0, 0.0, 1.0};
new Float:g_title_color[4] = {0.9686, 0.7137, 0.2352, 1.0};
new g_title_font_size = 17;
new Float:g_area_pos[4] = {80.0, 240.0, 0.0, 1.0}; // of the text
new Float:g_area_width = 496.0;
new Float:g_area_height = 268.0;

// A level deeper
/* @line 42 */
stock open_child_page(url[], args[])
{
	SendMessage(wndGetScene(WND_BG), TAG("INCP"), Self(), 0, 0, 0); // one plane less in the ring
	wait_message(TAG("RECV"));



	xmlLoadStart(url, _, args, XMLLOAD_MAIN);
	wait_xml_load();
	// The new page is there
	Destroy(Self());
}

// A level up
/* @line 63 */
stock open_parent_page(url[], args[])
{
	SendMessage(wndGetScene(WND_BG), TAG("DECP"), Self(), 0, 0, 0); // one plane more
	wait_message(TAG("RECV"));



	xmlLoadStart(url, _, args, XMLLOAD_MAIN);
	wait_xml_load();
	// The new page is there
	Destroy(Self());
}

// The first text of the page
/* @line 81 */
stock create_page_title(parent)
{
	new text[64];
	new plane;


	text{0} = 0;
	if(!get_group_tag_attr("TEXT", "menu_item", 0, "value", text, 64)) { // no title
		return;
	}

	if(!strlen(text)) {
		return;
	}

	plane = CreatePlane(parent);


	imgDecStringStart(text, g_title_font_size, 64, 64, 640);
	if(IMG_DONE != wait_image_decode()) {
		terminate();
	}

	SetLocalScale(plane, float(imgTexWidth()), float(imgTexHeight()), 1.0);



	// From the corner on the left
	SetPos(plane, g_title_pos[0] + float(imgTexWidth()) / 2.0, g_title_pos[1] + float(imgTexHeight()) / 2.0,
			g_title_pos[2], 0);



	SetColor(plane, g_title_color[0], g_title_color[1], g_title_color[2], g_title_color[3]);






	SetTexture(plane, imgTexID(), 0, -1);
}
