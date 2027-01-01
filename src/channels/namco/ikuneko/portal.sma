// ikuneko/portal.bnx: Small 1.8.4, sc -d0 -t0 -\ -C+ -P+ -;+ KIT=5
// The pages of the players of Ikuneko: windows, lists, texts, and fields kept in cookies

#include <bn>

// Fields for the keyboard: the attribute "skb"
const FIELD_ID = 0;
const FIELD_PASSWORD = 1;
const FIELD_MAIL = 2;
const FIELD_PASSWORD_AGAIN = 3;
const FIELD_MAIL_AGAIN = 4;
const FIELD_OLD_PASSWORD = 5;

// Attribute "fnc": what to do or to check before following a link
const FN_CLEAR = 0;
const FN_SAVE_PASSWORD = 1;    // it becomes the old one
const FN_RESTORE_PASSWORD = 2;
const FN_ID = 10;              // is it there?
const FN_PASSWORD = 11;
const FN_MAIL = 12;
const FN_AGAIN = 13;
const FN_OLD_PASSWORD = 14;
const FN_ID_PASSWORD = 20;     // are both there?
const FN_PASSWORD_MAIL = 21;
const FN_ID_MAIL = 22;
const FN_MAIL_TWICE = 23;      // and is it the same as the second one?
const FN_PASSWORD_TWICE = 24;
const FN_NEW_PASSWORD = 25;

// Answers, like those of the server: links have attributes for each ("href601")
const ANSWER_OK = 200;
const ANSWER_MISSING = 601;
const ANSWER_DIFFERENT = 602;
const ANSWER_UNKNOWN = 999;

const LABEL_MAX = 64;
const IMAGE_RETRIES = 5;

// Characters that hide what is written
const CIPHER_PADDING = 5;
const PASSWORD_MIN = 10;   // shorter ones are padded to this
const PASSWORD_MARKS = 10; // the padding is of the first ones of g_cipher

new g_text[256];
new g_again[64]; // address or password, the second time
new g_old_password[16]; // scrambled

// The texture of the frames
new g_frame_texture;
new g_frame_w;
new g_frame_h;
new Float:g_frame_margins[4] = {0.5, 0.5, 0.5, 0.5}; // left, right, top, bottom

// The text that scrolls; its lines are in the list of the script
new g_doc_rows = 8; // lines that are seen
new Float:g_doc_y = 224.0;
new g_doc_last; // number of the last line
new Float:g_doc_alpha = 1.0;
new g_up_arrow; // the light of the arrow, a child of it
new g_down_arrow;
new Float:g_arrow_alpha;
new Float:g_light_alpha;

// The list of links
new g_list_last;
new g_list_step_x; // lines for left and right
new g_list_step_y = 1;
new g_list_labels[LABEL_MAX];
new g_list_count;
new g_list_focus; // the same text over the line, larger and blurred
new Float:g_focus_alpha;

// The value after a name like "win=", up to a semicolon
get_argument(value[], name[], args[], maxlen)
{
	new pos = find_substring(args, name, 0);
	if(pos == -1) return 0;
	pos = pos + strlen(name);
	new end = find_substring(args, ";", pos);
	if(end == -1) {
		end = strlen(args);
	}
	copy_substring(value, 0, args, pos, end - pos, maxlen);
	return 1;
}

call_function(function)
{
	switch(function) {
		case FN_CLEAR: {
			copy_string(g_again, "", 64);
			return ANSWER_OK;
		}

		case FN_SAVE_PASSWORD: {
			new password[16];
			GetCookie("ikuneko_PASS", password, 16);
			unscramble_password(password, 16);
			copy_string(g_old_password, password, 16);
			scramble_password(g_old_password, 16);
			sprintf(password, "ikuneko_OLD=%s", g_old_password);
			SetCookie(password);
			printf(">>>>%s<<<<\n", password);
			copy_string(g_again, "", 64);
			copy_string(password, "ikuneko_PASS=", 16);
			SetCookie(password);
			return ANSWER_OK;
		}

		case FN_RESTORE_PASSWORD: {
			new cookie[16];
			sprintf(cookie, "ikuneko_PASS=%s", g_old_password);
			SetCookie(cookie);
			printf(">>>>%s<<<<\n", cookie);
			return ANSWER_OK;
		}

		case FN_ID: {
			new id[8];
			if(!GetCookie("ikuneko_ID", id, 8) || strlen(id) < 4) return ANSWER_MISSING;
			return ANSWER_OK;
		}

		case FN_PASSWORD: {
			new password[16];
			if(!GetCookie("ikuneko_PASS", password, 16)) return ANSWER_MISSING;
			unscramble_password(password, 16);
			if(strlen(password) < 4) return ANSWER_MISSING;
			return ANSWER_OK;
		}

		case FN_MAIL: {
			new mail[64];
			if(!GetCookie("ikuneko_MAIL", mail, 64)) return ANSWER_MISSING;
			unscramble(mail, 64);
			if(strlen(mail) < 4) return ANSWER_MISSING;
			return ANSWER_OK;
		}

		case FN_AGAIN: {
			if(strlen(g_again) < 4) return ANSWER_MISSING;
			return ANSWER_OK;
		}

		case FN_OLD_PASSWORD: {
			new old[16];
			if(!GetCookie("ikuneko_OLD", old, 16)) return ANSWER_MISSING;
			unscramble_password(old, 16);
			if(strlen(old) < 4) return ANSWER_MISSING;
			return ANSWER_OK;
		}

		case FN_ID_PASSWORD: {
			if(call_function(FN_ID) == ANSWER_MISSING || call_function(FN_PASSWORD) == ANSWER_MISSING) {
				return ANSWER_MISSING;
			}
			return ANSWER_OK;
		}

		case FN_PASSWORD_MAIL: {
			if(call_function(FN_PASSWORD) == ANSWER_MISSING || call_function(FN_MAIL) == ANSWER_MISSING) {
				return ANSWER_MISSING;
			}
			return ANSWER_OK;
		}

		case FN_ID_MAIL: {
			if(call_function(FN_ID) == ANSWER_MISSING || call_function(FN_MAIL) == ANSWER_MISSING) {
				return ANSWER_MISSING;
			}
			return ANSWER_OK;
		}

		case FN_MAIL_TWICE: {
			if(call_function(FN_ID) == ANSWER_MISSING || call_function(FN_MAIL) == ANSWER_MISSING ||
					call_function(FN_AGAIN) == ANSWER_MISSING) {
				return ANSWER_MISSING;
			}
			new mail[64];
			GetCookie("ikuneko_MAIL", mail, 64);
			unscramble(mail, 64);
			if(0 == strcmp(g_again, mail)) return ANSWER_OK;
			return ANSWER_DIFFERENT;
		}

		case FN_PASSWORD_TWICE: {
			if(call_function(FN_PASSWORD) == ANSWER_MISSING || call_function(FN_AGAIN) == ANSWER_MISSING) {
				return ANSWER_MISSING;
			}
			new password[16];
			GetCookie("ikuneko_PASS", password, 16);
			unscramble_password(password, 16);
			if(0 == strcmp(g_again, password)) return ANSWER_OK;
			return ANSWER_DIFFERENT;
		}

		case FN_NEW_PASSWORD: {
			if(call_function(FN_ID) == ANSWER_MISSING || call_function(FN_OLD_PASSWORD) == ANSWER_MISSING ||
					call_function(FN_PASSWORD) == ANSWER_MISSING || call_function(FN_AGAIN) == ANSWER_MISSING) {
				return ANSWER_MISSING;
			}
			new password[16];
			GetCookie("ikuneko_PASS", password, 16);
			unscramble_password(password, 16);
			if(0 == strcmp(g_again, password)) return ANSWER_OK;
			return ANSWER_DIFFERENT;
		}
	}
	return ANSWER_UNKNOWN;
}

