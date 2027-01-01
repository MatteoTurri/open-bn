// venus/_menu.bnx: Small 1.8.4, sc -d1 -t0 -\ -C+ -P+ -;+ KIT=5
// A menu of Venus & Braves: a frame moves over the items of the picture

#include <bn>
#include "focus.inc"
#include "venus_background.inc"
/* @files 1 */
#include "venus_sound.inc"

const TILE_MAX = 48;
const IMAGE_MAX = 4;
const ITEM_MAX = 10;

new g_focus;
new g_text[256]; // for the attributes
new g_x_text[8];
new g_y_text[8];

/* @line 27 */
main()
{
	load_background("bg", 1000.0);


	load_sounds();


	new node = CreateNull(Disp2D(0));
	SetPos(node, 0.0, 0.0, 0.0, 0);
	SetScale(node, 1.0, 1.0, 1.0);


	new camera = Camera(0);
	SetPos(camera, 0.0, 0.0, 300.0, 0);
	LookAt(camera, Scene(0), 0.0, 0.0, 0.0, 0, 0.0, 0.0, 0.0);

	SetSystemParam(SYS_PADHELP, 0);


	new tiles[TILE_MAX];
	if(get_tag_attr("IMG", "back", "src", g_text, 256)) // a pattern behind everything
	{
		imgDecStart(g_text, 0, 0, -1, 100, 0);
		wait_image_decode();

		for(new i; i < TILE_MAX; i++) {
			tiles[i] = CreatePlane(node);
			SetPos(tiles[i], float(i % 8 * 80 + 40), float(i / 8 * 80 + 40), 0.0, 0);
			SetColor(tiles[i], 0.0, 0.0, 0.0, 1.0);
			SetOptionI(tiles[i], TAG("ZSRT"), ZSORT_BACKGROUND);
			SetTexture(tiles[i], imgTexID(), 0);
			SetScale(tiles[i], 80.0, 80.0, 1.0);
		}
	}




	new paper;
	paper = CreatePlane(node); // stays invisible
	SetPos(paper, 320.0, 224.0, 0.0, 0);
	SetColor(paper, 0.984 * 0.75, 0.91 * 0.75, 0.784 * 0.75, 0.0);
	SetScale(paper, 640.0, 328.0, 1.0);
	SetOptionF(paper, TAG("ZOFS"), -1000.0);



	new images[IMAGE_MAX];
	new image_count;
	image_count = count_group_tags("IMG", "page");
	if(image_count > IMAGE_MAX) {
		printf("(Story main) Error! pageimg_num is over!\n");
		image_count = IMAGE_MAX;
	}
	for(new i; i < image_count; i++) {
		images[i] = CreatePlane(node);
	}
	load_images("page", images);
	for(new i; i < image_count; i++) {
		AnimColor(images[i], 0.75, 0.75, 0.75, 1.0, 200.0, 0.0, ANIM_FUNC_LINEAR);
	}

	for(new i; i < TILE_MAX; i++) {
		AnimColor(tiles[i], 1.0, 1.0, 1.0, 1.0, 200.0, 0.0, ANIM_FUNC_LINEAR);
	}


	new item_count;
	if(get_tag_attr("DATA", "linkbutton", "data", g_text, 256)) {
		item_count = atoi(g_text);
	}

	new items[ITEM_MAX];
	new Float:focus_w[ITEM_MAX], Float:focus_h[ITEM_MAX];
	for(new i; i < item_count; i++) {
		new id[2];
		sprintf(id, "%d", i);
		if(get_tag_attr("LINKBUTTON", id, "text", g_text, 256))
		{

			// Without a text only the focus is seen
			if(0 == g_text[0]) { items[i] = CreatePlane(node); } else {
				items[i] = CreateLabel(node); }
			get_tag_attr("LINKBUTTON", id, "posX", g_x_text, 8);
			get_tag_attr("LINKBUTTON", id, "posY", g_y_text, 8);

			SetPos(items[i], atof(g_x_text), atof(g_y_text), 0.0, 0);
			SetColor(items[i], 0.0, 0.0, 0.0, 0.0);
			SetOptionF(items[i], TAG("ZOFS"), 1.0);
			SetOptionI(items[i], TAG("FSIZ"), 15);
			SetOptionI(items[i], TAG("HALN"), ALIGN_CENTER);
			SetOptionI(items[i], TAG("VALN"), ALIGN_CENTER);
			if(0 == g_text[0]) {
				new scale_x[3], scale_y[3];
				get_tag_attr("LINKBUTTON", id, "scaleX", scale_x, 3);
				get_tag_attr("LINKBUTTON", id, "scaleY", scale_y, 3);

				focus_w[i] = atof(scale_x);
				focus_h[i] = atof(scale_y);
			}
			else {
				focus_w[i] = 60.0;
				focus_h[i] = 60.0;
				SetOptionS(items[i], TAG("UTF8"), g_text);
				AnimColor(items[i], 0.75, 0.75, 0.75, 1.0, 500.0, 0.0, ANIM_FUNC_LINEAR);
			}
		}
	}

	// The frame
	get_tag_attr("IMG", "focus", "src", g_text, 256);
	g_focus = create_focus("focus", g_text, 1.0);
	SetOptionI(g_focus, TAG("ZSRT"), ZSORT_OVERLAY);
	set_focus(g_focus, 0, 0, 0.5, 60.0, 60.0, 1);

	for(;;) {
		if(ANIM_DONE == AnimGetState(images[0], ANIM_COLOR)) {
			break;
		}
		new msg, a, b, c;
		while(0 != RecvMessage(msg, a, b, c)) // throw away the messages
		{
		}
		sleep;
	}

	SetSystemParam(SYS_PADHELP, PADHELP_CIRCLE | PADHELP_CROSS);
	wait_ms(200);

	new last_held = -1;
	new item;

	new cookie[20];
	if(get_tag_attr("DATA", "name", "data", g_text, 256)) { sprintf(cookie, "%s_menu_focus", g_text); } else {
		copy_string(cookie, "menu_focus", 20);
	}
	if(GetCookie(cookie, g_text, 256) == 1) { // the item of the last time
		item = atoi(g_text);
	}
	set_focus(g_focus, items[item], 0, 0.5, focus_w[item], focus_h[item], 1);

	for(;;) {
		if(ANIM_DONE == AnimGetState(g_focus, ANIM_MOVE))
		{
			new held, pressed;
			PadState(held, pressed);
			// A button counts once
			if(held == last_held) { sleep; continue; } else {
				last_held = held;
			}
			if(pressed & PAD_CROSS) // back
			{
				play_se(SE_ITEM_CANCEL);

				SetSystemParam(SYS_PADHELP, 0);
				set_focus(g_focus, 0, 0, 0.5, 60.0, 60.0, 1);
				sprintf(g_text, "%s=%d", cookie, item);
				SetCookie(g_text);
				open_link(node, "LINK", "back", "op=0");
			}
			// The item before
			if(held & PAD_UP) {
				if(item > 0) {
					item--;
					play_se(SE_ITEM_MOVE);

					set_focus(g_focus, items[item], 0, 0.5, focus_w[item], focus_h[item], 1);
				}
			}

			else if(held & PAD_DOWN) { // the next one
				if(item < item_count - 1) {
					item++;
					play_se(SE_ITEM_MOVE);

					set_focus(g_focus, items[item], 0, 0.5, focus_w[item], focus_h[item], 1);
				}
			}

			// Its page
			if(held & PAD_CIRCLE) {
				play_se(SE_ITEM_DECIDE);

				SetSystemParam(SYS_PADHELP, 0);
				set_focus(g_focus, 0, 0, 0.5, 60.0, 60.0, 1);
				sprintf(g_text, "%s=%d", cookie, item);
				SetCookie(g_text);
				new link_id[2];
				sprintf(link_id, "%d", item);
				open_link(node, "LINKBUTTON", link_id);
			}
		}

		new msg, a, b, c;
		while(0 != RecvMessage(msg, a, b, c)) // throw away the messages
		{
		}

		sleep;
	}
}

