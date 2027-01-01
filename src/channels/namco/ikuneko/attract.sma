// ikuneko/attract.bnx: Small 1.8.4, sc -d0 -t0 -\ -C+ -P+ -;+ KIT=5
// The first page of Ikuneko: logo, title, and after half a minute the story of the game

#include <bn>
#include "ikuneko.inc"

const STATE_LOGO = 10;
const STATE_LOGO_LOAD = 11;
const STATE_LOGO_SHOW = 12;
const STATE_TITLE = 20;
const STATE_TITLE_LOAD = 21;
const STATE_TITLE_SHOW = 22;
const STATE_STORY = 30;
const STATE_STORY_SHOW = 31;

// Notes of the voices: two characters, and one of them speaks
const NOTE_LOGO_1 = 20;
const NOTE_TITLE_1 = 21;
const NOTE_LOGO_2 = 22;
const NOTE_TITLE_2 = 23;
const NOTE_START = 24; // both
const NOTE_BYE_1 = 25;
const NOTE_BYE_2 = 26;

new g_screen;
new g_state; // STATE_*
new g_texture;
new g_image; // the logo, then the title
new g_labels[4]; // two texts, each before its shadow
new g_sound_ready;
new g_frames; // since the image came
new g_voice; // which of the two speaks
new g_debug; // always 0

