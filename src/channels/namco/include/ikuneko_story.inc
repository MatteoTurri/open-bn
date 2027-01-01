// The stories: scenes with images, cells and voices, each at its time in the scene

#if defined _ikuneko_story_included
	#endinput
#endif
#define _ikuneko_story_included

const STORY_NONE = 0;
const STORY_FADE = 1;
const STORY_SCENE = 2;    // a new scene
const STORY_PRELOAD = 3;  // downloads what comes later
const STORY_LOAD = 4;     // loads what comes first
const STORY_PLAY = 10;
const STORY_BANK = 11;    // waits for the voices of a bank
const STORY_BGM = 12;     // waits for the music
const STORY_PAUSE = 13;   // until cross
const STORY_STOP = 20;    // until the next voice is due
const STORY_FINISH = 21;  // until the end of the scene

const LOAD_FIRST = 0;
const LOAD_NEXT = 1;
const LOAD_DONE = 2;

// What the next element of the scene does
const EVENT_NONE = 0;
const EVENT_BGM_STOP = 10;
const EVENT_PAUSE = 11;
const EVENT_TEXTURE_RELEASE = 20;
const EVENT_BG = 30;
const EVENT_BG_PAN = 31;
const EVENT_BG_FADE = 32;
const EVENT_BG_REMOVE = 33;
const EVENT_BG_BLUR = 34;
const EVENT_CELL = 40;
const EVENT_CELL_SET = 41;
const EVENT_CELL_REMOVE = 42;

// Textures of the scene
const TEXTURES_ASK = 0;
const TEXTURES_WAIT = 1;
const TEXTURES_READY = 2;

const STORY_TEXTURE_MAX = 8;
const CELL_MAX = 8;

const MODE_STILL = 0;
const MODE_DREAM = 1;  // flies around, and appears somewhere else when it gets to the border
const MODE_UPDOWN = 2;
const MODE_ROTATE = 3; // to and fro
const MODE_FLASH = 4;

new g_story_state; // STORY_*
new g_story_loading; // the text blinks
new g_story_path[32];
new g_voice_volume = 127;

// Elements: the story, the scene, and the next one to do
new g_story_tag;
new g_scene_tag;
new g_scene_end; // frames
new g_story_stopping;
new g_event_tag;
new g_event; // EVENT_*
new g_event_time; // frames, or -1

// Voices: a bank has some of them
new g_bank_tag;
new g_bank_bd[32];
new g_bank_hd[32];
new g_bank_state; // LOAD_*
new g_bank_time; // when the next one loads
new g_bank_loading;

// Music
new g_music_tag;
new g_music_bd[32];
new g_music_hd[32];
new g_music_sq[32];
new g_music_state; // LOAD_*
new g_music_time; // when it starts
new g_music_load_time;
new g_music_loading;
new g_load_retries;
new g_voice_tag;
new g_voice_note;
new g_voice_time;

// Textures
new g_texture_tag_next;
new g_story_texture_state; // TEXTURES_*
new g_story_texture_time;
new g_story_textures[STORY_TEXTURE_MAX];
new g_story_texture_ids[STORY_TEXTURE_MAX][16];

// Arguments of the next event
new g_event_id[16];
new g_event_x;
new g_event_y;
new g_event_period;
new g_event_fade;
new g_event_fade_from;
new g_event_fade_to;
new g_event_color;
new g_event_fade_period;
new g_event_blur;
new g_event_cell;

// The cells: pieces of a texture
new g_cells[CELL_MAX]; // objects
new g_cell_ids[CELL_MAX][16];
new g_cell_mode[CELL_MAX]; // MODE_*
new g_scene_time; // frames
new g_blink_time;
new Float:g_cell_x[CELL_MAX];
new Float:g_cell_y[CELL_MAX];
new g_cell_w[CELL_MAX];
new g_cell_h[CELL_MAX];
new g_cell_u[CELL_MAX];
new g_cell_v[CELL_MAX];
new g_cell_center_x[CELL_MAX];
new g_cell_center_y[CELL_MAX];
new Float:g_move_x[CELL_MAX];
new Float:g_move_y[CELL_MAX];
new g_move_time[CELL_MAX];
new g_move_period[CELL_MAX];
new Float:g_cell_angle[CELL_MAX]; // degrees
new g_alpha_from[CELL_MAX]; // percent
new g_alpha_to[CELL_MAX];
new g_alpha_period[CELL_MAX];
new g_alpha_time[CELL_MAX];
new g_mode_time[CELL_MAX];
new Float:g_cell_turn[CELL_MAX]; // degrees a frame
new g_size_w[CELL_MAX];
new g_size_h[CELL_MAX];
new g_size_period[CELL_MAX];
new g_size_time[CELL_MAX];
new g_scale_x_from[CELL_MAX]; // percent
new g_scale_x_to[CELL_MAX];
new g_scale_y_from[CELL_MAX];
new g_scale_y_to[CELL_MAX];
new g_scale_period[CELL_MAX];
new g_scale_time[CELL_MAX];

stock init_story(path[])
{
	copy_string(g_story_path, path, 32);
	sprintf(g_music_sq, "%ssound/sqVol8div.sqe", path);
	g_blink_time = 0;
	g_story_loading = 0;
	g_story_state = STORY_NONE;
	g_story_stopping = 0;
	init_story_cells();
}

