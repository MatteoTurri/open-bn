// 2003-04/front.bnx: Small 1.8.4, sc -d1 -t0 -\ -C+ -P+ -;+ KIT=4
// The frame of the channel: logo, frame of the texts and copyright, over a cover that fades

#include <bn>
#include "konami.inc"
#include "bg.inc"
#include "image.inc"

// Its texture is in imgTexID
/* @line 8 */
load_front_image(url[], flags)
{
	new i;


	for(i = 0; i < 10; i++) {
		imgDecStart(url, 0, 0, -1, 100, flags);
		if(wait_image_decode() == IMG_DONE) {
			return;
		}
		printf("dec err %s-------------------------\n", url);
	}
	open_error_page();
}

/* @line 25 */
create_logo(Float:zoffs)
{
	new url[64];
	new plane = CreatePlane(Disp2D(0));

	get_tag_attr("IMG", "logo", "src", url, 64);
	load_front_image(url, 0);

	SetTexture(plane, imgTexID(), 0);
	SetPos(plane, 40.0 + 0.5 * float(imgTexOrgWidth()) - 16.0, FRAME_Y + 0.5 * float(imgTexOrgHeight()), 0.0, 0);
	SetScale(plane, float(imgTexOrgWidth()), float(imgTexOrgHeight()), 1.0);
	SetColor(plane, 1.0, 1.0, 1.0, 0.0);
	SetOptionI(plane, TAG("ALPH"), BLEND_ALPHA);
	SetOptionI(plane, TAG("FDEG"), 0);
	SetOptionI(plane, TAG("ZSRT"), ZSORT_NONE);
	SetOptionF(plane, TAG("ZOFS"), zoffs);

	return plane;
}

/* @line 46 */
create_text_frame(Float:zoffs)
{
	new url[64];
	new plane = CreatePlane(Disp2D(0));


	get_tag_attr("IMG", "text_frame", "src", url, 64);
	load_front_image(url, 0);

	SetTexture(plane, imgTexID(), 0);
	SetPos(plane, FRAME_X + 0.5 * float(imgTexOrgWidth()), FRAME_Y + 0.5 * float(imgTexOrgHeight()), 0.0, 0);
#if KIT < 7
	SetScale(plane, float(imgTexOrgWidth()), float(imgTexOrgHeight()), 1.0);
#endif
#if KIT >= 7
	SetScale(plane, float(imgTexOrgWidth()), float(imgTexOrgHeight()), 0.0);
#endif

	SetColor(plane, 1.0, 1.0, 1.0, 0.0);
	SetOptionI(plane, TAG("ALPH"), BLEND_ALPHA);
	SetOptionI(plane, TAG("FDEG"), 0);
	SetOptionI(plane, TAG("ZSRT"), ZSORT_NONE);
	SetOptionF(plane, TAG("ZOFS"), zoffs);

	return plane;
}

/* @line 68 */
create_copyright(Float:zoffs)
{
	new url[64];
	new plane = CreatePlane(Disp2D(0));


	get_tag_attr("IMG", "c_konami", "src", url, 64);
	load_front_image(url, 0);

	SetTexture(plane, imgTexID(), 0);
	SetPos(plane, 500.0 + 120.0 * 0.5, 360.0 + 20.0 * 0.5, 0.0, 0);
	SetScale(plane, 120.0, 20.0, 1.0);
	SetColor(plane, 1.0, 1.0, 1.0, 0.0);
	SetOptionI(plane, TAG("ALPH"), BLEND_ALPHA);
	SetOptionI(plane, TAG("FDEG"), 0);
	SetOptionI(plane, TAG("ZSRT"), ZSORT_NONE);
	SetOptionF(plane, TAG("ZOFS"), zoffs);

	return plane;
}

