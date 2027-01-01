// The images and the links of the theater

#if defined _theater_included
	#endinput
#endif
#define _theater_included

const TRY_MAX = 10;

new g_text[256];

// In parts of 160 pixels
/* @line 33 */
stock create_background(parent, planes[], node, id[], Float:zoffs, Float:alpha, number)
{
	new element;
	new url[256];

	element = domFindTag(node, "IMG", id, 0);
	if(domGetData(element, "src", url, 256)) {
		if(number >= 0) { // the "X" of the name
			new digits[1];
			sprintf(digits, "%d", number);
			replace_all(g_text, url, "X", digits, 256);
		} else {
			sprintf(g_text, "%s", url);
		}

		if(load_image(g_text, 1)) {
			for(new i; i < imgWidth() / 160; i++) {
				imgTrimStart(i * 160, 0, 160, imgHeight());
				if(wait_image_trim() == IMG_DONE) {
					planes[i] = CreatePlane(parent);
					SetOptionF(planes[i], TAG("ZOFS"), zoffs);
					SetPos(planes[i], float(i * 160 + 80), 224.0, 0.0, 0);
					SetColor(planes[i], 0.75, 0.75, 0.75, alpha);
					SetTexture(planes[i], imgTexID(), 0, -1);
					SetScale(planes[i], float(imgTexOrgWidth()), float(imgTexOrgHeight()), 1.0);
				}
			}
		}
	}
}

/* @line 78 */
stock wait_anim(obj, type)
{
	while(AnimGetState(obj, type)) { sleep; }
}

// An image at the place that its element gives
/* @line 86 */
stock create_item(parent, node, id[], number)
{
	static url[256];

	new plane;
	new Float:pos[2];
	new element;

	element = domFindTag(node, "IMG", id, 0);
	if(domGetData(element, "pos_x", g_text, 256)) { pos[0] = atof(g_text); }
	if(domGetData(element, "pos_y", g_text, 256)) { pos[1] = atof(g_text); }
	if(domGetData(element, "src", url, 256)) {
		if(number >= 0) { // the "X" of the name
			new digits[1];
			sprintf(digits, "%d", number);
			replace_all(g_text, url, "X", digits, 256);
		} else {
			sprintf(g_text, "%s", url);
		}

		if(load_image(g_text, 0)) {
			plane = CreatePlane(parent);
			SetPos(plane, pos[0], pos[1], 0.0, 0);
			SetColor(plane, 0.75, 0.75, 0.75, 0.0);
			SetTexture(plane, imgTexID(), 0, -1);
			SetLocalScale(plane, float(imgTexWidth()), float(imgTexHeight()), 1.0);
		}
	}
	return plane;
}

/* @line 120 */
stock create_curtain(parent, Float:zoffs)
{
	new curtain;

	curtain = CreatePlane(parent);
	SetPos(curtain, 320.0, 224.0, 0.0, 0);
	SetColor(curtain, 0.0, 0.0, 0.0, 1.0);
	SetScale(curtain, 640.0, 448.0, 1.0);
	SetOptionF(curtain, TAG("ZOFS"), zoffs);

	return curtain;
}

/* @line 136 */
stock fade_curtain(curtain, Float:time, Float:alpha)
{
	AnimColor(curtain, 0.0, 0.0, 0.0, alpha, time, 0.0, ANIM_FUNC_FASTER);
	wait_anim(curtain, ANIM_COLOR);
}

// With its argument, or with the season
/* @line 145 */
stock open_link(id[], menu)
{
	new url[256];
	new arg[256];
	new season[4];
	new node;

	node = domFindTag(domRoot(), "LINK", id, 0);
	if(domGetData(node, "href", url, 256)) {
		if(domGetData(node, "arg", arg, 256)) {
			xmlLoadStart(url, _, arg, XMLLOAD_MAIN);
		} else if(domGetData(node, "season", season, 4)) {
			sprintf(g_text, "season=%s&menu=%d", season, menu);
			xmlLoadSetPost(XMLPOST_FORM, g_text, 0);
			xmlLoadStart(url, _, _, XMLLOAD_MAIN);
		} else {
			xmlLoadStart(url, _, _, XMLLOAD_MAIN);
		}
		wait_xml_load();
	}
}

// Ten attempts, then a message
/* @line 224 */
stock load_image(url[], flags)
{
	for(new i; i < TRY_MAX; i++) {
		if(0 == flags) { // redundant as written
			imgDecStart(url, 0, 0, -1, 100, 0);
		} else {
			imgDecStart(url, 0, 0, -1, 100, flags);
		}
		if(wait_image_decode() == IMG_DONE) {
			return 1;
		}
		sleep;
	}
	run_msgbox(MSGBOX_ERROR, "イメージの読込みに失敗しました。", "", "", 0);

	return 0;
}