stock play_story(id[])
{
	soundBgmStop();
	g_story_stopping = 0;
	g_story_tag = 0;
	find_tag(0, g_story_tag, "story", id);
	set_scene();
}

stock stop_story()
{
	if(0 == g_story_stopping) {
		printf("story: stop\n");
		g_story_stopping = 1;
		SetSystemParam(SYS_PADHELP, 0);
	}
}

stock end_story()
{
	Hide(g_loading_label);
	soundBgmStop();
	detach_bg();
	Hide(g_loading_label); // redundant as written
	g_story_loading = 0;
	g_story_state = STORY_NONE;
}

stock set_scene(id[] = "")
{
	g_scene_tag = 0;
	find_tag(g_story_tag, g_scene_tag, "scene", id);
	g_scene_end = get_time(g_scene_tag);
	g_scene_time = 0;
	g_story_state = STORY_FADE;
}

stock update_story()
{
	new ready, value[32];
	new Float:angle, Float:scale_x, Float:scale_y;
	new x, y, w, h, i;

	g_blink_time = (g_blink_time + 1) % 60;
	if(g_story_loading == 1) {
		if(0 == g_blink_time) {
			Show(g_loading_label);
		}
		if(g_blink_time == 30) {
			Hide(g_loading_label);
		}
	}

	for(i = 0; i < CELL_MAX; i++) {
		if(-1 != g_cells[i]) {
			if(-1 != g_move_period[i]) {
				g_move_time[i]++;
				x = floatround(g_cell_x[i] + (g_move_x[i] - g_cell_x[i]) * g_move_time[i] / g_move_period[i], 0);
				y = floatround(g_cell_y[i] + (g_move_y[i] - g_cell_y[i]) * g_move_time[i] / g_move_period[i], 0);
				move_object(g_cells[i], x, y, 1);
				if(g_move_time[i] >= g_move_period[i]) {
					g_cell_x[i] = g_move_x[i];
					g_cell_y[i] = g_move_y[i];
					g_move_period[i] = -1;
				}
			}

			if(-1 != g_alpha_period[i]) {
				g_alpha_time[i]++;
				set_object_argb(g_cells[i],
						(g_alpha_from[i] + (g_alpha_to[i] - g_alpha_from[i]) *
						g_alpha_time[i] / float(g_alpha_period[i])) / 100.0, 1.0, 1.0, 1.0);
				if(g_alpha_time[i] >= g_alpha_period[i]) {
					g_alpha_period[i] = -1;
				}
			}

			if(-1 != g_scale_period[i]) {
				g_scale_time[i]++;
				scale_x = (g_scale_x_from[i] + (g_scale_x_to[i] - g_scale_x_from[i]) *
						g_scale_time[i] / float(g_scale_period[i])) / 100.0;
				scale_y = (g_scale_y_from[i] + (g_scale_y_to[i] - g_scale_y_from[i]) *
						g_scale_time[i] / float(g_scale_period[i])) / 100.0;
				scale_object(g_cells[i], scale_x, scale_y, 1);
				if(g_scale_time[i] >= g_scale_period[i]) {
					g_scale_period[i] = -1;
				}
			}

			if(-1 != g_size_period[i]) {
				g_size_time[i]++;
				w = g_cell_w[i] + (g_size_w[i] - g_cell_w[i]) * g_size_time[i] / g_size_period[i];
				h = g_cell_h[i] + (g_size_h[i] - g_cell_h[i]) * g_size_time[i] / g_size_period[i];
				resize_object(g_cells[i], w, h);
				set_object_area(g_cells[i], g_cell_u[i], g_cell_v[i], w, h);
				set_object_center(g_cells[i], float(g_cell_center_x[i]), float(g_cell_center_y[i]), 1);
				if(g_size_time[i] >= g_size_period[i]) {
					g_size_period[i] = -1;
				}
			}

			switch(g_cell_mode[i]) {
				case MODE_UPDOWN: {
					g_mode_time[i] = (g_mode_time[i] + 1) % 60;
					y = floatround(g_cell_y[i] + 5.0 * sin(g_pi * g_mode_time[i] / 30.0), 0);
					move_object(g_cells[i], floatround(g_cell_x[i], 0), y, 1);
				}

				case MODE_ROTATE: {
					g_mode_time[i] = (g_mode_time[i] + 1) % 60;
					angle = g_cell_angle[i] + 5 * sin(g_pi * g_mode_time[i] / 30.0);
					rotate_object(g_cells[i], angle, 1);
				}

				case MODE_DREAM: {
					// Another turn now and then
					if(0 == g_mode_time[i]) {
						g_cell_turn[i] = (random(100) - 50) / 100.0;
						g_mode_time[i] = random(300) + 60;
					}

					g_cell_angle[i] = g_cell_angle[i] + g_cell_turn[i];
					if(g_cell_angle[i] < 0.0) {
						g_cell_angle[i] += 360.0;
					}
					if(g_cell_angle[i] > 360.0) {
						g_cell_angle[i] -= 360.0;
					}

					g_cell_x[i] += 0.7 * -cos(g_pi * g_cell_angle[i] / 180.0);
					g_cell_y[i] += 0.7 * -sin(g_pi * g_cell_angle[i] / 180.0);

					// At the border: away, as long as the time is below 0
					if(g_mode_time[i] > 0 && (g_cell_x[i] < 60.0 || g_cell_x[i] > 580.0 || g_cell_y[i] < 120.0 ||
							g_cell_y[i] > 328.0)) {
						g_mode_time[i] = -61;
						g_alpha_from[i] = 100;
						g_alpha_to[i] = 0;
						g_alpha_time[i] = 0;
						g_alpha_period[i] = 60;
					}

					rotate_object(g_cells[i], g_cell_angle[i], 0);
					move_object(g_cells[i], floatround(g_cell_x[i], 0), floatround(g_cell_y[i], 0), 1);

					g_mode_time[i] -= g_mode_time[i] > 0 ? 1 : -1;
					if(g_mode_time[i] == -1) {
						g_cell_x[i] = float(random(440) + 100);
						g_cell_y[i] = float(random(228) + 100);
						g_cell_angle[i] = float(random(360));
						g_mode_time[i] = 0;
						g_alpha_from[i] = 0;
						g_alpha_to[i] = 100;
						g_alpha_period[i] = 60;
						g_alpha_time[i] = 0;
					}
				}

				case MODE_FLASH: {
					g_mode_time[i] = (g_mode_time[i] + 1) % 360;
					angle = 0.25 + 0.25 * (1.0 + -cos(g_pi * g_mode_time[i] / 180));
					set_object_argb(g_cells[i], angle, 1.0, 1.0, 1.0);
				}
			}
		}
	}

	switch(g_story_state) {
		case STORY_NONE: {
		}

		case STORY_FADE: {
			if(g_scene_time++ >= 60) {
				printf("fade\n");
				remove_bg();
				g_story_loading = 1;
				g_story_state = STORY_SCENE;
			}
		}

		case STORY_SCENE: {
			g_scene_time = 0;
			g_event_tag = 0;
			g_event_time = 0;
			g_event = EVENT_NONE;
			g_music_tag = 0;
			g_music_state = LOAD_FIRST;
			g_music_loading = 0;
			g_bank_tag = 0;
			g_bank_state = LOAD_FIRST;
			g_bank_loading = 0;
			init_story_textures();
			g_texture_tag_next = 0;
			g_story_texture_state = TEXTURES_ASK;
			g_story_state = STORY_PRELOAD;
		}

		case STORY_PRELOAD: {
			// All the music but the first, which comes in STORY_LOAD
			if(LOAD_DONE != g_music_state) {
				if(0 == g_music_loading) {
					if(0 == find_tag(g_scene_tag, g_music_tag, "bgm")) {
						g_music_state = LOAD_DONE;
					} else {
						get_tag_data(value, g_music_tag, "bd", 32);
						sprintf(g_music_bd, "%s%s", g_story_path, value);
						get_tag_data(value, g_music_tag, "hd", 32);
						sprintf(g_music_hd, "%s%s", g_story_path, value);
						if(LOAD_FIRST == g_music_state) {
							g_music_state = LOAD_NEXT;
						} else {
							soundBgmLoadStart(g_music_bd, g_music_hd, g_music_sq);
							g_music_loading = 1;
							printf("preload bgm: %s\n", g_music_bd);
						}
					}
				} else {
					if((i = soundBgmLoadSync()) == 1) {
						g_music_loading = 0;
					} else if(i == -1) {
						printf("Error(ikuneko): Can't preload %s bgm data.\n", g_music_bd);
						g_music_loading = 0;
					}
				}
			}

			// The same for the voices
			if(g_music_state == LOAD_DONE && LOAD_DONE != g_bank_state) {
				if(0 == g_bank_loading) {
					if(0 == find_tag(g_scene_tag, g_bank_tag, "bank")) {
						g_bank_state = LOAD_DONE;
					} else {
						get_tag_data(value, g_bank_tag, "bd", 32);
						sprintf(g_bank_bd, "%s%s", g_story_path, value);
						get_tag_data(value, g_bank_tag, "hd", 32);
						sprintf(g_bank_hd, "%s%s", g_story_path, value);
						if(LOAD_FIRST == g_bank_state) {
							g_bank_state = LOAD_NEXT;
						} else {
							soundSeLoadStart(g_bank_bd, g_bank_hd);
							g_bank_loading = 1;
							printf("preload bank: %s\n", g_bank_bd);
						}
					}
				} else {
					if((i = soundSeLoadSync()) == 1) {
						g_bank_loading = 0;
					} else if(i == -1) {
						printf("Error(ikuneko): Can't preload %s se data.\n", g_bank_bd);
						g_bank_loading = 0;
					}
				}
			}

			// The textures that come later
			if(TEXTURES_WAIT != g_story_texture_state) {
				if(0 == find_tag(g_scene_tag, g_texture_tag_next, "texture")) {
					g_story_texture_state = TEXTURES_WAIT;
				} else if(0 != get_time(g_texture_tag_next)) {
					printf("preload texture\n");
					if(load_texture(g_texture_tag_next, TEXTURE_PRELOAD) < 0) {
						g_story_texture_state = TEXTURES_WAIT;
					}
				}
			}

			// All of it is here: now what comes first
			if(g_story_texture_state == TEXTURES_WAIT && g_music_state == LOAD_DONE && g_bank_state == LOAD_DONE) {
				g_music_tag = 0;
				g_music_state = LOAD_FIRST;
				g_music_loading = 0;
				g_music_time = -1;
				g_music_load_time = -1;
				g_bank_tag = 0;
				g_bank_state = LOAD_FIRST;
				g_bank_loading = 0;
				g_bank_time = -1;
				g_texture_tag_next = 0;
				g_story_texture_state = TEXTURES_ASK;
				g_story_texture_time = -1;
				g_story_state = STORY_LOAD;
			}
		}

		case STORY_LOAD: {
			// The first one, and when to load the second
			if(LOAD_DONE != g_music_state) {
				if(0 == g_music_loading) {
					if(0 == find_tag(g_scene_tag, g_music_tag, "bgm")) {
						g_music_state = LOAD_DONE;
					} else {
						get_tag_data(value, g_music_tag, "bd", 32);
						sprintf(g_music_bd, "%s%s", g_story_path, value);
						get_tag_data(value, g_music_tag, "hd", 32);
						sprintf(g_music_hd, "%s%s", g_story_path, value);
						if(LOAD_FIRST == g_music_state) {
							g_music_time = get_time(g_music_tag);
							soundBgmLoadStart(g_music_bd, g_music_hd, g_music_sq);
							g_music_loading = 1;
							g_load_retries = 0;
							printf("load bgm: %s\n", g_music_bd);
						} else {
							g_music_load_time = get_time(g_music_tag, "load");
						}
						g_music_state++;
					}
				} else {
					if((i = soundBgmLoadSync()) == 1) {
						g_music_loading = 0;
					} else if(i == -1) {
						if(g_load_retries < SOUND_RETRIES) {
							printf("Error(ikuneko): Can't load %s bgm data. retry %d.\n", g_music_bd,
									++g_load_retries);
							soundBgmLoadStart(g_music_bd, g_music_hd, g_music_sq);
						} else {
							printf("Error(ikuneko): Can't load %s bgm data. give up!\n", g_music_bd);
							g_music_loading = 0;
						}
					}
				}
			}

			if(g_music_state == LOAD_DONE && LOAD_DONE != g_bank_state) {
				if(0 == g_bank_loading) {
					if(0 == find_tag(g_scene_tag, g_bank_tag, "bank")) {
						g_bank_state = LOAD_DONE;
					} else {
						get_tag_data(value, g_bank_tag, "bd", 32);
						sprintf(g_bank_bd, "%s%s", g_story_path, value);
						get_tag_data(value, g_bank_tag, "hd", 32);
						sprintf(g_bank_hd, "%s%s", g_story_path, value);
						if(LOAD_FIRST == g_bank_state) {
							soundSeLoadStart(g_bank_bd, g_bank_hd);
							g_bank_loading = 1;
							g_load_retries = 0;
							printf("load bank: %s\n", g_bank_bd);
						} else {
							g_bank_time = get_time(g_bank_tag);
						}
						g_bank_state++;
					}
				} else {
					if((i = soundSeLoadSync()) == 1) {
						g_bank_loading = 0;
					} else if(i == -1) {
						if(g_load_retries < SOUND_RETRIES) {
							printf("Error(ikuneko): Can't load %s se data. retry %d.\n", g_bank_bd, ++g_load_retries);
							soundSeLoadStart(g_bank_bd, g_bank_hd);
						} else {
							printf("Error(ikuneko): Can't load %s se data. give up!\n", g_bank_bd);
							g_bank_loading = 0;
						}
					}
				}
			}

			// Those at time 0
			if(TEXTURES_ASK == g_story_texture_state) {
				if(0 == find_tag(g_scene_tag, g_texture_tag_next, "texture")) {
					g_story_texture_time = -1;
					g_story_texture_state = TEXTURES_WAIT;
				} else {
					g_story_texture_time = get_time(g_texture_tag_next);
					if(0 != g_story_texture_time) {
						g_story_texture_state = TEXTURES_WAIT;
					} else {
						load_story_texture(g_texture_tag_next);
					}
				}
			} else if(g_story_texture_state == TEXTURES_WAIT) {
				ready = are_story_textures_ready();
				if(ready == 1) {
					g_story_texture_state = TEXTURES_READY;
				}
			}

			if(g_story_texture_state == TEXTURES_READY && g_music_state == LOAD_DONE && g_bank_state == LOAD_DONE) {
				g_voice_tag = 0;
				find_tag(g_scene_tag, g_voice_tag, "voice");
				get_tag_data(value, g_voice_tag, "note", 32);
				g_voice_note = atoi(value);
				g_voice_time = get_time(g_voice_tag);

				Hide(g_loading_label);
				g_story_loading = 0;
				g_story_state = STORY_PLAY;
			}
		}

		case STORY_PLAY: {
			// Does the elements whose time has come, and reads the next
			while(-1 != g_event_time && g_scene_time >= g_event_time) {
				switch(g_event) {
					case EVENT_BGM_STOP: {
						soundBgmStop();
						g_event = EVENT_NONE;
					}

					case EVENT_PAUSE: {
						SetSystemParam(SYS_PADHELP, PADHELP_CROSS);
						g_story_state = STORY_PAUSE;
						g_event = EVENT_NONE;
					}

					case EVENT_TEXTURE_RELEASE: {
						release_story_texture(g_texture_tag_next);
						g_event = EVENT_NONE;
					}

					case EVENT_BG: {
						set_fade(g_event_fade, g_event_color);
						set_blur(g_event_blur * 15 / 100);
						show_bg(find_story_texture(g_event_id), g_event_x, g_event_y);
						g_event = EVENT_NONE;
					}

					case EVENT_BG_PAN: {
						pan_bg(g_event_x, g_event_y, g_event_period);
						g_event = EVENT_NONE;
					}

					case EVENT_BG_FADE: {
						start_fade(g_event_fade_from, g_event_fade_to, g_event_fade_period, g_event_color);
						g_event = EVENT_NONE;
					}

					case EVENT_BG_REMOVE: {
						detach_bg();
						g_event = EVENT_NONE;
					}

					case EVENT_BG_BLUR: {
						set_blur(g_event_blur * 15 / 100);
						g_event = EVENT_NONE;
					}

					case EVENT_CELL: {
						create_story_cell(g_event_cell);
						g_event = EVENT_NONE;
					}

					case EVENT_CELL_SET: {
						set_story_cell(g_event_cell);
						g_event = EVENT_NONE;
					}

					case EVENT_CELL_REMOVE: {
						remove_story_cell(g_event_cell);
						g_event = EVENT_NONE;
					}
				}

				if(next_tag(value, g_scene_tag, g_event_tag, 32) == 1) {
					if(0 == strcmp(value, "fade")) {
						g_event = EVENT_BGM_STOP;
						g_event_time = get_time(g_event_tag);
					} else if(0 == strcmp(value, "pose")) {
						g_event = EVENT_PAUSE;
						g_event_time = get_time(g_event_tag);
					} else if(0 == strcmp(value, "tex-release")) {
						g_event = EVENT_TEXTURE_RELEASE;
						g_texture_tag_next = g_event_tag;
					} else if(0 == strcmp(value, "bg")) {
						g_event = EVENT_BG;
						g_event_time = get_time(g_event_tag);
						get_tag_data(g_event_id, g_event_tag, "id", 16);
						g_event_x = get_tag_data(value, g_event_tag, "ofsX", 32) == 1 ? atoi(value) : 0;
						g_event_y = get_tag_data(value, g_event_tag, "ofsY", 32) == 1 ? atoi(value) : 0;
						g_event_fade = get_tag_data(value, g_event_tag, "fadeRate", 32) == 1 ? atoi(value) : 0;
						g_event_color = get_tag_data(value, g_event_tag, "fadeColor", 32) == 1 ?
								0 == strcmp(value, "white") ? FADE_WHITE :
								0 == strcmp(value, "red") ? FADE_RED : FADE_BLACK : g_event_color;
						g_event_blur = get_tag_data(value, g_event_tag, "defocus", 32) == 1 ? atoi(value) : 0;
					} else if(0 == strcmp(value, "bg-pan")) {
						g_event = EVENT_BG_PAN;
						g_event_time = get_time(g_event_tag);
						g_event_x = get_tag_data(value, g_event_tag, "toX", 32) == 1 ? atoi(value) : g_bg_x;
						g_event_y = get_tag_data(value, g_event_tag, "toY", 32) == 1 ? atoi(value) : g_bg_y;
						g_event_period = get_time(g_event_tag, "period");
					} else if(0 == strcmp(value, "bg-fade")) {
						g_event = EVENT_BG_FADE;
						g_event_time = get_time(g_event_tag);
						g_event_fade_from = get_tag_data(value, g_event_tag, "from", 32) == 1 ?
								atoi(value) : g_event_fade;
						g_event_fade_to = get_tag_data(value, g_event_tag, "to", 32) == 1 ?
								atoi(value) : g_event_fade;
						g_event_fade = g_event_fade_to;
						g_event_color = get_tag_data(value, g_event_tag, "color", 32) == 1 ?
								0 == strcmp(value, "white") ? FADE_WHITE :
								0 == strcmp(value, "red") ? FADE_RED : FADE_BLACK : g_event_color;
						g_event_fade_period = get_time(g_event_tag, "period");
					} else if(0 == strcmp(value, "bg-del")) {
						g_event = EVENT_BG_REMOVE;
						g_event_time = get_time(g_event_tag);
					} else if(0 == strcmp(value, "bg-defocus")) {
						g_event = EVENT_BG_BLUR;
						g_event_blur = get_tag_data(value, g_event_tag, "value", 32) == 1 ? atoi(value) : 0;
					} else if(0 == strcmp(value, "cell")) {
						g_event = EVENT_CELL;
						g_event_time = get_time(g_event_tag);
						g_event_cell = g_event_tag;
					} else if(0 == strcmp(value, "cell-set")) {
						g_event = EVENT_CELL_SET;
						g_event_time = get_time(g_event_tag);
						g_event_cell = g_event_tag;
					} else if(0 == strcmp(value, "cell-remove")) {
						g_event = EVENT_CELL_REMOVE;
						g_event_time = get_time(g_event_tag);
						g_event_cell = g_event_tag;
					}
				} else {
					g_event_time = -1;
				}
			}

			// One thing of the sounds and textures in a frame
			if(-1 != g_music_load_time && g_scene_time >= g_music_load_time) {
				soundBgmLoadStart(g_music_bd, g_music_hd, g_music_sq);
				g_load_retries = 0;
				g_music_time = get_time(g_music_tag);
				printf("load bgm: %s\n", g_music_bd);
				if(find_tag(g_scene_tag, g_music_tag, "bgm") == 1) {
					get_tag_data(value, g_music_tag, "bd", 32);
					sprintf(g_music_bd, "%s%s", g_story_path, value);
					get_tag_data(value, g_music_tag, "hd", 32);
					sprintf(g_music_hd, "%s%s", g_story_path, value);
					g_music_load_time = get_time(g_music_tag, "load");
				} else {
					g_music_load_time = -1;
				}
				g_story_state = STORY_BGM;
			} else if(-1 != g_music_time && g_scene_time >= g_music_time) {
				soundBgmSeek(2 * BGM_PART);
				soundBgmPlay();
				g_music_time = -1;
			} else if(-1 != g_bank_time && g_scene_time >= g_bank_time) {
				soundSeLoadStart(g_bank_bd, g_bank_hd);
				g_load_retries = 0;
				printf("load bank: %s\n", g_bank_bd);
				if(find_tag(g_scene_tag, g_bank_tag, "bank") == 1) {
					get_tag_data(value, g_bank_tag, "bd", 32);
					sprintf(g_bank_bd, "%s%s", g_story_path, value);
					get_tag_data(value, g_bank_tag, "hd", 32);
					sprintf(g_bank_hd, "%s%s", g_story_path, value);
					g_bank_time = get_time(g_bank_tag);
				} else {
					g_bank_time = -1;
				}
				g_bank_loading = 1;
			} else if(-1 != g_voice_time && g_scene_time >= g_voice_time) {
				if(g_bank_loading == 1 && 1 != soundSeLoadSync()) {
					g_story_state = STORY_BANK;
				} else {
					soundSePlay(g_voice_note, g_voice_volume);
					if(find_tag(g_scene_tag, g_voice_tag, "voice") == 1) {
						get_tag_data(value, g_voice_tag, "note", 32);
						g_voice_note = atoi(value);
						g_voice_time = get_time(g_voice_tag);
					} else {
						g_voice_time = -1;
					}
					g_bank_loading = 0;
				}
			} else if(-1 != g_story_texture_time && g_scene_time >= g_story_texture_time) {
				load_story_texture(g_texture_tag_next);
				if(find_tag(g_scene_tag, g_texture_tag_next, "texture") == 1) {
					g_voice_time = get_time(g_voice_tag); // NOTE: bug: not g_story_texture_time, the next one loads at once
				} else {
					g_story_texture_time = -1;
				}
			} else if(g_event_time == -1 && g_music_time == -1 && g_voice_time == -1) {
				g_story_state = STORY_FINISH;
			}

			g_scene_time++;
			if(g_story_stopping == 1) {
				g_story_state = STORY_STOP;
			}
		}

		case STORY_BANK: {
			if((i = soundSeLoadSync()) == 1) {
				// Late: back to the voice
				if(g_scene_time > g_voice_time) {
					printf("frame over %d\n", g_scene_time - g_voice_time);
					g_scene_time = g_voice_time - 1;
				}
				g_bank_loading = 0;
				g_story_state = STORY_PLAY;
			} else if(i == -1) {
				if(g_load_retries < SOUND_RETRIES) {
					printf("Error(ikuneko): Can't load %s se data. retry %d.\n", g_bank_bd, ++g_load_retries);
					soundSeLoadStart(g_bank_bd, g_bank_hd);
				} else {
					printf("Error(ikuneko): Can't load %s se data. give up!\n", g_bank_bd);
					g_bank_loading = 0;
					g_story_state = STORY_PLAY;
				}
			}
			g_scene_time++;
		}

		case STORY_BGM: {
			if((i = soundBgmLoadSync()) == 1) {
				g_story_state = STORY_PLAY;
			} else if(i == -1) {
				if(g_load_retries < SOUND_RETRIES) {
					printf("Error(ikuneko): Can't load %w bgm data. retry.\n", g_music_bd, ++g_load_retries);
					soundBgmLoadStart(g_music_bd, g_music_hd, g_music_sq);
				} else {
					printf("Error(ikuneko): Can't load %s bgm data. give up!\n", g_music_bd);
					g_story_state = STORY_PLAY;
				}
			}
			g_scene_time++;
		}

		case STORY_PAUSE: {
			if(0 != g_pressed & PAD_CROSS) {
				SetSystemParam(SYS_PADHELP, 0);
				g_story_state = STORY_PLAY;
			}
		}

		case STORY_STOP: {
			if(-1 != g_voice_time && g_scene_time >= g_voice_time) {
				g_voice_time = -1;
			}
			if(g_voice_time == -1) {
				soundBgmStop();
				remove_story_cells();
				release_story_textures();
				send_message(MSG_STORY_END, 0, 0, 0, 0);
				end_story();
				printf("story stoped\n");
			}
			g_scene_time++;
		}

		case STORY_FINISH: {
			if(g_scene_time >= g_scene_end) {
				remove_story_cells();
				release_story_textures();
				if(find_tag(g_story_tag, g_scene_tag, "scene") == 1) {
					g_scene_end = get_time(g_scene_tag);
					g_story_loading = 1;
					g_story_state = STORY_SCENE;
					printf("change scene\n");
				} else {
					send_message(MSG_STORY_END, 0, 0, 0, 0);
					end_story();
					printf("story finished\n");
				}
			}
			g_scene_time++;
		}
	}
}

