// set_chara.bnx: Small 2.1.0, sc -d1 -t0 -\ -C+ -P+ -;+ KIT=8
// The character next to the menu, another one for each menu

#include <bn>
#include "jump.inc"

const PART_MAX = 2;
const TRY_MAX = 10;

public root; // not read
public chg_flg; // another menu
public hide_idx; // number of a hidden character, -1 none; -2, never set, ends it
public Float:rot_time = 500.0;
public tag_parent; // the menu
public tag_now; // the item
new g_text[256];
new g_halves[PART_MAX]; // left and right

// The one asked for, the special one of the season, or one at random
/* @line 27 */
show_character(in_season, has_special, chara)
{
	new dir[256];
	new ext[4];
	new element;
	new list;
	// Number of a hidden one
	if(hide_idx >= 0)
	{
		sprintf(g_text, "%d", hide_idx);
		element = domFindTag(chara, "IMG", in_season ? "hide_spc" : "hide", 0);
		element = domFindTag(element, "DATA", g_text, 0);
		domGetData(element, "src", g_text, 256);
	} else if(has_special) // the one of the season
	{
		element = domFindTag(chara, "IMG", "special", 0);
		domGetData(element, "src", g_text, 256);
	}
	else {
		new number;
		new choice;
		new total;
		new kinds;

		if(domGetData(chara, in_season ? "dir_spc" : "dir", g_text, 256)) { sprintf(dir, "%s", g_text); }
		if(domGetData(chara, "file", g_text, 256)) { sprintf(ext, "%s", g_text); }
		if(domGetData(chara, "kind", g_text, 256)) { kinds = atoi(g_text); }
		if(kinds > 0)
		{
			list = domFindTag(chara, "IMG", "random", 0);
			element = domFirstChild(list, "DATA");
			for(new i; i < kinds; i++) {
				if(domGetData(element, "num", g_text, 256)) { total = total + atoi(g_text); }
				element = domNext(element, "DATA");
			}
			choice = random(total + 1);
			if(choice == total)
			{
				element = domLastChild(list, "DATA");
				if(domGetData(element, "num", g_text, 256)) { number = atoi(g_text); }
				if(domGetData(element, "name", g_text, 256)) { sprintf(dir, "%s%s", dir, g_text); }
				number = random(number);
				number++;
				sprintf(g_text, "%s%02d.%s", dir, number, ext);
			}
			else {
				while(0 == number) {
					choice = random(kinds);
					sprintf(g_text, "%d", choice);
					element = domFindTag(list, "DATA", g_text, 0);
					if(domGetData(element, "num", g_text, 256)) { number = atoi(g_text); }
				}
				if(domGetData(element, "name", g_text, 256)) { sprintf(dir, "%s%s", dir, g_text); }
				number = random(number);
				number++;
				sprintf(g_text, "%s%02d.%s", dir, number, ext);
			}
		}
	}
	for(new i; i < PART_MAX; i++) {
		AnimColor(g_halves[i], 0.75, 0.75, 0.75, 0.0, rot_time / 2.0, 0.0, ANIM_FUNC_ANGULER);
	}

	new tries;
	for(tries = 0; tries < TRY_MAX; tries++) {
		imgDecStart(g_text, 0, 0, -1, 100, 1);
		if(wait_image_decode() == IMG_DONE) {
			break;
		}
		sleep;
	}
	if(tries == TRY_MAX) {
		run_msgbox(MSGBOX_ERROR, "イメージの読込みに失敗しました。", "", "", 0);
		return;
	}

	while(AnimGetState(g_halves[0], ANIM_COLOR)) { sleep; }

	for(new i; i < PART_MAX; i++) {
		imgTrimStart(imgWidth() / 2 * i, 0, imgWidth() / 2, imgHeight());
		if(wait_image_trim() == IMG_DONE) {
			if(has_special && hide_idx < 0) {
				SetOptionF(g_halves[i], TAG("ZOFS"), 2.0);
			} else {
				SetOptionF(g_halves[i], TAG("ZOFS"), -1000.0);
			}
			SetTexture(g_halves[i], imgTexID(), 0, -1);
			AnimColor(g_halves[i], 0.75, 0.75, 0.75, 1.0, rot_time, 0.0, ANIM_FUNC_ANGULER);
		}
	}
}

