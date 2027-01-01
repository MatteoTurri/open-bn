// The opening: the logo comes near, and its second half swings like a hammer

#if defined _opening_logo_included
	#endinput
#endif
#define _opening_logo_included

const DOT_COLUMNS = 12; // around the logo
const DOT_ROWS = 6; // one inside the other

new g_logo1;
new g_logo2;
new g_dots[DOT_COLUMNS][DOT_ROWS];
new g_logo_state;
new Float:g_logo_alpha;

/* @line 81 */
stock set_logo_state(state)
{
	g_logo_state = state;
}

// The columns 3 and 9 of the circle stay empty: the right and the left
/* @line 93 */
stock is_logo_dot(column)
{
	if(3 != column && 9 != column)
	{
		return 1;
	}

	return 0;
}

// Called by main
/* @line 107 */
public SetupOpeningLogo()
{
	create_logo();
}

// The two halves of the logo, and the lights around the second one
/* @line 118 */
stock create_logo()
{
	new url[256];

	g_logo_alpha = 0.0;


	get_tag_attr("IMG", "psnow_a", "src", url, 256);
	load_image(g_logo1, Scene(0), url);


	get_tag_attr("IMG", "psnow_b", "src", url, 256);
	load_image(g_logo2, Scene(0), url);


	SetPos(g_logo2, 0.0, 0.0, -600.0, 0); // redundant as written
	SetPos(g_logo2, 132.0, 0.0, -600.0, 0);


	SetColor(g_logo1, 1.0, 1.0, 1.0, g_logo_alpha);
	SetColor(g_logo2, 1.0, 1.0, 1.0, g_logo_alpha);


	Hide(g_logo2);


	for(new i; i < DOT_ROWS; i++)
	{
		for(new j; j < DOT_COLUMNS; j++)
		{
			g_dots[j][i] = CreatePlane(Scene(0));
			SetColor(g_dots[j][i], 1.0, 1.0 / DOT_COLUMNS * j, 0.0, 1.0 - 1.0 / DOT_ROWS * i);
			SetLocalScale(g_dots[j][i], 10.0, 10.0, 10.0);
			SetPos(g_dots[j][i], 100.0 + 400.0 * sin(g_pi * 2 / DOT_COLUMNS * j), 400.0 * cos(g_pi * 2 / DOT_COLUMNS * j), -0.1, 0);
			SetRot(g_dots[j][i], 0.0, 0.0, g_pi / DOT_COLUMNS * j, 0, 0);

			Hide(g_dots[j][i]); } }
}

new Float:g_swing_angle;
new g_swing_back;
new Float:g_swing_high; // the two ends of a swing
new Float:g_swing_low;

/* @line 166 */
stock show_first_dots()
{
	for(new i; i < 1; i++)
	{
		for(new j; j < DOT_COLUMNS; j++)
		{
			if(is_logo_dot(j) == 1)
			{
				Show(g_dots[j][i]);
			}
		}
	}
}

// From red to yellow, turned by some places
/* @line 186 */
stock set_dots_color(turn)
{
	new Float:alpha;


	for(new i; i < DOT_ROWS; i++)
	{
		for(new j; j < DOT_COLUMNS; j++)
		{
			if(is_logo_dot(j) == 1)
			{
				alpha = 1.0 - 1.0 / DOT_ROWS * i;
				alpha = alpha * g_logo_alpha;

				SetColor(g_dots[j][i], 1.0, 1.0 / DOT_COLUMNS * ((j + turn) % DOT_COLUMNS), 0.0, alpha);
			}
			turn++;
		}
		turn++;
	}
}

// The second half swings like a hammer, each time less, until it is almost straight
/* @line 229 */
stock swing_logo(count)
{
	new Float:step;


	SetRot(g_logo2, 0.0, 0.0, g_swing_angle, 0, 0);

	// It goes up
	if(count <= 10)
	{
		step = 100.0 * (g_pi / 180.0) / 10.0;
		g_swing_angle = g_swing_angle + step;
		if(count == 10)
		{
			g_swing_high = g_swing_angle;
			g_swing_low = 35.0 * -(g_pi / 180.0);




			bg_play_se(PSE_LOGO_SWING, 96);
		}
	}
	else
	{

		// The next swing
		if(0 == (count - 10) % 4)
		{

			g_swing_back = 0 == g_swing_back ? 1 : 0;




			g_swing_high = g_swing_high - 4.9 * (g_pi / 180.0);
			g_swing_low = g_swing_low + 2.95 * (g_pi / 180.0);


			if(g_swing_low >= 0.0)
			{
				g_swing_low = 0.0;
			}
			if(g_swing_high <= 0.0)
			{
				g_swing_high = 0.0;
			}
		}


		g_swing_angle = (g_swing_low - g_swing_high) / 4.0;


		if(0 == g_swing_back)
		{
			g_swing_angle = g_swing_angle * ((count - 10) % 4);
		}
		else
		{

			g_swing_angle = g_swing_angle * (4 - (count - 10) % 4);
		}
		g_swing_angle = g_swing_angle + g_swing_high;
	}
}

/* @line 301 */
stock turn_dots(&turn)
{
	turn--;
	turn = turn % DOT_COLUMNS;
}

