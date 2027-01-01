// yumeria/campaign/campaign.bnx: Small 1.8.4, sc -d1 -t0 -\ -C+ -P+ -;+ KIT=6
// The campaign of Yumeria: a picture

#define WITH_WND_VAR
#include <bn>
#include "yumeria_page.inc"
#include "yumeria_sound.inc"
#include "yumeria_image.inc"
#include "yumeria_plane.inc"
#include "yumeria_background.inc"

/* @line 10 */
main()
{
	load_background("bg", "YUMERIA");
	load_bgm();
	load_se();


	new page = create_page();


	SetSystemParam(SYS_PADHELP, 0);

	new text[32];


	new parts[PART_MAX];

	// The picture, in parts
	if(get_tag_attr("IMG", "top", "src", text, 32) == 1) {
		load_image(text);

		for(new i; i < PART_MAX; i++)
		{
			parts[i] = create_plane(page, float(i * 160), 61.0, 0.0, 160.0, 328.0, 0.0, 1.0, 1.0, 1.0, 1.0);
			SetTexture(parts[i], cut_texture(i * 160, 0, 160, 328), 0);
			SetOptionI(parts[i], TAG("ALPH"), BLEND_ALPHA);
			SetOptionI(parts[i], TAG("ZOFS"), 0); // "ZOFS" takes a Float: this does nothing
			SetOptionI(parts[i], TAG("ZSRT"), ZSORT_NONE);
		}
	}


	fade_in();


	SetSystemParam(SYS_PADHELP, PADHELP_CROSS);



	for(;;) {
		new pressed;
		PadState(_, pressed);
		// Back
		if(pressed & PAD_CROSS) {
			play_se(_SE_CANCEL, 127);
			get_tag_attr("LINK", "back", "href", text, 32);
			break;
		}
		new msg, a, b, c, d;
		while(RecvMessage(msg, a, b, c, d) == 1) // throw away the messages
		{
		}
		sleep;
	}


	fade_out();


	Destroy(page);


	open_page(text, "from=1");
}
