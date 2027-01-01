// gallery/gallery_theater.bnx: Small 2.1.0, sc -d1 -t0 -\ -C+ -P+ -;+ KIT=8
// The theater: a table to choose the opening, the page, what flies and the model of a season

#define WITH_WND_VAR
#include <bn>
#include "background.inc"
/* @files 1 */
#include "bgm.inc"
/* @files 1 */
#include "theater.inc"

const CHOICE_MAX = 4; // opening, page, what flies, model
const COLUMN_MAX = 5; // the names of the rows, then the choices
const ROW_MAX = 14;
const LINE_MAX = 7; // rows on the screen
const NOTES_MAX = 6; // of the columns, and of the button

new Float:g_bar_color[4] = {0.0, 0.0, 0.0, 0.5};
new Float:g_knob_color[4] = {0.5, 1.0, 1.0, 1.0};
new g_bar; // where the rows are
new g_knob;
new Float:g_crop[4] = {0.0, 0.0, 0.5, 1.0}; // half an image: 0.0 the plain one, 0.5 the lit one
new g_row_tex[COLUMN_MAX][ROW_MAX];
new g_row_count;

// The rows from this one, with the chosen ones lit
/* @line 35 */
show_rows(cells[][], first, chosen[], with_sound)
{
	if(with_sound == 1) {
		play_se(SE_ITEM_MOVE, SE_VOLUME);
	}

	for(new i; i < COLUMN_MAX; i++) {
		for(new j; j < LINE_MAX; j++) {
			SetTexture(cells[i][j], g_row_tex[i][first + j], 0, -1);
			if(i > 0) { // not the names of the rows
				g_crop[0] = 0.0;
				SetOptionP(cells[i][j], TAG("CROP"), g_crop, 4);
			}
		}
		if(i > 0) {
			if(chosen[i - 1] >= first && chosen[i - 1] < first + LINE_MAX) {
				g_crop[0] = 0.5;
				SetOptionP(cells[i][chosen[i - 1] - first], TAG("CROP"), g_crop, 4);
			}
		}
	}
}

// What is chosen in a column, over it
/* @line 61 */
create_choice(parent, cell, Float:y)
{
	new plane;
	new Float:x;
	new Float:scale[2];

	GetPos(cell, x, _, _, 0);
	GetLocalScale(cell, scale[0], scale[1]);

	plane = CreatePlane(parent);
	SetPos(plane, x, y, 0.0, 0);
	SetColor(plane, 0.75, 0.75, 0.45, 1.0);
	SetOptionF(plane, TAG("ZOFS"), 2.0);
	SetLocalScale(plane, scale[0], scale[1], 1.0);
	SetOptionP(plane, TAG("CROP"), g_crop, 4);

	return plane;
}

/* @line 83 */
create_column(parent, id[], cells[], column, has_light)
{
	new Float:pos[2];
	new Float:step;
	new node;

	node = domFindTag(domRoot(), "IMG", id, 0);
	if(domGetData(node, "pos_x", g_text, 256)) { pos[0] = atof(g_text); }
	if(domGetData(node, "pos_y", g_text, 256)) { pos[1] = atof(g_text); }
	if(domGetData(node, "step", g_text, 256)) { step = atof(g_text); }
	if(domGetData(node, "src", g_text, 256)) {
		if(!load_image(g_text, 1)) {
			return;
		}

		for(new i; i < g_row_count; i++) {
			imgTrimStart(0, imgHeight() / g_row_count * i, imgWidth(), imgHeight() / g_row_count);
			if(wait_image_trim() == IMG_DONE) {
				imgKeepTex(imgTexID()); // released at the end
				g_row_tex[column][i] = imgTexID();
			}
		}

		for(new i; i < LINE_MAX; i++) {
			cells[i] = CreatePlane(parent);
			SetPos(cells[i], pos[0], pos[1], 0.0, 0);
			SetColor(cells[i], 0.75, 0.75, 0.75, 1.0);
			SetTexture(cells[i], g_row_tex[column][i], 0, -1);
			SetOptionF(cells[i], TAG("ZOFS"), 2.0);
			if(has_light == 1) { // the right half is the lit one
				SetLocalScale(cells[i], float(imgTexOrgWidth() / 2), float(imgTexOrgHeight()), 1.0);
				SetOptionP(cells[i], TAG("CROP"), g_crop, 4);
			} else {
				SetLocalScale(cells[i], float(imgTexOrgWidth()), float(imgTexOrgHeight()), 1.0);
			}
			pos[1] += step;
		}
	}
}

