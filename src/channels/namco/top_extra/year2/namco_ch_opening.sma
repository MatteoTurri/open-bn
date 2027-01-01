// top_extra/year2/namco_ch_opening.bnx: Small 2.1.0, sc -d1 -t0 -\ -C+ -P+ -;+ KIT=8
// The opening of the new year, the second one: the sun turns, and a message rises

#include <bn>

const TRY_MAX = 10;

public wing_l; // not used, as the next
public wing_r;
new g_dir[] = "top_extra/year2";

// Ten attempts, then a message
/* @line 13 */
load_image(url[], flags)
{
	for(new i; i < TRY_MAX; i++) {
		if(0 == flags) { // redundant as written
			imgDecStart(url, 0, 0, -1, 100, 0);
		} else {
			imgDecStart(url, 0, 0, -1, 100, flags);
		}
		if(wait_image_decode() == IMG_DONE) {
			return 1;
		}
		sleep;
	}
	run_msgbox(MSGBOX_ERROR, "イメージの読込みに失敗しました。", "", "", 0);

	return 0;
}

public root; // object of the page

/* @line 34 */
public sun_rot()
{
	const Float:TURN_TIME = 5000.0; // a third of a turn

	for(;;) {
		AnimRotate(Self(), 0.0, 0.0, -120.0 * g_pi / 180.0, TURN_TIME, 0.0, ANIM_FUNC_LINEAR, 0);
		while(ANIM_DONE != AnimGetState(Self(), ANIM_ROTATE)) { sleep; }
		AnimRotate(Self(), 0.0, 0.0, -240.0 * g_pi / 180.0, TURN_TIME, 0.0, ANIM_FUNC_LINEAR, 0);
		while(ANIM_DONE != AnimGetState(Self(), ANIM_ROTATE)) { sleep; }
		AnimRotate(Self(), 0.0, 0.0, -360.0 * g_pi / 180.0, TURN_TIME, 0.0, ANIM_FUNC_LINEAR, 0);
		while(ANIM_DONE != AnimGetState(Self(), ANIM_ROTATE)) { sleep; }

		sleep;
	}
}

