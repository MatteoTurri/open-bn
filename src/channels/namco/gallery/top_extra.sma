// gallery/top_extra.bnx: Small 2.1.0, sc -d1 -t0 -\ -C+ -P+ -;+ KIT=8
// The first page in a season: opening, page, what flies and model are chosen in the theater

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
const ITEM_COUNT = 5; // of the ring
const CUBE_MAX = 60;

const DIR_RIGHT = 1;
const DIR_LEFT = 2;

#include "seasons.inc"

// The image behind everything, in four parts
/* @line 51 */
show_page_image(parent)
{
	new plane;
	new node;

	sprintf(g_text, "ext_page_%02d", g_page);
	node = domFindTag(domRoot(), "IMG", g_text, 0);
	if(domGetData(node, "src", g_text, 256)) {
		for(new i; i < TRY_MAX; i++) {
			imgDecStart(g_text, 0, 0, -1, 100, 1);
			if(wait_image_decode() == IMG_DONE) {
				break;
			}
			sleep;
		}
		for(new i; i < PART_MAX; i++) {
			imgTrimStart(i * 160 + 0, 0, 160, 328);
			if(wait_image_trim() == IMG_DONE) {
				plane = CreatePlane(parent);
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
/* @line 83 */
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

/* @line 100 */
stop_cube(cube)
{
	AnimRotate(cube, 0.0, 0.0, 0.0, 500.0, 0.0, ANIM_FUNC_ANGULER, 0);
}

// The script chg_scale: it goes up, and the others come back
/* @line 109 */
wave_cube(node, Float:delay, is_item)
{
	AttachScript(node, _, "chg_scale");
	SetPubVar(node, "delay", delay);
	SetPubVar(node, "flg_itm", is_item);
}

// The title and the text over the page, and their plate
/* @line 119 */
create_info(parent)
{
	new Float:r;
	new Float:g;
	new Float:b;
	new text[256];
	new node;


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

	g_info_plate = create_plate(parent);
}

/* @line 151 */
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

/* @line 172 */
create_plate(parent)
{
	new plate;
	new Float:x;
	new Float:y;
	new Float:r;
	new Float:g;
	new Float:b;
	new Float:a;
	new node;

	node = domFindTag(domRoot(), "OBJ", "info", 0);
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


	g_info_color[0] = r;
	g_info_color[1] = g;
	g_info_color[2] = b;
	g_info_color[3] = a;

	return plate;
}

// The name of the menu, lying in the middle of the ring
/* @line 213 */
create_title(parent)
{
	new title;


	if(domGetData(g_menu, "title", g_text, 256)) {
		for(new i; i < TRY_MAX; i++) {
			imgDecStart(g_text, 0, 0, -1, 100, 0);
			if(wait_image_decode() == IMG_DONE) {
				break;
			}
			sleep;
		}
		title = CreatePlane(parent);
		SetTexture(title, imgTexID(), 0, -1);
		SetScale(title, float(imgTexWidth()), float(imgTexHeight()), 0.0);
		SetOptionF(title, TAG("ZOFS"), 1.0);
		SetRot(title, -0.5 * g_pi, 0.0, 85.0 * g_pi / 180.0, 0, 0); // flat, facing up
		SetColor(title, 0.75, 0.75, 0.75, 0.0);
	}

	return title;
}

/* @line 240 */
read_menu_pos(&Float:x, &Float:y, &Float:z)
{
	new node;

	node = domFindTag(domRoot(), "DATA", "base", 0);
	if(domGetData(node, "posX", g_text, 256)) { x = atof(g_text); }
	if(domGetData(node, "posY", g_text, 256)) { y = atof(g_text); }
	if(domGetData(node, "posZ", g_text, 256)) { z = atof(g_text); }
}

// To the item at that angle, the images facing the user
/* @line 253 */
turn_menu(ring, anchors[], Float:angle)
{
	AnimRotate(ring, 0.0, angle * g_pi / 180.0, 0.0, 500.0, 0.0, ANIM_FUNC_ANGULER, 0);
	for(new i; i < ITEM_COUNT; i++) {
		AnimRotate(anchors[i], -30.0 * g_pi / 180.0, -(angle * g_pi / 180.0), 0.0, 500.0, 0.0, ANIM_FUNC_ANGULER, 0);
	}
}

// From the old item to the new one
/* @line 264 */
wave_cubes(nodes[], dir, per_item, item, old_item)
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
			for(new i = per_item * ITEM_COUNT - 1; i > item * per_item; i--) {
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

// From far to its place
/* @line 305 */
show_menu(tilt, Float:pos[], title)
{
	show_season_title(title, g_page);
	for(new i; i < listSize(); i++) { // the model of the season
		SetColor(listGetAt(i), 0.75, 0.75, 0.75, 1.0);
	}
	AnimRotate(tilt, 30.0 * g_pi / 180.0, 0.0, 0.0, 500.0, 0.0, ANIM_FUNC_ANGULER, 0);
	AnimMoveLine(tilt, 0.0, 0.0, pos[2], 500.0, 0.0, ANIM_FUNC_ANGULER);
	while(AnimGetState(tilt, ANIM_ROTATE)) { sleep; }
}

// Gives the angle between two of them
/* @line 319 */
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

// Five items without an image
/* @line 345 */
Float:build_ring(&per_item, ring, anchors[], cubes[], item)
{
	new Float:step;


	per_item = floatround(float(g_cube_max / ITEM_COUNT), 2);

	step = place_on_ring(cubes, per_item * ITEM_COUNT, -20.0 / 2.0, 260); // step not read

	step = place_on_ring(anchors, ITEM_COUNT, -20.0, 260);
	// The item in front
	SetRot(ring, 0.0, (-85.0 - step * item) * g_pi / 180.0, 0.0, 0, 0);

	return step;
}

/* @line 364 */
create_character(parent)
{
	new chara;

	chara = CreateNull(parent);
	AttachScript(chara, _, "set_chara");
	SetPubVar(chara, "root", Self());
	SetPubVar(chara, "rot_time", 500.0);
	SetPubVar(chara, "season_id", g_page);

	return chara;
}

// changed: another menu; index: of a hidden one, or -1
/* @line 380 */
update_character(chara, changed, index)
{
	SetPubVar(chara, "chg_flg", changed);
	SetPubVar(chara, "hide_idx", index);
	SendMessage(chara, TAG("SET"), 0, 0, 0, 0);
}

// The ones far from the item are darker
/* @line 390 */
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
/* @line 409 */
open_page(parent, black)
{
	new logo;
	new opening;
	new sign;
	new copyright;
	new bar;
	new node;


	load_effects();


	AttachScript(parent, "scSoundInit", "namco_pub");
	// The opening; that of a season says when to go on
	opening = CreatePlane(parent);
	sprintf(g_text, "ext_opening_%02d", g_opening);
	AttachScript(opening, "NamcoChDemo", g_text);
	SetPubVar(opening, "root", parent);
	if(0 != g_opening) {
		wait_message(TAG("OPEN"));
	}


	sprintf(g_text, "ext_logo_%02d", g_page);
	node = domFindTag(domRoot(), "IMG", g_text, 0);
	if(domGetData(node, "src", g_text, 256)) {
		for(new i; i < TRY_MAX; i++) {
			imgDecStart(g_text, 0, 0, -1, 100, 1);
			if(wait_image_decode() == IMG_DONE) {
				break;
			}
			sleep;
		}
	}

	logo = create_image(parent, "namco");
	SetOptionF(logo, TAG("ZOFS"), 2.0);

	sign = create_image(parent, "namco_ch");
	SetOptionF(sign, TAG("ZOFS"), 400.0);

	copyright = create_image(parent, "copyright");
	SetOptionF(logo, TAG("ZOFS"), 2.0); // redundant as written

	create_info(parent);

	bar = CreatePlane(parent);

	SetColor(bar, 0.0, 0.0, 0.0, 0.0);
	SetPos(bar, 320.0, 380.0, 0.0, 0);
	SetScale(bar, 640.0, 20.0, 1.0);
	SetOptionF(bar, TAG("ZOFS"), 10.0);


	// The opening, and the sounds
	while(ScriptState(opening) == SCRIPT_RUNNING || ScriptState(parent) == SCRIPT_RUNNING) {
		sleep; }
	start_bgm();
	// Then everything appears
	AnimColor(black, 0.0, 0.0, 0.0, 0.0, 500.0 * 2, 0.0, ANIM_FUNC_ANGULER);
	AnimColor(logo, 0.75, 0.75, 0.75, 1.0, 500.0 * 2, 0.0, ANIM_FUNC_ANGULER);
	AnimColor(copyright, 1.0, 1.0, 1.0, 1.0, 500.0 * 2, 0.0, ANIM_FUNC_ANGULER);
	AnimColor(opening, 0.75, 0.75, 0.75, 0.0, 500.0 * 2, 0.0, ANIM_FUNC_ANGULER);
	AnimColor(sign, 0.8, 0.8, 0.8, 1.0, 500.0 * 2, 0.0, ANIM_FUNC_ANGULER);

	AnimColor(bar, 0.0, 0.0, 0.0, 0.5, 500.0 * 2, 0.0, ANIM_FUNC_ANGULER);
}

/* @line 481 */
wait_scripts(nodes[], count)
{
	for(new i; i < count; i++) {
		while(ScriptState(nodes[i]) == SCRIPT_RUNNING) { sleep; }

	}
}

/* @line 491 */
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

/* @line 507 */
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
/* @line 527 */
create_curtain()
{
	new curtain = CreatePlane(Disp2D(0));

	SetPos(curtain, 320.0, 224.0, 0.0, 0);
	SetColor(curtain, 0.0, 0.0, 0.0, 1.0);
	SetScale(curtain, 640.0, 448.0, 1.0);
	SetOptionI(curtain, TAG("ZSRT"), ZSORT_OVERLAY);

	return curtain;
}

/* @line 542 */
open_curtain(curtain, Float:time)
{
	AnimColor(curtain, 0.0, 0.0, 0.0, 0.0, time, 0.0, ANIM_FUNC_FASTER);
}

/* @line 550 */
close_curtain(curtain)
{
	AnimColor(curtain, 0.0, 0.0, 0.0, 1.0, 600.0, 0.0, ANIM_FUNC_FASTER);
	while(AnimGetState(curtain, ANIM_COLOR)) { sleep; }
}

// A part of the image that was decoded last
/* @line 559 */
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
	if(0 == trim_w || 0 == trim_h) {
		node = domFindTag(domRoot(), "DATA", id, 0);
		if(domGetData(node, "trimX", g_text, 256)) { trim_x = atoi(g_text); }
		if(domGetData(node, "trimY", g_text, 256)) { trim_y = atoi(g_text); }
		if(domGetData(node, "trimW", g_text, 256)) { trim_w = atoi(g_text); }
		if(domGetData(node, "trimH", g_text, 256)) { trim_h = atoi(g_text); }

	}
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

// The telop says what the user has chosen
/* @line 604 */
write_choices()
{
	new choices;
	new titles;
	new node;
	new text[256];

	choices = domFindTag(domRoot(), "CHOICE", _, 0);
	titles = domFindTag(choices, "DATA", "title", 0);

	node = domFindTag(titles, "TEXT", "opening", 0);
	if(domGetData(node, _, g_text, 256)) { sprintf(text, "%s", g_text); }
	sprintf(g_text, "%d", g_opening);
	node = domFindTag(choices, "DATA", "opening", 0);
	node = domFindTag(node, "TEXT", g_text, 0);
	if(domGetData(node, _, g_text, 256)) { sprintf(text, "%s%s      ", text, g_text); }

	node = domFindTag(titles, "TEXT", "page", 0);
	if(domGetData(node, _, g_text, 256)) { sprintf(text, "%s%s", text, g_text); }
	sprintf(g_text, "%d", g_page);
	node = domFindTag(choices, "DATA", "page", 0);
	node = domFindTag(node, "TEXT", g_text, 0);
	if(domGetData(node, _, g_text, 256)) { sprintf(text, "%s%s      ", text, g_text); }

	node = domFindTag(titles, "TEXT", "fly", 0);
	if(domGetData(node, _, g_text, 256)) { sprintf(text, "%s%s", text, g_text); }
	sprintf(g_text, "%d", g_fly);
	node = domFindTag(choices, "DATA", "fly", 0);
	node = domFindTag(node, "TEXT", g_text, 0);
	if(domGetData(node, _, g_text, 256)) { sprintf(text, "%s%s      ", text, g_text); }

	node = domFindTag(titles, "TEXT", "model", 0);
	if(domGetData(node, _, g_text, 256)) { sprintf(text, "%s%s", text, g_text); }
	sprintf(g_text, "%d", g_model);
	node = domFindTag(choices, "DATA", "model", 0);
	node = domFindTag(node, "TEXT", g_text, 0);
	if(domGetData(node, _, g_text, 256)) { sprintf(text, "%s%s      ", text, g_text); }

	node = domFindTag(domRoot(), "TELOP", "TELOP1", 0);
	node = domFirstChild(node, "TEXT");
	domSetData(node, "", text);
}

// Black, above and below the page
/* @line 650 */
create_bars(parent)
{
	new bar;


	bar = CreatePlane(parent);
	SetPos(bar, 320.0, 30.0, 0.0, 0);
	SetColor(bar, 0.0, 0.0, 0.0, 1.0);
	SetLocalScale(bar, 640.0, 60.0, 1.0);
	SetOptionI(bar, TAG("ZSRT"), ZSORT_OVERLAY);


	bar = CreatePlane(parent);
	SetPos(bar, 320.0, 418.0, 0.0, 0);
	SetColor(bar, 0.0, 0.0, 0.0, 1.0);
	SetLocalScale(bar, 640.0, 60.0, 1.0);
	SetOptionI(bar, TAG("ZSRT"), ZSORT_OVERLAY);
}

/* @line 672 */
main()
{
	new node;
	new curtain;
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
	new element;
	new per_item;
	new item;
	new old_item;
	new dir;
	new texture;


	SetSystemParam(SYS_PADHELP, 0);
	load_background("bg");
	stop_bgm();

	// What was chosen in the theater
	if(GetArg("opening", g_text, 256)) { g_opening = atoi(g_text); }
	if(GetArg("page", g_text, 256)) { g_page = atoi(g_text); }
	if(GetArg("fly", g_text, 256)) { g_fly = atoi(g_text); }
	if(GetArg("model", g_text, 256)) { g_model = atoi(g_text); }

	write_choices();


	sprintf(g_text, "ext_cube_%02d", g_page);
	element = domFindTag(domRoot(), "DATA", g_text, 0);
	if(0 != element) {
		if(domGetData(element, "num", g_text, 256)) { g_cube_max = atoi(g_text); } // the cubes of the season
		if(domGetData(element, "col_r", g_text, 256)) { g_cube_color[0] = 0.75 * (atof(g_text) / 255.0); }
		if(domGetData(element, "col_g", g_text, 256)) { g_cube_color[1] = 0.75 * (atof(g_text) / 255.0); }
		if(domGetData(element, "col_b", g_text, 256)) { g_cube_color[2] = 0.75 * (atof(g_text) / 255.0); }
		if(domGetData(element, "col_a", g_text, 256)) { g_cube_color[3] = atof(g_text); }
	}
	if(g_cube_max_two > g_cube_max) { g_cube_max_two = g_cube_max; }


	g_menu = domFindTag(domRoot(), "DATA", "menu", 0);

	node = CreateNull(Disp2D(0));
	curtain = create_curtain();
	black = create_black(node);

	show_page_image(node);


	SetSystemParam(SYS_FGBAR_ALPHA, 1);
	open_curtain(curtain, 600.0);


	open_page(node, black);


	read_menu_pos(pos[0], pos[1], pos[2]);
	// Far, then show_menu brings it
	tilt = CreateNull(node);
	SetPos(tilt, 0.0, 0.0, pos[2] - 1000.0, 0);
	SetRot(tilt, 5.0 * g_pi / 180.0, 0.0, 0.0, 0, 0);
	ring = CreateNull(tilt);
	SetPos(ring, pos[0], pos[1], 0.0, 0);


	start_fly(node, g_fly);

	create_season_model(ring, g_model);
	// Nothing flies
	if(0 == g_fly) {
		create_bars(node);
	}


	sprintf(g_text, "ext_cube_%02d", g_page);
	element = domFindTag(domRoot(), "IMG", g_text, 0);
	if(element && domGetData(element, "src", g_text, 256)) {
		for(new i; i < TRY_MAX; i++) {
			imgDecStart(g_text, 0, 0, -1, 100, 0);
			if(wait_image_decode() == IMG_DONE) {
				break;
			}
			sleep;
		}
		texture = imgTexID(); // of all the cubes
	}

	for(new i; i < g_cube_max; i++) {
		cube_nodes[i] = CreateNull(ring);
		cubes[i] = create_season_cube(cube_nodes[i], texture, g_page);
	}

	for(new i; i < ITEM_MAX; i++) {
		anchors[i] = CreateNull(ring);
	}

	title = create_title(ring);

	step = build_ring(per_item, ring, anchors, cubes, item);


	chara = create_character(node);
	update_character(chara, 1, -1);


	fade_info(1.0, 500.0);

	while(ScriptState(title) == SCRIPT_RUNNING) { sleep; } // never reached: title has no script

	light_cubes(cubes, per_item * ITEM_COUNT, per_item * item, 0.0);

	show_menu(tilt, pos, title);

	wave_cube(cube_nodes[item * per_item], 0.0, 1);


	SetSystemParam(SYS_PADHELP, PADHELP_CROSS);
	wait_ms(200); // now the pad

	angle = -85.0;
	dir = 0;


	new telop = CreateNull(node);
	start_telop(telop, "");

	// The loop of the pad
	for(;;)
	{
		new repeated, held, pressed;
		PadState(held, pressed, _, repeated, -1);


		if(repeated & PAD_RIGHT) {
			angle = angle - step;
			item++;
			if(item >= ITEM_COUNT) {
				item = 0;
			}
			dir = DIR_RIGHT;
		}


		else if(repeated & PAD_LEFT) {
			angle = angle + step;
			item--;
			if(item < 0) {
				item = ITEM_COUNT - 1;
			}
			dir = DIR_LEFT;
		}


		else if(repeated & PAD_CROSS) {
			SetSystemParam(SYS_PADHELP, 0);
			play_se(SE_ITEM_CANCEL, SE_VOLUME);
			// The theater, with the same choices
			element = domFindTag(domRoot(), "LINK", "back", 0);
			sprintf(g_text, "opening=%d;page=%d;fly=%d;model=%d", g_opening, g_page, g_fly, g_model);
			domSetData(element, "arg", g_text);
			break;
		}

		// The ring turns
		if(0 != dir) {
			play_se(SE_ITEM_MOVE, SE_VOLUME);
			SetSystemParam(SYS_PADHELP, 0);

			stop_cube(cubes[old_item * per_item]);
			wave_cubes(cube_nodes, dir, per_item, item, old_item);
			turn_menu(ring, anchors, angle);
			light_cubes(cubes, per_item * ITEM_COUNT, per_item * item, 500.0);

			old_item = item;


			while(AnimGetState(ring, ANIM_ROTATE)) { sleep; }
			wait_scripts(cube_nodes, per_item * ITEM_COUNT);

			SetSystemParam(SYS_PADHELP, PADHELP_CROSS);
		}



		// Two hidden characters
		if(held & PAD_SQUARE && pressed & PAD_L1) {
			update_character(chara, 1, 0);
		}
		else if(held & PAD_SQUARE && pressed & PAD_R1) {
			update_character(chara, 1, 1);
		}


		spin_cube(cubes[item * per_item], dir);

		dir = 0;

		sleep;
	}


	SendMessage(chara, TAG("RUN"), TAG("STP"), 0, 0, 0);
	close_curtain(curtain);
	Destroy(node);
	open_link(element);
}
