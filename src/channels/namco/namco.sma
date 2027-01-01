// namco.bnx: Small 2.1.0, sc -d1 -t0 -\ -C+ -P+ -;+ KIT=8
// The first page: the menus are rings of images that stand on cubes, one in the other

#define WITH_WND_VAR
#include <bn>
#include "jump.inc"
#include "background.inc"
/* @files 1 */
#include "bgm.inc"
/* @files 1 */
#include "telop.inc"
/* @files 1 */

const PART_MAX = 4; // of a wide image
const ITEM_MAX = 10;
const CUBE_MAX = 60;
const DEPTH_MAX = 5; // menus, one in the other

// What an item opens
const NEXT_PAGE = 0;
const NEXT_MENU = 1;
const NEXT_MESSAGE = 2;

const DIR_RIGHT = 1;
const DIR_LEFT = 2;

new g_title; // the text over the page: a line, and more lines
new g_info;
new g_info_plate; // behind them
new g_detail_plate; // the same with the detail of an item
new g_no_music;
new g_detail_shown;
new Float:g_info_pos[2];
new Float:g_detail_pos[2];
new Float:g_info_color[4];
new Float:g_detail_color[4];
new g_next[ITEM_MAX]; // NEXT_* of each item
new Float:g_cube_color[4] = {0.39, 0.39, 0.78, 0.3};
new g_special; // the season: other images
new g_cube_max = CUBE_MAX;
new g_cube_max_two = 46; // with only two items
new g_text[256]; // for the attributes
new g_info_node;
new g_menu; // the DATA element of the menu
new g_item; // the LINK one of the item

#include "season.inc"

// The image behind everything, in four parts
/* @line 61 */
show_page_image(parent)
{
	new plane;
	new id[256];


	if(g_special) {
		sprintf(id, "%s", "ext_page");
	} else {
		sprintf(id, "%s", "page");
	}
	if(get_tag_attr("IMG", id, "src", g_text, 256)) {
		do { // until it comes
			imgDecStart(g_text, 0, 0, -1, 100, 1);
			sleep;
		} while(IMG_DONE != wait_image_decode());

		for(new i; i < PART_MAX; i++) {
			imgTrimStart(i * 160 + 0, 0, 160, 328);
			plane = CreatePlane(parent);

			if(wait_image_trim() == IMG_DONE) {
				SetColor(plane, 0.75, 0.75, 0.75, 1.0);
				SetTexture(plane, imgTexID(), 0, -1);
				SetPos(plane, float(i * 160 + 80), 224.0, 0.0, 0);
				SetScale(plane, float(imgTexOrgWidth()), float(imgTexOrgHeight()), 1.0);
				SetOptionF(plane, TAG("ZOFS"), -1001.0);
			}
		}
	}
}

// One step more, when the last one has ended
/* @line 96 */
spin_cube(cube, restart)
{
	static Float:angle;

	if(ANIM_RUN != AnimGetState(cube, ANIM_ROTATE)) {
		if(0 != restart) {
			angle = -0.5;
		} else {
			angle = angle - 0.5;
		}
		AnimRotate(cube, 0.0, angle, 0.0, 100.0, 0.0, ANIM_FUNC_LINEAR, 0);
	}
}

/* @line 113 */
stop_cube(cube)
{
	AnimRotate(cube, 0.0, 0.0, 0.0, 500.0, 0.0, ANIM_FUNC_ANGULER, 0);
}

/* @line 121 */
create_cube(parent, texture)
{
	new cube;

	if(g_special) {
		cube = create_season_cube(parent, texture);
	} else {
		cube = CreatePrim(parent);
		SetColor(cube, 0.75, 0.75, 0.75, 0.0);
		SetOptionF(cube, TAG("ZOFS"), 100.0);
		SetScale(cube, 20.0, 20.0, 20.0);
		SetOptionI(cube, TAG("TYPE"), PRIM_CUBE);
		SetOptionI(cube, TAG("ALPH"), BLEND_ADD);
		SetTexture(cube, texture, 0, -1);
	}
	return cube;
}

// The script chg_scale: it goes up, and the others come back
/* @line 143 */
wave_cube(node, Float:delay, is_item)
{
	AttachScript(node, _, "chg_scale");
	SetPubVar(node, "delay", delay);
	SetPubVar(node, "flg_itm", is_item);
}

// The title and the text over the page, and their plates
/* @line 153 */
create_info(parent)
{
	new Float:r;
	new Float:g;
	new Float:b;
	new text[256];
	new node;


	node = domFindTag(domRoot(), "TEXT", "info_dtl", 0);
	if(domGetData(node, "posX", g_text, 256)) { g_detail_pos[0] = atof(g_text); }
	if(domGetData(node, "posY", g_text, 256)) { g_detail_pos[1] = atof(g_text); }


	node = domFindTag(domRoot(), "TEXT", "info", 0);
	if(domGetData(node, "posX", g_text, 256)) { g_info_pos[0] = atof(g_text); }
	if(domGetData(node, "posY", g_text, 256)) { g_info_pos[1] = atof(g_text); }
	if(domGetData(node, "r", g_text, 256)) { r = atof(g_text); }
	if(domGetData(node, "g", g_text, 256)) { g = atof(g_text); }
	if(domGetData(node, "b", g_text, 256)) { b = atof(g_text); }
	if(domGetData(node, "title", text, 256)) {
		g_title = create_text(parent, text);
		SetColor(g_title, r, g, b, 0.0);
		SetPos(g_title, g_info_pos[0], g_info_pos[1], 0.0, 0);
	}
	if(domGetData(node, "text", text, 256)) {
		g_info = create_text(parent, text);
		SetColor(g_info, 1.0, 1.0, 1.0, 0.0);
		SetPos(g_info, g_info_pos[0], g_info_pos[1] + float(14), 0.0, 0);
	}
	g_info_node = node;


	node = domFindTag(domRoot(), "OBJ", "info", 0);
	g_info_plate = create_plate(parent, node, 0);

	node = domFindTag(domRoot(), "OBJ", "info_dtl", 0);
	g_detail_plate = create_plate(parent, node, 1);
}

