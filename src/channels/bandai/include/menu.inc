// The buttons in the menu of the triangles

const SE_NOT_READY = 34; // of the system

// To the ring above
/* @line 5 */
stock push_up()
{
	switch(APP_STATUS)
	{
		case STATUS_TOP:
		{
		}
		case STATUS_RINGS:
		{
			if(g_ring <= 0) { return; }


			sndSePlay(SE_CURSOR);

			// The light goes off
			AnimColor(g_glow, 1.0, 1.0, 1.0, 0.0, 100.0, 0.0, ANIM_FUNC_LINEAR);

			// The ring that loses the focus
			SetColor(g_triangles[g_ring], 1.0, 1.0, 1.0, 0.2);
			for(new i; i < ITEM_MAX; i++) {
				SetColor(g_corners[g_ring][i], 1.0, 1.0, 1.0, 0.2);
			}
			g_ring--;
			show_labels();

			// And the one that gets it
			SetColor(g_triangles[g_ring], 1.0, 1.0, 1.0, 0.8);
			for(new i; i < ITEM_MAX; i++) {
				SetColor(g_corners[g_ring][i], 1.0, 1.0, 1.0, 0.8);
			}

			new Float:x, Float:y, Float:z; // the light moves onto it
			GetPos(g_triangles[g_ring], x, y, z, 0);
			SetPos(g_glow, x, y, z, 0);


			while(ANIM_DONE != AnimGetState(g_glow, ANIM_COLOR)) {
				wait_ms(100);
			}
			// And goes on again
			if(g_enabled[g_ring][g_ring_items[g_ring]]) {
				AnimColor(g_glow, 1.0, 1.0, 1.0, 1.0, 100.0, 0.0, ANIM_FUNC_LINEAR);
			}

			// The camera goes there from this ring
			GetPos(g_small_triangle, x, y, z, 0);
			SetPos(g_small_triangle, x, y, 130.0 + z, 0);
		}
		case STATUS_CHANNEL_TEXT:
		{


































































			// The lines move
			if(g_text_scrolls) { SendMessage(g_text, TAG("FOCS"), TAG("LUP"), 0, 0, 0); }

		}
		case STATUS_NEWS_TEXT:
		{

			if(g_text_scrolls) { SendMessage(g_text, TAG("FOCS"), TAG("LUP"), 0, 0, 0); }

		}
		case STATUS_DETAILS:
		{
			// The comment moves
			if(g_text_scrolls) { SendMessage(g_comment_text, TAG("FOCS"), TAG("LUP"), 0, 0, 0); }

		}
	}
}

// To the ring below
/* @line 140 */
stock push_down()
{
	switch(APP_STATUS)
	{
		case STATUS_TOP:
		{
		}
		case STATUS_RINGS:
		{
			if(g_ring >= 2) { return; }

			sndSePlay(SE_CURSOR);

			// The light goes off
			AnimColor(g_glow, 1.0, 1.0, 1.0, 0.0, 100.0, 0.0, ANIM_FUNC_LINEAR);

			// The ring that loses the focus
			SetColor(g_triangles[g_ring], 1.0, 1.0, 1.0, 0.2);
			for(new i; i < ITEM_MAX; i++) {
				SetColor(g_corners[g_ring][i], 1.0, 1.0, 1.0, 0.2);
			}
			g_ring++;
			show_labels();

			// And the one that gets it
			SetColor(g_triangles[g_ring], 1.0, 1.0, 1.0, 0.8);
			for(new i; i < ITEM_MAX; i++) {
				SetColor(g_corners[g_ring][i], 1.0, 1.0, 1.0, 0.8);
			}

			new Float:x, Float:y, Float:z; // the light moves onto it
			GetPos(g_triangles[g_ring], x, y, z, 0);
			SetPos(g_glow, x, y, z, 0);


			while(ANIM_DONE != AnimGetState(g_glow, ANIM_COLOR)) {
				wait_ms(100);
			}
			// And goes on again
			if(g_enabled[g_ring][g_ring_items[g_ring]]) {
				AnimColor(g_glow, 1.0, 1.0, 1.0, 1.0, 100.0, 0.0, ANIM_FUNC_LINEAR);
			}
			// The camera goes there from this ring
			GetPos(g_small_triangle, x, y, z, 0);
			SetPos(g_small_triangle, x, y, z - 130.0, 0);
		}
		case STATUS_CHANNEL_TEXT:
		{














































			// The lines move
			if(g_text_scrolls) { SendMessage(g_text, TAG("FOCS"), TAG("LDWN"), 0, 0, 0); }

		}
		case STATUS_NEWS_TEXT:
		{

			if(g_text_scrolls) { SendMessage(g_text, TAG("FOCS"), TAG("LDWN"), 0, 0, 0); }

		}
		case STATUS_DETAILS:
		{
			// The comment moves
			if(g_text_scrolls) { SendMessage(g_comment_text, TAG("FOCS"), TAG("LDWN"), 0, 0, 0); }

		}
	}
}

