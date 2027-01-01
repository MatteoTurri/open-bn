// 2004-07/scej.bnx: Small 2.1.0, sc -d1 -t0 -\ -C+ -P+ -;+ KIT=8
// The first page: channels with a picture, a text and their items, which move as main.xml says

#include <bn>

#define EXHEAP_SIZE 4096
#include "escape.inc"
#include "exheap.inc"
#include "image_queue.inc"
/* @files 1 */
#include "menu.inc"

const STATE_MENU = 0;
const STATE_LEAVE = 1;
const STATE_FLASH = 2; // the item that was chosen
const STATE_COOKIE = 3;
const STATE_OPEN = 4;
const STATE_DONE = 5;

// The corners of an item without a color of its own, 0xaabbggrr
new g_default_color[4] = {0xffffffff, 0xffffffff, 0xffffffff, 0xffffffff};
new g_default_passive[4] = {0xffaaaaaa, 0xff888888, 0xff888888, 0xff666666};

new g_tag_bg[] = "bg";
new g_tag_bgm[] = "bgm";
new g_tag_se[] = "se";
new g_tag_ticker[] = "ticker";
new g_tag_menu[] = "menu";
new g_tag_item[] = "item";
new g_tag_channel[] = "channel";
new g_tag_layout[] = "layout";
new g_tag_shape[] = "shape";
new g_quit_text[] = "SCEJ ch. を終了しますか？"; // "Leave SCEJ ch.?"
new g_quit_yes[] = "はい";
new g_quit_no[] = "いいえ";
new g_current; // the item
new g_last_item; // from the cookie
new g_state;
new Float:g_anim_time = 100.0; // in ms

// The channels
new Float:g_channel_w = 446.0;
new Float:g_channel_h = 238.0;
new g_sign_texture; // over a channel that can be opened
new Float:g_sign_x;
new Float:g_sign_y;
new Float:g_sign_w;
new Float:g_sign_h;
new g_push_texture; // the same, "push"
new Float:g_push_x;
new Float:g_push_y;
new Float:g_push_w;
new Float:g_push_h;
new g_text_size = 13;
new g_text_max_w = 260;
new g_text_x = 4;
new g_text_y = 220;
new g_text_spacing = 4;

// The part of the image of a channel that is seen, when the current item is:
new g_crop_child[4]; // one of its own
new g_crop_sibling[4]; // another channel
new g_crop_noact[4]; // any other one
new g_bgm_done; // playing, or failed
new g_se_ready;
new g_se_move[2]; // number and volume
new g_se_decide[2];
new g_se_cancel[2];
new g_se_leave[2]; // not played
new g_ticker;
new g_ticker_rect[5];
new g_ticker_msg; // of the page, for the items without one
new g_ticker_shown;
new Float:g_ticker_y = 400.0;
new Float:g_ticker_speed = 2.0; // pixels in a frame
new g_ticker_size = 15;
new Float:g_ticker_color[4];

