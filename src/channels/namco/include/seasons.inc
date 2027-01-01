// The same as season.inc, with every season in one script: the user chooses them in the theater

#if defined _seasons_included
	#endinput
#endif
#define _seasons_included

const TRY_MAX = 10;

// The numbers that the theater gives
const SEASON_XMAS = 1;
const SEASON_YEAR = 2;
const SEASON_VALENTINE = 3;
const SEASON_HINA = 4; // the festival of the dolls
const SEASON_SPRING = 5;
const SEASON_JUNE = 6;
const SEASON_JULY = 7;

new g_title; // the text over the page: a line, and more lines
new g_info;
new g_info_plate; // behind them
new Float:g_info_pos[2];
new Float:g_info_color[4];
new Float:g_cube_color[4] = {0.39, 0.39, 0.78, 0.3};
new g_menu; // the DATA element of the menu
new g_cube_max = CUBE_MAX;
new g_cube_max_two = 46; // only checked
new g_opening; // the four choices of the theater
new g_page;
new g_fly;
new g_model;
new g_text[256]; // for the attributes

// What flies over the page
/* @line 19 */
stock start_fly(parent, season)
{
	new node;
	new element;
	new id[8];

	sprintf(id, "fly_%02d", season);
	element = domFindTag(domRoot(), "IMG", id, 0);
	if(0 == element) {
		return;
	}
	if(domGetData(element, "src", g_text, 256)) {
		node = CreateNull(parent);
		sprintf(g_text, "src=%s", g_text); // its argument
		AttachScript(node, _, id, g_text);
	}
}