main()
{
	SetSystemParam(SYS_ENABLE_NAVIMENU, 0);
	SetSystemParam(SYS_FGBAR_ALPHA, 1);

	// The cookies, written again until all of them are there
	{
		new mail[64], password[16], old[16], id[8], control[8];
		GetCookie("ikuneko_ID", id, 8);
		GetCookie("ikuneko_PASS", password, 16);
		GetCookie("ikuneko_MAIL", mail, 64);
		GetCookie("ikuneko_OLD", old, 16);
		GetCookie("ikuneko_CTRL", control, 8);
		do {
			sprintf(g_text, "ikuneko_ID=%s", id);
			SetCookie(g_text);
			sprintf(g_text, "ikuneko_PASS=%s", password);
			SetCookie(g_text);
			sprintf(g_text, "ikuneko_MAIL=%s", mail);
			SetCookie(g_text);
			sprintf(g_text, "ikuneko_OLD=%s", old);
			SetCookie(g_text);
			sprintf(g_text, "ikuneko_CTRL=%s", control);
			SetCookie(g_text);
		} while(!GetCookie("ikuneko_ID", g_text, 256) || !GetCookie("ikuneko_PASS", g_text, 256) ||
				!GetCookie("ikuneko_MAIL", g_text, 256) || !GetCookie("ikuneko_OLD", g_text, 256) ||
				!GetCookie("ikuneko_CTRL", g_text, 256));
	}
	SetCookie("ikuneko_CTRL=200");

	// The background, if it is not there yet
	if(wndGetScene(WND_SELF) == wndGetScene(WND_MAIN)) {
		new load = domFindTag(domRoot(), "LOAD", "BG", 0);
		if(load) {
			new window[8];
			domGetData(load, "name", window, 8);
			if(!wndGetName(WND_BG, g_text, 256) || 0 != strcmp(g_text, window)) {
				domGetData(load, "href", g_text, 256);
				xmlMakeFullPath(g_text, 256);
				xmlLoadStart(g_text, window, "", XMLLOAD_BG);
				wait_xml_load();
			}
		}
	}

	new root = CreateNull(Disp2D(0));
	SetPos(root, 0.0, 0.0, 0.0, 0);
	SetScale(root, 1.0, 1.0, 1.0);
	new camera = Camera(0);
	SetPos(camera, 0.0, 0.0, 500.0, 0);
	LookAt(camera, Scene(0), 0.0, 0.0, 0.0, 0, 0.0, 0.0, 0.0);
	SetSystemParam(SYS_PADHELP, 0);

	// The texture of the frames, with the place where it is cut
	{
		new img = domFindTag(domRoot(), "IMG", "frame", 0);
		if(img && domGetData(img, "src", g_text, 256)) {
			imgDecStart(g_text, 0, 0, -1, 0, 0);
			if(wait_image_decode() == IMG_DONE) {
				g_frame_texture = imgTexID();
				g_frame_w = imgTexOrgWidth();
				g_frame_h = imgTexOrgHeight();
			} else {
				printf(">>>>>frameTEX load ERROR!<<<<<\n");
			}
			if(g_frame_texture) {
				imgKeepTex(g_frame_texture);
			}
			if(domGetData(img, "DX", g_text, 256)) {
				g_frame_margins[0] = atof(g_text);
				g_frame_margins[1] = 1.0 - g_frame_margins[0];
			}
			if(domGetData(img, "DY", g_text, 256)) {
				g_frame_margins[2] = atof(g_text);
				g_frame_margins[3] = 1.0 - g_frame_margins[2];
			}
		}
	}

	new common = CreateNull(root);
	create_window(common, "MG");

	// What the server answered: arguments can have a value for it ("win601")
	new status[16] = {0};
	new tag = domFirstChild(domRoot(), "database");
	if(tag) {
		tag = domFindTag(tag, "TEXT", "sv_status", 0);
		if(tag) {
			domGetData(tag, "status", status, 16);
		}
	}
	printf(">>sv_status=%s<<\n", status);

	// The page comes in from the right, with dir=-1 from the left
	new page = CreateNull(root);
	new name[32];
	new Float:dir = 1.0;
	copy_string(name, "dir", 32);
	if(GetArg(name, g_text, 256)) {
		dir = float(atoi(g_text));
	}
	SetPos(page, 640.0 * dir, 0.0, 0.0, 0);

	// The window, the line of its list, its text
	new win[8];
	copy_string(win, "00", 8);
	copy_string(name, "win", 32);
	if(GetArg(name, g_text, 256)) {
		copy_string(win, g_text, 8);
	}
	append_string(name, status, 32);
	if(GetArg(name, g_text, 256)) {
		copy_string(win, g_text, 8);
	}
	create_window(page, win);

	new line;
	new old_line = -1;
	copy_string(name, "line", 32);
	if(GetArg(name, g_text, 256)) {
		line = atoi(g_text);
	}
	append_string(name, status, 32);
	if(GetArg(name, g_text, 256)) {
		line = atoi(g_text);
	}
	if(!create_list(page, win)) {
		line = -1;
	}

	new row;
	new old_row = -1;
	new doc = create_document(page, win);
	if(!doc) {
		row = -1;
	}

	AnimMoveLine(page, 0.0, 0.0, 0.0, 400.0, 0.0, ANIM_FUNC_ANGULER);

	new padhelp;
	if(-1 != line) {
		padhelp = padhelp | PADHELP_CIRCLE;
	}
	if(domFindTag(domRoot(), "BACK", win, 0)) {
		padhelp = padhelp | PADHELP_CROSS;
	}
	if(domFindTag(domRoot(), "L1", win, 0)) {
		padhelp = padhelp | PADHELP_L1;
	}
	if(domFindTag(domRoot(), "R1", win, 0)) {
		padhelp = padhelp | PADHELP_R1;
	}
	SetSystemParam(SYS_PADHELP, padhelp);

	wait_ms(200);
	for(;;) {
		new pad;
		PadState(_, pad);

		// The link of a button
		new link;
		link = 0;
		if(pad & PAD_CROSS) {
			link = domFindTag(domRoot(), "BACK", win, 0);
			if(link) {
				sndSePlay(SE_CANCEL);
				dir = -1.0;
			}
		}
		if(pad & PAD_L1) {
			link = domFindTag(domRoot(), "L1", win, 0);
			if(link) {
				sndSePlay(SE_DECIDE);
				dir = -1.0;
			}
		}
		if(pad & PAD_R1) {
			link = domFindTag(domRoot(), "R1", win, 0);
			if(link) {
				sndSePlay(SE_DECIDE);
				dir = 1.0;
			}
		}
		if(line == -1) { // no list
			pad = 0;
		}

		// The link of the line, after a flash
		if(pad & PAD_CIRCLE) {
			sndSePlay(SE_DECIDE);
			{
				new Float:r, Float:g, Float:b;
				GetColor(g_list_focus, r, g, b);
				AnimColor(g_list_focus, r, g, b, g_focus_alpha, 100.0, 0.0, ANIM_FUNC_LINEAR);
				AnimScale(g_list_focus, 1.0, 1.375, 1.0, 100.0, 0.0, ANIM_FUNC_FASTER);
				wait_ms(100);
				AnimColor(g_list_focus, r, g, b, 0.75 * g_focus_alpha, 200.0, 0.0, ANIM_FUNC_LINEAR);
				AnimScale(g_list_focus, 1.0, 1.0, 1.0, 200.0, 0.0, ANIM_FUNC_SLOWER);
			}
			link = domFindTag(domRoot(), "LIST", win, 0);
			new number[8];
			sprintf(number, "%d", line);
			link = domFindTag(link, "LINE", number, 0);
			dir = 1.0;
		}

		// Follows the link
		if(link) {
			padhelp = GetSystemParam(SYS_PADHELP);
			SetSystemParam(SYS_PADHELP, 0);
			if(domGetData(link, "skb", g_text, 256)) {
				edit_field(atoi(g_text));
			}

			// The answer chooses among its addresses and arguments
			new answer[8];
			copy_string(answer, "", 8);
			if(domGetData(link, "fnc", g_text, 256)) {
				sprintf(answer, "%d", call_function(atoi(g_text)));
			}
			copy_string(g_text, "", 256);
			new attr[8];
			copy_string(attr, "href", 8);
			domGetData(link, attr, g_text, 256);
			append_string(attr, answer, 8);
			domGetData(link, attr, g_text, 256);

			if(strlen(g_text)) {
				if(0 == strcmp(g_text, "0")) { // another window of this page
					if(domGetData(link, "dir", g_text, 256)) {
						dir = float(atoi(g_text));
					}
					AnimMoveLine(page, -640.0 * dir, 0.0, 0.0, 400.0, 0.0, ANIM_FUNC_ANGULER);
					TimerDie(page, 24);

					page = CreateNull(root);
					SetPos(page, 640.0 * dir, 0.0, 0.0, 0);
					copy_string(name, "", 32);
					domGetData(link, "arg", name, 32);

					if(get_argument(g_text, "win=", name, 256)) {
						copy_string(win, g_text, 8);
					}
					sprintf(attr, "win%s=", answer);
					if(get_argument(g_text, attr, name, 256)) {
						copy_string(win, g_text, 8);
					}

					create_window(page, win);

					line = 0;
					old_line = -1;
					if(get_argument(g_text, "line=", name, 256)) {
						line = atoi(g_text);
					}
					sprintf(attr, "line%s=", answer);
					if(get_argument(g_text, attr, name, 256)) {
						line = atoi(g_text);
					}

					if(!create_list(page, win)) {
						line = -1;
					}
					row = 0;
					old_row = -1;
					doc = create_document(page, win);
					if(!doc) {
						row = -1;
					}

					AnimMoveLine(page, 0.0, 0.0, 0.0, 400.0, 0.0, ANIM_FUNC_ANGULER);
					padhelp = 0;
					if(-1 != line) {
						padhelp = padhelp | PADHELP_CIRCLE;
					}
					if(domFindTag(domRoot(), "BACK", win, 0)) {
						padhelp = padhelp | PADHELP_CROSS;
					}
					if(domFindTag(domRoot(), "L1", win, 0)) {
						padhelp = padhelp | PADHELP_L1;
					}
					if(domFindTag(domRoot(), "R1", win, 0)) {
						padhelp = padhelp | PADHELP_R1;
					}
				} else {
					new target = domFindTag(domRoot(), "LINK", g_text, 0);
					if(target) {
						domGetData(target, "href", g_text, 256);
					}
					xmlMakeFullPath(g_text, 256);

					if(domGetData(link, "dir", name, 32)) {
						dir = float(atoi(name));
					}
					AnimMoveLine(page, -640.0 * dir, 0.0, 0.0, 400.0, 0.0, ANIM_FUNC_ANGULER);
					copy_string(name, "", 32);
					domGetData(link, "arg", name, 32);
					xmlLoadStart(g_text, "", name, XMLLOAD_MAIN);
					TimerDie(root, 24);
					wait_xml_load();
					Destroy(Self());
				}
			}

			// The pad help comes back when it is halfway
			while(Float:AnimGetCurrTime(page, ANIM_MOVE) < 0.5) {
				sleep;
			}
			SetSystemParam(SYS_PADHELP, padhelp);
			while(AnimGetState(page, ANIM_MOVE)) {
				sleep;
			}
		}

		// The list and the text move together
		PadState(_, _, _, pad);
		if(pad & PAD_UP) {
			if(line - g_list_step_y >= 0) {
				line = line - g_list_step_y;
			}

			// The first line comes in, the last one goes away
			if(row > 0) {
				row--;
				new Float:r, Float:g, Float:b;
				if(g_up_arrow) {
					GetColor(g_up_arrow, r, g, b);
					SetColor(g_up_arrow, r, g, b, g_light_alpha);
					AnimColor(g_up_arrow, r, g, b, 0.0, 150.0, 0.0, ANIM_FUNC_LINEAR);
				}
				GetColor(listGetAt(row), r, g, b);
				SetColor(listGetAt(row), r, g, b, 0.0);
				new Float:time = 150.0;
				if(AnimGetState(doc, ANIM_MOVE)) {
					time = 66.67;
				}
				AnimColor(listGetAt(row), r, g, b, g_doc_alpha, time, 0.0, ANIM_FUNC_LINEAR);
				Show(listGetAt(row));
				if(row + g_doc_rows <= g_doc_last) {
					GetColor(listGetAt(row + g_doc_rows), r, g, b);
					AnimColor(listGetAt(row + g_doc_rows), r, g, b, 0.0, time, 0.0, ANIM_FUNC_LINEAR);
				}
				if(row + g_doc_rows + 1 <= g_doc_last) {
					Hide(listGetAt(row + g_doc_rows + 1));
				}
			}
		}

		if(pad & PAD_DOWN) {
			if(-1 != line && line + g_list_step_y <= g_list_last) {
				line = line + g_list_step_y;
			}

			if(-1 != row && row < g_doc_last - g_doc_rows + 1) {
				row++;
				new Float:r, Float:g, Float:b;
				if(g_down_arrow) {
					GetColor(g_down_arrow, r, g, b);
					SetColor(g_down_arrow, r, g, b, g_light_alpha);
					AnimColor(g_down_arrow, r, g, b, 0.0, 150.0, 0.0, ANIM_FUNC_LINEAR);
				}
				GetColor(listGetAt(row + g_doc_rows - 1), r, g, b);
				SetColor(listGetAt(row + g_doc_rows - 1), r, g, b, 0.0);
				new Float:time = 150.0;
				if(AnimGetState(doc, ANIM_MOVE)) {
					time = 66.67;
				}
				AnimColor(listGetAt(row + g_doc_rows - 1), r, g, b, g_doc_alpha, time, 0.0, ANIM_FUNC_LINEAR);
				Show(listGetAt(row + g_doc_rows - 1));
				GetColor(listGetAt(row - 1), r, g, b);
				AnimColor(listGetAt(row - 1), r, g, b, 0.0, time, 0.0, ANIM_FUNC_LINEAR);
				if(row - 2 >= 0) {
					Hide(listGetAt(row - 2));
				}
			}
		}

		if(pad & PAD_LEFT) {
			if(line - g_list_step_x >= 0) {
				line = line - g_list_step_x;
			}
		}
		if(pad & PAD_RIGHT) {
			if(-1 != line && line + g_list_step_x <= g_list_last) {
				line = line + g_list_step_x;
			}
		}

		// The light goes over the new line
		if(old_line != line) {
			if(-1 != old_line) {
				sndSePlay(SE_CURSOR);
			}
			padhelp = GetSystemParam(SYS_PADHELP);
			new label = g_list_labels[line];
			{
				new size, focus_size;
				GetOptionI(label, TAG("FSIZ"), size);
				GetOptionI(g_list_focus, TAG("FSIZ"), focus_size);
				new Float:extra = size / float(focus_size) - 1.0;
				new Float:x, Float:y;
				GetPos(label, x, y, _, 0);
				SetPos(g_list_focus, x + 1.125 * extra, y + 0.75 * extra, 0.0, 0);
				GetOptionS(label, TAG("UTF8"), g_text, 256);
				SetOptionS(g_list_focus, TAG("UTF8"), g_text);
				new Float:r, Float:g, Float:b;
				GetColor(g_list_focus, r, g, b);
				SetColor(g_list_focus, r, g, b, 0.0);
				AnimColor(g_list_focus, r, g, b, g_focus_alpha, 150.0, 0.0, ANIM_FUNC_LINEAR);
			}

			SetSystemParam(SYS_PADHELP, padhelp);
			old_line = line;
		}

		// The text scrolls
		if(old_row != row) {
			if(-1 != old_row) {
				sndSePlay(SE_CURSOR);
			}
			new Float:y;
			GetPos(listGetAt(row), _, y, _, 0);
			if(AnimGetState(doc, ANIM_MOVE)) {
				AnimMoveLine(doc, 0.0, g_doc_y - y, 0.0, 66.67, 0.0, ANIM_FUNC_LINEAR);
			} else {
				AnimMoveLine(doc, 0.0, g_doc_y - y, 0.0, 150.0, 0.0, ANIM_FUNC_ANGULER);
			}

			// An arrow is dark when there is nothing more
			new Float:r, Float:g, Float:b;
			if(g_up_arrow && Parent(g_up_arrow)) {
				GetColor(Parent(g_up_arrow), r, g, b);
				if(0 == row) {
					AnimColor(Parent(g_up_arrow), r, g, b, 0.125 * g_arrow_alpha, 200.0, 0.0, ANIM_FUNC_LINEAR);
				} else {
					AnimColor(Parent(g_up_arrow), r, g, b, g_arrow_alpha, 200.0, 0.0, ANIM_FUNC_LINEAR);
				}
			}
			if(g_down_arrow && Parent(g_down_arrow)) {
				GetColor(Parent(g_down_arrow), r, g, b);
				if(row >= g_doc_last - g_doc_rows + 1) {
					AnimColor(Parent(g_down_arrow), r, g, b, 0.125 * g_arrow_alpha, 200.0, 0.0, ANIM_FUNC_LINEAR);
				} else {
					AnimColor(Parent(g_down_arrow), r, g, b, g_arrow_alpha, 200.0, 0.0, ANIM_FUNC_LINEAR);
				}
			}
			old_row = row;
		}

		// The lights go up and down
		if(-1 != line) {
			if(ANIM_DONE == AnimGetState(g_list_focus, ANIM_COLOR)) {
				new Float:r, Float:g, Float:b, Float:a;
				GetColor(g_list_focus, r, g, b, a);
				if(a >= 0.75 * g_focus_alpha) {
					AnimColor(g_list_focus, r, g, b, 0.25 * g_focus_alpha, 1000.0, 0.0, ANIM_FUNC_ANGULER);
				} else {
					AnimColor(g_list_focus, r, g, b, g_focus_alpha, 1000.0, 0.0, ANIM_FUNC_ANGULER);
				}
			}
		}
		if(g_up_arrow && Parent(g_up_arrow)) {
			if(ANIM_DONE == AnimGetState(Parent(g_up_arrow), ANIM_COLOR)) {
				new Float:r, Float:g, Float:b, Float:a;
				GetColor(Parent(g_up_arrow), r, g, b, a);
				if(a >= 0.75 * g_arrow_alpha) {
					AnimColor(Parent(g_up_arrow), r, g, b, 0.25 * g_arrow_alpha, 800.0, 0.0, ANIM_FUNC_ANGULER);
				} else if(a > 0.125) {
					AnimColor(Parent(g_up_arrow), r, g, b, g_arrow_alpha, 800.0, 0.0, ANIM_FUNC_ANGULER);
				}
			}
		}
		if(g_down_arrow && Parent(g_down_arrow)) {
			if(ANIM_DONE == AnimGetState(Parent(g_down_arrow), ANIM_COLOR)) {
				new Float:r, Float:g, Float:b, Float:a;
				GetColor(Parent(g_down_arrow), r, g, b, a);
				if(a >= 0.75 * g_arrow_alpha) {
					AnimColor(Parent(g_down_arrow), r, g, b, 0.25 * g_arrow_alpha, 800.0, 0.0, ANIM_FUNC_ANGULER);
				} else if(a > 0.125) {
					AnimColor(Parent(g_down_arrow), r, g, b, g_arrow_alpha, 800.0, 0.0, ANIM_FUNC_ANGULER);
				}
			}
		}

		new msg, a, b, c;
		while(RecvMessage(msg, a, b, c)) { // throw away the messages
		}
		sleep;
	}
}

