// The images of the game

const SHOT_MAX = 30;
const LARGE_H = 240; // of a part of a large image

// A row of small images; the one with the cursor can be seen large
/* @line 6 */
stock run_shot(item)
{
	new node;
	new back;
	new shot_max = get_group_tag_attr("IMG", "shot_bgi", item, "max", g_text, 256) ? atoi(g_text) : 1;
	new shot;
	new row;
	new row_scroll;
	new frames[SHOT_MAX];
	new shots[SHOT_MAX];
	new large_node;
	new large_frame;
	new large;
	new large_shot;
	new part;
	new part_count;

	new cursor;
	new is_open;




	node = CreateNull(g_page);

	if(get_tag_attr("IMG", "shot_sel_bgi", "src", g_text, 256)) {
		imgDecStart(g_text, 0, 0, -1, 100, 0);
		wait_image_decode();

		back = CreatePlane(node);
		SetPos(back, 320.0, 224.0, 0.0, 0);
		SetScale(back, 640.0, 328.0, 0.0);
		SetColor(back, 0.75, 0.75, 0.75, 0.0);
		SetTexture(back, imgTexID(), 0, -1);
		SetOptionF(back, TAG("ZOFS"), 2.0);
	}
	{



		new frame_tex; // all the frames
		if(get_tag_attr("IMG", "frame", "src", g_text, 256)) {
			imgDecStart(g_text, 0, 0, -1, 100, 0);
			wait_image_decode();
			imgKeepTex(frame_tex = imgTexID());
		}


		row = CreateNull(node);
		SetPos(row, 320.0, 280.0, 0.0, 0);
		row_scroll = CreateNull(row);
		SetPos(row_scroll, 0.0, 0.0, 0.0, 0);

		if(get_group_tag_attr("IMG", "shot_img_s", item, "src", g_text, 256)) {
			imgDecStart(g_text, 0, 0, -1, 100, 1);
			wait_image_decode();

			for(new i; i < shot_max; i++) {
				imgTrimStart(i * 120, 0, 120, 84);
				wait_image_trim();

				frames[i] = create_frame(row_scroll, frame_tex, 140.0 * i, 0.0, 120.0, 84.0, 3.0);
				shots[i] = CreatePlane(frames[i]);
				SetPos(shots[i], 0.0, 0.0, 0.0, 0);
				SetScale(shots[i], 120.0, 84.0, 0.0);
				SetColor(shots[i], 0.75, 0.75, 0.75, 0.0);
				SetTexture(shots[i], imgTexID(), 0, -1);
				SetOptionF(shots[i], TAG("ZOFS"), 4.0);
			}
		}


		large_node = CreateNull(node);
		SetPos(large_node, 320.0, -100.0, 0.0, 0);
		large_frame = create_frame(large_node, frame_tex, 0.0, 0.0, 320.0, 240.0, 3.0);
		large = CreatePlane(large_frame);
		SetPos(large, 0.0, 0.0, 0.0, 0);
		SetScale(large, 320.0, 240.0, 0.0);
		SetColor(large, 0.75, 0.75, 0.75, 0.0);
		SetOptionF(large, TAG("ZOFS"), 4.0);


		if(get_tag_attr("IMG", "screen_select", "src", g_text, 256)) {
			imgDecStart(g_text, 0, 0, -1, 100, 0);
			wait_image_decode();

			cursor = CreatePlane(row_scroll);
			SetPos(cursor, 0.0, 0.0, 0.0, 0);
			SetScale(cursor, 150.0, 120.0, 1.0);
			SetColor(cursor, 0.75, 0.75, 0.75, 0.0);
			SetTexture(cursor, imgTexID(), 0, -1);
			SetOptionI(cursor, TAG("ALPH"), BLEND_ADD);
			SetOptionF(cursor, TAG("ZOFS"), 10.0);
		}

		imgReleaseTex(frame_tex);
	}



	for(new i; i < shot_max; i++) {
		AnimColor(frames[i], 0.75, 0.75, 0.75, 1.0, 300.0, 0.0, ANIM_FUNC_LINEAR);
		AnimColor(shots[i], 0.75, 0.75, 0.75, 1.0, 300.0, 0.0, ANIM_FUNC_LINEAR);
	}
	AnimColor(large_frame, 0.75, 0.75, 0.75, 1.0, 300.0, 0.0, ANIM_FUNC_LINEAR);
	AnimColor(large, 0.75, 0.75, 0.75, 1.0, 300.0, 0.0, ANIM_FUNC_LINEAR);
	AnimColor(cursor, 0.75, 0.75, 0.75, 1.0, 300.0, 0.0, ANIM_FUNC_LINEAR);
	wait_anim(cursor, ANIM_COLOR);

	set_pad_help((shot > 0 ? PADHELP_L1 : 0) | (PADHELP_CIRCLE | PADHELP_CROSS) | (shot < shot_max - 1 ? PADHELP_R1 : 0));




	for(;;) {
		if(!AnimGetState(cursor, ANIM_COLOR)) { // it blinks
			new Float:r, Float:g, Float:b, Float:a;
			GetColor(cursor, r, g, b, a);
			AnimColor(cursor, r, g, b, 1.0 - a, 400.0, 0.0, ANIM_FUNC_LINEAR);
		}
		// Time for the next part
		if(!AnimGetState(large, ANIM_ROTATE) && is_open == 1) {
			part++; if(part == part_count) { part = 0; }
			imgTrimStart(0, part * LARGE_H, 320, LARGE_H);
			wait_image_trim();
			SetTexture(large, imgTexID(), 0, -1);
			AnimRotate(large, 0.0, 0.0, 0.0, 1200.0, 0.0, ANIM_FUNC_LINEAR, 0);
		}


		new pressed, repeated;
		PadState(_, pressed, _, repeated, -1);

		// The large image goes away, then back to the menu
		if(pressed & PAD_CROSS) {
			play_se(SE_ITEM_CANCEL);

			if(is_open == 1) {
				AnimMoveLine(large_node, 320.0, -100.0, 0.0, 300.0, 0.0, ANIM_FUNC_ANGULER);
				AnimMoveLine(row, 320.0, 280.0, 0.0, 300.0, 0.0, ANIM_FUNC_ANGULER);
				AnimScale(row, 1.0, 1.0, 1.0, 300.0, 0.0, ANIM_FUNC_ANGULER);
				AnimColor(back, 0.75, 0.75, 0.75, 0.0, 300.0, 0.0, ANIM_FUNC_LINEAR);
				is_open = 0;
			} else {
				break;
			}
		}


		if(pressed & PAD_CIRCLE) {
			play_se(SE_ITEM_CANCEL);
			// The large image comes down
			if(0 == is_open) {
				if(get_group_tag_attr("IMG", "shot_img_l", item, "src", g_text, 256)) {
					sprintf(g_text, "%s%02d.png", g_text, shot + 1);
					imgDecStart(g_text, 0, 0, -1, 100, 1);
					wait_image_decode();
					part_count = imgHeight() / LARGE_H;
					part = 0;
					imgTrimStart(0, part * LARGE_H, 320, LARGE_H);
					wait_image_trim();
					SetTexture(large, imgTexID(), 0, -1);
					AnimRotate(large, 0.0, 0.0, 0.0, 1200.0, 0.0, ANIM_FUNC_LINEAR, 0);
				}
				AnimMoveLine(large_node, 320.0, 195.0, 0.0, 300.0, 0.0, ANIM_FUNC_ANGULER);
				AnimMoveLine(row, 320.0, 355.0, 0.0, 300.0, 0.0, ANIM_FUNC_ANGULER);
				AnimScale(row, 0.5, 0.5, 0.5, 300.0, 0.0, ANIM_FUNC_ANGULER);
				AnimColor(back, 0.75, 0.75, 0.75, 1.0, 300.0, 0.0, ANIM_FUNC_LINEAR);
				is_open = 1;
				large_shot = shot;
			}

			else if(shot != large_shot) { // another one
				AnimColor(large, 0.75, 0.75, 0.75, 0.0, 150.0, 0.0, ANIM_FUNC_LINEAR);
				if(get_group_tag_attr("IMG", "shot_img_l", item, "src", g_text, 256)) {
					sprintf(g_text, "%s%02d.png", g_text, shot + 1);
					imgDecStart(g_text, 0, 0, -1, 100, 1);
					wait_image_decode();
					part_count = imgHeight() / LARGE_H;
					part = 0;
					imgTrimStart(0, part * LARGE_H, 320, LARGE_H);
					wait_image_trim();
				}
				wait_anim(large, ANIM_COLOR);
				SetTexture(large, imgTexID(), 0, -1);
				AnimColor(large, 0.75, 0.75, 0.75, 1.0, 150.0, 0.0, ANIM_FUNC_LINEAR);
				AnimRotate(large, 0.0, 0.0, 0.0, 1200.0, 0.0, ANIM_FUNC_LINEAR, 0);
				large_shot = shot;
			}
		}



		if(repeated & (PAD_RIGHT | PAD_LEFT | PAD_L1 | PAD_R1)) {
			new last_shot = shot;

			shot = shot + (repeated & (PAD_RIGHT | PAD_R1) ? 1 : -1);
			if(shot < 0) { shot = 0; }
			if(shot > shot_max - 1) { shot = shot_max - 1; }

			if(last_shot != shot) {
				play_se(SE_ITEM_MOVE);
				SetColor(cursor, 0.75, 0.75, 0.75, 1.0);
				AnimMoveLine(cursor, 140.0 * shot, 0.0, 0.0, 200.0, 0.0, ANIM_FUNC_ANGULER);
				AnimMoveLine(row_scroll, -140.0 * shot, 0.0, 0.0, 200.0, 0.0, ANIM_FUNC_ANGULER);
			}
			set_pad_help((shot > 0 ? PADHELP_L1 : 0) | (PADHELP_CIRCLE | PADHELP_CROSS) | (shot < shot_max - 1 ? PADHELP_R1 : 0));

		}
		sleep;
	}




	hide_pad_help();


	for(new i; i < shot_max; i++) {
		AnimColor(frames[i], 0.75, 0.75, 0.75, 0.0, 300.0, 0.0, ANIM_FUNC_LINEAR);
		AnimColor(shots[i], 0.75, 0.75, 0.75, 0.0, 300.0, 0.0, ANIM_FUNC_LINEAR);
	}
	AnimColor(large_frame, 0.75, 0.75, 0.75, 0.0, 300.0, 0.0, ANIM_FUNC_LINEAR);
	AnimColor(large, 0.75, 0.75, 0.75, 0.0, 300.0, 0.0, ANIM_FUNC_LINEAR);
	AnimColor(cursor, 0.75, 0.75, 0.75, 0.0, 300.0, 0.0, ANIM_FUNC_LINEAR);
	wait_anim(cursor, ANIM_COLOR);
	Destroy(node);
}
