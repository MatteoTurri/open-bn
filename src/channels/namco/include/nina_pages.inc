// The tutorial, the characters, the weapons and the "memory"

// The pages of which there is only the picture
/* @line 6 */
stock run_pages(id[])
{
	new page_max = get_tag_attr("IMG", id, "max", g_text, 256) ? atoi(g_text) : 1;
	new page;
	new button = BUTTON_NEXT;
	new quit;


	for(;;)
	{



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


			get_tag_attr("IMG", id, "src", g_text, 256);
			sprintf(g_text, "%s%02d.png", g_text, page + 1);
			imgDecStart(g_text, 0, 0, -1, 100, 0);
			wait_image_decode();
			open_button(button, imgTexID());

			if(0 == page) { button = BUTTON_NEXT; }
			if(page == page_max - 1) { button = BUTTON_QUIT; }

		}

		destroy_buttons();

		if(quit) { break; }

	}
}