/* @line 112 */
main()
{
	init_items();


	SetPos(Camera(0), 0.0, 0.0, 300.0, 0);
	LookAt(Camera(0), Scene(0), 0.0, 0.0, 0.0, 0, 0.0, 0.0, 0.0);



	read_page();


	index_items();










	select_first_item();


	load_first_images();


	start_image_queue();



	new Float:rate = 1.0; // not read
	new layout = find_layout(g_current);
	new loading = 1;
	new moving; // an item has not arrived yet
	new flash; // over the item that was chosen
	for(;;) {
		if(loading) {
			if(poll_image_queue()) { // one more has ended
				new item, texture;
				new width, height;
				get_loaded_image(item, texture, width, height);
				if(0 != item && 0 != texture) {
					new object = get_item_object(item);
					set_item_image(item, texture, width, height);
					SetTexture(object, texture, 0, -1);
					SetOptionI(object, TAG("TEXC"), 0x11); // clamped both ways
					update_layout(1, 0);
				}
				if(!next_image()) { loading = 0; } // that was the last

			}
		}
		switch(g_state)
		{
			case STATE_MENU:
			{
				moving = 0;
				for(new i; i < count_items(); i++) {
					new item = get_item(i);

					new object = get_item_object(item);
					if(ANIM_DONE != AnimGetState(object, ANIM_SCALE) || ANIM_DONE != AnimGetState(object, ANIM_MOVE))
					{
						moving = 1;
					}

					new color[4];

					new Float:pos[2];


					new Float:size[2];

					if(ANIM_DONE != AnimGetState(object, ANIM_TIMER)) {
						moving = 1;

						new Float:t = AnimGetCurrTime(object, ANIM_TIMER);

						new Float:rest = 1.0 - t;

						new old_color[4], new_color[4]; // a byte for each part, 16 in all
						get_old_color(item, old_color);
						get_new_color(item, new_color);

						for(new j; j < 16; j++) {
							color{j} = floatround(rest * float(old_color{j}) + t * float(new_color{j}), 0);
						}

						// Between the old place and the new one
						new Float:old_pos[2], Float:new_pos[2];
						get_old_pos(item, old_pos);
						get_new_pos(item, new_pos);
						for(new j; j < 2; j++) {
							pos[j] = rest * old_pos[j] + t * new_pos[j];
						}

						// The size too
						new Float:old_size[2], Float:new_size[2];
						get_old_size(item, old_size);
						get_new_size(item, new_size);
						for(new j; j < 2; j++) {
							size[j] = rest * old_size[j] + t * new_size[j];
						}
					}
					else
					{
						get_new_color(item, color);
						set_old_color(item, color);

						get_new_pos(item, pos);
						set_old_pos(item, pos);


						get_new_size(item, size);
						set_old_size(item, size);
					}


					if(0 == color{0} && 0 == color{4} && 0 == color{8} && 0 == color{12}) { // no corner can be seen
						Hide(object);
					} else {
						Show(object);
					}
					SetOptionP(object, TAG("COL4"), color, 4);

					SetPos(object, pos[0], pos[1], 0.0, 0);


					SetScale(object, size[0], size[1], 0.0);



					if(TYPE_CHANNEL == get_item_type(item)) {
						if(ANIM_DONE != AnimGetState(object, ANIM_TIMER))
						{
							new Float:t = AnimGetCurrTime(object, ANIM_TIMER);
							new Float:rest = 1.0 - t;

							new width, height;
							new texture = get_item_image(item, width, height);
							if(0 != texture) {
								new channel = get_channel(item);
								new Float:crop[4];
								new Float:old_crop[2]; // which part of the image
								new Float:new_crop[2];
								get_old_crop(channel, old_crop);
								get_new_crop(channel, new_crop);
								for(new j; j < 2; j++) {
									crop[j] = rest * old_crop[j] + t * new_crop[j];
								}


								new Float:w, Float:h;
								GetScale(object, w, h);
								crop[2] = w / float(width);
								crop[3] = h / float(height);

								SetOptionP(object, TAG("CROP"), crop, 4);
							}
						}
						else
						{








							new width, height;
							new texture = get_item_image(item, width, height);
							if(0 != texture) {
								new Float:crop[4];




								new crop_pos[2];
								get_item_new_crop(item, crop_pos);
								set_item_old_crop(item, crop_pos);

								new Float:w, Float:h;
								GetScale(object, w, h);

								crop[0] = crop_pos[0];
								crop[1] = crop_pos[1];
								crop[2] = w / float(width);
								crop[3] = h / float(height);

								SetOptionP(object, TAG("CROP"), crop, 4);
							}
						}
					}









					if(TYPE_CHANNEL != get_item_type(item)) {
						new width, height;
						new texture = get_item_image(item, width, height);
						if(0 != texture) {
							new Float:crop[4];
							new Float:w, Float:h;

							GetScale(object, w, h);
							crop[0] = (float(width) - w) / 2 / float(width); // the middle of the image
							crop[1] = (float(height) - h) / 2 / float(height);
							crop[2] = w / float(width);
							crop[3] = h / float(height);

							SetOptionP(object, TAG("CROP"), crop, 4);
						}
					}
				}



				new pressed;
				new next;
				new chosen; // 0: the pad did nothing

				PadState(_, pressed, _, _, -1);

				if(pressed & PAD_CIRCLE) {
					if(!moving && has_item_href(g_current)) // it opens a page
					{

						g_state = STATE_LEAVE;
						if(g_se_ready && next != g_current) {
							soundSePlay(g_se_decide[0], g_se_decide[1]);
						}
						goto next_frame; }
					if(0 != (next = get_layout_decide(layout))) // or another item
					{

						chosen = next;
						if(g_se_ready && next != g_current) {
							soundSePlay(g_se_decide[0], g_se_decide[1]);
						}
					}
				}

				if(pressed & PAD_CROSS) {
					if(0 != (next = get_layout_cancel(layout)))
					{

						chosen = next;
						if(g_se_ready && next != g_current) {
							soundSePlay(g_se_cancel[0], g_se_cancel[1]);
						}
					} else if(!has_parent(g_current)) { // out of the channel?
						if(run_msgbox(MSGBOX_YESNO, g_quit_text, g_quit_yes, g_quit_no, 0) == 1)
						{


							load_top_menu();
						}
					}
				}

				if(pressed & PAD_UP) {
					if(0 != (next = get_layout_up(layout)))
					{

						chosen = next;
						if(g_se_ready && next != g_current) {
							soundSePlay(g_se_move[0], g_se_move[1]);
						}
					}
				}

				if(pressed & PAD_DOWN) {
					if(0 != (next = get_layout_down(layout)))
					{

						chosen = next;
						if(g_se_ready && next != g_current) {
							soundSePlay(g_se_move[0], g_se_move[1]);
						}
					}
				}

				if(pressed & PAD_LEFT) {
					if(0 != (next = get_layout_left(layout)))
					{

						chosen = next;
						if(g_se_ready && next != g_current) {
							soundSePlay(g_se_move[0], g_se_move[1]);
						}
					}
				}

				if(pressed & PAD_RIGHT) {
					if(0 != (next = get_layout_right(layout)))
					{

						chosen = next;
						if(g_se_ready && next != g_current) {
							soundSePlay(g_se_move[0], g_se_move[1]);
						}
					}
				}

				if(0 != chosen) {
					g_current = chosen;
					layout = find_layout(g_current);
					update_layout(1, 0);
				}
			}
			case STATE_LEAVE:
			{

				{
					{
						for(new i; i < count_items(); i++) {
							static Float:fade_time = 100.0;

							new item = get_item(i);
							new object = get_item_object(item);
							if(g_current == item) {
								flash = CreatePlane(Disp2D(0)); // as large as the item
								new Float:x, Float:y;
								GetPos(object, x, y, _, 0);
								SetPos(flash, x, y, 0.0, 0);
								new Float:w, Float:h;
								GetScale(object, w, h);
								SetScale(flash, w, h, 0.0);
								SetColor(flash, 0.0, 0.0, 0.0, 0.0);
								SetOptionI(flash, TAG("ZSRT"), ZSORT_OVERLAY);
							} else {
								AnimColor(object, 0.0, 0.0, 0.0, 0.0, fade_time, 0.0, ANIM_FUNC_LINEAR); // the others go
								new same = get_item_object(item); // again
								if(0 != same) {
									AnimColor(same, 0.0, 0.0, 0.0, 0.0, fade_time, 0.0, ANIM_FUNC_LINEAR);
								}
								if(TYPE_CHANNEL == get_item_type(item)) {
									new channel = get_channel(item);

									new sign = get_channel_sign(channel);
									if(0 != sign) {
										AnimColor(sign, 0.0, 0.0, 0.0, 0.0, fade_time, 0.0, ANIM_FUNC_LINEAR);
									}

									new push = get_channel_push(channel);
									if(0 != push) {
										AnimColor(push, 0.0, 0.0, 0.0, 0.0, fade_time, 0.0, ANIM_FUNC_LINEAR);
									}

									new text = get_channel_text(channel);
									if(0 != text) {
										AnimColor(text, 0.0, 0.0, 0.0, 0.0, fade_time, 0.0, ANIM_FUNC_LINEAR);
									}
								}
							}
						}
					}
				}
				g_state = STATE_FLASH;
			}
			case STATE_FLASH:
			{

				assert 0 != flash;

				if(ANIM_DONE == AnimGetState(flash, ANIM_COLOR)) {
					static flashes;

					if(flashes > 7) { // 4 times
						g_state = STATE_COOKIE;
					}
					if(flashes % 2) { // on
						AnimColor(flash, 192.0 / 255.0, 192.0 / 255.0, 192.0 / 255.0, 1.0, 10.0, 0.0,
								ANIM_FUNC_SLOWER);
					}
					else {

						AnimColor(flash, 0.0, 0.0, 0.0, 0.0, 100.0, 10.0, ANIM_FUNC_FASTER);
					}

					flashes++;
				}
			}
			case STATE_COOKIE:
			{

				new cookie[64];
				new name[64];
				new escaped[64];

				get_item_name(name, g_current, 64);
				escape_url(name, escaped, 64);
				copy_string(cookie, "lastitem=", 64);
				append_string(cookie, escaped, 64); // the page starts from here next time
				printf("cookie str: %s\n", cookie);
				SetCookie(cookie);

				g_state = STATE_OPEN;
			}
			case STATE_OPEN:
			{
				new url[64];
				get_item_href(g_current, url, 64);

				xmlLoadStart(url, _, _, XMLLOAD_MAIN); // the script goes with its page
				g_state = STATE_DONE;
			}
			case STATE_DONE:
			{
			}
		}


		if(0 != g_ticker) {
			for(;;) {
				if(0 == g_ticker_rect[0]) {
					GetOptionP(g_ticker, TAG("RECT"), g_ticker_rect, 5);
					if(0 == g_ticker_rect[0]) { break; } // its size is not known yet

				}






				new Float:x, Float:y;
				GetPos(g_ticker, x, y, _, 0);
				if(x < -float(g_ticker_rect[3] >> 6)) {
					x = 640.0; // out on the left: again from the right
				} else {
					x = x - g_ticker_speed;
				}
				SetPos(g_ticker, x, y, 0.0, Disp2D(0));
				break;
			}
		}


		if(!g_bgm_done) {
			new status = soundBgmLoadSync();
			if(0 != status) {
				g_bgm_done = 1;

				if(status == 1) {
					printf("play bgm\n");
					soundBgmSeek(0);
					soundBgmPlay();
				}
			}
		}

		next_frame:
		sleep;
	}
}

