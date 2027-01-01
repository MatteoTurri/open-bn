// amx/bg.bnx: Small 1.8.4, sc -d1 -t0 -\ -C+ -P+ -;+ KIT=5
// The window behind all the pages: background, logo, title and stars, on the orders of include/background.inc

#define WITH_MSGBOX // its version of the library has one more file
#include <bn>
#pragma dynamic 3072
#include "image.inc"
#include "bgm.inc"
#include "info_bar.inc"
#include "shooting_star.inc"

const STAR_MAX = 25;

public backTexId;
public ringTexId;
public ringSmallTexId;
public particleTexId;
public wakuLTexId;
public wakuRTexId;
public whiteOutTexId;
public objBack;
public bLoadStaticTexture; // the pages wait for it
public bLoadTextureError; // not used
public objBackTitle; // the picture of a title
public objBackErrorMsg;
public bBackTitleErrorFlg;
public psnowLogoTexId;
public objPsnowLogo;
public Float:flPsnowLogoW;
public Float:flPsnowLogoH;
public objWhiteOut;
public objLogo; // of a title
public bLogoErrorFlg;
public iSelectButton; // of the page of a title
public iPageCategory; // PAGE_*
public iTitleIndex; // the title of the page
public bSeEnabled;
public iTopIndex; // the item of each ring
public iSoftwareIndex;
public iAccessoryIndex;
public iNowhotIndex;
public iCommingSoonIndex; // not read
public iGenreIndex;
public iInformationIndex;
new g_title;
new g_has_sub_title;
new Float:g_title_pos[3] = {0.0, 120.0, 100.0};
new g_stars[STAR_MAX];
new g_has_stars;
new Float:g_star_speed;
new g_star_slows;
new g_star_starts;
new g_star_forward;
new Float:g_star_max_speed = 15.0;
public iStarSpeedCount; // half degrees of a sine
new g_info_bar;
new g_shooting_star;
new g_shooting;

/* @line 90 */
init_state()
{
	iTopIndex = 0;
	iSoftwareIndex = 0;
	iAccessoryIndex = 0;
	iNowhotIndex = 0;
	iCommingSoonIndex = 0;
	iGenreIndex = 0;
	iInformationIndex = 0;
	g_has_stars = 0;

	g_star_forward = 1;
	g_star_speed = 5.0;
	g_shooting = 0;
}

// The info bar under the title of a page
/* @line 112 */
create_sub_title()
{
	printf("CreateInfoBarBG() START\n");

	if(IsValidObject(g_info_bar))
	{
		Destroy(g_info_bar);
		g_info_bar = 0;
	}

	g_info_bar = create_info_bar(Scene(0), wakuRTexId, wakuLTexId, 60.0, 60.0);
	SetPos(g_info_bar, 0.0, 210.0, -400.0, 0);
	SetOptionI(g_info_bar, TAG("ZSRT"), ZSORT_OVERLAY);
	set_info_bar_font_size(g_info_bar, 25);
	set_info_bar_width(g_info_bar, 150);
	hide_info_bar(g_info_bar);
	printf("CreateInfoBarBG() END\n");
}