// -1 when it is not one
hex_digit(ch)
{
	new digit = -1;
	if(ch >= 'a') {
		ch = ch & 0x5F; // to upper case
	}
	if('0' <= ch && ch <= '9') {
		digit = ch - '0';
	} else if('A' <= ch && ch <= 'F') {
		digit = ch - 'A' + 10;
	}
	return digit;
}

// "#rrggbbaa", where an alpha of 80 is 1.0; 0 when it is not one
parse_color(text[], &Float:red, &Float:green, &Float:blue, &Float:alpha)
{
	new high, low;
	if('#' != text{0} || 9 != strlen(text)) return 0;

	high = hex_digit(text{1});
	low = hex_digit(text{2});
	if(high < 0 || low < 0) return 0;
	red = ((high << 4) + low) / 255.0;
	high = hex_digit(text{3});
	low = hex_digit(text{4});
	if(high < 0 || low < 0) return 0;
	green = ((high << 4) + low) / 255.0;
	high = hex_digit(text{5});
	low = hex_digit(text{6});
	if(high < 0 || low < 0) return 0;
	blue = ((high << 4) + low) / 255.0;
	high = hex_digit(text{7});
	low = hex_digit(text{8});
	if(high < 0 || low < 0) return 0;
	alpha = ((high << 4) + low) / 128.0;
	return 1;
}

