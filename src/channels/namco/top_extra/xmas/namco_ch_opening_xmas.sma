// top_extra/xmas/namco_ch_opening_xmas.bnx: Small 2.1.0, sc -d1 -t0 -\ -C+ -P+ -;+ KIT=8
// The opening of Christmas: snow, a tree with its lights, fireworks

#include <bn>

new g_dir[] = "top_extra/xmas";
public root; // object of the page
public TARGET1; // the lights of an animation, and its time
public TARGET2;
public INTER;
public Float:PX; // where a firework is
public Float:PY;
public TEX_ID;

/* @line 19 */
public XmasSnowFall()
{
	new url[256];
	const SNOW_MAX = 30;
	new Float:pos[SNOW_MAX * 3];
	new Float:axes[SNOW_MAX * 6];
	new Float:speed[SNOW_MAX * 2];
	new Float:angle[SNOW_MAX];
	new Float:spin[SNOW_MAX];

	sprintf(url, "%s/Xmas_Snow.png", g_dir);
	do {
		imgDecStart(url, 0, 0, -1, 100, 0);
		sleep;
	} while(IMG_DONE != wait_image_decode());

	for(new i; i < SNOW_MAX; i++) {
		pos[i * 3 + 0] = random(6400) / 10.0; // anywhere in the page
		pos[i * 3 + 1] = -random(4480) / 10.0;
		pos[i * 3 + 2] = 0.0;
		speed[i * 2 + 0] = (random(5) - 2) / 10.0;
		speed[i * 2 + 1] = -(random(8) + 3) / 10.0;
		angle[i] = random(3600) / 10.0;
		spin[i] = (random(51) - 25) / 10.0;
		axes[i * 6 + 0] = 0.0;
		axes[i * 6 + 1] = 0.0;
		axes[i * 6 + 2] = 0.0;
		axes[i * 6 + 3] = 0.0;
		axes[i * 6 + 4] = 0.0;
		axes[i * 6 + 5] = 0.0;
	}

	new snow = CreateParticle(Self());
	SetTexture(snow, imgTexID(), 0, -1);
	SetColor(snow, 1.0, 1.0, 1.0, 1.0);
	SetOptionI(snow, TAG("TYPE"), PARTICLE_QUADS);
	SetOptionI(snow, TAG("PNUM"), SNOW_MAX);
	SetOptionP(snow, TAG("PPOS"), pos, SNOW_MAX * 3);
	SetOptionI(snow, TAG("ALPH"), BLEND_ADD);
	SetOptionF(snow, TAG("ZOFS"), 50.0);

	for(;;) {
		for(new i; i < SNOW_MAX; i++) {
			pos[i * 3 + 0] += speed[i * 2 + 0];
			pos[i * 3 + 1] += speed[i * 2 + 1];
			angle[i] += spin[i];
			axes[i * 6 + 0] = 10.0 * cos(angle[i] * g_pi / 180.0); // the two sides, turned
			axes[i * 6 + 1] = 10.0 * sin(angle[i] * g_pi / 180.0);
			axes[i * 6 + 3] = 10.0 * cos((90 + angle[i]) * g_pi / 180.0);
			axes[i * 6 + 4] = 10.0 * sin((90 + angle[i]) * g_pi / 180.0);
			// In again from the other side
			if(pos[i * 3 + 0] < -30.0) { pos[i * 3 + 0] += 700.0; }
			if(pos[i * 3 + 0] > 670.0) { pos[i * 3 + 0] -= 700.0; }
			if(pos[i * 3 + 1] < -448.0) { pos[i * 3 + 1] += 448.0; }

		}
		SetOptionP(snow, TAG("PPOS"), pos, SNOW_MAX * 3);
		SetOptionP(snow, TAG("PAXS"), axes, SNOW_MAX * 6);
		sleep;
	}
}