/* @line 138 */
main()
{
	init_state();
	load_static_textures();
	create_objects();


	SetPos(Camera(0), 0.0, 0.0, 500.0, 0);
	LookAt(Camera(0), Scene(0), 0.0, 0.0, 0.0, 0, 0.0, 0.0, 0.0);


	new msg, a, b, c;
	new text[256];

	new held;
	new pressed;
	new released;
	new repeated;

	new unused[3];
	for(;;)
	{
		PadState(held, pressed, released, repeated); // not read
		// The messages with a text
		while(RecvMessageStr(msg, text, 256))
		{
			if(msg == TAG("FIBK")) {
				fade_in_back();
			} else if(msg == TAG("FOBK")) {
				fade_out_back();
			} else if(msg == TAG("LDBG")) {
				load_title_back(text);
			} else if(msg == TAG("RLBG")) {
				release_title_back();
			} else if(msg == TAG("FINT")) {
				fade_in_title_back();
			} else if(msg == TAG("FOTT")) {
				fade_out_title_back();
			} else if(msg == TAG("LDLG")) {
				load_title_logo(text);
			} else if(msg == TAG("FIWH")) {
				white_out();
			} else if(msg == TAG("FOWH")) {
				fade_out_white();
			} else if(msg == TAG("TIT1")) // the title of the page, in three messages
			{
				new title[256];
				new pos[3];
				wait_message_str(TAG("TIT2"), title, 256);

				wait_message(TAG("TIT3"), pos[0], pos[1], pos[2]);
				g_title_pos[0] = Float:pos[0];
				g_title_pos[1] = Float:pos[1];
				g_title_pos[2] = Float:pos[2];
				create_title(text, title);
			}
			else if(msg == TAG("FSBT")) // the text under it, in four
			{
				if(0 != strlen(text))
				{
					g_has_sub_title = 1;
					create_sub_title();

					wait_message(TAG("FSB1"), a, b, c);
					SetPos(g_info_bar, Float:a, Float:b, Float:c, 0);


					wait_message(TAG("FSB2"), a, b);
					set_info_bar_font_size(g_info_bar, a);
					set_info_bar_width(g_info_bar, b);


					wait_message(TAG("FSB3"), a, b);
					set_info_bar_scale(g_info_bar, Float:a, Float:b);


					set_info_bar_text(g_info_bar, text);

					open_info_bar(g_info_bar, 1500);
				} else {
					hide_info_bar(g_info_bar);
					g_has_sub_title = 0;
				}
			}
			else if(msg == TAG("FOSB")) {
				if(g_has_sub_title)
				{

					if(IsValidObject(g_info_bar)) {
						fade_out_info_bar(g_info_bar);
					}
				}
			}
		}
		while(RecvMessage(msg, a, b)) // the ones with numbers
		{
			if(msg == TAG("TIIN")) {
				iTitleIndex = a;
			} else if(msg == TAG("PAGE")) {
				iPageCategory = a;
			} else if(msg == TAG("SBTN")) {
				set_select_button(a);
			} else if(msg == TAG("DBGM")) {
				play_page_bgm();
			} else if(msg == TAG("LDSE")) {
				load_page_se();
			} else if(msg == TAG("PLSE")) {
				play_se(a, b);
			} else if(msg == TAG("FSFI")) {
				fade_in_first_logo();
			} else if(msg == TAG("FIPS")) {
				fade_in_logo(a);
			} else if(msg == TAG("FSFO")) {
				fade_out_first_logo();
			} else if(msg == TAG("FOPS")) {
				fade_out_logo(a);
			} else if(msg == TAG("HIWH")) {
				hide_white();
			} else if(msg == TAG("IND1")) { // the item of each ring
				iTopIndex = a;
			} else if(msg == TAG("IND2")) {
				iSoftwareIndex = a;
			} else if(msg == TAG("IND3")) {
				iNowhotIndex = a;
			} else if(msg == TAG("IND4")) {
				iGenreIndex = a;
			} else if(msg == TAG("IND5")) {
				iAccessoryIndex = a;
			} else if(msg == TAG("IND6")) {
				iInformationIndex = a;
			} else if(msg == TAG("FITL")) {
				fade_in_title(a);
			} else if(msg == TAG("FOTL")) {
				fade_out_title(a);
			} else if(msg == TAG("ZMIN")) {
				zoom_in();
			} else if(msg == TAG("ZMI2")) { // never sent
				zoom_in2();
			} else if(msg == TAG("ZMOT")) {
				zoom_out();
			} else if(msg == TAG("FIST")) {
				fade_in_stars();
			} else if(msg == TAG("FOST")) {
				fade_out_stars();
			} else if(msg == TAG("SPUP")) {
				start_stars();
			} else if(msg == TAG("SPDW")) {
				stop_stars();
			} else if(msg == TAG("CHDI")) {
				set_star_dir(a);
			} else if(msg == TAG("STMX")) {
				set_star_max_speed();
			} else if(msg == TAG("HIDS"))
			{


				delete_stars();
			}
			else if(msg == TAG("SHWS"))
			{
				if(!has_stars()) {
					create_stars(); }
				show_stars();
			}
			else if(msg == TAG("HISS")) { // no more shooting stars
				g_shooting = 0;
			} else if(msg == TAG("SHSS")) {
				g_shooting = 1; }
		}
		update();
		sleep;
	}
}

// At each frame
/* @line 320 */
update()
{
	if(g_has_stars) {
		update_stars();
	}
	// Now and then
	if(random(600) == 30 && g_shooting) {
		start_shooting_star(g_shooting_star);
	}
}

