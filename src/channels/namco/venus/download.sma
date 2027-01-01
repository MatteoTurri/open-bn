// venus/download.bnx: Small 1.8.4, sc -d1 -t0 -\ -C+ -P+ -;+ KIT=5
// The downloads of Venus & Braves: a line of images and a line of movies

#include <bn>
#include "venus_server.inc"
/* @files 1 */
#include "download.inc"
#include "focus.inc"
#include "venus_sound.inc"

const TILE_MAX = 48;
const IMAGE_MAX = 4;
const ITEM_MAX = 10; // of a line

const LINE_MAX = 2;
const LINE_IMAGES = 0;
const LINE_MOVIES = 1;

new g_image_group[] = "dlimage";
new g_movie_group[] = "dlmovie";
new g_focus;
new g_image_count;
new g_movie_count;
new g_images[ITEM_MAX];
new g_movies[ITEM_MAX];
new g_image_closed[ITEM_MAX]; // not open yet
new g_movie_closed[ITEM_MAX];
new g_line_item[LINE_MAX]; // the first open one, then the last one with the focus
new g_text[256]; // for the attributes
new g_x_text[8];
new g_y_text[8];

/* @line 41 */
main()
{
	load_background("bg", -1);


	load_sounds();


	new node = CreateNull(Disp2D(0));
	SetPos(node, 0.0, 0.0, 0.0, 0);
	SetScale(node, 1.0, 1.0, 1.0);


	new camera = Camera(0);
	SetPos(camera, 0.0, 0.0, 300.0, 0);
	LookAt(camera, Scene(0), 0.0, 0.0, 0.0, 0, 0.0, 0.0, 0.0);

	SetSystemParam(SYS_PADHELP, 0);


	new tiles[TILE_MAX];
	if(get_tag_attr("IMG", "back", "src", g_text, 256)) // a pattern behind everything
	{
		imgDecStart(g_text, 0, 0, -1, 100, 0);
		wait_image_decode();

		for(new i; i < TILE_MAX; i++) {
			tiles[i] = CreatePlane(node);
			SetPos(tiles[i], float(i % 8 * 80 + 40), float(i / 8 * 80 + 40), 0.0, 0);
			SetColor(tiles[i], 0.0, 0.0, 0.0, 1.0);
			SetOptionI(tiles[i], TAG("ZSRT"), ZSORT_BACKGROUND);
			SetTexture(tiles[i], imgTexID(), 0);
			SetScale(tiles[i], 80.0, 80.0, 1.0);
		}
	}




	new paper;
	paper = CreatePlane(node);
	SetPos(paper, 320.0, 224.0, 0.0, 0);
	SetColor(paper, 0.984 * 0.75, 0.91 * 0.75, 0.784 * 0.75, 0.0);
	SetScale(paper, 640.0, 328.0, 1.0);
	SetOptionF(paper, TAG("ZOFS"), -1000.0);



	new images[IMAGE_MAX];
	new image_count;
	image_count = count_group_tags("IMG", "display");
	if(image_count > IMAGE_MAX) {
		printf("(Story main) Error! display_num is over!\n");
		image_count = IMAGE_MAX;
	}
	for(new i; i < image_count; i++) {
		images[i] = CreatePlane(node);

		if(get_group_tag_attr("IMG", "display", i, "src", g_text, 256)) {
			imgDecStart(g_text, 0, 0, -1, 100, 0);
			get_group_tag_attr("IMG", "display", i, "posX", g_x_text, 8);
			get_group_tag_attr("IMG", "display", i, "posY", g_y_text, 8);
			SetPos(images[i], atof(g_x_text), atof(g_y_text), 0.0, 0);
			SetColor(images[i], 0.75, 0.75, 0.75, 0.0);
			wait_image_decode();
			SetTexture(images[i], imgTexID(), 0);
			SetScale(images[i], float(imgTexOrgWidth()), float(imgTexOrgHeight()), 1.0);
			SetOptionF(images[i], TAG("ZOFS"), 0.0);
		}
	}


	AnimColor(paper, 0.984 * 0.75, 0.91 * 0.75, 0.784 * 0.75, 1.0, 200.0, 0.0, ANIM_FUNC_LINEAR);
	for(new i; i < TILE_MAX; i++) {
		AnimColor(tiles[i], 1.0, 1.0, 1.0, 1.0, 200.0, 0.0, ANIM_FUNC_LINEAR);
	}
	for(new i; i < image_count; i++) {
		AnimColor(images[i], 0.75, 0.75, 0.75, 1.0, 1000.0, 200.0, ANIM_FUNC_LINEAR);
	}


	g_line_item[LINE_IMAGES] = 0;
	g_image_count = count_group_tags("IMG", g_image_group); // the line of the images
	if(g_image_count > ITEM_MAX) {
		printf("ERROR! image_num is over.\n");
		g_image_count = ITEM_MAX;
	}
	for(new i; i < g_image_count; i++) {
		new unused;
		if(get_group_tag_attr("IMG", g_image_group, i, "src", g_text, 256)) {
			imgDecStart(g_text, 0, 0, -1, 100, 0);
			g_images[i] = CreatePlane(node);
			get_group_tag_attr("IMG", g_image_group, i, "posX", g_x_text, 8);
			get_group_tag_attr("IMG", g_image_group, i, "posY", g_y_text, 8);
			SetPos(g_images[i], atof(g_x_text), atof(g_y_text), -200.0, 0);
			SetColor(g_images[i], 0.75, 0.75, 0.75, 0.0);
			wait_image_decode();
			SetTexture(g_images[i], imgTexID(), 0);
			SetScale(g_images[i], float(imgTexOrgWidth()), float(imgTexOrgHeight()), 1.0);
			SetOptionF(g_images[i], TAG("ZOFS"), 0.0 - float(i));

			AnimMoveLine(g_images[i], atof(g_x_text), atof(g_y_text), 0.0, 600.0, 0.0, ANIM_FUNC_ANGULER);
			AnimColor(g_images[i], 0.75, 0.75, 0.75, 1.0, 400.0, 0.0, ANIM_FUNC_LINEAR);
			play_se(SE_IMAGE);


			new value[128];
			g_image_closed[i] = 0;
			if(get_group_tag_attr("IMG", g_image_group, i, "koukai", value, 128)) {
				if(0 == strcmp(value, "NG")) { // not open yet: a cover over it
					g_image_closed[i] = 1;
					if(get_tag_attr("IMG", "junbichu", "src", value, 128)) {
						imgDecStart(value, 0, 0, -1, 100, 0);
						if(i == g_line_item[LINE_IMAGES]) { g_line_item[LINE_IMAGES] = i + 1; }

						new cover = CreatePlane(node);
						SetPos(cover, atof(g_x_text), atof(g_y_text), 0.0, 0);
						SetColor(cover, 0.75, 0.75, 0.75, 0.0);
						wait_image_decode();
						SetTexture(cover, imgTexID(), 0);
						SetScale(cover, float(imgTexOrgWidth()), float(imgTexOrgHeight()), 1.0);
						SetOptionF(cover, TAG("ZOFS"), 0.5 + (0.0 - float(i)));
						AnimColor(cover, 0.75, 0.75, 0.75, 1.0, 500.0, 400.0, ANIM_FUNC_LINEAR);
					}
				}
			}
		}


		if(i != g_image_count - 1) {
			if(get_group_tag_attr("IMG", g_image_group, i, "src2", g_text, 256)) {
				imgDecStart(g_text, 0, 0, -1, 100, 0); // ahead, for the focus
				wait_image_decode();
			}
		}
		if(g_line_item[LINE_IMAGES] >= g_image_count) { g_line_item[LINE_IMAGES] = -1; }

	}

	g_line_item[LINE_MOVIES] = 0;
	g_movie_count = count_group_tags("IMG", g_movie_group); // the line of the movies
	if(g_movie_count > ITEM_MAX) {
		printf("ERROR! movie_num is over.\n");
		g_movie_count = ITEM_MAX;
	}
	for(new i; i < g_movie_count; i++) {
		new unused;
		if(get_group_tag_attr("IMG", g_movie_group, i, "src", g_text, 256)) {
			imgDecStart(g_text, 0, 0, -1, 100, 0);
			g_movies[i] = CreatePlane(node);
			get_group_tag_attr("IMG", g_movie_group, i, "posX", g_x_text, 8);
			get_group_tag_attr("IMG", g_movie_group, i, "posY", g_y_text, 8);
			SetPos(g_movies[i], atof(g_x_text), atof(g_y_text), -200.0, 0);
			SetColor(g_movies[i], 0.75, 0.75, 0.75, 0.0);
			wait_image_decode();
			SetTexture(g_movies[i], imgTexID(), 0);
			SetScale(g_movies[i], float(imgTexOrgWidth()), float(imgTexOrgHeight()), 1.0);
			SetOptionF(g_movies[i], TAG("ZOFS"), 0.0 - float(i));

			AnimMoveLine(g_movies[i], atof(g_x_text), atof(g_y_text), 0.0, 600.0, 0.0, ANIM_FUNC_ANGULER);
			AnimColor(g_movies[i], 0.75, 0.75, 0.75, 1.0, 400.0, 0.0, ANIM_FUNC_LINEAR);
			play_se(SE_IMAGE);


			new value[128];
			g_movie_closed[i] = 0;
			if(get_group_tag_attr("IMG", g_movie_group, i, "koukai", value, 128)) {
				if(0 == strcmp(value, "NG")) {
					g_movie_closed[i] = 1;
					if(get_tag_attr("IMG", "junbichu", "src", value, 128)) {
						imgDecStart(value, 0, 0, -1, 100, 0);
						if(i == g_line_item[LINE_MOVIES]) { g_line_item[LINE_MOVIES] = i + 1; }

						new cover = CreatePlane(node);
						SetPos(cover, atof(g_x_text), atof(g_y_text), 0.0, 0);
						SetColor(cover, 0.75, 0.75, 0.75, 0.0);
						wait_image_decode();
						SetTexture(cover, imgTexID(), 0);
						SetScale(cover, float(imgTexOrgWidth()), float(imgTexOrgHeight()), 1.0);
						SetOptionF(cover, TAG("ZOFS"), 0.5 + (0.0 - float(i)));
						AnimColor(cover, 0.75, 0.75, 0.75, 1.0, 500.0, 400.0, ANIM_FUNC_LINEAR);
					}
				}
			}
		}


		if(i != g_movie_count - 1) {
			if(get_group_tag_attr("IMG", g_movie_group, i, "src2", g_text, 256)) {
				imgDecStart(g_text, 0, 0, -1, 100, 0); // ahead, for the focus
				wait_image_decode();
			}
		}
		if(g_line_item[LINE_MOVIES] >= g_movie_count) { g_line_item[LINE_MOVIES] = -1; }

	}


	get_tag_attr("IMG", "focus", "src", g_text, 256);
	g_focus = create_focus("focus", g_text, 1.0);
	SetOptionI(g_focus, TAG("ZSRT"), ZSORT_OVERLAY);
	set_focus(g_focus, 0, 0, 0.5, 60.0, 60.0, 1);


	SetSystemParam(SYS_PADHELP, PADHELP_CIRCLE | PADHELP_CROSS);


	for(;;) {
		if(ANIM_DONE == AnimGetState(paper, ANIM_COLOR)) {
			break;
		}
		new msg, a, b, c;
		while(0 != RecvMessage(msg, a, b, c)) // throw away the messages
		{
		}
		sleep;
	}

	new line;
	new item;
	new last_item = -1;
	new last_lit;
	new lit;
	{

		new cookie[8];
		if(GetCookie("venus_download", cookie, 8) == 1) // of the last time: line * 10 + item
		{
			item = atoi(cookie);
			line = clamp(item / 10, 0, 1);
			item = clamp(item % 10, 0, 9);
		}
	}




	// It can be a closed one now
	if((LINE_IMAGES == line && g_image_closed[item] == 1) || (line == LINE_MOVIES && g_movie_closed[item] == 1))
	{
		if(0 == go_right(item, line)) {
			if(0 == go_left(item, line)) {
				if(0 == go_down(item, line)) {
					if(0 == go_up(item, line)) {
						last_item = item;
					}
				}
			}
		}
	}

	for(;;)
	{
		new pressed;
		PadState(_, pressed);
		// Back
		if(pressed & PAD_CROSS) {
			play_se(SE_ITEM_CANCEL);


			SetSystemParam(SYS_PADHELP, 0);

			new cookie[6];
			sprintf(cookie, "venus_download=%d", item + line * 10);

			SetCookie(cookie);


			new curtain = CreatePlane(Disp2D(0));
			SetPos(curtain, 320.0, 224.0, 0.0, 0);
			SetColor(curtain, 0.0, 0.0, 0.0, 0.0);
			SetScale(curtain, 640.0, 448.0, 1.0);
			SetOptionI(curtain, TAG("ZSRT"), ZSORT_OVERLAY);
			AnimColor(curtain, 0.0, 0.0, 0.0, 1.0, 500.0, 0.0, ANIM_FUNC_LINEAR);


			for(;;) {
				if(ANIM_DONE == AnimGetState(curtain, ANIM_COLOR)) {
					break;
				}
				new msg, a, b, c;
				while(0 != RecvMessage(msg, a, b, c)) // throw away the messages
				{
				}
				sleep;
			}
			Destroy(node);

			get_tag_attr("LINK", "back", "href", g_text, 256);
			xmlLoadStart(g_text, "", "", XMLLOAD_MAIN);
			wait_xml_load();
			Destroy(Self());
		}
		// It turns, then the question
		if(pressed & PAD_CIRCLE) {
			play_se(SE_ITEM_DECIDE);


			SetSystemParam(SYS_PADHELP, 0);









			AnimRotate(lit, 0.0, g_pi, 0.0, 100.0, 0.0, ANIM_FUNC_LINEAR, 0);
			wait_ms(100);
			AnimRotate(lit, 0.0, 2.0 * g_pi, 0.0, 100.0, 0.0, ANIM_FUNC_LINEAR, 0);
			{

				new id[6];
				sprintf(id, "venus_download=%d", item + line * 10);
				SetCookie(id);

				new is_movie;
				switch(line) {
					case LINE_MOVIES:
					{
						is_movie = 1;
						sprintf(id, "movie%d", item);
					}
					default:
					{
						is_movie = 0;
						sprintf(id, "image%d", item);
					}
				}



				ask_download(node, id, is_movie);

				SetSystemParam(SYS_PADHELP, PADHELP_CIRCLE | PADHELP_CROSS);
				set_focus(g_focus, 0, 0, 0.5, 60.0, 60.0, 1);
			}

			SetRot(lit, 0.0, 0.0, 0.0, 0, 0);
			last_item = -1;
		}
		// Goes on until an open one
		while(1) { // NOTE: bug: on a line with nothing open it never ends
			move_cursor(pressed, item, last_item, line);



			if(last_item == -1) { break; }

			if(line == LINE_MOVIES) {
				if(0 == g_movie_closed[item]) { break; }

			}
			else if(0 == g_image_closed[item]) { break; }

		}


		// The image of the item with the focus
		if(last_item != item) {
			play_se(SE_ITEM_MOVE);


			SetSystemParam(SYS_PADHELP, 0);
			if(last_lit) {
				AnimColor(last_lit, 0.75, 0.75, 0.75, 0.0, 200.0, 0.0, ANIM_FUNC_LINEAR);
				TimerDie(last_lit, 12);
			}
			new group[6];
			switch(line) {

				case LINE_MOVIES: { copy_string(group, g_movie_group, 6); }

				default: { copy_string(group, g_image_group, 6); }
			}
			if(get_group_tag_attr("IMG", group, item, "src2", g_text, 256)) {
				imgDecStart(g_text, 0, 0, -1, 100, 0);
				lit = CreatePlane(node);
				get_group_tag_attr("IMG", group, item, "posX", g_x_text, 8);
				get_group_tag_attr("IMG", group, item, "posY", g_y_text, 8);
				SetPos(lit, atof(g_x_text), atof(g_y_text), 0.0, 0);
				SetColor(lit, 0.75, 0.75, 0.75, 0.0);
				wait_image_decode();
				SetTexture(lit, imgTexID(), 0);
				SetScale(lit, float(imgTexOrgWidth()), float(imgTexOrgHeight()), 1.0);
				SetOptionF(lit, TAG("ZOFS"), 1.0);
				AnimColor(lit, 0.75, 0.75, 0.75, 1.0, 200.0, 0.0, ANIM_FUNC_LINEAR);
			}
			last_item = item;
			last_lit = lit;

			SetSystemParam(SYS_PADHELP, PADHELP_CIRCLE | PADHELP_CROSS);
		}

		sleep;
	}
}

