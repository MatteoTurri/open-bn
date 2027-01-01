// The place of the user on the server, as only some users at a time download a movie

#if defined _venus_server_included
	#endinput
#endif
#define _venus_server_included

// The page in the background keeps a place on the server for who downloads a movie
const SERVER_ASK = 100; // message, answer: 1 a place, 0 none, below 0 an error
const SERVER_SET = 101; // message: another status, one of these

const STATUS_ASK = 0;
const STATUS_ENTER = 1;
const STATUS_START = 2; // the download
const STATUS_CANCEL = 3;
const STATUS_END = 4; // of the download
const STATUS_LEAVE = 5;

const MSG_BG_CREATED = -201; // from bn: a new background window

new g_bg_name[] = "NAMCO_BG"; // of the window

// The page of a LINK element; with status -1 only when the window is not there
/* @line 15 */
stock load_background(id[], status)
{
	SetSystemParam(SYS_FGBAR_ALPHA, 100);

	if(status == -1)
	{
		new name[8];
		if(wndGetName(WND_BG, name, 8) && 0 == strcmp(name, g_bg_name)) {
			return;
		}
	}

	new url[128];
	get_tag_attr("LINK", id, "href", url, 128);

	new arg[6];
	sprintf(arg, "server_status=%d", status);
	xmlLoadStart(url, g_bg_name, arg, XMLLOAD_BG);

	wait_xml_load();
}

// 0 after ten seconds
/* @line 50 */
stock wait_background()
{
	new start = tickcount();
	new time;
	while(0 == wndGetScene(WND_BG)) {
		time = tickcount() - start;
		if(time > 10000) {
			return 0;
		}
		sleep;
	}
	return 1;
}

// 1 when the server lets this user in, else a message says why
/* @line 65 */
stock ask_server(parent, focus)
{
	if(0 == wait_background()) { return 0; }



	SendMessage(wndGetScene(WND_BG), SERVER_ASK, 0, 0, 0, 0);

	new start = tickcount();
	new msg, a, b, c;
	for(;;) {
		while(0 != RecvMessage(msg, a, b, c)) {


			// Another page there: ask again
			if(msg == MSG_BG_CREATED) {
				if(0 != wndGetScene(WND_MAIN))
				{


					SendMessage(wndGetScene(WND_BG), SERVER_ASK, 0, 0, 0, 0);
					start = tickcount();
				}
			}
			if(msg == SERVER_ASK) {
				if(a < 0) { // no answer from the server
					show_server_message(parent, focus, "現在サーバーが混雑しております。\n申し訳ありませんが、しばらくたってからアクセスしてください。", "戻る",
							450.0, 192.0, 0.45, 0, 0);

					return 0;
				}
				if(0 == a) { // too many users
					show_server_message(parent, focus, "現在、サーバーが混雑しております。\n申し訳ありませんが、しばらくたってからアクセスしてください。", "戻る",
							450.0, 192.0, 0.45, 0, 0);

					return 0;
				}
				if(a == 1) {
					return 1;
				}
			}
		}



		if(tickcount() - start > 30000) {
			show_server_message(parent, focus, "サーバーにアクセスできませんでした。", "戻る", 450.0, 192.0, 0.45, 0, 0);


			return 0;
		}
		sleep;
	}
	return 0;
}

// Asks for a place, before the question
/* @line 122 */
stock enter_server(parent, focus)
{
	if(0 == wait_background()) { return 0; }
	SendMessage(wndGetScene(WND_BG), SERVER_SET, STATUS_ASK, 0, 0, 0);
	if(0 == ask_server(parent, focus)) { return 0; }


	if(0 == wait_background()) { return 0; }
	SendMessage(wndGetScene(WND_BG), SERVER_SET, STATUS_ENTER, 0, 0, 0);


	if(0 == ask_server(parent, focus)) { return 0; }

	new arg[6];
	sprintf(arg, "server_status=%d", STATUS_ENTER);
	SetCookie(arg);
	return 1;
}