/* @line 584 */
read_page()
{
	new root = domRoot();
	new element;

	element = domFindTag(root, g_tag_bg, _, 0);
	if(0 != element) {
		load_bg(element);
	}


	element = domFindTag(root, g_tag_se, _, 0);
	if(0 != element) {
		load_se(element);
	}

	element = domFindTag(root, g_tag_bgm, _, 0);
	if(0 != element) {
		load_bgm(element);
	}

	element = domFindTag(root, g_tag_ticker, _, 0);
	if(0 != element) {
		read_ticker(element);
	}


	element = domFindTag(root, "option", _, 0);
	if(0 != element) {
		read_option(element);
	}


	element = domFindTag(root, g_tag_channel, _, 0);
	if(0 != element) {
		read_channel(element);
	}


	element = domFindTag(root, g_tag_menu, _, 0);
	if(0 == element) {
		printf("no %s\n", g_tag_menu);
		exit 1;
	}
	read_menu(element, 0, 0);
	printf("number of menuitems: %d\n", count_items());


	create_layouts();
	for(element = domFirstChild(root); 0 != element; element = domNext(element))
	{


		new tag[256];
		domGetTagName(element, tag, 256);
		if(0 == strcmp(tag, g_tag_layout)) {
			read_layout(element);
		}
	}
}

