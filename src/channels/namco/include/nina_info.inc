// The news: an image that scrolls

/* @line 6 */
stock run_info(item)
{
	new node;
	new image;
	new w;
	new view_h;
	new scroll_max;
	new scroll;
	new arrows[2][2];
	new is_lit[2];
	new is_first = 1;
	new quit;





	node = CreateNull(g_page);

	// Up and down, off and on
	if(get_tag_attr("IMG", "scroll_ud_icon", "src", g_text, 256)) {
		imgDecStart(g_text, 0, 0, -1, 100, 1);
		wait_image_decode();

		for(new i; i < 2; i++) {
			for(new j; j < 2; j++) {
				imgTrimStart(imgWidth() / 2 * j, imgHeight() / 2 * i, imgWidth() / 2, imgHeight() / 2);
				wait_image_trim();

				arrows[i][j] = CreatePlane(node);
				SetPos(arrows[i][j], 564.0 + i * 32, 224.0 + 180, 0.0, 0);
				SetTexture(arrows[i][j], imgTexID(), 0, -1);
				SetScale(arrows[i][j], float(imgWidth() / 2), float(imgHeight() / 2), 1.0);
				SetColor(arrows[i][j], 1.0, 1.0, 1.0, 0.0);
				SetOptionF(arrows[i][j], TAG("ZOFS"), 11.0 + float(j));
				SetOptionI(arrows[i][j], TAG("ZSRT"), ZSORT_OVERLAY);
			}
			Hide(arrows[i][1]);
			SetOptionI(arrows[i][1], TAG("ALPH"), BLEND_ADD);
		}
		is_lit[0] = 0;
	}


	if(get_group_tag_attr("IMG", "info_scrl", item, "src", g_text, 256)) {
		imgDecStart(g_text, 0, 0, -1, 100, 1);
		wait_image_decode();

		w = imgWidth();
		view_h = 328;
		scroll_max = imgHeight() - view_h;
		scroll = 0;

		image = CreatePlane(node);
		SetPos(image, 320.0, 224.0, 0.0, 0);
		SetScale(image, float(w), float(view_h), 1.0);
		SetColor(image, 0.75, 0.75, 0.75, 0.0);
		SetOptionF(image, TAG("ZOFS"), 10.0);
	}




	for(;;)
	{


		imgTrimStart(0, scroll, w, view_h);
		wait_image_trim();
		SetTexture(image, imgTexID(), 0, -1);
		sleep;
		// Everything appears
		if(is_first) {
			AnimColor(image, 0.75, 0.75, 0.75, 1.0, 200.0, 0.0, ANIM_FUNC_LINEAR);
			for(new i; i < 2; i++) {
				for(new j; j < 2; j++) {
					AnimColor(arrows[i][j], 1.0, 1.0, 1.0, 1.0, 200.0, 0.0, ANIM_FUNC_LINEAR);
				}
			}
			wait_anim(image, ANIM_COLOR);
			is_first = 0;
		}
		// The arrows tell if there is more
		if(scroll > 0 && 0 == is_lit[0]) { Show(arrows[0][1]); is_lit[0] = 1; }
		if(0 == scroll && is_lit[0] == 1) { Hide(arrows[0][1]); is_lit[0] = 0; }
		if(scroll < scroll_max && 0 == is_lit[1]) { Show(arrows[1][1]); is_lit[1] = 1; }
		if(scroll == scroll_max && is_lit[1] == 1) { Hide(arrows[1][1]); is_lit[1] = 0; }

		set_pad_help((scroll > 0 ? PADHELP_L1 : 0) | PADHELP_CROSS | (scroll < scroll_max ? PADHELP_R1 : 0));





		for(;;)
		{
			// They blink
			if(!AnimGetState(arrows[0][1], ANIM_COLOR)) {
				new Float:alpha;
				GetColor(arrows[0][1], _, _, _, alpha);
				AnimColor(arrows[0][1], 0.75, 0.75, 0.75, 1.0 - alpha, 600.0, 0.0, ANIM_FUNC_LINEAR);
				AnimColor(arrows[1][1], 0.75, 0.75, 0.75, 1.0 - alpha, 600.0, 0.0, ANIM_FUNC_LINEAR);
			}

			new pressed, held, stick;
			PadState(held, pressed, _, _, -1);
			PadAnalog(stick, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, -1);
			// To the menu
			if(pressed & PAD_CROSS) { play_se(SE_ITEM_CANCEL); quit = 1; break; }

			// A little at a time
			if(0 != stick || held & (PAD_UP | PAD_DOWN)) {
				new last_scroll = scroll;
				new step = 0 != stick ? stick / 3 : held & PAD_UP ? -8 : 8;
				scroll = clamp(scroll + step, 0, scroll_max);

				if(scroll != last_scroll) { break; }

			}

			if(pressed & (PAD_L2 | PAD_R2 | PAD_L1 | PAD_R1)) {
				new last_scroll = scroll;
				if(pressed & (PAD_L1 | PAD_R1)) { // nearly a page, or to the ends
					new step = pressed & PAD_L1 ? -300 : 300;
					scroll = clamp(scroll + step, 0, scroll_max);
				} else {
					scroll = pressed & PAD_R2 ? scroll_max : 0;
				}

				if(scroll != last_scroll) {
					new frames = 15; // it gets there slowly
					for(new i; i <= frames; i++) {
						new y = last_scroll + floatround((0.5 + 0.5 * cos((180 + 180.0 * i / frames) * g_pi / 180.0)) * (scroll - last_scroll), 0);
						imgTrimStart(0, y, w, view_h);
						wait_image_trim();
						SetTexture(image, imgTexID(), 0, -1);
						sleep;
					}
					break;
				}
			}

			sleep;
		}

		if(quit) {
			break;
		}
	}





	hide_pad_help();
	AnimColor(image, 0.75, 0.75, 0.75, 0.0, 200.0, 0.0, ANIM_FUNC_LINEAR);
	for(new i; i < 2; i++) {
		for(new j; j < 2; j++) {
			AnimColor(arrows[i][j], 1.0, 1.0, 1.0, 0.0, 200.0, 0.0, ANIM_FUNC_LINEAR);
		}
	}
	wait_anim(image, ANIM_COLOR);
	Destroy(node);
}
