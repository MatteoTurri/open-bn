// top_extra/valen/namco_ch_opening_valen.bnx: Small 2.1.0, sc -d1 -t0 -\ -C+ -P+ -;+ KIT=8
// The opening of Valentine's day: hearts burst from the center

#include <bn>

new g_dir[] = "top_extra/valen";
public root; // object of the page

/* @line 13 */
public NamcoChDemo()
{
	new url[256];
	new node;
	new logo;
	new message;
	const HEART_MAX = 80;
	new hearts[HEART_MAX];
	new Float:x[HEART_MAX];
	new Float:y[HEART_MAX];
	new Float:speed_x[HEART_MAX];
	new Float:speed_y[HEART_MAX];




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
	sprintf(url, "%s/Valen_Logo.png", g_dir);
	do {
		imgDecStart(url, 0, 0, -1, 100, 0);
		sleep;
	} while(IMG_DONE != wait_image_decode());
	SetTexture(logo, imgTexID(), 0, -1);
	SetColor(logo, 1.0, 1.0, 1.0, 0.0);
	SetPos(logo, 320.0, 224.0, 0.0, 0);
	SetScale(logo, 260.0 * 0.5, 120.0 * 0.5, 1.0);
	SetOptionF(logo, TAG("ZOFS"), 20.0);
	SetOptionI(logo, TAG("ALPH"), BLEND_ADD);

	// First a message
	message = CreatePlane(node);
	sprintf(url, "%s/Valen_Mess.png", g_dir);
	do {
		imgDecStart(url, 0, 0, -1, 100, 0);
		sleep;
	} while(IMG_DONE != wait_image_decode());
	SetTexture(message, imgTexID(), 0, -1);
	SetColor(message, 1.0, 1.0, 1.0, 0.0);
	SetPos(message, 320.0, 224.0, 0.0, 0);
	SetScale(message, 300.0, 300.0, 1.0);
	SetOptionF(message, TAG("ZOFS"), 10.0);
	SetOptionI(message, TAG("ALPH"), BLEND_ADD);



	sprintf(url, "%s/Valen_Heart.png", g_dir);
	do {
		imgDecStart(url, 0, 0, -1, 100, 0);
		sleep;
	} while(IMG_DONE != wait_image_decode());

	for(new i; i < HEART_MAX; i++) {
		new Float:angle = random(3600) / 10.0; // all from the center, each one its way
		new Float:speed = (random(60) + 10) / 10.0;
		x[i] = 320.0;
		y[i] = 224.0;
		speed_x[i] = cos(angle * g_pi / 180.0) * speed;
		speed_y[i] = sin(angle * g_pi / 180.0) * speed;

		hearts[i] = CreatePlane(node);
		SetTexture(hearts[i], imgTexID(), 0, -1);
		SetColor(hearts[i], 1.0, 1.0, 1.0, 0.0);
		SetScale(hearts[i], 30.0, 30.0, 1.0);
		SetOptionF(hearts[i], TAG("ZOFS"), 11.0 + 0.1 * i);
		SetOptionI(hearts[i], TAG("ALPH"), BLEND_ADD);
	}

	// The jingle
	SendMessage(root, TAG("SND"), TAG("JIN"), 0, 0, 0);





	AnimColor(message, 1.0, 1.0, 1.0, 1.0, 500.0, 0.0, ANIM_FUNC_LINEAR);
	wait_ms(1800);


	SetColor(message, 1.0, 1.0, 1.0, 0.0);


	AnimColor(logo, 1.0, 1.0, 1.0, 1.0, 1500.0, 0.0, ANIM_FUNC_LINEAR);
	AnimScale(logo, 260.0, 120.0, 1.0, 1500.0, 0.0, ANIM_FUNC_ANGULER);

	// The hearts fly away and fade
	for(new left = 150; left >= 0; left--) {
		for(new i; i < HEART_MAX; i++) {
			speed_y[i] += 0.05; // down in the end
			speed_x[i] *= 0.995;
			speed_y[i] *= 0.995;
			x[i] += speed_x[i];
			y[i] += speed_y[i];
			SetPos(hearts[i], x[i], y[i], 0.0, 0);
			SetColor(hearts[i], 1.0, 1.0, 1.0, left / 150.0);
		}
		sleep;
	}
	// The page can load the rest
	SendMessage(Scene(0), TAG("OPEN"), 0, 0, 0, 0);
	wait_ms(300);


	new Float:end_x = get_tag_attr("IMG", "namco_ch", "posX", url, 256) ? atof(url) : 0.0; // to its place in the page
	new Float:end_y = get_tag_attr("IMG", "namco_ch", "posY", url, 256) ? atof(url) : 0.0;

	SetPos(Self(), end_x, end_y, 0.0, 0);
	SetScale(Self(), 260.0 * 0.53, 120.0 * 0.53, 1.0);
	AnimColor(logo, 1.0, 1.0, 1.0, 1.0, 200.0, 0.0, ANIM_FUNC_ANGULER);
	AnimMoveLine(logo, end_x, end_y, 0.0, 1000.0, 0.0, ANIM_FUNC_ANGULER);
	AnimScale(logo, 260.0 * 0.53, 120.0 * 0.53, 1.0, 1000.0, 0.0, ANIM_FUNC_ANGULER);
	while(ANIM_DONE != AnimGetState(logo, ANIM_SCALE)) { sleep; }




	// The logo of the channel takes the place of this one
	AnimColor(Self(), 1.0, 1.0, 1.0, 1.0, 900.0, 0.0, ANIM_FUNC_ANGULER);
	AnimColor(logo, 0.0, 0.0, 0.0, 0.0, 900.0, 0.0, ANIM_FUNC_ANGULER);
	while(ANIM_DONE != AnimGetState(logo, ANIM_COLOR)) { sleep; }




	Destroy(node);
	Abort(Self());
}