/* @line 196 */
create_text(parent, text[])
{
	new textbox;
	// "|" is a new line
	replace_all(g_text, text, "|", "\n", 256);

	textbox = CreateTextbox(parent);
	SetOptionI(textbox, TAG("TW64"), 400 * 64);
	SetOptionS(textbox, TAG("UTF8"), g_text);
	SetOptionI(textbox, TAG("LS64"), 2 * 64);
	SetOptionI(textbox, TAG("FSIZ"), 14);
	SetOptionI(textbox, TAG("HALN"), ALIGN_LEFT);
	SetOptionF(textbox, TAG("ZOFS"), 11.1);
	SetLocalScale(textbox, 0.933, 0.784, 1.0);

	return textbox;
}

/* @line 217 */
create_plate(parent, node, is_detail)
{
	new plate;
	new Float:x;
	new Float:y;
	new Float:r;
	new Float:g;
	new Float:b;
	new Float:a;

	plate = CreatePlane(parent);
	SetOptionF(plate, TAG("ZOFS"), 11.0);

	if(domGetData(node, "sx", g_text, 256)) { x = atof(g_text); }
	if(domGetData(node, "sy", g_text, 256)) { y = atof(g_text); }
	SetScale(plate, x, y, 1.0);

	if(domGetData(node, "px", g_text, 256)) { x = atof(g_text); }
	if(domGetData(node, "py", g_text, 256)) { y = atof(g_text); }
	SetPos(plate, x, y, 0.0, 0);

	if(domGetData(node, "r", g_text, 256)) { r = atof(g_text); }
	if(domGetData(node, "g", g_text, 256)) { g = atof(g_text); }
	if(domGetData(node, "b", g_text, 256)) { b = atof(g_text); }
	if(domGetData(node, "a", g_text, 256)) { a = atof(g_text); }
	SetColor(plate, r, g, b, 0.0);

	if(0 == is_detail)
	{
		g_info_color[0] = r;
		g_info_color[1] = g;
		g_info_color[2] = b;
		g_info_color[3] = a;
	}
	else {
		g_detail_color[0] = r;
		g_detail_color[1] = g;
		g_detail_color[2] = b;
		g_detail_color[3] = a;
	}

	return plate;
}

// The name of the menu, lying in the middle of the ring
/* @line 264 */
create_title(parent)
{
	new title;


	if(domGetData(g_menu, "title", g_text, 256)) {
		do {
			imgDecStart(g_text, 0, 0, -1, 100, 0);
			sleep;
		} while(IMG_DONE != wait_image_decode());

		title = CreatePlane(parent);
		SetTexture(title, imgTexID(), 0, -1);
		SetScale(title, float(imgTexWidth()), float(imgTexHeight()), 0.0);
		SetOptionF(title, TAG("ZOFS"), 1.0);
		SetRot(title, -0.5 * g_pi, 0.0, 85.0 * g_pi / 180.0, 0, 0); // flat, facing up
		SetColor(title, 0.75, 0.75, 0.75, 0.0);
	}

	return title;
}

/* @line 289 */
read_menu_pos(&Float:x, &Float:y, &Float:z)
{
	new node;

	node = domFindTag(domRoot(), "DATA", "base", 0);
	if(domGetData(node, "posX", g_text, 256)) { x = atof(g_text); }
	if(domGetData(node, "posY", g_text, 256)) { y = atof(g_text); }
	if(domGetData(node, "posZ", g_text, 256)) { z = atof(g_text); }
}

// To the item at that angle, the images facing the user
/* @line 302 */
turn_menu(ring, anchors[], Float:angle, count, dir)
{
	if(count == 1) {
		return;
	}
	// Half a turn, in two parts
	if(count == 2) {
		new Float:half;
		new Float:rot_y;

		if(dir == DIR_RIGHT) {
			half = -90.0;
		} else {
			half = 90.0;
		}
		GetRot(ring, _, rot_y, _, 0, 0);

		AnimRotate(ring, 0.0, rot_y + half * g_pi / 180.0, 0.0, 500.0 / 2, 0.0, ANIM_FUNC_LINEAR, 0);
		for(new i; i < count; i++) {
			GetRot(anchors[i], _, rot_y, _, 0, 0);
			AnimRotate(anchors[i], -30.0 * g_pi / 180.0, rot_y - half * g_pi / 180.0, 0.0, 500.0 / 2, 0.0, ANIM_FUNC_LINEAR, 0);
		}
		while(AnimGetState(ring, ANIM_ROTATE)) { sleep; }

		GetRot(ring, _, rot_y, _, 0, 0);

		AnimRotate(ring, 0.0, rot_y + half * g_pi / 180.0, 0.0, 500.0 / 2, 0.0, ANIM_FUNC_LINEAR, 0);
		for(new i; i < count; i++) {
			GetRot(anchors[i], _, rot_y, _, 0, 0);
			AnimRotate(anchors[i], -30.0 * g_pi / 180.0, rot_y - half * g_pi / 180.0, 0.0, 500.0 / 2, 0.0, ANIM_FUNC_LINEAR, 0);
		}
	} else {
		AnimRotate(ring, 0.0, angle * g_pi / 180.0, 0.0, 500.0, 0.0, ANIM_FUNC_ANGULER, 0);
		for(new i; i < count; i++) {
			AnimRotate(anchors[i], -30.0 * g_pi / 180.0, -(angle * g_pi / 180.0), 0.0, 500.0, 0.0,
					ANIM_FUNC_ANGULER, 0);
		}
	}
}

// From the old item to the new one
/* @line 344 */
wave_cubes(nodes[], dir, per_item, count, item, old_item)
{
	new n;
	new step = floatround(500.0 * 0.8 / per_item, 0);

	if(dir == DIR_RIGHT) {
		if(0 == item) { // past the last one
			for(new i = old_item * per_item; i < old_item * per_item + per_item; i++) {
				wave_cube(nodes[i], float(n * step), 0);
				n++;
			}
			wave_cube(nodes[item], float(n * step), 1);
		} else {
			for(new i = old_item * per_item; i < item * per_item; i++) {
				wave_cube(nodes[i], float(n * step), 0);
				n++;
			}
			wave_cube(nodes[item * per_item], float(n * step), 1);
		}
	}
	if(dir == DIR_LEFT) {
		if(0 == old_item) { // past the first one
			wave_cube(nodes[0], float(n * step), 0);
			for(new i = count * per_item - 1; i > item * per_item; i--) {
				wave_cube(nodes[i], float(n * step), 0);
				n++;
			}
			wave_cube(nodes[item * per_item], float(n * step), 1);
		} else {
			for(new i = old_item * per_item; i > item * per_item; i--) {
				wave_cube(nodes[i], float(n * step), 0);
				n++;
			}
			wave_cube(nodes[item * per_item], float(n * step), 1);
		}
	}
}