// An attribute like "12.30": seconds and frames; -1 when it is not there
stock get_time(tag, name[] = "time")
{
	new value[16], seconds, frames, i;
	if(0 == get_tag_data(value, tag, name, 16)) return -1;
	seconds = 0;
	for(i = 0; i < strlen(value); i = i + utf8_size(value{i})) {
		if(value{i} == '.') break;
		seconds = seconds * 10 + value{i} - '0';
	}

	frames = 0;
	i++;
	for(; i < strlen(value); i = i + utf8_size(value{i})) {
		frames = frames * 10 + value{i} - '0';
	}

	return seconds * 60 + frames;
}

stock init_story_textures()
{
	new i;
	for(i = 0; i < STORY_TEXTURE_MAX; i++) {
		g_story_textures[i] = -1;
	}
}

stock load_story_texture(tag)
{
	new i;
	for(i = 0; i < STORY_TEXTURE_MAX; i++) {
		if(g_story_textures[i] == -1) break;
	}
	if(i >= STORY_TEXTURE_MAX) {
		printf("Error(ikuneko): Out of story-texure.\n");
		return;
	}

	get_tag_data(g_story_texture_ids[i], tag, "id", 16);
	g_story_textures[i] = load_texture(tag, TEXTURE_LOAD);
	printf("load texture: %s\n", g_story_texture_ids[i]);
}