// What all the channels share: images, text and crops
/* @line 644 */
read_channel(element)
{
	new value[64];
	new path[256];
	{


		new size[2];
		if(domGetData(element, "size", value, 64)) {
			read_numbers(value, size, 64);
			g_channel_w = float(size[0]);
			g_channel_h = float(size[1]);
			printf("channel size [%f, %f]\n", g_channel_w, g_channel_h);
		}
	}


	if(domGetData(element, "img_sign", path, 256)) {
		imgDecStart(path, 0, 0, -1, 100, 0);
		new status;
		while(IMG_BUSY == (status = imgDecSync())) {
			sleep;
		}
		if(status == IMG_DONE) {
			printf("img_sign loaded: %s\n", path);
			printf(" image: id %08x [%d, %d]\n", imgTexID(), imgTexWidth(), imgTexHeight());

			g_sign_texture = imgTexID();
			g_sign_w = float(imgTexWidth());
			g_sign_h = float(imgTexHeight());
			imgKeepTex(g_sign_texture);
		}
	}
	{

		new pos[2];
		if(domGetData(element, "pos_sign", value, 64)) {
			read_numbers(value, pos, 64);
			g_sign_x = float(pos[0]);
			g_sign_y = float(pos[1]);
			printf("pos_sign (%f, %f)\n", g_sign_x, g_sign_y);
		}
	}


	if(domGetData(element, "img_push", path, 256)) {
		imgDecStart(path, 0, 0, -1, 100, 0);
		new status;
		while(IMG_BUSY == (status = imgDecSync())) {
			sleep;
		}
		if(status == IMG_DONE) {
			printf("img_push loaded: %s\n", path);
			printf(" image: id %08x [%d, %d]\n", imgTexID(), imgTexWidth(), imgTexHeight());

			g_push_texture = imgTexID();
			g_push_w = float(imgTexWidth());
			g_push_h = float(imgTexHeight());
			imgKeepTex(g_push_texture);
		}
	}
	{

		new pos[2];
		if(domGetData(element, "pos_push", value, 64)) {
			read_numbers(value, pos, 64);
			g_push_x = float(pos[0]);
			g_push_y = float(pos[1]);
			printf("pos_push (%f, %f)\n", g_push_x, g_push_y);
		}
	}



	if(domGetData(element, "text_size", value, 64)) {
		g_text_size = atoi(value);
	}

	if(domGetData(element, "text_max_width", value, 64)) {
		g_text_max_w = atoi(value);
	}

	if(domGetData(element, "text_x", value, 64)) {
		g_text_x = atoi(value);
	}

	if(domGetData(element, "text_y", value, 64)) {
		g_text_y = atoi(value);
	}

	if(domGetData(element, "text_ls", value, 64)) {
		g_text_spacing = atoi(value);
	}






	if(domGetData(element, "crop_noact", value, 64)) {
		read_numbers(value, g_crop_noact, 64);
	}


	if(domGetData(element, "crop_child", value, 64)) {
		read_numbers(value, g_crop_child, 64);
	}


	if(domGetData(element, "crop_sibling", value, 64)) {
		read_numbers(value, g_crop_sibling, 64);
	}



	printf("crop_noact (%d,%d) [%d,%d]\n", g_crop_noact, g_crop_noact[1], g_crop_noact[2], g_crop_noact[3]);


	printf("crop child (%d,%d) [%d,%d]\n", g_crop_child, g_crop_child[1], g_crop_child[2], g_crop_child[3]);


	printf("crop sibling (%d,%d) [%d,%d]\n", g_crop_sibling, g_crop_sibling[1], g_crop_sibling[2], g_crop_sibling[3]);
}

// The channels, and the items inside them
/* @line 770 */
read_menu(element, parent, depth)
{
	new item;

	if(depth > 0)
	{

		new tag[32];

		domGetTagName(element, tag, 32);
		if(0 == strcmp(tag, g_tag_channel)) {
			item = create_menu_item(element, parent, TYPE_CHANNEL);
			new object = get_item_object(item);
			new node = CreateNull(object);
			set_item_node(item, node);
			SetPos(node, 0.0, 0.0, 0.0, 0);
			SetScale(node, 1.0, 1.0, 0.0);
			{

				new color[4];

				get_item_color(item, color);
				set_item_passive(item, color);

				get_item_nk_color(item, color);
				for(new i; i < 4; i++) {
					color{i * 4 + 1} = color{i * 4 + 1} * 2 / 3;
					color{i * 4 + 2} = color{i * 4 + 2} * 2 / 3;
					color{i * 4 + 3} = color{i * 4 + 3} * 2 / 3;
				}
				set_item_nk_passive(item, color);
			}

			new channel = create_channel(item);
			{

				new text[64];
				if(domGetData(element, "text", text, 64)) {
					new textbox = CreateTextbox(node); // only seen when it is the current one
					SetOptionI(textbox, TAG("ALPH"), BLEND_ALPHA);
					SetOptionI(textbox, TAG("FSIZ"), g_text_size);
					SetOptionI(textbox, TAG("HALN"), ALIGN_LEFT);
					SetOptionI(textbox, TAG("VALN"), ALIGN_BOTTOM);
					SetOptionI(textbox, TAG("ZSRT"), ZSORT_OVERLAY);
					SetOptionI(textbox, TAG("LS64"), g_text_spacing * 64);

					SetOptionI(textbox, TAG("TW64"), g_text_max_w * 64);

					SetOptionS(textbox, TAG("UTF8"), text);

					SetColor(textbox, 0.0, 0.0, 0.0, 1.0);
					SetPos(textbox, -1000.0, -1000.0, 0.0, 0); // out of the screen until its size is known


					new rect[5];
					for(;;) {
						GetOptionP(textbox, TAG("RECT"), rect, 5);
						if(rect[0]) { break; }
						sleep;
					}
					SetLocalScale(textbox, 1.0 / g_channel_w, 1.0 / g_channel_h, 0.0); // not the one of its parent



					SetPos(textbox, float(g_text_x) / g_channel_w - 0.5,
							float(g_text_y - (rect[4] >> 6)) / g_channel_h - 0.5, 0.0, 0);



					set_channel_text(channel, textbox);
				}
			}
		}

		else if(0 == strcmp(tag, g_tag_item)) {
			item = create_menu_item(element, parent, TYPE_LINK);
			{



				new rgba[4], corners[16], packed[4];
				if(read_color(element, rgba, "passive", 4)) {
					corners[0] = corners[4] = corners[8] = corners[12] = rgba[0];

					corners[1] = corners[5] = corners[9] = corners[13] = rgba[1];

					corners[2] = corners[6] = corners[10] = corners[14] = rgba[2];

					corners[3] = corners[7] = corners[11] = corners[15] = rgba[3];

					pack_color_bytes(packed, corners);
				} else if(read_color(element, corners, "passive4", 16)) {
					pack_color_bytes(packed, corners);
				} else {
					packed = g_default_passive;
				}
				set_item_passive(item, packed);
			}

			new nk_rgba[4], nk_corners[16], nk_packed[4];
			if(read_color(element, nk_rgba, "nk_passive", 4)) {
				nk_corners[0] = nk_corners[4] = nk_corners[8] = nk_corners[12] = nk_rgba[0];

				nk_corners[1] = nk_corners[5] = nk_corners[9] = nk_corners[13] = nk_rgba[1];

				nk_corners[2] = nk_corners[6] = nk_corners[10] = nk_corners[14] = nk_rgba[2];

				nk_corners[3] = nk_corners[7] = nk_corners[11] = nk_corners[15] = nk_rgba[3];

				pack_color_bytes(nk_packed, nk_corners);
			} else if(read_color(element, nk_corners, "nk_passive4", 16)) {
				pack_color_bytes(nk_packed, nk_corners);
			} else {
				get_item_passive(item, nk_packed);
			}
			set_item_nk_passive(item, nk_packed);
		}
	}



	if(depth < 2) { // no deeper than an item of a channel
		for(new child = domFirstChild(element); 0 != child; child = domNext(child))
		{


			read_menu(child, item, depth + 1);
		}
	}
}