// Towards the user, fading
/* @line 385 */
hide_menu(tilt, images[], cubes[], title, count, per_item)
{
	for(new i; i < count; i++) {
		AnimColor(images[i], 0.75, 0.75, 0.75, 0.0, 500.0, 0.0, ANIM_FUNC_ANGULER);
	}
	for(new i; i < count * per_item; i++) {
		AnimColor(cubes[i], g_cube_color[0], g_cube_color[1], g_cube_color[2], 0.0, 500.0, 0.0, ANIM_FUNC_ANGULER);
	}
	AnimColor(title, 0.75, 0.75, 0.75, 0.0, 500.0, 0.0, ANIM_FUNC_ANGULER);
	AnimRotate(tilt, 90.0 * g_pi / 180.0, 0.0, 0.0, 500.0, 0.0, ANIM_FUNC_ANGULER, 0);
	AnimMoveLine(tilt, 0.0, 200.0, 1000.0, 500.0, 0.0, ANIM_FUNC_ANGULER);
}

// From far to its place, or from near when the user comes back
/* @line 401 */
show_menu(tilt, Float:pos[], images[], title, count)
{
	for(new i; i < count; i++) {
		SetColor(images[i], 0.75, 0.75, 0.75, 1.0);
	}
	if(g_special) {
		show_season_title(title);
	} else {
		SetColor(title, 0.2, 0.2, 0.2, 1.0);
		SetOptionI(title, TAG("ALPH"), BLEND_ADD);
	}
	for(new i; i < listSize(); i++) { // the model of the season
		SetColor(listGetAt(i), 0.75, 0.75, 0.75, 1.0);
	}
	AnimRotate(tilt, 30.0 * g_pi / 180.0, 0.0, 0.0, 500.0, 0.0, ANIM_FUNC_ANGULER, 0);
	AnimMoveLine(tilt, 0.0, 0.0, pos[2], 500.0, 0.0, ANIM_FUNC_ANGULER);
	while(AnimGetState(tilt, ANIM_ROTATE)) { sleep; }
}

// Away from the user, fading
/* @line 423 */
hide_menu_back(tilt, Float:pos[], images[], cubes[], title, count, per_item)
{
	for(new i; i < count; i++) {
		AnimColor(images[i], 0.75, 0.75, 0.75, 0.0, 500.0, 0.0, ANIM_FUNC_ANGULER);
	}
	for(new i; i < count * per_item; i++) {
		AnimColor(cubes[i], g_cube_color[0], g_cube_color[1], g_cube_color[2], 0.0, 500.0, 0.0, ANIM_FUNC_ANGULER);
	}
	AnimColor(title, 0.75, 0.75, 0.75, 0.0, 500.0, 0.0, ANIM_FUNC_ANGULER);
	for(new i; i < listSize(); i++) {
		AnimColor(listGetAt(i), 0.75, 0.75, 0.75, 0.0, 500.0, 0.0, ANIM_FUNC_ANGULER);
	}
	AnimRotate(tilt, 5.0 * g_pi / 180.0, 0.0, 0.0, 500.0, 0.0, ANIM_FUNC_ANGULER, 0);
	AnimMoveLine(tilt, 0.0, 0.0, pos[2] - 1000.0, 500.0, 0.0, ANIM_FUNC_ANGULER);
}

// Gives the angle between two of them
/* @line 442 */
Float:place_on_ring(nodes[], count, Float:y, radius)
{
	new Float:step;
	new Float:angle;
	new Float:x;
	new Float:z;
	new Float:rad;

	step = 360.0 / float(count);
	angle = 45.0; // the first one
	for(new i; i < count; i++) {
		rad = angle * g_pi / 180.0;
		x = radius * cos(rad);
		z = radius * sin(rad);
		SetPos(nodes[i], x, y, z, 0);
		angle = angle - step;
	}
	return step;
}

// The items of g_menu; gives the angle between two
/* @line 467 */
Float:build_menu(&count, &per_item, ring, anchors[], images[], cubes[], item)
{
	new Float:step;
	new link;

	// All the names are in one image
	if(g_special) {
		domGetData(g_menu, "spc", g_text, 256);
	} else {
		domGetData(g_menu, "src", g_text, 256);
	}
	do {
		imgDecStart(g_text, 0, 0, -1, 100, 1);
		sleep;
	} while(IMG_DONE != wait_image_decode());

	count = 0;
	link = domFirstChild(g_menu, "LINK");
	while(link) {
		g_next[count] = NEXT_PAGE;
		if(domGetData(link, "next", g_text, 256)) {
			g_next[count] = atoi(g_text);
		}
		if(domGetData(link, "menu_no", g_text, 256)) {
			imgTrimStart(0, atoi(g_text) * 44, imgWidth(), 44); // its row
			if(wait_image_trim() == IMG_DONE) {
				SetColor(images[count], 0.75, 0.75, 0.75, 0.0);
				SetTexture(images[count], imgTexID(), 0, -1);
				SetScale(images[count], float(imgTexOrgWidth()), float(imgTexOrgHeight()), 1.0);
				SetOptionF(images[count], TAG("ZOFS"), 300.0);
			}
			SetPos(images[count], 0.0, -20.0, 0.0, 0);
		}
		link = domNext(link, "LINK");
		count++;
	}

	// The same number of cubes for each one
	if(count == 2)
	{
		per_item = floatround(float(g_cube_max_two / count), 2);
	} else {
		per_item = floatround(float(g_cube_max / count), 2);
	}

	step = place_on_ring(cubes, count * per_item, -20.0 / 2.0, 260); // step not read


	step = place_on_ring(anchors, count, -20.0, 260);

	// The item in front
	SetRot(ring, 0.0, (-85.0 - step * item) * g_pi / 180.0, 0.0, 0, 0);

	for(new i; i < count; i++) {
		SetRot(anchors[i], -30.0 * g_pi / 180.0, -(-85.0 - step * item) * g_pi / 180.0, 0.0, 0, 0);
	}
	return step;
}

