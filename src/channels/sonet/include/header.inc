// The images at the top and at the bottom of a page: the groups "header" and "footer"

#if defined _header_included
	#endinput
#endif
#define _header_included

#include <bn>

public header_image1; // out of the screen, on the left
public header_image2; // in the top left corner
public footer_image;
new Float:g_header_pos1[3]; // not read
new Float:g_header_pos2[3]; // not read

// Creates those that the page has, hidden
stock create_header()
{
	new count, len; // len is not read
	static Float:pos1[3] = {110.0, 100.0, 0.0};
	static Float:pos2[3] = {160.0, 110.0, 0.0};
	static Float:footer_pos[3] = {580.0, 350.0, 0.0};
	static Float:z;

	// The first image, out of the screen: nothing moves it in
	count = count_group_tags("IMG", "header");
	if(count >= 1) {
		new url[256];
		header_image1 = CreatePlane(Disp2D(0));
		g_header_pos1 = pos1;
		g_header_pos1[0] = -200.0;
		g_header_pos1[1] = pos1[1];
		g_header_pos1[2] = 100.0;
		SetPos(header_image1, -200.0, pos1[1], z, 0);
		SetScale(header_image1, 1.0, 1.0, 1.0);
		SetColor(header_image1, 1.0, 1.0, 1.0, 0.0);
		AttachScript(header_image1, "image_manager");
		SetPubVar(header_image1, "image_width", 0); // its own size
		SetPubVar(header_image1, "image_height", 0);
		SetPubVar(header_image1, "prev_scale", 200.0);
		len = get_group_tag_attr("IMG", "header", 0, "src", url, 256);
		SendMessageStr(header_image1, TAG("DCDE"), url);
		SetOptionI(header_image1, TAG("ZSRT"), ZSORT_OVERLAY);
		AnimColor(header_image1, 1.0, 1.0, 1.0, 0.0, 0.0, 0.0, ANIM_FUNC_LINEAR);
	}

	// The second one
	count = count_group_tags("IMG", "header");
	if(count == 2) {
		new url[256];
		header_image2 = CreatePlane(Disp2D(0));
		g_header_pos2 = pos2;
		g_header_pos2[0] = -315.0;
		g_header_pos2[1] = pos2[1];
		g_header_pos2[2] = 100.0;
		SetPos(header_image1, -315.0, pos2[1], pos2[2], 0); // NOTE: bug: header_image2 stays in the corner
		SetScale(header_image2, 1.0, 1.0, 1.0);
		SetColor(header_image2, 1.0, 1.0, 1.0, 0.0);
		AttachScript(header_image2, "image_manager");
		SetPubVar(header_image2, "image_width", 0);
		SetPubVar(header_image2, "image_height", 0);
		SetPubVar(header_image2, "prev_scale", 315.0);
		len = get_group_tag_attr("IMG", "header", 1, "src", url, 256);
		SendMessageStr(header_image2, TAG("DCDE"), url);
		SetOptionI(header_image2, TAG("ZSRT"), ZSORT_OVERLAY);
		AnimColor(header_image2, 1.0, 1.0, 1.0, 0.0, 0.0, 0.0, ANIM_FUNC_LINEAR);
	}

	// The image at the bottom
	count = count_group_tags("IMG", "footer");
	if(count == 1) {
		new url[256];
		footer_image = CreatePlane(Disp2D(0));
		SetPos(footer_image, footer_pos[0], footer_pos[1], footer_pos[2], 0);
		SetScale(footer_image, 1.0, 1.0, 1.0);
		SetColor(footer_image, 1.0, 1.0, 1.0, 0.0);
		AttachScript(footer_image, "image_manager");
		SetPubVar(footer_image, "image_width", 0);
		SetPubVar(footer_image, "image_height", 0);
		SetPubVar(footer_image, "prev_scale", 60.0);
		len = get_group_tag_attr("IMG", "footer", 0, "src", url, 256);
		SendMessageStr(footer_image, TAG("DCDE"), url);
		SetOptionI(footer_image, TAG("ZSRT"), ZSORT_OVERLAY);
		AnimColor(footer_image, 1.0, 1.0, 1.0, 0.0, 0.0, 0.0, ANIM_FUNC_LINEAR);
	}
}

stock show_header()
{
	if(is_header1_ready()) { AnimColor(header_image1, 1.0, 1.0, 1.0, 1.0, 0.0, 0.0, ANIM_FUNC_LINEAR); }
	if(is_header2_ready()) { AnimColor(header_image2, 1.0, 1.0, 1.0, 1.0, 0.0, 0.0, ANIM_FUNC_LINEAR); }
}

stock show_footer()
{
	if(is_footer_ready()) { AnimColor(footer_image, 1.0, 1.0, 1.0, 0.7, 1000.0, 0.0, ANIM_FUNC_LINEAR); }
}

// At every frame: each appears when its image is there
stock show_header_footer()
{
	show_header();
	show_footer();
}

stock is_header1_ready()
{
	return header_image1 && GetPubVar(header_image1, "decoded");
}

stock is_header2_ready()
{
	return header_image2 && GetPubVar(header_image2, "decoded");
}

stock is_footer_ready()
{
	return footer_image && GetPubVar(footer_image, "decoded");
}
