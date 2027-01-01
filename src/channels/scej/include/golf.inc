// What the pages of the golf games share

#if defined _golf_included
	#endinput
#endif
#define _golf_included

#include "key.inc"

// One at a time, -1 for none
/* @line 36 */
stock get_key()
{
	new pressed;
	PadState(_, pressed);

	if(pressed & PAD_UP)
		return KEY_UP;
	if(pressed & PAD_DOWN)
		return KEY_DOWN;
	if(pressed & PAD_LEFT)
		return KEY_LEFT;
	if(pressed & PAD_RIGHT)
		return KEY_RIGHT;
	if(pressed & PAD_TRIANGLE)
		return KEY_TRIANGLE;
	if(pressed & PAD_CROSS)
		return KEY_CROSS;
	if(pressed & PAD_SQUARE)
		return KEY_SQUARE;
	if(pressed & PAD_CIRCLE)
		return KEY_CIRCLE;
	if(pressed & PAD_L1)
		return KEY_L1;
	if(pressed & PAD_L2)
		return KEY_L2;
	if(pressed & PAD_R1)
		return KEY_R1;
	if(pressed & PAD_R2)
		return KEY_R2;
	if(pressed & PAD_START)
		return KEY_START;
	if(pressed & PAD_SELECT)
		return KEY_SELECT;

	return -1;
}

// 5 seconds at most
/* @line 112 */
stock wait_image()
{
	new start = tickcount();
	while(tickcount() - start < 5000.0) {
		new status = imgDecSync();
		if(IMG_BUSY != status) { return status; }
		sleep;
	}
	printf("\n***** timeout imgDecSync in scejDecWait\n");
	return IMG_FAILED;
}

// From an IMG element; 0: it has failed
/* @line 124 */
stock load_texture(&texture, id[], &width, &height, tries)
{
	new status;
	new url[64];

	get_tag_attr("IMG", id, "src", url, 64);


	if(0 == strlen(url)) { return 0; }

	for(new i; i < tries; i++)
	{
		imgDecStart(url, 0, 0, -1, 100, 0);



		status = wait_image();


		if(status == IMG_DONE) {
			texture = imgTexID();
			if(0 != texture) {
				width = imgTexOrgWidth();
				height = imgTexOrgHeight();
				return 1;
			}
		}
	}

	return 0;
}

// It gets where to go back
/* @line 301 */
stock open_error_page()
{
	new back[64];
	new link_num[1];
	new arg[75];
	new url[64];

	// Without the images of the background
	SendMessage(wndGetScene(WND_BG), TAG("SCRN"), TAG("HIDE"), 0, 0, 0);

	get_tag_attr("LINK", "back", "href", back, 64);
	get_tag_attr("LINK", "back", "LnkNum", link_num, 1);
	sprintf(arg, "back=%s;LnkNum=%s", back, link_num); // where it goes back
	get_tag_attr("LINK", "fatal_err", "href", url, 64);

	xmlLoadStart(url, _, arg, XMLLOAD_MAIN);
	wait_xml_load();
	Destroy(Self());
}

/* @line 324 */
stock tag_to_string(text[], tag)
{
	new chars[2] = "____";

	for(new i; i < 4; i++) {
		chars{i} = tag & 255; // the first character is the low byte
		tag = tag >> 8;
	}
	copy_string(text, chars, 4);
}

// Waits until it knows this page
/* @line 353 */
stock connect_bg(bg)
{
	new answer;

	SendMessage(bg, TAG("MYID"), Self(), 0, 0, 0);

	for(;;) {
		wait_message(TAG("SCRN"), answer);
		if(answer == TAG("REDY")) { break; }

	}
}