/* @line 529 */
reset_cube(node, cube)
{
	AnimScale(node, 1.0, 1.0, 1.0, 500.0 / 2, 0.0, ANIM_FUNC_ANGULER);
	AnimColor(cube, 0.75, 0.75, 0.75, 0.2, 500.0 / 2, 0.0, ANIM_FUNC_ANGULER);
	AnimRotate(cube, 0.0, 0.0, 0.0, 500.0 / 2, 0.0, ANIM_FUNC_ANGULER, 0);
}

/* @line 539 */
reset_image(image)
{
	AnimColor(image, 0.75, 0.75, 0.75, 1.0, 500.0, 0.0, ANIM_FUNC_ANGULER);
}

// A window with one button
/* @line 548 */
show_message(parent, text[], ok[], Float:w, Float:h, Float:r, Float:g, Float:b, image[])
{
	new arg[256];

	sprintf(arg, "msg=%s;yes=%s;src=%s", text, ok, image);

	new box = CreateNull(Disp2D(parent));
	SetPos(box, 320.0, 224.0, 0.0, 0);
	AttachScript(box, _, "confirm_yesno", arg);
	SetPubVar(box, "manager", parent);
	SetPubVar(box, "width", w);
	SetPubVar(box, "height", h);
	SetPubVar(box, "red", r);
	SetPubVar(box, "green", g);
	SetPubVar(box, "blue", b);
	SetPubVar(box, "help_okcancel", 0);
	// Until the answer
	while(SCRIPT_FINISHED != ScriptState(box)) { sleep; }
	Destroy(box);
}

// 0 is yes
/* @line 572 */
ask_yes_no(parent, text[], yes[], no[], Float:w, Float:h)
{
	new arg[256];

	get_tag_attr("IMG", "focus", "src", g_text, 256);
	sprintf(arg, "msg=%s;yes=%s;no=%s;src=%s", text, yes, no, g_text);

	new box = CreateNull(Disp2D(parent));
	SetPos(box, 320.0, 224.0, 0.0, 0);
	AttachScript(box, _, "confirm_yesno", arg);
	SetPubVar(box, "manager", parent);
	// On "no"
	SetPubVar(box, "select", 1);
	SetPubVar(box, "width", w);
	SetPubVar(box, "height", h);

	while(SCRIPT_FINISHED != ScriptState(box)) { sleep; }
	new answer = GetPubVar(box, "select");

	Destroy(box);

	if(answer == -1) { answer = 1; }

	return answer;
}

/* @line 601 */
create_character(parent)
{
	new chara;

	chara = CreateNull(parent);
	AttachScript(chara, _, "set_chara");
	SetPubVar(chara, "rot_time", 500.0);

	return chara;
}

// changed: another menu; index: of a hidden one, or -1
/* @line 615 */
update_character(chara, changed, index)
{
	SetPubVar(chara, "root", Self());
	SetPubVar(chara, "chg_flg", changed);
	SetPubVar(chara, "hide_idx", index);
	SetPubVar(chara, "tag_parent", g_menu);
	SetPubVar(chara, "tag_now", g_item);
	SendMessage(chara, TAG("SET"), 0, 0, 0, 0);
}

/* @line 628 */
change_title(title)
{
	if(domGetData(g_menu, "title", g_text, 256)) {
		do {
			imgDecStart(g_text, 0, 0, -1, 100, 0);
			sleep;
		} while(IMG_DONE != wait_image_decode());
		SetTexture(title, imgTexID(), 0, -1);
		SetRot(title, -0.5 * g_pi, 0.0, 85.0 * g_pi / 180.0, 0, 0);
	}
}

// The ones far from the item are darker
/* @line 643 */
light_cubes(cubes[], count, current, Float:time)
{
	new distance;

	for(new i; i < count; i++) {
		distance = i - current;
		if(distance < 0) {
			distance = -distance;
		}
		if(distance > count / 2) { // the short way
			distance = count - distance;
		}
		AnimColor(cubes[i], g_cube_color[0], g_cube_color[1], g_cube_color[2],
				(1.0 - float(distance) / float(count / 2)) * g_cube_color[3], time, 0.0, ANIM_FUNC_ANGULER);
	}
}