/* @line 122 */
public main()
{
	new icon;
	new character;
	new in_season;
	new has_special;
	new hidden;
	new Float:pos[2];
	new element;
	new chara;


	chara = domFindTag(domRoot(), "DATA", "char", 0);
	if(domGetData(chara, "posX", g_text, 256)) { pos[0] = atof(g_text); }
	if(domGetData(chara, "posY", g_text, 256)) { pos[1] = atof(g_text); }
	for(new i; i < PART_MAX; i++) {
		g_halves[i] = CreatePlane(Self());
		SetColor(g_halves[i], 0.75, 0.75, 0.75, 0.0);
		SetRot(g_halves[i], 0.0, 0.0, 0.0, 0, 0);
		SetOptionF(g_halves[i], TAG("ZOFS"), -1000.0);
		SetScale(g_halves[i], float(160), float(328), 1.0);
	}
	SetPos(g_halves[0], pos[0] - float(80), pos[1], 0.0, 0);
	SetPos(g_halves[1], pos[0] + float(80), pos[1], 0.0, 0);


	element = domFindTag(domRoot(), "DATE", "special", 0);
	if(is_in_period(element) == 1) {
		in_season = 1;
		element = domFindTag(chara, "IMG", "special", 0);
		if(0 != element) {
			has_special = 1;
		}
	}


	for(;;)
	{
		new msg, a;

		if(RecvMessage(msg, a)) {
			if(msg == TAG("RUN") && a == TAG("STP")) {
				break;
			} else if(msg == TAG("SET"))
			{
				if(chg_flg == 1)
				{
					if(hide_idx >= 0)
					{
						show_character(in_season, has_special, chara);
						icon = 0;
						character = 1;
						hidden = 1;
					}

					else if(domGetData(tag_parent, "icon", g_text, 256)) {
						if(in_season) {
							domGetData(tag_parent, "icon_spc", g_text, 256);
						}
						for(new i; i < PART_MAX; i++) {
							AnimColor(g_halves[i], 0.75, 0.75, 0.75, 0.0, rot_time, 0.0, ANIM_FUNC_ANGULER);
						}
						do {
							imgDecStart(g_text, 0, 0, -1, 100, 1);
							sleep;
						} while(IMG_DONE != wait_image_decode());

						if(domGetData(tag_now, "icon_no", g_text, 256)) {
							for(new j; j < PART_MAX; j++) {
								imgTrimStart(atoi(g_text) * 320 + j * 160, 0, 160, 328);
								if(wait_image_trim() == IMG_DONE) {
									while(AnimGetState(g_halves[j], ANIM_COLOR)) { sleep; }
									SetOptionF(g_halves[j], TAG("ZOFS"), -1000.0);
									SetTexture(g_halves[j], imgTexID(), 0, -1);
									AnimColor(g_halves[j], 0.75, 0.75, 0.75, 1.0, rot_time, 0.0, ANIM_FUNC_ANGULER);
								}
							}
						}
						character = 0;
						icon = 1;
						hidden = 0;
					} else {
						if(0 == character)
						{
							show_character(in_season, has_special, chara);
							icon = 0;
							character = 1;
						}

						if(hidden && hide_idx == -2)
						{
							show_character(in_season, has_special, chara);
							icon = 0;
							character = 1;
							hidden = 0;
						}
					}
				}
				else if(icon) {
					for(new i; i < PART_MAX; i++) {
						SetColor(g_halves[i], 0.75, 0.75, 0.75, 0.0);
					}
					if(domGetData(tag_now, "icon_no", g_text, 256)) {
						for(new j; j < PART_MAX; j++) {
							imgTrimStart(atoi(g_text) * 320 + j * 160, 0, 160, 328);
							if(wait_image_trim() == IMG_DONE) {
								SetTexture(g_halves[j], imgTexID(), 0, -1);
								AnimColor(g_halves[j], 0.75, 0.75, 0.75, 1.0, rot_time, 0.0, ANIM_FUNC_ANGULER);
							}
						}
					}
				}
			}
		}
		sleep;
	}

	for(new i; i < PART_MAX; i++) {
		AnimColor(g_halves[i], 0.75, 0.75, 0.75, 0.0, 2000.0, 0.0, ANIM_FUNC_ANGULER);
	}

	Abort(Self());
}