/* @line 903 */
create_menu_item(element, parent, type)
{
	new id[16];
	if(!domGetData(element, "id", id, 16)) {
		printf("ERROR:XML: %s has no \"id\"\n", g_tag_menu);
		exit 1;
	}

	new plane = CreatePlane(Disp2D(0));
	new item = create_item(id, parent, plane, type);

	SetOptionI(plane, TAG("ALPH"), BLEND_ALPHA);
	{


		new color[4];
		set_old_color(item, color);
	}
	{
		new rgba[4], corners[16], packed[4];
		if(read_color(element, rgba, _, 4)) {
			corners[0] = corners[4] = corners[8] = corners[12] = rgba[0];

			corners[1] = corners[5] = corners[9] = corners[13] = rgba[1];

			corners[2] = corners[6] = corners[10] = corners[14] = rgba[2];

			corners[3] = corners[7] = corners[11] = corners[15] = rgba[3];

			pack_color_bytes(packed, corners);
		} else if(read_color(element, corners, "color4", 16)) {
			pack_color_bytes(packed, corners);
		} else {
			packed = g_default_color;
		}
		set_item_color(item, packed);
		set_new_color(item, packed);
		SetOptionP(plane, TAG("COL4"), packed, 4);
	}
	{
		new rgba[4], corners[16], packed[4];
		if(read_color(element, rgba, "nk_color", 4)) {
			corners[0] = corners[4] = corners[8] = corners[12] = rgba[0];

			corners[1] = corners[5] = corners[9] = corners[13] = rgba[1];

			corners[2] = corners[6] = corners[10] = corners[14] = rgba[2];

			corners[3] = corners[7] = corners[11] = corners[15] = rgba[3];

			pack_color_bytes(packed, corners);
		} else if(read_color(element, corners, "nk_color4", 16)) {
			pack_color_bytes(packed, corners);
		} else {
			get_item_color(item, packed);
		}
		set_item_nk_color(item, packed);
	}
	{

		new path[256];
		if(domGetData(element, "preimage", path, 256)) { // now
			load_item_image(item, path);
		} else if(domGetData(element, "image", path, 256)) { // later
			queue_image(item, path);
		}
	}
	{
		new ticker[256];

		if(domGetData(element, "ticker", ticker, 256)) {
			set_item_ticker(item, ticker);
		}
	}
	{
		new url[64];
		if(domGetData(element, "href", url, 64)) {
			set_item_href(item, url, 64);
		}
	}

	return item;
}

// Without the queue
/* @line 986 */
load_item_image(item, path[])
{
	printf("load image (preload): %s\n", path);
	imgDecStart(path, 0, 0, -1, 100, 0);
	new status;
	while(IMG_BUSY == (status = imgDecSync())) {
		sleep;
	}
	if(status == IMG_DONE) {
		new texture = imgTexID();
		new object = get_item_object(item);
		SetTexture(object, texture, 0, -1);
		set_item_image(item, texture, imgTexWidth(), imgTexHeight());
	}
}