/* @line 441 */
move_cursor(pressed, &item, &last_item, &line)
{
	if(pressed & PAD_UP)
	{
		if(go_up(item, line) == 1) { last_item = -1; }
	}
	if(pressed & PAD_DOWN)
	{
		if(go_down(item, line) == 1) { last_item = -1; }
	}
	if(pressed & PAD_LEFT)
	{
		go_left(item, line);
	}
	if(pressed & PAD_RIGHT)
	{
		go_right(item, line);
	}
}

// From the movies to the images; 0 when it stays there
/* @line 465 */
go_up(&item, &line)
{
	if(line > 0) {
		g_line_item[line] = item;
		if(g_line_item[line - 1] > -1) {
			line--;
			item = g_line_item[line];
			return 1;
		}
	}

	return 0;
}

/* @line 479 */
go_down(&item, &line)
{
	if(line < 1) {
		g_line_item[line] = item; // also over the -1 of a line with nothing open: go_up comes back to it
		if(g_line_item[line + 1] > -1) {
			line++;
			item = g_line_item[line];
			return 1;
		}
	}
	return 0;
}

// 0 when there is nothing open
/* @line 492 */
go_right(&item, line)
{
	new next = item;
	switch(line) {
		case LINE_IMAGES:
		{
			next = clamp(next + 1, 0, g_image_count - 1);
			while(g_image_closed[next] == 1) {
				if(0 == next || next == g_image_count - 1) { return 0; }
				next = clamp(next + 1, 0, g_image_count - 1);
			}
			item = next;
		}
		case LINE_MOVIES:
		{
			next = clamp(next + 1, 0, g_movie_count - 1);
			while(g_movie_closed[next] == 1) {
				if(0 == next || next == g_movie_count - 1) { return 0; }
				next = clamp(next + 1, 0, g_movie_count - 1);
			}
			item = next;
		}
	}
	return 1;
}