get_layout(tag, &Float:x, &Float:y, &Float:z, &Float:order, &Float:w, &Float:h, &Float:r, &Float:g, &Float:b,
		&Float:a)
{
	if(domGetData(tag, "X", g_text, 256)) {
		x = atof(g_text);
	}
	if(domGetData(tag, "Y", g_text, 256)) {
		y = atof(g_text);
	}
	if(domGetData(tag, "Z", g_text, 256)) {
		z = atof(g_text);
	}
	if(domGetData(tag, "ZO", g_text, 256)) {
		order = atof(g_text);
	}
	if(domGetData(tag, "W", g_text, 256)) {
		w = atof(g_text);
	}
	if(domGetData(tag, "H", g_text, 256)) {
		h = atof(g_text);
	}
	if(domGetData(tag, "color", g_text, 256)) {
		parse_color(g_text, r, g, b, a);
	}
}

// A text of more lines than the window, with its arrows
create_document(parent, id[])
{
	new tag = domFindTag(domRoot(), "DOC", id, 0);
	if(!tag) return 0;
	new doc = CreateNull(parent);
	new Float:x = 320.0;
	new Float:y = 224.0;
	new Float:z, Float:order;
	new Float:w = 1.0;
	new Float:h = 1.0;
	new Float:r, Float:g, Float:b, Float:a;
	get_layout(tag, x, y, z, order, w, h, r, g, b, a);

	new size = 16;
	if(domGetData(tag, "FS", g_text, 256)) {
		size = atoi(g_text);
	}
	new Float:pitch;
	if(domGetData(tag, "PY", g_text, 256)) {
		pitch = atof(g_text);
	}
	if(domGetData(tag, "VW", g_text, 256)) {
		g_doc_rows = atoi(g_text);
	}

	// Its lines, or those of a text that is shared
	new line = domFirstChild(tag, "LINE");
	if(domGetData(line, "refer", g_text, 256)) {
		new refer = domFindTag(domRoot(), "REFER", g_text, 0);
		if(refer) {
			line = domFirstChild(refer, "LINE");
		}
	}

	listRemoveAll();
	g_doc_last = 0;
	g_doc_alpha = a;
	g_doc_y = y + 0.5 * (size * h);
	while(line) {
		if(domGetData(line, _, g_text, 256) || domGetData(line, "text", g_text, 256)) {
			new label = CreateLabel(doc);
			SetOptionS(label, TAG("UTF8"), g_text);
			SetOptionI(label, TAG("FSIZ"), size);
			SetOptionI(label, TAG("HALN"), ALIGN_LEFT);
			SetOptionI(label, TAG("VALN"), ALIGN_CENTER);
			SetOptionI(label, TAG("AP64"), 0);
			SetOptionI(label, TAG("KP64"), 0);

			get_layout(line, x, y, z, order, w, h, r, g, b, a);
			SetOptionF(label, TAG("ZOFS"), order);
			SetColor(label, r, g, b, 0.0);
			SetLocalScale(label, w, h, 1.0);
			SetPos(label, x, y + 0.5 * (size * h), z, 0);
			y = y + pitch;

			// Waits for the label
			new rect[5];
			GetOptionP(label, TAG("RECT"), rect, 5);
			while(0 == rect[0]) {
				sleep;
				GetOptionP(label, TAG("RECT"), rect, 5);
			}
			if(g_doc_last >= g_doc_rows) {
				Hide(label);
			} else {
				AnimColor(label, r, g, b, a, 200.0, 0.0, ANIM_FUNC_LINEAR);
			}

			listAddLast(label);
			g_doc_last++;
		}
		line = domNext(line, "LINE");
	}

	g_doc_last--;
	new blur = 3;
	if(domGetData(tag, "FD", g_text, 256)) {
		blur = atoi(g_text);
	}
	if(domGetData(tag, "udcolor", g_text, 256)) {
		parse_color(g_text, r, g, b, g_arrow_alpha);
	}

	// The arrows, each with its light
	line = domFirstChild(tag, "UP");
	if(line) {
		if(domGetData(line, _, g_text, 256) || domGetData(line, "text", g_text, 256)) {
			g_up_arrow = CreateLabel(parent);
			new light = CreateLabel(g_up_arrow);
			SetOptionS(g_up_arrow, TAG("UTF8"), g_text);
			SetOptionS(light, TAG("UTF8"), g_text);
			if(domGetData(line, "FS", g_text, 256)) {
				size = atoi(g_text);
			}
			new Float:scale = size / float(size / blur);

			SetOptionI(g_up_arrow, TAG("FSIZ"), size);
			SetOptionI(light, TAG("FSIZ"), size / blur);
			SetOptionI(g_up_arrow, TAG("HALN"), ALIGN_LEFT);
			SetOptionI(g_up_arrow, TAG("VALN"), ALIGN_CENTER);
			SetOptionI(g_up_arrow, TAG("AP64"), 0);
			SetOptionI(g_up_arrow, TAG("KP64"), 0);
			SetOptionI(light, TAG("HALN"), ALIGN_LEFT);
			SetOptionI(light, TAG("VALN"), ALIGN_CENTER);
			SetOptionI(light, TAG("AP64"), 0);
			SetOptionI(light, TAG("KP64"), 0);
			SetOptionI(light, TAG("ALPH"), BLEND_ADD);

			get_layout(line, x, y, z, order, w, h, r, g, b, g_arrow_alpha);
			SetOptionF(g_up_arrow, TAG("ZOFS"), order);
			SetOptionF(light, TAG("ZOFS"), 1.0 + order);
			SetLocalScale(g_up_arrow, w, h, 1.0);
			SetLocalScale(light, w * scale, h * scale, 1.0);
			SetPos(g_up_arrow, x, y, z, 0);
			new Float:extra = blur - 1.0; // how much larger the light is
			SetPos(light, 1.125 * extra, 0.75 * extra, 0.0, 0);
			SetColor(g_up_arrow, r, g, b, 0.0);
			g_up_arrow = light;
		}
	}

	line = domFirstChild(tag, "DOWN");
	if(line) {
		if(domGetData(line, _, g_text, 256) || domGetData(line, "text", g_text, 256)) {
			g_down_arrow = CreateLabel(parent);
			new light = CreateLabel(g_down_arrow);
			SetOptionS(g_down_arrow, TAG("UTF8"), g_text);
			SetOptionS(light, TAG("UTF8"), g_text);
			if(domGetData(line, "FS", g_text, 256)) {
				size = atoi(g_text);
			}
			new Float:scale = size / float(size / blur);

			SetOptionI(g_down_arrow, TAG("FSIZ"), size);
			SetOptionI(light, TAG("FSIZ"), size / blur);
			SetOptionI(g_down_arrow, TAG("HALN"), ALIGN_LEFT);
			SetOptionI(g_down_arrow, TAG("VALN"), ALIGN_CENTER);
			SetOptionI(g_down_arrow, TAG("AP64"), 0);
			SetOptionI(g_down_arrow, TAG("KP64"), 0);
			SetOptionI(light, TAG("HALN"), ALIGN_LEFT);
			SetOptionI(light, TAG("VALN"), ALIGN_CENTER);
			SetOptionI(light, TAG("AP64"), 0);
			SetOptionI(light, TAG("KP64"), 0);
			SetOptionI(light, TAG("ALPH"), BLEND_ADD);

			get_layout(line, x, y, z, order, w, h, r, g, b, g_arrow_alpha);
			SetOptionF(g_down_arrow, TAG("ZOFS"), order);
			SetOptionF(light, TAG("ZOFS"), 1.0 + order);
			SetLocalScale(g_down_arrow, w, h, 1.0);
			SetLocalScale(light, w * scale, h * scale, 1.0);
			SetPos(g_down_arrow, x, y, z, 0);
			new Float:extra = blur - 1.0; // how much larger the light is
			SetPos(light, 1.125 * extra, 0.75 * extra, 0.0, 0);
			SetColor(g_down_arrow, r, g, b, 0.0);
			g_down_arrow = light;
		}
	}

	if(domGetData(tag, "fcolor", g_text, 256)) {
		parse_color(g_text, r, g, b, g_light_alpha);
	}
	if(g_up_arrow) {
		SetColor(g_up_arrow, r, g, b, 0.0);
	}
	if(g_down_arrow) {
		SetColor(g_down_arrow, r, g, b, 0.0);
	}

	return doc;
}