stock release_story_texture(tag)
{
	new id[16], i;
	get_tag_data(id, tag, "id", 16);
	for(i = 0; i < STORY_TEXTURE_MAX; i++) {
		if(-1 != g_story_textures[i] && 0 == strcmp(g_story_texture_ids[i], id)) break;
	}
	if(i >= STORY_TEXTURE_MAX) {
		printf("Error(ikuneko): Not found story-texure.\n");
		return;
	}
	release_texture(g_story_textures[i]);
	g_story_textures[i] = -1;
	printf("release texture: %s\n", g_story_texture_ids[i]);
}

stock release_story_textures()
{
	new i;
	for(i = 0; i < STORY_TEXTURE_MAX; i++) {
		if(-1 != g_story_textures[i]) {
			release_texture(g_story_textures[i]);
			g_story_textures[i] = -1;
			printf("release texture: %s\n", g_story_texture_ids[i]);
		}
	}
}

// NOTE: bug: upside down, 0 when one of them is ready
stock are_story_textures_ready()
{
	new i;
	for(i = 0; i < STORY_TEXTURE_MAX; i++) {
		if(g_story_textures[i] >= 0) {
			if(is_texture_ready(g_story_textures[i]) == 1) return 0;
		}
	}
	return 1;
}

stock find_story_texture(id[])
{
	new i;
	for(i = 0; i < STORY_TEXTURE_MAX; i++) {
		if(-1 != g_story_textures[i] && 0 == strcmp(g_story_texture_ids[i], id)) return g_story_textures[i];
	}
	return -1;
}

