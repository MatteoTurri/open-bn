// top_extra/hina/namco_ch_opening_hina.bnx: Small 2.1.0, sc -d1 -t0 -\ -C+ -P+ -;+ KIT=8
// The opening of March: a picture, then the logo of the season

#include <bn>

new g_dir[] = "top_extra/hina";
public root; // object of the page

/* @line 13 */
public NamcoChDemo()
{
	new url[256];
	new node;
	new logo;
	new images[2];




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
	sprintf(url, "%s/Hina_Logo.png", g_dir);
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


	sprintf(url, "%s/Hina_Image.png", g_dir);
	do {
		imgDecStart(url, 0, 0, -1, 100, 1);
		sleep;
	} while(IMG_DONE != wait_image_decode());
	// The picture, and its light
	imgTrimStart(0, 0, 400, 300);
	wait_image_trim();
	images[0] = CreatePlane(node);
	SetTexture(images[0], imgTexID(), 0, -1);
	SetColor(images[0], 1.0, 1.0, 1.0, 0.0);
	SetPos(images[0], 320.0, 224.0, 0.0, 0);
	SetScale(images[0], 400.0, 300.0, 1.0);
	SetOptionF(images[0], TAG("ZOFS"), 10.0);
	SetOptionI(images[0], TAG("ALPH"), BLEND_ADD);

	imgTrimStart(0, 300, 400, 300);
	wait_image_trim();
	images[1] = CreatePlane(node);
	SetTexture(images[1], imgTexID(), 0, -1);
	SetColor(images[1], 1.0, 1.0, 1.0, 0.0);
	SetPos(images[1], 320.0, 224.0, 0.0, 0);
	SetScale(images[1], 400.0, 300.0, 1.0);
	SetOptionF(images[1], TAG("ZOFS"), 11.0);
	SetOptionI(images[1], TAG("ALPH"), BLEND_ADD);

	// The jingle
	SendMessage(root, TAG("SND"), TAG("JIN"), 0, 0, 0);





	AnimColor(images[0], 1.0, 1.0, 1.0, 1.0, 500.0, 0.0, ANIM_FUNC_LINEAR);
	AnimColor(images[1], 1.0, 1.0, 1.0, 0.2, 500.0, 0.0, ANIM_FUNC_LINEAR);
	while(ANIM_DONE != AnimGetState(images[0], ANIM_COLOR)) { sleep; }

	wait_ms(2000);

	AnimColor(images[0], 1.0, 1.0, 1.0, 0.0, 1500.0, 0.0, ANIM_FUNC_LINEAR);
	AnimColor(images[1], 1.0, 1.0, 1.0, 0.0, 1500.0, 0.0, ANIM_FUNC_LINEAR);
	AnimColor(logo, 1.0, 1.0, 1.0, 1.0, 1500.0, 0.0, ANIM_FUNC_LINEAR); // then the logo of the season
	AnimScale(logo, 260.0, 120.0, 1.0, 1500.0, 0.0, ANIM_FUNC_ANGULER);
	while(ANIM_DONE != AnimGetState(images[0], ANIM_COLOR)) { sleep; }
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