create_list(parent, id[])
{
	new tag = domFindTag(domRoot(), "LIST", id, 0);
	if(!tag) return 0;
	new node = parent;
	new Float:x = 320.0;
	new Float:y = 224.0;
	new Float:z, Float:order;
	new Float:w = 1.0;
	new Float:h = 1.0;
	new Float:r, Float:g, Float:b, Float:a;
	get_layout(tag, x, y, z, order, w, h, r, g, b, a);

	new size = 16;
	if(domGetData(tag, "FS", g_text, 256)) {
		size = atoi(g_text);
	}
	new Float:pitch;
	if(domGetData(tag, "PY", g_text, 256)) {
		pitch = atof(g_text);
	}

	g_list_step_x = 0;
	g_list_step_y = 1;
	if(domGetData(tag, "CX", g_text, 256)) {
		g_list_step_x = atoi(g_text);
	}
	if(domGetData(tag, "CY", g_text, 256)) {
		g_list_step_y = atoi(g_text);
	}

	new line = domFirstChild(tag, "LINE");
	g_list_count = 0;
	while(line) {
		if(domGetData(line, _, g_text, 256) || domGetData(line, "text", g_text, 256)) {
			new label = CreateLabel(node);
			SetOptionS(label, TAG("UTF8"), g_text);
			SetOptionI(label, TAG("FSIZ"), size);
			SetOptionI(label, TAG("HALN"), ALIGN_LEFT);
			SetOptionI(label, TAG("VALN"), ALIGN_CENTER);
			SetOptionI(label, TAG("AP64"), 0);
			SetOptionI(label, TAG("KP64"), 0);

			get_layout(line, x, y, z, order, w, h, r, g, b, a);
			SetOptionF(label, TAG("ZOFS"), order);
			SetColor(label, r, g, b, 0.0);
			AnimColor(label, r, g, b, a, 200.0, 0.0, ANIM_FUNC_LINEAR);
			SetLocalScale(label, w, h, 1.0);
			SetPos(label, x, y + 0.5 * (size * h), z, 0);
			y = y + pitch;
			g_list_labels[g_list_count] = label;
			g_list_count++;
		}
		line = domNext(line, "LINE");
		if(g_list_count >= LABEL_MAX) {
			line = 0;
		}
	}

	// The light: small, so that it is blurred when it grows
	g_list_last = g_list_count - 1;
	new blur = 3;
	if(domGetData(tag, "FD", g_text, 256)) {
		blur = atoi(g_text);
	}
	if(domGetData(tag, "fcolor", g_text, 256)) {
		parse_color(g_text, r, g, b, g_focus_alpha);
	}
	g_list_focus = CreateLabel(node);
	SetOptionS(g_list_focus, TAG("UTF8"), " ");
	SetOptionI(g_list_focus, TAG("FSIZ"), size / blur);
	new Float:scale = size / float(size / blur);
	SetOptionI(g_list_focus, TAG("HALN"), ALIGN_LEFT);
	SetOptionI(g_list_focus, TAG("VALN"), ALIGN_CENTER);
	SetOptionI(g_list_focus, TAG("AP64"), 0);
	SetOptionI(g_list_focus, TAG("KP64"), 0);
	SetOptionF(g_list_focus, TAG("ZOFS"), 1.0 + order);
	SetLocalScale(g_list_focus, w * scale, h * scale, 1.0);
	SetOptionI(g_list_focus, TAG("ALPH"), BLEND_ADD);
	SetColor(g_list_focus, r, g, b, 0.0);

	return node;
}