// Turns the ring, and its labels with it
/* @line 253 */
stock push_left()
{
	if(g_zooming && APP_STATUS == STATUS_COVERS) { return; } // not while R1 is held



	new ring;
	new labels[3];
	new second_labels[3];
	new item;
	new Float:xs[3];
	new Float:ys[3];
	new Float:scales[3];
	new Float:alphas[3];
	new Float:shifts[3];

	if(STATUS_TOP == APP_STATUS) {
		ring = g_rings[g_ring];
		item = g_top_item;
		// One ring: names on two lines
		for(new i; i < ITEM_MAX; i++) {
			labels[i] = g_top_labels[i][0];
			second_labels[i] = g_top_labels[i][1];
		}
		// Where the names are: right, behind, left
		xs[0] = 430.0;
		xs[1] = 345.0;
		xs[2] = 130.0;
		ys[0] = 300.0;
		ys[1] = 150.0;
		ys[2] = 255.0;
		scales[0] = 1.2;
		scales[1] = 0.6;
		scales[2] = 0.8;
		alphas[0] = 1.0;
		alphas[1] = 0.35;
		alphas[2] = 0.5;
	} else if(APP_STATUS == STATUS_RINGS) {
		ring = g_rings[g_ring];
		// Three rings: names on one line
		for(new i; i < ITEM_MAX; i++) {
			labels[i] = g_labels[g_ring][i];
		}
		item = g_ring_items[g_ring];

		xs[0] = 430.0;
		xs[1] = 345.0;
		xs[2] = 130.0;
		ys[0] = 300.0;
		ys[1] = 150.0;
		ys[2] = 255.0;
		scales[0] = 1.2;
		scales[1] = 0.6;
		scales[2] = 0.8;
		alphas[0] = 1.0;
		alphas[1] = 0.35;
		alphas[2] = 0.5;

		new Float:side; // the names of the first and last ring are above, below

		if(0 == g_ring) {
			side = -1.0;
		} else if(g_ring == 2) {
			side = 1.0;
		}
		shifts[0] = 25.0 * side;
		shifts[1] = 15.0 * side;
		shifts[2] = 20.0 * side;
	}






















































	if(STATUS_TOP == APP_STATUS || APP_STATUS == STATUS_RINGS)
	{



		sndSePlay(SE_WINDOW_CLOSE);


		g_busy = 1;


		new sparks[3]; // a dot of light on each name
		new textures[3];
		new nulls[3]; // not read

		for(new i; i < 3; i++) {
			sparks[i] = CreatePlane(labels[i]);
			SetScale(sparks[i], 10.0, 10.0, 1.0);
			textures[i] = imgGetResource(RES_DOT);
			SetTexture(sparks[i], textures[i], 0);
			AnimColor(sparks[i], 1.0, 1.0, 1.0, 0.8, 200.0, 0.0, ANIM_FUNC_LINEAR);

			nulls[i] = create_null(sparks[i]);
		}

		// The light goes off
		AnimColor(g_glow, 0.0, 0.0, 1.0, 0.0, 100.0, 0.0, ANIM_FUNC_LINEAR);

		if(ANIM_DONE == AnimGetState(ring, ANIM_ROTATE)) {
			new Float:angle; // a third of a turn
			GetRot(ring, _, _, angle, 0, 0);

			angle = angle + 120.0 * (2.0 * g_pi) / 360.0;
			if(angle > 2.0 * g_pi) { angle = angle - 2.0 * g_pi; }

			// Exactly 0, 120 or 240 degrees
			if(0.0 * (2.0 * g_pi) / 360.0 < angle && angle < 1.0 * (2.0 * g_pi) / 360.0) {
				angle = 0.0 * (2.0 * g_pi) / 360.0;
			} else if(119.0 * (2.0 * g_pi) / 360.0 < angle && angle < 121.0 * (2.0 * g_pi) / 360.0) {
				angle = 120.0 * (2.0 * g_pi) / 360.0;
			} else if(239.0 * (2.0 * g_pi) / 360.0 < angle && angle < 241.0 * (2.0 * g_pi) / 360.0) {
				angle = 240.0 * (2.0 * g_pi) / 360.0;
			}

			AnimRotate(ring, 0.0, 0.0, angle, 200.0, 0.0, ANIM_FUNC_ANGULER, 0);

			// The names are not seen on the way
			for(new i; i < 3; i++) { SetColor(labels[i], 0.0, 0.0, 0.0, 0.0); }
			if(STATUS_TOP == APP_STATUS) {
				for(new i; i < 3; i++) { SetColor(second_labels[i], 0.0, 0.0, 0.0, 0.0); }

			}
			// Each name goes where the next one was
			if(0 == item)
			{
				AnimMoveLine(labels[0], xs[1], ys[1] + shifts[1], 0.0, 200.0, 0.0, ANIM_FUNC_ANGULER);

				AnimScale(labels[0], scales[1], scales[1], 1.0, 0.0, 200.0, ANIM_FUNC_LINEAR);
				AnimColor(labels[0], 0.7843, 0.7843, 0.7843, alphas[1], 0.0, 300.0, ANIM_FUNC_LINEAR);

				AnimMoveLine(labels[1], xs[2], ys[2] + shifts[2], 0.0, 200.0, 0.0, ANIM_FUNC_ANGULER);

				AnimScale(labels[1], scales[2], scales[2], 1.0, 0.0, 200.0, ANIM_FUNC_LINEAR);
				AnimColor(labels[1], 0.7843, 0.7843, 0.7843, alphas[2], 0.0, 300.0, ANIM_FUNC_LINEAR);

				AnimMoveLine(labels[2], xs[0], ys[0] + shifts[0], 0.0, 200.0, 0.0, ANIM_FUNC_ANGULER);

				AnimScale(labels[2], scales[0], scales[0], 1.0, 0.0, 200.0, ANIM_FUNC_LINEAR);
				AnimColor(labels[2], 0.7843, 0.7843, 0.7843, alphas[0], 0.0, 300.0, ANIM_FUNC_LINEAR);

				if(APP_STATUS == STATUS_RINGS || STATUS_TOP == APP_STATUS) { // redundant as written
					SetOptionI(labels[0], TAG("HALN"), ALIGN_LEFT);
					SetOptionI(labels[1], TAG("HALN"), ALIGN_RIGHT); // the one on the left ends there
					SetOptionI(labels[2], TAG("HALN"), ALIGN_LEFT);
				}
			} else if(item == 1) {
				AnimMoveLine(labels[1], xs[1], ys[1] + shifts[1], 0.0, 200.0, 0.0, ANIM_FUNC_ANGULER);

				AnimScale(labels[1], scales[1], scales[1], 1.0, 0.0, 200.0, ANIM_FUNC_LINEAR);
				AnimColor(labels[1], 0.7843, 0.7843, 0.7843, alphas[1], 0.0, 300.0, ANIM_FUNC_LINEAR);

				AnimMoveLine(labels[2], xs[2], ys[2] + shifts[2], 0.0, 200.0, 0.0, ANIM_FUNC_ANGULER);

				AnimScale(labels[2], scales[2], scales[2], 1.0, 0.0, 200.0, ANIM_FUNC_LINEAR);
				AnimColor(labels[2], 0.7843, 0.7843, 0.7843, alphas[2], 0.0, 300.0, ANIM_FUNC_LINEAR);

				AnimMoveLine(labels[0], xs[0], ys[0] + shifts[0], 0.0, 200.0, 0.0, ANIM_FUNC_ANGULER);

				AnimScale(labels[0], scales[0], scales[0], 1.0, 0.0, 200.0, ANIM_FUNC_LINEAR);
				AnimColor(labels[0], 0.7843, 0.7843, 0.7843, alphas[0], 0.0, 300.0, ANIM_FUNC_LINEAR);

				if(APP_STATUS == STATUS_RINGS || STATUS_TOP == APP_STATUS) { // redundant as written
					SetOptionI(labels[0], TAG("HALN"), ALIGN_LEFT);
					SetOptionI(labels[1], TAG("HALN"), ALIGN_LEFT);
					SetOptionI(labels[2], TAG("HALN"), ALIGN_RIGHT);
				}
			} else {
				AnimMoveLine(labels[2], xs[1], ys[1] + shifts[1], 0.0, 200.0, 0.0, ANIM_FUNC_ANGULER);

				AnimScale(labels[2], scales[1], scales[1], 1.0, 0.0, 200.0, ANIM_FUNC_LINEAR);
				AnimColor(labels[2], 0.7843, 0.7843, 0.7843, alphas[1], 0.0, 300.0, ANIM_FUNC_LINEAR);

				AnimMoveLine(labels[0], xs[2], ys[2] + shifts[2], 0.0, 200.0, 0.0, ANIM_FUNC_ANGULER);

				AnimScale(labels[0], scales[2], scales[2], 1.0, 0.0, 200.0, ANIM_FUNC_LINEAR);
				AnimColor(labels[0], 0.7843, 0.7843, 0.7843, alphas[2], 0.0, 300.0, ANIM_FUNC_LINEAR);

				AnimMoveLine(labels[1], xs[0], ys[0] + shifts[0], 0.0, 200.0, 0.0, ANIM_FUNC_ANGULER);

				AnimScale(labels[1], scales[0], scales[0], 1.0, 0.0, 200.0, ANIM_FUNC_LINEAR);
				AnimColor(labels[1], 0.7843, 0.7843, 0.7843, alphas[0], 0.0, 300.0, ANIM_FUNC_LINEAR);

				if(APP_STATUS == STATUS_RINGS || STATUS_TOP == APP_STATUS) { // redundant as written
					SetOptionI(labels[0], TAG("HALN"), ALIGN_RIGHT);
					SetOptionI(labels[1], TAG("HALN"), ALIGN_LEFT);
					SetOptionI(labels[2], TAG("HALN"), ALIGN_LEFT);
				}
			}

			if(STATUS_TOP == APP_STATUS) {
				shifts[0] = 25.0; // the second lines are below the first
				shifts[1] = 15.0;
				shifts[2] = 20.0;

				if(0 == item) {
					AnimMoveLine(second_labels[0], xs[1], ys[1] + shifts[1], 0.0, 200.0, 0.0, ANIM_FUNC_ANGULER);

					AnimScale(second_labels[0], scales[1], scales[1], 1.0, 0.0, 200.0, ANIM_FUNC_LINEAR);
					AnimColor(second_labels[0], 0.7843, 0.7843, 0.7843, alphas[1], 0.0, 300.0, ANIM_FUNC_LINEAR);

					AnimMoveLine(second_labels[1], xs[2], ys[2] + shifts[2], 0.0, 200.0, 0.0, ANIM_FUNC_ANGULER);

					AnimScale(second_labels[1], scales[2], scales[2], 1.0, 0.0, 200.0, ANIM_FUNC_LINEAR);
					AnimColor(second_labels[1], 0.7843, 0.7843, 0.7843, alphas[2], 0.0, 300.0, ANIM_FUNC_LINEAR);

					AnimMoveLine(second_labels[2], xs[0], ys[0] + shifts[0], 0.0, 200.0, 0.0, ANIM_FUNC_ANGULER);

					AnimScale(second_labels[2], scales[0], scales[0], 1.0, 0.0, 200.0, ANIM_FUNC_LINEAR);
					AnimColor(second_labels[2], 0.7843, 0.7843, 0.7843, alphas[0], 0.0, 300.0, ANIM_FUNC_LINEAR);

					SetOptionI(second_labels[0], TAG("HALN"), ALIGN_LEFT);
					SetOptionI(second_labels[1], TAG("HALN"), ALIGN_RIGHT);
					SetOptionI(second_labels[2], TAG("HALN"), ALIGN_LEFT);
				} else if(item == 1) {
					AnimMoveLine(second_labels[1], xs[1], ys[1] + shifts[1], 0.0, 200.0, 0.0, ANIM_FUNC_ANGULER);

					AnimScale(second_labels[1], scales[1], scales[1], 1.0, 0.0, 200.0, ANIM_FUNC_LINEAR);
					AnimColor(second_labels[1], 0.7843, 0.7843, 0.7843, alphas[1], 0.0, 300.0, ANIM_FUNC_LINEAR);

					AnimMoveLine(second_labels[2], xs[2], ys[2] + shifts[2], 0.0, 200.0, 0.0, ANIM_FUNC_ANGULER);

					AnimScale(second_labels[2], scales[2], scales[2], 1.0, 0.0, 200.0, ANIM_FUNC_LINEAR);
					AnimColor(second_labels[2], 0.7843, 0.7843, 0.7843, alphas[2], 0.0, 300.0, ANIM_FUNC_LINEAR);

					AnimMoveLine(second_labels[0], xs[0], ys[0] + shifts[0], 0.0, 200.0, 0.0, ANIM_FUNC_ANGULER);

					AnimScale(second_labels[0], scales[0], scales[0], 1.0, 0.0, 200.0, ANIM_FUNC_LINEAR);
					AnimColor(second_labels[0], 0.7843, 0.7843, 0.7843, alphas[0], 0.0, 300.0, ANIM_FUNC_LINEAR);

					SetOptionI(second_labels[0], TAG("HALN"), ALIGN_LEFT);
					SetOptionI(second_labels[1], TAG("HALN"), ALIGN_LEFT);
					SetOptionI(second_labels[2], TAG("HALN"), ALIGN_RIGHT);
				} else {
					AnimMoveLine(second_labels[2], xs[1], ys[1] + shifts[1], 0.0, 200.0, 0.0, ANIM_FUNC_ANGULER);

					AnimScale(second_labels[2], scales[1], scales[1], 1.0, 0.0, 200.0, ANIM_FUNC_LINEAR);
					AnimColor(second_labels[2], 0.7843, 0.7843, 0.7843, alphas[1], 0.0, 300.0, ANIM_FUNC_LINEAR);

					AnimMoveLine(second_labels[0], xs[2], ys[2] + shifts[2], 0.0, 200.0, 0.0, ANIM_FUNC_ANGULER);

					AnimScale(second_labels[0], scales[2], scales[2], 1.0, 0.0, 200.0, ANIM_FUNC_LINEAR);
					AnimColor(second_labels[0], 0.7843, 0.7843, 0.7843, alphas[2], 0.0, 300.0, ANIM_FUNC_LINEAR);

					AnimMoveLine(second_labels[1], xs[0], ys[0] + shifts[0], 0.0, 200.0, 0.0, ANIM_FUNC_ANGULER);

					AnimScale(second_labels[1], scales[0], scales[0], 1.0, 0.0, 200.0, ANIM_FUNC_LINEAR);
					AnimColor(second_labels[1], 0.7843, 0.7843, 0.7843, alphas[0], 0.0, 300.0, ANIM_FUNC_LINEAR);

					SetOptionI(second_labels[0], TAG("HALN"), ALIGN_RIGHT);
					SetOptionI(second_labels[1], TAG("HALN"), ALIGN_LEFT);
					SetOptionI(second_labels[2], TAG("HALN"), ALIGN_LEFT);
				}
			}
			// Until all of them are there
			while(ANIM_DONE != AnimGetState(labels[0], ANIM_MOVE) ||
					ANIM_DONE != AnimGetState(labels[1], ANIM_MOVE) ||
					ANIM_DONE != AnimGetState(labels[2], ANIM_MOVE)) {
				wait_ms(100);
			}
			if(STATUS_TOP == APP_STATUS) {
				while(ANIM_DONE != AnimGetState(second_labels[0], ANIM_MOVE) ||
						ANIM_DONE != AnimGetState(second_labels[1], ANIM_MOVE) ||
						ANIM_DONE != AnimGetState(second_labels[2], ANIM_MOVE)) {
					wait_ms(100);
				}
			}
		}

		while(ANIM_DONE != AnimGetState(ring, ANIM_ROTATE) || ANIM_DONE != AnimGetState(g_glow, ANIM_COLOR))
		{
			wait_ms(100);
		}

		for(new i; i < 3; i++)
		{
			Destroy(sparks[i]); // no dots
			imgReleaseTex(textures[i]);
		}


		new enabled = 1; // the light only on an item that can be chosen
		if(APP_STATUS == STATUS_RINGS) {
			new next = g_ring_items[g_ring] - 1;
			if(next < 0) { next = 2; }
			enabled = g_enabled[g_ring][next];
		}
		if(enabled) { AnimColor(g_glow, 1.0, 1.0, 1.0, 1.0, 100.0, 0.0, ANIM_FUNC_LINEAR); }


		if(STATUS_TOP == APP_STATUS) {
			g_top_item--;
			if(g_top_item < 0) { g_top_item = 2; }
		} else if(APP_STATUS == STATUS_RINGS)
		{
			g_ring_items[g_ring]--;

			if(g_ring_items[g_ring] < 0) {
				g_ring_items[g_ring] = 2;
			}
		}









































































		if(g_ring == 2 && g_tunnel_time > 10000.0) // the tunnel goes faster
		{
			g_tunnel_time = g_tunnel_time - 10.0;
		}

		else if(0 == g_ring && g_spark_chance > 300) // more sparks
		{
			g_spark_chance = g_spark_chance - 1;
		}



		g_busy = 0;
	}
	else if(APP_STATUS == STATUS_COVERS)
	{
		previous_cover();
	}
}

