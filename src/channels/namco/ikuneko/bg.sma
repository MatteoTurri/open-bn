// ikuneko/bg.bnx: Small 1.8.4, sc -d0 -t0 -\ -C+ -P+ -;+ KIT=5
// The window behind the pages of Ikuneko: the images, the music and the voices they ask for

#include <bn>
#include "ikuneko.inc"

const BG_W = 640; // part of the image that is seen
const BG_H = 328;

// States of the music and of the voices
const SOUND_NONE = 0;
const SOUND_LOAD = 1;
const SOUND_READY = 2;
const SOUND_WAIT = 3; // the music loads first
const SOUND_RETRIES = 5;
const BGM_PART = 384000; // the music eight times in the sequence, each lower than the last

new g_base[128]; // address of the page
new g_msg;
new g_msg_text[16];
new g_msg_a;
new g_msg_b;
new g_msg_c;
new g_msg_d;
new g_screen;
new g_top_bar;
new g_bottom_bar;
new g_backdrop; // the image is a child of it
new g_blur;
new g_curtain; // over the image, for the fades

// The image
new g_bg_tag;
new g_bg_texture;
new g_bg;
new g_bg_loading;
new g_bg_x; // part that is seen
new g_bg_y;
new g_fade; // opacity of the curtain, percent
new g_fade_color; // FADE_*
new g_fade_from;
new g_fade_to;
new g_fade_period; // frames, or -1
new g_fade_time;
new g_pan_x;
new g_pan_y;
new g_pan_period; // frames, or -1
new g_pan_time;

// The sounds
new g_bgm_bd[32];
new g_bgm_hd[32];
new g_bgm_sq[32];
new g_bgm_volume; // a part of the sequence, 0 is the loudest
new g_bgm_state; // SOUND_*
new g_bgm_play; // as soon as it is loaded
new g_se_state; // SOUND_*
new g_se_bd[32];
new g_se_hd[32];
new g_sound_asked; // a page waits for MSG_SOUND_READY
new g_sound_retries;
new g_loading_label;
new g_held;
new g_pressed;