/* @line 336 */
update_stars()
{
	new Float:pos[3];

	// Three seconds, along a sine
	if(g_star_starts)
	{

		if(g_star_forward)
		{


			g_star_speed = g_star_max_speed * sin(0.5 * g_pi / 180.0 * iStarSpeedCount);
			if(iStarSpeedCount >= 180) {
				g_star_starts = 0;
			}
		}
		else {
			g_star_speed = -g_star_max_speed * sin(0.5 * g_pi / 180.0 * iStarSpeedCount);
			if(iStarSpeedCount >= 180)
				g_star_starts = 0;
		}
		iStarSpeedCount++;
	}

	// The same, down to 0
	if(g_star_slows)
	{
		if(g_star_forward)
		{

			g_star_speed = g_star_max_speed - sin(0.5 * g_pi / 180.0 * iStarSpeedCount) * g_star_max_speed;
			if(iStarSpeedCount >= 180)
			{
				g_star_speed = 0.0;
				g_star_slows = 0;
			}
		}
		else
		{

			g_star_speed = -g_star_max_speed + sin(0.5 * g_pi / 180.0 * iStarSpeedCount) * g_star_max_speed;
			if(iStarSpeedCount >= 180)
			{
				g_star_speed = 0.0;
				g_star_slows = 0;
			}
		}
		iStarSpeedCount++;
	}


	for(new i; i < STAR_MAX; i++)
	{
		GetPos(g_stars[i], pos[0], pos[1], pos[2], Scene(0));
		if(pos[2] > 450.0) { // too near
			SetPos(g_stars[i], random(200) - 100.0, random(200) - 100.0, 0.0, 0);
		}
		if(pos[2] < 0.0) { // too far
			SetPos(g_stars[i], random(200) - 100.0, random(200) - 100.0, 450.0, 0); }
		SetPos(g_stars[i], 0.0, 0.0, g_star_speed, g_stars[i]);
	}
}

/* @line 407 */
set_select_button(button)
{
	iSelectButton = button;
	new page = wndGetScene(WND_MAIN);
	SendMessage(page, TAG("SBFI"), 0, 0, 0, 0);
}

// The images that all the pages use
/* @line 420 */
load_static_textures()
{
	backTexId = load_kept_image("bg", 256, 256);
	ringTexId = load_kept_image("ring", 256, 256);
	ringSmallTexId = load_kept_image("ring_small", 256, 256);
	particleTexId = load_kept_image("particle", 256, 256);
	wakuLTexId = load_kept_image("waku", 256, 256);
	wakuRTexId = load_kept_image("waku_r", 256, 256);
	psnowLogoTexId = load_kept_image("psnow", 256, 256);
	flPsnowLogoW = 0.0 + imgTexOrgWidth();
	flPsnowLogoH = 0.0 + imgTexOrgHeight();
	whiteOutTexId = load_kept_image("white_out", 256, 256);
	bLoadStaticTexture = 1;
}

/* @line 443 */
create_objects()
{
	objBack = CreatePlane(Scene(0));
	SetTexture(objBack, backTexId, 0);
	SetPos(objBack, 0.0, 0.0, 0.0, 0);
	SetScale(objBack, 720.0, 580.0, 1.0);
	Hide(objBack);


	objBackTitle = CreatePlane(Scene(0));
	SetLocalScale(objBackTitle, 740.0, 348.0, 1.0);

	SetPos(objBackTitle, 0.0, 0.0, 0.0, 0);
	Hide(objBackTitle);

	// When the picture of a title does not load
	objBackErrorMsg = CreateLabel(Scene(0));
	Show(objBackErrorMsg);
	SetColor(objBackErrorMsg, 0.0, 0.0, 0.0, 0.8);
	SetOptionI(objBackErrorMsg, TAG("FONT"), FontID(0));
	SetOptionI(objBackErrorMsg, TAG("VALN"), ALIGN_CENTER);
	SetOptionI(objBackErrorMsg, TAG("HALN"), ALIGN_CENTER);
	SetOptionI(objBackErrorMsg, TAG("FSIZ"), 20);
	SetOptionS(objBackErrorMsg, TAG("UTF8"), "背景画像が読み込まれませんでした");
	SetPos(objBackErrorMsg, 0.0, 0.0, 10.0, 0);
	Hide(objBackErrorMsg);


	objPsnowLogo = CreatePlane(Scene(0));
	SetTexture(objPsnowLogo, psnowLogoTexId, 0);
	SetLocalScale(objPsnowLogo, flPsnowLogoW, flPsnowLogoH, 1.0);
	SetOptionI(objPsnowLogo, TAG("ZSRT"), ZSORT_OVERLAY);
	Hide(objPsnowLogo);


	objWhiteOut = CreatePlane(Scene(0));
	SetTexture(objWhiteOut, whiteOutTexId, 0);
	Hide(objWhiteOut);


	create_stars();


	create_sub_title();


	g_shooting_star = create_shooting_star(particleTexId);
}

