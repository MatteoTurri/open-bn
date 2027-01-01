// 2004-07/top/topbg_normal.bnx: Small 2.1.0, sc -d1 -t0 -\ -C+ -P+ -;+ KIT=8
// The window behind the first page: a grid of dots that light up in waves

#include <bn>

const DOT_COLUMNS = 19;
const DOT_ROWS = 11;
const DOT_COUNT = DOT_COLUMNS * DOT_ROWS;
const DOT_PITCH = 32; // pixels

// What the lights do; L1 goes to the next one
const EFFECT_NONE = 0;
const EFFECT_COLUMNS = 1;
const EFFECT_ROWS = 2;
const EFFECT_RUNNERS = 3;
const EFFECT_WAVES = 4;
const EFFECT_MAX = 5;

const RUNNER_MAX = 7;

const Float:DOT_FADE = -0.02; // of the alpha, in a frame

new Float:g_dot_pos[DOT_COUNT * 3];
new Float:g_dot_axes[DOT_COUNT * 6]; // half width and half height, as two vectors
new Float:g_dot_colors[DOT_COUNT * 4]; // only the alpha changes
new g_dots; // the particles
new g_runner_column[RUNNER_MAX];
new g_runner_row[RUNNER_MAX];
new g_runner_right[RUNNER_MAX]; // its direction, 0 and 0 when it is free
new g_runner_up[RUNNER_MAX];

/* @line 35 */
main()
{
	new path[256];
	domGetData(domFindTag(domRoot(), "DOTIMAGE", "", 0), "name", path, 256); // the image of a dot


	imgDecStart(path, 0, 0, -1, 100, 0);
	wait_image_decode();

	new texture = imgTexID();
	imgKeepTex(texture);

	// A gray page
	new back = CreatePlane(Disp2D(0));
	SetPos(back, 320.0, 240.0, 0.0, Disp2D(0));
	SetColor(back, 0.75, 0.75, 0.75, 1.0);
	SetLocalScale(back, 640.0, 480.0, 1.0);








	// One object for all the dots
	g_dots = CreateParticle(Disp2D(0));

	SetTexture(g_dots, texture, 0, -1);
	SetPos(g_dots, 320.0, 240.0, 0.0, Disp2D(0));
	SetColor(g_dots, 1.0, 1.0, 1.0, 1.0);


	for(new i; i < DOT_COUNT; i++) {
		new column = i % DOT_COLUMNS; // from the bottom left
		new row = i / DOT_COLUMNS;

		g_dot_pos[i * 3 + 0] = -DOT_COLUMNS * DOT_PITCH / 2 + 1.0 * (column * DOT_PITCH) + 0.5 * DOT_PITCH;

		g_dot_pos[i * 3 + 1] = -DOT_ROWS * DOT_PITCH / 2 + 1.0 * (row * DOT_PITCH) + 0.5 * DOT_PITCH;

		g_dot_pos[i * 3 + 2] = 0.0; // x, y, z

		g_dot_axes[i * 6 + 0] = 0.5 * DOT_PITCH;
		g_dot_axes[i * 6 + 1] = 0.0;
		g_dot_axes[i * 6 + 2] = 0.0;
		g_dot_axes[i * 6 + 3] = 0.0;
		g_dot_axes[i * 6 + 4] = 0.5 * DOT_PITCH;
		g_dot_axes[i * 6 + 5] = 0.0;
		// White, almost clear
		g_dot_colors[i * 4 + 0] = 1.0;
		g_dot_colors[i * 4 + 1] = 1.0;
		g_dot_colors[i * 4 + 2] = 1.0;
		g_dot_colors[i * 4 + 3] = 0.1;
	}

	SetOptionI(g_dots, TAG("PNUM"), DOT_COUNT);
	SetOptionP(g_dots, TAG("PPOS"), g_dot_pos, sizeof g_dot_pos);
	SetOptionP(g_dots, TAG("PAXS"), g_dot_axes, sizeof g_dot_axes);
	SetOptionP(g_dots, TAG("PCOL"), g_dot_colors, sizeof g_dot_colors);


	new second = get_seconds();
	new frame_before; // of the last two seconds, not read
	new frame_last;
	new frame;

	new effect = EFFECT_WAVES;
	new start; // always 0

	for(;;)
	{
		new now = get_seconds();
		if(second < now) {
			frame_before = frame_last;
			frame_last = frame;
			second = now;
		}







		// L1: the next effect
		new repeated;
		PadState(_, _, _, repeated, -1);
		if(repeated & PAD_L1) {
			effect++;
			if(effect == EFFECT_MAX) { effect = EFFECT_NONE; }

		}

		if(frame == start) { // only at the first frame
			switch(effect) {
				case EFFECT_NONE: { start_none(); }
				case EFFECT_COLUMNS: { start_columns(start); }
				case EFFECT_ROWS: { start_rows(start); }
				case EFFECT_RUNNERS: { start_runners(start); }
				case EFFECT_WAVES: { start_waves(start); }
			}
		}
		switch(effect) {
			case EFFECT_NONE: { fade_dots(DOT_FADE); }
			case EFFECT_COLUMNS: { update_columns(start, frame); }
			case EFFECT_ROWS: { update_rows(start, frame); }
			case EFFECT_RUNNERS: { update_runners(start, frame); }
			case EFFECT_WAVES: { update_waves(start, frame); }
		}
		SetOptionP(g_dots, TAG("PCOL"), g_dot_colors, sizeof g_dot_colors);

		sleep;
		frame++;
	}
}