/* @line 231 */
load_images(group[], images[])
{
	new count = count_group_tags("IMG", group);

	if(count > IMAGE_MAX) {
		printf("(Story page_settexture) Error! pageimg_num is over!\n");
		count = IMAGE_MAX;
	}
	for(new i; i < count; i++) {
		if(get_group_tag_attr("IMG", group, i, "src", g_text, 256)) {
			imgDecStart(g_text, 0, 0, -1, 100, 0);

			get_group_tag_attr("IMG", group, i, "posX", g_x_text, 8);
			get_group_tag_attr("IMG", group, i, "posY", g_y_text, 8);
			SetPos(images[i], atof(g_x_text), atof(g_y_text), 0.0, 0);
			SetColor(images[i], 0.75, 0.75, 0.75, 0.0);

			wait_image_decode();

			SetTexture(images[i], imgTexID(), 0);
			SetScale(images[i], float(imgTexOrgWidth()), float(imgTexOrgHeight()), 1.0);
			SetOptionF(images[i], TAG("ZOFS"), 0.0);
		}
	}




	return count;
}

// Everything goes dark, then another page
/* @line 270 */
open_link(node, tag[], id[], arg[] = "")
{
	SetSystemParam(SYS_PADHELP, 0);

	new curtain = CreatePlane(Disp2D(0));
	SetPos(curtain, 320.0, 224.0, 0.0, 0);
	SetColor(curtain, 0.0, 0.0, 0.0, 0.0);
	SetScale(curtain, 640.0, 448.0, 1.0);
	SetOptionI(curtain, TAG("ZSRT"), ZSORT_OVERLAY);
	AnimColor(curtain, 0.0, 0.0, 0.0, 1.0, 500.0, 0.0, ANIM_FUNC_LINEAR);


	for(;;) {
		if(ANIM_DONE == AnimGetState(curtain, ANIM_COLOR)) {
			break;
		}
		new msg, a, b, c;
		while(0 != RecvMessage(msg, a, b, c)) // throw away the messages
		{
		}
		sleep;
	}
	Destroy(node);

	get_tag_attr(tag, id, "href", g_text, 256);



	xmlLoadStart(g_text, "", arg, XMLLOAD_MAIN);
	wait_xml_load();
	Destroy(Self());
}