create_window(parent, id[])
{
	g_up_arrow = g_down_arrow = 0;

	new tag = domFindTag(domRoot(), "WIN", id, 0);
	if(!tag) return 0;

	new node = parent;
	new item = domFirstChild(tag, "");
	new name[8];
	while(item) {
		domGetTagName(item, name, 8);
		if(0 == strcmp(name, "LABEL")) {
			create_label(node, item);
		}
		if(0 == strcmp(name, "FRAME")) {
			create_frame(node, item);
		}
		if(0 == strcmp(name, "IMAGE")) {
			create_image(node, item);
		}
		if(0 == strcmp(name, "TEXT")) {
			create_text(node, item);
		}
		if(0 == strcmp(name, "PLANE")) {
			create_plane(node, item);
		}
		if(0 == strcmp(name, "BIG")) {
			create_big_image(node, item);
		}
		item = domNext(item, "");
	}

	return node;
}

// Text "$GLOBAL$" is g_again, "$name" a cookie; with * it shows stars, with ? it unscrambles it
create_label(parent, tag)
{
	new Float:x = 320.0;
	new Float:y = 224.0;
	new Float:z, Float:order;
	new Float:w = 1.0;
	new Float:h = 1.0;
	new Float:r, Float:g, Float:b, Float:a;
	get_layout(tag, x, y, z, order, w, h, r, g, b, a);

	new size = 16;
	if(domGetData(tag, "FS", g_text, 256)) {
		size = atoi(g_text);
	}
	if(domGetData(tag, _, g_text, 256) || domGetData(tag, "text", g_text, 256)) {
		if(0 == strcmp(g_text, "$GLOBAL$")) {
			copy_string(g_text, g_again, 256);
		} else if(0 == strcmp(g_text, "*GLOBAL*")) {
			copy_string(g_text, g_again, 256);
			new stars[64];
			copy_string(stars, "", 64);
			for(new i; i < strlen(g_text); i++) {
				append_string(stars, "* ", 64);
			}
			copy_string(g_text, stars, 256);
		} else if(0 == strcmp(g_text, "?GLOBAL?")) {
			copy_string(g_text, g_again, 256);
			unscramble(g_text, 256);
		} else if(g_text{0} == '$') {
			new cookie[64];
			copy_substring(cookie, 0, g_text, 1, -1, 64);
			if(!GetCookie(cookie, g_text, 256)) {
				copy_string(g_text, "", 256);
			}
			unescape_text(g_text, 256);
		} else if(g_text{0} == '*') {
			new cookie[64];
			copy_substring(cookie, 0, g_text, 1, -1, 64);
			if(!GetCookie(cookie, g_text, 256)) {
				copy_string(g_text, "", 256);
			}
			unscramble_password(g_text, 256);
			copy_string(cookie, "", 64);
			for(new i; i < strlen(g_text); i++) {
				append_string(cookie, "* ", 64);
			}
			copy_string(g_text, cookie, 256);
		} else if(g_text{0} == '?') {
			new cookie[64];
			copy_substring(cookie, 0, g_text, 1, -1, 64);
			if(!GetCookie(cookie, g_text, 256)) {
				copy_string(g_text, "", 256);
			}
			unscramble(g_text, 256);
		}

		new label = CreateLabel(parent);
		SetOptionS(label, TAG("UTF8"), g_text);
		SetOptionI(label, TAG("FSIZ"), size);
		SetOptionI(label, TAG("HALN"), ALIGN_LEFT);
		SetOptionI(label, TAG("VALN"), ALIGN_TOP);
		SetOptionI(label, TAG("AP64"), 0);
		SetOptionI(label, TAG("KP64"), 0);
		SetOptionF(label, TAG("ZOFS"), order);
		SetPos(label, x, y, z, 0);
		SetColor(label, r, g, b, 0.0);

		// Narrower letters when it is too long
		new Float:max_w;
		if(domGetData(tag, "MW", g_text, 256)) {
			max_w = atof(g_text);
		}
		if(max_w > 0.0) {
			new rect[5];
			GetOptionP(label, TAG("RECT"), rect, 5);
			while(0 == rect[0]) {
				sleep;
				GetOptionP(label, TAG("RECT"), rect, 5);
			}
			if(w * rect[3] / 64.0 > max_w) {
				w = w * max_w / (rect[3] / 64.0);
			}
		}

		AnimColor(label, r, g, b, a, 200.0, 0.0, ANIM_FUNC_LINEAR);
		SetLocalScale(label, w, h, 1.0);

		// A color for each corner
		if(domGetData(tag, "xcolor", g_text, 256)) {
			new gradient = domFindTag(domRoot(), "XCOLOR", g_text, 0);
			if(gradient) {
				new Float:packed[4];
				new bytes[16], attr[8];
				for(new i; i < 4; i++) {
					sprintf(attr, "c%d", i);
					domGetData(gradient, attr, g_text, 256);
					parse_color(g_text, packed[0], packed[1], packed[2], packed[3]);
					bytes[i * 4] = floatround(255.0 * packed[0], 0);
					bytes[i * 4 + 1] = floatround(255.0 * packed[1], 0);
					bytes[i * 4 + 2] = floatround(255.0 * packed[2], 0);
					bytes[i * 4 + 3] = floatround(128.0 * packed[3], 0);
				}
				pack_color_bytes(packed, bytes);
				SetOptionP(label, TAG("COL4"), packed);
			}
		}
		return label;
	}
	return 0;
}

create_frame(parent, tag)
{
	new Float:x = 320.0;
	new Float:y = 224.0;
	new Float:z, Float:order;
	new Float:w = 1.0;
	new Float:h = 1.0;
	new Float:r, Float:g, Float:b, Float:a;
	get_layout(tag, x, y, z, order, w, h, r, g, b, a);

	new plane = CreatePlane3x3(parent);
	SetOptionF(plane, TAG("ZOFS"), order);
	SetColor(plane, r, g, b, 0.0);
	AnimColor(plane, r, g, b, a, 200.0, 0.0, ANIM_FUNC_LINEAR);
	SetLocalScale(plane, w, h, 1.0);
	SetPos(plane, x, y, z, 0);
	SetTexture(plane, g_frame_texture, 0);
	SetOptionP(plane, TAG("MGNT"), g_frame_margins);

	// The borders keep their size, or share a frame too small
	{
		new Float:margins[4];
		margins[0] = g_frame_margins[0] * g_frame_w / w;
		margins[1] = g_frame_margins[1] * g_frame_w / w;
		margins[2] = g_frame_margins[2] * g_frame_h / h;
		margins[3] = g_frame_margins[3] * g_frame_h / h;
		new Float:across, Float:down;
		across = margins[0] + margins[1];
		down = margins[2] + margins[3];
		if(across > 1.0 || down > 1.0) {
			if(down > across) {
				across = down;
			}
			margins[0] /= across;
			margins[1] /= across;
			margins[2] /= across;
			margins[3] /= across;
		}

		SetOptionP(plane, TAG("MGN"), margins);
	}

	return plane;
}

create_image(parent, tag)
{
	new url[256];
	new Float:x = 320.0;
	new Float:y = 224.0;
	new Float:z, Float:order, Float:w, Float:h;
	new Float:r = 0.75;
	new Float:g = 0.75;
	new Float:b = 0.75;
	new Float:a = 1.0;
	get_layout(tag, x, y, z, order, w, h, r, g, b, a);

	new plane = CreatePlane(parent);
	SetOptionF(plane, TAG("ZOFS"), order);
	SetColor(plane, r, g, b, 0.0);
	SetLocalScale(plane, w, h, 1.0);
	SetPos(plane, x, y, z, 0);

	// The script gets the bits of alpha as a number
	if(domGetData(tag, "src", url, 256)) {
		sprintf(g_text, "src=%s;alpha=%d", url, a);
		AttachScript(plane, "decScriptIMG", _, g_text);
		return plane;
	}
	return 0;
}