// Where the items are when one of them is the current one, and where the pad goes from it
/* @line 1002 */
read_layout(element)
{
	new layout;
	new item;
	{
		new id[256];
		if(!domGetData(element, "active", id, 256)) {
			printf("ERROR:XML: %s has no \"active\"\n", g_tag_layout);
			exit 1;
		}

		item = find_item(id, first_item(), 1);
		if(0 == item) {
			printf("ERROR:XML: id:%s for 'active' not found\n", id);
			exit 1;
		}

		layout = add_layout(item);
	}
	{

		new target;
		new id[256];
		if(domGetData(element, "decide", id, 256)) {
			target = find_item(id, first_item(), 1);
			if(0 == target) {
				printf("WARNING:XML: id:%s for 'decide' not found\n", id);
			}
			else {
				set_layout_decide(layout, target);

				new channel = get_channel(item);
				new node = get_item_node(item);
				if(0 != channel && 0 != node)
				{
					if(0 != g_sign_texture) {
						new plane = CreatePlane(node);
						SetPos(plane, 0.0, 0.0, 1.0, 0);
						SetScale(plane, 1.0, 1.0, 0.0);
						SetColor(plane, 1.0, 1.0, 1.0, 1.0);
						SetTexture(plane, g_sign_texture, 0, -1);
						SetOptionI(plane, TAG("ALPH"), BLEND_ALPHA);
						SetOptionI(plane, TAG("ZSRT"), ZSORT_OVERLAY);

						new Float:clip[4];
						clip[0] = g_sign_x / g_channel_w;
						clip[1] = g_sign_y / g_channel_h;
						clip[2] = g_sign_w / g_channel_w;
						clip[3] = g_sign_h / g_channel_h;
						SetOptionP(plane, TAG("CLIP"), clip, 4);

						set_channel_sign(channel, plane);
					}




					if(0 != g_push_texture) {
						new plane = CreatePlane(node);
						SetPos(plane, 0.0, 0.0, 1.0, 0);
						SetScale(plane, 1.0, 1.0, 0.0);
						SetColor(plane, 1.0, 1.0, 1.0, 1.0);
						SetTexture(plane, g_push_texture, 0, -1);
						SetOptionI(plane, TAG("ALPH"), BLEND_ALPHA);
						SetOptionI(plane, TAG("ZSRT"), ZSORT_OVERLAY);

						new Float:clip[4];
						clip[0] = g_push_x / g_channel_w;
						clip[1] = g_push_y / g_channel_h;
						clip[2] = g_push_w / g_channel_w;
						clip[3] = g_push_h / g_channel_h;
						SetOptionP(plane, TAG("CLIP"), clip, 4);

						set_channel_push(channel, plane);
					}
				}
			}
		}
	}
	{

		new target;
		new id[256];
		if(domGetData(element, "cancel", id, 256)) {
			target = find_item(id, first_item(), 1);
			if(0 == target) {
				printf("WARNING:XML: id:%s for 'cancel' not found\n", id);
			}
			else {
				set_layout_cancel(layout, target);
			}
		}
	}
	{
		new target;
		new id[256];
		if(domGetData(element, "up", id, 256)) {
			target = find_item(id, first_item(), 1);
			if(0 == target) {
				printf("WARNING:XML: id:%s for 'up' not found\n", id);
			}
			else {
				set_layout_up(layout, target);
			}
		}
	}
	{
		new target;
		new id[256];
		if(domGetData(element, "down", id, 256)) {
			target = find_item(id, first_item(), 1);
			if(0 == target) {
				printf("WARNING:XML: id:%s for 'down' not found\n", id);
			}
			else {
				set_layout_down(layout, target);
			}
		}
	}
	{
		new target;
		new id[256];
		if(domGetData(element, "left", id, 256)) {
			target = find_item(id, first_item(), 1);
			if(0 == target) {
				printf("WARNING:XML: id:%s for 'left' not found\n", id);
			}
			else {
				set_layout_left(layout, target);
			}
		}
	}
	{
		new target;
		new id[256];
		if(domGetData(element, "right", id, 256)) {
			target = find_item(id, first_item(), 1);
			if(0 == target) {
				printf("WARNING:XML: id:%s for 'right' not found\n", id);
			}
			else {
				set_layout_right(layout, target);
			}
		}
	}

	new count;
	for(new shape = domFirstChild(element); 0 != shape; shape = domNext(shape))
	{


		new tag[32];
		domGetTagName(shape, tag, 32);
		if(0 != strcmp(tag, g_tag_shape)) { continue; }

		if(count > count_items()) {
			printf("too much shapes\n");
			exit 1;
		}

		new id[256];
		if(!domGetData(shape, "id", id, 256)) {
			printf("ERROR:XML: %s has no id\n", g_tag_shape);
			exit 1;
		}
		new shape_item = find_item(id, first_item(), 1);


		new value[64];
		new x, y;
		{
			new pos[2];
			if(!domGetData(shape, "pos", value, 64)) {
				printf("ERROR:XML: no pos attr in %s\n", g_tag_shape);
				exit 1;
			}
			read_numbers(value, pos, 64);
			x = pos[0], y = pos[1];

		}
		new w, h;
		{
			new size[2];
			if(!domGetData(shape, "size", value, 64)) {
				printf("ERROR:XML: no pos attr in %s\n", g_tag_shape);
				exit 1;
			}
			read_numbers(value, size, 64);
			w = size[0], h = size[1];

		}
		add_shape(layout, shape_item, x, y, w, h);

		count++;
	}
}

// "50,50,50,240"
/* @line 1203 */
read_color(element, values[], const name[] = "color", count)
{
	new value[64];

	if(!domGetData(element, name, value, 64)) {
		for(new i; i < count; i++) { values[i] = 0; }
		return 0;
	}

	new number[64];
	new pos;
	new length;
	new last;
	new index;

	for(;;) {
		if(0 == value{pos}) {
			last = 1;
		}
		if(value{pos} == ',' || last) {
			number{length} = 0;
			values[index] = atoi(number);
			length = 0;

			if(++index == count) { break; }
			if(last) { break; }
		}
		else if(' ' != value{pos} && '\t' != value{pos}) {
			number{length} = value{pos};
			length++;
		}

		pos++;
	}
	return 1;
}

// "1,2,3"
/* @line 1243 */
read_numbers(text[], values[], count)
{
	new number[64];
	new pos;
	new length;
	new last;
	new index;

	for(;;) {
		if(0 == text{pos}) {
			last = 1;
		}
		if(text{pos} == ',' || last) {
			number{length} = 0;
			values[index] = atoi(number);
			length = 0;

			if(++index == count) { break; }
			if(last) { break; }
		} else {
			number{length} = text{pos};
			length++;
		}
		pos++;
	}
}