stock init_story_cells()
{
	new i;
	for(i = 0; i < CELL_MAX; i++) {
		g_cells[i] = -1;
	}
}

stock create_story_cell(tag)
{
	new value[16], order, texture, i;
	for(i = 0; i < CELL_MAX; i++) {
		if(g_cells[i] == -1) break;
	}
	if(i >= CELL_MAX) {
		printf("Error(ikuneko): Out of story-texure.\n");
		return;
	}

	get_tag_data(g_cell_ids[i], tag, "id", 16);
	g_cell_x[i] = float(get_tag_data(value, tag, "x", 16) == 1 ? atoi(value) : 0);
	g_cell_y[i] = float(get_tag_data(value, tag, "y", 16) == 1 ? atoi(value) : 0);
	g_cell_w[i] = get_tag_data(value, tag, "width", 16) == 1 ? atoi(value) : 0;
	g_cell_h[i] = get_tag_data(value, tag, "height", 16) == 1 ? atoi(value) : 0;
	order = get_tag_data(value, tag, "sort", 16) == 1 ? atoi(value) : 0;
	g_cell_center_x[i] = get_tag_data(value, tag, "ox", 16) == 1 ? atoi(value) : 0;
	g_cell_center_y[i] = get_tag_data(value, tag, "oy", 16) == 1 ? atoi(value) : 0;
	g_cell_u[i] = get_tag_data(value, tag, "u", 16) == 1 ? atoi(value) : 0;
	g_cell_v[i] = get_tag_data(value, tag, "v", 16) == 1 ? atoi(value) : 0;

	g_cell_mode[i] = MODE_STILL;
	g_cell_angle[i] = 0.0;
	g_move_period[i] = -1;
	g_alpha_period[i] = -1;
	g_size_period[i] = -1;
	g_scale_period[i] = -1;

	get_tag_data(value, tag, "texture", 16);
	texture = find_story_texture(value);
	g_cells[i] = create_object(g_screen, g_cell_w[i], g_cell_h[i], 0xFFFFFFFF, texture, g_cell_u[i], g_cell_v[i],
			g_cell_w[i], g_cell_h[i]);
	set_object_center(g_cells[i], float(g_cell_center_x[i]), float(g_cell_center_y[i]), 0);
	set_object_order(g_cells[i], order, 0);
	move_object(g_cells[i], floatround(g_cell_x[i], 0), floatround(g_cell_y[i], 0), 1);
	show_object(g_cells[i], 1);
	printf("cell set: %s\n", g_cell_ids[i]);
}

