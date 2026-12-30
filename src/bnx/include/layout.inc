// The layout of the menu lists, the arrows and background of edclient, the images of a page

// The height of a list, in fractions of the screen
stock get_list_height(count, has_title, &Float:list_h)
{
	if(count <= 5) {
		list_h = 0.0583 * 4; // at least 4 rows
		if(has_title) {
			list_h = 0.0875 + list_h; // the title
		}
	} else if(count >= 8) {
		list_h = 0.0583 * 7; // at most 7 rows
		if(has_title) {
			list_h = 0.0875 + list_h;
		}
	} else {
		list_h = 0.0583 * (count - 1); // a row less than the items
		if(has_title) {
			list_h = 0.0875 + list_h;
		}
	}
}

// side is MENU_SIDE_* of stdmenu.inc
stock get_list_pos(side, count, has_title, &Float:x, &Float:y)
{
	new count_copy = count; // redundant as written
	new title_copy = has_title;

	count = count_copy;
	has_title = title_copy;
	if(0 == side) { // left
		x = 0.275;
	} else if(side == 1) { // right
		x = 0.74;
	}
	y = 0.5;
}

stock get_list_body_height(count, has_title, &Float:list_h)
{
	new title_copy = has_title; // redundant as written

	has_title = title_copy;
	if(count <= 5) {
		list_h = 0.0583 * 4;
	} else if(count >= 8) {
		list_h = 0.0583 * 7;
	} else {
		list_h = 0.0583 * (count - 1);
	}
}

// Returns -1 for a list without a title
stock get_list_title_pos(side, count, has_title, &Float:x, &Float:y)
{
	new count_copy = count; // redundant as written

	count = count_copy;
	if(!has_title) {
		return -1;
	}
	if(0 == side) {
		x = 0.275;
	} else if(side == 1) {
		x = 0.74;
	}
	new Float:list_h;
	get_list_height(count, has_title, list_h);
	y = 0.5 - 0.5 * list_h; // the top edge
	return 0;
}

stock get_list_body_pos(side, count, has_title, &Float:x, &Float:y)
{
	new count_copy = count; // redundant as written

	count = count_copy;
	if(0 == side) {
		x = 0.275;
	} else if(side == 1) {
		x = 0.74;
	}
	if(!has_title) {
		y = 0.5;
	} else {
		y = 0.5 + 0.5 * 0.0875; // lower by half the title
	}
}

stock get_list_top(count, has_title, &Float:y)
{
	new Float:list_h;

	get_list_height(count, has_title, list_h);
	if(has_title) {
		y = 0.0875 + (0.5 - 0.5 * list_h); // below the title
	} else {
		y = 0.5 - 0.5 * list_h;
	}
}

stock get_scroll_bar_pos(side, count, has_title, &Float:x, &Float:y)
{
	new Float:list_x;

	get_list_body_pos(side, count, has_title, list_x, y);
	if(0 == side) {
		x = 0.047; // at the left edge
	} else if(side == 1) {
		x = 0.953; // at the right edge
	}
}

#if !defined PAGE_ARROW_NEXT

// As in edpage.inc
const PAGE_ARROW_NEXT = 0;
const PAGE_ARROW_NEXT_LIT = 1;
const PAGE_ARROW_PREV = 2;
const PAGE_ARROW_PREV_LIT = 3;
#endif

