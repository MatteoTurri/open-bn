// The story: a text that scrolls next to a picture

// The text goes up by itself: lines come in from the right in pieces, and fade out
/* @line 6 */
stock run_story()
{
	new node;
	new image;
	const LINE_MAX = 70;
	new text_node;
	new lines_node;
	new lines[LINE_MAX];
	new is_drawn[LINE_MAX];
	new Float:scroll;
	new line_count;
	new last_line;

	const PIECE_MAX = 25; // of a line
	const VIEW_MAX = 18; // lines seen
	new Float:x;
	new Float:alpha;




	node = CreateNull(g_page);


	if(get_tag_attr("IMG", "story_img", "src", g_text, 256)) {
		imgDecStart(g_text, 0, 0, -1, 100, 0);
		wait_image_decode();

		image = CreatePlane(node);
		SetPos(image, 490.0, -104.0, 0.0, 0);
		SetScale(image, 300.0, 984.0, 1.0);
		SetTexture(image, imgTexID(), 0, -1);
		SetColor(image, 0.75, 0.75, 0.75, 0.0);
		SetOptionF(image, TAG("ZOFS"), 1.0);
	}


	text_node = CreateNull(node);
	SetPos(text_node, 240.0, 376.0, 0.0, 0);

	lines_node = CreateNull(text_node);
	SetPos(lines_node, 0.0, 0.0, 0.0, 0);

	if(get_tag_attr("IMG", "story_txt", "src", g_text, 256)) {
		imgDecStart(g_text, 0, 0, -1, 100, 1);
		wait_image_decode();

		line_count = imgHeight() / LINE_H;
		last_line = 0;

		for(new i; i < line_count; i++) {
			lines[i] = CreateMesh(lines_node);
			SetPos(lines[i], 0.0, 16.0 * i, 0.0, 0);
			SetOptionF(lines[i], TAG("ZOFS"), 2.0 + 0.1 * i);
			SetOptionF(lines[i], TAG("DIVU"), 1.0);
			SetOptionF(lines[i], TAG("DIVV"), 1.0);
			SetOptionI(lines[i], TAG("TYPE"), MESH_BILINEAR);
			SetOptionI(lines[i], TAG("PNUM"), PIECE_MAX + 1, 2);
			SetOptionI(lines[i], TAG("NUM"), PIECE_MAX);

			for(new j; j < 2; j++) {
				for(new k; k < PIECE_MAX + 1; k++) {
					SetOptionI(lines[i], TAG("PIDX"), j * (PIECE_MAX + 1) + k);
					SetOptionF(lines[i], TAG("PPOS"), 18.0 * (k - PIECE_MAX / 2.0), 24.0 * (1 / 2.0 - j), 0);
				}
			}

			for(new j; j < PIECE_MAX; j++) {
				SetItemOptionF(lines[i], j, TAG("CLIP"), 1.0 * j, 0, 1.0, 1.0);
				SetItemOptionF(lines[i], j, TAG("CROP"), 1.0 * j / PIECE_MAX, 0, 1.0 / PIECE_MAX, 1.0);
				SetItemOptionF(lines[i], j, TAG("POS"), 100.0, 0, 0);
				SetItemOptionF(lines[i], j, TAG("DIFF"), 0.75, 0.75, 0.75, 0);
			}

			is_drawn[i] = 0;
		}
	}

	set_pad_help(PADHELP_CROSS | PADHELP_L1 | PADHELP_R1);




	for(;;) {
		new pressed, held;
		PadState(held, pressed, _, _, -1);


		if(pressed & PAD_CROSS) {
			play_se(SE_ITEM_CANCEL);
			break;
		}
		// Faster
		if(held & PAD_R1) { scroll = 0.3 + scroll; }
		else if(held & PAD_L1) { scroll = scroll - 0.3; if(scroll < 0.0) { scroll = 0.0; } } else { // back
			scroll = 0.04 + scroll; }
		last_line = floatround(scroll, 1);
		// The end
		if(last_line == line_count + VIEW_MAX) { break; }

		// The picture fades in, and out at the end
		if(0 <= last_line && last_line <= 4) { alpha = scroll / 5.0; }
		else if(line_count + 13 <= last_line && last_line <= line_count + 17) { alpha = 1.0 - (scroll - (line_count + 13)) / 5.0; } else {
			alpha = 1.0;
		}
		SetColor(image, 0.75, 0.75, 0.75, alpha);
		SetPos(image, 490.0, -104.0 + 656 * scroll / (line_count + VIEW_MAX), 0.0, 0);


		for(new i; i < line_count; i++) {
			if(last_line - VIEW_MAX <= i && i <= last_line) { // a line that is seen
				if(0 == is_drawn[i]) { // only now
					imgTrimStart(0, i * LINE_H + 12, 450, 24);
					wait_image_trim();
					SetTexture(lines[i], imgTexID(), 0, -1);
					is_drawn[i] = 1;
				}

				for(new j; j < PIECE_MAX; j++) {
					new Float:t = scroll - last_line - 0.03 * j;
					// The line that comes in
					if(i == last_line) {
						if(t <= 0.0) { x = 100.0; alpha = 0.0; }
						else if(t >= 0.25) { x = 0.0; alpha = 1.0;
						} else {
							x = 100 * (1 + cos((90.0 + 90.0 * t / 0.25) * g_pi / 180));
							alpha = t / 0.25;
						}
					}
					else if(i == last_line - VIEW_MAX) { x = 0.0; alpha = 1.0 - (scroll - last_line); } else { // out
						x = 0.0; alpha = 1.0;
					}
					SetItemOptionF(lines[i], j, TAG("POS"), x, 0, 0);
					SetItemOptionF(lines[i], j, TAG("DIFF"), 0.75, 0.75, 0.75, alpha);
				}
			}
			else {
				if(is_drawn[i] == 1) {
					SetTexture(lines[i], 0, 0, -1);
					is_drawn[i] = 0;
				}

				for(new j; j < PIECE_MAX; j++) {
					x = 100.0;
					alpha = 0.0;
					SetItemOptionF(lines[i], j, TAG("POS"), x, 0, 0);
					SetItemOptionF(lines[i], j, TAG("DIFF"), 0.75, 0.75, 0.75, alpha);
				}
			}
		}


		SetPos(lines_node, 0.0, 16.0 * -scroll, 0.0, 0);

		sleep;
	}




	hide_pad_help();
	for(new i; i < line_count; i++) {
		AnimColor(lines[i], 0.75, 0.75, 0.75, 0.0, 200.0, 0.0, ANIM_FUNC_LINEAR);
	}
	AnimColor(image, 0.75, 0.75, 0.75, 0.0, 200.0, 0.0, ANIM_FUNC_LINEAR);
	wait_anim(image, ANIM_COLOR);
	Destroy(node);
}