/* @line 499 */
has_stars()
{
	for(new i; i < STAR_MAX; i++)
	{
		if(!IsValidObject(g_stars[i]))
			return 0;
	}
	return 1;
}

/* @line 516 */
create_stars()
{
	for(new i; i < STAR_MAX; i++)
	{
		if(IsValidObject(g_stars[i])) {
			Destroy(g_stars[i]); }
		g_stars[i] = CreatePlane(Scene(0));
		SetTexture(g_stars[i], imgGetResource(RES_DOT), 0);
		SetPos(g_stars[i], random(200) - 100.0, random(200) - 100.0, 0.0 + random(500), 0);
		SetLocalScale(g_stars[i], 2.0, 2.0, 2.0);
		SetOptionI(g_stars[i], TAG("ZSRT"), ZSORT_OVERLAY);
		SetColor(g_stars[i], 1.0, 1.0, 1.0, 0.0);
	}
	g_has_stars = 1;
}

/* @line 538 */
delete_stars()
{
	printf("DeleteStarBG\n");

	for(new i; i < STAR_MAX; i++)
	{
		if(IsValidObject(g_stars[i]))
		{
			Destroy(g_stars[i]);
			g_stars[i] = 0;
		}
	}
	g_has_stars = 0;
}

/* @line 561 */
release_title_back()
{
	if(IsValidObject(objBackTitle)) {
		Destroy(objBackTitle);
	}
}

// The page waits for "LDFI"
/* @line 575 */
load_title_back(url[])
{
	if(IsValidObject(objBackTitle)) {
		Destroy(objBackTitle);
	}
	new page = wndGetScene(WND_MAIN);
	if(load_image(objBackTitle, Scene(0), url))
	{

		SetPos(objBackTitle, 0.0, 0.0, 0.0, 0);
		Hide(objBackTitle);
		bBackTitleErrorFlg = 0;
		SendMessage(page, TAG("LDFI"), 0, 0, 0, 0);
		printf("LoadBgTitleTexture OK!\n");
		return;
	}


	SetLocalScale(objBackTitle, 740.0, 548.0, 1.0);
	bBackTitleErrorFlg = 1;
	SendMessage(page, TAG("LDFI"), 0, 0, 0, 0);
	printf("LoadBgTitleTexture NG!\n");
}

/* @line 606 */
fade_in_first_logo()
{
	SetColor(objPsnowLogo, 1.0, 1.0, 1.0, 0.0);
	Show(objPsnowLogo);
	AnimColor(objPsnowLogo, 1.0, 1.0, 1.0, 1.0, 1000.0, 0.0, ANIM_FUNC_LINEAR);



	SetPos(objPsnowLogo, 0.0, 0.0, 100.0, 0);
	AnimMoveLine(objPsnowLogo, -150.0, 0.0, 100.0, 2000.0, 0.0, ANIM_FUNC_EXPONENT);
}

/* @line 624 */
fade_out_first_logo()
{
	AnimMoveLine(objPsnowLogo, -500.0, 0.0, 0.0, 2000.0, 0.0, ANIM_FUNC_EXPONENT);
	AnimColor(objPsnowLogo, 1.0, 1.0, 1.0, 0.0, 1500.0, 0.0, ANIM_FUNC_LINEAR);
}

