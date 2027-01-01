// motogp/moto_top.bnx: Small 1.8.4, sc -d1 -t0 -\ -C+ -P+ -;+ KIT=6
// The first page of MotoGP: a picture with one button

#include <bn>
#include "motogp_sound.inc"
/* @files 1 */
#include "motogp.inc"

const PART_MAX = 4; // of a wide image

// Circle and cross
/* @line 19 */
show_pad_help()
{
	SetSystemParam(SYS_PADHELP, PADHELP_CIRCLE | PADHELP_CROSS);
}

/* @line 29 */
create_page(parent, planes[])
{
	new url[256];


	if(get_tag_attr("IMG", "page", "src", url, 256)) {
		imgDecStart(url, 0, 0, -1, 100, 1);
		wait_image_decode();

		for(new i; i < PART_MAX; i++) {
			imgTrimStart(i * 160 + 0, 0, 160, 328);
			planes[i] = CreatePlane(parent);

			if(wait_image_trim() == IMG_DONE) {
				SetColor(planes[i], 0.75, 0.75, 0.75, 1.0);
				SetTexture(planes[i], imgTexID(), 0);
				SetPos(planes[i], float(i * 160 + 80), 224.0, 0.0, 0);
				SetScale(planes[i], float(imgTexOrgWidth()), float(imgTexOrgHeight()), 1.0);
				SetOptionF(planes[i], TAG("ZOFS"), 0.0);
			}
		}
	}
}

/* @line 58 */
create_focus(parent, focus)
{
	new url[256];


	if(get_tag_attr("IMG", "focus", "src", url, 256)) {
		imgDecStart(url, 0, 0, -1, 100, 0);
		wait_image_decode();

		focus = CreatePlane(parent);
		SetColor(focus, 0.75, 0.75, 0.75, 1.0);
		SetTexture(focus, imgTexID(), 0);
		SetPos(focus, 532.0, 349.0, 0.0, 0);
		SetScale(focus, 270.0, 75.0, 1.0);
		SetOptionF(focus, TAG("ZOFS"), 1.0);
		SetOptionI(focus, TAG("ALPH"), BLEND_ADD);
	}

	return focus;
}

/* @line 84 */
blink_focus(focus)
{
	static dark;

	if(ANIM_RUN != AnimGetState(focus, ANIM_COLOR)) {
		if(0 == dark) {
			AnimColor(focus, 0.75, 0.75, 0.75, 0.0, 900.0, 0.0, ANIM_FUNC_LINEAR);
			dark = 1;
		} else {
			AnimColor(focus, 0.75, 0.75, 0.75, 1.0, 900.0, 0.0, ANIM_FUNC_LINEAR);
			dark = 0;
		}
	}
}

/* @line 104 */
main()
{
	new node;
	new page[PART_MAX];
	new focus;
	new link;


	load_sounds();
	hide_pad_help();


	node = CreateNull(Disp2D(0));
	SetPos(node, 0.0, 0.0, 0.0, 0);
	SetScale(node, 1.0, 1.0, 1.0);


	create_curtain();
	create_background(node);
	create_page(node, page);
	focus = create_focus(node, focus);
	open_curtain();
	show_pad_help();
	wait_ms(200);


	for(;;) {
		new held, pressed;
		PadState(held, pressed);


		if(pressed & PAD_CIRCLE) {
			play_se(SE_ITEM_DECIDE);
			hide_pad_help();
			link = 1; // the menu
			break;
		}


		if(pressed & PAD_CROSS)
		{
			play_se(SE_ITEM_CANCEL);
			stop_bgm();
			hide_pad_help();
			link = 0; // the first page of the channel
			break;
		}

		blink_focus(focus);
		clear_messages();
		sleep;
	}



	close_curtain();
	Destroy(node);
	open_link(link);
}