/* @line 126 */
move_focus(focus, cell, with_sound)
{
	new Float:pos[2];
	new Float:scale[2];

	if(with_sound == 1) {
		play_se(SE_ITEM_MOVE, SE_VOLUME);
	}

	GetPos(cell, pos[0], pos[1], _, 0);
	GetLocalScale(cell, scale[0], scale[1]);
	SetPos(focus, pos[0], pos[1], 0.0, 0);
	SetColor(focus, 0.75, 0.75, 0.75, 1.0);
	SetLocalScale(focus, scale[0], scale[1], 1.0);
	wait_ms(50);
}

// The first column chooses the row in all the others
/* @line 147 */
is_new_choice(chosen[], column, row)
{
	if(0 == column) {
		for(new i; i < CHOICE_MAX; i++) {
			if(chosen[i] != row) {
				return 1;
			}
		}
	}
	else if(chosen[column - 1] != row) {
		return 1;
	}

	return 0;
}

// The help of a column, or of the button
/* @line 166 */
show_notes(notes, index, cell)
{
	new Float:crop[4] = {0.0, 0.0, 1.0, 1.0};
	new Float:pos[2];

	crop[1] = 1.0 / float(NOTES_MAX) * index;
	crop[3] = 1.0 / float(NOTES_MAX);

	GetPos(cell, pos[0], pos[1], _, 0);
	SetPos(notes, pos[0] + (0 == index || index == NOTES_MAX - 1 ? -16.0 : 0.0), pos[1] + (0 == index || index == NOTES_MAX - 1 ? -46.0 : -100.0), 0.0, 0);
	SetOptionP(notes, TAG("CROP"), crop, 4);
}