// The window behind the page, unless it is there already
/* @line 1274 */
load_bg(element)
{
	new name[64];
	new url[64];
	new ok;

	ok = domGetData(element, "name", name, 64);
	if(!ok) {
		printf("ERROR: load_bg() failed\n");
		return;
	}
	ok = domGetData(element, "href", url, 64);
	if(!ok) {
		printf("ERROR: load_bg() failed\n");
		return;
	}

	new force[1];
	new loaded_name[256];
	if(!domGetData(element, "force", force, 1) && wndGetName(WND_BG, loaded_name, 256) &&
			0 == strcmp(loaded_name, name)) {


		return;
	}
	printf("load bg: %s (name=%s)\n", url, name);

	xmlLoadStart(url, name, _, XMLLOAD_BG);
	wait_xml_load();
}

/* @line 1310 */
load_bgm(element)
{
	new bd[64];
	new hd[64];
	new sq[64];

	printf("load bgm\n");
	if(domGetData(element, "bd", bd, 64) && domGetData(element, "hd", hd, 64) && domGetData(element, "sq", sq, 64))
	{



		soundBgmLoadStart(bd, hd, sq); // main plays it when it is ready
	}
}

/* @line 1344 */
load_se(element)
{
	new bd[64];
	new hd[64];

	printf("load se\n");
	if(domGetData(element, "bd", bd, 64) && domGetData(element, "hd", hd, 64))
	{

		printf("bd=%s, hd=%s\n", bd, hd);

		soundSeLoadStart(bd, hd);
		new status;
		while(0 == (status = soundSeLoadSync()))
		{
			sleep;
		}
		if(status == 1) {
			g_se_ready = 1;

			printf("loaded se\n");
			read_se(element);
		}
	}
}

// Number and volume of each sound
/* @line 1371 */
read_se(element)
{
	new value[64];
	if(domGetData(element, "se_move", value, 64)) {
		read_numbers(value, g_se_move, 64);
		printf("SE(move) = %d (v %d)\n", g_se_move, g_se_move[1]);
	}
	if(domGetData(element, "se_decide", value, 64)) {
		read_numbers(value, g_se_decide, 64);
		printf("SE(decide) = %d (v %d)\n", g_se_decide, g_se_decide[1]);
	}
	if(domGetData(element, "se_cancel", value, 64)) {
		read_numbers(value, g_se_cancel, 64);
		printf("SE(cancel) = %d (v %d)\n", g_se_cancel, g_se_cancel[1]);
	}
	if(domGetData(element, "se_leave", value, 64)) {
		read_numbers(value, g_se_leave, 64);
		printf("SE(leave) = %d (v %d)\n", g_se_leave, g_se_leave[1]);
	}
}

// The text that runs along the bottom
/* @line 1396 */
read_ticker(element)
{
	printf("setup ticker\n");

	new value[64];
	if(domGetData(element, "msg", value, 64)) {
		new cells = (strlen(value) + 1 + 3) / 4; // 4 characters each
		g_ticker_msg = exheap_alloc(cells);
		exheap_write(value, g_ticker_msg, cells);
	}

	if(domGetData(element, "y", value, 64)) {
		new Float:y = atof(value);
		if(y >= 0.0 && y <= 640.0) {
			g_ticker_y = y;
			printf("ticker Y = %f\n", g_ticker_y);
		}
	}
	if(domGetData(element, "speed", value, 64)) {
		new Float:speed = atof(value);
		if(speed > 0.0) {
			g_ticker_speed = speed;
			printf("ticker speed = %f\n", g_ticker_speed);
		}
	}
	if(domGetData(element, "size", value, 64)) {
		new size = atoi(value);
		if(size > 0) {
			g_ticker_size = size;
		}
	}
	new color[4];
	if(read_color(element, color, _, 4)) {
		printf("col (%d, %d, %d, %d)\n", color, color[1], color[2], color[3]);
		for(new i; i < 4; i++) { g_ticker_color[i] = float(color[i]) / 255.0; }
		printf("ticker color (%f,%f,%f,%f)\n", g_ticker_color, g_ticker_color[1], g_ticker_color[2],
				g_ticker_color[3]);
	}
}

/* @line 1441 */
read_option(element)
{
	new value[64];

	if(domGetData(element, "animtime", value, 64)) {
		new Float:time = atof(value);
		if(time > 0.0) {
			g_anim_time = time;
			printf("animation time = %f\n", time);
		}
	}
}

// The last one that was opened, from the cookie
/* @line 1459 */
select_first_item()
{
	new name[64];
	g_current = 0;
	if(GetCookie("lastitem", name, 64)) {
		printf("lastitem = %s\n", name);
		g_current = find_item(name, first_item(), 1);
		g_last_item = g_current;
	}
	if(0 == g_current) {
		g_current = first_item();
	}
	SetCookie("lastitem="); // only once

	update_layout(0, 1);
	update_layout(1, 0);
}

// The ones around it do not wait for the queue
/* @line 1481 */
load_first_images()
{
	if(0 == g_last_item) { return; } // no cookie

	for(new i; i < count_items(); i++) {
		new item = get_item(i);

		if(same_root(item, g_last_item)) {
			new path_ptr = find_queued_image(item);
			if(0 != path_ptr) {
				new path[64];
				exheap_read_string(path, path_ptr, 64);
				load_item_image(item, path);
			}
			unqueue_image(item);
		}
	}
}