// The same, the other way
/* @line 700 */
stock push_right()
{
	if(g_zooming && APP_STATUS == STATUS_COVERS) { return; } // not while R1 is held



	new ring;
	new labels[3];
	new second_labels[3];
	new item;
	new Float:xs[3];
	new Float:ys[3];
	new Float:scales[3];
	new Float:alphas[3];
	new Float:shifts[3];

	if(STATUS_TOP == APP_STATUS) {
		ring = g_rings[g_ring];
		item = g_top_item;
		// One ring: names on two lines
		for(new i; i < ITEM_MAX; i++) {
			labels[i] = g_top_labels[i][0];
			second_labels[i] = g_top_labels[i][1];
		}
		// Where the names are: right, behind, left
		xs[0] = 430.0;
		xs[1] = 345.0;
		xs[2] = 130.0;
		ys[0] = 300.0;
		ys[1] = 150.0;
		ys[2] = 255.0;
		scales[0] = 1.2;
		scales[1] = 0.6;
		scales[2] = 0.8;
		alphas[0] = 1.0;
		alphas[1] = 0.35;
		alphas[2] = 0.5;
	} else if(APP_STATUS == STATUS_RINGS) {
		ring = g_rings[g_ring];
		// Three rings: names on one line
		for(new i; i < ITEM_MAX; i++) {
			labels[i] = g_labels[g_ring][i];
		}
		item = g_ring_items[g_ring];

		xs[0] = 430.0;
		xs[1] = 345.0;
		xs[2] = 130.0;
		ys[0] = 300.0;
		ys[1] = 150.0;
		ys[2] = 255.0;
		scales[0] = 1.2;
		scales[1] = 0.6;
		scales[2] = 0.8;
		alphas[0] = 1.0;
		alphas[1] = 0.35;
		alphas[2] = 0.5;

		new Float:side; // the names of the first and last ring are above, below

		if(0 == g_ring) {
			side = -1.0;
		} else if(g_ring == 2) {
			side = 1.0;
		}
		shifts[0] = 25.0 * side;
		shifts[1] = 15.0 * side;
		shifts[2] = 20.0 * side;
	}























































	if(STATUS_TOP == APP_STATUS || APP_STATUS == STATUS_RINGS)
	{



		sndSePlay(SE_WINDOW_CLOSE);


		g_busy = 1;


		new sparks[3]; // a dot of light on each name
		new textures[3];
		new nulls[3]; // not read

		for(new i; i < 3; i++) {
			sparks[i] = CreatePlane(labels[i]);
			SetScale(sparks[i], 10.0, 10.0, 1.0);
			textures[i] = imgGetResource(RES_DOT);
			SetTexture(sparks[i], textures[i], 0);
			AnimColor(sparks[i], 1.0, 1.0, 1.0, 0.8, 200.0, 0.0, ANIM_FUNC_LINEAR);

			nulls[i] = create_null(sparks[i]);
		}

		// The light goes off
		AnimColor(g_glow, 1.0, 1.0, 1.0, 0.0, 100.0, 0.0, ANIM_FUNC_LINEAR);


		if(ANIM_DONE == AnimGetState(ring, ANIM_ROTATE)) {
			new Float:angle; // a third of a turn
			GetRot(ring, _, _, angle, 0, 0);

			angle = angle - 120.0 * (2.0 * g_pi) / 360.0;
			if(angle < -2.0 * g_pi) { angle = angle + 2.0 * g_pi; }

			// Never reached: the bounds are swapped
			if(0.0 * (2.0 * g_pi) / 360.0 < angle && angle < -1.0 * (2.0 * g_pi) / 360.0) {
				angle = 0.0 * (2.0 * g_pi) / 360.0;
			} else if(-119.0 * (2.0 * g_pi) / 360.0 < angle && angle < -121.0 * (2.0 * g_pi) / 360.0) {
				angle = -120.0 * (2.0 * g_pi) / 360.0;
			} else if(-239.0 * (2.0 * g_pi) / 360.0 < angle && angle < -241.0 * (2.0 * g_pi) / 360.0) {
				angle = -240.0 * (2.0 * g_pi) / 360.0;
			}

			AnimRotate(ring, 0.0, 0.0, angle, 200.0, 0.0, ANIM_FUNC_ANGULER, 0);

			// The names are not seen on the way
			for(new i; i < 3; i++) { SetColor(labels[i], 0.0, 0.0, 0.0, 0.0); }
			if(STATUS_TOP == APP_STATUS) {
				for(new i; i < 3; i++) { SetColor(second_labels[i], 0.0, 0.0, 0.0, 0.0); }

			}
			// Each name goes where the one before was
			if(0 == item) {
				AnimMoveLine(labels[0], xs[2], ys[2] + shifts[2], 0.0, 200.0, 0.0, ANIM_FUNC_LINEAR);
				AnimScale(labels[0], scales[2], scales[2], 1.0, 0.0, 200.0, ANIM_FUNC_LINEAR);
				AnimColor(labels[0], 0.7843, 0.7843, 0.7843, alphas[2], 0.0, 300.0, ANIM_FUNC_LINEAR);

				AnimMoveLine(labels[1], xs[0], ys[0] + shifts[0], 0.0, 200.0, 0.0, ANIM_FUNC_LINEAR);
				AnimScale(labels[1], scales[0], scales[0], 1.0, 0.0, 200.0, ANIM_FUNC_LINEAR);
				AnimColor(labels[1], 0.7843, 0.7843, 0.7843, alphas[0], 0.0, 300.0, ANIM_FUNC_LINEAR);

				AnimMoveLine(labels[2], xs[1], ys[1] + shifts[1], 0.0, 200.0, 0.0, ANIM_FUNC_LINEAR);
				AnimScale(labels[2], scales[1], scales[1], 1.0, 0.0, 200.0, ANIM_FUNC_LINEAR);
				AnimColor(labels[2], 0.7843, 0.7843, 0.7843, alphas[1], 0.0, 300.0, ANIM_FUNC_LINEAR);

				if(APP_STATUS == STATUS_RINGS || STATUS_TOP == APP_STATUS) { // redundant as written
					SetOptionI(labels[0], TAG("HALN"), ALIGN_RIGHT); // the one on the left ends there
					SetOptionI(labels[1], TAG("HALN"), ALIGN_LEFT);
					SetOptionI(labels[2], TAG("HALN"), ALIGN_LEFT);
				}
			} else if(item == 1) {
				AnimMoveLine(labels[0], xs[1], ys[1] + shifts[1], 0.0, 200.0, 0.0, ANIM_FUNC_LINEAR);
				AnimScale(labels[0], scales[1], scales[1], 1.0, 0.0, 200.0, ANIM_FUNC_LINEAR);
				AnimColor(labels[0], 0.7843, 0.7843, 0.7843, alphas[1], 0.0, 300.0, ANIM_FUNC_LINEAR);

				AnimMoveLine(labels[1], xs[2], ys[2] + shifts[2], 0.0, 200.0, 0.0, ANIM_FUNC_LINEAR);
				AnimScale(labels[1], scales[2], scales[2], 1.0, 0.0, 200.0, ANIM_FUNC_LINEAR);
				AnimColor(labels[1], 0.7843, 0.7843, 0.7843, alphas[2], 0.0, 300.0, ANIM_FUNC_LINEAR);

				AnimMoveLine(labels[2], xs[0], ys[0] + shifts[0], 0.0, 200.0, 0.0, ANIM_FUNC_LINEAR);
				AnimScale(labels[2], scales[0], scales[0], 1.0, 0.0, 200.0, ANIM_FUNC_LINEAR);
				AnimColor(labels[2], 0.7843, 0.7843, 0.7843, alphas[0], 0.0, 300.0, ANIM_FUNC_LINEAR);

				if(APP_STATUS == STATUS_RINGS || STATUS_TOP == APP_STATUS) { // redundant as written
					SetOptionI(labels[0], TAG("HALN"), ALIGN_LEFT);
					SetOptionI(labels[1], TAG("HALN"), ALIGN_RIGHT);
					SetOptionI(labels[2], TAG("HALN"), ALIGN_LEFT);
				}
			} else {
				AnimMoveLine(labels[0], xs[0], ys[0] + shifts[0], 0.0, 200.0, 0.0, ANIM_FUNC_LINEAR);
				AnimScale(labels[0], scales[0], scales[0], 1.0, 0.0, 200.0, ANIM_FUNC_LINEAR);
				AnimColor(labels[0], 0.7843, 0.7843, 0.7843, alphas[0], 0.0, 300.0, ANIM_FUNC_LINEAR);

				AnimMoveLine(labels[1], xs[1], ys[1] + shifts[1], 0.0, 200.0, 0.0, ANIM_FUNC_LINEAR);
				AnimScale(labels[1], scales[1], scales[1], 1.0, 0.0, 200.0, ANIM_FUNC_LINEAR);
				AnimColor(labels[1], 0.7843, 0.7843, 0.7843, alphas[1], 0.0, 300.0, ANIM_FUNC_LINEAR);

				AnimMoveLine(labels[2], xs[2], ys[2] + shifts[2], 0.0, 200.0, 0.0, ANIM_FUNC_LINEAR);
				AnimScale(labels[2], scales[2], scales[2], 1.0, 0.0, 200.0, ANIM_FUNC_LINEAR);
				AnimColor(labels[2], 0.7843, 0.7843, 0.7843, alphas[2], 0.0, 300.0, ANIM_FUNC_LINEAR);

				if(APP_STATUS == STATUS_RINGS || STATUS_TOP == APP_STATUS) { // redundant as written
					SetOptionI(labels[0], TAG("HALN"), ALIGN_LEFT);
					SetOptionI(labels[1], TAG("HALN"), ALIGN_LEFT);
					SetOptionI(labels[2], TAG("HALN"), ALIGN_RIGHT);
				}
			}

			if(STATUS_TOP == APP_STATUS) {
				shifts[0] = 25.0; // the second lines are below the first
				shifts[1] = 15.0;
				shifts[2] = 20.0;

				if(0 == item) {
					AnimMoveLine(second_labels[0], xs[2], ys[2] + shifts[2], 0.0, 200.0, 0.0, ANIM_FUNC_LINEAR);
					AnimScale(second_labels[0], scales[2], scales[2], 1.0, 0.0, 200.0, ANIM_FUNC_LINEAR);
					AnimColor(second_labels[0], 0.7843, 0.7843, 0.7843, alphas[2], 0.0, 300.0, ANIM_FUNC_LINEAR);

					AnimMoveLine(second_labels[1], xs[0], ys[0] + shifts[0], 0.0, 200.0, 0.0, ANIM_FUNC_LINEAR);
					AnimScale(second_labels[1], scales[0], scales[0], 1.0, 0.0, 200.0, ANIM_FUNC_LINEAR);
					AnimColor(second_labels[1], 0.7843, 0.7843, 0.7843, alphas[0], 0.0, 300.0, ANIM_FUNC_LINEAR);

					AnimMoveLine(second_labels[2], xs[1], ys[1] + shifts[1], 0.0, 200.0, 0.0, ANIM_FUNC_LINEAR);
					AnimScale(second_labels[2], scales[1], scales[1], 1.0, 0.0, 200.0, ANIM_FUNC_LINEAR);
					AnimColor(second_labels[2], 0.7843, 0.7843, 0.7843, alphas[1], 0.0, 300.0, ANIM_FUNC_LINEAR);

					SetOptionI(second_labels[0], TAG("HALN"), ALIGN_RIGHT);
					SetOptionI(second_labels[1], TAG("HALN"), ALIGN_LEFT);
					SetOptionI(second_labels[2], TAG("HALN"), ALIGN_LEFT);
				} else if(item == 1) {
					AnimMoveLine(second_labels[0], xs[1], ys[1] + shifts[1], 0.0, 200.0, 0.0, ANIM_FUNC_LINEAR);
					AnimScale(second_labels[0], scales[1], scales[1], 1.0, 0.0, 200.0, ANIM_FUNC_LINEAR);
					AnimColor(second_labels[0], 0.7843, 0.7843, 0.7843, alphas[1], 0.0, 300.0, ANIM_FUNC_LINEAR);

					AnimMoveLine(second_labels[1], xs[2], ys[2] + shifts[2], 0.0, 200.0, 0.0, ANIM_FUNC_LINEAR);
					AnimScale(second_labels[1], scales[2], scales[2], 1.0, 0.0, 200.0, ANIM_FUNC_LINEAR);
					AnimColor(second_labels[1], 0.7843, 0.7843, 0.7843, alphas[2], 0.0, 300.0, ANIM_FUNC_LINEAR);

					AnimMoveLine(second_labels[2], xs[0], ys[0] + shifts[0], 0.0, 200.0, 0.0, ANIM_FUNC_LINEAR);
					AnimScale(second_labels[2], scales[0], scales[0], 1.0, 0.0, 200.0, ANIM_FUNC_LINEAR);
					AnimColor(second_labels[2], 0.7843, 0.7843, 0.7843, alphas[0], 0.0, 300.0, ANIM_FUNC_LINEAR);

					SetOptionI(second_labels[0], TAG("HALN"), ALIGN_LEFT);
					SetOptionI(second_labels[1], TAG("HALN"), ALIGN_RIGHT);
					SetOptionI(second_labels[2], TAG("HALN"), ALIGN_LEFT);
				} else {
					AnimMoveLine(second_labels[0], xs[0], ys[0] + shifts[0], 0.0, 200.0, 0.0, ANIM_FUNC_LINEAR);
					AnimScale(second_labels[0], scales[0], scales[0], 1.0, 0.0, 200.0, ANIM_FUNC_LINEAR);
					AnimColor(second_labels[0], 0.7843, 0.7843, 0.7843, alphas[0], 0.0, 300.0, ANIM_FUNC_LINEAR);

					AnimMoveLine(second_labels[1], xs[1], ys[1] + shifts[1], 0.0, 200.0, 0.0, ANIM_FUNC_LINEAR);
					AnimScale(second_labels[1], scales[1], scales[1], 1.0, 0.0, 200.0, ANIM_FUNC_LINEAR);
					AnimColor(second_labels[1], 0.7843, 0.7843, 0.7843, alphas[1], 0.0, 300.0, ANIM_FUNC_LINEAR);

					AnimMoveLine(second_labels[2], xs[2], ys[2] + shifts[2], 0.0, 200.0, 0.0, ANIM_FUNC_LINEAR);
					AnimScale(second_labels[2], scales[2], scales[2], 1.0, 0.0, 200.0, ANIM_FUNC_LINEAR);
					AnimColor(second_labels[2], 0.7843, 0.7843, 0.7843, alphas[2], 0.0, 300.0, ANIM_FUNC_LINEAR);

					SetOptionI(second_labels[0], TAG("HALN"), ALIGN_LEFT);
					SetOptionI(second_labels[1], TAG("HALN"), ALIGN_LEFT);
					SetOptionI(second_labels[2], TAG("HALN"), ALIGN_RIGHT);
				}
			}
			// Until all of them are there
			while(ANIM_DONE != AnimGetState(labels[0], ANIM_MOVE) ||
					ANIM_DONE != AnimGetState(labels[1], ANIM_MOVE) ||
					ANIM_DONE != AnimGetState(labels[2], ANIM_MOVE)) {
				wait_ms(100);
			}
			if(STATUS_TOP == APP_STATUS) {
				while(ANIM_DONE != AnimGetState(second_labels[0], ANIM_MOVE) ||
						ANIM_DONE != AnimGetState(second_labels[1], ANIM_MOVE) ||
						ANIM_DONE != AnimGetState(second_labels[2], ANIM_MOVE)) {
					wait_ms(100);
				}
			}
		}


		while(ANIM_DONE != AnimGetState(ring, ANIM_ROTATE) || ANIM_DONE != AnimGetState(g_glow, ANIM_COLOR))
		{
			wait_ms(100);
		}

		for(new i; i < 3; i++) {
			Destroy(sparks[i]); // no dots
			imgReleaseTex(textures[i]);
		}


		new enabled = 1; // the light only on an item that can be chosen
		if(APP_STATUS == STATUS_RINGS) {
			new next = g_ring_items[g_ring] + 1;
			if(next > 2) { next = 0; }
			enabled = g_enabled[g_ring][next];
		}
		if(enabled) { AnimColor(g_glow, 1.0, 1.0, 1.0, 1.0, 100.0, 0.0, ANIM_FUNC_LINEAR); }


		if(STATUS_TOP == APP_STATUS) {
			g_top_item++;
			if(g_top_item > 2) { g_top_item = 0; }
		} else if(APP_STATUS == STATUS_RINGS)
		{
			g_ring_items[g_ring]++;

			if(g_ring_items[g_ring] > 2) {
				g_ring_items[g_ring] = 0;
			}
		}









































































		if(g_ring == 2 && g_tunnel_time < 50000.0) // slower
		{
			g_tunnel_time = 10.0 + g_tunnel_time;
		}

		else if(0 == g_ring && g_spark_chance < 2000) // fewer sparks
		{
			g_spark_chance = g_spark_chance + 1;
		}



		g_busy = 0;
	}
	else if(APP_STATUS == STATUS_COVERS)
	{
		next_cover();
	}
}