// Of the day
/* @line 154 */
get_seconds()
{
	new hour, minute, second;
	time(hour, minute, second);
	return hour * 60 * 60 + minute * 60 + second;
}

// All of them, a little darker or lighter
/* @line 162 */
fade_dots(Float:step)
{
	for(new i; i < DOT_COUNT; i++) {
		new Float:alpha = g_dot_colors[i * 4 + 3] + step;
		if(alpha < 0.1) { alpha = 0.1; }
		if(1.0 < alpha) { alpha = 1.0; }
		g_dot_colors[i * 4 + 3] = alpha;
	}
	SetOptionP(g_dots, TAG("PCOL"), g_dot_colors, sizeof g_dot_colors);
}

/* @line 173 */
start_none()
{
}

/* @line 177 */
start_columns(frame)
{
}

// A column of light, the odd rows from the other side
/* @line 183 */
update_columns(start, frame)
{
	new step = (frame - start) / 4;
	for(new row; row < DOT_ROWS; row++) {
		new dot_column = (0 == row % 2 ? step : DOT_COLUMNS - step - 1) % DOT_COLUMNS;


		new dot_row = row;

		g_dot_colors[(dot_row * DOT_COLUMNS + dot_column) * 4 + 3] = 1.0;
	}
	fade_dots(DOT_FADE);
}

/* @line 197 */
start_rows(frame)
{
}

// A row of light, the odd columns from the other side
/* @line 203 */
update_rows(start, frame)
{
	new step = (frame - start) / 4;
	for(new column; column < DOT_COLUMNS; column++) {
		new dot_column = column;
		new dot_row = (0 == column % 2 ? step : DOT_ROWS - step - 1) % DOT_ROWS;



		g_dot_colors[(dot_row * DOT_COLUMNS + dot_column) * 4 + 3] = 1.0;
	}
	fade_dots(DOT_FADE);
}

// frame is not read
/* @line 219 */
start_runners(frame)
{
	for(new i; i < RUNNER_MAX; i++) {
		g_runner_right[i] = 0;
		g_runner_up[i] = 0;
	}
}

// Lights that run up, down, left or right
/* @line 227 */
update_runners(start, frame)
{
	if(0 == (frame - start) % 5) { // a new one every 5 frames
		new free;
		for(free = 0; free < RUNNER_MAX; free++) {
			if(0 == g_runner_right[free] && 0 == g_runner_up[free]) {
				break;
			}
		}
		if(free < RUNNER_MAX) { // there is room for one more
			g_runner_column[free] = random(DOT_COLUMNS);
			g_runner_row[free] = random(DOT_ROWS);
			switch(random(4)) {
				case 0: { g_runner_right[free] = 0; g_runner_up[free] = -1; } // down
				case 1: { g_runner_right[free] = 1; g_runner_up[free] = 0; } // right
				case 2: { g_runner_right[free] = 0; g_runner_up[free] = 1; } // up
				case 3: { g_runner_right[free] = -1; g_runner_up[free] = 0; } // left
			}

		}
	}
	for(new i; i < RUNNER_MAX; i++) {
		if(0 == g_runner_right[i] && 0 == g_runner_up[i]) {
		} else {
			g_runner_column[i] += g_runner_right[i]; // one dot further
			g_runner_row[i] += g_runner_up[i];
			if(g_runner_column[i] < 0 || DOT_COLUMNS <= g_runner_column[i] || g_runner_row[i] < 0 || DOT_ROWS <= g_runner_row[i])
			{
				g_runner_right[i] = 0;
				g_runner_up[i] = 0;
			} else {
				new column = g_runner_column[i];
				new row = g_runner_row[i];

				g_dot_colors[(row * DOT_COLUMNS + column) * 4 + 3] = 1.0;
			}
		}
	}
	fade_dots(DOT_FADE);
}

/* @line 268 */
start_waves(frame)
{
}

/* @line 274 */
update_waves(start, frame)
{
	new step = (frame - start) / 5;
	for(new row; row < DOT_ROWS; row++) {
		for(new column; column < DOT_COLUMNS; column++) {
			new Float:alpha = 0.5 + 0.5 * cos(0.25 * (column - row - step)); // the waves go to the bottom right
			alpha = 0.1 + 0.9 * (alpha * alpha);
			g_dot_colors[(row * DOT_COLUMNS + column) * 4 + 3] = alpha;
		}
	}
}
