// amx/pages.bnx: Small 1.8.4, sc -d1 -t0 -\ -C+ -P+ -;+ KIT=5
// One page of pagemgr, whose name is the argument PageName

#include <bn>
#include "capcom.inc"
#include "util.inc"
#include "pad.inc"
#include "tags.inc"
#include "page.inc"

new g_root;
new g_name[8];
new g_started;
new g_index;
new g_manager; // the script that started this one

/* @line 60 */
main()
{
	new kind, sender, command, index;

	g_root = Disp2D(0);
	SetColor(g_root, 0.0, 0.0, 0.0, 0.0);
	SetOptionI(g_root, TAG("ZSRT"), ZSORT_OVERLAY);
	SetOptionI(g_root, TAG("ALPH"), BLEND_ADD);
	// From pagemgr
	if(0 == GetArg("PageName", g_name, 8)) { Abort(g_root); }

	while(0 == g_started) {
		while(RecvMessage(sender, kind, command, index))
		{
			if(TAG("PAGE") != kind) { continue; } // not for the pages
			if(TAG("-GO-") != command) { continue; }
			g_manager = sender;
			g_index = index;
			g_started = 1; // now it can load
		}
		sleep;
	}

	create_page();
	while(0 == page_texts_ready()) { sleep; } // laid out
	while(0 == page_textboxes_ready()) { sleep; }

	SendMessage(g_manager, Self(), TAG("PAGE"), TAG("DONE"), g_index, 0);


	for(;;) {
		new i;
		while(RecvMessage(sender, kind, command, index))
		{
			if(TAG("PAGE") == kind && TAG("PAGE") == command) {
				if(index == g_index) { // this page or another
					fade_page_images(1.0, 300.0);
					fade_page_texts(1.0, 300.0);
					for(i = 0; i < g_page_box_count; i++) {
						new Float:color[4];
						GetColor(g_page_boxes[i], color[0], color[1], color[2], color[3]);
						AnimColor(g_page_boxes[i], color[0], color[1], color[2], 1.0, 300.0, 0.0, ANIM_FUNC_LINEAR);
					}
				} else {
					fade_page_images(0.0, 300.0);
					fade_page_texts(0.0, 300.0);
					for(i = 0; i < g_page_box_count; i++) {
						new Float:color[4];
						GetColor(g_page_boxes[i], color[0], color[1], color[2], color[3]);
						AnimColor(g_page_boxes[i], color[0], color[1], color[2], 0.0, 300.0, 0.0, ANIM_FUNC_LINEAR);
					}
				}
			}
		}

		sleep;
	}

	return;
}

/* @line 127 */
create_page()
{
	create_page_texts(g_root, g_name, 0.0);
	create_page_textboxes(g_root, g_name, 0.0);
	create_page_images(g_root, g_name, 0.0);
}
