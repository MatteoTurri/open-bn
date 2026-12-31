// The commands to the window behind the pages, which bg or bgnew run

#if defined _bg_included
	#endinput
#endif
#define _bg_included

// States of the command
const BG_SEND = 1;
const BG_WAIT = 2;
const BG_DONE = 3;

stock g_bg_scene; // the window
stock g_bg_state;
stock g_bg_wait; // frames before it goes again
stock g_bg_command;
stock g_bg_param;
stock g_bg_name[] = "CAPCOM:BG";
stock g_bg_link[] = "bg"; // LINK element with its page

// The command goes again until the window answers
/* @line 31 */
stock send_bg_command(command, param)
{
	g_bg_state = BG_SEND;
	g_bg_command = command;
	g_bg_param = param;
	update_bg_command(); // sent at once

	return;
}

// Once per frame
/* @line 46 */
stock update_bg_command()
{
	new scene;

	scene = wndGetScene(WND_BG);
	if(0 == scene) { return; } // no window yet

	switch(g_bg_state) {
		case BG_SEND:
		{
			g_bg_scene = scene;
			SendMessage(g_bg_scene, Self(), TAG("CAPM"), g_bg_command, g_bg_param, 0);
			g_bg_wait = 10; // frames
			g_bg_state = BG_WAIT;
		}
		case BG_WAIT:
		{
			if(0 >= g_bg_wait--) { g_bg_state = BG_SEND; } // no answer: again
		}
		case BG_DONE:
		{
			if(g_bg_scene != scene) { g_bg_state = BG_SEND; } // a new window: it does not know

		}
	}
	return;
}

/* @line 79 */
stock read_bg_replies()
{
	new msg, command, reply, unused;
	while(RecvMessage(msg, command, reply, unused))
	{
		// Not expected
		if(BG_WAIT != g_bg_state || TAG("CAPB") != msg) { continue; }
		// The answer to the last one
		if(g_bg_command == command && TAG("RECV") == reply) {
			g_bg_state = BG_DONE;
		}
	}

	return;
}

// Loads the window, unless it is the one there already
/* @line 99 */
stock load_bg()
{
	new text[64]; // name, then URL
	new name[64];

	if(0 == get_tag_attr("LINK", g_bg_link, "name", name, 64)) {
		copy_string(name, g_bg_name, 64);
	}


	// Is it there already?
	if(wndGetName(WND_BG, text, 64))
	{
		if(0 == strcmp(text, name)) { return; }

	}

	if(0 == get_tag_attr("LINK", g_bg_link, "href", text, 64)) { return; }



	xmlLoadStart(text, name, _, XMLLOAD_BG);


	wait_xml_load();

	return;
}