main()
{
	new tag, file[32], status;
	new Float:x, Float:y;
	init_parts();
	g_screen = Disp2D(0);
	tag = 0;
	find_tag(0, tag, "base");
	get_tag_data(g_base, tag, "href", 128);
	set_texture_path(g_base);
	sprintf(g_bgm_sq, "%ssound/sqVol8div.sqe", g_base);

	// The screen: black, blur, curtain
	g_backdrop = CreatePlane3x3(g_screen);
	SetPos(g_backdrop, 320.0, 223.0, 0.0, 0);
	SetColor(g_backdrop, 0.0, 0.0, 0.0, 1.0);
	SetLocalScale(g_backdrop, 640.0, 448.0, 1.0);
	SetOptionF(g_backdrop, TAG("ZOFS"), 0.0);
	g_blur = CreateDefocus(g_screen);
	SetOptionF(g_blur, TAG("ZOFS"), 9800.0);
	SetOptionI(g_blur, TAG("LEVL"), 0);
	g_curtain = CreatePlane3x3(g_screen);
	SetPos(g_curtain, 320.0, 223.0, 0.0, 0);
	SetColor(g_curtain, 1.0, 1.0, 1.0, 0.0);
	SetLocalScale(g_curtain, 640.0, 329.0, 1.0);
	SetOptionF(g_curtain, TAG("ZOFS"), 9900.0);

	g_bg_tag = 0;
	g_bg_texture = -1;
	g_bg = -1;
	g_bg_loading = 0;
	g_pan_period = -1;
	g_fade_period = -1;
	g_fade_color = FADE_BLACK;
	g_bgm_state = SOUND_NONE;
	g_bgm_play = 0;
	g_se_state = SOUND_NONE;
	g_sound_retries = 0;
	g_sound_asked = 0;

	init_story(g_base);
	init_staff_roll();

	// The bars above and below the image
	g_top_bar = CreatePlane3x3(g_screen);
	SetPos(g_top_bar, 320.0, 30.0, 0.0, 0);
	SetColor(g_top_bar, 0.0, 0.0, 0.0, 0.0);
	SetLocalScale(g_top_bar, 640.0, 60.0, 1.0);
	SetOptionF(g_top_bar, TAG("ZOFS"), 18300.0);
	AnimColor(g_top_bar, 0.106, 0.216, 0.322, 1.0, 1000.0, 0.0, ANIM_FUNC_LINEAR);
	g_bottom_bar = CreatePlane3x3(g_screen);
	SetPos(g_bottom_bar, 320.0, 418.0, 0.0, 0);
	SetColor(g_bottom_bar, 0.0, 0.0, 0.0, 0.0);
	SetLocalScale(g_bottom_bar, 640.0, 60.0, 1.0);
	SetOptionF(g_bottom_bar, TAG("ZOFS"), 18300.0);
	AnimColor(g_bottom_bar, 0.106, 0.216, 0.322, 1.0, 1000.0, 0.0, ANIM_FUNC_LINEAR);

	// "loading"
	create_label(g_loading_label, g_top_bar, "読み込み中", 14, 225, 12, 0xC0FFFFFF, 19, ALIGN_RIGHT, ALIGN_CENTER);
	Hide(g_loading_label);

	send_message(MSG_READY, 0, 0, 0, 0);
	for(;;) {
		PadState(g_held, g_pressed);

		// One message of each kind in a frame
		if(get_message_text(g_msg, g_msg_text, 16) == 1) {
			switch(g_msg) {
				case MSG_BG_SET: {
					set_bg(g_msg_text, 0, 0);
				}

				case MSG_BGM_LOAD: {
					load_bgm(g_msg_text);
				}

				case MSG_SE_LOAD: {
					tag = 0;
					find_tag(0, tag, "se", g_msg_text);
					get_tag_data(file, tag, "bd", 32);
					sprintf(g_se_bd, "%s%s", g_base, file);
					get_tag_data(file, tag, "hd", 32);
					sprintf(g_se_hd, "%s%s", g_base, file);
					if(SOUND_LOAD != g_bgm_state) {
						soundSeLoadStart(g_se_bd, g_se_hd);
						g_se_state = SOUND_LOAD;
						printf("load se: %s\n", g_se_bd);
					} else {
						g_se_state = SOUND_WAIT;
					}
				}

				case MSG_STORY_PLAY: {
					play_story(g_msg_text);
				}
			}
		}

		if(get_message(g_msg, g_msg_a, g_msg_b, g_msg_c, g_msg_d) == 1) {
			switch(g_msg) {
				case MSG_BG_FADE: {
					start_fade(g_msg_a, g_msg_b, g_msg_c, g_msg_d);
				}

				case MSG_BG_RELOAD: {
					reload_bg();
				}

				case MSG_BG_REMOVE: {
					remove_bg();
				}

				case MSG_BGM_PLAY: {
					play_bgm(g_msg_a);
				}

				case MSG_BGM_STOP: {
					soundBgmStop();
				}

				case MSG_SE_PLAY: {
					if(g_se_state == SOUND_READY) {
						soundSePlay(g_msg_a, g_msg_b);
					}
				}

				case MSG_SOUND_WAIT: {
					g_sound_asked = 1;
				}

				case MSG_SOUND_RELOAD: {
					if(SOUND_NONE != g_bgm_state) {
						soundBgmLoadStart(g_bgm_bd, g_bgm_hd, g_bgm_sq);
						g_bgm_play = 1;
						g_bgm_state = SOUND_LOAD;
						printf("reload bgm: %s\n", g_bgm_bd);
						if(SOUND_NONE != g_se_state) {
							g_se_state = SOUND_WAIT;
						}
					} else if(SOUND_NONE != g_se_state) {
						soundSeLoadStart(g_se_bd, g_se_hd);
						g_se_state = SOUND_LOAD;
						printf("reload se: %s\n", g_se_bd);
					}
				}

				case MSG_STORY_STOP: {
					stop_story();
				}

				case MSG_STAFF_PLAY: {
					start_staff_roll();
				}
			}
		}

		// A new image comes in from the curtain
		if(g_bg_loading == 1) {
			if(is_texture_ready(g_bg_texture) == 1) {
				if(-1 != g_bg) {
					destroy_object(g_bg);
				}
				g_bg = create_object(g_backdrop, BG_W, BG_H, 0xFFFFFFFF, g_bg_texture, g_bg_x, g_bg_y, BG_W, BG_H);
				set_object_center(g_bg, 320.0, 164.0, 0);
				move_object(g_bg, 0, 0, 1);
				SetOptionF(get_object_plane(g_bg), TAG("ZOFS"), 0.1);
				show_object(g_bg, 1);
				start_fade(100, 0, 60, -1);
				set_blur(0);
				g_bg_loading = 0;
			}
		}

		// The image moves
		if(-1 != g_pan_period) {
			if(g_bg >= 0) {
				x = g_bg_x + (g_pan_x - g_bg_x) * g_pan_time / float(g_pan_period);
				y = g_bg_y + (g_pan_y - g_bg_y) * g_pan_time / float(g_pan_period);
				set_object_area_f(g_bg, x, y, BG_W, BG_H);
				if(g_pan_time++ >= g_pan_period) {
					g_bg_x = g_pan_x;
					g_bg_y = g_pan_y;
					g_pan_period = -1;
				}
			} else {
				g_pan_period = -1;
			}
		}

		// The curtain
		if(-1 != g_fade_period) {
			g_fade = g_fade_from + g_fade_time * (g_fade_to - g_fade_from) / g_fade_period;
			set_fade(g_fade, g_fade_color);
			if(g_fade_time++ >= g_fade_period) {
				g_fade_period = -1;
			}
		}

		// The music, then the voices that waited for it
		if(g_bgm_state == SOUND_LOAD) {
			if((status = soundBgmLoadSync()) == 1) {
				g_sound_retries = 0;
				g_bgm_state = SOUND_READY;
				if(g_se_state == SOUND_WAIT) {
					soundSeLoadStart(g_se_bd, g_se_hd);
					g_se_state = SOUND_LOAD;
					printf("reload se: %s\n", g_se_bd);
				}
			} else if(status == -1) {
				if(g_sound_retries < SOUND_RETRIES) {
					printf("Error(ikuneko): Can't load bgm file. retry %d.\n", ++g_sound_retries);
					if(g_se_state == SOUND_LOAD) {
						g_se_state = SOUND_WAIT;
					}
					soundBgmLoadStart(g_bgm_bd, g_bgm_hd, g_bgm_sq);
				} else {
					printf("Error(ikuneko): Can't load bgm file. give up!\n");
					g_bgm_state = SOUND_NONE;
					if(g_se_state == SOUND_WAIT) {
						soundSeLoadStart(g_se_bd, g_se_hd);
						g_se_state = SOUND_LOAD;
						printf("reload se: %s\n", g_se_bd);
					}
				}
			}
		}

		if(g_bgm_play == 1 && g_bgm_state == SOUND_READY) {
			soundBgmSeek(g_bgm_volume * BGM_PART);
			soundBgmPlay();
			g_bgm_play = 0;
		}

		if(g_se_state == SOUND_LOAD) {
			if((status = soundSeLoadSync()) == 1) {
				g_sound_retries = 0;
				g_se_state = SOUND_READY;
			} else if(status == -1) {
				if(g_sound_retries < SOUND_RETRIES) {
					printf("Error(ikuneko): Can't load se file. retry %d.\n", ++g_sound_retries);
					soundSeLoadStart(g_se_bd, g_se_hd);
				} else {
					printf("Error(ikuneko): Can't load bgm file. give up!\n");
					g_se_state = SOUND_NONE;
				}
			}
		}

		if(g_sound_asked == 1) {
			if((SOUND_NONE == g_bgm_state || g_bgm_state == SOUND_READY) &&
					(SOUND_NONE == g_se_state || g_se_state == SOUND_READY)) {
				g_sound_asked = 0;
				send_message(MSG_SOUND_READY, 0, 0, 0, 0);
				printf("bgmse done\n");
			}
		}

		update_story();
		if(update_staff_roll() == 1) {
			send_message(MSG_STAFF_END, 0, 0, 0, 0);
		}
		next_frame();
	}
}