// One, at PX and PY
/* @line 81 */
public XmasFireWorks()
{
	const SPARK_MAX = 30;
	new Float:pos[SPARK_MAX * 3];
	new Float:speed[SPARK_MAX * 3];

	for(new i; i < SPARK_MAX; i++) {
		new Float:angle = random(3600) / 10.0;
		new Float:size = (random(200) + 100) / 90.0;
		pos[i * 3 + 0] = 2.0 * (cos(angle * g_pi / 180.0) * size);
		pos[i * 3 + 1] = 2.0 * (sin(angle * g_pi / 180.0) * size);
		pos[i * 3 + 2] = 0.0;
		speed[i * 3 + 0] = cos(angle * g_pi / 180.0) * size;
		speed[i * 3 + 1] = sin(angle * g_pi / 180.0) * size;
		speed[i * 3 + 2] = 0.0;
	}

	new sparks = CreateParticle(Self());
	SetTexture(sparks, TEX_ID, 0, -1);
	SetPos(sparks, PX, PY, 0.0, 0);
	SetColor(sparks, 1.0, 1.0, 1.0, 0.0);
	SetOptionI(sparks, TAG("TYPE"), PARTICLE_POINTS);
	SetOptionI(sparks, TAG("PNUM"), SPARK_MAX);
	SetOptionP(sparks, TAG("PPOS"), pos, SPARK_MAX * 3);
	SetOptionI(sparks, TAG("ALPH"), BLEND_ADD);
	SetOptionF(sparks, TAG("ZOFS"), 300.0);
	SetOptionF(sparks, TAG("SIZE"), 500.0);

	for(new frame; frame < 50; frame++) {
		for(new i; i < SPARK_MAX; i++) {
			pos[i * 3 + 0] += speed[i * 3 + 0];
			pos[i * 3 + 1] += speed[i * 3 + 1];
			speed[i * 3 + 0] *= 0.995; // slower and slower, falling
			speed[i * 3 + 1] *= 0.995;
			speed[i * 3 + 1] -= 0.1;
		}
		SetColor(sparks, 1.0, 1.0, 1.0, (50 - frame) / 50.0);
		SetOptionP(sparks, TAG("PPOS"), pos, SPARK_MAX * 3);
		sleep;
	}

	Abort(Self());
}

// Lights on and off: two images in turn
/* @line 125 */
public XmasToggleAnim()
{
	for(;;) {
		AnimColor(TARGET1, 1.0, 1.0, 1.0, 1.0, 60.0, 0.0, ANIM_FUNC_LINEAR);
		AnimColor(TARGET2, 1.0, 1.0, 1.0, 0.0, 60.0, 0.0, ANIM_FUNC_LINEAR);
		wait_ms(INTER);
		AnimColor(TARGET1, 1.0, 1.0, 1.0, 0.0, 60.0, 0.0, ANIM_FUNC_LINEAR);
		AnimColor(TARGET2, 1.0, 1.0, 1.0, 1.0, 60.0, 0.0, ANIM_FUNC_LINEAR);
		wait_ms(INTER);
	}
}

// A light that fades in and out
/* @line 137 */
public XmasSingleAnim()
{
	for(;;) {
		AnimColor(TARGET1, 1.0, 1.0, 1.0, 1.0, float(INTER), 0.0, ANIM_FUNC_LINEAR);
		while(AnimGetState(TARGET1, ANIM_COLOR) == ANIM_RUN) {
			sleep;
		}
		AnimColor(TARGET1, 1.0, 1.0, 1.0, 0.0, float(INTER), 0.0, ANIM_FUNC_LINEAR);
		while(AnimGetState(TARGET1, ANIM_COLOR) == ANIM_RUN) {
			sleep;
		}
	}
}