// In the middle of the ring
/* @line 40 */
stock create_season_model(parent, season)
{
	new model;
	new element;

	sprintf(g_text, "season_%02d", season);
	element = domFindTag(domRoot(), "MODEL", g_text, 0);
	if(0 == element) {
		return;
	}
	if(!domGetData(element, "src", g_text, 256)) {
		return;
	}
	for(new i; i < TRY_MAX; i++) {
		modelLoadStart(g_text, 0);
		if(wait_model_load() == 1) {
			break;
		}
		sleep;
	}

	switch(season) {
		case SEASON_XMAS: {
			new Float:pos[2];
			// Three snowmen, in a triangle
			for(new i; i < 3; i++) {
				pos[0] = 120.0 * cos(360.0 / 3.0 * i * g_pi / 180.0);
				pos[1] = 120.0 * sin(360.0 / 3.0 * i * g_pi / 180.0);

				model = CreateModel(parent);
				SetModel(model, get_model());
				SetPos(model, pos[0], 0.0, pos[1], 0);
				SetScale(model, 0.15, 0.15, 0.15);
				SetColor(model, 0.75, 0.75, 0.75, 0.0);
				SetOptionI(model, TAG("FADE"), 2);
				SetOptionI(model, TAG("FACE"), FACE_BOTH);
				SetOptionI(model, TAG("MOT"), 0);
				SetOptionI(model, TAG("PIXT"), 101);
				SetOptionI(model, TAG("PIXW"), 31);
				SetOptionF(model, TAG("MOTI"), 0.1);
				SetOptionF(model, TAG("ZOFS"), 110.0);
				listAddLast(model); // show_menu lights the ones of the list
				model = 0; }
		}

		case SEASON_YEAR: {
			model = CreateModel(parent);
			SetModel(model, get_model());
			SetScale(model, 0.3, 0.3, 0.3);
			SetColor(model, 0.75, 0.75, 0.75, 0.0);
			SetOptionI(model, TAG("MOT"), 0);
			SetOptionF(model, TAG("MOTI"), 0.1);
			SetOptionF(model, TAG("ZOFS"), 300.0);
			listAddLast(model); }

		case SEASON_VALENTINE: {
			model = CreateModel(parent);
			SetModel(model, get_model());
			SetScale(model, 0.3, 0.3, 0.3);
			SetColor(model, 0.75, 0.75, 0.75, 0.0);
			SetOptionI(model, TAG("MOT"), 0);
			SetOptionF(model, TAG("MOTI"), 0.1);
			SetOptionF(model, TAG("ZOFS"), 200.0);
			listAddLast(model); }

		case SEASON_HINA: {
			model = CreateModel(parent);
			SetLocalScale(model, 0.4, 0.4, 0.4);
			SetColor(model, 0.75, 0.75, 0.75, 0.0);
			SetModel(model, get_model());
			SetOptionI(model, TAG("MOT"), 0);
			SetOptionF(model, TAG("MOTI"), 0.1);
			SetOptionI(model, TAG("PIXW"), 31);
			SetOptionI(model, TAG("PIXT"), 101);
			SetOptionF(model, TAG("ZOFS"), 200.0);
			listAddLast(model); }

		case SEASON_SPRING: {
			model = CreateModel(parent);
			SetLocalScale(model, 0.3, 0.3, 0.3);
			SetColor(model, 0.75, 0.75, 0.75, 0.0);
			SetModel(model, get_model());
			SetOptionI(model, TAG("MOT"), 0);
			SetOptionF(model, TAG("MOTI"), 0.1);
			SetOptionI(model, TAG("PIXW"), 31);
			SetOptionI(model, TAG("PIXT"), 101);
			SetOptionF(model, TAG("ZOFS"), 200.0);
			listAddLast(model); }

		case SEASON_JUNE: {
			model = CreateModel(parent);
			SetLocalScale(model, 4.5, 4.5, 4.5);
			SetColor(model, 0.75, 0.75, 0.75, 0.0);
			SetModel(model, get_model());
			SetOptionI(model, TAG("MOT"), 0);
			SetOptionF(model, TAG("MOTI"), 0.1);
			SetOptionF(model, TAG("MOTS"), 10.0);
			SetOptionI(model, TAG("PIXW"), 31);
			SetOptionI(model, TAG("PIXT"), 101);
			SetOptionF(model, TAG("ZOFS"), 200.0);
			listAddLast(model); }

		case SEASON_JULY: {
			model = CreateModel(parent);
			SetLocalScale(model, 15.0, 15.0, 15.0);
			SetColor(model, 0.75, 0.75, 0.75, 0.0);
			SetRot(model, 0.0, -90.0 * g_pi / 180.0, 0.0, 0, 0);
			SetModel(model, get_model());
			SetOptionI(model, TAG("MOT"), 0);
			SetOptionF(model, TAG("MOTI"), 0.1);
			SetOptionF(model, TAG("MOTS"), 10.0);
			SetOptionI(model, TAG("PIXW"), 31);
			SetOptionI(model, TAG("PIXT"), 101);
			SetOptionF(model, TAG("ZOFS"), 200.0);
			listAddLast(model);
		}
	}
}

