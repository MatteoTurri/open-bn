// amx/pagemgr.bnx: Small 1.8.4, sc -d1 -t0 -\ -C+ -P+ -;+ KIT=5
// A document of several pages (gaiyo.xml): each PAGE element is drawn by the script pages

#include <bn>
#include "capcom.inc"
#include "util.inc"
#include "pad.inc"
#include "tags.inc"
#include "page.inc"
#include "bg.inc"
#include "menu.inc"
#include "items.inc"

const PAGE_MAX = 16;
const PAGE_NONE = 99;

new g_root;
new g_textboxes[BOX_MAX];
new g_state;
new g_page;
new g_page_count;
new g_page_names[PAGE_MAX][16];
new g_page_ready[PAGE_MAX]; // not read
new g_pages[PAGE_MAX]; // objects of the scripts
new g_ready_count;
new g_asked = -1; // last page told to start

/* @line 73 */
init()
{
	SetSystemParam(SYS_PADHELP, 0); // no help while it loads

	load_bg();

	send_bg_command(TAG("CHNG"), 0);

	create_page();
	// Their scripts wait
	start_pages();

	show_pad_help();

	return;
}

/* @line 95 */
show_pad_help()
{
	new buttons;

	buttons = PADHELP_CROSS;
	if(1 < g_page_count) {
		if(0 < g_page) { buttons = buttons | PADHELP_L1; } // a page before
		if(g_page + 1 < g_page_count) { buttons = buttons | PADHELP_R1; } // and after
	}
	SetSystemParam(SYS_PADHELP, buttons);

	return;
}

/* @line 114 */
start_pages()
{
	new left;
	new found;

	g_page_count = 0;
	left = count_group_tags("PAGE", "decl"); // the PAGE elements of group "decl"
	while(left--) {
		g_pages[g_page_count] = 0;
		g_page_ready[g_page_count] = 0;
		found = get_group_tag_attr("PAGE", "decl", g_page_count, "name", g_page_names[g_page_count], 16);
		if(found == 1) { // NOTE: bug: after one without a name the next ones never start
			start_page(g_page_count);
			g_page_count++;
		}
	}

	return;
}

// The pages load one at a time
/* @line 139 */
ask_next_page()
{
	if(g_ready_count == g_page_count) { return; } // all of them

	if(g_asked < g_ready_count) {
		SendMessage(g_pages[g_ready_count], Self(), TAG("PAGE"), TAG("-GO-"), g_ready_count, 0); // to load
		g_asked++;
	}

	return;
}

/* @line 152 */
main()
{
	init();


	for(;;) {
		ask_next_page();
		update_bg_command();
		{

			new sender, kind, command, index;
			while(RecvMessage(sender, kind, command, index))
			{
				if(TAG("CAPB") == sender) { // the window behind, as read_bg_replies
					if(g_bg_state == BG_WAIT) {
						if(g_bg_command == kind && TAG("RECV") == command)
							g_bg_state = BG_DONE;
					}
				}
				else if(TAG("PAGE") == kind) { // the pages
					if(g_page_count > index) {
						if(TAG("DONE") == command) { // loaded
							g_page_ready[index] = 1;




							g_ready_count++;
						}
					}
				}
			}
		}

		switch(g_state) {
			case 0: // waits for the first page
			{
				if(0 == g_page_count) {
					g_state++;
				} else if(g_ready_count) {
					SendMessage(g_pages[0], Self(), TAG("PAGE"), TAG("PAGE"), 0, 0);
					g_state++;
				}
			}
			case 1: // waits for a button
			{
				new page = PAGE_NONE;
				switch(read_pad() & (PAD_RIGHT | PAD_LEFT | PAD_L1 | PAD_R1 | PAD_CROSS))
				{
					case PAD_CROSS:
					{
						sndSePlay(SE_CANCEL);
						g_state = 3;
					}
					case PAD_RIGHT, PAD_R1:
					{
						if(g_ready_count > g_page + 1) { page = g_page + 1; } // loaded already
					}
					case PAD_LEFT, PAD_L1:
					{
						if(0 < g_page) { page = g_page - 1; }
					}
				}
				if(PAGE_NONE != page) {
					for(new i; i < g_ready_count; i++) { // each one shows or hides itself
						SendMessage(g_pages[i], Self(), TAG("PAGE"), TAG("PAGE"), page, 0);
					}
					g_page = page;
					sndSePlay(SE_PAGE);
					show_pad_help();
				}
			}
			case 2: // never reached: state 1 goes to 3
			{

				g_state++;
			}
			case 3: // back
			{

				new url[64];
				get_tag_attr("LINK", "_back", "href", url, 64);
				xmlLoadStart(url, _, _, XMLLOAD_MAIN);
				wait_xml_load();
				Destroy(Self());
			}
		}

		sleep;
	}

	return;
}

// What does not change with the page
/* @line 253 */
create_page()
{
	new id[8];
	new i;
	new ready;
	new count;

	g_root = CreateNull(Disp2D(0));

	if(create_texts(g_root, 0.0) == -1) { load_error_page(); } // never reached
	fade_texts(1.0, 300.0);


	count = 0;
	for(i = 0; i < BOX_MAX; i++) {
		sprintf(id, "textbox_%d", i);
		g_textboxes[i] = create_textbox(g_root, id, 0.0);
		count++;
	}

	if(create_images(g_root, 0.0) == -1) { load_error_page(); }
	fade_images(1.0, 300.0);
	// Until the texts are laid out
	for(;;) {
		ready = 1;
		for(i = 0; i < count; i++) {
			if(0 < g_textboxes[i]) {
				new rect[5]; // the first cell: valid
				GetOptionP(g_textboxes[i], TAG("RECT"), rect, 5);
				if(0 == rect[0]) { ready = 0; }
			}
		}
		if(ready == 1) { break; }

		sleep;
	}

	for(i = 0; i < count; i++) {
		if(0 < g_textboxes[i]) {
			new Float:color[4];
			GetColor(g_textboxes[i], color[0], color[1], color[2], color[3]); // then they fade in
			AnimColor(g_textboxes[i], color[0], color[1], color[2], 1.0, 120.0, 0.0, ANIM_FUNC_LINEAR);
		}
	}

	return;
}

/* @line 302 */
start_page(index)
{
	new arg[64];

	g_pages[index] = CreateNull(Disp2D(0));
	sprintf(arg, "PageName=%s", g_page_names[index]);
	// SCRIPT element page
	AttachScript(g_pages[index], _, "page", arg);

	return;
}
