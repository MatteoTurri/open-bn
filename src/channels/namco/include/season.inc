// The page in a season: things that fly, a model in the ring, and balls for cubes

#if defined _season_included
	#endinput
#endif
#define _season_included

const TRY_MAX = 10;

// What flies over the page
/* @line 11 */
stock start_fly(parent)
{
	new node;

	if(get_tag_attr("IMG", "fly", "src", g_text, 256)) {
		node = CreateNull(parent);
		sprintf(g_text, "src=%s", g_text); // its argument
		AttachScript(node, _, "fly", g_text);
	}
}

// The model of the season, in the middle of the ring
/* @line 25 */
stock create_season_model(parent)
{
	new model;

	if(get_tag_attr("MODEL", "season", "src", g_text, 256)) {
		for(new i; i < TRY_MAX; i++) {
			modelLoadStart(g_text, 0);
			sleep;
			if(wait_model_load() == 1) {
				break;
			}
		}
		model = CreateModel(parent);
		SetLocalScale(model, 14.0, 14.0, 14.0);
		SetColor(model, 0.75, 0.75, 0.75, 0.0);
		SetRot(model, 0.0, 45.0 * g_pi / 180.0, 0.0, 0, 0);
		SetModel(model, get_model());
		SetOptionI(model, TAG("MOT"), 0);
		SetOptionF(model, TAG("MOTS"), 6.0);
		SetOptionI(model, TAG("PIXW"), 31);
		SetOptionI(model, TAG("PIXT"), 101);
		SetOptionF(model, TAG("ZOFS"), 200.0);
		listAddLast(model); // show_menu lights the ones of the list
	}
}

/* @line 54 */
stock create_season_cube(parent, texture)
{
	new cube;

	cube = CreatePrim(parent);
	SetColor(cube, 0.75, 0.75, 0.75, 0.0);
	SetScale(cube, 20.0, 20.0, 20.0);
	SetTexture(cube, texture, 0, -1);
	SetOptionI(cube, TAG("TYPE"), PRIM_BALL);
	SetOptionF(cube, TAG("ZOFS"), 10.0);
	SetOptionF(cube, TAG("DIVU"), 10.0);
	SetOptionF(cube, TAG("DIVV"), 10.0);

	return cube;
}

// Its light is added
/* @line 73 */
stock show_season_title(title)
{
	SetColor(title, 0.2, 0.2, 0.2, 1.0);
	SetOptionI(title, TAG("ALPH"), BLEND_ADD);
}