/* @line 1141 */
stock push_circle()
{
	if(g_zooming && APP_STATUS == STATUS_COVERS) { return; }


	g_busy = 1;

	if(STATUS_TOP == APP_STATUS) {
		switch(g_top_item) {
			case 0:
			{
				sndSePlay(SE_DECIDE);
				open_rings(); // the games
			}
			case 1:
			{

				sndSePlay(SE_DECIDE);

				for(new i; i < ITEM_MAX; i++) {
					SetColor(g_top_labels[i][0], 1.0, 1.0, 1.0, 0.0);
					SetColor(g_top_labels[i][1], 1.0, 1.0, 1.0, 0.0);
				}

				new Float:z;
				GetPos(g_small_triangle, _, _, z, 0);
				move_camera_in(860.0, 102.0 + z, 500.0, 735.0, 0.0 + z, 429.0);


				APP_STATUS = STATUS_INFO_TEXT;

				SetColor(g_glow, 1.0, 1.0, 1.0, 0.0);

				wait_ms(200);

				// About BANDAI
				g_info_text = CreateNull(Disp2D(0));
				SetPos(g_info_text, 120.0, 130.0, 0.0, 0);
				SetOptionI(g_info_text, TAG("ZSRT"), ZSORT_OVERLAY);
				AttachScript(g_info_text, _, "textarea", "id=bandai_info;line_focus=false");
				SetPubVar(g_info_text, "manager", Self());
				SetPubVar(g_info_text, "focus", g_focus);
				SetPubVar(g_info_text, "visible", 10);
				SetPubVar(g_info_text, "width", 500.0);
				SetPubVar(g_info_text, "sb", 0);
			}
			case 2:
			{

				sndSePlay(SE_DECIDE);

				for(new i; i < ITEM_MAX; i++) {
					SetColor(g_top_labels[i][0], 1.0, 1.0, 1.0, 0.0);
					SetColor(g_top_labels[i][1], 1.0, 1.0, 1.0, 0.0);
				}

				new Float:z;
				GetPos(g_small_triangle, _, _, z, 0);
				move_camera_in(860.0, 102.0 + z, 500.0, 735.0, 0.0 + z, 429.0);


				APP_STATUS = STATUS_CHANNEL_TEXT;

				SetColor(g_glow, 1.0, 1.0, 1.0, 0.0);

				wait_ms(200);

				// BANDAI CHANNEL: the text lies in the picture
				g_text = CreateNull(Disp2D(0));
				SetPos(g_text, 120.0, 160.0, 0.0, 0);
				SetRot(g_text, 20.0 * -g_pi / 180.0, 10.0 * g_pi / 180.0, 0.0, 0, 0);
				SetOptionI(g_text, TAG("ZSRT"), ZSORT_OVERLAY);
				AttachScript(g_text, _, "textarea", "id=bandai_channel;line_focus=false");
				SetPubVar(g_text, "manager", Self());
				SetPubVar(g_text, "focus", g_focus);
				SetPubVar(g_text, "visible", 8);
				SetPubVar(g_text, "width", 500.0);
				SetPubVar(g_text, "sound", 0);
				// A scroll bar, unless it says not
				get_tag_attr("TEXTAREA", "bandai_channel", "sb", g_value, 32);

				if(0 == strcmp(g_value, "false")) {
					SetPubVar(g_text, "sb", 0);
				} else
					g_text_scrolls = 1;
			}
		}
	} else if(APP_STATUS == STATUS_RINGS)
	{
		if(!g_enabled[g_ring][g_ring_items[g_ring]]) {
			sndSePlay(SE_NOT_READY);
			g_busy = 0;
			return;
		}
		// The ring in the middle
		if(g_ring == 1) {
			sndSePlay(SE_DECIDE);
			hide_labels();

			switch(g_ring_items[g_ring])
			{
				case 0:
				{
					g_small_item = 0;
					SetRot(g_small_triangle, 0.0, 0.0, 0.0, 0, 0);

					new Float:z;
					GetPos(g_small_triangle, _, _, z, 0);
					move_camera_in(860.0, 102.0 + z, 500.0, 735.0, 0.0 + z, 429.0);


					APP_STATUS = STATUS_COVERS;
					g_key = "game"; // the new games

















					create_covers();


					sprintf(g_text_arg, "id=%s_copy_right%d;line_focus=false", g_key, g_first_cover + 2);
					g_copyright_text = CreateNull(Disp2D(0));
					SetPos(g_copyright_text, 320.0, 340.0, 0.0, 0);

					AttachScript(g_copyright_text, _, "textarea", g_text_arg);

					SetPubVar(g_copyright_text, "manager", Self());
					SetPubVar(g_copyright_text, "focus", g_focus);
					SetPubVar(g_copyright_text, "visible", 4);
					SetPubVar(g_copyright_text, "width", 500.0);
					SetPubVar(g_copyright_text, "sb", 0);
					SetPubVar(g_copyright_text, "font_align", ALIGN_CENTER);
					SetScale(g_copyright_text, 0.6, 0.6, 1.0);
				}
				case 1:
				{

					sndSePlay(SE_DECIDE);

					for(new i; i < ITEM_MAX; i++) {
						SetColor(g_top_labels[i][0], 1.0, 1.0, 1.0, 0.0);
						SetColor(g_top_labels[i][1], 1.0, 1.0, 1.0, 0.0);
					}

					new Float:z;
					GetPos(g_small_triangle, _, _, z, 0);
					move_camera_in(860.0, 102.0 + z, 500.0, 735.0, 0.0 + z, 429.0);


					APP_STATUS = STATUS_NEWS_TEXT;

					SetColor(g_glow, 1.0, 1.0, 1.0, 0.0);

					wait_ms(200);

					// The news
					g_text = CreateNull(Disp2D(0));
					SetPos(g_text, 120.0, 160.0, 0.0, 0);
					SetRot(g_text, 20.0 * -g_pi / 180.0, 10.0 * g_pi / 180.0, 0.0, 0, 0);
					SetOptionI(g_text, TAG("ZSRT"), ZSORT_OVERLAY);
					AttachScript(g_text, _, "textarea", "id=news;line_focus=false");
					SetPubVar(g_text, "manager", Self());
					SetPubVar(g_text, "focus", g_focus);
					SetPubVar(g_text, "visible", 8);
					SetPubVar(g_text, "width", 500.0);
					SetPubVar(g_text, "sound", 0);

					get_tag_attr("TEXTAREA", "news", "sb", g_value, 32);

					if(0 == strcmp(g_value, "false")) {
						SetPubVar(g_text, "sb", 0);
					} else
						g_text_scrolls = 1;
				}
			}
		} else if(0 == g_ring) { // the ring above
			sndSePlay(SE_DECIDE);
			hide_labels();

			switch(g_ring_items[g_ring])
			{
				case 0:
				{
					g_small_item = 0;
					SetRot(g_small_triangle, 0.0, 0.0, 0.0, 0, 0);

					new Float:z;
					GetPos(g_small_triangle, _, _, z, 0);
					move_camera_in(860.0, 102.0 + z, 500.0, 735.0, 0.0 + z, 429.0);


					APP_STATUS = STATUS_COVERS;
					g_key = "ps2_"; // PS2

					create_covers();


					sprintf(g_text_arg, "id=%s_copy_right%d;line_focus=false", g_key, g_first_cover + 2);
					g_copyright_text = CreateNull(Disp2D(0));
					SetPos(g_copyright_text, 320.0, 340.0, 0.0, 0);

					AttachScript(g_copyright_text, _, "textarea", g_text_arg);

					SetPubVar(g_copyright_text, "manager", Self());
					SetPubVar(g_copyright_text, "focus", g_focus);
					SetPubVar(g_copyright_text, "visible", 4);
					SetPubVar(g_copyright_text, "width", 500.0);
					SetPubVar(g_copyright_text, "sb", 0);
					SetPubVar(g_copyright_text, "font_align", ALIGN_CENTER);
					SetScale(g_copyright_text, 0.6, 0.6, 1.0);
				}
				case 1:
				{


					g_small_item = 0;
					SetRot(g_small_triangle, 0.0, 0.0, 0.0, 0, 0);

					new Float:z;
					GetPos(g_small_triangle, _, _, z, 0);
					move_camera_in(860.0, 102.0 + z, 500.0, 735.0, 0.0 + z, 429.0);


					APP_STATUS = STATUS_COVERS;
					g_key = "gundam"; // GUNDAM

					create_covers();


					sprintf(g_text_arg, "id=%s_copy_right%d;line_focus=false", g_key, g_first_cover + 2);
					g_copyright_text = CreateNull(Disp2D(0));
					SetPos(g_copyright_text, 320.0, 340.0, 0.0, 0);

					AttachScript(g_copyright_text, _, "textarea", g_text_arg);

					SetPubVar(g_copyright_text, "manager", Self());
					SetPubVar(g_copyright_text, "focus", g_focus);
					SetPubVar(g_copyright_text, "visible", 4);
					SetPubVar(g_copyright_text, "width", 500.0);
					SetPubVar(g_copyright_text, "sb", 0);
					SetPubVar(g_copyright_text, "font_align", ALIGN_CENTER);
					SetScale(g_copyright_text, 0.6, 0.6, 1.0);
				}
				case 2:
				{


					g_small_item = 0;
					SetRot(g_small_triangle, 0.0, 0.0, 0.0, 0, 0);

					new Float:z;
					GetPos(g_small_triangle, _, _, z, 0);
					move_camera_in(860.0, 102.0 + z, 500.0, 735.0, 0.0 + z, 429.0);


					APP_STATUS = STATUS_COVERS;
					g_key = "ps_"; // PS one

					create_covers();


					sprintf(g_text_arg, "id=%s_copy_right%d;line_focus=false", g_key, g_first_cover + 2);
					g_copyright_text = CreateNull(Disp2D(0));
					SetPos(g_copyright_text, 320.0, 340.0, 0.0, 0);

					AttachScript(g_copyright_text, _, "textarea", g_text_arg);

					SetPubVar(g_copyright_text, "manager", Self());
					SetPubVar(g_copyright_text, "focus", g_focus);
					SetPubVar(g_copyright_text, "visible", 4);
					SetPubVar(g_copyright_text, "width", 500.0);
					SetPubVar(g_copyright_text, "sb", 0);
					SetPubVar(g_copyright_text, "font_align", ALIGN_CENTER);
					SetScale(g_copyright_text, 0.6, 0.6, 1.0);
				}
			}
		} else if(g_ring == 2) { // the ring below: the cheap series
			sndSePlay(SE_DECIDE);
			hide_labels();

			switch(g_ring_items[g_ring])
			{
				case 0:
				{
					g_small_item = 0;
					SetRot(g_small_triangle, 0.0, 0.0, 0.0, 0, 0);

					new Float:z;
					GetPos(g_small_triangle, _, _, z, 0);
					move_camera_in(860.0, 102.0 + z, 500.0, 735.0, 0.0 + z, 429.0);


					APP_STATUS = STATUS_COVERS;
					g_key = "best";

					create_covers();


					sprintf(g_text_arg, "id=%s_copy_right%d;line_focus=false", g_key, g_first_cover + 2);
					g_copyright_text = CreateNull(Disp2D(0));
					SetPos(g_copyright_text, 320.0, 340.0, 0.0, 0);

					AttachScript(g_copyright_text, _, "textarea", g_text_arg);

					SetPubVar(g_copyright_text, "manager", Self());
					SetPubVar(g_copyright_text, "focus", g_focus);
					SetPubVar(g_copyright_text, "visible", 4);
					SetPubVar(g_copyright_text, "width", 500.0);
					SetPubVar(g_copyright_text, "sb", 0);
					SetPubVar(g_copyright_text, "font_align", ALIGN_CENTER);
					SetScale(g_copyright_text, 0.6, 0.6, 1.0);
				}
				case 1:
				{


					g_small_item = 0;
					SetRot(g_small_triangle, 0.0, 0.0, 0.0, 0, 0);

					new Float:z;
					GetPos(g_small_triangle, _, _, z, 0);
					move_camera_in(860.0, 102.0 + z, 500.0, 735.0, 0.0 + z, 429.0);


					APP_STATUS = STATUS_COVERS;
					g_key = "simple";

					create_covers();


					sprintf(g_text_arg, "id=%s_copy_right%d;line_focus=false", g_key, g_first_cover + 2);
					g_copyright_text = CreateNull(Disp2D(0));
					SetPos(g_copyright_text, 320.0, 340.0, 0.0, 0);

					AttachScript(g_copyright_text, _, "textarea", g_text_arg);

					SetPubVar(g_copyright_text, "manager", Self());
					SetPubVar(g_copyright_text, "focus", g_focus);
					SetPubVar(g_copyright_text, "visible", 4);
					SetPubVar(g_copyright_text, "width", 500.0);
					SetPubVar(g_copyright_text, "sb", 0);
					SetPubVar(g_copyright_text, "font_align", ALIGN_CENTER);
					SetScale(g_copyright_text, 0.6, 0.6, 1.0);
				}
				case 2:
				{


					g_small_item = 0;
					SetRot(g_small_triangle, 0.0, 0.0, 0.0, 0, 0);

					new Float:z;
					GetPos(g_small_triangle, _, _, z, 0);
					move_camera_in(860.0, 102.0 + z, 500.0, 735.0, 0.0 + z, 429.0);


					APP_STATUS = STATUS_COVERS;
					g_key = "kidss";

					create_covers();


					sprintf(g_text_arg, "id=%s_copy_right%d;line_focus=false", g_key, g_first_cover + 2);
					g_copyright_text = CreateNull(Disp2D(0));
					SetPos(g_copyright_text, 320.0, 340.0, 0.0, 0);

					AttachScript(g_copyright_text, _, "textarea", g_text_arg);

					SetPubVar(g_copyright_text, "manager", Self());
					SetPubVar(g_copyright_text, "focus", g_focus);
					SetPubVar(g_copyright_text, "visible", 4);
					SetPubVar(g_copyright_text, "width", 500.0);
					SetPubVar(g_copyright_text, "sb", 0);
					SetPubVar(g_copyright_text, "font_align", ALIGN_CENTER);
					SetScale(g_copyright_text, 0.6, 0.6, 1.0);
				}
			}
		}
	}
	else if(APP_STATUS == STATUS_COVERS)
	{
		sndSePlay(SE_DECIDE);
		fade_out_covers();
		Destroy(g_copyright_text);
























		APP_STATUS = STATUS_DETAILS;
		wait_ms(200);
		open_details(g_first_cover + 2); // of the game in the middle
	}








































































































































































	g_busy = 0;
}

