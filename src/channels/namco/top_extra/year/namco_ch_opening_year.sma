// top_extra/year/namco_ch_opening_year.bnx: Small 2.1.0, sc -d1 -t0 -\ -C+ -P+ -;+ KIT=8
// The opening of the new year: a message, a stamp, flowers in the wind

#include <bn>

new g_dir[] = "top_extra/year";
public root; // object of the page

// Flowers in the wind
/* @line 13 */
public YearFlowerBlow()
{
	new url[256];
	const FLOWER_MAX = 20;
	new Float:pos[FLOWER_MAX * 3];
	new Float:angle[FLOWER_MAX];
	new Float:speed[FLOWER_MAX * 3];

	for(new i; i < FLOWER_MAX; i++) {
		pos[i * 3 + 0] = random(6400) / 10.0; // anywhere in the page
		pos[i * 3 + 1] = -random(4480) / 10.0;
		pos[i * 3 + 2] = 0.0;
		angle[i] = random(3600) / 10.0;
		speed[i * 3 + 0] = (random(10) + 2) / 10.0;
		speed[i * 3 + 1] = -(random(5) + 2) / 10.0;
		speed[i * 3 + 2] = (random(15) + 2) / 10.0;
	}


	sprintf(url, "%s/Year_flower.png", g_dir);
	do {
		imgDecStart(url, 0, 0, -1, 100, 0);
		sleep;
	} while(IMG_DONE != wait_image_decode());

	new flowers = CreateParticle(Self());
	SetTexture(flowers, imgTexID(), 0, -1);
	SetColor(flowers, 1.0, 1.0, 1.0, 0.2);
	SetOptionI(flowers, TAG("TYPE"), PARTICLE_POINTS);
	SetOptionI(flowers, TAG("PNUM"), FLOWER_MAX);
	SetOptionP(flowers, TAG("PPOS"), pos, FLOWER_MAX * 3);
	SetOptionF(flowers, TAG("ZOFS"), 515.0);
	SetOptionF(flowers, TAG("SIZE"), 300.0);

	for(;;) {
		for(new i; i < FLOWER_MAX; i++) {
			pos[i * 3 + 0] += speed[i * 3 + 0] + cos(angle[i] * g_pi / 180.0); // down and to the side
			pos[i * 3 + 1] += speed[i * 3 + 1];
			angle[i] += speed[i * 3 + 2];
			// In again from the other side
			if(pos[i * 3 + 0] < -30.0) { pos[i * 3 + 0] += 700.0; }
			if(pos[i * 3 + 0] > 670.0) { pos[i * 3 + 0] -= 700.0; }
			if(pos[i * 3 + 1] < -448.0) { pos[i * 3 + 1] += 448.0; }

		}
		SetOptionP(flowers, TAG("PPOS"), pos, FLOWER_MAX * 3);
		sleep;
	}
}