// place: 0 the corner, 1 the center
/* @line 636 */
fade_in_logo(place)
{
	switch(place)
	{
		case 0:
		{

			SetColor(objPsnowLogo, 1.0, 1.0, 1.0, 0.0);
			Show(objPsnowLogo);
			AnimColor(objPsnowLogo, 1.0, 1.0, 1.0, 1.0, 1000.0, 0.0, ANIM_FUNC_LINEAR);
			SetPos(objPsnowLogo, 500.0, -140.0, 0.0, 0);
			AnimMoveLine(objPsnowLogo, 230.0, -140.0, 0.0, 1000.0, 0.0, ANIM_FUNC_EXPONENT);
		}
		case 1:
		{


			SetColor(objPsnowLogo, 1.0, 1.0, 1.0, 0.0);
			Show(objPsnowLogo);
			AnimColor(objPsnowLogo, 1.0, 1.0, 1.0, 1.0, 1000.0, 0.0, ANIM_FUNC_LINEAR);
			SetPos(objPsnowLogo, 0.0, 0.0, 100.0, 0);
			AnimMoveLine(objPsnowLogo, -150.0, 0.0, 100.0, 2000.0, 0.0, ANIM_FUNC_EXPONENT);
		}
	}
}

/* @line 668 */
fade_out_logo(place)
{
	switch(place)
	{
		case 0:
		{

			SetPos(objPsnowLogo, 230.0, -140.0, 0.0, 0);
			AnimMoveLine(objPsnowLogo, 500.0, -140.0, 0.0, 1000.0, 0.0, ANIM_FUNC_EXPONENT);
			AnimColor(objPsnowLogo, 1.0, 1.0, 1.0, 0.0, 500.0, 0.0, ANIM_FUNC_LINEAR);
		}
		case 1:
		{


			AnimMoveLine(objPsnowLogo, -500.0, 0.0, 0.0, 2000.0, 0.0, ANIM_FUNC_EXPONENT);
			AnimColor(objPsnowLogo, 1.0, 1.0, 1.0, 0.0, 1500.0, 0.0, ANIM_FUNC_LINEAR);
		}
	}
}

// A white light comes near
/* @line 696 */
white_out()
{
	Show(objWhiteOut);
	SetLocalScale(objWhiteOut, 300.0, 300.0, 1.0);
	SetColor(objWhiteOut, 1.0, 1.0, 1.0, 0.0);
	SetPos(objWhiteOut, 0.0, 0.0, -600.0, 0);
	AnimMoveLine(objWhiteOut, 0.0, 0.0, 450.0, 2000.0, 0.0, ANIM_FUNC_LINEAR);
	AnimColor(objWhiteOut, 1.0, 1.0, 1.0, 1.0, 2000.0, 0.0, ANIM_FUNC_LINEAR);
}

/* @line 712 */
fade_out_white()
{
	AnimColor(objWhiteOut, 1.0, 1.0, 1.0, 0.0, 2000.0, 0.0, ANIM_FUNC_LINEAR);
}

/* @line 723 */
hide_white()
{
	Hide(objWhiteOut);
}

/* @line 734 */
fade_in_back()
{
	printf("FadeInBack\n");


	if(IsValidObject(objBackTitle)) {
		Hide(objBackTitle);
	}
	if(IsValidObject(objLogo)) {
		Hide(objLogo);
	}
	SetColor(objBack, 1.0, 1.0, 1.0, 0.0);
	Show(objBack);
	AnimColor(objBack, 1.0, 1.0, 1.0, 1.0, 1500.0, 0.0, ANIM_FUNC_LINEAR);
}

/* @line 756 */
fade_out_back()
{
	SetColor(objBack, 1.0, 1.0, 1.0, 1.0);
	Show(objBack);
	AnimColor(objBack, 1.0, 1.0, 1.0, 0.0, 1500.0, 0.0, ANIM_FUNC_LINEAR);
}

/* @line 769 */
fade_in_title_back()
{
	if(!IsValidObject(objBackTitle)) {
		return;
	}
	SetColor(objBackTitle, 1.0, 1.0, 1.0, 0.0);
	Show(objBackTitle);
	AnimColor(objBackTitle, 1.0, 1.0, 1.0, 1.0, 1500.0, 0.0, ANIM_FUNC_LINEAR);

	if(bBackTitleErrorFlg)
	{
		Show(objBackErrorMsg);
		SetColor(objBackErrorMsg, 0.0, 0.0, 0.0, 0.0);
		AnimColor(objBackErrorMsg, 0.0, 0.0, 0.0, 0.7, 1500.0, 0.0, ANIM_FUNC_LINEAR);
	}


	if(!bLogoErrorFlg) {
		AnimColor(objLogo, 1.0, 1.0, 1.0, 1.0, 1500.0, 0.0, ANIM_FUNC_LINEAR);
	} else {
		Hide(objLogo);
	}
}