// 1: out of the channel
/* @line 1739 */
stock push_cross()
{
	g_busy = 1;


	// Not just after a page
	if(STATUS_TOP == APP_STATUS && tickcount() - g_cancel_time >= 300)
	{



		g_busy = 1; // redundant as written
		sndSePlay(SE_DIALOG_OPEN);


		for(new i; i < ITEM_MAX; i++) {
			AnimColor(g_top_labels[i][0], 1.0, 1.0, 1.0, 0.0, 500.0, 0.0, ANIM_FUNC_LINEAR);
			AnimColor(g_top_labels[i][1], 1.0, 1.0, 1.0, 0.0, 500.0, 0.0, ANIM_FUNC_LINEAR);
		}
		// The rings fall away
		close_menu();



		return 1;
	}
	if(APP_STATUS == STATUS_RINGS) {
		sndSePlay(SE_DIALOG_OPEN);
		close_rings(); // back to one ring
	} else if(APP_STATUS == STATUS_CHANNEL_TEXT)
	{
		sndSePlay(SE_DIALOG_OPEN);
		Destroy(g_text); // BANDAI CHANNEL

		move_camera_out(600.0, 2000.0, 2400.0, 200.0, 0.0, 0.0);
		APP_STATUS = STATUS_TOP;
		// Only the ring in the middle
		SetColor(g_triangles[0], 1.0, 1.0, 1.0, 0.0);
		SetColor(g_corners[0][0], 1.0, 1.0, 1.0, 0.0);
		SetColor(g_corners[0][1], 1.0, 1.0, 1.0, 0.0);
		SetColor(g_corners[0][2], 1.0, 1.0, 1.0, 0.0);
		SetColor(g_triangles[1], 1.0, 1.0, 1.0, 0.8);
		SetColor(g_corners[1][0], 1.0, 1.0, 1.0, 0.8);
		SetColor(g_corners[1][1], 1.0, 1.0, 1.0, 0.8);
		SetColor(g_corners[1][2], 1.0, 1.0, 1.0, 0.8);
		SetColor(g_triangles[2], 1.0, 1.0, 1.0, 0.0);
		SetColor(g_corners[2][0], 1.0, 1.0, 1.0, 0.0);
		SetColor(g_corners[2][1], 1.0, 1.0, 1.0, 0.0);
		SetColor(g_corners[2][2], 1.0, 1.0, 1.0, 0.0);

		show_top_labels();
		SetColor(g_glow, 1.0, 1.0, 1.0, 1.0);
		g_text_scrolls = 0;

		g_cancel_time = tickcount();
	} else if(APP_STATUS == STATUS_INFO_TEXT)
	{
		sndSePlay(SE_DIALOG_OPEN);
		Destroy(g_info_text); // about BANDAI

		move_camera_out(600.0, 2000.0, 2400.0, 200.0, 0.0, 0.0);
		APP_STATUS = STATUS_TOP;

		SetColor(g_triangles[0], 1.0, 1.0, 1.0, 0.0);
		SetColor(g_corners[0][0], 1.0, 1.0, 1.0, 0.0);
		SetColor(g_corners[0][1], 1.0, 1.0, 1.0, 0.0);
		SetColor(g_corners[0][2], 1.0, 1.0, 1.0, 0.0);
		SetColor(g_triangles[1], 1.0, 1.0, 1.0, 0.8);
		SetColor(g_corners[1][0], 1.0, 1.0, 1.0, 0.8);
		SetColor(g_corners[1][1], 1.0, 1.0, 1.0, 0.8);
		SetColor(g_corners[1][2], 1.0, 1.0, 1.0, 0.8);
		SetColor(g_triangles[2], 1.0, 1.0, 1.0, 0.0);
		SetColor(g_corners[2][0], 1.0, 1.0, 1.0, 0.0);
		SetColor(g_corners[2][1], 1.0, 1.0, 1.0, 0.0);
		SetColor(g_corners[2][2], 1.0, 1.0, 1.0, 0.0);

		show_top_labels();
		SetColor(g_glow, 1.0, 1.0, 1.0, 1.0);
		g_text_scrolls = 0;

		g_cancel_time = tickcount();
	} else if(APP_STATUS == STATUS_NEWS_TEXT)
	{
		sndSePlay(SE_DIALOG_OPEN);
		Destroy(g_text); // the news

		SetColor(g_small_glow, 1.0, 0.0, 0.0, 0.0);

		move_camera_out(600.0, 2000.0, 2400.0, 200.0, 0.0, 0.0);
		APP_STATUS = STATUS_RINGS;

		new Float:x, Float:y, Float:z;
		GetPos(g_small_corners[g_small_item], x, y, z, 0);
		SetPos(g_small_corners[g_small_item], x, y, z - 10.0, 0);

		// The light on the ring again
		GetPos(g_triangles[g_ring], x, y, z, 0);
		SetPos(g_glow, x, y, z, 0);
		SetScale(g_glow, 2560.0, 2560.0, 1.0);
		SetColor(g_glow, 1.0, 1.0, 1.0, 1.0);

		show_labels();

		g_cancel_time = tickcount();
	}
	else if(APP_STATUS == STATUS_COVERS)
	{

		sndSePlay(SE_DIALOG_OPEN);
		destroy_covers(); // back to the rings
		Destroy(g_copyright_text);

		SetColor(g_small_glow, 1.0, 0.0, 0.0, 0.0);

		move_camera_out(600.0, 2000.0, 2400.0, 200.0, 0.0, 0.0);
		APP_STATUS = STATUS_RINGS;

		new Float:x, Float:y, Float:z;
		GetPos(g_small_corners[g_small_item], x, y, z, 0);
		SetPos(g_small_corners[g_small_item], x, y, z - 10.0, 0);


		GetPos(g_triangles[g_ring], x, y, z, 0);
		SetPos(g_glow, x, y, z, 0);
		SetScale(g_glow, 2560.0, 2560.0, 1.0);
		SetColor(g_glow, 1.0, 1.0, 1.0, 1.0);

		show_labels();

		g_cancel_time = tickcount();
	}






























































	else if(APP_STATUS == STATUS_DETAILS)
	{


		sndSePlay(SE_DIALOG_OPEN);
		close_details(); // back to the covers


		fade_in_covers();

		sprintf(g_text_arg, "id=%s_copy_right%d;line_focus=false", g_key, g_first_cover + 2);
		g_copyright_text = CreateNull(Disp2D(0));
		SetPos(g_copyright_text, 320.0, 340.0, 0.0, 0);

		AttachScript(g_copyright_text, _, "textarea", g_text_arg);

		SetPubVar(g_copyright_text, "manager", Self());
		SetPubVar(g_copyright_text, "focus", g_focus);
		SetPubVar(g_copyright_text, "visible", 4);
		SetPubVar(g_copyright_text, "width", 500.0);
		SetPubVar(g_copyright_text, "sb", 0);
		SetPubVar(g_copyright_text, "font_align", ALIGN_CENTER);
		SetScale(g_copyright_text, 0.6, 0.6, 1.0);

		while(ANIM_DONE != AnimGetState(g_small_corners[g_small_item], ANIM_MOVE)) {
			wait_ms(200);
		}





		APP_STATUS = STATUS_COVERS;
		g_text_scrolls = 0;
	}



















































	g_busy = 0;

	return 0;
}