set_bg(id[], x, y)
{
	if(-1 != g_bg_texture) {
		release_texture(g_bg_texture);
	}
	g_bg_tag = 0;
	find_tag(0, g_bg_tag, "bg", id);
	if((g_bg_texture = load_texture(g_bg_tag, TEXTURE_LOAD)) == -1) {
		printf("error(ikuneko): Can't load bg texture.");
	}
	printf("bg set: %d\n", g_bg_texture);
	g_bg_x = x;
	g_bg_y = y;
	g_bg_loading = 1;
}

reload_bg()
{
	if(0 != g_bg_tag) {
		if((g_bg_texture = load_texture(g_bg_tag, TEXTURE_LOAD)) == -1) {
			printf("error(ikuneko): Can't load bg texture.");
		}
		g_bg_x = 0;
		g_bg_y = 0;
		g_bg_loading = 1;
	}
}

show_bg(texture, x, y)
{
	if(-1 != g_bg_texture) {
		release_texture(g_bg_texture);
	}
	if(-1 != g_bg) {
		destroy_object(g_bg);
	}

	g_bg_x = x;
	g_bg_y = y;
	g_bg_texture = texture;

	g_bg = create_object(g_backdrop, BG_W, BG_H, 0xFFFFFFFF, texture, x, y, BG_W, BG_H);
	set_object_center(g_bg, 320.0, 164.0, 0);
	move_object(g_bg, 0, 0, 1);
	SetOptionF(get_object_plane(g_bg), TAG("ZOFS"), 0.1);
	show_object(g_bg, 1);
}

