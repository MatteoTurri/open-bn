// ground/text_page1.bnx: Small 1.8.4, sc -d1 -t0 -\ -C+ -P+ -;+ KIT=5
// A page of text: the TEXTAREA element with the id of the argument

#include <bn>

const LINE_MAX = 10;

new g_id[32];
new g_top_line;
new g_lines[LINE_MAX];
new g_text; // the TEXTAREA
new g_can_up;
new g_can_down;
new g_up_arrow;
new g_down_arrow;

/* @line 18 */
main()
{
	new done;

	GetArg("id", g_id, 32);

	create_page();
	show_page();

	SetSystemParam(SYS_PADHELP, PADHELP_CROSS);
	done = 0;
	while(!done) {
		sleep;

		new msg, button;

		while(RecvMessage(msg, button)) {
			if(msg == TAG("PAD")) {
				if(button == TAG("LUP")) { // the keys come from the menu
					if(g_can_up) {
						g_top_line--;
						update_text();
					}
				} else if(button == TAG("LDWN")) {
					if(g_can_down) {
						g_top_line++;
						update_text();
					}
				} else if(button == TAG("LLFT")) { }
				else if(button == TAG("LRHT")) { }
				else if(button == TAG("RDWN")) {
					done = 1; // back to the menu
					break;
				}
			}
		}
	}
}

/* @line 57 */
show_page()
{
	new i;
	// The text appears slowly
	for(i = 0; i < LINE_MAX; i++) {
		AnimColor(g_lines[i], 0.0, 0.0, 0.0, 1.0, 800.0, 0.0, ANIM_FUNC_LINEAR);
	}
	// The arrows are faint at the ends
	if(g_can_up) {
		SetColor(g_up_arrow, 1.0, 1.0, 1.0, 1.0);
	} else {
		SetColor(g_up_arrow, 1.0, 0.8, 0.8, 0.5);
	}

	if(g_can_down) {
		SetColor(g_down_arrow, 1.0, 1.0, 1.0, 1.0);
	} else {
		SetColor(g_down_arrow, 1.0, 0.8, 0.8, 0.5);
	}
}

/* @line 78 */
create_page()
{
	new i;
	new url[64];
	new texture;
	// The arrows, above and below
	get_tag_attr("IMG", "arrow_button", "src", url, 64);
	load_texture(texture, url);

	g_up_arrow = CreatePlane(Self());
	SetColor(g_up_arrow, 1.0, 1.0, 1.0, 0.0);
	SetScale(g_up_arrow, 16.0, 16.0, 1.0);
	SetPos(g_up_arrow, 536.0, 120.0, 0.0, 0);
	SetTexture(g_up_arrow, texture, 0);
	SetRot(g_up_arrow, 0.0, 0.0, g_pi / 2.0, 0, 0);

	g_down_arrow = CreatePlane(Self());
	SetColor(g_down_arrow, 1.0, 1.0, 1.0, 0.0);
	SetScale(g_down_arrow, 16.0, 16.0, 1.0);
	SetPos(g_down_arrow, 536.0, 342.0, 0.0, 0);
	SetTexture(g_down_arrow, texture, 0);
	SetRot(g_down_arrow, 0.0, 0.0, -g_pi / 2.0, 0, 0);

	for(i = 0; i < LINE_MAX; i++) {
		g_lines[i] = CreateLabel(Self());
		SetOptionI(g_lines[i], TAG("HALN"), ALIGN_LEFT);
		SetOptionI(g_lines[i], TAG("VALN"), ALIGN_CENTER);
		SetOptionI(g_lines[i], TAG("FSIZ"), 14);
		SetColor(g_lines[i], 1.0, 1.0, 1.0, 0.0);
		SetPos(g_lines[i], 130.0, 120.0 + 22.0 * i, 0.0, 0);
	}
	// The lines are its children
	g_text = domFindTag(domRoot(), "TEXTAREA", g_id, 0);
	if(g_text) {
		update_text();
	}
}

/* @line 116 */
update_text()
{
	new i;
	new node;
	new text[128];

	node = domFirstChild(g_text, "");
	for(i = 0; node && i < g_top_line; i++) { // the lines above
		node = domNext(node);
	}
	// The ones that are seen
	for(i = 0; node && i < LINE_MAX; i++) {
		if(!domGetData(node, "", text, 128)) {
			SetOptionS(g_lines[i], TAG("UTF8"), "");
		} else {
			SetOptionS(g_lines[i], TAG("UTF8"), text);
		}
		node = domNext(node);
	}
	for(; i < LINE_MAX; i++) { // the last ones are empty
		SetOptionS(g_lines[i], TAG("UTF8"), "");
	}
	// There are other lines below
	if(node) {
		g_can_down = 1;
		AnimColor(g_down_arrow, 1.0, 1.0, 1.0, 1.0, 50.0, 0.0, ANIM_FUNC_LINEAR);
	} else {
		g_can_down = 0;
		AnimColor(g_down_arrow, 1.0, 0.8, 0.8, 0.5, 50.0, 0.0, ANIM_FUNC_LINEAR);
	}

	if(g_top_line > 0) {
		g_can_up = 1;
		AnimColor(g_up_arrow, 1.0, 1.0, 1.0, 1.0, 50.0, 0.0, ANIM_FUNC_LINEAR);
	} else {
		g_can_up = 0;
		AnimColor(g_up_arrow, 1.0, 0.8, 0.8, 0.5, 50.0, 0.0, ANIM_FUNC_LINEAR);
	}
}

// Tried up to three times, then the texture of the grid
/* @line 156 */
load_texture(&texture, url[])
{
	if(0 == strlen(url)) {
		return;
	}
	new path[64];
	sprintf(path, url); // NOTE: bug: url is the format: the copy ends at a %
	new tries;

	while(0 == texture)
	{
		if(tries == 3) {
			break;
		}

		imgDecStart(path, 0, 0, -1, 100, 0);


		new status = imgDecSync(); // one image at a time

		while(IMG_BUSY == status)
		{
			status = imgDecSync();
			sleep;
		}

		texture = imgTexID();
		tries++;
	}
	// Not found
	if(tries == 3) // NOTE: bug: the third try is lost even when it works
	{
		texture = 0; // redundant as written
		texture = imgGetResource(RES_GRID);
	}
	else {
		imgKeepTex(texture); // else the next image takes its place
	}
	return;
}