// The three rings come out of the single one
/* @line 2025 */
stock open_rings()
{
	if(STATUS_TOP == APP_STATUS) {
		new Float:step = 30.0;
		new Float:xs[4], Float:ys[4], Float:z;
		// All of them start from the one in the middle
		GetPos(g_triangles[1], xs[0], ys[0], z, 0);
		GetPos(g_corners[1][0], xs[1], ys[1], _, 0);
		GetPos(g_corners[1][1], xs[2], ys[2], _, 0);
		GetPos(g_corners[1][2], xs[3], ys[3], _, 0);
		SetColor(g_triangles[0], 1.0, 1.0, 1.0, 0.0);
		SetColor(g_triangles[1], 1.0, 1.0, 1.0, 0.8);
		SetColor(g_triangles[2], 1.0, 1.0, 1.0, 0.0);


		AnimColor(g_glow, 1.0, 1.0, 1.0, 0.0, 100.0, 0.0, ANIM_FUNC_LINEAR);

		// The names of one ring go, the ones of three come
		for(new i; i < ITEM_MAX; i++) {
			AnimColor(g_top_labels[i][0], 1.0, 1.0, 1.0, 0.0, 250.0, 0.0, ANIM_FUNC_LINEAR);
			AnimColor(g_top_labels[i][1], 1.0, 1.0, 1.0, 0.0, 250.0, 0.0, ANIM_FUNC_LINEAR);
		}

		fade_in_labels(250.0);

		AnimColor(g_triangles[0], 1.0, 1.0, 1.0, 0.2, 100.0, 0.0, ANIM_FUNC_LINEAR);
		AnimColor(g_corners[0][0], 1.0, 1.0, 1.0, 0.2, 100.0, 0.0, ANIM_FUNC_LINEAR);
		AnimColor(g_corners[0][1], 1.0, 1.0, 1.0, 0.2, 100.0, 0.0, ANIM_FUNC_LINEAR);
		AnimColor(g_corners[0][2], 1.0, 1.0, 1.0, 0.2, 100.0, 0.0, ANIM_FUNC_LINEAR);
		AnimColor(g_triangles[2], 1.0, 1.0, 1.0, 0.2, 100.0, 0.0, ANIM_FUNC_LINEAR);
		AnimColor(g_corners[2][0], 1.0, 1.0, 1.0, 0.2, 100.0, 0.0, ANIM_FUNC_LINEAR);
		AnimColor(g_corners[2][1], 1.0, 1.0, 1.0, 0.2, 100.0, 0.0, ANIM_FUNC_LINEAR);
		AnimColor(g_corners[2][2], 1.0, 1.0, 1.0, 0.2, 100.0, 0.0, ANIM_FUNC_LINEAR);

		z = 0.0;
		for(new i; i < 45; i++) { // one goes up and one down, slower and slower
			SetPos(g_triangles[0], xs[0], ys[0], z, 0);
			SetPos(g_corners[0][0], xs[1], ys[1], z, 0);
			SetPos(g_corners[0][1], xs[2], ys[2], z, 0);
			SetPos(g_corners[0][2], xs[3], ys[3], z, 0);
			SetPos(g_triangles[2], xs[0], ys[0], -z, 0);
			SetPos(g_corners[2][0], xs[1], ys[1], -z, 0);
			SetPos(g_corners[2][1], xs[2], ys[2], -z, 0);
			SetPos(g_corners[2][2], xs[3], ys[3], -z, 0);
			z = z + step;
			if(z >= 130.0) { break; }
			step = 0.8 * step;
			sleep;
		}

		SetColor(g_triangles[0], 1.0, 1.0, 1.0, 0.2);
		SetColor(g_triangles[2], 1.0, 1.0, 1.0, 0.2);
		// The one in the middle has the focus
		g_ring = 1;


		SetPos(g_glow, xs[0], ys[0], 0.0, 0);
		while(ANIM_DONE != AnimGetState(g_glow, ANIM_COLOR)) { sleep; }
		AnimColor(g_glow, 1.0, 1.0, 1.0, 1.0, 100.0, 0.0, ANIM_FUNC_LINEAR);

		APP_STATUS = STATUS_RINGS;
	}
}

