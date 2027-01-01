// top_extra/spring/namco_ch_opening_spring.bnx: Small 2.1.0, sc -d1 -t0 -\ -C+ -P+ -;+ KIT=8
// The opening of spring: petals, and the logo of the season

#include <bn>

new g_dir[] = "top_extra/spring";
public root; // object of the page

/* @line 13 */
public NamcoChDemo()
{
	new url[256];
	new node;
	new logo;
	const PETAL_MAX = 70;
	new petals[PETAL_MAX];
	new Float:x[PETAL_MAX];
	new Float:y[PETAL_MAX];
	new Float:speed_x[PETAL_MAX];
	new Float:speed_y[PETAL_MAX];
	new Float:rx[PETAL_MAX];
	new Float:ry[PETAL_MAX];
	new Float:rz[PETAL_MAX];
	new Float:spin_x[PETAL_MAX];
	new Float:spin_y[PETAL_MAX];
	new Float:spin_z[PETAL_MAX];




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


	logo = CreatePlane(node);
	sprintf(url, "%s/Spring_Logo.png", g_dir);
	do {
		imgDecStart(url, 0, 0, -1, 100, 0);
		sleep;
	} while(IMG_DONE != wait_image_decode());
	SetTexture(logo, imgTexID(), 0, -1);
	SetColor(logo, 1.0, 1.0, 1.0, 0.0);
	SetPos(logo, 320.0, 224.0, 0.0, 0);
	SetScale(logo, 500.0 * 0.3, 300.0 * 0.3, 1.0);
	SetOptionF(logo, TAG("ZOFS"), 20.0);
	SetOptionI(logo, TAG("ALPH"), BLEND_ADD);


	sprintf(url, "%s/Spring_Flower.png", g_dir);
	do {
		imgDecStart(url, 0, 0, -1, 100, 0);
		sleep;
	} while(IMG_DONE != wait_image_decode());

	for(new i; i < PETAL_MAX; i++) {
		x[i] = (random(12800) - 6400) / 10.0; // each one from its place, on its way
		y[i] = (random(3280) - 4480) / 10.0;
		speed_x[i] = (random(30) + 20) / 10.0;
		speed_y[i] = (random(40) + 10) / 10.0;
		rx[i] = random(3600) / 10.0;
		ry[i] = random(3600) / 10.0;
		rz[i] = random(3600) / 10.0;
		spin_x[i] = (random(61) - 30) / 10.0;
		spin_y[i] = (random(61) - 30) / 10.0;
		spin_z[i] = (random(61) - 30) / 10.0;

		petals[i] = CreatePlane(node);
		SetTexture(petals[i], imgTexID(), 0, -1);
		SetColor(petals[i], 1.0, 1.0, 1.0, 1.0);
		SetPos(petals[i], x[i], y[i], 0.0, 0);
		SetScale(petals[i], 100.0 * 0.6, 60.0 * 0.6, 1.0);
		SetRot(petals[i], rx[i] * g_pi / 180.0, ry[i] * g_pi / 180.0, rz[i] * g_pi / 180.0, 0, 0);
		SetOptionF(petals[i], TAG("ZOFS"), 10.0);
		SetOptionI(petals[i], TAG("ALPH"), BLEND_ADD);
	}

	// The jingle
	SendMessage(root, TAG("SND"), TAG("JIN"), 0, 0, 0);




	// The logo of the season, after three seconds
	AnimScale(logo, 500.0, 300.0, 1.0, 2000.0, 3000.0, ANIM_FUNC_ANGULER);
	AnimColor(logo, 1.0, 1.0, 1.0, 1.0, 2000.0, 3000.0, ANIM_FUNC_ANGULER);

	for(new frame; frame <= 400; frame++) {
		for(new i; i < PETAL_MAX; i++) {
			x[i] += speed_x[i];
			y[i] += speed_y[i];
			rx[i] += spin_x[i];
			ry[i] += spin_y[i];
			rz[i] += spin_z[i];
			SetPos(petals[i], x[i], y[i], 0.0, 0);
			SetRot(petals[i], rx[i] * g_pi / 180.0, ry[i] * g_pi / 180.0, rz[i] * g_pi / 180.0, 0, 0);
			if(frame > 370) { // they fade in the end
				SetColor(petals[i], 1.0, 1.0, 1.0, (400 - frame) / 30.0);
			} else {
				SetColor(petals[i], 1.0, 1.0, 1.0, 1.0);
			}
		}
		sleep;
	}

	while(ANIM_DONE != AnimGetState(logo, ANIM_COLOR)) { sleep; }
	// The page can load the rest
	SendMessage(Scene(0), TAG("OPEN"), 0, 0, 0, 0);
	wait_ms(300);


	new Float:end_x = get_tag_attr("IMG", "namco_ch", "posX", url, 256) ? atof(url) : 0.0; // to its place in the page
	new Float:end_y = get_tag_attr("IMG", "namco_ch", "posY", url, 256) ? atof(url) : 0.0;

	SetPos(Self(), 320.0, 224.0, 0.0, 0);
	SetScale(Self(), 260.0, 120.0, 1.0);

	AnimColor(Self(), 1.0, 1.0, 1.0, 1.0, 1000.0, 0.0, ANIM_FUNC_ANGULER);
	AnimMoveLine(Self(), end_x, end_y, 0.0, 1000.0, 0.0, ANIM_FUNC_ANGULER);
	AnimScale(Self(), 260.0 * 0.53, 120.0 * 0.53, 1.0, 1000.0, 0.0, ANIM_FUNC_ANGULER);

	AnimColor(logo, 0.0, 0.0, 0.0, 0.0, 1000.0, 0.0, ANIM_FUNC_ANGULER);
	AnimMoveLine(logo, end_x, end_y, 0.0, 1000.0, 0.0, ANIM_FUNC_ANGULER);
	AnimScale(logo, 500.0 * 0.53, 300.0 * 0.53, 1.0, 1000.0, 0.0, ANIM_FUNC_ANGULER);

	while(ANIM_DONE != AnimGetState(logo, ANIM_SCALE)) { sleep; }




	Destroy(node);
	Abort(Self());
}