stock update_page_arrows(arrows[], show_prev, show_next, next_lit, prev_lit)
{
	if(show_next == 1) {
		if(next_lit == 1) {
			AnimColor(arrows[PAGE_ARROW_NEXT], 1.0, 1.0, 1.0, 0.0, 200.0, 0.0, ANIM_FUNC_LINEAR);
			AnimColor(arrows[PAGE_ARROW_NEXT_LIT], 1.0, 1.0, 1.0, 1.0, 200.0, 0.0, ANIM_FUNC_LINEAR);
		} else { // plain
			AnimColor(arrows[PAGE_ARROW_NEXT], 1.0, 1.0, 1.0, 1.0, 200.0, 0.0, ANIM_FUNC_LINEAR);
			AnimColor(arrows[PAGE_ARROW_NEXT_LIT], 1.0, 1.0, 1.0, 0.0, 200.0, 0.0, ANIM_FUNC_LINEAR);
		}
	} else { // hidden
		AnimColor(arrows[PAGE_ARROW_NEXT], 1.0, 1.0, 1.0, 0.0, 200.0, 0.0, ANIM_FUNC_LINEAR);
		AnimColor(arrows[PAGE_ARROW_NEXT_LIT], 1.0, 1.0, 1.0, 0.0, 200.0, 0.0, ANIM_FUNC_LINEAR);
	}
	if(show_prev == 1) {
		if(prev_lit == 1) {
			AnimColor(arrows[PAGE_ARROW_PREV], 1.0, 1.0, 1.0, 0.0, 200.0, 0.0, ANIM_FUNC_LINEAR);
			AnimColor(arrows[PAGE_ARROW_PREV_LIT], 1.0, 1.0, 1.0, 1.0, 200.0, 0.0, ANIM_FUNC_LINEAR);
		} else {
			AnimColor(arrows[PAGE_ARROW_PREV], 1.0, 1.0, 1.0, 1.0, 200.0, 0.0, ANIM_FUNC_LINEAR);
			AnimColor(arrows[PAGE_ARROW_PREV_LIT], 1.0, 1.0, 1.0, 0.0, 200.0, 0.0, ANIM_FUNC_LINEAR);
		}
	} else {
		AnimColor(arrows[PAGE_ARROW_PREV], 1.0, 1.0, 1.0, 0.0, 200.0, 0.0, ANIM_FUNC_LINEAR);
		AnimColor(arrows[PAGE_ARROW_PREV_LIT], 1.0, 1.0, 1.0, 0.0, 200.0, 0.0, ANIM_FUNC_LINEAR);
	}
}

stock fade_ed_background(Float:target_a, Float:duration)
{
	new scene = wndGetScene(WND_BG);
	if(0 != scene) {
		SendMessage(scene, TAG("FADE"), target_a, duration, 0, 0); // alpha and duration in ms
	}
}

#if !defined g_any_child2
new g_any_child2[1];
#endif
#if !defined g_any_next2
new g_any_next2[1];
#endif

// Records the textures of the IMG elements in IMG_RESOURCE elements
stock load_image_resources()
{
	new id[64];
	new buf[64];
	new node;
	new len;

	for(node = domFirstChild(domRoot(), g_any_child2); node; node = domNext(node, g_any_next2)) {
		domGetTagName(node, buf, 64);
		if(0 != strcmp("IMG", buf)) {
			continue;
		}
		len = domGetData(node, "id", id, 64);
		if(0 == len) {
			continue;
		}
		len = domGetData(node, "src", buf, 64);
		if(0 == len) {
			continue;
		}
		imgDecStart(buf, 0, 0, -1, 100, 0); // as large as the file
		for(;;) {
			new status = imgDecSync();
			switch(status) {
				case IMG_BUSY: {
				}
				case IMG_DONE: {
					new tex;
					new tex_w;
					new tex_h;
					new res;
					tex = imgTexID();
					imgKeepTex(tex); // not freed with the next image
					tex_w = imgTexOrgWidth();
					tex_h = imgTexOrgHeight();

					// The texture and its size, by the id of the image
					res = domAddTag(domRoot(), "IMG_RESOURCE");
					domSetData(res, "id", id);
					sprintf(buf, "%d", tex);
					domSetData(res, "texture", buf);
					sprintf(buf, "%d", tex_w);
					domSetData(res, "w", buf);
					sprintf(buf, "%d", tex_h);
					domSetData(res, "h", buf);
					break; // out of the loop
				}
				case IMG_FAILED: {
					printf("@@@ Error : image decode fail. [%s]\n", buf);
					break;
				}
				default: {
				}
			}

			sleep;
		}
	}
}