/* @line 151 */
public NamcoChDemo()
{
	new url[256];
	new node;
	new back;
	new logo;
	new tree[8];
	new letters[16][2];
	new blinkers[5];
	new blacks[2];
	new Float:letter_x[16] = {-220.0, -150.0, -110.0, -85.0, -65.0, -40.0, 0.0, 40.0, 65.0, 85.0, 100.0, 120.0, 155.0, 190.0, 210.0, 250.0};


	new spark;




	sprintf(url, "%s/NamcoChLogoRed.png", g_dir);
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


	sprintf(url, "%s/Xmas_Part.png", g_dir);
	do {
		imgDecStart(url, 0, 0, -1, 100, 0);
		sleep;
	} while(IMG_DONE != wait_image_decode());
	imgKeepTex(spark = imgTexID()); // the texture of the fireworks


	for(new i; i < 2; i++) {
		blacks[i] = CreatePlane(node); // one behind, and one in front for the end
		SetColor(blacks[i], 0.0, 0.0, 0.0, 0 == i ? 1.0 : 0.0);
		SetPos(blacks[i], 320.0, 224.0, 0.0, 0);
		SetScale(blacks[i], 640.0, 448.0, 1.0);
		SetOptionF(blacks[i], TAG("ZOFS"), 0 == i ? 150.0 : 500.0);
	}

	AttachScript(node, "XmasSnowFall");


	back = CreatePlane(node);
	sprintf(url, "%s/Xmas_Base.png", g_dir);
	do {
		imgDecStart(url, 0, 0, -1, 100, 0);
		sleep;
	} while(IMG_DONE != wait_image_decode());
	SetTexture(back, imgTexID(), 0, -1);
	SetColor(back, 1.0, 1.0, 1.0, 1.0);
	SetPos(back, 320.0, 224.0, 0.0, 0);
	SetScale(back, 640.0, 328.0, 1.0);
	SetOptionF(back, TAG("ZOFS"), 100.0);
	SetOptionI(back, TAG("ALPH"), BLEND_ADD);


	logo = CreatePlane(node);
	sprintf(url, "%s/Xmas_Logo.png", g_dir);
	do {
		imgDecStart(url, 0, 0, -1, 100, 0);
		sleep;
	} while(IMG_DONE != wait_image_decode());
	SetTexture(logo, imgTexID(), 0, -1);
	SetColor(logo, 1.0, 1.0, 1.0, 0.0);
	SetPos(logo, 320.0, 224.0, 0.0, 0);
	SetScale(logo, 260.0, 120.0, 1.0);
	SetOptionF(logo, TAG("ZOFS"), 400.0);
	SetOptionI(logo, TAG("ALPH"), BLEND_ADD);

	// The tree: its lights are seven images
	sprintf(url, "%s/Xmas_Tree.png", g_dir);
	do {
		imgDecStart(url, 0, 0, -1, 100, 1);
		sleep;
	} while(IMG_DONE != wait_image_decode());
	for(new i; i < 8; i++) {
		imgTrimStart(i * 140, 0, 140, 230);
		wait_image_trim();

		tree[i] = CreatePlane(node);
		SetTexture(tree[i], imgTexID(), 0, -1);
		SetColor(tree[i], 1.0, 1.0, 1.0, 0.0);
		SetPos(tree[i], 320.0, 224.0, 0.0, 0);
		SetScale(tree[i], 140.0, 230.0, 1.0);
		SetOptionF(tree[i], TAG("ZOFS"), 110.0 + 0.1 * i);
		SetOptionI(tree[i], TAG("ALPH"), BLEND_ADD);
	}


	AttachScript(blinkers[0] = CreateNull(node), "XmasToggleAnim");
	SetPubVar(blinkers[0], "TARGET1", tree[0]);
	SetPubVar(blinkers[0], "TARGET2", tree[1]);
	SetPubVar(blinkers[0], "INTER", 300);

	AttachScript(blinkers[1] = CreateNull(node), "XmasToggleAnim");
	SetPubVar(blinkers[1], "TARGET1", tree[5]);
	SetPubVar(blinkers[1], "TARGET2", tree[6]);
	SetPubVar(blinkers[1], "INTER", 800);

	AttachScript(blinkers[2] = CreateNull(node), "XmasSingleAnim");
	SetPubVar(blinkers[2], "TARGET1", tree[2]);
	SetPubVar(blinkers[2], "INTER", 550);

	AttachScript(blinkers[3] = CreateNull(node), "XmasSingleAnim");
	SetPubVar(blinkers[3], "TARGET1", tree[3]);
	SetPubVar(blinkers[3], "INTER", 730);

	AttachScript(blinkers[4] = CreateNull(node), "XmasSingleAnim");
	SetPubVar(blinkers[4], "TARGET1", tree[4]);
	SetPubVar(blinkers[4], "INTER", 390);
	// This one is always there
	SetColor(tree[7], 1.0, 1.0, 1.0, 1.0);


	sprintf(url, "%s/Xmas_Merry.png", g_dir); // the greeting, in 16 parts
	do {
		imgDecStart(url, 0, 0, -1, 100, 1);
		sleep;
	} while(IMG_DONE != wait_image_decode());
	for(new i; i < 16; i++) {
		imgTrimStart(i * 80, 0, 80, 150);
		wait_image_trim();
		// They grow from this point
		letters[i][0] = CreatePlane(node);
		SetPos(letters[i][0], 320.0, 324.0, 0.0, 0);
		SetScale(letters[i][0], 0.8, 0.8, 1.0);

		letters[i][1] = CreatePlane(letters[i][0]);
		SetTexture(letters[i][1], imgTexID(), 0, -1);
		SetColor(letters[i][1], 1.0, 1.0, 1.0, 0.0);
		SetPos(letters[i][1], letter_x[i], -189.0, 0.0, 0);
		SetLocalScale(letters[i][1], 80.0, 150.0, 1.0);
		SetOptionF(letters[i][1], TAG("ZOFS"), 200.0 + 0.1 * i);
		SetOptionI(letters[i][1], TAG("ALPH"), BLEND_ADD);
	}

	// The jingle
	SendMessage(root, TAG("SND"), TAG("JIN"), 0, 0, 0);




	// The letters come, one after the other
	for(new i; i < 16; i++) {
		AnimScale(letters[i][0], 1.0, 1.0, 1.0, 300.0, 60.0 * i, ANIM_FUNC_ANGULER);
		AnimColor(letters[i][1], 1.0, 1.0, 1.0, 1.0, 300.0, 60.0 * i, ANIM_FUNC_LINEAR);
	}
	// A firework for each one, on an arc
	for(new i; i < 16; i++) {
		while(ANIM_RUN != AnimGetState(letters[i][1], ANIM_COLOR)) { sleep; }
		AttachScript(letters[i][0], "XmasFireWorks");
		SetPubVar(letters[i][0], "PX", 600.0 * cos((90.0 - 3.5 * (i - 7.5)) * g_pi / 180.0));
		SetPubVar(letters[i][0], "PY", 370 - 600.0 * sin((90.0 - 3.5 * (i - 7.5)) * g_pi / 180.0));
		SetPubVar(letters[i][0], "TEX_ID", spark);
	}

	while(ANIM_DONE != AnimGetState(letters[16 - 1][1], ANIM_COLOR)) { sleep; }

	// The tree and its picture appear
	AnimColor(blacks[0], 0.0, 0.0, 0.0, 0.0, 600.0, 0.0, ANIM_FUNC_LINEAR);

	while(ANIM_DONE != AnimGetState(blacks[0], ANIM_COLOR)) { sleep; }
	// The page can load the rest
	SendMessage(Scene(0), TAG("OPEN"), 0, 0, 0, 0);
	wait_ms(800);

	// To its place in the page
	new Float:end_x = get_tag_attr("IMG", "namco_ch", "posX", url, 256) ? atof(url) : 0.0;
	new Float:end_y = get_tag_attr("IMG", "namco_ch", "posY", url, 256) ? atof(url) : 0.0;

	SetPos(Self(), end_x, end_y, 0.0, 0);
	SetScale(Self(), 260.0 * 0.53, 120.0 * 0.53, 1.0);
	AnimColor(logo, 1.0, 1.0, 1.0, 1.0, 200.0, 0.0, ANIM_FUNC_ANGULER);
	AnimMoveLine(logo, end_x, end_y, 0.0, 1000.0, 0.0, ANIM_FUNC_ANGULER);
	AnimScale(logo, 260.0 * 0.53, 120.0 * 0.53, 1.0, 1000.0, 0.0, ANIM_FUNC_ANGULER);
	while(ANIM_DONE != AnimGetState(logo, ANIM_SCALE)) { sleep; }


	wait_ms(1800);


	AnimColor(Self(), 1.0, 1.0, 1.0, 1.0, 900.0, 0.0, ANIM_FUNC_ANGULER);
	AnimColor(blacks[1], 0.0, 0.0, 0.0, 1.0, 900.0, 0.0, ANIM_FUNC_ANGULER);
	while(ANIM_DONE != AnimGetState(blacks[1], ANIM_COLOR)) { sleep; }




	Destroy(node);
	Abort(Self());
}