/* @line 798 */
fade_out_title_back()
{
	if(!IsValidObject(objBackTitle)) {
		return;
	}
	SetColor(objBackTitle, 1.0, 1.0, 1.0, 1.0);
	Show(objBackTitle);
	AnimColor(objBackTitle, 1.0, 1.0, 1.0, 0.0, 1000.0, 0.0, ANIM_FUNC_LINEAR);

	if(bBackTitleErrorFlg)
	{
		Show(objBackErrorMsg);
		SetColor(objBackErrorMsg, 0.0, 0.0, 0.0, 0.7);
		AnimColor(objBackErrorMsg, 0.0, 0.0, 0.0, 0.0, 1500.0, 0.0, ANIM_FUNC_LINEAR);
	}


	if(!bLogoErrorFlg) {
		AnimColor(objLogo, 1.0, 1.0, 1.0, 0.0, 1000.0, 0.0, ANIM_FUNC_LINEAR);
	}
}

// The page waits for "LGFI"
/* @line 826 */
load_title_logo(url[])
{
	if(IsValidObject(objLogo)) {
		Destroy(objLogo);
	}
	new loaded = load_image(objLogo, Scene(0), url);
	if(!loaded) {
		bLogoErrorFlg = 1;
	} else {
		bLogoErrorFlg = 0;
	}
	new Float:pos[3] = {225.0, -140.0, 0.0};

	SetPos(objLogo, pos[0], pos[1], pos[2], 0);
	SetOptionI(objLogo, TAG("ZSRT"), ZSORT_OVERLAY);
	SetColor(objLogo, 1.0, 1.0, 1.0, 0.0);
	Show(objLogo);
	new page = wndGetScene(WND_MAIN);
	SendMessage(page, TAG("LGFI"), 0, 0, 0, 0);
}

// Unless it is playing already
/* @line 853 */
play_page_bgm()
{
	new bd[256];
	new hd[256];
	new sq[256];

	get_tag_attr("BGM", "bgm", "bd", bd, 256);
	get_tag_attr("BGM", "bgm", "hd", hd, 256);
	get_tag_attr("BGM", "bgm", "sq", sq, 256);

	xmlMakeFullPath(bd, 256);
	xmlMakeFullPath(hd, 256);
	xmlMakeFullPath(sq, 256);

	if(!CheckBGM(bd, hd, sq)) {
		play_bgm(bd, hd, sq);
	}
}

// The page waits for "SEFI"
/* @line 877 */
load_page_se()
{
	printf("LoadSe\n");
	new bd[256];
	new hd[256];
	get_tag_attr("BGM", "se", "bd", bd, 256);
	get_tag_attr("BGM", "se", "hd", hd, 256);
	xmlMakeFullPath(bd, 256);
	xmlMakeFullPath(hd, 256);
	if(load_se(bd, hd))
	{
		bSeEnabled = 1;
		printf("SE LOAD OK!\n");
	} else {
		printf("SE LOAD OK!\n"); // the same text for the error
		bSeEnabled = 0;
	}
	SendMessage(wndGetScene(WND_MAIN), TAG("SEFI"), 0, 0, 0, 0);
}

/* @line 903 */
play_se(se, volume)
{
	if(bSeEnabled) {
		soundSePlay(se, volume);
	}
}

// An image, or the text if it does not load; the page waits for "TIFN"
/* @line 916 */
create_title(url[], text[])
{
	if(IsValidObject(g_title)) {
		Destroy(g_title);
	}

	if(0 == strlen(url))
	{
		SendMessage(wndGetScene(WND_MAIN), TAG("TIFN"), 0, 0, 0, 0);
		return;
	}

	if(!load_image(g_title, Scene(0), url))
	{
		printf("LOAD TITLE ERROR %s\n", text);

		if(IsValidObject(g_title)) {
			Destroy(g_title);
		}
		g_title = CreateLabel(Scene(0));
		SetOptionI(g_title, TAG("FONT"), FontID(0));
		SetOptionS(g_title, TAG("UTF8"), text);
		SetOptionI(g_title, TAG("FSIZ"), 20);
		SetOptionI(g_title, TAG("VALN"), ALIGN_CENTER);
		SetOptionI(g_title, TAG("HALN"), ALIGN_CENTER);
	}

	SetColor(g_title, 1.0, 1.0, 0.0, 1.0);
	SetOptionI(g_title, TAG("ZSRT"), ZSORT_OVERLAY);
	Hide(g_title);

	SendMessage(wndGetScene(WND_MAIN), TAG("TIFN"), 0, 0, 0, 0);
}

