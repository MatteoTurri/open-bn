// The game: pages with a picture and some lines

/* @line 6 */
stock run_about()
{
	new page_max = get_tag_attr("IMG", "about_bgi", "max", g_text, 256) ? atoi(g_text) : 1;
	new page;
	new button = BUTTON_NEXT;
	new node;
	new back_tex;
	const LINE_MAX = 15;
	new line_count;
	new lines_node;
	new lines[LINE_MAX];
	new image;
	new quit;





	node = CreateNull(g_page);


	if(get_tag_attr("IMG", "about_bgi", "src", g_text, 256)) {
		imgDecStart(g_text, 0, 0, -1, 100, 0);
		wait_image_decode();
		imgKeepTex(back_tex = imgTexID());
	}



	lines_node = CreateNull(node);
	SetPos(lines_node, 260.0, 80.0, 0.0, 0);

	for(new i; i < LINE_MAX; i++) {
		lines[i] = CreatePlane(lines_node);
		SetPos(lines[i], 200.0, 16.0 * (14 - i), 0.0, 0);
		SetScale(lines[i], 468.0, 28.0, 1.0);
		SetColor(lines[i], 0.75, 0.75, 0.75, 0.0);
		SetOptionF(lines[i], TAG("ZOFS"), 2.0 + 0.1 * i);
	}

	image = CreatePlane(node);
	SetPos(image, 160.0, 224.0, 0.0, 0);
	SetScale(image, 320.0, 328.0, 1.0);
	SetColor(image, 0.75, 0.75, 0.75, 0.0);
	SetOptionF(image, TAG("ZOFS"), 1.0);



	for(;;)
	{


		// The lines, one by one
		if(get_tag_attr("IMG", "about_txt", "src", g_text, 256)) {
			sprintf(g_text, "%s%02d.png", g_text, page + 1);
			imgDecStart(g_text, 0, 0, -1, 100, 1);
			wait_image_decode();
			line_count = imgHeight() / LINE_H;

			for(new i; i < line_count; i++) {
				imgTrimStart(0, i * LINE_H + 10, 468, 28);
				wait_image_trim();
				SetTexture(lines[i], imgTexID(), 0, -1);
			}
		}
		if(get_tag_attr("IMG", "about_img", "src", g_text, 256)) {
			sprintf(g_text, "%s%02d.png", g_text, page + 1);
			imgDecStart(g_text, 0, 0, -1, 100, 0);
			wait_image_decode();
			SetTexture(image, imgTexID(), 0, -1);
		}

		// The picture and the lines come in
		AnimMoveLine(image, 480.0, 224.0, 0.0, 600.0, 0.0, ANIM_FUNC_ANGULER);
		AnimColor(image, 0.75, 0.75, 0.75, 1.0, 600.0, 0.0, ANIM_FUNC_ANGULER);
		for(new i; i < line_count; i++) {
			AnimMoveLine(lines[i], 0.0, 16.0 * i, 0.0, 300.0, 50.0 * i, ANIM_FUNC_ANGULER);
			AnimColor(lines[i], 0.75, 0.75, 0.75, 1.0, 300.0, 50.0 * i, ANIM_FUNC_ANGULER);
		}
		wait_anim(lines[line_count - 1], ANIM_COLOR);
		wait_anim(image, ANIM_COLOR);


		if(get_tag_attr("IMG", "button_page", "src", g_text, 256)) {
			imgDecStart(g_text, 0, 0, -1, 100, 1);
			wait_image_decode();

			for(new i; i < PAGE_BUTTON_MAX; i++) {
				imgTrimStart(0, i * 18, 100, 18);
				wait_image_trim();
				switch(i) {
					case BUTTON_PREV: { create_button(imgTexID(), 320.0 - 250, 370.0, 50.0, 18.0, 0); }
					case BUTTON_NEXT: { create_button(imgTexID(), 320.0 + 250, 370.0, 50.0, 18.0, 0); }
					case BUTTON_QUIT: { create_button(imgTexID(), 320.0 + 250, 370.0, 50.0, 18.0, 0); }
				}

			}
		}

		if(page > 0) { show_button(BUTTON_PREV, 200.0, 0.0); }
		if(page < page_max - 1) { show_button(BUTTON_NEXT, 200.0, 0.0); }
		if(page == page_max - 1) { show_button(BUTTON_QUIT, 200.0, 0.0); button = BUTTON_QUIT; }
		wait_button(button);
		set_pad_help((page < page_max - 1 ? PADHELP_R1 : 0) | (PADHELP_CIRCLE | PADHELP_CROSS) | (page > 0 ? PADHELP_L1 : 0));




		for(;;) {
			blink_button(button);

			new pressed;
			PadState(_, pressed, _, _, -1);


			if(pressed & PAD_CROSS) { play_se(SE_ITEM_CANCEL); quit = 1; break; }


			if(pressed & (PAD_RIGHT | PAD_LEFT)) {
				new last_button = button;
				if(pressed & PAD_LEFT) { if(page > 0) { button = BUTTON_PREV; } }
				if(pressed & PAD_RIGHT) { if(page < page_max - 1) { button = BUTTON_NEXT; } else { button = BUTTON_QUIT; }
				}
				if(last_button != button) {
					play_se(SE_ITEM_MOVE);
					unlight_button(last_button);
					reset_light();
				}
			}


			if(pressed & (PAD_L1 | PAD_R1 | PAD_CIRCLE)) {
				new last_page = page;

				if(pressed & PAD_L1 && page > 0) { page--; button = BUTTON_PREV; }
				else if(pressed & PAD_R1 && page < page_max - 1) { page++; button = BUTTON_NEXT; }
				else if(pressed & PAD_CIRCLE && BUTTON_PREV == button) { page--; }
				else if(pressed & PAD_CIRCLE && button == BUTTON_NEXT) { page++; }
				else if(pressed & PAD_CIRCLE && button == BUTTON_QUIT) { quit = 1; }

				if(last_page != page || quit) { play_se(SE_ITEM_DECIDE); break; }

			}
			sleep;
		}




		hide_pad_help();
		// To the menu
		if(quit)
		{
			hide_button(BUTTON_PREV, 200.0, 0.0);
			hide_button(BUTTON_NEXT, 200.0, 0.0);
			hide_button(BUTTON_QUIT, 200.0, 0.0);
			wait_button(BUTTON_QUIT);
		}
		else {
			unlight_button(BUTTON_PREV);
			unlight_button(BUTTON_NEXT);
			unlight_button(BUTTON_QUIT);
			reset_light();


			open_button(button, back_tex);


			for(new i; i < LINE_MAX; i++) {
				SetPos(lines[i], 200.0, 16.0 * (14 - i), 0.0, 0);
				SetColor(lines[i], 0.75, 0.75, 0.75, 0.0);
				SetTexture(lines[i], 0, 0, -1);
			}
			SetPos(image, 160.0, 224.0, 0.0, 0);
			SetColor(image, 0.75, 0.75, 0.75, 0.0);
			SetTexture(image, 0, 0, -1);

			if(0 == page) { button = BUTTON_NEXT; }
			if(page == page_max - 1) { button = BUTTON_QUIT; }

		}

		destroy_buttons();

		if(quit) { break; }

	}




	imgReleaseTex(back_tex);


	AnimColor(image, 0.75, 0.75, 0.75, 0.0, 200.0, 0.0, ANIM_FUNC_LINEAR);
	for(new i; i < line_count; i++) {
		AnimColor(lines[i], 0.75, 0.75, 0.75, 0.0, 200.0, 0.0, ANIM_FUNC_LINEAR);
	}
	wait_anim(lines[line_count - 1], ANIM_COLOR);
	Destroy(node);
}
