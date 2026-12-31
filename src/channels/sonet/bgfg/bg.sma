// bgfg/bg.bnx: Small 1.8.4, sc -d0 -t0 -\ -C+ -P+ -;+ KIT=2
// The window behind the pages (bg.xml): a white picture and a swirl over it, one for each section

#include <bn>
#include "plane.inc"
#include "misc.inc"

new g_swirl; // of the first page
new g_next_swirl; // of the others
new g_back;
new g_kind = -1; // number of the swirl, -1 before the first one

main()
{
	new shown; // always 0
	create_back();
	for(;;) {
		new msg, a, b, c, d;
		while(RecvMessage(msg, a, b, c, d)) {
			// Another section
			if(msg == TAG("FDBG")) {
				printf("## bg.sma ## Recv FDBG!\n");
				printf("## bg.sma ## bg_kind = %d\n", a);
				new kind = a;
				if(g_kind != kind) {
					if(0 == kind) {
						if(g_kind < 0) { // the first time
							create_swirl(kind);
							fade_plane(g_swirl, 1.0, 1000.0);
						} else {
							fade_plane(g_next_swirl, 0.0, 500.0);
							TimerDie(g_next_swirl, 30); // the swirl of the other section
						}
					} else {
						create_next_swirl(kind);
						shown = 0;
					}
					printf("## bg.sma ## i = %d\n", kind);
					g_kind = kind;
				}
			}

			// The first page moves to another item
			if(msg == TAG("CHGC")) {
				new color_kind = a;
				new index = b;
				printf("## bg.sma ## Recv CHGC!\n");
				printf("## bg.sma ## bg_kind = %d\n", a);
				printf("## bg.sma ## index   = %d\n", b);
				if(0 == color_kind) { set_plane_color(g_swirl, "bg_color", index, 0.5, 1000.0); }
				g_kind = color_kind;
			}
		}

		// Appears when its image is loaded
		if(!shown && 0 != g_kind) { fade_plane(g_next_swirl, 1.0, 1000.0); }
		sleep;
	}
}

create_back()
{
	g_back = create_plane(Disp2D(0), "image", 640.0, 0, 0);
	SetPos(g_back, 320.0, 223.0, 0.0, 0);
	SetScale(g_back, 1.0, 0.9, 1.0);
	SetColor(g_back, 1.0, 1.0, 1.0, 1.0);
	fade_plane(g_back, 1.0, 1000.0);
}

create_swirl(kind)
{
	new id[4];
	sprintf(id, "bg%d", kind);
	printf("### bg_str = %s ###\n", id);
	g_swirl = create_plane(Disp2D(0), id, 640.0, 0, 0);
	SetPos(g_swirl, 320.0, 223.0, 0.0, 0);
	SetScale(g_swirl, 1.0, 0.93, 1.0);
	SetColor(g_swirl, 1.0, 1.0, 1.0, 0.0);
}

create_next_swirl(kind)
{
	new id[4];
	sprintf(id, "bg%d", kind);
	printf("### bg_str = %s ###\n", id);
	g_next_swirl = create_plane(Disp2D(0), id, 640.0, 0, 0);
	SetPos(g_next_swirl, 320.0, 223.0, 0.0, 0);
	SetScale(g_next_swirl, 1.0, 0.93, 1.0);
	SetColor(g_next_swirl, 1.0, 1.0, 1.0, 0.0);
}

// Nothing before its image is there
fade_plane(plane, Float:alpha, Float:duration)
{
	if(is_plane_ready(plane)) { AnimColor(plane, 1.0, 1.0, 1.0, 1.0 * alpha, duration, 0.0, ANIM_FUNC_LINEAR); }
}

set_plane_color(plane, group[], index, Float:alpha, Float:duration)
{
	new Float:r, Float:g, Float:b;
	new color[2] = "ffffff"; // when there is no element
	get_group_tag_attr("TEXT", group, index, "value", color, 2);
	unpack_color(parse_hex(color), r, g, b);
	AnimColor(plane, r, g, b, 1.0 * alpha, duration, 0.0, ANIM_FUNC_LINEAR);
}
