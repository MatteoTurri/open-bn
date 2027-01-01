// top_extra/jul/namco_ch_opening_jul.bnx: Small 2.1.0, sc -d1 -t0 -\ -C+ -P+ -;+ KIT=8
// The opening of July: the logo is drawn in the night sky

#include <bn>

new g_dir[] = "top_extra/jul";
public root; // object of the page

/* @line 13 */
public NamcoChDemo()
{
	new url[256];
	new node;
	new sky;
	new logos[2];
	new line;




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

	// A mesh of one square
	sky = CreateMesh(node);
	sprintf(url, "%s/Jul_Bgi.png", g_dir);
	do {
		imgDecStart(url, 0, 0, -1, 100, 0);
		sleep;
	} while(IMG_DONE != wait_image_decode());
	SetTexture(sky, imgTexID(), 0, -1);
	SetColor(sky, 1.0, 1.0, 1.0, 0.0);
	SetPos(sky, 320.0, 224.0, 0.0, 0);
	SetScale(sky, 640.0, 328.0, 1.0);
	SetOptionF(sky, TAG("ZOFS"), 20.0);
	SetOptionI(sky, TAG("ALPH"), BLEND_ADD);


	sprintf(url, "%s/Jul_Logo.png", g_dir);
	do {
		imgDecStart(url, 0, 0, -1, 100, 0);
		sleep;
	} while(IMG_DONE != wait_image_decode());
	for(new i; i < 2; i++) {
		logos[i] = CreatePlane(node); // the logo twice: the second one is a flash
		SetTexture(logos[i], imgTexID(), 0, -1);
		SetColor(logos[i], 1.0, 1.0, 1.0, 0.0);
		SetPos(logos[i], 320.0, 224.0, 0.0, 0);
		SetScale(logos[i], 260.0, 120.0, 1.0);
		SetOptionF(logos[i], TAG("ZOFS"), 21.0 + i);
		SetOptionI(logos[i], TAG("ALPH"), BLEND_ADD);
	}

	// Its outline as it is drawn: 30 images
	sprintf(url, "%s/Jul_Line.png", g_dir);
	do {
		imgDecStart(url, 0, 0, -1, 100, 1);
		sleep;
	} while(IMG_DONE != wait_image_decode());
	line = CreatePlane(node);
	SetColor(line, 1.0, 1.0, 1.0, 0.0);
	SetPos(line, 320.0, 224.0, 0.0, 0);
	SetScale(line, 260.0, 120.0, 1.0);
	SetOptionF(line, TAG("ZOFS"), 23.0);
	SetOptionI(line, TAG("ALPH"), BLEND_ADD);

	// The jingle
	SendMessage(root, TAG("SND"), TAG("JIN"), 0, 0, 0);




	AnimColor(sky, 1.0, 1.0, 1.0, 1.0, 300.0, 0.0, ANIM_FUNC_LINEAR);
	while(ANIM_DONE != AnimGetState(sky, ANIM_COLOR)) { sleep; }

	for(new i; i < 30; i++) {
		imgTrimStart(0, i * 120, 260, 120); // the next one
		wait_image_trim();
		SetTexture(line, imgTexID(), 0, -1);
		SetColor(line, 1.0, 1.0, 1.0, 1.0);
		wait_ms(100);
	}
	wait_ms(200);

	AnimColor(logos[0], 1.0, 1.0, 1.0, 1.0, 300.0, 0.0, ANIM_FUNC_LINEAR);
	AnimColor(logos[1], 1.0, 1.0, 1.0, 1.0, 300.0, 0.0, ANIM_FUNC_LINEAR);
	while(ANIM_DONE != AnimGetState(logos[1], ANIM_COLOR)) { sleep; }
	// The flash goes
	AnimColor(logos[1], 1.0, 1.0, 1.0, 0.0, 300.0, 0.0, ANIM_FUNC_LINEAR);
	while(ANIM_DONE != AnimGetState(logos[1], ANIM_COLOR)) { sleep; }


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

	AnimColor(line, 0.0, 0.0, 0.0, 0.0, 1000.0, 0.0, ANIM_FUNC_ANGULER);
	AnimMoveLine(line, end_x, end_y, 0.0, 1000.0, 0.0, ANIM_FUNC_ANGULER);
	AnimScale(line, 260.0 * 0.53, 120.0 * 0.53, 1.0, 1000.0, 0.0, ANIM_FUNC_ANGULER);

	AnimColor(logos[0], 0.0, 0.0, 0.0, 0.0, 1000.0, 0.0, ANIM_FUNC_ANGULER);
	AnimMoveLine(logos[0], end_x, end_y, 0.0, 1000.0, 0.0, ANIM_FUNC_ANGULER);
	AnimScale(logos[0], 260.0 * 0.53, 120.0 * 0.53, 1.0, 1000.0, 0.0, ANIM_FUNC_ANGULER);

	AnimColor(sky, 0.0, 0.0, 0.0, 0.0, 1000.0, 0.0, ANIM_FUNC_ANGULER);

	while(ANIM_DONE != AnimGetState(logos[0], ANIM_SCALE)) { sleep; }




	Destroy(node);
	Abort(Self());
}