// type: 0 it comes from the left, 1 it stays there
/* @line 956 */
fade_in_title(type)
{
	if(!IsValidObject(g_title)) {
		return;
	}
	switch(type)
	{
		case 0:
		{


			SetColor(g_title, 1.0, 1.0, 0.0, 0.0);
			Show(g_title);
			SetPos(g_title, -100.0, g_title_pos[1], g_title_pos[2], 0);
			AnimColor(g_title, 1.0, 1.0, 0.0, 1.0, 1000.0, 0.0, ANIM_FUNC_LINEAR);
			AnimMoveLine(g_title, g_title_pos[0], g_title_pos[1], g_title_pos[2], 1000.0, 0.0, ANIM_FUNC_EXPONENT);
		}
		case 1:
		{


			SetColor(g_title, 1.0, 1.0, 0.0, 0.0);
			Show(g_title);
			SetPos(g_title, g_title_pos[0], g_title_pos[1], g_title_pos[2], 0);
			AnimColor(g_title, 1.0, 1.0, 0.0, 1.0, 1000.0, 0.0, ANIM_FUNC_LINEAR);
		}
	}
}

/* @line 992 */
fade_out_title(type)
{
	if(!IsValidObject(g_title)) {
		return;
	}
	switch(type)
	{
		case 0:
		{

			SetColor(g_title, 1.0, 1.0, 0.0, 1.0);
			AnimColor(g_title, 1.0, 1.0, 0.0, 0.0, 1000.0, 0.0, ANIM_FUNC_LINEAR);
		}
	}
}

/* @line 1015 */
zoom_in()
{
	printf("ZoomIn\n");
	SetPos(objBack, 0.0, 0.0, 0.0, 0);
	AnimMoveLine(objBack, 0.0, 0.0, 200.0, 3000.0, 0.0, ANIM_FUNC_EXPONENT);
}

/* @line 1028 */
zoom_in2()
{
	printf("ZoomIn2\n");
	SetPos(objBack, 0.0, 0.0, 200.0, 0);
	AnimMoveLine(objBack, 0.0, 0.0, 400.0, 3000.0, 0.0, ANIM_FUNC_EXPONENT);
}

/* @line 1041 */
zoom_out()
{
	SetPos(objBack, 0.0, 0.0, 200.0, 0);
	AnimMoveLine(objBack, 0.0, 0.0, 0.0, 3000.0, 0.0, ANIM_FUNC_EXPONENT);
}

/* @line 1053 */
fade_in_stars()
{
	if(!g_has_stars) { return; }
	for(new i; i < STAR_MAX; i++) {
		AnimColor(g_stars[i], 1.0, 1.0, 1.0, 1.0, 1000.0, 0.0, ANIM_FUNC_LINEAR);
	}
}

/* @line 1066 */
fade_out_stars()
{
	if(!g_has_stars) { return; }
	for(new i; i < STAR_MAX; i++) {
		AnimColor(g_stars[i], 1.0, 1.0, 1.0, 0.0, 1000.0, 0.0, ANIM_FUNC_LINEAR);
	}
}

/* @line 1079 */
start_stars()
{
	iStarSpeedCount = 0;
	g_star_starts = 1;
}

/* @line 1091 */
stop_stars()
{
	iStarSpeedCount = 0;
	g_star_slows = 1;
}

/* @line 1103 */
set_star_dir(dir)
{
	if(dir == 1) {
		g_star_forward = 1;
	} else {
		g_star_forward = 0;
	}
}

/* @line 1117 */
set_star_max_speed()
{
	if(g_star_forward) {
		g_star_speed = g_star_max_speed;
	} else {
		g_star_speed = -g_star_max_speed;
	}
}

/* @line 1143 */
show_stars()
{
	for(new i; i < STAR_MAX; i++) {
		Show(g_stars[i]);
	}
}