stock set_story_cell(tag)
{
	new Float:scale_x, Float:scale_y;
	new value[16], i;
	get_tag_data(value, tag, "id", 16);
	for(i = 0; i < CELL_MAX; i++) {
		if(-1 != g_cells[i] && 0 == strcmp(g_cell_ids[i], value)) break;
	}
	if(i >= CELL_MAX) {
		printf("Error(ikuneko): Not found story-Cell for set.\n");
		return;
	}

	if(get_tag_data(value, tag, "mode", 16) == 1) {
		if(0 == strcmp(value, "nomal")) {
			g_cell_mode[i] = MODE_STILL;
		} else if(0 == strcmp(value, "updown")) {
			g_cell_mode[i] = MODE_UPDOWN;
			g_mode_time[i] = 0;
		} else if(0 == strcmp(value, "rotate")) {
			g_cell_mode[i] = MODE_ROTATE;
			g_mode_time[i] = 0;
		} else if(0 == strcmp(value, "dream")) {
			g_cell_mode[i] = MODE_DREAM;
			g_cell_x[i] = float(random(440) + 100);
			g_cell_y[i] = float(random(228) + 100);
			g_cell_angle[i] = float(random(360));
			g_mode_time[i] = 0;
		} else if(0 == strcmp(value, "flash")) {
			g_cell_mode[i] = MODE_FLASH;
			g_mode_time[i] = 0;
		} else {
			printf("Error(ikuneko): Unknown cell mode '%s'.\n", value);
		}
	}

	// Those that are still going on stay as they are
	if(g_move_period[i] == -1) {
		g_cell_x[i] = get_tag_data(value, tag, "x", 16) == 1 ? float(atoi(value)) : g_cell_x[i];
		g_cell_y[i] = get_tag_data(value, tag, "y", 16) == 1 ? float(atoi(value)) : g_cell_y[i];
		g_move_x[i] = get_tag_data(value, tag, "toX", 16) == 1 ? float(atoi(value)) : g_cell_x[i];
		g_move_y[i] = get_tag_data(value, tag, "toY", 16) == 1 ? float(atoi(value)) : g_cell_y[i];
		if(-1 != (g_move_period[i] = get_time(tag, "movePeriod"))) {
			g_move_time[i] = 0;
			move_object(g_cells[i], floatround(g_cell_x[i], 0), floatround(g_cell_y[i], 0), 0);
		}
	}

	if(g_alpha_period[i] == -1) {
		g_alpha_from[i] = get_tag_data(value, tag, "fadeFrom", 16) == 1 ? atoi(value) : 100;
		g_alpha_to[i] = get_tag_data(value, tag, "fadeTo", 16) == 1 ? atoi(value) : 100;
		if(-1 != (g_alpha_period[i] = get_time(tag, "fadePeriod"))) {
			g_alpha_time[i] = 0;
			set_object_argb(g_cells[i], g_alpha_from[i] / 100.0, 1.0, 1.0, 1.0);
		}
	}

	if(g_size_period[i] == -1) {
		g_size_w[i] = get_tag_data(value, tag, "toTexWidth", 16) == 1 ? atoi(value) : g_cell_w[i];
		g_size_h[i] = get_tag_data(value, tag, "toTexHeight", 16) == 1 ? atoi(value) : g_cell_h[i];
		if(-1 != (g_size_period[i] = get_time(tag, "texPeriod"))) {
			g_size_time[i] = 0;
		}
	}

	if(get_tag_data(value, tag, "scale", 16) == 1) {
		scale_x = atoi(value) / 100.0;
		scale_object(g_cells[i], scale_x, scale_x, 0);
	} else if(g_scale_period[i] == -1) {
		g_scale_x_from[i] = get_tag_data(value, tag, "scaleXFrom", 16) == 1 ? atoi(value) : 100;
		g_scale_x_to[i] = get_tag_data(value, tag, "scaleXTo", 16) == 1 ? atoi(value) : 100;
		g_scale_y_from[i] = get_tag_data(value, tag, "scaleYFrom", 16) == 1 ? atoi(value) : 100;
		g_scale_y_to[i] = get_tag_data(value, tag, "scaleYTo", 16) == 1 ? atoi(value) : 100;
		if(-1 != (g_scale_period[i] = get_time(tag, "scalePeriod"))) {
			g_scale_time[i] = 0;
			scale_x = g_scale_x_from[i] / 100.0;
			scale_y = g_scale_y_from[i] / 100.0;
			scale_object(g_cells[i], scale_x, scale_y, 0);
		}
	}

	g_cell_angle[i] = get_tag_data(value, tag, "rot", 16) == 1 ? float(atoi(value)) : g_cell_angle[i];
	rotate_object(g_cells[i], g_cell_angle[i], 1);
}

stock remove_story_cell(tag)
{
	new id[16], i;
	get_tag_data(id, tag, "id", 16);
	for(i = 0; i < CELL_MAX; i++) {
		if(-1 != g_cells[i] && 0 == strcmp(g_cell_ids[i], id)) break;
	}
	if(i >= CELL_MAX) {
		printf("Error(ikuneko): Not found story-Cell for remove.\n");
		return;
	}
	destroy_object(g_cells[i]);
	g_cells[i] = -1;
	printf("release cell: %s\n", g_cell_ids[i]);
}

stock remove_story_cells()
{
	new i;
	for(i = 0; i < CELL_MAX; i++) {
		if(-1 != g_cells[i]) {
			destroy_object(g_cells[i]);
			g_cells[i] = -1;
			printf("release cell: %s\n", g_cell_ids[i]);
		}
	}
}