/* @line 93 */
main()
{
	new Float:cover_time;
	new Float:fade_time;
	new Float:wait_time;
	new msg, a;
	new Float:b;

	// Who asks
	do {
		wait_message(TAG("LOAD"), a, b);
	} while(a != TAG("STRT"));



	new cover = CreatePlane(Disp2D(0)); // a black cover, that fades out
	SetPos(cover, 0.0 + 0.5 * SCREEN_WIDTH, 0.0 + 0.5 * SCREEN_HEIGHT, 0.0, 0);
	SetScale(cover, 640.0, 448.0, 1.0);
	SetColor(cover, 0.0, 0.0, 0.0, 1.0);
	SetOptionI(cover, TAG("ALPH"), BLEND_ALPHA);
	SetOptionI(cover, TAG("FDEG"), 0);
	SetOptionI(cover, TAG("ZSRT"), ZSORT_OVERLAY);



	cover_time = 1000.0;
	AnimColor(cover, 0.0, 0.0, 0.0, 0.0, cover_time, 0.0, ANIM_FUNC_LINEAR);
	wait_ms(floatround(cover_time, 1));

	Destroy(cover);



	new logo = create_logo(11.0); // the images, not shown yet

#if KIT < 7
	new frame = create_text_frame(11.0);
#endif
#if KIT >= 7
	new frame = create_text_frame(0.0); // the logo is over it
#endif

	new copyright = create_copyright(10.0);


	SendMessage(b, TAG("LOAD"), TAG("FIN"), 0, 0, 0);


	// The times; the one of the cover is not read
	do {
		wait_message(TAG("FDIN"), a, cover_time, b);
	} while(a != TAG("STRT"));

	do {
		wait_message(TAG("FDIN"), a, wait_time);
	} while(a != TAG("TAME"));

	do {
		wait_message(TAG("FDIN"), a, fade_time);
	} while(a != TAG("OPEN"));










	wait_ms(floatround(wait_time, 1));


	// They appear
	AnimColor(logo, 1.0, 1.0, 1.0, 1.0, fade_time, 0.0, ANIM_FUNC_LINEAR);

	AnimColor(frame, 1.0, 1.0, 1.0, 0.5, fade_time, 0.0, ANIM_FUNC_LINEAR);


	AnimColor(copyright, 1.0, 1.0, 1.0, 1.0, fade_time, 0.0, ANIM_FUNC_LINEAR);

	wait_ms(floatround(fade_time, 1));


	SendMessage(b, TAG("FDIN"), TAG("FIN"), 0, 0, 0);


	for(;;)
	{
		if(RecvMessage(msg, a, b)) {
			if(msg == TAG("FDOT") && a == TAG("STRT")) { // the channel closes
				break;
			}
#if KIT >= 7
			else if(msg == TAG("KILL")) { // the page is another one
				Destroy(logo);
				Destroy(frame);
				Destroy(copyright);
			}
#endif
		}

		sleep;
	}



	fade_time = 500.0;
	// They go away
	AnimColor(logo, 1.0, 1.0, 1.0, 0.0, fade_time, 0.0, ANIM_FUNC_LINEAR);

	AnimColor(frame, 1.0, 1.0, 1.0, 0.0, fade_time, 0.0, ANIM_FUNC_LINEAR);


	AnimColor(copyright, 1.0, 1.0, 1.0, 0.0, fade_time, 0.0, ANIM_FUNC_LINEAR);

	wait_ms(floatround(fade_time, 1));



	// The cover again
	cover = CreatePlane(Disp2D(0));
	SetPos(cover, 0.0 + 0.5 * SCREEN_WIDTH, 0.0 + 0.5 * SCREEN_HEIGHT, 0.0, 0);
	SetScale(cover, 640.0, 448.0, 1.0);
	SetColor(cover, 0.0, 0.0, 0.0, 0.0);
	SetOptionI(cover, TAG("ALPH"), BLEND_ALPHA);
	SetOptionI(cover, TAG("FDEG"), 0);
	SetOptionI(cover, TAG("ZSRT"), ZSORT_OVERLAY);

	AnimColor(cover, 0.0, 0.0, 0.0, 1.0, fade_time, 0.0, ANIM_FUNC_LINEAR);
	wait_ms(floatround(fade_time, 1));


	Destroy(logo);
	Destroy(frame);
	Destroy(copyright);


	new scene = wndGetScene(WND_BG); // the window behind is no longer needed
	if(scene)
	{
		SendMessage(scene, TAG("BG"), TAG("END"), 0, 0, 0);
	}



	SendMessage(b, TAG("FDOT"), TAG("FIN"), 0, 0, 0);

	return;
}