// Every item goes to its place in the layout of the current one; animate: in g_anim_time, hidden: all clear
/* @line 1504 */
update_layout(animate, hidden)
{
	assert 0 != g_current;

	new layout = find_layout(g_current);
	if(0 == layout) {
		new name[256];
		get_item_name(name, g_current, 256);
		printf("no layout for %s\n", name);
		return;
	}

	new count = count_shapes(layout);
	for(new i; i < count; i++) {
		new shape = get_shape(layout, i);

		new item;
		new x, y, w, h;
		read_shape(shape, item, x, y, w, h);
		new object = get_item_object(item);
		new inside = is_inside(item, g_current); // the current one, or inside it


		if(animate)
		{
			{
				new Float:pos[2];
				GetPos(object, pos[0], pos[1], _, 0);
				set_old_pos(item, pos);
				pos[0] = float(x) + float(w) / 2;
				pos[1] = float(y) + float(h) / 2;
				set_new_pos(item, pos);
			}
			{







				new Float:size[2];
				GetScale(object, size[0], size[1]);
				set_old_size(item, size);
				size[0] = float(w); size[1] = float(h);
				set_new_size(item, size);
			}





			AnimTimerManager(object, g_anim_time, 0.0, ANIM_FUNC_ANGULER); // main reads its time

			new color[4];
			GetOptionP(object, TAG("COL4"), color, 4);
			set_old_color(item, color);

			if(inside) {
				if(0 == get_item_image(item)) {
					get_item_nk_color(item, color);
				} else {
					get_item_color(item, color);
				}
			}
			else if(0 == get_item_image(item)) {
				get_item_nk_passive(item, color);
			} else {
				get_item_passive(item, color);
			}

			if(first_item() != item && get_item_type(item) == TYPE_LINK) { // shown only among those of its channel
				if(TYPE_CHANNEL == get_item_type(g_current) && get_item_type(item) == TYPE_LINK) // redundant as written
				{

					color{0} = color{4} = color{8} = color{12} = 0;
				} else if(get_item_type(g_current) == TYPE_LINK && !same_root(item, g_current))
				{

					color{0} = color{4} = color{8} = color{12} = 0;
				}
			}
			set_new_color(item, color);


			new channel = get_channel(item);
			if(0 != channel)
			{
				new Float:alpha = item == g_current ? 1.0 : 0.0; // only the current one has them
				new Float:duration = item == g_current ? g_anim_time : 0.1;

				new Float:delay = item == g_current ? g_anim_time : 0.0; // after it has moved
				{

					new sign = get_channel_sign(channel);
					if(0 != sign) {
						new Float:r, Float:g, Float:b;

						GetColor(sign, r, g, b);
						AnimColor(sign, r, g, b, alpha, duration, delay, ANIM_FUNC_ANGULER);
					}
				}
				{




					new push = get_channel_push(channel);
					if(0 != push) {
						new Float:r, Float:g, Float:b;

						GetColor(push, r, g, b);
						AnimColor(push, r, g, b, alpha, duration, delay, ANIM_FUNC_ANGULER);
					}
				}
				{




					new text = get_channel_text(channel);
					if(0 != text) {
						new Float:r, Float:g, Float:b;

						GetColor(text, r, g, b);
						AnimColor(text, r, g, b, alpha, duration, delay, ANIM_FUNC_ANGULER);
					}
				}
				{





					new width, height;
					new texture = get_item_image(item, width, height);

					if(0 != texture) {
						{
							new old_crop[4];
							GetOptionP(object, TAG("CROP"), old_crop, 4);
							new crop_pos[2];
							for(new j; j < 2; j++) {
								crop_pos[j] = old_crop[j];
							}
							set_old_crop(channel, crop_pos);
						}

						new Float:crop[2];
						if(item == g_current) {
							crop[0] = (float(width) - float(w)) / 2;
							crop[1] = (float(height) - float(h)) / 2;
						}



						else if(is_inside(g_current, item)) { // one of its items is the current one
							for(new j; j < 2; j++) {
								crop[j] = float(g_crop_child[j]);
							}
						}



						else if(are_siblings(g_current, item)) { // another channel
							for(new j; j < 2; j++) {
								crop[j] = float(g_crop_sibling[j]);
							}
						} else {
							for(new j; j < 2; j++) {
								crop[j] = float(g_crop_noact[j]);
							}
						}
						crop[0] /= float(width);
						crop[1] /= float(height);




						set_new_crop(channel, crop);
					}
				}
			}
		}
		else
		{






			SetPos(object, float(x) + float(w) / 2, float(y) + float(h) / 2, 0.0, Disp2D(0));

			SetScale(object, float(w), float(h), 0.0);
			new color[4];
			if(!hidden) {
				if(inside) {
					get_item_color(item, color);
				} else {
					get_item_passive(item, color);
				}
			}
			set_new_color(item, color);
			SetOptionP(object, TAG("COL4"), color, 4);
		}
	}
	{


		new ticker = get_item_ticker(g_current);
		if(0 == ticker) {
			ticker = g_ticker_msg; // the one of the page
		}
		if(0 == ticker || g_ticker_shown != ticker) { // another text
			if(0 != g_ticker) {
				Destroy(g_ticker);
				g_ticker = 0;
				g_ticker_rect[0] = 0;
			}
		}
		if(g_ticker_shown != ticker) {
			new text[256];
			exheap_read_string(text, ticker, 256);
			g_ticker = CreateLabel(Disp2D(0));

			SetOptionI(g_ticker, TAG("FSIZ"), g_ticker_size);
			SetOptionI(g_ticker, TAG("HALN"), ALIGN_LEFT);
			SetOptionI(g_ticker, TAG("VALN"), ALIGN_TOP);

			SetOptionS(g_ticker, TAG("UTF8"), text);

			SetColor(g_ticker, g_ticker_color[0], g_ticker_color[1], g_ticker_color[2], g_ticker_color[3]);


			SetPos(g_ticker, 640.0, g_ticker_y, 0.0, Disp2D(0));


			g_ticker_shown = ticker;
		}
	}
	{

		new help;
		if(0 != get_layout_decide(layout) || has_item_href(g_current))
		{
			help = help | PADHELP_CIRCLE;
		}
		if(0 != get_layout_cancel(layout) || !has_parent(g_current))
		{
			help = help | PADHELP_CROSS;
		}
		SetSystemParam(SYS_PADHELP, help);
	}
}
