// venus/uranai/result.bnx: Small 1.8.4, sc -d1 -t0 -\ -C+ -P+ -;+ KIT=5
// The answer of the fortune teller: a picture that scrolls

#include <bn>
#include "venus_server.inc"
/* @files 1 */
#include "venus_sound.inc"

const TILE_MAX = 48;
const LUCK_MAX = 4;

new g_view_height = 250; // of the answer
new g_text[256]; // for the attributes
new g_x_text[8];
new g_y_text[8];

/* @line 20 */
main()
{
	load_background("bg", -1);


	load_sounds();


	new node = CreateNull(Disp2D(0));
	SetPos(node, 0.0, 0.0, 0.0, 0);
	SetScale(node, 1.0, 1.0, 1.0);


	new camera = Camera(0);
	SetPos(camera, 0.0, 0.0, 300.0, 0);
	LookAt(camera, Scene(0), 0.0, 0.0, 0.0, 0, 0.0, 0.0, 0.0);

	SetSystemParam(SYS_PADHELP, 0);

	// A pattern behind everything
	if(get_tag_attr("IMG", "back", "src", g_text, 256))
	{
		imgDecStart(g_text, 0, 0, -1, 100, 0);
		wait_image_decode();
		new tiles[TILE_MAX];
		for(new i; i < TILE_MAX; i++) {
			tiles[i] = CreatePlane(node);
			SetPos(tiles[i], float(i % 8 * 80 + 40), float(i / 8 * 80 + 40), 0.0, 0);
			SetColor(tiles[i], 0.0, 0.0, 0.0, 1.0);
			SetOptionI(tiles[i], TAG("ZSRT"), ZSORT_BACKGROUND);
			SetTexture(tiles[i], imgTexID(), 0);
			SetScale(tiles[i], 80.0, 80.0, 1.0);
			AnimColor(tiles[i], 1.0, 1.0, 1.0, 1.0, 1000.0, 0.0, ANIM_FUNC_LINEAR);
		}
	}


	new paper;
	paper = CreatePlane(node);
	SetPos(paper, 320.0, 224.0, 0.0, 0);
	SetColor(paper, 0.984 * 0.75, 0.91 * 0.75, 0.784 * 0.75, 0.0);
	SetScale(paper, 640.0, 328.0, 1.0);
	SetOptionF(paper, TAG("ZOFS"), -1000.0);


	new title;
	if(get_tag_attr("IMG", "result", "src", g_text, 256)) {
		imgDecStart(g_text, 0, 0, -1, 100, 0);
		title = CreatePlane(node);
		get_tag_attr("IMG", "result", "posX", g_x_text, 8);
		get_tag_attr("IMG", "result", "posY", g_y_text, 8);
		SetPos(title, atof(g_x_text), atof(g_y_text), 0.0, 0);
		SetColor(title, 0.75, 0.75, 0.75, 0.0);
		wait_image_decode();
		SetTexture(title, imgTexID(), 0);
		SetScale(title, float(imgTexOrgWidth()), float(imgTexOrgHeight()), 1.0);
		SetOptionF(title, TAG("ZOFS"), 0.0);
	}


	new luck_title;
	if(get_tag_attr("IMG", "luck4th", "src", g_text, 256)) {
		imgDecStart(g_text, 0, 0, -1, 100, 0);
		luck_title = CreatePlane(node);
		get_tag_attr("IMG", "luck4th", "posX", g_x_text, 8);
		get_tag_attr("IMG", "luck4th", "posY", g_y_text, 8);
		SetPos(luck_title, atof(g_x_text), atof(g_y_text), 0.0, 0);
		SetColor(luck_title, 0.75, 0.75, 0.75, 0.0);
		wait_image_decode();
		SetTexture(luck_title, imgTexID(), 0);
		SetScale(luck_title, float(imgTexOrgWidth()), float(imgTexOrgHeight()), 1.0);
		SetOptionF(luck_title, TAG("ZOFS"), 1.0);
	}


	new up;
	if(get_tag_attr("TEXT", "up", "text", g_text, 256)) { // the arrows
		up = CreateLabel(node);
		get_tag_attr("TEXT", "up", "posX", g_x_text, 8);
		get_tag_attr("TEXT", "up", "posY", g_y_text, 8);
		SetPos(up, atof(g_x_text), atof(g_y_text), 0.0, 0);
		SetColor(up, 0.0, 0.0, 0.0, 0.0);
		SetLocalScale(up, 1.25, 0.74, 1.0);
		SetOptionS(up, TAG("UTF8"), g_text);
		SetOptionF(up, TAG("ZOFS"), 1.0);
		SetOptionI(up, TAG("FSIZ"), 15);
		SetOptionI(up, TAG("HALN"), ALIGN_CENTER);
		SetOptionI(up, TAG("VALN"), ALIGN_CENTER);
	}


	new down;
	if(get_tag_attr("TEXT", "down", "text", g_text, 256)) {
		down = CreateLabel(node);
		get_tag_attr("TEXT", "down", "posX", g_x_text, 8);
		get_tag_attr("TEXT", "down", "posY", g_y_text, 8);
		SetPos(down, atof(g_x_text), atof(g_y_text), 0.0, 0);
		SetColor(down, 0.0, 0.0, 0.0, 0.0);
		SetLocalScale(down, 1.25, 0.74, 1.0);
		SetOptionS(down, TAG("UTF8"), g_text);
		SetOptionF(down, TAG("ZOFS"), 1.0);
		SetOptionI(down, TAG("FSIZ"), 15);
		SetOptionI(down, TAG("HALN"), ALIGN_CENTER);
		SetOptionI(down, TAG("VALN"), ALIGN_CENTER);
	}


	if(get_tag_attr("DATA", "view_height", "value", g_text, 256)) {
		g_view_height = atoi(g_text);
	}


	new answer;
	if(get_tag_attr("IMG", "scroll", "src", g_text, 256)) { // the answer: as long as it needs
		imgDecStart(g_text, 0, 0, -1, 100, 1);
		answer = CreatePlane(node);
		get_tag_attr("IMG", "scroll", "posX", g_x_text, 8);
		get_tag_attr("IMG", "scroll", "posY", g_y_text, 8);
		SetPos(answer, atof(g_x_text), atof(g_y_text), 0.0, 0);
		SetColor(answer, 0.75, 0.75, 0.75, 0.0);

		wait_image_decode();
		SetScale(answer, float(imgOrgWidth()), float(g_view_height), 1.0);
		SetOptionF(answer, TAG("ZOFS"), -2.0);
		Hide(answer);
	}


	new frame;
	frame = CreatePlane(node); // its borders fade
	SetPos(frame, atof(g_x_text), atof(g_y_text), 0.0, 0);
	SetColor(frame, 0.984 * 0.75, 0.91 * 0.75, 0.784 * 0.75, 1.0);

	SetOptionI(frame, TAG("ALPH"), BLEND_SWAP | BLEND_ALPHA);
	SetOptionI(frame, TAG("FDEG"), 1);
	SetScale(frame, 64.0 + float(imgOrgWidth()), 2.0 + float(g_view_height), 1.0);
	SetOptionF(frame, TAG("ZOFS"), -1.0);
	Hide(frame);

	new width = imgOrgWidth();
	new scroll_max = clamp(imgOrgHeight() - g_view_height, 0, imgOrgHeight());
	new scroll;
	new last_scroll = -1;

	AnimColor(paper, 0.984 * 0.75, 0.91 * 0.75, 0.784 * 0.75, 1.0, 200.0, 0.0, ANIM_FUNC_LINEAR);
	AnimColor(title, 0.75, 0.75, 0.75, 1.0, 1000.0, 200.0, ANIM_FUNC_LINEAR);
	AnimColor(answer, 0.75, 0.75, 0.75, 1.0, 1000.0, 200.0, ANIM_FUNC_LINEAR);
	AnimColor(luck_title, 0.75, 0.75, 0.75, 1.0, 1000.0, 200.0, ANIM_FUNC_LINEAR);


	new lucks[LUCK_MAX];
	for(new i; i < LUCK_MAX; i++) {
		if(get_group_tag_attr("IMG", "luck", i, "src", g_text, 256)) { // four kinds of luck
			imgDecStart(g_text, 0, 0, -1, 100, 0);
			lucks[i] = CreatePlane(node);
			get_group_tag_attr("IMG", "luck", i, "posX", g_x_text, 8);
			get_group_tag_attr("IMG", "luck", i, "posY", g_y_text, 8);
			SetColor(lucks[i], 0.75, 0.75, 0.75, 0.0);
			wait_image_decode();
			SetTexture(lucks[i], imgTexID(), 0);
			SetScale(lucks[i], float(imgTexOrgWidth()), float(imgTexOrgHeight()), 1.0);
			SetPos(lucks[i], atof(g_x_text) + float(imgTexOrgWidth()) / 2.0, atof(g_y_text), 0.0, 0);
			SetOptionF(lucks[i], TAG("ZOFS"), 1.0);
			AnimColor(lucks[i], 0.75, 0.75, 0.75, 1.0, 1000.0, 200.0, ANIM_FUNC_LINEAR);
		}
	}


	SetSystemParam(SYS_PADHELP, PADHELP_CROSS);
	wait_ms(200);

	for(;;)
	{
		new msg, a, b, c;
		new held, pressed;
		PadState(held, pressed);

		if(pressed & PAD_CROSS)
		{
			play_se(SE_ITEM_CANCEL);

			SetSystemParam(SYS_PADHELP, 0);

			new curtain = CreatePlane(Disp2D(0));
			SetPos(curtain, 320.0, 224.0, 0.0, 0);
			SetColor(curtain, 0.0, 0.0, 0.0, 0.0);
			SetScale(curtain, 640.0, 448.0, 1.0);
			SetOptionI(curtain, TAG("ZSRT"), ZSORT_OVERLAY);
			AnimColor(curtain, 0.0, 0.0, 0.0, 1.0, 500.0, 0.0, ANIM_FUNC_LINEAR);

			wait_ms(500);
			Destroy(node);

			get_tag_attr("LINK", "back", "href", g_text, 256);
			xmlLoadStart(g_text, "", "", XMLLOAD_MAIN);
			wait_xml_load();
			Destroy(Self());
		}

		if(held & PAD_UP)
		{
			scroll = clamp(scroll - 4, 0, scroll_max);
		}
		if(held & PAD_DOWN)
		{
			scroll = clamp(scroll + 4, 0, scroll_max);
		}

		// The part of the answer that is seen
		if(last_scroll != scroll)
		{



			imgTrimStart(0, scroll, width, g_view_height);
			if(wait_image_trim() == IMG_DONE) {
				SetTexture(answer, imgTexID(), 0);
				Show(answer);
				Show(frame);
			}
			last_scroll = scroll;


			if(0 == scroll) { Hide(up); } else { Show(up); }
			if(scroll == scroll_max) { Hide(down); } else { Show(down); }

		}
		// The arrows blink
		if(ANIM_DONE == AnimGetState(up, ANIM_COLOR)) {
			new Float:alpha;
			GetColor(up, _, _, _, alpha);
			if(0.25 == alpha) {
				AnimColor(up, 0.0, 0.0, 0.0, 1.0, 1000.0, 0.0, ANIM_FUNC_LINEAR);
				AnimColor(down, 0.0, 0.0, 0.0, 1.0, 1000.0, 0.0, ANIM_FUNC_LINEAR);
			} else {
				AnimColor(up, 0.0, 0.0, 0.0, 0.25, 1000.0, 0.0, ANIM_FUNC_LINEAR);
				AnimColor(down, 0.0, 0.0, 0.0, 0.25, 1000.0, 0.0, ANIM_FUNC_LINEAR);
			}
		}

		while(RecvMessage(msg, a, b, c)) // throw away the messages
		{
		}

		sleep;
	}
}