// Until the logo reaches the camera
/* @line 318 */
public OpeningExec()
{
	new Float:z = -800.0;
	new Float:radius = 400.0;
	new count;
	new Float:size = 10.0;
	new turn;
	new rows = 1;
	new Float:x = 320.0;
	new unused;
	new done;



	set_logo_state(0);


	x = 320.0; // redundant as written


	g_swing_angle = 40.0 * (-g_pi / 180.0);
	g_swing_back = 0;




	// One step at each frame
	while(0 == done)
	{


		switch(g_logo_state)
		{
			case 0: // the logo comes near
			{




				SetPos(g_logo1, 0.0, 0.0, z, 0);


				z = 25.0 + z;


				SetColor(g_logo1, 1.0, 1.0, 1.0, g_logo_alpha);
				SetColor(g_logo2, 1.0, 1.0, 1.0, g_logo_alpha);

				g_logo_alpha = 0.025 + g_logo_alpha;
				if(g_logo_alpha >= 1.0)
				{
					g_logo_alpha = 1.0;
				}


				if(0.0 == z)
				{

					SetColor(g_logo1, 1.0, 1.0, 1.0, 1.0);
					SetColor(g_logo2, 1.0, 1.0, 1.0, 1.0);


					show_first_dots();

					set_logo_state(1);




					bg_play_se(PSE_LOGO_LIGHTS, 96);
				}
			}
			case 1: // the lights close in
			{




				radius = -20.0 + radius;
				if(radius <= 30.0)
				{
					radius = 30.0;
				}


				for(new i; i < rows; i++)
				{

					for(new j; j < DOT_COLUMNS; j++)
					{
						if(is_logo_dot(j) == 1)
						{
							Show(g_dots[j][i]);

							SetLocalScale(g_dots[j][i], size + i, size + i, size + i);


							new Float:angle = 2.0 * g_pi / DOT_COLUMNS * j;
							new Float:dist = radius + i * 5;
							SetPos(g_dots[j][i], 100.0 + sin(angle) * dist, cos(angle) * dist, -0.1, 0);
						}
					}
				}



				set_dots_color(turn);


				if(radius > 30.0)
				{

					rows++;
					if(rows >= DOT_ROWS)
					{
						rows = DOT_ROWS;
					}
				}
				else
				{


					for(new k; k < DOT_COLUMNS; k++)
					{
						Hide(g_dots[k][rows]); // NOTE: bug: at first one past the last: hides the first ring
					}
					rows--;
					if(rows <= 1)
					{
						rows = 1;
					}
				}

				if(count & 3)
				{

					turn_dots(turn);
				}

				size = size - 0.5;
				if(size <= 5.0)
				{
					size = 5.0;
				}

				count++;
				if(count == 60) {

					set_logo_state(2);
					SetRot(g_logo2, 0.0, 0.0, 0.0, 0, 0);
					count = 0;


					Show(g_logo2);
				}
			}
			case 2: // the second half comes in and swings
			{




				SetPos(g_logo2, x, 0.0, z, 0);
				x = -18.0 + x;
				if(x <= 132.0)
				{
					x = 132.0;
				}


				swing_logo(count);



				set_dots_color(turn);

				if(count & 3)
				{
					turn--;
					turn = turn % DOT_COLUMNS;
				}

				count++;
				if(count == 60) {


					for(new m = 1; m < rows; m++)
					{
						for(new n; n < DOT_COLUMNS; n++)
						{
							Hide(g_dots[n][m]);
						}
					}
					set_logo_state(3);
					count = 0;
				}
			}
			case 3: // only the lights turn
			{




				set_dots_color(turn);

				if(count & 3)
				{
					turn--;
					turn = turn % DOT_COLUMNS;
				}

				count++;

				if(count == 150) {

					set_logo_state(4);





					bg_play_se(PSE_LOGO_AWAY, 96);
				}
			}
			case 4: // all of it flies to the camera
			{




				g_logo_alpha = g_logo_alpha - 0.035;
				if(g_logo_alpha <= 0.0)
				{
					g_logo_alpha = 0.0;
				}
				SetColor(g_logo1, 1.0, 1.0, 1.0, g_logo_alpha);
				SetColor(g_logo2, 1.0, 1.0, 1.0, g_logo_alpha);


				set_dots_color(turn);
				for(new q; q < DOT_ROWS; q++)
				{
					for(new s; s < DOT_COLUMNS; s++)
					{
						if(is_logo_dot(s) == 1)
						{
							AnimColor(g_dots[s][q], 1.0, 1.0, 1.0, 1.0, 300.0, g_logo_alpha, ANIM_FUNC_LINEAR);
						}
					}
				}

				count++;
				if(count & 3) {


					turn_dots(turn);
				}


				SetPos(g_logo1, 0.0, 0.0, z, 0);
				SetPos(g_logo2, 132.0, 0.0, z, 0);
				for(new u; u < DOT_ROWS; u++)
				{
					for(new v; v < DOT_COLUMNS; v++)
					{
						if(is_logo_dot(v) == 1)
						{
							SetPos(g_dots[v][u], 100.0 + sin(g_pi * 2 / DOT_COLUMNS * v) * radius,
									cos(g_pi * 2 / DOT_COLUMNS * v) * radius, -0.1 + z, 0);
						}
					}
				}



				z = 25.0 + z;
				if(z >= 600.0)
				{

					z = 600.0;


					done = 1;
				}
			}
		}


		sleep;
	}


	Destroy(g_logo1);
	Destroy(g_logo2);
	for(new a; a < DOT_COLUMNS; a++)
	{
		for(new b; b < DOT_ROWS; b++) {
			Destroy(g_dots[a][b]);
		}
	}
}