// The sounds, the opening and the images that are always there
/* @line 662 */
open_page(parent, black, with_opening)
{
	new logo;
	new opening;
	new sign;
	new copyright;
	new asobi;
	new bar;
	new has_asobi;
	new node;


	load_effects();

	if(with_opening)
	{
		AttachScript(parent, "scSoundInit", "namco_pub");
		// The opening; that of a season says when to go on
		opening = CreatePlane(parent);
		if(g_special) {
			AttachScript(opening, "NamcoChDemo", "ext_opening");
		} else {
			AttachScript(opening, "NamcoChDemo", "opening");
		}
		SetPubVar(opening, "root", parent);
		if(g_special) {
			wait_message(TAG("OPEN"));
		}
	} else if(g_no_music) // back from a page without it
	{
		AttachScript(parent, "scSoundInit", "namco_pub");

		SendMessage(parent, TAG("SND"), TAG("INT"), 0, 0, 0);
	}


	if(g_special) {
		get_tag_attr("IMG", "ext_logo", "src", g_text, 256);
	} else {
		get_tag_attr("IMG", "namco_logo", "src", g_text, 256);
	}
	do {
		imgDecStart(g_text, 0, 0, -1, 100, 1);
		sleep;
	} while(IMG_DONE != wait_image_decode());


	logo = create_image(parent, "namco");
	SetOptionF(logo, TAG("ZOFS"), 2.0);

	sign = create_image(parent, "namco_ch");
	SetOptionF(sign, TAG("ZOFS"), 400.0);

	copyright = create_image(parent, "copyright");
	SetOptionF(logo, TAG("ZOFS"), 2.0); // redundant as written
	// Only in its days
	node = domFindTag(domRoot(), "IMG", "asobi", 0);
	if(is_in_period(node) == 1)
	{
		asobi = create_image(parent, "asobi");
		SetOptionF(asobi, TAG("ZOFS"), 2.0);
		has_asobi = 1;
	}


	create_info(parent);

	bar = CreatePlane(parent);

	SetColor(bar, 0.0, 0.0, 0.0, 0.0);
	SetPos(bar, 320.0, 380.0, 0.0, 0);
	SetScale(bar, 640.0, 20.0, 1.0);
	SetOptionF(bar, TAG("ZOFS"), 10.0);



	if(with_opening) {
		while(ScriptState(opening) == SCRIPT_RUNNING || ScriptState(parent) == SCRIPT_RUNNING) { // the opening
			sleep; }
		start_bgm();
	} else if(g_no_music) {
		while(ScriptState(parent) == SCRIPT_RUNNING) { sleep; }
		start_bgm();
	}

	// Then everything appears
	AnimColor(black, 0.0, 0.0, 0.0, 0.0, 500.0 * 2, 0.0, ANIM_FUNC_ANGULER);

	AnimColor(logo, 0.75, 0.75, 0.75, 1.0, 500.0 * 2, 0.0, ANIM_FUNC_ANGULER);

	AnimColor(copyright, 1.0, 1.0, 1.0, 1.0, 500.0 * 2, 0.0, ANIM_FUNC_ANGULER);

	if(with_opening) {
		AnimColor(opening, 0.75, 0.75, 0.75, 0.0, 500.0 * 2, 0.0, ANIM_FUNC_ANGULER);
	}
	AnimColor(sign, 0.8, 0.8, 0.8, 1.0, 500.0 * 2, 0.0, ANIM_FUNC_ANGULER);

	AnimColor(bar, 0.0, 0.0, 0.0, 0.5, 500.0 * 2, 0.0, ANIM_FUNC_ANGULER);

	if(has_asobi == 1) {
		AnimColor(asobi, 0.75, 0.75, 0.75, 1.0, 500.0 * 2, 0.0, ANIM_FUNC_ANGULER);
	}
}

// For an item without a page
/* @line 769 */
show_item_message(parent)
{
	new Float:w = 536.0;
	new Float:h = 224.0;
	new Float:r = 0.6;
	new Float:g = 0.32;
	new Float:b;
	new text[256];
	new node;

	if(domGetData(g_item, "size_x", g_text, 256)) { w = atof(g_text); }
	if(domGetData(g_item, "size_y", g_text, 256)) { h = atof(g_text); }
	if(domGetData(g_item, "r", g_text, 256)) { r = atof(g_text); }
	if(domGetData(g_item, "g", g_text, 256)) { g = atof(g_text); }
	if(domGetData(g_item, "b", g_text, 256)) { b = atof(g_text); }
	if(domGetData(g_item, "text", text, 256))
	{
		replace_all(g_text, text, "|", "\n", 256);
	}
	node = domFindTag(domRoot(), "IMG", "focus", 0);
	domGetData(node, "src", text, 256);
	show_message(parent, g_text, "戻る", w, h, r, g, b, text);
}

/* @line 796 */
wait_scripts(nodes[], count)
{
	for(new i; i < count; i++) {
		while(ScriptState(nodes[i]) == SCRIPT_RUNNING) { sleep; }

	}
}

/* @line 806 */
create_black(parent)
{
	new black;

	black = CreatePlane(parent);

	SetColor(black, 0.0, 0.0, 0.0, 1.0);
	SetPos(black, 320.0, 224.0, 0.0, 0);
	SetScale(black, 640.0, 448.0, 1.0);
	SetOptionF(black, TAG("ZOFS"), 10.0);

	return black;
}

/* @line 823 */
blink_image(image, restart)
{
	static lit = 1;

	if(restart) {
		lit = 1;
	}
	if(ANIM_RUN != AnimGetState(image, ANIM_COLOR)) {
		if(lit) {
			AnimColor(image, 1.0, 0.8, 0.3, 1.0, 400.0, 0.0, ANIM_FUNC_ANGULER);
			lit = 0;
		} else {
			AnimColor(image, 0.75, 0.75, 0.75, 1.0, 1000.0, 0.0, ANIM_FUNC_ANGULER);
			lit = 1;
		}
	}
}

// "bgm" is 1: its page has the same music
/* @line 844 */
item_keeps_music()
{
	if(domGetData(g_item, "bgm", g_text, 256)) {
		if(atoi(g_text) == 1) {
			return 1;
		}
	}
	return 0;
}

// Until it is laid out
/* @line 857 */
wait_text(textbox)
{
	new rect[5];

	rect[0] = 0;
	while(!rect[0]) {
		GetOptionP(textbox, TAG("RECT"), rect, 5);
		sleep;
	}
}

