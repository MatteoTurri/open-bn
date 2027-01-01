// The messages of the other window, in a ring

#if defined _ikuneko_message_included
	#endinput
#endif
#define _ikuneko_message_included

const MESSAGE_MAX = 16;

// From bn
const MSG_NAVIMENU_OPENED = -100;
const MSG_MAIN_CREATED = -200;
const MSG_BG_CREATED = -201;
const MSG_MAIN_FADEOUT = -300;
const MSG_BG_FADEOUT = -301;

// To the script of the background; its answers are the ones that say so
const MSG_READY = 1;             // answer: the background is there
const MSG_BG_SET = 0x101;        // text: the id of a bg
const MSG_BG_RELOAD = 0x102;     // never sent
const MSG_BG_FADE = 0x103;       // from, to, frames, FADE_*; from or color -1: as it is
const MSG_BG_REMOVE = 0x104;
const MSG_BGM_LOAD = 0x201;      // text: the id of a bgm
const MSG_BGM_PLAY = 0x202;      // volume
const MSG_BGM_STOP = 0x203;      // never sent
const MSG_SE_LOAD = 0x211;       // text: the id of a se
const MSG_SE_PLAY = 0x212;       // note, volume
const MSG_SOUND_WAIT = 0x221;    // asks for the next one
const MSG_SOUND_READY = 0x222;   // answer: all is loaded
const MSG_SOUND_RELOAD = 0x223;  // never sent
const MSG_STORY_PLAY = 0x301;    // text: the id of a story
const MSG_STORY_STOP = 0x302;
const MSG_STORY_END = 0x303;     // answer: finished or stopped
const MSG_STAFF_PLAY = 0x5000;
const MSG_STAFF_END = 0x5001;    // answer

// Colors of the curtain over the image
const FADE_BLACK = 0;
const FADE_WHITE = 1;
const FADE_RED = 2;

new g_messages[MESSAGE_MAX];
new g_message_args[MESSAGE_MAX][4];
new g_message_in; // where the next one goes
new g_message_out; // the next one to read

stock init_messages()
{
	g_message_in = 0;
	g_message_out = 0;
}

// Takes what has come in this frame
stock update_messages()
{
	new msg, a, b, c, d, next;
	while(RecvMessage(msg, a, b, c, d) == 1) {
		if(msg < 0) {
			switch(msg) {
				case MSG_NAVIMENU_OPENED: {
					printf("Message: Pop Navi Menu\n");
				}
				case MSG_MAIN_CREATED: {
					printf("Message: New Window Main\n");
				}
				case MSG_BG_CREATED: {
					printf("Message: New Window BG\n");
				}
				case MSG_MAIN_FADEOUT: {
					printf("Message: Destroy Window Maii\n");
				}
				case MSG_BG_FADEOUT: {
					printf("Message: Destroy Window BG\n");
				}
				default: {
					printf("Message: Unknown system message (%d)\n", msg);
				}
			}
		} else {
			next = (g_message_in + 1) % MESSAGE_MAX;

			// Full: the oldest goes away
			if(next == g_message_out) {
				printf("warning(message): Out of ring buffer (id: %d).\n", g_messages[g_message_out]);
				g_message_out = (g_message_out + 1) % MESSAGE_MAX;
			}
			g_messages[g_message_in] = msg;
			g_message_args[g_message_in][0] = a;
			g_message_args[g_message_in][1] = b;
			g_message_args[g_message_in][2] = c;
			g_message_args[g_message_in][3] = d;
			g_message_in = next;
		}
	}
}

stock get_message(&msg, &a=0, &b=0, &c=0, &d=0)
{
	if(g_message_out == g_message_in) return 0;
	msg = g_messages[g_message_out];
	a = g_message_args[g_message_out][0];
	b = g_message_args[g_message_out][1];
	c = g_message_args[g_message_out][2];
	d = g_message_args[g_message_out][3];
	g_message_out = (g_message_out + 1) % MESSAGE_MAX;
	return 1;
}

// To the background from the page, to the page from the background
stock send_message(msg, a, b, c, d)
{
	new name[64], main_name[64];
	wndGetName(WND_SELF, name, 64);
	wndGetName(WND_MAIN, main_name, 64);
	if(0 != strcmp(name, main_name)) {
		SendMessage(wndGetScene(WND_MAIN), msg, a, b, c, d);
	} else {
		SendMessage(wndGetScene(WND_BG), msg, a, b, c, d);
	}
}

stock send_message_text(msg, text[])
{
	new name[64], main_name[64];
	wndGetName(WND_SELF, name, 64);
	wndGetName(WND_MAIN, main_name, 64);
	if(0 != strcmp(name, main_name)) {
		SendMessageStr(wndGetScene(WND_MAIN), msg, text);
	} else {
		SendMessageStr(wndGetScene(WND_BG), msg, text);
	}
}

stock get_message_text(&msg, text[], maxlen)
{
	return RecvMessageStr(msg, text, maxlen);
}