create_text(parent, tag)
{
	new Float:x = 320.0;
	new Float:y = 224.0;
	new Float:z, Float:order;
	new Float:w = 1.0;
	new Float:h = 1.0;
	new Float:r, Float:g, Float:b, Float:a;
	get_layout(tag, x, y, z, order, w, h, r, g, b, a);

	new size = 16;
	new spacing = 4;
	if(domGetData(tag, "FS", g_text, 256)) {
		size = atoi(g_text);
	}
	if(domGetData(tag, _, g_text, 256)) {
		new box = CreateTextbox(parent);
		SetOptionF(box, TAG("ZOFS"), order);
		SetOptionS(box, TAG("UTF8"), g_text);
		SetOptionI(box, TAG("FSIZ"), size);
		SetOptionI(box, TAG("HALN"), ALIGN_LEFT);
		SetOptionI(box, TAG("TW64"), 500 * 64);
		SetOptionI(box, TAG("LS64"), spacing << 6);
		SetColor(box, r, g, b, 0.0);
		SetLocalScale(box, w, h, 1.0);
		SetPos(box, x, y + 0.8 * size * h, z, 0);
		sprintf(g_text, "alpha=%d", a);
		AttachScript(box, "waitTextBox", _, g_text);
		return box;
	}
	return 0;
}

create_plane(parent, tag)
{
	new Float:x = 320.0;
	new Float:y = 224.0;
	new Float:z, Float:order;
	new Float:w = 1.0;
	new Float:h = 1.0;
	new Float:r = 0.75;
	new Float:g = 0.75;
	new Float:b = 0.75;
	new Float:a = 1.0;
	get_layout(tag, x, y, z, order, w, h, r, g, b, a);

	new edges;
	if(domGetData(tag, "FDEG", g_text, 256)) {
		edges = atoi(g_text);
	}

	new plane = CreatePlane(parent);
	SetOptionF(plane, TAG("ZOFS"), order);
	SetOptionI(plane, TAG("FDEG"), edges);
	SetColor(plane, r, g, b, 0.0);
	AnimColor(plane, r, g, b, a, 200.0, 0.0, ANIM_FUNC_LINEAR);
	SetLocalScale(plane, w, h, 1.0);
	SetPos(plane, x, y, z, 0);
	return plane;
}

// An image wider than a texture, in four columns
create_big_image(parent, tag)
{
	new url[256];
	new Float:x = 320.0;
	new Float:y = 224.0;
	new Float:z, Float:order;
	new Float:w = 640.0;
	new Float:h = 328.0;
	new Float:r = 0.75;
	new Float:g = 0.75;
	new Float:b = 0.75;
	new Float:a = 1.0;
	get_layout(tag, x, y, z, order, w, h, r, g, b, a);

	// Each one is a child of the one on its left
	new plane = parent;
	for(new i; i < 4; i++) {
		plane = CreatePlane(plane);
		SetOptionF(plane, TAG("ZOFS"), order);
		SetColor(plane, r, g, b, 0.0);
		if(i) {
			SetPos(plane, 0.25 * w, 0.0, 0.0, 0);
		} else {
			SetPos(plane, x - 0.375 * w, y, z, 0);
		}
		SetLocalScale(plane, 0.25 * w, h, 1.0);
	}

	if(domGetData(tag, "src", url, 256)) {
		sprintf(g_text, "src=%s;target=%d;alpha=%d", url, plane, a);
		AttachScript(plane, "decScriptBIG", _, g_text);
		return plane;
	}
	return 0;
}

// Characters
new g_escaped[] = "!#$&'*+-./=?@_`{|}~";
new g_name_excluded[34] = { // keys that are off
	' ', '!', '"', '#', '$', '%', '&', '\'', '(', ')', '*', '+', ',', '-', '.', '/', ':', ';', '<', '=', '>',
	'?', '@', '[', '\\', ']', '^', '_', '`', '{', '|', '}', '~'
};
new g_mail_excluded[14] = {' ', '"', '(', ')', ',', ':', ';', '<', '>', '[', '\\', ']', '^'};
new g_cipher[] = "!#$%&'*+-./=?@_`{|}~abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ1234567890";

escape_text(text[], maxlen)
{
	new result[64], copy[64], letter[1], code[2];
	copy_string(result, text, 64);
	copy_string(copy, result, 64);
	replace_all(result, copy, "%", "%25", maxlen);
	for(new i; i < strlen(g_escaped); i++) {
		copy_string(copy, result, 64);
		sprintf(letter, "%c", g_escaped{i});
		sprintf(code, "%%%x", g_escaped{i});
		replace_all(result, copy, letter, code, maxlen);
	}
	copy_string(text, result, maxlen);
}

unescape_text(text[], maxlen)
{
	new result[64], copy[64], letter[1], code[2];
	copy_string(result, text, 64);
	for(new i; i < strlen(g_escaped); i++) {
		copy_string(copy, result, 64);
		sprintf(letter, "%c", g_escaped{i});
		sprintf(code, "%%%x", g_escaped{i});
		replace_all(result, copy, code, letter, maxlen);
	}
	copy_string(copy, result, 64);
	replace_all(result, copy, "%25", "%", maxlen);
	copy_string(text, result, maxlen);
}

// Each character of g_cipher becomes the one as far from the end, after five of padding
scramble(text[], maxlen)
{
	new result[64], letter[1];
	copy_string(result, text, 64);
	for(new i; i < CIPHER_PADDING; i++) {
		sprintf(letter, "%c", g_cipher{random(PASSWORD_MARKS)});
		append_string(result, letter, 64);
	}

	for(new i; i < strlen(result); i++) {
		sprintf(letter, "%c", result{i});
		result{i} = g_cipher{strlen(g_cipher) - 1 - find_substring(g_cipher, letter, 0)};
	}

	escape_text(result, 64);
	copy_string(text, result, maxlen);
}

unscramble(text[], maxlen)
{
	new result[64], copy[64], letter[1];
	copy_string(result, text, 64);
	unescape_text(result, 64);

	copy_string(copy, result, 64);
	if(strlen(result) > CIPHER_PADDING) {
		copy_substring(result, 0, copy, 0, strlen(result) - CIPHER_PADDING, 64);
	} else {
		copy_string(result, "", 64);
	}

	for(new i; i < strlen(result); i++) {
		sprintf(letter, "%c", result{i});
		result{i} = g_cipher{strlen(g_cipher) - 1 - find_substring(g_cipher, letter, 0)};
	}
	copy_string(text, result, maxlen);
}

// At least ten characters, so that its length does not show
scramble_password(text[], maxlen)
{
	new result[64], letter[1];
	copy_string(result, text, 64);
	for(new i = strlen(result); i < PASSWORD_MIN; i++) {
		sprintf(letter, "%c", g_cipher{random(PASSWORD_MARKS)});
		append_string(result, letter, 64);
	}

	scramble(result, 64);
	copy_string(text, result, maxlen);
}

// The padding begins where the first of its characters is
unscramble_password(text[], maxlen)
{
	new result[64], copy[64], letter[1];
	copy_string(result, text, 64);
	unscramble(result, 64);

	new i;
	for(i = 0; i < PASSWORD_MIN; i++) {
		sprintf(letter, "%c", result{i});
		if(find_substring(g_cipher, letter, 0) < PASSWORD_MARKS) break;
	}

	copy_string(copy, result, 64);
	copy_substring(result, 0, copy, 0, i, 64);
	copy_string(text, result, maxlen);
}