// The detail of the item, or the text of the page
/* @line 871 */
update_info()
{
	new text[256];
	new Float:r;
	new Float:g;
	new Float:b;

	if(domGetData(g_item, "info", g_text, 256) && atoi(g_text) == 1)
	{
		if(0 == g_detail_shown)
		{
			fade_info(0.0, 500.0 / 2.0);
		}

		AnimColor(g_detail_plate, g_detail_color[0], g_detail_color[1], g_detail_color[2], g_detail_color[3],
				500.0, 0.0, ANIM_FUNC_ANGULER);
		if(domGetData(g_item, "r", g_text, 256)) { r = atof(g_text); }
		if(domGetData(g_item, "g", g_text, 256)) { g = atof(g_text); }
		if(domGetData(g_item, "b", g_text, 256)) { b = atof(g_text); }
		// Out, then in again
		while(AnimGetState(g_title, ANIM_COLOR)) { sleep; }
		SetColor(g_title, r, g, b, 0.0);
		SetColor(g_info, 1.0, 1.0, 1.0, 0.0);
		SetPos(g_title, g_detail_pos[0], g_detail_pos[1], 0.0, 0);
		SetPos(g_info, g_detail_pos[0], g_detail_pos[1] + float(14), 0.0, 0);
		if(domGetData(g_item, "title", g_text, 256)) {
			SetOptionS(g_title, TAG("UTF8"), g_text);
		}

		if(domGetData(g_item, "text", text, 256))
		{
			replace_all(g_text, text, "|", "\n", 256);
			SetOptionS(g_info, TAG("UTF8"), g_text);

			wait_text(g_info);
			AnimColor(g_title, r, g, b, 1.0, 500.0, 0.0, ANIM_FUNC_ANGULER);
			AnimColor(g_info, 1.0, 1.0, 1.0, 1.0, 500.0, 0.0, ANIM_FUNC_ANGULER);
		}
		g_detail_shown = 1;
	} else { // back to the text of the page
		if(g_detail_shown == 1)
		{
			AnimColor(g_detail_plate, g_detail_color[0], g_detail_color[1], g_detail_color[2], 0.0, 500.0 / 2.0, 0.0, ANIM_FUNC_ANGULER);
			GetColor(g_title, r, g, b);
			AnimColor(g_title, r, g, b, 0.0, 500.0 / 2.0, 0.0, ANIM_FUNC_ANGULER);
			GetColor(g_info, r, g, b);
			AnimColor(g_info, r, g, b, 0.0, 500.0 / 2.0, 0.0, ANIM_FUNC_ANGULER);
			while(AnimGetState(g_title, ANIM_COLOR)) { sleep; }
			SetPos(g_title, g_info_pos[0], g_info_pos[1], 0.0, 0);
			SetPos(g_info, g_info_pos[0], g_info_pos[1] + float(14), 0.0, 0);
			if(domGetData(g_info_node, "title", text, 256)) {
				replace_all(g_text, text, "|", "\n", 256);
				SetOptionS(g_title, TAG("UTF8"), g_text);
			}

			if(domGetData(g_info_node, "text", text, 256)) {
				replace_all(g_text, text, "|", "\n", 256);
				SetOptionS(g_info, TAG("UTF8"), g_text);
			}

			wait_text(g_info);
		}

		fade_info(1.0, 500.0);
		g_detail_shown = 0;
	}
}

/* @line 942 */
fade_info(Float:alpha, Float:time)
{
	new Float:r;
	new Float:g;
	new Float:b;
	new Float:plate_alpha;

	GetColor(g_title, r, g, b);
	AnimColor(g_title, r, g, b, alpha, time, 0.0, ANIM_FUNC_ANGULER);
	GetColor(g_info, r, g, b);
	AnimColor(g_info, r, g, b, alpha, time, 0.0, ANIM_FUNC_ANGULER);

	plate_alpha = alpha;
	if(0.0 != plate_alpha) { plate_alpha = g_info_color[3]; }
	AnimColor(g_info_plate, g_info_color[0], g_info_color[1], g_info_color[2], plate_alpha, time, 0.0,
			ANIM_FUNC_ANGULER);
}

// Black, over everything
/* @line 962 */
create_curtain()
{
	new curtain = CreatePlane(Disp2D(0));

	SetPos(curtain, 320.0, 224.0, 0.0, 0);
	SetColor(curtain, 0.0, 0.0, 0.0, 1.0);
	SetScale(curtain, 640.0, 448.0, 1.0);
	SetOptionI(curtain, TAG("ZSRT"), ZSORT_OVERLAY);

	return curtain;
}

/* @line 977 */
open_curtain(curtain, Float:time)
{
	AnimColor(curtain, 0.0, 0.0, 0.0, 0.0, time, 0.0, ANIM_FUNC_FASTER);
}

/* @line 985 */
close_curtain(curtain)
{
	AnimColor(curtain, 0.0, 0.0, 0.0, 1.0, 600.0, 0.0, ANIM_FUNC_FASTER);
	while(AnimGetState(curtain, ANIM_COLOR)) { sleep; }
}

// A part of the image that was decoded last
/* @line 994 */
create_image(parent, id[])
{
	new plane;
	new Float:x;
	new Float:y;
	new trim_x;
	new trim_y;
	new trim_w;
	new trim_h;
	new node;


	node = domFindTag(domRoot(), "IMG", id, 0);
	if(domGetData(node, "trimX", g_text, 256)) { trim_x = atoi(g_text); }
	if(domGetData(node, "trimY", g_text, 256)) { trim_y = atoi(g_text); }
	if(domGetData(node, "trimW", g_text, 256)) { trim_w = atoi(g_text); }
	if(domGetData(node, "trimH", g_text, 256)) { trim_h = atoi(g_text); }

	imgTrimStart(trim_x, trim_y, trim_w, trim_h);
	if(wait_image_trim() == IMG_DONE) {
		if(domGetData(node, "posX", g_text, 256)) { x = atof(g_text); }
		if(domGetData(node, "posY", g_text, 256)) { y = atof(g_text); }

		plane = CreatePlane(parent);

		SetColor(plane, 0.75, 0.75, 0.75, 0.0);
		SetTexture(plane, imgTexID(), 0, -1);
		SetPos(plane, x, y, 0.0, 0);
		SetScale(plane, float(imgTexWidth()), float(imgTexHeight()), 0.0);
		SetRot(plane, 0.0, 0.0, 0.0, 0, 0);
	}

	return plane;
}

/* @line 1032 */
get_child(node, tag[], index)
{
	new child;

	child = domFirstChild(node, tag);
	for(new i; i < index; i++) {
		child = domNext(child, tag);
	}
	return child;
}

// A full page before the first one, in its days
/* @line 1046 */
show_notice(parent, curtain)
{
	new node;
	new plane;
	new element;
	new time = 2000;

	element = domFindTag(domRoot(), "IMG", "extra_top", 0);
	if(is_in_period(element) == 1) {
		if(domGetData(element, "time", g_text, 256)) { time = atoi(g_text); }

		node = CreateNull(parent);

		if(domGetData(element, "src", g_text, 256)) {
			do {
				imgDecStart(g_text, 0, 0, -1, 100, 1);
				sleep;
			} while(IMG_DONE != wait_image_decode());

			for(new i; i < PART_MAX; i++) {
				imgTrimStart(imgWidth() / 4 * i, 0, imgWidth() / 4, imgHeight());
				if(wait_image_trim() == IMG_DONE) {
					plane = CreatePlane(node);
					SetColor(plane, 0.75, 0.75, 0.75, 1.0);
					SetTexture(plane, imgTexID(), 0, -1);
					SetPos(plane, float(imgWidth() / 4 / 2 + imgWidth() / 4 * i), 224.0, 0.0, 0);
					SetScale(plane, float(imgTexOrgWidth()), float(imgTexOrgHeight()), 1.0);
					SetOptionF(plane, TAG("ZOFS"), 10000.0);
				}
			}
		}

		open_curtain(curtain, 600.0);
		while(AnimGetState(curtain, ANIM_COLOR)) { sleep; }
		// As long as the page says
		wait_ms(time);
		close_curtain(curtain);
		Destroy(node);
	}
}