/* @line 518 */
go_left(&item, line)
{
	new next = item;
	switch(line) {
		case LINE_IMAGES:
		{
			next = clamp(next - 1, 0, g_image_count - 1);
			while(g_image_closed[next] == 1) {
				if(0 == next || next == g_image_count - 1) { return 0; }
				next = clamp(next - 1, 0, g_image_count - 1);
			}
			item = next;
		}
		case LINE_MOVIES:
		{
			next = clamp(next - 1, 0, g_movie_count - 1);
			while(g_movie_closed[next] == 1) {
				if(0 == next || next == g_movie_count - 1) { return 0; }
				next = clamp(next - 1, 0, g_movie_count - 1);
			}
			item = next;
		}
	}

	return 1;
}

// Only the movies go through the server
/* @line 546 */
ask_download(node, id[], is_movie)
{
	SetSystemParam(SYS_PADHELP, 0);

	if(is_movie == 1) {
		if(0 == enter_server(node, g_focus)) { return; }

	}
	get_tag_attr("TEXT", "dldtext", "value", g_text, 256);
	if(strlen(g_text)) { // "|" is a new line
		for(new i; i < strlen(g_text); i++) {
			if(g_text{i} == '|') {
				g_text{i} = '\n';
			}
		}
	}


	if(0 == ask_yes_no(node, g_text, "はい", "いいえ", 515.0, 260.0)) {
		new element = domFindTag(domRoot(), "Download", id, 0);
		if(is_movie == 1) {
			if(0 == start_download(node, g_focus)) { return; }

		}
		Destroy(node);
		while(IsValidObject(node) == 1) // until it is gone
		{
		}






		open_download(element);
	}
}

// 0 is yes
/* @line 585 */
ask_yes_no(parent, text[], yes[], no[], Float:w, Float:h)
{
	new arg[256];
	sprintf(arg, "msg=%s;yes=%s;no=%s", text, yes, no);

	new box = CreateNull(Disp2D(parent));
	SetPos(box, 320.0, 224.0, 0.0, 0);
	AttachScript(box, _, "confirm_yesno", arg);
	SetPubVar(box, "manager", parent);
	SetPubVar(box, "focus", g_focus);

	SetPubVar(box, "select", 1);
	SetPubVar(box, "width", w);
	SetPubVar(box, "height", h);

	while(SCRIPT_FINISHED != ScriptState(box)) { sleep; }
	new answer = GetPubVar(box, "select");

	Destroy(box);

	if(answer == -1) { answer = 1; }

	return answer;
}