// Opens the keyboard for a field
edit_field(field)
{
	new node = CreateNull(Disp2D(0));
	SetPos(node, 0.0, 0.0, 300.0, 0);
	new window = CreateNull(node);

	// Its window: "SKB0"
	{
		new name[8];
		sprintf(name, "SKB%d", field);
		create_window(window, name);
	}

	// What is there now
	new max_length = 11;
	new edit = CreateEdit(node);
	copy_string(g_text, "", 256);
	switch(field) {
		case FIELD_ID: {
			GetCookie("ikuneko_ID", g_text, 256);
		}

		case FIELD_PASSWORD: {
			GetCookie("ikuneko_PASS", g_text, 256);
			unscramble_password(g_text, 256);
			SetOptionI(edit, TAG("PWMD"), '*');
		}

		case FIELD_MAIL: {
			GetCookie("ikuneko_MAIL", g_text, 256);
			unscramble(g_text, 256);
			max_length = 81;
		}

		case FIELD_PASSWORD_AGAIN: {
			copy_string(g_text, g_again, 256);
			SetOptionI(edit, TAG("PWMD"), '*');
		}

		case FIELD_MAIL_AGAIN: {
			copy_string(g_text, g_again, 256);
			max_length = 81;
		}

		case FIELD_OLD_PASSWORD: {
			GetCookie("ikuneko_OLD", g_text, 256);
			unscramble_password(g_text, 256);
			SetOptionI(edit, TAG("PWMD"), '*');
		}
	}

	SetPos(edit, 276.0, 100.0, 0.0, 0);
	SetLocalScale(edit, 1.0, 0.84, 1.0);
	SetOptionF(edit, TAG("ZOFS"), 100.0);
	SetOptionI(edit, TAG("FSIZ"), 18);
	SetOptionS(edit, TAG("UTF8"), g_text);
	SetOptionI(edit, TAG("W64 "), 260 * 64);
	SetOptionI(edit, TAG("H64 "), 20 * 64);
	SetOptionI(edit, TAG("LM64"), 18 * 64);
	SetOptionI(edit, TAG("RM64"), 18 * 64);
	SetOptionI(edit, TAG("CRSW"), 0);

	// Four corners each: RGBA
	{
		new Float:packed[4];
		static background[16];
		pack_color_bytes(packed, background);
		SetOptionP(edit, TAG("BGC4"), packed);
		static cursor[16] = {0, 0, 0, 255, 0, 0, 0, 255, 0, 0, 0, 255, 0, 0, 0, 255};
		pack_color_bytes(packed, cursor);
		SetOptionP(edit, TAG("CSC4"), packed);
		static letters[16] = {0, 0, 0, 255, 0, 0, 0, 255, 0, 0, 0, 255, 0, 0, 0, 255};
		pack_color_bytes(packed, letters);
		SetOptionP(edit, TAG("COL4"), packed);
	}

	AnimMoveLine(node, 0.0, 0.0, 0.0, 400.0, 0.0, ANIM_FUNC_ANGULER);
	wait_ms(400);
	SetOptionI(edit, TAG("CRSW"), 1);

	new failed;
	switch(field) {
		case FIELD_MAIL, FIELD_MAIL_AGAIN: {
			failed = skbStart(edit, SKB_KEYBOARD_QWERTY, SKB_INPUT_DIRECT,
					SKB_LOCK_KEYBOARD | SKB_LOCK_INPUT_MODE | SKB_KANA_LOCK_FIXED, SKB_LENGTH_BYTES, max_length,
					g_mail_excluded, 0);
		}
		case FIELD_ID, FIELD_PASSWORD, FIELD_PASSWORD_AGAIN, FIELD_OLD_PASSWORD: {
			failed = skbStart(edit, SKB_KEYBOARD_QWERTY, SKB_INPUT_DIRECT,
					SKB_LOCK_KEYBOARD | SKB_LOCK_INPUT_MODE | SKB_KANA_LOCK_FIXED, SKB_LENGTH_BYTES, max_length,
					g_name_excluded, 0);
		}
	}

	// What was written, or what was there
	new text[64];
	if(0 == failed) {
		if(wait_skb() == SKB_CONFIRMED) {
			skbGetString(text, 64);
		} else {
			copy_string(text, g_text, 64);
		}
	} else {
		copy_string(text, "???", 64);
	}
	printf(">>>input:%s<<<len:%d>>>\n", text, strlen(text));
	SetOptionI(edit, TAG("CRSW"), 0);

	switch(field) {
		case FIELD_ID: {
			sprintf(g_text, "ikuneko_ID=%s", text);
			SetCookie(g_text);
			printf(">>>>%s<<<<\n", g_text);
		}

		case FIELD_PASSWORD: {
			scramble_password(text, 64);
			sprintf(g_text, "ikuneko_PASS=%s", text);
			SetCookie(g_text);
			printf(">>>>%s<<<<\n", g_text);
		}

		case FIELD_MAIL: {
			scramble(text, 64);
			sprintf(g_text, "ikuneko_MAIL=%s", text);
			printf(">>>>%s<<<<\n", g_text);
			SetCookie(g_text);
		}

		case FIELD_PASSWORD_AGAIN, FIELD_MAIL_AGAIN: {
			copy_string(g_again, text, 64);
		}

		case FIELD_OLD_PASSWORD: {
			scramble_password(text, 64);
			sprintf(g_text, "ikuneko_OLD=%s", text);
			SetCookie(g_text);
			printf(">>>>%s<<<<\n", g_text);
		}
	}

	AnimMoveLine(node, 0.0, 0.0, 300.0, 400.0, 0.0, ANIM_FUNC_ANGULER);
	TimerDie(node, 24);
}

// Script of the last column of a big image: loads it, and cuts it from the right
public decScriptBIG()
{
	new text[256], retries;
	GetArg("target", text, 256);
	new plane = atoi(text);
	GetArg("alpha", text, 256);
	new Float:alpha = atoi(text);

	GetArg("src", text, 256);
	imgDecStart(text, 0, 0, -1, 0, 1);

	for(;;) {
		sleep;
		new status = imgDecSync();
		if(status == IMG_FAILED) {
			if(retries < IMAGE_RETRIES) {
				wait_ms(500);
				imgDecStart(text, 0, 0, -1, 100, 1);
				retries++;
			} else {
				Abort(Self());
			}
		} else if(status == IMG_DONE) {
			new w = imgOrgWidth() / 4;
			new Float:r, Float:g, Float:b;
			GetColor(plane, r, g, b);
			for(new i = 3; i >= 0; i--) {
				imgTrimStart(i * w, 0, w, imgOrgHeight());
				if(wait_image_trim() == IMG_DONE) {
					SetTexture(plane, imgTexID(), 0);
					AnimColor(plane, r, g, b, alpha, 200.0, 0.0, ANIM_FUNC_LINEAR);
				}
				plane = Parent(plane);
			}
			Abort(Self());
		}
	}
}

// Script of an image
public decScriptIMG()
{
	new text[256], retries;
	GetArg("alpha", text, 256);
	new Float:alpha = atoi(text);

	GetArg("src", text, 256);
	imgDecStart(text, 0, 0, -1, 100, 0);

	for(;;) {
		sleep;
		new status = imgDecSync();
		if(status == IMG_FAILED) {
			if(retries < IMAGE_RETRIES) {
				wait_ms(500);
				imgDecStart(text, 0, 0, -1, 100, 0);
				retries++;
			} else {
				Abort(Self());
			}
		} else if(status == IMG_DONE) {
			SetTexture(Self(), imgTexID(), 0);
			new Float:r, Float:g, Float:b;
			GetColor(Self(), r, g, b);
			AnimColor(Self(), r, g, b, alpha, 200.0, 0.0, ANIM_FUNC_LINEAR);

			// Without a size in the page, that of the image
			GetLocalScale(Self(), b);
			if(0.0 == b) {
				SetLocalScale(Self(), float(imgTexOrgWidth()), float(imgTexOrgHeight()), 1.0);
			}
			Abort(Self());
		}
	}
}

// Script of a text: shows it when it is ready
public waitTextBox()
{
	new text[16];
	GetArg("alpha", text, 16);
	new Float:alpha = atoi(text);

	new rect[5];
	for(;;) {
		GetOptionP(Self(), TAG("RECT"), rect, 5);
		if(rect[0]) {
			new Float:r, Float:g, Float:b;
			GetColor(Self(), r, g, b);
			AnimColor(Self(), r, g, b, alpha, 200.0, 0.0, ANIM_FUNC_LINEAR);
			Abort(Self());
		}
		sleep;
	}
}