/* @line 1090 */
main()
{
	new node;
	new curtain;
	new images[ITEM_MAX];
	new anchors[ITEM_MAX];
	new cube_nodes[CUBE_MAX];
	new cubes[CUBE_MAX];
	new ring;
	new tilt;
	new chara;
	new title;
	new black;
	new Float:step;
	new Float:angle;
	new Float:pos[3];
	new path[DEPTH_MAX];
	new cookie[20];
	new digits[8];
	new depth;
	new count;
	new per_item;
	new item;
	new old_item;
	new dir;
	new restart;
	new with_opening = 1;
	new special;

	SetSystemParam(SYS_PADHELP, 0);

	// The days of the season
	special = domFindTag(domRoot(), "DATE", "special", 0);
	if(is_in_period(special) == 1) {
		special = domFindTag(domRoot(), "DATA", "ext_cube", 0);
		if(0 != special) {
			if(domGetData(special, "num", g_text, 256)) { g_cube_max = atoi(g_text); } // other cubes
			if(domGetData(special, "col_r", g_text, 256)) { g_cube_color[0] = 0.75 * (atof(g_text) / 255.0); }
			if(domGetData(special, "col_g", g_text, 256)) { g_cube_color[1] = 0.75 * (atof(g_text) / 255.0); }
			if(domGetData(special, "col_b", g_text, 256)) { g_cube_color[2] = 0.75 * (atof(g_text) / 255.0); }
			if(domGetData(special, "col_a", g_text, 256)) { g_cube_color[3] = atof(g_text); }

			if(g_cube_max_two > g_cube_max) { g_cube_max_two = g_cube_max; }
		}
		g_special = 1;
	}

	load_background("bg");

	// 0: back from a page
	if(GetArg("op", g_text, 256) && 0 == atoi(g_text)) { with_opening = 0; }

	// The cookie of this page
	if(get_tag_attr("DATA", "name", "data", g_text, 256)) {
		sprintf(cookie, "%s_menu_id", g_text);
	} else {
		copy_string(cookie, "menu_id", 20);
	}


	old_item = item;
	path[depth] = item;

	if(0 == with_opening)
	{
		if(GetCookie(cookie, g_text, 256) == 1) { // where the user was: a digit for each menu
			sprintf(digits, "%s", g_text);
			depth = strlen(digits) - 1;
			for(new i; i < strlen(digits); i++) {
				copy_substring(g_text, 0, digits, i, 1, 256);
				path[i] = atoi(g_text);
			}
			item = path[depth];
			old_item = item;
		}
	}
	// Down to that menu
	g_menu = domFindTag(domRoot(), "DATA", "menu", 0);
	for(new i; i < depth; i++) {
		g_menu = get_child(g_menu, "DATA", path[i]);
	}
	g_item = get_child(g_menu, "LINK", item);

	// Unless the page of the item keeps the music
	if(0 == item_keeps_music())
	{
		stop_bgm();
		g_no_music = 1;
	}


	node = CreateNull(Disp2D(0));


	curtain = create_curtain();

	black = create_black(node);

	show_page_image(node);

	// Only the first time
	if(with_opening) {
		show_notice(node, curtain);
	}


	SetSystemParam(SYS_FGBAR_ALPHA, 1);
	open_curtain(curtain, 600.0);


	open_page(node, black, with_opening);


	read_menu_pos(pos[0], pos[1], pos[2]);
	// Far, then show_menu brings it
	tilt = CreateNull(node);
	SetPos(tilt, 0.0, 0.0, pos[2] - 1000.0, 0);
	SetRot(tilt, 5.0 * g_pi / 180.0, 0.0, 0.0, 0, 0);
	ring = CreateNull(tilt);
	SetPos(ring, pos[0], pos[1], 0.0, 0);

	if(g_special)
	{
		start_fly(node);

		create_season_model(ring);
	}


	new texture;

	sprintf(g_text, "%s", "");
	if(g_special) {
		get_tag_attr("IMG", "ext_cube", "src", g_text, 256);
	} else {
		get_tag_attr("IMG", "cube", "src", g_text, 256);
	}
	if(0 != strlen(g_text)) {
		do {
			imgDecStart(g_text, 0, 0, -1, 100, 0);
			sleep;
		} while(IMG_DONE != wait_image_decode());
		texture = imgTexID(); // of all the cubes
	}

	for(new i; i < g_cube_max; i++) {
		cube_nodes[i] = CreateNull(ring);
		cubes[i] = create_cube(cube_nodes[i], texture);
	}

	for(new i; i < ITEM_MAX; i++) {
		anchors[i] = CreateNull(ring);
		images[i] = CreatePlane(anchors[i]);
		SetColor(images[i], 0.75, 0.75, 0.75, 0.0);
	}

	title = create_title(ring);

	step = build_menu(count, per_item, ring, anchors, images, cubes, item);


	chara = create_character(node);
	update_character(chara, 1, -1);


	update_info();

	while(ScriptState(title) == SCRIPT_RUNNING) { sleep; } // never reached: title has no script
	if(0 == with_opening) {
		SetPos(tilt, 90.0 * g_pi / 180.0, 0.0, 0.0, 0); // NOTE: bug: SetPos for SetRot, so the menu starts almost level
		SetPos(tilt, 0.0, 200.0, 1000.0, 0);
	}

	light_cubes(cubes, count * per_item, per_item * item, 0.0);

	show_menu(tilt, pos, images, title, count);

	wave_cube(cube_nodes[item * per_item], 0.0, 1);


	SetSystemParam(SYS_PADHELP, PADHELP_CIRCLE | PADHELP_CROSS);
	wait_ms(200); // now the pad

	angle = -85.0 - step * path[depth];
	dir = 0;


	new telop = CreateNull(node);
	start_telop(telop, "");

	// The loop of the pad
	for(;;)
	{
		new repeated, held, pressed;
		PadState(held, pressed, _, repeated, -1);


		if(repeated & PAD_RIGHT) {
			if(count > 1) { // to the next one
				angle = angle - step;
				item++;
				if(item >= count) {
					item = 0;
				}
				dir = DIR_RIGHT;
			}
		}


		else if(repeated & PAD_LEFT) {
			if(count > 1) {
				angle = angle + step;
				item--;
				if(item < 0) {
					item = count - 1;
				}
				dir = DIR_LEFT;
			}
		}


		else if(repeated & PAD_CIRCLE) {
			if(depth < DEPTH_MAX) {
				play_se(SE_ITEM_DECIDE, SE_VOLUME);

				SetSystemParam(SYS_PADHELP, 0);
				switch(g_next[item]) {
					case NEXT_PAGE: // the page of the item
					{
						AnimRotate(tilt, 90.0 * g_pi / 180.0, 0.0, 0.0, 500.0, 0.0, ANIM_FUNC_ANGULER, 0);
						AnimMoveLine(tilt, 0.0, 200.0, 1000.0, 500.0, 0.0, ANIM_FUNC_ANGULER);

						sprintf(digits, "%s", "");
						for(new i; i < depth; i++) {
							sprintf(digits, "%s%d", digits, path[i]); // where to come back
						}
						sprintf(digits, "%s%d", digits, item);
						sprintf(g_text, "%s=%s", cookie, digits);
						SetCookie(g_text);

						if(0 == item_keeps_music()) {
							stop_bgm();
						}
						break;
					}
					case NEXT_MENU: // its menu
					{
						path[depth] = item;
						g_menu = get_child(g_menu, "DATA", item);

						reset_image(images[old_item]);

						reset_cube(cube_nodes[item * per_item], cubes[item * per_item]);

						depth++;
						item = 0;
						old_item = 0;
						angle = -85.0;
						g_item = get_child(g_menu, "LINK", item);


						hide_menu(tilt, images, cubes, title, count, per_item);

						update_character(chara, 1, -1);

						change_title(title);

						update_info();

						step = build_menu(count, per_item, ring, anchors, images, cubes, item);

						light_cubes(cubes, count * per_item, per_item * item, 0.0);

						while(AnimGetState(tilt, ANIM_ROTATE)) { sleep; }
						SetPos(tilt, 0.0, 0.0, pos[2] - 1000.0, 0);
						SetRot(tilt, 5.0 * g_pi / 180.0, 0.0, 0.0, 0, 0);
						show_menu(tilt, pos, images, title, count);

						wave_cube(cube_nodes[0], 0.0, 1);

						SetSystemParam(SYS_PADHELP, PADHELP_CIRCLE | PADHELP_CROSS);
						restart = 1;
					}
					case NEXT_MESSAGE: // only a message
					{

						show_item_message(node);
						SetSystemParam(SYS_PADHELP, PADHELP_CIRCLE | PADHELP_CROSS);
					}
				}
			}
		}


		else if(repeated & PAD_CROSS)
		{
			SetSystemParam(SYS_PADHELP, 0);
			// To the menu before
			if(depth > 0) {
				play_se(SE_ITEM_CANCEL, SE_VOLUME);
				path[depth] = 0;

				reset_image(images[old_item]);

				reset_cube(cube_nodes[item * per_item], cubes[item * per_item]);

				depth--;
				g_item = domPrev(g_menu, "LINK");
				g_menu = domParent(g_menu);


				hide_menu_back(tilt, pos, images, cubes, title, count, per_item);
				while(AnimGetState(tilt, ANIM_ROTATE)) { sleep; }
				SetPos(tilt, 0.0, 200.0, 1000.0, 0);

				change_title(title);

				item = path[depth];
				old_item = item;

				update_character(chara, 1, -1);

				step = build_menu(count, per_item, ring, anchors, images, cubes, item);
				angle = -85.0 - step * path[depth];

				update_info();

				light_cubes(cubes, count * per_item, per_item * item, 0.0);

				show_menu(tilt, pos, images, title, count);

				wave_cube(cube_nodes[item * per_item], 0.0, 1);

				SetSystemParam(SYS_PADHELP, PADHELP_CIRCLE | PADHELP_CROSS);
				restart = 1;
			}

			else if(0 == ask_yes_no(node, "ナムコチャンネルを終了しますか？", "はい", "いいえ", 400.0, 192.0)) // it is the first one: leave
			{
				stop_bgm();
				SendMessage(chara, TAG("RUN"), TAG("STP"), 0, 0, 0);
				load_top_menu();
				wait_xml_load();
				Destroy(Self());
			}
			else {
				SetSystemParam(SYS_PADHELP, PADHELP_CIRCLE | PADHELP_CROSS);
			}
		}


		// The ring turns
		if(0 != dir) {
			play_se(SE_ITEM_MOVE, SE_VOLUME);
			SetSystemParam(SYS_PADHELP, 0);

			reset_image(images[old_item]);

			stop_cube(cubes[old_item * per_item]);

			wave_cubes(cube_nodes, dir, per_item, count, item, old_item);

			turn_menu(ring, anchors, angle, count, dir);

			light_cubes(cubes, count * per_item, per_item * item, 500.0);

			old_item = item;
			g_item = get_child(g_menu, "LINK", item);


			while(AnimGetState(ring, ANIM_ROTATE)) { sleep; }

			update_character(chara, 0, -1);

			update_info();

			wait_scripts(cube_nodes, count * per_item);

			SetSystemParam(SYS_PADHELP, PADHELP_CIRCLE | PADHELP_CROSS);
			restart = 1;
		}



		// Two hidden characters
		if(held & PAD_SQUARE && pressed & PAD_L1)
		{
			update_character(chara, 1, 0);
		}
		else if(held & PAD_SQUARE && pressed & PAD_R1)
		{
			update_character(chara, 1, 1);
		}


		spin_cube(cubes[item * per_item], dir);
		blink_image(images[item], restart);
		restart = 0;

		dir = 0;

		sleep;
	}


	SendMessage(chara, TAG("RUN"), TAG("STP"), 0, 0, 0);
	close_curtain(curtain);

	Destroy(node);

	open_link(g_item);
}