/* @line 55 */
public NamcoChDemo()
{
	new url[256];
	new node;
	new mask;
	new sun;
	new rays[4];
	new sky;
	new message;
	new flash;
	new black;




	sprintf(url, "%s/NamcoChLogo.png", g_dir);
	if(load_image(url, 0) == 1) {
		SetTexture(Self(), imgTexID(), 0, -1); // this object is the logo of the channel
		SetColor(Self(), 1.0, 1.0, 1.0, 0.0);
		SetPos(Self(), 246.0, 367.0, 0.0, 0);
		SetScale(Self(), 260.0 * 0.345, 120.0 * 0.345, 1.0);
		SetOptionF(Self(), TAG("ZOFS"), 1000.0);
		SetOptionI(Self(), TAG("ALPH"), BLEND_ADD);
	}

	node = CreateNull(root);


	black = CreatePlane(node);
	SetPos(black, 320.0, 224.0, 0.0, 0);
	SetScale(black, 640.0, 448.0, 1.0);
	SetColor(black, 0.0, 0.0, 0.0, 1.0);
	SetOptionF(black, TAG("ZOFS"), 302.0);


	sprintf(url, "%s/open_bg.png", g_dir);
	if(load_image(url, 0) == 1) {
		sky = CreatePlane(node);
		SetTexture(sky, imgTexID(), 0, -1);
		SetPos(sky, 320.0, 224.0, 0.0, 0);
		SetLocalScale(sky, float(imgTexWidth()), float(imgTexHeight()), 1.0);
		SetColor(sky, 1.0, 1.0, 1.0, 1.0);
		SetOptionF(sky, TAG("ZOFS"), 300.3);
	}


	sun = CreateNull(node);
	SetPos(sun, 320.0, 390.0, 0.0, 0); // half of it under the horizon
	sprintf(url, "%s/open_sun.png", g_dir);
	if(load_image(url, 0) == 1) {
		for(new i; i < 4; i++) {
			rays[i] = CreatePlane(sun); // the same quarter four times
			SetTexture(rays[i], imgTexID(), 0, -1);
			SetLocalScale(rays[i], float(imgTexWidth()), float(imgTexHeight()), 1.0);
			SetColor(rays[i], 1.0, 1.0, 1.0, 0.2);
			SetOptionF(rays[i], TAG("ZOFS"), 300.1);
		}
		SetPos(rays[0], -float(imgTexWidth() / 2), float(imgTexHeight() / 2), 0.0, 0);
		SetPos(rays[1], float(imgTexWidth() / 2), float(imgTexHeight() / 2), 0.0, 0);
		SetPos(rays[2], -float(imgTexWidth() / 2), -float(imgTexHeight() / 2), 0.0, 0);
		SetPos(rays[3], float(imgTexWidth() / 2), -float(imgTexHeight() / 2), 0.0, 0);
		SetRot(rays[0], 0.0, 0.0, g_pi / 2.0, 0, 0);
		SetRot(rays[1], 0.0, 0.0, g_pi, 0, 0);
		SetRot(rays[3], 0.0, 0.0, -g_pi / 2.0, 0, 0);
	}
	AttachScript(sun, "sun_rot", "", "");

	// The ground, over the sun
	sprintf(url, "%s/open_mask.png", g_dir);
	if(load_image(url, 0) == 1) {
		mask = CreatePlane(node);
		SetTexture(mask, imgTexID(), 0, -1);
		SetPos(mask, 320.0, 224.0, 0.0, 0);
		SetLocalScale(mask, float(imgTexWidth()), float(imgTexHeight()), 1.0);
		SetColor(mask, 1.0, 1.0, 1.0, 1.0);
		SetOptionF(mask, TAG("ZOFS"), 301.0);
	}

	// The message rises from below
	sprintf(url, "%s/open_msg.png", g_dir);
	if(load_image(url, 0) == 1) {
		message = CreatePlane(node);
		SetTexture(message, imgTexID(), 0, -1);
		SetPos(message, 340.0, 530.0, 0.0, 0);
		SetLocalScale(message, float(imgTexWidth()), float(imgTexHeight()), 1.0);
		SetColor(message, 1.0, 1.0, 1.0, 1.0);
		SetOptionF(message, TAG("ZOFS"), 300.2);
	}
	// Its glow
	sprintf(url, "%s/open_over.png", g_dir);
	if(load_image(url, 0) == 1) {
		flash = CreatePlane(node);
		SetTexture(flash, imgTexID(), 0, -1);
		SetPos(flash, 340.0, 220.0, 0.0, 0);
		SetLocalScale(flash, float(imgTexWidth()), float(imgTexHeight()), 1.0);
		SetColor(flash, 1.0, 1.0, 1.0, 0.0);
		SetOptionF(flash, TAG("ZOFS"), 300.3);
		SetOptionI(flash, TAG("ALPH"), BLEND_ADD);
	}

	// The jingle
	SendMessage(root, TAG("SND"), TAG("JIN"), 0, 0, 0);

	AnimColor(black, 0.0, 0.0, 0.0, 0.0, 500.0, 0.0, ANIM_FUNC_LINEAR);
	while(ANIM_DONE != AnimGetState(black, ANIM_COLOR)) { sleep; }





	for(new i; i < 4; i++) {
		AnimColor(rays[i], 1.0, 1.0, 1.0, 1.0, 800.0, 0.0, ANIM_FUNC_LINEAR); // the sun gets brighter
	}
	while(ANIM_DONE != AnimGetState(rays[0], ANIM_COLOR)) { sleep; }
	AnimMoveLine(message, 340.0, 220.0, 0.0, 1800.0, 0.0, ANIM_FUNC_LINEAR);
	while(ANIM_DONE != AnimGetState(message, ANIM_MOVE)) { sleep; }

	wait_ms(300);
	SendMessage(Scene(0), TAG("OPEN"), 0, 0, 0, 0); // the page can load the rest

	AnimColor(flash, 1.0, 1.0, 1.0, 1.0, 300.0, 0.0, ANIM_FUNC_ANGULER);
	while(ANIM_DONE != AnimGetState(flash, ANIM_COLOR)) { sleep; }
	AnimColor(flash, 1.0, 1.0, 1.0, 0.0, 300.0, 0.0, ANIM_FUNC_ANGULER);
	AnimScale(flash, 1.5, 1.0, 1.0, 300.0, 0.0, ANIM_FUNC_ANGULER);
	wait_ms(1300);

	AnimColor(black, 0.0, 0.0, 0.0, 1.0, 500.0, 0.0, ANIM_FUNC_LINEAR);
	AnimColor(Self(), 1.0, 1.0, 1.0, 1.0, 500.0, 0.0, ANIM_FUNC_LINEAR);
	while(ANIM_DONE != AnimGetState(black, ANIM_COLOR)) { sleep; }


	new Float:end_x = get_tag_attr("IMG", "namco_ch", "posX", url, 256) ? atof(url) : 0.0; // to its place in the page
	new Float:end_y = get_tag_attr("IMG", "namco_ch", "posY", url, 256) ? atof(url) : 0.0;

	AnimMoveLine(Self(), end_x, end_y, 0.0, 1000.0, 0.0, ANIM_FUNC_ANGULER);
	AnimScale(Self(), 260.0 * 0.53, 120.0 * 0.53, 1.0, 1000.0, 0.0, ANIM_FUNC_ANGULER);
	while(ANIM_DONE != AnimGetState(Self(), ANIM_SCALE)) { sleep; }




	Destroy(node);
	Abort(Self());
}
