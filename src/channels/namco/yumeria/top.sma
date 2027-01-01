// yumeria/top.bnx: Small 1.8.4, sc -d1 -t0 -\ -C+ -P+ -;+ KIT=6
// The first page of Yumeria: a picture and an item that opens the campaign

#define WITH_WND_VAR
#include <bn>
#include "yumeria_page.inc"
#include "yumeria_sound.inc"
#include "yumeria_image.inc"
#include "yumeria_plane.inc"
#include "yumeria_background.inc"
#include "yumeria_focus.inc"

/* @line 14 */
main()
{
	load_background("bg", "YUMERIA");


	load_bgm();
	load_se();


	new page = create_page();


	SetSystemParam(SYS_PADHELP, 0);

	new text[32];
	new arg[32];

	new parts[PART_MAX];
	// The picture, in parts
	if(get_tag_attr("IMG", "top", "src", text, 32) == 1) {
		load_image(text);

		for(new i; i < PART_MAX; i++)
		{
			parts[i] = create_plane(page, float(i * 160), 61.0, 0.0, 160.0, 328.0, 0.0, 1.0, 1.0, 1.0, 1.0);
			SetTexture(parts[i], cut_texture(i * 160, 0, 160, 328), 0);
			SetOptionI(parts[i], TAG("ALPH"), BLEND_ALPHA);
			SetOptionF(parts[i], TAG("ZOFS"), 0.0);
			SetOptionI(parts[i], TAG("ZSRT"), ZSORT_NONE);
		}
	}



	new menu;
	if(get_tag_attr("IMG", "menu", "src", text, 32) == 1) { // the menu: there is only one item
		menu = create_plane(page, 318.0, 392.0, 0.0, 304.0, 64.0, 0.0, 1.0, 1.0, 1.0, 0.0);
		SetTexture(menu, load_texture(text), 0);
		SetOptionI(menu, TAG("ALPH"), BLEND_ALPHA);
		SetOptionF(menu, TAG("ZOFS"), 1.0);
		SetOptionI(menu, TAG("ZSRT"), ZSORT_NONE);
	}


	new from[32];
	// Back from the campaign: already there
	if(GetArg("from", from, 32) && atoi(from) == 1)
	{
		set_plane_pos(menu, 318.0, 292.0, 0.0);
		SetColor(menu, 1.0, 1.0, 1.0, 1.0);

		fade_in();
	}
	else {
		fade_in();

		move_plane(menu, 318.0, 292.0, 0.0, 600.0, 0.0, ANIM_FUNC_SLOWER);
		AnimColor(menu, 1.0, 1.0, 1.0, 1.0, 600.0, 0.0, ANIM_FUNC_LINEAR);
		wait_ms(600);
	}





	new Float:x, Float:y, Float:z, Float:w, Float:h, Float:depth;
	GetPos(menu, x, y, z, 0);
	GetScale(menu, w, h, depth);
	create_focus(page, "", x, y, z, w, h, depth, 1.0, 1.0, 1.0, 0.0);
	SetOptionI(get_focus(), TAG("ZSRT"), ZSORT_OVERLAY);
	SetOptionI(get_focus(), TAG("FDEG"), 1);
	Show(get_focus());



	SetSystemParam(SYS_PADHELP, PADHELP_CIRCLE | PADHELP_CROSS);

	new focus_on;
	new music = 1;
	new item; // always 0

	for(;;) {
		new msg, a, b, c, d;
		// The light comes and goes
		if(ANIM_RUN != AnimGetState(get_focus(), ANIM_COLOR)) {
			if(0 == focus_on) {
				AnimColor(get_focus(), 1.0, 1.0, 1.0, 0.3, 700.0, 0.0, ANIM_FUNC_LINEAR);
				focus_on = 1;
			} else {
				AnimColor(get_focus(), 1.0, 1.0, 1.0, 0.0, 700.0, 0.0, ANIM_FUNC_LINEAR);
				focus_on = 0;
			}
		}

		new pressed;
		PadState(_, pressed);
		// Back
		if(pressed & PAD_CROSS)
		{
			play_se(_SE_CANCEL, 127);


			get_tag_attr("LINK", "back", "href", text, 32);
			sprintf(arg, "op=0");


			music = 0;
			break;
		}
		else if(pressed & PAD_CIRCLE) // the light, and the item grows again
		{
			AnimModColor(get_focus(), 1.0, 1.0, 1.0, 0.8);
			SetColor(get_focus(), 1.0, 1.0, 1.0, 0.8);
			AnimColor(get_focus(), 1.0, 1.0, 1.0, 0.0, 800.0, 0.0, ANIM_FUNC_LINEAR);


			new Float:scale_x, Float:scale_y, Float:scale_z;
			GetScale(menu, scale_x, scale_y, scale_z);
			SetScale(menu, 0.9 * scale_x, 0.9 * scale_y, scale_z);
			AnimScale(menu, scale_x, scale_y, scale_z, 600.0, 0.0, ANIM_FUNC_LINEAR);


			play_se(_SE_DECIDE, 127);


			wait_ms(600);


			get_group_tag_attr("LINK", "menu", item, "href", text, 32);
			sprintf(arg, "");
			break;
		}
		while(RecvMessage(msg, a, b, c, d) == 1) // throw away the messages
		{
		}
		sleep;
	}


	fade_out();


	if(!music) { soundBgmStop(); }


	Destroy(page);


	open_page(text, arg);
}