/* @line 162 */
stock create_season_cube(parent, texture, season)
{
	new cube;

	switch(season) {
		case SEASON_XMAS: {
			cube = CreatePrim(parent);
			SetColor(cube, 0.75, 0.75, 0.75, 0.0);
			SetScale(cube, 35.0, 20.0, 35.0);
			SetOptionI(cube, TAG("TYPE"), PRIM_BALL);
			SetOptionI(cube, TAG("LIT"), 1);
			SetOptionF(cube, TAG("ZOFS"), 100.0);
			SetOptionF(cube, TAG("DIVL"), 0.0); // the fewest divisions
			SetTexture(cube, texture, 0, -1); }

		case SEASON_YEAR: {
			cube = CreatePrim(parent);
			SetColor(cube, 0.75, 0.75, 0.75, 0.0);
			SetScale(cube, 20.0, 20.0, 20.0);
			SetTexture(cube, texture, 0, -1);
			SetOptionI(cube, TAG("TYPE"), PRIM_BALL);
			SetOptionI(cube, TAG("PNUM"), 6);
			SetOptionF(cube, TAG("ZOFS"), 10.0);
			SetOptionF(cube, TAG("DIVU"), 10.0);
			SetOptionF(cube, TAG("DIVV"), 10.0); }

		case SEASON_VALENTINE: {
			cube = CreatePrim(parent);
			SetColor(cube, 0.75, 0.75, 0.75, 0.0);
			SetScale(cube, 20.0, 20.0, 20.0);
			SetTexture(cube, texture, 0, -1);
			SetOptionI(cube, TAG("TYPE"), PRIM_BALL);
			SetOptionI(cube, TAG("PNUM"), 6);
			SetOptionF(cube, TAG("ZOFS"), 10.0);
			SetOptionF(cube, TAG("DIVU"), 10.0);
			SetOptionF(cube, TAG("DIVV"), 10.0);
			SetOptionF(cube, TAG("AMB"), 250.0 / 255.0, 129.0 / 255.0, 156.0 / 255.0, 0.5); }

		case SEASON_HINA: {
			cube = CreatePrim(parent);
			SetColor(cube, 0.75, 0.75, 0.75, 0.0);
			SetScale(cube, 30.0, 20.0, 30.0);
			SetTexture(cube, texture, 0, -1);
			SetOptionI(cube, TAG("TYPE"), PRIM_BALL);
			SetOptionF(cube, TAG("ZOFS"), 10.0);
			SetOptionF(cube, TAG("DIVU"), 10.0);
			SetOptionF(cube, TAG("DIVV"), 10.0);
			SetOptionF(cube, TAG("AMB"), 0.6, 0.6, 0.6, 0.3); }

		case SEASON_SPRING: {
			cube = CreatePrim(parent);
			SetColor(cube, 0.75, 0.75, 0.75, 0.0);
			SetScale(cube, 15.0, 20.0, 15.0);
			SetTexture(cube, texture, 0, -1);
			SetOptionI(cube, TAG("TYPE"), PRIM_BALL);
			SetOptionF(cube, TAG("ZOFS"), 10.0);
			SetOptionF(cube, TAG("DIVU"), 10.0);
			SetOptionF(cube, TAG("DIVV"), 10.0);
			SetOptionF(cube, TAG("AMB"), 196.0 / 255.0, 223.0 / 255.0, 155.0 / 255.0, 0.3); }

		case SEASON_JUNE, SEASON_JULY: {
			cube = CreatePrim(parent);
			SetColor(cube, 0.75, 0.75, 0.75, 0.0);
			SetScale(cube, 25.0, 20.0, 25.0);
			SetTexture(cube, texture, 0, -1);
			SetOptionI(cube, TAG("TYPE"), PRIM_BALL);
			SetOptionF(cube, TAG("ZOFS"), 10.0);
			SetOptionF(cube, TAG("DIVU"), 10.0);
			SetOptionF(cube, TAG("DIVV"), 10.0);
			SetOptionF(cube, TAG("AMB"), 0.6, 0.6, 0.8, 0.3); }

		default: { // the cube of every day
			cube = CreatePrim(parent);
			SetColor(cube, 0.75, 0.75, 0.75, 0.0);
			SetOptionF(cube, TAG("ZOFS"), 100.0);
			SetScale(cube, 20.0, 20.0, 20.0);
			SetOptionI(cube, TAG("TYPE"), PRIM_CUBE);
			SetOptionI(cube, TAG("ALPH"), BLEND_ADD);
			SetTexture(cube, texture, 0, -1);
		}
	}

	return cube;
}

/* @line 250 */
stock show_season_title(title, season)
{
	switch(season) {

		case SEASON_XMAS: { SetColor(title, 1.0, 1.0, 1.0, 0.5); }

		default: { // its light is added
			SetColor(title, 0.2, 0.2, 0.2, 1.0);
			SetOptionI(title, TAG("ALPH"), BLEND_ADD);
		}
	}
}
