// venus/input.bnx: Small 1.8.4, sc -d1 -t0 -\ -C+ -P+ -;+ KIT=5
// The fortune teller of Venus & Braves: birthday, blood type and five questions

#include <bn>
#include "focus.inc"
#include "venus_server.inc"
/* @files 1 */
#include "venus_sound.inc"

const TILE_MAX = 48;
const RADIO_MAX = 3;
const QUIZ_MAX = 5;

const VALUE_MAX = 4; // year, month, day, blood type
const VALUE_BLOOD = 3;
const YEAR_MIN = 1900;
const YEAR_MAX = 2010;

const PAGE_BIRTHDAY = 0;
const PAGE_BLOOD = 1;
const PAGE_QUIZ = 2;
const PAGE_QUIZ_LAST = 6;
const PAGE_SEND = 7;

new g_focus;
new g_text[256]; // for the attributes
new g_x_text[8];
new g_y_text[8];

/* @line 25 */
main()
{
	load_background("bg", -1);


	new node = CreateNull(Disp2D(0));
	SetPos(node, 0.0, 0.0, 0.0, 0);
	SetScale(node, 1.0, 1.0, 1.0);


	new camera = Camera(0);
	SetPos(camera, 0.0, 0.0, 300.0, 0);
	LookAt(camera, Scene(0), 0.0, 0.0, 0.0, 0, 0.0, 0.0, 0.0);

	SetSystemParam(SYS_PADHELP, 0);

	// A pattern behind everything
	if(get_tag_attr("IMG", "back", "src", g_text, 256))
	{
		imgDecStart(g_text, 0, 0, -1, 100, 0);
		wait_image_decode();
		new tiles[TILE_MAX];
		for(new i; i < TILE_MAX; i++) {
			tiles[i] = CreatePlane(node);
			SetPos(tiles[i], float(i % 8 * 80 + 40), float(i / 8 * 80 + 40), 0.0, 0);
			SetColor(tiles[i], 0.0, 0.0, 0.0, 1.0);
			SetOptionI(tiles[i], TAG("ZSRT"), ZSORT_BACKGROUND);
			SetTexture(tiles[i], imgTexID(), 0);
			SetScale(tiles[i], 80.0, 80.0, 1.0);
			AnimColor(tiles[i], 1.0, 1.0, 1.0, 1.0, 1000.0, 0.0, ANIM_FUNC_LINEAR);
		}
	}


	new paper;
	paper = CreatePlane(node);
	SetPos(paper, 320.0, 224.0, 0.0, 0);
	SetColor(paper, 0.984 * 0.75, 0.91 * 0.75, 0.784 * 0.75, 0.0);
	SetScale(paper, 640.0, 328.0, 1.0);
	SetOptionF(paper, TAG("ZOFS"), -1000.0);


	new title;
	if(get_tag_attr("IMG", "title", "src", g_text, 256)) {
		imgDecStart(g_text, 0, 0, -1, 100, 0);
		title = CreatePlane(node);
		get_tag_attr("IMG", "title", "posX", g_x_text, 8);
		get_tag_attr("IMG", "title", "posY", g_y_text, 8);
		SetPos(title, atof(g_x_text), atof(g_y_text), 0.0, 0);
		SetColor(title, 0.75, 0.75, 0.75, 0.0);
		wait_image_decode();
		SetTexture(title, imgTexID(), 0);
		SetScale(title, float(imgTexOrgWidth()), float(imgTexOrgHeight()), 1.0);
		SetOptionF(title, TAG("ZOFS"), 0.0);
	}

	AnimColor(paper, 0.984 * 0.75, 0.91 * 0.75, 0.784 * 0.75, 1.0, 200.0, 0.0, ANIM_FUNC_LINEAR);
	AnimColor(title, 0.75, 0.75, 0.75, 1.0, 1000.0, 200.0, ANIM_FUNC_LINEAR);


	load_sounds();


	new left;
	if(get_tag_attr("TEXT", "left", "text", g_text, 256)) { // the arrows
		left = CreateLabel(node);
		get_tag_attr("TEXT", "left", "posX", g_x_text, 8);
		get_tag_attr("TEXT", "left", "posY", g_y_text, 8);
		SetRot(left, 0.0, 0.0, 0.5 * g_pi, 0, 0);
		SetPos(left, atof(g_x_text), atof(g_y_text), 0.0, 0);
		SetColor(left, 0.0, 0.0, 0.0, 0.0);
		SetLocalScale(left, 1.25, 0.74, 1.0);
		SetOptionS(left, TAG("UTF8"), g_text);
		SetOptionF(left, TAG("ZOFS"), 1.0);
		SetOptionI(left, TAG("FSIZ"), 15);
		SetOptionI(left, TAG("HALN"), ALIGN_CENTER);
		SetOptionI(left, TAG("VALN"), ALIGN_CENTER);
	}


	new right;
	if(get_tag_attr("TEXT", "right", "text", g_text, 256)) {
		right = CreateLabel(node);
		get_tag_attr("TEXT", "right", "posX", g_x_text, 8);
		get_tag_attr("TEXT", "right", "posY", g_y_text, 8);
		SetRot(right, 0.0, 0.0, 0.5 * g_pi, 0, 0);
		SetPos(right, atof(g_x_text), atof(g_y_text), 0.0, 0);
		SetColor(right, 0.0, 0.0, 0.0, 0.0);
		SetLocalScale(right, 1.25, 0.74, 1.0);
		SetOptionS(right, TAG("UTF8"), g_text);
		SetOptionF(right, TAG("ZOFS"), 1.0);
		SetOptionI(right, TAG("FSIZ"), 15);
		SetOptionI(right, TAG("HALN"), ALIGN_CENTER);
		SetOptionI(right, TAG("VALN"), ALIGN_CENTER);
	}

	new labels[VALUE_MAX];
	new frames[VALUE_MAX];
	for(new i; i < VALUE_MAX; i++) {
		labels[i] = CreateLabel(node);
		get_group_tag_attr("TEXT", "updown", i, "posX", g_x_text, 8);
		get_group_tag_attr("TEXT", "updown", i, "posY", g_y_text, 8);
		SetPos(labels[i], atof(g_x_text), atof(g_y_text), 0.0, 0);
		SetColor(labels[i], 0.0, 0.0, 0.0, 0.0);
		SetOptionF(labels[i], TAG("ZOFS"), 1.0);
		SetOptionI(labels[i], TAG("FSIZ"), 20);
		SetOptionI(labels[i], TAG("HALN"), ALIGN_CENTER);
		SetOptionI(labels[i], TAG("VALN"), ALIGN_CENTER);
		frames[i] = CreatePlane(node);
		SetPos(frames[i], atof(g_x_text), atof(g_y_text), 0.0, 0);
		SetColor(frames[i], 0.0, 0.0, 0.0, 0.0);
		get_group_tag_attr("TEXT", "updown", i, "scaleX", g_x_text, 8);
		get_group_tag_attr("TEXT", "updown", i, "scaleY", g_y_text, 8);
		SetScale(frames[i], atof(g_x_text), atof(g_y_text), 1.0);
	}

	new up;
	up = CreateLabel(node);
	SetPos(up, 320.0, 294.0, 0.0, 0);
	SetColor(up, 0.0, 0.0, 0.0, 0.0);
	SetLocalScale(up, 1.25, 0.74, 1.0);
	SetOptionS(up, TAG("UTF8"), "▲");
	SetOptionF(up, TAG("ZOFS"), 1.0);
	SetOptionI(up, TAG("FSIZ"), 15);
	SetOptionI(up, TAG("HALN"), ALIGN_CENTER);
	SetOptionI(up, TAG("VALN"), ALIGN_CENTER);
	Hide(up);
	new down;
	down = CreateLabel(node);
	SetPos(down, 320.0, 334.0, 0.0, 0);
	SetColor(down, 0.0, 0.0, 0.0, 0.0);
	SetLocalScale(down, 1.25, 0.74, 1.0);
	SetOptionS(down, TAG("UTF8"), "▼");
	SetOptionF(down, TAG("ZOFS"), 1.0);
	SetOptionI(down, TAG("FSIZ"), 15);
	SetOptionI(down, TAG("HALN"), ALIGN_CENTER);
	SetOptionI(down, TAG("VALN"), ALIGN_CENTER);
	Hide(down);


	new radio_tex[2];
	for(new i; i < 2; i++) {
		if(get_group_tag_attr("IMG", "button", i, "src", g_text, 256)) { // of the radio buttons: off and on
			imgDecStart(g_text, 0, 0, -1, 100, 0);
			if(wait_image_decode() == IMG_DONE) {
				radio_tex[i] = imgTexID();
				imgKeepTex(radio_tex[i]);
			}
		}
	}
	new radios[RADIO_MAX];
	for(new i; i < RADIO_MAX; i++) {
		radios[i] = CreatePlane(node);
		get_group_tag_attr("TEXT", "radio", i, "posX", g_x_text, 8);
		get_group_tag_attr("TEXT", "radio", i, "posY", g_y_text, 8);
		SetColor(radios[i], 0.75, 0.75, 0.75, 0.0);
		SetTexture(radios[i], radio_tex[0], 0);
		SetScale(radios[i], float(imgTexOrgWidth()), float(imgTexOrgHeight()), 1.0);
		SetOptionF(radios[i], TAG("ZOFS"), 1.0);
		SetPos(radios[i], atof(g_x_text), atof(g_y_text), 0.0, 0);
		SetRot(radios[i], 0.0, 0.0, 0.25 * g_pi, 0, 0);
	}


	new year = 1980;
	new month = 1;
	new day = 1;
	new blood;
	new answers[QUIZ_MAX] = {2, 2, 2, 2, 2};
	if(GetCookie("namco_venus_uranai", g_text, 256)) // of the last time: YYYYMMDD, blood type, five answers
	{
		year = clamp(read_number(g_text, 0, 4), YEAR_MIN, YEAR_MAX);
		month = clamp(read_number(g_text, 4, 2), 1, 12);
		day = clamp(read_number(g_text, 6, 2), 1, 31);
		blood = clamp(read_number(g_text, 8, 1), 0, 3);
		answers[0] = clamp(read_number(g_text, 9, 1), 0, 2);
		answers[1] = clamp(read_number(g_text, 10, 1), 0, 2);
		answers[2] = clamp(read_number(g_text, 11, 1), 0, 2);
		answers[3] = clamp(read_number(g_text, 12, 1), 0, 2);
		answers[4] = clamp(read_number(g_text, 13, 1), 0, 2);
	}
	static blood_types[4][] = {"A型", "B型", "O型", "AB型"};
	static scores[QUIZ_MAX][] = {{0, 2, 1}, {2, 0, 1}, {0, 2, 1}, {0, 2, 1}, {0, 2, 1}}; // of each answer


	get_tag_attr("IMG", "focus", "src", g_text, 256);
	g_focus = create_focus("focus", g_text, 1.0);
	SetOptionI(g_focus, TAG("ZSRT"), ZSORT_OVERLAY);
	set_focus(g_focus, 0, 0, 0.5, 60.0, 60.0, 1);

	new question;
	new last_question = -1;
	new question_max = PAGE_SEND;
	new picture;

	new cursor;

	for(;;)
	{
		new msg, a, b, c;
		new pressed;
		PadState(_, pressed);
		// Back
		if(pressed & PAD_CROSS)
		{

			play_se(SE_ITEM_CANCEL);

			SetSystemParam(SYS_PADHELP, 0);
			set_focus(g_focus, 0, 0, 0.5, 60.0, 60.0, 1);

			sprintf(g_text, "namco_venus_uranai=%04d%02d%02d%d%d%d%d%d%d", year, month, day, blood, answers[0],
					answers[1], answers[2], answers[3], answers[4]);


			SetCookie(g_text);

			new curtain = CreatePlane(Disp2D(0));
			SetPos(curtain, 320.0, 224.0, 0.0, 0);
			SetColor(curtain, 0.0, 0.0, 0.0, 0.0);
			SetScale(curtain, 640.0, 448.0, 1.0);
			SetOptionI(curtain, TAG("ZSRT"), ZSORT_OVERLAY);
			AnimColor(curtain, 0.0, 0.0, 0.0, 1.0, 500.0, 0.0, ANIM_FUNC_LINEAR);

			wait_ms(500);
			Destroy(node);
			get_tag_attr("LINK", "back", "href", g_text, 256);
			xmlLoadStart(g_text, _, _, XMLLOAD_MAIN);
			wait_xml_load();
			Destroy(Self());
		}
		// The next value, or the next page
		if(pressed & PAD_CIRCLE)
		{
			switch(question) {
				case PAGE_BIRTHDAY:
				{
					play_se(SE_ITEM_DECIDE);

					set_focus(g_focus, 0, 0, 0.5, 60.0, 60.0, 1);
					sleep;
					set_focus(g_focus, frames[cursor], 0, 0.5, 60.0, 60.0, 1);
					wait_ms(200);


					if(cursor < 2) {
						cursor++;
						set_focus(g_focus, frames[cursor], 0, 0.5, 60.0, 60.0, 1);
						new Float:x, Float:y;
						GetPos(frames[cursor], x, y, _, 0);
						AnimMoveLine(up, x, y - 20.0, 0.0, 200.0, 0.0, ANIM_FUNC_ANGULER);
						AnimMoveLine(down, x, 20.0 + y, 0.0, 200.0, 0.0, ANIM_FUNC_ANGULER);
					} else {
						cursor = 0;
						question = clamp(question + 1, 0, question_max);
						set_focus(g_focus, 0, 0, 0.5, 60.0, 60.0, 1);
					}
					Show(left);
				}
				case PAGE_BLOOD:
				{
					play_se(SE_ITEM_DECIDE);

					set_focus(g_focus, 0, 0, 0.5, 60.0, 60.0, 1);
					sleep;
					set_focus(g_focus, frames[VALUE_BLOOD], 0, 0.5, 60.0, 60.0, 1);
					wait_ms(200);
					cursor = 0;
					question = clamp(question + 1, 0, question_max);
					set_focus(g_focus, 0, 0, 0.5, 60.0, 60.0, 1);
				}
				case PAGE_QUIZ .. PAGE_QUIZ_LAST:
				{

					play_se(SE_ITEM_DECIDE);

					SetTexture(radios[answers[question - PAGE_QUIZ]], radio_tex[0], 0);
					answers[question - PAGE_QUIZ] = cursor;
					SetTexture(radios[cursor], radio_tex[1], 0);
					set_focus(g_focus, 0, 0, 0.5, 60.0, 60.0, 1);
					sleep;
					set_focus(g_focus, radios[cursor], 0, 0.5, 60.0, 60.0, 1);
					wait_ms(200);
					cursor = 0;
					question = clamp(question + 1, 0, question_max);
				}
				case PAGE_SEND:
				{

					play_se(SE_ITEM_DECIDE);

					set_focus(g_focus, 0, 0, 0.5, 60.0, 60.0, 1);
					sleep;
					set_focus(g_focus, picture, 0, 0.5, 60.0, 60.0, 1);
					SetSystemParam(SYS_PADHELP, 0);

					sprintf(g_text, "namco_venus_uranai=%04d%02d%02d%d%d%d%d%d%d", year, month, day, blood,
							answers[0], answers[1], answers[2], answers[3], answers[4]);


					SetCookie(g_text);

					new curtain = CreatePlane(Disp2D(0));
					SetPos(curtain, 320.0, 224.0, 0.0, 0);
					SetColor(curtain, 0.0, 0.0, 0.0, 0.0);
					SetScale(curtain, 640.0, 448.0, 1.0);
					SetOptionI(curtain, TAG("ZSRT"), ZSORT_OVERLAY);
					AnimColor(curtain, 0.0, 0.0, 0.0, 1.0, 500.0, 0.0, ANIM_FUNC_LINEAR);

					wait_ms(100);
					set_focus(g_focus, 0, 0, 0.5, 60.0, 60.0, 1);
					wait_ms(400);
					Destroy(node);


					get_tag_attr("LINK", "submit", "href", g_text, 256);
					new post[256];
					sprintf(post, "b_year=%d&b_month=%d&b_day=%d&b_type=%d&q0=%d&q1=%d&q2=%d&q3=%d&q4=%d", year,
							month, day, blood, scores[0][answers[0]], scores[1][answers[1]],
							scores[2][answers[2]], scores[3][answers[3]], scores[4][answers[4]]);





					xmlLoadSetPost(post, 1); // nothing to escape
					xmlLoadStart(g_text, _, _, XMLLOAD_MAIN);
					wait_xml_load();
					Destroy(Self());
				}
			}
		}
		// The one before
		if(pressed & PAD_LEFT)
		{

			if(question || cursor) {
				play_se(SE_ITEM_MOVE);
			}

			switch(question) {
				case PAGE_BIRTHDAY: {
					if(cursor) {
						cursor--;
						set_focus(g_focus, frames[cursor], 0, 0.5, 60.0, 60.0, 1);
						new Float:x, Float:y;
						GetPos(frames[cursor], x, y, _, 0);
						AnimMoveLine(up, x, y - 20.0, 0.0, 200.0, 0.0, ANIM_FUNC_ANGULER);
						AnimMoveLine(down, x, 20.0 + y, 0.0, 200.0, 0.0, ANIM_FUNC_ANGULER);
					}
					if(0 == cursor)
						Hide(left);
				}

				case PAGE_BLOOD: {
					cursor = 2;
					question = clamp(question - 1, 0, question_max);
					set_focus(g_focus, 0, 0, 0.5, 60.0, 60.0, 1); }

				case PAGE_QUIZ .. PAGE_QUIZ_LAST: {
					if(cursor) {
						cursor--;
						set_focus(g_focus, radios[cursor], 0, 0.5, 60.0, 60.0, 1);
					} else {
						cursor = 2;
						question = clamp(question - 1, 0, question_max);
						set_focus(g_focus, 0, 0, 0.5, 60.0, 60.0, 1); }
				}

				case PAGE_SEND: {
					cursor = 2;
					question = clamp(question - 1, 0, question_max);
				}
			}
		}
		// The next one
		if(pressed & PAD_RIGHT)
		{

			if(question != question_max) {
				play_se(SE_ITEM_MOVE);
			}

			switch(question) {
				case PAGE_BIRTHDAY: {
					if(cursor < 2) {
						cursor++;
						set_focus(g_focus, frames[cursor], 0, 0.5, 60.0, 60.0, 1);
						new Float:x, Float:y;
						GetPos(frames[cursor], x, y, _, 0);
						AnimMoveLine(up, x, y - 20.0, 0.0, 200.0, 0.0, ANIM_FUNC_ANGULER);
						AnimMoveLine(down, x, 20.0 + y, 0.0, 200.0, 0.0, ANIM_FUNC_ANGULER);
					} else {
						cursor = 0;
						question = clamp(question + 1, 0, question_max);
						set_focus(g_focus, 0, 0, 0.5, 60.0, 60.0, 1);
					}
					Show(left); }

				case PAGE_BLOOD: {
					cursor = 0;
					question = clamp(question + 1, 0, question_max);
					set_focus(g_focus, 0, 0, 0.5, 60.0, 60.0, 1); }

				case PAGE_QUIZ .. PAGE_QUIZ_LAST: {
					if(cursor < 2) {
						cursor++;
						set_focus(g_focus, radios[cursor], 0, 0.5, 60.0, 60.0, 1);
					} else {
						cursor = 0;
						question = clamp(question + 1, 0, question_max);
						set_focus(g_focus, 0, 0, 0.5, 60.0, 60.0, 1);
					}
				}
			}
		}
		// A page
		if(pressed & PAD_L1)
		{

			if(question)
			{
				question = clamp(question - 1, 0, question_max);
				set_focus(g_focus, 0, 0, 0.5, 60.0, 60.0, 1);
			}
		}
		if(pressed & PAD_R1)
		{

			if(PAGE_SEND != question)
			{
				question = clamp(question + 1, 0, question_max);
				set_focus(g_focus, 0, 0, 0.5, 60.0, 60.0, 1);
			}
		}

		PadState(_, _, _, pressed);
		// The value goes down
		if(pressed & PAD_DOWN)
		{
			switch(question)
			{
				case PAGE_BIRTHDAY:
				{
					play_se(SE_VALUE);

					if(0 == cursor)
					{
						year--;
						if(year < YEAR_MIN) { year = YEAR_MAX; }
					}
					if(cursor == 1)
					{
						month--;
						if(month < 1) { month = 12; }
					}
					if(cursor == 2)
					{
						day--;
						if(day < 1) { day = 31; }

					}
					day = clamp(day, 1, get_month_days(year, month));

					sprintf(g_text, "%d年", year);
					SetOptionS(labels[0], TAG("UTF8"), g_text);
					sprintf(g_text, "%d月", month);
					SetOptionS(labels[1], TAG("UTF8"), g_text);
					sprintf(g_text, "%d日", day);
					SetOptionS(labels[2], TAG("UTF8"), g_text);
					set_focus(g_focus, 0, 0, 0.5, 60.0, 60.0, 1);
					sleep;
					set_focus(g_focus, frames[cursor], 0, 0.5, 60.0, 60.0, 1);
				}
				case PAGE_BLOOD:
				{

					play_se(SE_VALUE);

					blood = blood + 3 & 3;

					SetOptionS(labels[VALUE_BLOOD], TAG("UTF8"), blood_types[blood]);
					set_focus(g_focus, 0, 0, 0.5, 60.0, 60.0, 1);
					sleep;
					set_focus(g_focus, frames[VALUE_BLOOD], 0, 0.5, 60.0, 60.0, 1);
				}
			}
		}
		// The value goes up
		if(pressed & PAD_UP)
		{
			switch(question)
			{
				case PAGE_BIRTHDAY:
				{
					play_se(SE_VALUE);

					if(0 == cursor)
					{
						year++;
						if(year > YEAR_MAX) { year = YEAR_MIN; }
					}
					if(cursor == 1)
					{
						month++;
						if(month > 12) { month = 1; }
					}
					if(cursor == 2)
					{
						day++;
						if(day > get_month_days(year, month)) { day = 1; }

					}
					day = clamp(day, 1, get_month_days(year, month));

					sprintf(g_text, "%d年", year);
					SetOptionS(labels[0], TAG("UTF8"), g_text);
					sprintf(g_text, "%d月", month);
					SetOptionS(labels[1], TAG("UTF8"), g_text);
					sprintf(g_text, "%d日", day);
					SetOptionS(labels[2], TAG("UTF8"), g_text);
					set_focus(g_focus, 0, 0, 0.5, 60.0, 60.0, 1);
					sleep;
					set_focus(g_focus, frames[cursor], 0, 0.5, 60.0, 60.0, 1);
				}
				case PAGE_BLOOD:
				{

					play_se(SE_VALUE);

					blood = blood + 1 & 3;

					SetOptionS(labels[VALUE_BLOOD], TAG("UTF8"), blood_types[blood]);
					set_focus(g_focus, 0, 0, 0.5, 60.0, 60.0, 1);
					sleep;
					set_focus(g_focus, frames[VALUE_BLOOD], 0, 0.5, 60.0, 60.0, 1);
				}
			}
		}

		// Another page
		if(last_question != question) {
			SetSystemParam(SYS_PADHELP, 0);

			// The old one goes away
			switch(last_question) {
				case PAGE_BIRTHDAY:
				{
					AnimColor(labels[0], 0.0, 0.0, 0.0, 0.0, 200.0, 0.0, ANIM_FUNC_LINEAR);
					AnimColor(labels[1], 0.0, 0.0, 0.0, 0.0, 200.0, 0.0, ANIM_FUNC_LINEAR);
					AnimColor(labels[2], 0.0, 0.0, 0.0, 0.0, 200.0, 0.0, ANIM_FUNC_LINEAR);
					Hide(up); Hide(down);
					set_focus(g_focus, 0, 0, 0.5, 60.0, 60.0, 1);
				}
				case PAGE_BLOOD:
				{
					AnimColor(labels[VALUE_BLOOD], 0.0, 0.0, 0.0, 0.0, 200.0, 0.0, ANIM_FUNC_LINEAR);
					Hide(up); Hide(down);
					set_focus(g_focus, 0, 0, 0.5, 60.0, 60.0, 1);
				}
				case PAGE_QUIZ .. PAGE_QUIZ_LAST:
				{
					for(new j; j < RADIO_MAX; j++) {
						AnimColor(radios[j], 0.75, 0.75, 0.75, 0.0, 200.0, 0.0, ANIM_FUNC_LINEAR);
					}
					set_focus(g_focus, 0, 0, 0.5, 60.0, 60.0, 1);
				}
				case PAGE_SEND:
				{
					set_focus(g_focus, 0, 0, 0.5, 60.0, 60.0, 1);
				}
			}


			if(picture) {
				AnimColor(picture, 0.75, 0.75, 0.75, 0.0, 200.0, 0.0, ANIM_FUNC_LINEAR);
				TimerDie(picture, 12);
			}
			if(get_group_tag_attr("IMG", "question", question, "src", g_text, 256)) {
				imgDecStart(g_text, 0, 0, -1, 100, 0);
				picture = CreatePlane(node);
				get_group_tag_attr("IMG", "question", question, "posX", g_x_text, 8);
				get_group_tag_attr("IMG", "question", question, "posY", g_y_text, 8);
				SetColor(picture, 0.75, 0.75, 0.75, 0.0);
				wait_image_decode();
				SetTexture(picture, imgTexID(), 0);
				SetScale(picture, float(imgTexOrgWidth()), float(imgTexOrgHeight()), 1.0);
				SetOptionF(picture, TAG("ZOFS"), 0.0);
				AnimColor(picture, 0.75, 0.75, 0.75, 1.0, 300.0, 0.0, ANIM_FUNC_LINEAR);
				if(last_question < question) {
					SetPos(picture, 320.0 + atof(g_x_text), atof(g_y_text), 0.0, 0);
				} else {
					SetPos(picture, atof(g_x_text) - 320.0, atof(g_y_text), 0.0, 0);
				}
				AnimMoveLine(picture, atof(g_x_text), atof(g_y_text), 0.0, 300.0, 0.0, ANIM_FUNC_ANGULER);
			}

			play_se(SE_QUESTION);


			switch(question) {
				case PAGE_BIRTHDAY:
				{
					SetSystemParam(SYS_PADHELP, PADHELP_CIRCLE | PADHELP_CROSS | PADHELP_R1);
					sprintf(g_text, "%d年", year);
					SetOptionS(labels[0], TAG("UTF8"), g_text);
					AnimColor(labels[0], 0.0, 0.0, 0.0, 1.0, 300.0, 0.0, ANIM_FUNC_LINEAR);
					sprintf(g_text, "%d月", month);
					SetOptionS(labels[1], TAG("UTF8"), g_text);
					AnimColor(labels[1], 0.0, 0.0, 0.0, 1.0, 300.0, 0.0, ANIM_FUNC_LINEAR);
					sprintf(g_text, "%d日", day);
					SetOptionS(labels[2], TAG("UTF8"), g_text);
					AnimColor(labels[2], 0.0, 0.0, 0.0, 1.0, 300.0, 0.0, ANIM_FUNC_LINEAR);
					set_focus(g_focus, frames[cursor], 0, 0.5, 60.0, 60.0, 1);
					new Float:x, Float:y;
					GetPos(frames[cursor], x, y, _, 0);
					SetPos(up, x, y - 20.0, 0.0, 0);
					SetPos(down, x, 20.0 + y, 0.0, 0);
					Show(up); Show(down);
				}
				case PAGE_BLOOD:
				{
					SetSystemParam(SYS_PADHELP, PADHELP_CIRCLE | PADHELP_CROSS | PADHELP_L1 | PADHELP_R1);
					SetOptionS(labels[VALUE_BLOOD], TAG("UTF8"), blood_types[blood]);
					AnimColor(labels[VALUE_BLOOD], 0.0, 0.0, 0.0, 1.0, 300.0, 0.0, ANIM_FUNC_LINEAR);
					set_focus(g_focus, frames[VALUE_BLOOD], 0, 0.5, 60.0, 60.0, 1);
					new Float:x, Float:y;
					GetPos(frames[VALUE_BLOOD], x, y, _, 0);
					SetPos(up, x, y - 20.0, 0.0, 0);
					SetPos(down, x, 20.0 + y, 0.0, 0);
					Show(up); Show(down);
				}
				case PAGE_QUIZ .. PAGE_QUIZ_LAST:
				{
					SetSystemParam(SYS_PADHELP, PADHELP_CIRCLE | PADHELP_CROSS | PADHELP_L1 | PADHELP_R1);
					for(new j; j < RADIO_MAX; j++) {
						AnimColor(radios[j], 0.75, 0.75, 0.75, 1.0, 300.0, 0.0, ANIM_FUNC_LINEAR);
						SetTexture(radios[j], radio_tex[answers[question - PAGE_QUIZ] == j ? 1 : 0], 0);
					}
					set_focus(g_focus, radios[cursor], 0, 0.5, 60.0, 60.0, 1);
				}
				case PAGE_SEND:
				{
					SetSystemParam(SYS_PADHELP, PADHELP_CIRCLE | PADHELP_CROSS | PADHELP_L1);
					set_focus(g_focus, picture, 0, 0.5, 60.0, 60.0, 1);
				}
			}

			if(PAGE_BIRTHDAY == question && 0 == cursor) { Hide(left); } else { Show(left); }
			if(question == question_max) { Hide(right); } else { Show(right); }

			last_question = question;
		}


		// The arrows blink
		if(ANIM_DONE == AnimGetState(left, ANIM_COLOR)) {
			new Float:alpha;
			GetColor(left, _, _, _, alpha);
			if(0.25 == alpha) {
				AnimColor(up, 0.0, 0.0, 0.0, 1.0, 1000.0, 0.0, ANIM_FUNC_LINEAR);
				AnimColor(down, 0.0, 0.0, 0.0, 1.0, 1000.0, 0.0, ANIM_FUNC_LINEAR);
				AnimColor(left, 0.0, 0.0, 0.0, 1.0, 1000.0, 0.0, ANIM_FUNC_LINEAR);
				AnimColor(right, 0.0, 0.0, 0.0, 1.0, 1000.0, 0.0, ANIM_FUNC_LINEAR);
			} else {
				AnimColor(up, 0.0, 0.0, 0.0, 0.25, 1000.0, 0.0, ANIM_FUNC_LINEAR);
				AnimColor(down, 0.0, 0.0, 0.0, 0.25, 1000.0, 0.0, ANIM_FUNC_LINEAR);
				AnimColor(left, 0.0, 0.0, 0.0, 0.25, 1000.0, 0.0, ANIM_FUNC_LINEAR);
				AnimColor(right, 0.0, 0.0, 0.0, 0.25, 1000.0, 0.0, ANIM_FUNC_LINEAR);
			}
		}

		while(RecvMessage(msg, a, b, c)) // throw away the messages
		{
		}

		sleep;
	}
}

/* @line 707 */
get_month_days(year, month)
{
	switch(month) {

		case 1, 3, 5, 7, 8, 10, 12: { return 31; }


		case 4, 6, 9, 11: { return 30; }

		case 2: {
			if(0 == year % 400 || (0 == year % 4 && 0 != year % 100))
			{
				return 29;
			}
			return 28;
		}
	}

	return 0;
}

// Digits of the cookie
/* @line 729 */
read_number(text[], start, length)
{
	new number;
	for(new i = start; i < start + length; i++) {
		number = number * 10;
		number = number + (text{i} - '0');
	}
	return number;
}