// They go back into one
/* @line 2091 */
stock close_rings()
{
	if(APP_STATUS == STATUS_RINGS) {
		new Float:step = 30.0;
		new Float:xs[4], Float:ys[4], Float:z;

		GetPos(g_triangles[1], xs[0], ys[0], z, 0);
		GetPos(g_corners[1][0], xs[1], ys[1], _, 0);
		GetPos(g_corners[1][1], xs[2], ys[2], _, 0);
		GetPos(g_corners[1][2], xs[3], ys[3], _, 0);


		AnimColor(g_glow, 1.0, 1.0, 1.0, 0.0, 100.0, 0.0, ANIM_FUNC_LINEAR);

		new Float:time = 250.0;

		// The names of one ring again
		if(0 == g_top_item) {
			AnimColor(g_top_labels[0][0], 0.7843, 0.7843, 0.7843, 1.0, time, 0.0, ANIM_FUNC_LINEAR);
			AnimColor(g_top_labels[0][1], 0.7843, 0.7843, 0.7843, 1.0, time, 0.0, ANIM_FUNC_LINEAR);
			AnimColor(g_top_labels[1][0], 0.7843, 0.7843, 0.7843, 0.35, time, 0.0, ANIM_FUNC_LINEAR);
			AnimColor(g_top_labels[1][1], 0.7843, 0.7843, 0.7843, 0.35, time, 0.0, ANIM_FUNC_LINEAR);
			AnimColor(g_top_labels[2][0], 0.7843, 0.7843, 0.7843, 0.5, time, 0.0, ANIM_FUNC_LINEAR);
			AnimColor(g_top_labels[2][1], 0.7843, 0.7843, 0.7843, 0.5, time, 0.0, ANIM_FUNC_LINEAR);
		} else if(g_top_item == 1) {
			AnimColor(g_top_labels[0][0], 0.7843, 0.7843, 0.7843, 0.5, time, 0.0, ANIM_FUNC_LINEAR);
			AnimColor(g_top_labels[0][1], 0.7843, 0.7843, 0.7843, 0.5, time, 0.0, ANIM_FUNC_LINEAR);
			AnimColor(g_top_labels[1][0], 0.7843, 0.7843, 0.7843, 1.0, time, 0.0, ANIM_FUNC_LINEAR);
			AnimColor(g_top_labels[1][1], 0.7843, 0.7843, 0.7843, 1.0, time, 0.0, ANIM_FUNC_LINEAR);
			AnimColor(g_top_labels[2][0], 0.7843, 0.7843, 0.7843, 0.35, time, 0.0, ANIM_FUNC_LINEAR);
			AnimColor(g_top_labels[2][1], 0.7843, 0.7843, 0.7843, 0.35, time, 0.0, ANIM_FUNC_LINEAR);
		} else if(g_top_item == 2) {
			AnimColor(g_top_labels[0][0], 0.7843, 0.7843, 0.7843, 0.35, time, 0.0, ANIM_FUNC_LINEAR);
			AnimColor(g_top_labels[0][1], 0.7843, 0.7843, 0.7843, 0.35, time, 0.0, ANIM_FUNC_LINEAR);
			AnimColor(g_top_labels[1][0], 0.7843, 0.7843, 0.7843, 0.5, time, 0.0, ANIM_FUNC_LINEAR);
			AnimColor(g_top_labels[1][1], 0.7843, 0.7843, 0.7843, 0.5, time, 0.0, ANIM_FUNC_LINEAR);
			AnimColor(g_top_labels[2][0], 0.7843, 0.7843, 0.7843, 1.0, time, 0.0, ANIM_FUNC_LINEAR);
			AnimColor(g_top_labels[2][1], 0.7843, 0.7843, 0.7843, 1.0, time, 0.0, ANIM_FUNC_LINEAR);
		}


		fade_out_labels(time);

		AnimColor(g_triangles[0], 1.0, 1.0, 1.0, 0.2, 100.0, 0.0, ANIM_FUNC_LINEAR);
		AnimColor(g_corners[0][0], 1.0, 1.0, 1.0, 0.2, 100.0, 0.0, ANIM_FUNC_LINEAR);
		AnimColor(g_corners[0][1], 1.0, 1.0, 1.0, 0.2, 100.0, 0.0, ANIM_FUNC_LINEAR);
		AnimColor(g_corners[0][2], 1.0, 1.0, 1.0, 0.2, 100.0, 0.0, ANIM_FUNC_LINEAR);
		AnimColor(g_triangles[1], 1.0, 1.0, 1.0, 0.8, 100.0, 0.0, ANIM_FUNC_LINEAR);
		AnimColor(g_corners[1][0], 1.0, 1.0, 1.0, 0.8, 100.0, 0.0, ANIM_FUNC_LINEAR);
		AnimColor(g_corners[1][1], 1.0, 1.0, 1.0, 0.8, 100.0, 0.0, ANIM_FUNC_LINEAR);
		AnimColor(g_corners[1][2], 1.0, 1.0, 1.0, 0.8, 100.0, 0.0, ANIM_FUNC_LINEAR);
		AnimColor(g_triangles[2], 1.0, 1.0, 1.0, 0.2, 100.0, 0.0, ANIM_FUNC_LINEAR);
		AnimColor(g_corners[2][0], 1.0, 1.0, 1.0, 0.2, 100.0, 0.0, ANIM_FUNC_LINEAR);
		AnimColor(g_corners[2][1], 1.0, 1.0, 1.0, 0.2, 100.0, 0.0, ANIM_FUNC_LINEAR);
		AnimColor(g_corners[2][2], 1.0, 1.0, 1.0, 0.2, 100.0, 0.0, ANIM_FUNC_LINEAR);

		z = 0.0;
		for(new i; i < 45; i++) { // towards the one in the middle
			SetPos(g_triangles[0], xs[0], ys[0], 130.0 - z, 0);
			SetPos(g_corners[0][0], xs[1], ys[1], 130.0 - z, 0);
			SetPos(g_corners[0][1], xs[2], ys[2], 130.0 - z, 0);
			SetPos(g_corners[0][2], xs[3], ys[3], 130.0 - z, 0);
			SetPos(g_triangles[2], xs[0], ys[0], -(130.0 - z), 0);
			SetPos(g_corners[2][0], xs[1], ys[1], -(130.0 - z), 0);
			SetPos(g_corners[2][1], xs[2], ys[2], -(130.0 - z), 0);
			SetPos(g_corners[2][2], xs[3], ys[3], -(130.0 - z), 0);
			z = z + step;
			if(z >= 130.0) { break; }
			step = 0.8 * step;
			sleep;
		}
		// Exactly there
		SetPos(g_triangles[0], xs[0], ys[0], 0.0, 0);
		SetPos(g_corners[0][0], xs[1], ys[1], 0.0, 0);
		SetPos(g_corners[0][1], xs[2], ys[2], 0.0, 0);
		SetPos(g_corners[0][2], xs[3], ys[3], 0.0, 0);
		SetPos(g_triangles[2], xs[0], ys[0], 0.0, 0);
		SetPos(g_corners[2][0], xs[1], ys[1], 0.0, 0);
		SetPos(g_corners[2][1], xs[2], ys[2], 0.0, 0);
		SetPos(g_corners[2][2], xs[3], ys[3], 0.0, 0);
		// Only one is seen
		SetColor(g_triangles[0], 1.0, 1.0, 1.0, 0.0);
		SetColor(g_corners[0][0], 1.0, 1.0, 1.0, 0.0);
		SetColor(g_corners[0][1], 1.0, 1.0, 1.0, 0.0);
		SetColor(g_corners[0][2], 1.0, 1.0, 1.0, 0.0);
		SetColor(g_triangles[1], 1.0, 1.0, 1.0, 0.8);
		SetColor(g_corners[1][0], 1.0, 1.0, 1.0, 0.8);
		SetColor(g_corners[1][1], 1.0, 1.0, 1.0, 0.8);
		SetColor(g_corners[1][2], 1.0, 1.0, 1.0, 0.8);
		SetColor(g_triangles[2], 1.0, 1.0, 1.0, 0.0);
		SetColor(g_corners[2][0], 1.0, 1.0, 1.0, 0.0);
		SetColor(g_corners[2][1], 1.0, 1.0, 1.0, 0.0);
		SetColor(g_corners[2][2], 1.0, 1.0, 1.0, 0.0);

		g_ring = 1; // NOTE: bug: g_small_triangle stays at the last ring, and the camera goes there


		SetPos(g_glow, xs[0], ys[0], 0.0, 0);
		while(ANIM_DONE != AnimGetState(g_glow, ANIM_COLOR)) { sleep; }
		AnimColor(g_glow, 1.0, 1.0, 1.0, 1.0, 100.0, 0.0, ANIM_FUNC_LINEAR);

		APP_STATUS = STATUS_TOP;
	}
}
