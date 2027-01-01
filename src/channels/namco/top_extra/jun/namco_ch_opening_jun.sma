// top_extra/jun/namco_ch_opening_jun.bnx: Small 2.1.0, sc -d1 -t0 -\ -C+ -P+ -;+ KIT=8
// The opening of June: it rains, and the logo is under the water

#include <bn>

new g_dir[] = "top_extra/jun";
public root; // object of the page

/* @line 13 */
public NamcoChDemo()
{
	new url[256];
	new node;
	new mesh;
	new phase[14][7];

	new rain_max = 50;
	new anchors[50];
	new drops[50];
	new Float:rain_x[50];
	new Float:rain_y[50];
	new rain_step[50];

	new last;




	sprintf(url, "%s/NamcoChLogo.png", g_dir);
	do {
		imgDecStart(url, 0, 0, -1, 100, 0);
		sleep;
	} while(IMG_DONE != wait_image_decode());
	SetTexture(Self(), imgTexID(), 0, -1); // this object is the logo of the channel
	SetColor(Self(), 1.0, 1.0, 1.0, 0.0);
	SetPos(Self(), 320.0, 224.0, 0.0, 0);
	SetScale(Self(), 260.0, 120.0, 1.0);
	SetOptionF(Self(), TAG("ZOFS"), 1000.0);
	SetOptionI(Self(), TAG("ALPH"), BLEND_ADD);

	node = CreateNull(root);


	sprintf(url, "%s/Jun_Raine.png", g_dir);
	do {
		imgDecStart(url, 0, 0, -1, 100, 0);
		sleep;
	} while(IMG_DONE != wait_image_decode());
	for(new i; i < rain_max; i++) {
		rain_x[i] = float(random(640)); // where each drop lands, and in how many frames
		rain_y[i] = 448.0;
		rain_step[i] = random(50) + 30;

		anchors[i] = CreateNull(node);
		SetPos(anchors[i], rain_x[i], rain_y[i], 0.0, 0);
		SetRot(anchors[i], 0.0, 0.0, -(random(10) + 10) * g_pi / 180.0, 0, 0);

		drops[i] = CreatePlane(anchors[i]);
		SetTexture(drops[i], imgTexID(), 0, -1);
		SetPos(drops[i], 0.0, 20.0 * -rain_step[i], 0.0, 0);
		SetScale(drops[i], 1.5, 30.0, 1.0);
		SetColor(drops[i], 1.0, 1.0, 1.0, 1.0);
		SetOptionI(drops[i], TAG("ALPH"), BLEND_ADD);
		SetOptionF(drops[i], TAG("ZOFS"), 30.0);
	}

	// The logo, on a sheet of 14 x 7 points
	mesh = CreateMesh(node);
	sprintf(url, "%s/Jun_Logo.png", g_dir);
	do {
		imgDecStart(url, 0, 0, -1, 100, 0);
		sleep;
	} while(IMG_DONE != wait_image_decode());
	SetTexture(mesh, imgTexID(), 0, -1);
	SetColor(mesh, 1.0, 1.0, 1.0, 0.0);
	SetPos(mesh, 320.0, 224.0, 0.0, 0);
	SetRot(mesh, -50.0 * g_pi / 180.0, 0.0, 0.0, 0, 0);
	SetOptionF(mesh, TAG("ZOFS"), 20.0);
	SetOptionF(mesh, TAG("CLIP"), 0.0, 0, 13.0, 6.0);
	SetOptionF(mesh, TAG("DIVU"), 2.0);
	SetOptionF(mesh, TAG("DIVV"), 2.0);
	SetOptionI(mesh, TAG("TYPE"), MESH_BICUBIC);
	SetOptionI(mesh, TAG("ALPH"), BLEND_ADD);
	SetOptionI(mesh, TAG("PNUM"), 14, 7);

	for(new row; row <= 6; row++) {
		for(new col; col <= 13; col++) {
			new Float:x = 20.0 * (col - 6.5);
			new Float:y = 20.0 * (3 - row);
			phase[col][row] = floatround(16.0 * sqrt(x * x + y * y), 0) % 360; // of the wave

			SetOptionI(mesh, TAG("PIDX"), row * 14 + col);
			SetOptionF(mesh, TAG("PPOS"), x, y, 0);
		}
	}


	// The jingle
	SendMessage(root, TAG("SND"), TAG("JIN"), 0, 0, 0);




	last = 120;
	for(new frame; frame <= last + 100; frame++) {
		new Float:level;
		new Float:height;

		// The water calms down
		if(frame > 100) {
			level = 1.0 + cos((90.0 + 90.0 * (frame - 100) / last) * g_pi / 180.0);
			height = 15.0 * level;

			for(new row; row <= 6; row++) {
				for(new col; col <= 13; col++) {
					new Float:px;
					new Float:py;
					new Float:pz;
					SetOptionI(mesh, TAG("PIDX"), row * 14 + col); // only the depth changes
					GetOptionF(mesh, TAG("PPOS"), px, py, pz);

					pz = sin((11.0 * frame + phase[col][row]) * g_pi / 180.0) * height;
					SetOptionF(mesh, TAG("PPOS"), px, py, pz);
				}
			}
			SetColor(mesh, 1.0, 1.0, 1.0, 1.0 - level);
		} else {
			level = 1.0;
		}



		for(new i; i < rain_max; i++) {
			rain_step[i]--; // each drop falls, then starts again
			if(rain_step[i] < 0) {
				rain_x[i] = float(random(640));
				rain_y[i] = 448.0;
				rain_step[i] = random(50) + 30;
				SetPos(anchors[i], rain_x[i], rain_y[i], 0.0, 0);
			}
			SetPos(drops[i], 0.0, 20.0 * -rain_step[i], 0.0, 0);
			SetColor(drops[i], 1.0, 1.0, 1.0, level);
		}

		sleep;
	}

	// The page can load the rest
	SendMessage(Scene(0), TAG("OPEN"), 0, 0, 0, 0);
	wait_ms(300);


	new Float:end_x = get_tag_attr("IMG", "namco_ch", "posX", url, 256) ? atof(url) : 0.0; // to its place in the page
	new Float:end_y = get_tag_attr("IMG", "namco_ch", "posY", url, 256) ? atof(url) : 0.0;

	SetPos(Self(), 320.0, 224.0, 0.0, 0);
	SetScale(Self(), 260.0, 120.0, 1.0);
	SetRot(Self(), -50.0 * g_pi / 180.0, 0.0, 0.0, 0, 0);

	AnimColor(Self(), 1.0, 1.0, 1.0, 1.0, 1000.0, 0.0, ANIM_FUNC_ANGULER);
	AnimMoveLine(Self(), end_x, end_y, 0.0, 1000.0, 0.0, ANIM_FUNC_ANGULER);
	AnimRotate(Self(), 0.0, 0.0, 0.0, 1000.0, 0.0, ANIM_FUNC_ANGULER, 0);
	AnimScale(Self(), 260.0 * 0.53, 120.0 * 0.53, 1.0, 1000.0, 0.0, ANIM_FUNC_ANGULER);
	// The sheet goes with the logo
	AnimColor(mesh, 0.0, 0.0, 0.0, 0.0, 1000.0, 0.0, ANIM_FUNC_ANGULER);
	AnimMoveLine(mesh, end_x, end_y, 0.0, 1000.0, 0.0, ANIM_FUNC_ANGULER);
	AnimRotate(mesh, 0.0, 0.0, 0.0, 1000.0, 0.0, ANIM_FUNC_ANGULER, 0);
	AnimScale(mesh, 1.0 * 0.53, 1.0 * 0.53, 1.0, 1000.0, 0.0, ANIM_FUNC_ANGULER);

	while(ANIM_DONE != AnimGetState(mesh, ANIM_SCALE)) { sleep; }




	Destroy(node);
	Abort(Self());
}