/* @line 182 */
main()
{
	new curtain;
	new node;
	new background[4];
	new cells[COLUMN_MAX][LINE_MAX];
	new choices[CHOICE_MAX];
	new focus;
	new enter;
	new notes;
	new plate;
	new Float:knob_height;
	new Float:knob_y;
	new Float:bar_height;
	new Float:pos[2];
	new element;
	new chosen[CHOICE_MAX];
	new row;
	new column;
	new on_enter;
	new line;
	new link[4] = "back";


	SetSystemParam(SYS_PADHELP, 0);
	load_background("bg");
	load_sounds();


	node = CreateNull(Disp2D(0));
	SetPos(node, 0.0, 0.5, 0.0, 0);

	curtain = create_curtain(node, 100.0);

	element = domFindTag(domRoot(), "PAGE", "theater", 0); // redundant as written

	// Back from the page
	if(GetArg("opening", g_text, 256)) { chosen[0] = atoi(g_text); }
	if(GetArg("page", g_text, 256)) { chosen[1] = atoi(g_text); }
	if(GetArg("fly", g_text, 256)) { chosen[2] = atoi(g_text); }
	if(GetArg("model", g_text, 256)) { chosen[3] = atoi(g_text); }


	create_background(node, background, domRoot(), "bg", 0.0, 1.0, -1);
	if(0 == background[0]) {
		return;
	}


	element = domFindTag(domRoot(), "DATA", "menu", 0);
	if(domGetData(element, "num", g_text, 256)) { g_row_count = atoi(g_text); }

	create_column(node, "title", cells[0], 0, 0);

	create_column(node, "menu_opening", cells[1], 1, 1);
	create_column(node, "menu_page", cells[2], 2, 1);
	create_column(node, "menu_fly", cells[3], 3, 1);
	create_column(node, "menu_model", cells[4], 4, 1);

	element = domFindTag(domRoot(), "DATA", "choice", 0);
	if(domGetData(element, "pos_y", g_text, 256)) { pos[1] = atof(g_text); }
	for(new i; i < CHOICE_MAX; i++) {
		choices[i] = create_choice(node, cells[i + 1][0], pos[1]);
		SetTexture(choices[i], g_row_tex[i + 1][chosen[i]], 0, -1);
	}


	enter = create_item(node, domRoot(), "enter", -1);
	SetColor(enter, 0.75, 0.75, 0.75, 1.0);
	SetOptionF(enter, TAG("ZOFS"), 4.0);
	SetLocalScale(enter, float(imgTexWidth() / 2), float(imgTexHeight()), 1.0);
	SetOptionP(enter, TAG("CROP"), g_crop, 4);


	focus = create_item(node, domRoot(), "focus", -1);
	SetColor(focus, 0.75, 0.75, 0.75, 1.0);
	SetOptionI(focus, TAG("ALPH"), BLEND_ADD);
	SetOptionF(focus, TAG("ZOFS"), 10.0);


	notes = create_item(node, domRoot(), "notes", -1);
	SetScale(notes, 1.0, 1.0 / float(NOTES_MAX), 1.0);
	SetColor(notes, 0.75, 0.75, 0.75, 1.0);
	SetOptionF(notes, TAG("ZOFS"), 5.1);

	plate = CreatePlane(notes);
	SetPos(plate, 4.0, 10.0, 0.0, 0);
	SetColor(plate, 0.0, 0.0, 0.0, 0.5);
	SetOptionF(plate, TAG("ZOFS"), 5.0);
	SetLocalScale(plate, float(imgTexWidth()), float(imgTexHeight()), 1.0);


	element = domFindTag(domRoot(), "DATA", "scroll", 0);
	if(domGetData(element, "pos_x", g_text, 256)) { pos[0] = atof(g_text); }
	if(domGetData(element, "pos_y", g_text, 256)) { pos[1] = atof(g_text); }
	if(domGetData(element, "height", g_text, 256)) { bar_height = atof(g_text); }

	knob_height = bar_height * (float(LINE_MAX) / float(g_row_count));
	knob_y = -bar_height / 2.0 + knob_height / 2.0;

	g_bar = CreatePlane(node);
	SetPos(g_bar, pos[0], pos[1], 0.0, 0);
	SetColor(g_bar, g_bar_color[0], g_bar_color[1], g_bar_color[2], g_bar_color[3]);
	SetLocalScale(g_bar, 4.0, bar_height, 1.0);
	SetOptionF(g_bar, TAG("ZOFS"), 3.0);

	g_knob = CreatePlane(g_bar);
	SetPos(g_knob, 0.0, knob_y, 0.0, 0);
	SetColor(g_knob, g_knob_color[0], g_knob_color[1], g_knob_color[2], g_knob_color[3]);
	SetLocalScale(g_knob, 4.0, knob_height, 1.0);
	SetOptionF(g_knob, TAG("ZOFS"), 3.1);
	SetOptionI(g_knob, TAG("ALPH"), BLEND_ADD);


	show_rows(cells, row, chosen, 0);
	show_notes(notes, column, cells[column][0]);
	move_focus(focus, cells[column][line], 0);
	fade_curtain(curtain, 600.0, 0.0);
	SetSystemParam(SYS_PADHELP, PADHELP_CIRCLE | PADHELP_CROSS);


	for(;;)
	{
		new repeated;
		PadState(_, _, _, repeated, -1);


		if(repeated & PAD_CIRCLE) {
			if(0 == on_enter) { // a cell
				if(is_new_choice(chosen, column, row) == 1) {
					play_se(SE_ITEM_DECIDE, SE_VOLUME);
					SetColor(focus, 0.75, 0.75, 0.75, 1.0);
					// The whole row
					if(0 == column) {
						g_crop[0] = 0.0;
						for(new j; j < CHOICE_MAX; j++) {
							for(new k; k < LINE_MAX; k++) {
								SetOptionP(cells[j + 1][k], TAG("CROP"), g_crop, 4);
							}
						}
						g_crop[0] = 0.5;
						for(new j; j < CHOICE_MAX; j++) {
							SetOptionP(cells[j + 1][line], TAG("CROP"), g_crop, 4);
							chosen[j] = row;
							SetTexture(choices[j], g_row_tex[j + 1][chosen[j]], 0, -1);
						}
					}
					else
					{
						g_crop[0] = 0.0;
						for(new j; j < LINE_MAX; j++) {
							SetOptionP(cells[column][j], TAG("CROP"), g_crop, 4);
						}
						g_crop[0] = 0.5;
						SetOptionP(cells[column][line], TAG("CROP"), g_crop, 4);
						chosen[column - 1] = row;
						SetTexture(choices[column - 1], g_row_tex[column][chosen[column - 1]], 0, -1); } }
			}
			else // the button: the page with these choices
			{
				SetSystemParam(SYS_PADHELP, 0);
				play_se(SE_ITEM_DECIDE, SE_VOLUME);

				SetColor(focus, 0.75, 0.75, 0.75, 1.0);
				AnimScale(focus, 1.5, 1.5, 1.5, 200.0, 0.0, ANIM_FUNC_LINEAR);
				AnimColor(focus, 0.75, 0.75, 0.75, 0.0, 200.0, 0.0, ANIM_FUNC_LINEAR);

				element = domFindTag(domRoot(), "LINK", "top", 0);
				sprintf(g_text, "opening=%d;page=%d;fly=%d;model=%d", chosen[0], chosen[1], chosen[2], chosen[3]);
				domSetData(element, "arg", g_text);

				sprintf(link, "top");
				break;
			}
		}


		else if(repeated & PAD_CROSS) {
			SetSystemParam(SYS_PADHELP, 0);
			play_se(SE_ITEM_CANCEL, SE_VOLUME);

			break;
		}


		else if(repeated & PAD_UP) {
			if(0 == on_enter && row > 0) {
				row--;
				if(line > 0) { // or the rows scroll
					line--;
					move_focus(focus, cells[column][line], 1);
				} else {
					show_rows(cells, row, chosen, 1);
					AnimMoveLine(g_knob, 0.0,
							knob_y + float(row) * (bar_height - knob_height) / (g_row_count - LINE_MAX), 0.0, 100.0, 0.0, ANIM_FUNC_LINEAR);
				}
			}
		}

		else if(repeated & PAD_DOWN) {
			if(0 == on_enter && row < g_row_count - 1) {
				row++;
				if(line < LINE_MAX - 1) {
					line++;
					move_focus(focus, cells[column][line], 1);
				} else {
					show_rows(cells, row - LINE_MAX + 1, chosen, 1);
					AnimMoveLine(g_knob, 0.0,
							knob_y + float(row - LINE_MAX + 1) * (bar_height - knob_height) / (g_row_count - LINE_MAX), 0.0, 100.0, 0.0, ANIM_FUNC_LINEAR);
				}
			}
		}

		else if(repeated & PAD_RIGHT) {
			if(column < COLUMN_MAX - 1) {
				column++;
				move_focus(focus, cells[column][line], 1);
				show_notes(notes, column, cells[column][0]);
			} else if(0 == on_enter) {
				g_crop[0] = 0.5;
				SetOptionP(enter, TAG("CROP"), g_crop, 4);
				move_focus(focus, enter, 1);
				show_notes(notes, NOTES_MAX - 1, enter);
				on_enter = 1;
			}
		}


		else if(repeated & PAD_LEFT) {
			if(on_enter == 1) {
				g_crop[0] = 0.0;
				SetOptionP(enter, TAG("CROP"), g_crop, 4);
				move_focus(focus, cells[column][line], 1);
				show_notes(notes, column, cells[column][0]);
				on_enter = 0;
			} else if(column > 0) {
				column--;
				move_focus(focus, cells[column][line], 1);
				show_notes(notes, column, cells[column][0]);
			}
		}

		// It blinks
		if(ANIM_DONE == AnimGetState(focus, ANIM_COLOR)) {
			new Float:alpha;

			GetColor(focus, _, _, _, alpha);
			AnimColor(focus, 0.75, 0.75, 0.75, 1.0 == alpha ? 0.5 : 1.0, 500.0, 0.0, ANIM_FUNC_ANGULER);
		}

		sleep;
	}


	for(new i; i < COLUMN_MAX; i++) {
		for(new j; j < g_row_count; j++) {
			imgReleaseTex(g_row_tex[i][j]);
		}
	}
	fade_curtain(curtain, 600.0, 1.0);
	Destroy(node);
	open_link(link, 0);
}