// The download starts, after the question
/* @line 142 */
stock start_download(parent, focus)
{
	new text[8];

	if(GetCookie("server_status", text, 8) == 1) {
		new status = atoi(text);

		if(STATUS_ENTER != status) {
			if(0 == wait_background()) { return 0; }
			switch(status) { // the last time it did not end well

				case STATUS_START: {
					SendMessage(wndGetScene(WND_BG), SERVER_SET, STATUS_CANCEL, 0, 0, 0);
					if(0 == wait_background()) { return 0; }
					SendMessage(wndGetScene(WND_BG), SERVER_SET, STATUS_LEAVE, 0, 0, 0); }


				case STATUS_CANCEL: { SendMessage(wndGetScene(WND_BG), SERVER_SET, STATUS_LEAVE, 0, 0, 0); }

				case STATUS_END: { SendMessage(wndGetScene(WND_BG), SERVER_SET, STATUS_LEAVE, 0, 0, 0); }
			}

			if(0 == enter_server(parent, focus)) { return 0; }

		}
	}
	if(0 == wait_background()) { return 0; }
	SendMessage(wndGetScene(WND_BG), SERVER_SET, STATUS_START, 0, 0, 0);


	if(0 == ask_server(parent, focus)) { return 0; }

	sprintf(text, "server_status=%d", STATUS_START);
	SetCookie(text);

	return 1;
}

// The page of the download goes away; only the window behind calls it, and gets its own messages
/* @line 208 */
stock end_download(parent, focus)
{
	new text[8];

	if(GetCookie("server_status", text, 8) == 1) {
		new status = atoi(text);



		if(STATUS_START != status) {
			return 1;
		}
	}




	if(0 == wait_background()) { return 0; }



	SendMessage(wndGetScene(WND_BG), SERVER_SET, STATUS_END, 0, 0, 0);




	if(0 == ask_server(parent, focus)) { return 0; }

	sprintf(text, "server_status=%d", STATUS_END); // never reached
	SetCookie(text);

	leave_server(0, 0);
	return 1;
}

/* @line 244 */
stock leave_server(parent, focus)
{
	new text[8];

	if(GetCookie("server_status", text, 8) == 1) {
		new status = atoi(text);

		switch(status) {

			case STATUS_LEAVE: { return 1; }

			case STATUS_START: {
				if(0 == wait_background()) { return 0; }
				SendMessage(wndGetScene(WND_BG), SERVER_SET, STATUS_CANCEL, 0, 0, 0);
			}
		}
	}

	if(0 == wait_background()) { return 0; }
	SendMessage(wndGetScene(WND_BG), SERVER_SET, STATUS_LEAVE, 0, 0, 0);


	if(0 == ask_server(parent, focus)) { return 0; }

	sprintf(text, "server_status=%d", STATUS_LEAVE);
	SetCookie(text);

	return 1;
}

// A window with one button
/* @line 277 */
stock show_server_message(parent, focus, text[], button[], Float:w, Float:h, Float:r, g, b)
{
	if(0 == parent || 0 == focus) { return; }

	new arg[256];
	sprintf(arg, "msg=%s;yes=%s", text, button);

	new box = CreateNull(Disp2D(parent));
	SetPos(box, 320.0, 224.0, 0.0, 0);
	AttachScript(box, _, "confirm_yesno", arg);
	SetPubVar(box, "manager", parent);
	SetPubVar(box, "focus", focus);

	SetPubVar(box, "width", w);
	SetPubVar(box, "height", h);
	SetPubVar(box, "red", r);
	SetPubVar(box, "green", g);
	SetPubVar(box, "blue", b);
	SetPubVar(box, "help_okcancel", 0);

	while(SCRIPT_FINISHED != ScriptState(box)) { sleep; }
	Destroy(box);
}
