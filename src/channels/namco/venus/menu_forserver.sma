// venus/menu_forserver.bnx: Small 1.8.4, sc -d1 -t0 -\ -C+ -P+ -;+ KIT=6
// The menu of Venus & Braves with the state of the servers

#include <bn>
#include "focus.inc"
#include "venus_status.inc"
/* @files 1 */
#include "venus_sound.inc"

const TILE_MAX = 16;
const PART_MAX = 4; // of a wide image
const ITEM_MAX = 10;

new g_focus;
new g_text[256]; // for the attributes
new g_x_text[8];
new g_y_text[8];

/* @line 28 */
main()
{
	if(get_tag_attr("LINK", "bg", "val", g_text, 256)) // the page of the servers asks for the background again
	{
		load_background("bg", atoi(g_text));
	}
	else {
		load_background("bg", -1);
	}


	load_sounds();


	new node = CreateNull(Disp2D(0));
	SetPos(node, 0.0, 0.0, 0.0, 0);
	SetScale(node, 1.0, 1.0, 1.0);


	new camera = Camera(0);
	SetPos(camera, 0.0, 0.0, 300.0, 0);
	LookAt(camera, Scene(0), 0.0, 0.0, 0.0, 0, 0.0, 0.0, 0.0);

	SetSystemParam(SYS_PADHELP, 0);



	new tiles[TILE_MAX];
	if(get_tag_attr("IMG", "back", "src", g_text, 256)) // a pattern above and below
	{
		imgDecStart(g_text, 0, 0, -1, 100, 0);
		wait_image_decode();

		for(new i; i < TILE_MAX; i++) {
			tiles[i] = CreatePlane(node);
			SetPos(tiles[i], float(i % 8 * 80 + 40), i < 8 ? 20.0 : 428.0, 0.0, 0);
			SetColor(tiles[i], 0.0, 0.0, 0.0, 1.0);
			SetOptionI(tiles[i], TAG("ZSRT"), ZSORT_BACKGROUND);
			SetTexture(tiles[i], imgTexID(), 0);
			SetScale(tiles[i], 80.0, 80.0, 1.0);
		}
	}



	if(get_tag_attr("IMG", "page", "src", g_text, 256))
	{
		new page[PART_MAX];
		new part_count;
		part_count = PART_MAX;
		for(new i; i < part_count; i++) {
			page[i] = CreatePlane(node);
		}
		load_page("page", page);
		for(new i; i < part_count; i++) {
			AnimColor(page[i], 0.75, 0.75, 0.75, 1.0, 200.0, 0.0, ANIM_FUNC_LINEAR);
		}
	}


	if(get_tag_attr("IMG", "back", "src", g_text, 256))
	{
		for(new i; i < TILE_MAX; i++) {
			AnimColor(tiles[i], 1.0, 1.0, 1.0, 1.0, 200.0, 0.0, ANIM_FUNC_LINEAR);
		}
	}


	new item_count;
	if(get_tag_attr("DATA", "linkbutton", "data", g_text, 256)) {
		item_count = atoi(g_text);
	}

	new items[ITEM_MAX];
	new pops[ITEM_MAX], Float:pop_r[ITEM_MAX], Float:pop_g[ITEM_MAX], Float:pop_b[ITEM_MAX];
	new pop_images[ITEM_MAX], Float:pop_x[ITEM_MAX], Float:pop_y[ITEM_MAX], Float:pop_w[ITEM_MAX], Float:pop_h[ITEM_MAX];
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


			pops[i] = 0;
			sprintf(id, "%d", i);
			if(get_tag_attr("POP", id, "disp", g_text, 256)) { // its explanation: 2 only with the focus
				new mode = atoi(g_text);
				if(0 != mode) {
					if(get_tag_attr("POP", id, "text", g_text, 256)) {
						new value[3];

						pops[i] = CreateLabel(node);
						get_tag_attr("POP", id, "posX", g_x_text, 8);
						get_tag_attr("POP", id, "posY", g_y_text, 8);
						SetPos(pops[i], atof(g_x_text), atof(g_y_text), 0.0, 0);
						SetColor(pops[i], 0.0, 0.0, 0.0, 0.0);
						SetOptionF(pops[i], TAG("ZOFS"), 1.1);

						if(get_tag_attr("POP", id, "fontsize", value, 3)) {
							SetOptionI(pops[i], TAG("FSIZ"), atoi(value));
						}
						else {
							SetOptionI(pops[i], TAG("FSIZ"), 12);
						}
						SetOptionI(pops[i], TAG("HALN"), ALIGN_LEFT);
						SetOptionI(pops[i], TAG("VALN"), ALIGN_CENTER);
						SetOptionS(pops[i], TAG("UTF8"), g_text);
						SetOptionI(pops[i], TAG("ALPH"), BLEND_ALPHA);

						pop_r[i] = 0.0;
						pop_g[i] = 0.0;
						pop_b[i] = 0.0;
						if(get_tag_attr("POP", id, "r", g_text, 256)) { pop_r[i] = atof(g_text); }
						if(get_tag_attr("POP", id, "g", g_text, 256)) { pop_g[i] = atof(g_text); }
						if(get_tag_attr("POP", id, "b", g_text, 256)) { pop_b[i] = atof(g_text); }

						if(mode == 1) {
							SetColor(pops[i], pop_r[i], pop_g[i], pop_b[i], 1.0);
							pops[i] = 0;
						}
						else
						{
							AnimScale(pops[i], 0.0, 1.0, 1.0, 0.0, 0.0, ANIM_FUNC_LINEAR);
							AnimColor(pops[i], pop_r[i], pop_g[i], pop_b[i], 0.0, 0.0, 0.0, ANIM_FUNC_LINEAR);
						}

						if(get_tag_attr("POP", id, "src", g_text, 256)) {
							pop_images[i] = CreatePlane(node);
							imgDecStart(g_text, 0, 0, -1, 100, 0);

							SetColor(pop_images[i], 0.75, 0.75, 0.75, 0.0);

							wait_image_decode();

							SetTexture(pop_images[i], imgTexID(), 0);


							if(get_tag_attr("POP", id, "width", value, 3)) {
								pop_w[i] = atof(value);
							}
							else {
								pop_w[i] = float(imgTexOrgWidth());
							}
							if(get_tag_attr("POP", id, "height", value, 3)) {
								pop_h[i] = atof(value);
							}
							else {
								pop_h[i] = float(imgTexOrgHeight());
							}
							pop_x[i] = atof(g_x_text) + pop_w[i] / 2;
							pop_y[i] = atof(g_y_text);
							SetPos(pop_images[i], pop_x[i], pop_y[i], 0.0, pop_images[i]);
							SetScale(pop_images[i], pop_w[i], pop_h[i], 1.0);
							SetOptionF(pop_images[i], TAG("ZOFS"), 1.0);
							SetOptionI(pop_images[i], TAG("ALPH"), BLEND_ALPHA);
							if(mode == 1) {
								SetColor(pop_images[i], 0.75, 0.75, 0.75, 1.0);
								pop_images[i] = 0;
							}
							else
							{
								AnimScale(pop_images[i], 0.0, pop_h[i], 1.0, 0.0, 0.0, ANIM_FUNC_LINEAR);
								AnimColor(pop_images[i], 0.75, 0.75, 0.75, 0.0, 0.0, 0.0, ANIM_FUNC_LINEAR);
								AnimMoveLine(pop_images[i], pop_x[i] - pop_w[i] / 2, pop_y[i], 0.0, 0.0, 0.0, ANIM_FUNC_LINEAR);
							}
						}
						else {
							pop_images[i] = 0;
						}
					}
				}
			}
		}
	}


	create_panels(node);

	create_states(node);


	// The frame
	get_tag_attr("IMG", "focus", "src", g_text, 256);
	g_focus = create_focus("focus", g_text, 1.0);
	SetOptionI(g_focus, TAG("ZSRT"), ZSORT_OVERLAY);
	set_focus(g_focus, 0, 0, 0.5, 60.0, 60.0, 1);













	if(item_count > 0) {
		SetSystemParam(SYS_PADHELP, PADHELP_CIRCLE | PADHELP_CROSS);
	}
	else {
		SetSystemParam(SYS_PADHELP, PADHELP_CROSS);
	}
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
	if(0 != pops[item]) // the explanation of the first one
	{
		AnimScale(pops[item], 1.0, 1.0, 1.0, 200.0, 0.0, ANIM_FUNC_ANGULER);
		AnimColor(pops[item], pop_r[item], pop_g[item], pop_b[item], 1.0, 100.0, 0.0, ANIM_FUNC_ANGULER);
		if(0 != pop_images[item])
		{
			AnimScale(pop_images[item], pop_w[item], pop_h[item], 1.0, 200.0, 0.0, ANIM_FUNC_ANGULER);
			AnimColor(pop_images[item], 0.75, 0.75, 0.75, 1.0, 100.0, 0.0, ANIM_FUNC_ANGULER);
			AnimMoveLine(pop_images[item], pop_x[item], pop_y[item], 0.0, 200.0, 0.0, ANIM_FUNC_ANGULER);
		}
	}

	for(;;)
	{

		update_states();

		new msg, a, b, c;
		while(0 != RecvMessage(msg, a, b, c)) // throw away the messages
		{
		}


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
				{

					new stop[4];
					if(get_tag_attr("BGM", "stop", "val", stop, 4)) { // the music does not go on
						if(atoi(stop) == 1) {
							stop_bgm();
						}
					}
				}
				open_link(node, "LINK", "back", "op=0");
			}
			// The item before
			if(held & PAD_UP) {
				if(item > 0) {
					item--;
					play_se(SE_ITEM_MOVE);

					set_focus(g_focus, items[item], 0, 0.5, focus_w[item], focus_h[item], 1);
					if(0 != pops[item + 1]) // the old explanation closes
					{
						AnimScale(pops[item + 1], 0.0, 1.0, 1.0, 200.0, 0.0, ANIM_FUNC_SLOWER);
						AnimColor(pops[item + 1], pop_r[item + 1], pop_g[item + 1], pop_b[item + 1], 0.0, 100.0, 0.0, ANIM_FUNC_SLOWER);
						if(0 != pop_images[item + 1])
						{
							AnimScale(pop_images[item + 1], 0.0, pop_h[item + 1], 1.0, 200.0, 0.0, ANIM_FUNC_SLOWER);
							AnimColor(pop_images[item + 1], 0.75, 0.75, 0.75, 0.0, 100.0, 0.0, ANIM_FUNC_SLOWER);
							AnimMoveLine(pop_images[item + 1], pop_x[item + 1] - pop_w[item + 1] / 2, pop_y[item + 1], 0.0, 200.0, 0.0, ANIM_FUNC_SLOWER);
						}
					}
					if(0 != pops[item])
					{
						AnimScale(pops[item], 1.0, 1.0, 1.0, 200.0, 0.0, ANIM_FUNC_ANGULER);
						AnimColor(pops[item], pop_r[item], pop_g[item], pop_b[item], 1.0, 100.0, 0.0, ANIM_FUNC_ANGULER);
						if(0 != pop_images[item])
						{
							AnimScale(pop_images[item], pop_w[item], pop_h[item], 1.0, 200.0, 0.0, ANIM_FUNC_ANGULER);
							AnimColor(pop_images[item], 0.75, 0.75, 0.75, 1.0, 100.0, 0.0, ANIM_FUNC_ANGULER);
							AnimMoveLine(pop_images[item], pop_x[item], pop_y[item], 0.0, 200.0, 0.0,
									ANIM_FUNC_ANGULER);
						}
					}
				}
			}
			else if(held & PAD_DOWN) { // the next one
				if(item < item_count - 1) {
					item++;
					play_se(SE_ITEM_MOVE);

					set_focus(g_focus, items[item], 0, 0.5, focus_w[item], focus_h[item], 1);
					if(0 != pops[item - 1]) // the old explanation closes
					{
						AnimScale(pops[item - 1], 0.0, 1.0, 1.0, 200.0, 0.0, ANIM_FUNC_SLOWER);
						AnimColor(pops[item - 1], pop_r[item - 1], pop_g[item - 1], pop_b[item - 1], 0.0, 100.0, 0.0, ANIM_FUNC_SLOWER);
						if(0 != pop_images[item - 1])
						{
							AnimScale(pop_images[item - 1], 0.0, pop_h[item - 1], 1.0, 200.0, 0.0, ANIM_FUNC_SLOWER);
							AnimColor(pop_images[item - 1], 0.75, 0.75, 0.75, 0.0, 100.0, 0.0, ANIM_FUNC_SLOWER);
							AnimMoveLine(pop_images[item - 1], pop_x[item - 1] - pop_w[item - 1] / 2, pop_y[item - 1], 0.0, 200.0, 0.0, ANIM_FUNC_SLOWER);
						}
					}
					if(0 != pops[item])
					{
						AnimScale(pops[item], 1.0, 1.0, 1.0, 200.0, 0.0, ANIM_FUNC_ANGULER);
						AnimColor(pops[item], pop_r[item], pop_g[item], pop_b[item], 1.0, 100.0, 0.0, ANIM_FUNC_ANGULER);
						if(0 != pop_images[item])
						{
							AnimScale(pop_images[item], pop_w[item], pop_h[item], 1.0, 200.0, 0.0, ANIM_FUNC_ANGULER);
							AnimColor(pop_images[item], 0.75, 0.75, 0.75, 1.0, 100.0, 0.0, ANIM_FUNC_ANGULER);
							AnimMoveLine(pop_images[item], pop_x[item], pop_y[item], 0.0, 200.0, 0.0,
									ANIM_FUNC_ANGULER);
						}
					}
				}
			}
			// Its page
			if(item_count > 0 && held & PAD_CIRCLE) {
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

		sleep;
	}
}

// A wide image, in parts
/* @line 407 */
load_page(id[], parts[])
{
	if(get_tag_attr("IMG", id, "src", g_text, 256)) {
		imgDecStart(g_text, 0, 0, -1, 100, 1);
		wait_image_decode();
	}

	new count = PART_MAX;

	for(new i; i < count; i++) {
		imgTrimStart(i * 160 + 0, 0, 160, 328);

		SetColor(parts[i], 0.75, 0.75, 0.75, 0.0);

		if(wait_image_trim() == IMG_DONE) {
			SetTexture(parts[i], imgTexID(), 0);
			SetPos(parts[i], float(i * 160 + 80), 224.0, 0.0, 0);
			SetScale(parts[i], float(imgTexOrgWidth()), float(imgTexOrgHeight()), 1.0);
			SetOptionF(parts[i], TAG("ZOFS"), 0.0);
		}
		else
		{
		}
	}






	return count;
}

// Everything goes dark, then another page
/* @line 441 */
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
