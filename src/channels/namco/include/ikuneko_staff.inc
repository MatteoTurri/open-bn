// The staff roll, with the texts of the page

#if defined _ikuneko_staff_included
	#endinput
#endif
#define _ikuneko_staff_included

const STAFF_NONE = 0;
const STAFF_LOAD = 1;
const STAFF_ROLL = 2;
const STAFF_LAST = 3; // the copyright, which stays still

const STAFF_LABEL_MAX = 24;
const STAFF_LOGO_MAX = 2;
const STAFF_GONE = -300;  // place of a logo that is not there
const STAFF_BOTTOM = 896; // of the screen, in half pixels

new g_staff_state; // STAFF_NONE to STAFF_LAST
new g_staff_texture;
new g_staff_labels[STAFF_LABEL_MAX];
new g_staff_label_y[STAFF_LABEL_MAX]; // half pixels, or -1
new g_staff_label_next;
new g_staff_logos[STAFF_LOGO_MAX];
new g_staff_logo_y[STAFF_LOGO_MAX];
new g_staff_logo_next;
new g_staff_tag;
new g_staff_line; // element that comes in
new g_staff_wait; // frames before the next one

stock init_staff_roll()
{
	g_staff_tag = 0;
	find_tag(0, g_staff_tag, "staffroll");
	g_staff_state = STAFF_NONE;
}

stock start_staff_roll()
{
	new tag, i;
	tag = 0;
	find_tag(g_staff_tag, tag, "texture");
	if((g_staff_texture = load_texture(tag, TEXTURE_LOAD)) == -1) {
		printf("error(ikuneko): Can't load logo texture.");
	}

	for(i = 0; i < STAFF_LABEL_MAX; i++) {
		g_staff_label_y[i] = -1;
	}
	for(i = 0; i < STAFF_LOGO_MAX; i++) {
		g_staff_logo_y[i] = STAFF_GONE;
	}

	detach_bg();
	start_fade(100, 0, 60, -1);
	soundBgmStop();
	load_bgm("ikuneko");

	g_staff_line = 0;
	g_staff_wait = 0;
	g_staff_state = STAFF_LOAD;
}

// 1 at the end
stock update_staff_roll()
{
	new name[4], text[128], w, h, u, v, i;
	switch(g_staff_state) {
		case STAFF_NONE: {
		}

		case STAFF_LOAD: {
			g_staff_wait++;
			if(g_staff_wait > 60 && is_texture_ready(g_staff_texture) == 1) {
				play_bgm(40);
				g_staff_label_next = 0;
				g_staff_logo_next = 0;
				g_staff_wait = 60;
				g_staff_state = STAFF_ROLL;
			}
		}

		case STAFF_ROLL: {
			// Everything goes up, half a pixel a frame
			for(i = 0; i < STAFF_LABEL_MAX; i++) {
				if(g_staff_label_y[i] >= 0) {
					g_staff_label_y[i] -= 1;
					if(g_staff_label_y[i] < 0) {
						Destroy(g_staff_labels[i]);
					} else {
						SetPos(g_staff_labels[i], 320.0, g_staff_label_y[i] / float(2), 0.0, 0);
					}
				}
			}

			for(i = 0; i < STAFF_LOGO_MAX; i++) {
				if(g_staff_logo_y[i] > STAFF_GONE) {
					g_staff_logo_y[i] -= 1;
					if(g_staff_logo_y[i] <= STAFF_GONE) {
						destroy_object(g_staff_logos[i]);
					} else {
						move_object(g_staff_logos[i], 320, floatround(g_staff_logo_y[i] / float(2), 0), 1);
					}
				}
			}

			// The next line comes in from below
			if(--g_staff_wait < 0) {
				next_tag(name, g_staff_tag, g_staff_line, 4);
				if(0 == strcmp(name, "logo")) {
					get_tag_data(text, g_staff_line, "width", 128);
					w = atoi(text);
					get_tag_data(text, g_staff_line, "height", 128);
					h = atoi(text);
					get_tag_data(text, g_staff_line, "u", 128);
					u = atoi(text);
					get_tag_data(text, g_staff_line, "v", 128);
					v = atoi(text);
					g_staff_logo_y[g_staff_logo_next] = STAFF_BOTTOM;
					g_staff_logos[g_staff_logo_next] = create_object(g_screen, w, h, 0xFFFFFFFF, g_staff_texture, u,
							v, w, h);
					set_object_center(g_staff_logos[g_staff_logo_next], w / 2.0, 0.0, 0);
					move_object(g_staff_logos[g_staff_logo_next], 320, g_staff_logo_y[g_staff_logo_next] / 2, 1);
					show_object(g_staff_logos[g_staff_logo_next], 1);
					g_staff_logo_next = (g_staff_logo_next + 1) % STAFF_LOGO_MAX;
					g_staff_wait = (h + 20) * 2;
				} else if(0 == strcmp(name, "part")) {
					get_text(text, g_staff_line, 128);
					g_staff_label_y[g_staff_label_next] = STAFF_BOTTOM;
					create_label(g_staff_labels[g_staff_label_next], g_screen, text, 12, 320,
							g_staff_label_y[g_staff_label_next] / 2, 0xFFFFFFFF, 1, ALIGN_CENTER, ALIGN_CENTER);
					g_staff_wait = 40;
					g_staff_label_next = (g_staff_label_next + 1) % STAFF_LABEL_MAX;
				} else if(0 == strcmp(name, "person")) {
					get_text(text, g_staff_line, 128);
					g_staff_label_y[g_staff_label_next] = STAFF_BOTTOM;
					create_label(g_staff_labels[g_staff_label_next], g_screen, text, 14, 320,
							g_staff_label_y[g_staff_label_next] / 2, 0xFFFFFFFF, 1, ALIGN_CENTER, ALIGN_CENTER);
					g_staff_wait = 36;
					g_staff_label_next = (g_staff_label_next + 1) % STAFF_LABEL_MAX;
				} else if(0 == strcmp(name, "br")) {
					g_staff_wait = 48;
					if(get_tag_data(text, g_staff_line, "line", 128) == 1) {
						g_staff_wait = g_staff_wait + atoi(text) * 16;
					}
				} else if(0 == strcmp(name, "copyright")) {
					get_text(text, g_staff_line, 128);

					// The copyright sign in UTF-8
					text{0} = 194;
					text{1} = 169;
					g_staff_label_y[g_staff_label_next] = 340;
					create_label(g_staff_labels[g_staff_label_next], g_screen, text, 12, 600, 340, 0x00FFFFFF, 1,
							ALIGN_RIGHT, ALIGN_CENTER);
					AnimColor(g_staff_labels[g_staff_label_next], 1.0, 1.0, 1.0, 1.0, 1000.0, 0.0, ANIM_FUNC_LINEAR);
					g_staff_wait = 600;
					g_staff_state = STAFF_LAST;
				} else {
					g_staff_wait = 0;
				}
			}
		}

		case STAFF_LAST: {
			if(g_staff_wait == 60) {
				start_fade(0, 100, 60, FADE_BLACK);
				soundBgmStop();
			}
			if(--g_staff_wait < 0) {
				for(i = 0; i < STAFF_LABEL_MAX; i++) {
					if(g_staff_label_y[i] >= 0) {
						Destroy(g_staff_labels[i]);
					}
				}
				for(i = 0; i < STAFF_LOGO_MAX; i++) {
					if(g_staff_logo_y[i] > STAFF_GONE) {
						destroy_object(g_staff_logos[i]);
					}
				}
				g_staff_state = STAFF_NONE;
				return 1;
			}
		}
	}
	return 0;
}