main()
{
	new tag, text[128], arg[128], held, pressed, msg;
	if(0 == g_debug) {
		SetSystemParam(SYS_ENABLE_NAVIMENU, 0);
	}
	SetSystemParam(SYS_FGBAR_ALPHA, 1);

	init_parts();
	g_screen = Disp2D(0);
	tag = 0;
	find_tag(0, tag, "base");
	get_tag_data(text, tag, "href", 128);
	set_texture_path(text);

	// The background stays from page to page
	wndGetName(WND_BG, text, 128);
	if(0 != strcmp(text, "ikunekoBG")) {
		xmlLoadStart("bg.xml", "ikunekoBG", _, XMLLOAD_BG);
		for(;;) {
			if(get_message(msg) == 1) {
				if(msg == MSG_READY) break;
			}
			next_frame();
		}
	}

	// To black
	send_message(MSG_BG_FADE, 0, 100, 60, FADE_BLACK);
	g_voice = random(2);
	g_state = STATE_LOGO;
	for(;;) {
		PadState(held, pressed);
		switch(g_state) {
			case STATE_LOGO: {
				SetSystemParam(SYS_PADHELP, 0);
				send_message_text(MSG_BGM_LOAD, "ikuneko");
				send_message_text(MSG_SE_LOAD, "attract");
				send_message(MSG_SOUND_WAIT, 0, 0, 0, 0);
				g_sound_ready = 0;
				tag = 0;
				find_tag(0, tag, "texture", "logo");
				g_texture = load_texture(tag, TEXTURE_LOAD);
				g_state = STATE_LOGO_LOAD;
			}

			case STATE_LOGO_LOAD: {
				if(0 == g_sound_ready) {
					if(get_message(msg) == 1) {
						if(msg == MSG_SOUND_READY) {
							g_sound_ready = 1;
						}
					}
				}

				if(g_sound_ready == 1 && is_texture_ready(g_texture) == 1) {
					g_image = create_object(g_screen, 520, 80, 0x00FFFFFF, g_texture, 0, 0, 520, 80);
					set_object_center(g_image, 260.0, 40.0, 1);
					move_object(g_image, 320, 224, 0);
					set_object_order(g_image, 1, 1);
					show_object(g_image, 1);
					AnimColor(get_object_plane(g_image), 1.0, 1.0, 1.0, 1.0, 1000.0, 0.0, ANIM_FUNC_LINEAR);
					g_frames = 0;
					g_state = STATE_LOGO_SHOW;
				}
			}

			case STATE_LOGO_SHOW: {
				if(++g_frames == 60) { // after a second; the other one speaks this time
					g_voice = (g_voice + 1) % 2;
					switch(g_voice) {
						case 0: {
							send_message(MSG_SE_PLAY, NOTE_LOGO_1, 100, 0, 0);
						}
						case 1: {
							send_message(MSG_SE_PLAY, NOTE_LOGO_2, 100, 0, 0);
						}
					}
				} else if(g_frames == 180) {
					AnimColor(get_object_plane(g_image), 0.0, 0.0, 0.0, 0.0, 1000.0, 0.0, ANIM_FUNC_LINEAR);
				} else if(g_frames == 240) {
					destroy_object(g_image);
					release_texture(g_texture);
					g_state = STATE_TITLE;
				}
			}

			case STATE_TITLE: {
				printf("tex free: %d\n", count_free_textures());
				tag = 0;
				find_tag(0, tag, "texture", "title");
				g_texture = load_texture(tag, TEXTURE_LOAD);
				g_state = STATE_TITLE_LOAD;
			}

			case STATE_TITLE_LOAD: {
				if(is_texture_ready(g_texture) == 1) {
					// The room of a season
					switch(random(4)) {
						case 0: {
							send_message_text(MSG_BG_SET, "roomSpr");
						}
						case 1: {
							send_message_text(MSG_BG_SET, "roomSum");
						}
						case 2: {
							send_message_text(MSG_BG_SET, "roomAut");
						}
						case 3: {
							send_message_text(MSG_BG_SET, "roomWin");
						}
					}
					send_message(MSG_BGM_PLAY, 60, 0, 0, 0);

					g_image = create_object(g_screen, 426, 240, 0x00FFFFFF, g_texture, 0, 0, 426, 240);
					move_object(g_image, 320, 180, 0);
					set_object_order(g_image, 1, 1);
					show_object(g_image, 1);

					// "circle starts, cross ends"
					create_label(g_labels[0], g_screen, "○でスタート　×で終了", 16, 320, 320, 0, 2, ALIGN_CENTER,
							ALIGN_CENTER);
					SetOptionI(g_labels[0], TAG("AP64"), 0);
					SetOptionI(g_labels[0], TAG("KP64"), 0);
					create_label(g_labels[1], g_screen, "○でスタート　×で終了", 8, 322, 321, 0, 1, ALIGN_CENTER, ALIGN_CENTER);
					SetOptionI(g_labels[1], TAG("AP64"), 0);
					SetOptionI(g_labels[1], TAG("KP64"), 0);
					SetLocalScale(g_labels[1], 2.0, 2.0, 1.0);

					// The copyright sign is two bytes of UTF-8
					sprintf(text, "%c%c2003 NAMCO LTD.,All Rights Reserved", 194, 169);
					create_label(g_labels[2], g_screen, text, 14, 600, 360, 0, 2, ALIGN_RIGHT, ALIGN_CENTER);
					SetOptionI(g_labels[2], TAG("AP64"), 0);
					SetOptionI(g_labels[2], TAG("KP64"), 0);
					create_label(g_labels[3], g_screen, text, 7, 602, 361, 0, 1, ALIGN_RIGHT, ALIGN_CENTER);
					SetOptionI(g_labels[3], TAG("AP64"), 0);
					SetOptionI(g_labels[3], TAG("KP64"), 0);
					SetLocalScale(g_labels[3], 2.0, 2.0, 1.0);

					AnimColor(g_labels[0], 1.0, 1.0, 1.0, 1.5, 250.0, 0.0, ANIM_FUNC_LINEAR);
					AnimColor(g_labels[1], 0.0, 0.0, 0.0, 1.0, 250.0, 0.0, ANIM_FUNC_LINEAR);
					AnimColor(g_labels[2], 1.0, 1.0, 1.0, 1.9, 1000.0, 0.0, ANIM_FUNC_LINEAR);
					AnimColor(g_labels[3], 0.0, 0.0, 0.0, 1.9, 1000.0, 0.0, ANIM_FUNC_LINEAR);

					SetSystemParam(SYS_PADHELP, PADHELP_CIRCLE | PADHELP_CROSS);
					g_frames = 0;
					g_state = STATE_TITLE_SHOW;
				}
			}

			case STATE_TITLE_SHOW: {
				if(0 != pressed & PAD_CIRCLE || 0 != pressed & PAD_CROSS) {
					SetSystemParam(SYS_PADHELP, 0);
					destroy_object(g_image);
					release_texture(g_texture);
					Destroy(g_labels[0]);
					Destroy(g_labels[1]);
					Destroy(g_labels[2]);
					Destroy(g_labels[3]);
					break;
				} else {
					if(++g_frames == 60) {
						AnimColor(get_object_plane(g_image), 1.0, 1.0, 1.0, 1.0, 1000.0, 0.0, ANIM_FUNC_LINEAR);
					} else if(g_frames == 120) {
						switch(g_voice) {
							case 0: {
								send_message(MSG_SE_PLAY, NOTE_TITLE_1, 100, 0, 0);
							}
							case 1: {
								send_message(MSG_SE_PLAY, NOTE_TITLE_2, 100, 0, 0);
							}
						}
					} else if(g_frames == 1800) { // half a minute
						AnimColor(get_object_plane(g_image), 0.0, 0.0, 0.0, 0.0, 1000.0, 0.0, ANIM_FUNC_LINEAR);
						send_message(MSG_BG_FADE, 0, 100, 60, FADE_BLACK);
						AnimColor(g_labels[0], 0.0, 0.0, 0.0, 0.0, 1000.0, 0.0, ANIM_FUNC_LINEAR);
						AnimColor(g_labels[1], 0.0, 0.0, 0.0, 0.0, 1000.0, 0.0, ANIM_FUNC_LINEAR);
						AnimColor(g_labels[2], 0.0, 0.0, 0.0, 0.0, 1000.0, 0.0, ANIM_FUNC_LINEAR);
						AnimColor(g_labels[3], 0.0, 0.0, 0.0, 0.0, 1000.0, 0.0, ANIM_FUNC_LINEAR);
					} else if(g_frames == 1860) {
						destroy_object(g_image);
						release_texture(g_texture);
						Destroy(g_labels[0]);
						Destroy(g_labels[1]);
						Destroy(g_labels[2]);
						Destroy(g_labels[3]);
						g_state = STATE_STORY;
					} else if(0 == g_frames % 90) {
						AnimColor(g_labels[0], 1.0, 1.0, 1.0, 1.5, 250.0, 0.0, ANIM_FUNC_LINEAR);
						AnimColor(g_labels[1], 0.0, 0.0, 0.0, 1.9, 250.0, 0.0, ANIM_FUNC_LINEAR);
					} else if(g_frames % 90 == 75) {
						AnimColor(g_labels[0], 1.0, 1.0, 1.0, 0.0, 250.0, 0.0, ANIM_FUNC_LINEAR);
						AnimColor(g_labels[1], 0.0, 0.0, 0.0, 0.0, 250.0, 0.0, ANIM_FUNC_LINEAR);
					}
				}
			}

			case STATE_STORY: {
				create_label(g_labels[0], g_screen, "○でスタート　×で終了", 16, 320, 375, 0, 2, ALIGN_CENTER, ALIGN_CENTER);
				SetOptionI(g_labels[0], TAG("AP64"), 0);
				SetOptionI(g_labels[0], TAG("KP64"), 0);
				create_label(g_labels[1], g_screen, "○でスタート　×で終了", 8, 322, 376, 0, 1, ALIGN_CENTER, ALIGN_CENTER);
				SetOptionI(g_labels[1], TAG("AP64"), 0);
				SetOptionI(g_labels[1], TAG("KP64"), 0);
				SetLocalScale(g_labels[1], 2.0, 2.0, 1.0);

				AnimColor(g_labels[0], 1.0, 1.0, 1.0, 1.5, 250.0, 0.0, ANIM_FUNC_LINEAR);
				AnimColor(g_labels[1], 0.0, 0.0, 0.0, 1.0, 250.0, 0.0, ANIM_FUNC_LINEAR);

				send_message_text(MSG_STORY_PLAY, "attract");
				g_frames = 0;
				g_state = STATE_STORY_SHOW;
			}

			case STATE_STORY_SHOW: {
				if(0 != pressed & PAD_CIRCLE || 0 != pressed & PAD_CROSS) {
					send_message(MSG_STORY_STOP, 0, 0, 0, 0);
					SetSystemParam(SYS_PADHELP, 0);
					Destroy(g_labels[0]);
					Destroy(g_labels[1]);
					for(;;) {
						if(get_message(msg) == 1) {
							if(msg == MSG_STORY_END) break;
						}
						next_frame();
					}
					break;
				} else {
					g_frames++;
					if(0 == g_frames % 90) { // the text blinks
						AnimColor(g_labels[0], 1.0, 1.0, 1.0, 1.5, 250.0, 0.0, ANIM_FUNC_LINEAR);
						AnimColor(g_labels[1], 0.0, 0.0, 0.0, 1.9, 250.0, 0.0, ANIM_FUNC_LINEAR);
					} else if(g_frames % 90 == 75) {
						AnimColor(g_labels[0], 1.0, 1.0, 1.0, 0.0, 250.0, 0.0, ANIM_FUNC_LINEAR);
						AnimColor(g_labels[1], 0.0, 0.0, 0.0, 0.0, 250.0, 0.0, ANIM_FUNC_LINEAR);
					}
					if(get_message(msg) == 1) {
						if(msg == MSG_STORY_END) { // from the beginning
							Destroy(g_labels[0]);
							Destroy(g_labels[1]);
							g_state = STATE_LOGO;
						}
					}
				}
			}
		}
		next_frame();
	}

	// Circle or cross: away from here
	send_message(MSG_BG_FADE, -1, 100, 60, FADE_BLACK);
	soundBgmStop();

	// The staff roll
	if(0 != g_debug && 0 != held & PAD_SQUARE) {
		send_message(MSG_STAFF_PLAY, 0, 0, 0, 0);
		for(;;) {
			if(get_message(msg) == 1) {
				if(msg == MSG_STAFF_END) {
					send_message(MSG_BG_FADE, 100, 0, 60, FADE_BLACK);
					break;
				}
			}
			next_frame();
		}
	}

	// Until the image is gone
	if(g_state == STATE_STORY_SHOW) {
		for(msg = 0; msg < 180; msg++) {
			next_frame();
		}
	} else {
		for(msg = 0; msg < 60; msg++) {
			next_frame();
		}
	}

	send_message_text(MSG_BGM_LOAD, "setsumei");
	send_message_text(MSG_SE_LOAD, "attract");
	send_message(MSG_SOUND_WAIT, 0, 0, 0, 0);
	for(;;) {
		if(get_message(msg) == 1) {
			if(msg == MSG_SOUND_READY) break;
		}
		next_frame();
	}

	if(0 != pressed & PAD_CIRCLE) {
		printf("to portal\n");
		send_message(MSG_SE_PLAY, NOTE_START, 100, 0, 0);
		if(0 != g_debug && 0 != held & PAD_LEFT) { // the player of the developers
			printf("set for boya\n");
			SetCookie("ikuneko_ID=boya");
			SetCookie("ikuneko_PASS=%21-%26%2b%26%27651560337");
		}

		SetCookie("ikuneko_CTRL=200");
		send_message_text(MSG_BG_SET, "garden");
		send_message(MSG_BGM_PLAY, 60, 0, 0, 0);
		xmlLoadStart("portal.php", "main", _, XMLLOAD_MAIN);
	} else {
		printf("back\n");
		switch(g_voice) {
			case 0: {
				send_message(MSG_SE_PLAY, NOTE_BYE_1, 100, 0, 0);
			}
			case 1: {
				send_message(MSG_SE_PLAY, NOTE_BYE_2, 100, 0, 0);
			}
		}

		// Forgets the player
		SetCookie("ikuneko_ID=");
		SetCookie("ikuneko_PASS=");
		SetCookie("ikuneko_MAIL=");
		SetCookie("ikuneko_SAVE=");
		SetCookie("ikuneko_CRC=");
		SetCookie("ikuneko_OLD=");
		SetCookie("ikuneko_CTRL=");

		send_message(MSG_BG_REMOVE, 0, 0, 0, 0);
		tag = 0;
		find_tag(0, tag, "return");
		get_tag_data(text, tag, "href", 128);
		if(0 == get_tag_data(arg, tag, "arg", 128)) {
			sprintf(arg, "");
		}
		xmlLoadStart(text, "main", arg, XMLLOAD_MAIN);
	}

	for(;;) {
		if(XML_BUSY != (msg = xmlLoadSync())) break;
		next_frame();
	}

	if(XML_DONE != msg) {
		load_top_menu();
	}
	for(;;) {
		next_frame();
	}
}