remove_bg()
{
	if(-1 != g_bg) {
		show_object(g_bg, 0);
		destroy_object(g_bg);
		g_bg = -1;
	}
	if(-1 != g_bg_texture) {
		release_texture(g_bg_texture);
		g_bg_texture = -1;
	}
}

// The texture stays: it is of the story
detach_bg()
{
	if(-1 != g_bg) {
		show_object(g_bg, 0);
		destroy_object(g_bg);
		g_bg = -1;
	}
	g_bg_texture = -1;
}

pan_bg(x, y, period)
{
	g_pan_x = x;
	g_pan_y = y;
	g_pan_period = period;
	g_pan_time = 0;
}

set_blur(level)
{
	SetOptionI(g_blur, TAG("LEVL"), level);
}

set_fade(fade, color)
{
	switch(color) {
		case FADE_BLACK: {
			SetColor(g_curtain, 0.0, 0.0, 0.0, fade / 100.0);
		}
		case FADE_WHITE: {
			SetColor(g_curtain, 1.0, 1.0, 1.0, fade / 100.0);
		}
		case FADE_RED: {
			SetColor(g_curtain, 0.5, 0.0, 0.0, fade / 100.0);
		}
	}
	g_fade_color = color;
}

start_fade(from, to, period, color)
{
	g_fade_from = from == -1 ? g_fade : from;
	g_fade_to = to;
	g_fade_period = period;
	g_fade_color = color == -1 ? g_fade_color : color;
	g_fade = g_fade_from;
	g_fade_time = 0;
	set_fade(g_fade, g_fade_color);
}

load_bgm(id[])
{
	new file[32], tag;
	tag = 0;
	find_tag(0, tag, "bgm", id);
	get_tag_data(file, tag, "bd", 32);
	sprintf(g_bgm_bd, "%s%s", g_base, file);
	get_tag_data(file, tag, "hd", 32);
	sprintf(g_bgm_hd, "%s%s", g_base, file);

	soundBgmLoadStart(g_bgm_bd, g_bgm_hd, g_bgm_sq);
	g_bgm_state = SOUND_LOAD;
	printf("load bgm: %s\n", g_bgm_bd);
}

// volume: percent
play_bgm(volume)
{
	g_bgm_volume = (100 - volume + 7) * 7 / 100;
	g_bgm_play = 1;
}

#include "ikuneko_story.inc"
#include "ikuneko_staff.inc"