/* @line 64 */
public NamcoChDemo()
{
	new url[256];
	new node;
	new black;
	new back;
	new front;
	new letters[18];
	new logo;
	// The page can load the rest
	SendMessage(Scene(0), TAG("OPEN"), 0, 0, 0, 0);




	sprintf(url, "%s/NamcoChLogo.png", g_dir);
	do {
		imgDecStart(url, 0, 0, -1, 100, 0);
		sleep;
	} while(IMG_DONE != wait_image_decode());
	SetTexture(Self(), imgTexID(), 0, -1); // this object is the logo of the channel
	SetColor(Self(), 1.0, 1.0, 1.0, 0.0);
	SetPos(Self(), 320.0, 224.0, 0.0, 0);
	SetScale(Self(), 260.0, 120.0, 1.0);
	SetOptionF(Self(), TAG("ZOFS"), 1500.0);
	SetOptionI(Self(), TAG("ALPH"), BLEND_ADD);
	new Float:end_x = get_tag_attr("IMG", "namco_ch", "posX", url, 256) ? atof(url) : 0.0; // to its place in the page
	new Float:end_y = get_tag_attr("IMG", "namco_ch", "posY", url, 256) ? atof(url) : 0.0;
	SetPos(Self(), end_x, end_y, 0.0, 0);
	SetScale(Self(), 260.0 * 0.53, 120.0 * 0.53, 1.0);

	node = CreateNull(root);
	AttachScript(node, "YearFlowerBlow", "", "");


	black = CreatePlane(node);
	SetColor(black, 0.0, 0.0, 0.0, 1.0);
	SetPos(black, 320.0, 224.0, 0.0, 0);
	SetScale(black, 640.0, 448.0, 1.0);
	SetOptionF(black, TAG("ZOFS"), 800.0);


	sprintf(url, "%s/Year_bgi.png", g_dir);
	do {
		imgDecStart(url, 0, 0, -1, 100, 0);
		sleep;
	} while(IMG_DONE != wait_image_decode());
	back = CreatePlane(node);
	SetTexture(back, imgTexID(), 0, -1);
	SetColor(back, 1.0, 1.0, 1.0, 1.0);
	SetPos(back, 320.0, 224.0, 0.0, 0);
	SetScale(back, 640.0, 328.0, 1.0);
	SetOptionF(back, TAG("ZOFS"), 510.0);


	sprintf(url, "%s/Year_fgi.png", g_dir);
	do {
		imgDecStart(url, 0, 0, -1, 100, 0);
		sleep;
	} while(IMG_DONE != wait_image_decode());
	front = CreatePlane(node);
	SetTexture(front, imgTexID(), 0, -1);
	SetColor(front, 1.0, 1.0, 1.0, 1.0);
	SetPos(front, 320.0, 224.0, 0.0, 0);
	SetScale(front, 640.0, 328.0, 1.0);
	SetOptionF(front, TAG("ZOFS"), 520.0);

	// The message: two rows of nine letters
	sprintf(url, "%s/Year_mess.png", g_dir);
	do {
		imgDecStart(url, 0, 0, -1, 100, 1);
		sleep;
	} while(IMG_DONE != wait_image_decode());
	for(new row; row < 2; row++) {
		for(new col; col < 9; col++) {
			imgTrimStart(col * 45, row * 45, 45, 45);
			wait_image_trim();
			letters[row * 9 + col] = CreatePlane(node);
			SetTexture(letters[row * 9 + col], imgTexID(), 0, -1);
			SetColor(letters[row * 9 + col], 1.0, 1.0, 1.0, 0.0);
			SetPos(letters[row * 9 + col], 320.0 + (col - 4) * 45, 120.0 + row * 45, 0.0, 0);
			SetScale(letters[row * 9 + col], 3.0, 3.0, 1.0);
			SetLocalScale(letters[row * 9 + col], 45.0, 45.0, 1.0);
			SetOptionF(letters[row * 9 + col], TAG("ZOFS"), 530.0);
		}
	}

	// A stamp
	sprintf(url, "%s/Year_logo.png", g_dir);
	do {
		imgDecStart(url, 0, 0, -1, 100, 0);
		sleep;
	} while(IMG_DONE != wait_image_decode());
	logo = CreatePlane(node);
	SetTexture(logo, imgTexID(), 0, -1);
	SetColor(logo, 1.0, 1.0, 1.0, 0.0);
	SetPos(logo, 556.0, 328.0, 0.0, 0);
	SetScale(logo, 148.0, 70.0, 1.0);
	SetOptionF(logo, TAG("ZOFS"), 511.0);





	AnimColor(black, 0.0, 0.0, 0.0, 0.0, 600.0, 0.0, ANIM_FUNC_LINEAR);

	while(ANIM_DONE != AnimGetState(black, ANIM_COLOR)) { sleep; }

	// The jingle
	SendMessage(root, TAG("SND"), TAG("JIN"), 0, 0, 0);


	for(new i; i < 18; i++) {
		AnimColor(letters[i], 1.0, 1.0, 1.0, 1.0, 600.0, 150.0 * i, ANIM_FUNC_ANGULER); // one after the other
		AnimScale(letters[i], 1.0, 1.0, 1.0, 600.0, 150.0 * i, ANIM_FUNC_ANGULER);
	}
	while(ANIM_DONE != AnimGetState(letters[17], ANIM_COLOR)) { sleep; }


	wait_ms(900);

	// The stamp, and everything shakes
	SetColor(logo, 1.0, 1.0, 1.0, 1.0);
	AnimMoveLine(node, 0.0, 0.0, -20.0, 60.0, 0.0, ANIM_FUNC_SLOWER); while(ANIM_DONE != AnimGetState(node, ANIM_MOVE)) { sleep; }
	AnimMoveLine(node, 0.0, 0.0, 10.0, 60.0, 0.0, ANIM_FUNC_ANGULER); while(ANIM_DONE != AnimGetState(node, ANIM_MOVE)) { sleep; }
	AnimMoveLine(node, 0.0, 0.0, -5.0, 60.0, 0.0, ANIM_FUNC_ANGULER); while(ANIM_DONE != AnimGetState(node, ANIM_MOVE)) { sleep; }
	AnimMoveLine(node, 0.0, 0.0, 2.0, 60.0, 0.0, ANIM_FUNC_ANGULER); while(ANIM_DONE != AnimGetState(node, ANIM_MOVE)) { sleep; }
	AnimMoveLine(node, 0.0, 0.0, 0.0, 60.0, 0.0, ANIM_FUNC_ANGULER); while(ANIM_DONE != AnimGetState(node, ANIM_MOVE)) { sleep; }


	wait_ms(900);


	AnimColor(Self(), 1.0, 1.0, 1.0, 1.0, 900.0, 0.0, ANIM_FUNC_ANGULER);
	AnimColor(black, 0.0, 0.0, 0.0, 1.0, 900.0, 0.0, ANIM_FUNC_ANGULER);
	while(ANIM_DONE != AnimGetState(black, ANIM_COLOR)) { sleep; }





	Destroy(node);
	Abort(Self());
}
