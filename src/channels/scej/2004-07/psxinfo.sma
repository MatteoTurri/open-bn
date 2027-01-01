// 2004-07/psxinfo.bnx: Small 2.1.0, sc -d1 -t0 -\ -C+ -P+ -;+ KIT=8
// Pages of text or images, one after the other; the text can have a color

#include <bn>

new g_view; // the element with the pages
new Float:g_fade_time; // in ms
new g_objects[2][2]; // two pages that take turns, with an image and a text
new g_back;
new g_shown; // which of the two

/* @line 21 */
main()
{
	g_view = domFirstChild(domRoot(), "view");
	new Float:bgcolor[4];
	read_color(g_view, "bgcolor", bgcolor);

	printf("%.1f %.1f %.1f\n", bgcolor, bgcolor[1], bgcolor[2]);

	// The background
	g_back = CreatePlane(Disp2D(0));
	SetColor(g_back, 0.0, 0.0, 0.0, 0.0);
	SetPos(g_back, 320.0, 240.0, 0.0, 0);
	SetScale(g_back, 640.0, 480.0, 0.0);
	AnimColor(g_back, bgcolor[0], bgcolor[1], bgcolor[2], bgcolor[3], 300.0, 0.0, ANIM_FUNC_LINEAR);

	// Both pages, still empty
	for(new i; i < 2; i++) {
		g_objects[i][0] = CreatePlane(Disp2D(0));
		SetColor(g_objects[i][0], 0.0, 0.0, 0.0, 0.0);
		SetPos(g_objects[i][0], 320.0, 240.0, 0.0, 0);

		g_objects[i][1] = CreateTextbox(Disp2D(0));
		SetColor(g_objects[i][1], 0.0, 0.0, 0.0, 0.0);
	}

	read_float(g_view, "delay", g_fade_time);
	g_fade_time = g_fade_time * 1000; // from seconds

	new page = domFirstChild(g_view, "page");

	SetSystemParam(SYS_PADHELP, PADHELP_CIRCLE | PADHELP_CROSS);

	wait_fade(g_back);
	show_page(page);

	for(;;) {
		sleep;
		new pressed;
		PadState(_, pressed, _, _, -1);
		if(pressed & PAD_START) { hisJump(0); } // this one again





		if(pressed & PAD_CIRCLE)
		{
			page = domNext(page, "page");
			if(!page) { quit(); }
			show_page(page);
		}
		else if(pressed & PAD_CROSS)
		{
			page = domPrev(page, "page"); // back
			if(!page) { quit(); }
			show_page(page);
		}
	}
}

/* @line 81 */
show_page(page)
{
	new image[64];


	hide_page();
	if(++g_shown > 1) { g_shown = 0; } // the other one

	if(domGetData(page, "img", image, 64))
	{
		show_image(image);
	}
	else {
		show_text(page);
	}
}

/* @line 98 */
show_image(path[])
{
	imgDecStart(path, 0, 0, -1, 100, 0);
	printf("%s\n", path);
	wait_image_decode();


	SetTexture(g_objects[g_shown][0], imgTexID(), 0, -1);
	SetScale(g_objects[g_shown][0], float(imgTexWidth()), float(imgTexHeight()), 0.0);
	AnimColor(g_objects[g_shown][0], 1.0, 1.0, 1.0, 1.0, g_fade_time, 0.0, ANIM_FUNC_LINEAR);
	wait_fade(g_objects[g_shown][0]);
}

/* @line 113 */
show_text(page)
{
	new font_size; read_int(page, "fontsize", font_size, 15);
	new x; read_int(page, "x", x, 0);
	new y; read_int(page, "y", y, 0);
	new w; read_int(page, "w", w, 590 - x);
	new pitch; read_int(page, "pitch", pitch, 0);
	new Float:color[4]; read_color(page, "color", color);
	new text[512]; domGetData(page, "", text, 512);

	SetPos(g_objects[g_shown][1], 25.0 + float(x), 66.0 + float(y + font_size), 0.0, 0);

	SetOptionI(g_objects[g_shown][1], TAG("LS64"), pitch * 64); // spacing
	SetOptionI(g_objects[g_shown][1], TAG("TW64"), w * 64); // width
	SetOptionI(g_objects[g_shown][1], TAG("FSIZ"), font_size);
	SetOptionS(g_objects[g_shown][1], TAG("UTF8"), text);


	new rect[5];
	while(0 == rect[0]) { // the text is not ready
		GetOptionP(g_objects[g_shown][1], TAG("RECT"), rect, 5);
		sleep;
	}

	AnimColor(g_objects[g_shown][1], color[0], color[1], color[2], color[3], g_fade_time, 0.0, ANIM_FUNC_LINEAR);

	wait_fade(g_objects[g_shown][1]);
}

// The one that is seen
/* @line 142 */
hide_page()
{
	AnimColor(g_objects[g_shown][0], 0.0, 0.0, 0.0, 0.0, g_fade_time, 0.0, ANIM_FUNC_LINEAR);
	AnimColor(g_objects[g_shown][1], 0.0, 0.0, 0.0, 0.0, g_fade_time, 0.0, ANIM_FUNC_LINEAR);
}

/* @line 147 */
quit()
{
	hide_page();
	wait_fade(g_objects[g_shown][0]);

	load_top_menu(); // out of the channel
	wait_forever();
}

/* @line 155 */
read_float(element, name[], &Float:value)
{
	new text[2];
	domGetData(element, name, text, 2);
	value = atof(text);
}

// other: when it is not there, or 0
/* @line 161 */
read_int(element, name[], &value, other)
{
	new text[2];
	domGetData(element, name, text, 2);
	value = atoi(text);
	if(!value) { value = other; }
}

/* @line 168 */
wait_fade(&object)
{
	while(ANIM_DONE != AnimGetState(object, ANIM_COLOR)) {
		sleep;
	}
}

// "0.55,0.55,0.55,1.0"
/* @line 173 */
read_color(element, name[], Float:color[]) {
	new value[8];
	domGetData(element, name, value, 8);
	new index;
	new start;
	new comma;
	new number[2]; // 7 characters at most

	for(;;)
	{
		comma = find_substring(value, ",", start);

		copy_substring(number, 0, value, start, comma > -1 ? comma - start : -1, 2); // up to the comma

		color[index++] = atof(number);

		if(comma == -1) { break; } // the last one

		start = comma + 1;

		while(value{start} == ' ') { start++; } // spaces

	}
}
