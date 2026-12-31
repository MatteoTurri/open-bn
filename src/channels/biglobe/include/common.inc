// The functions that the scripts of the portal share

#if defined _common_included
	#endinput
#endif
#define _common_included

#include <bn>

// At the start of a page
/* @line 43 */
stock init_page(keep_history)
{
	SetSystemParam(SYS_ALERT_ILLEGAL_DISC, 1);


	if(!keep_history) {
		hisClear(); // no way back from here
	}
}

// Loads an image into plane; keep_aspect shrinks a side of the plane
/* @line 65 */
stock load_texture(plane, url[], keep_aspect, width, height, mode)
{
	if(0 == strlen(url)) {
		return;
	}

	new path[256];
	sprintf(path, url); // NOTE: bug: url is the format: the copy ends at a %











	new tries = 5;
	while(tries >= 0) { // redundant as written
		imgDecStart(path, width, height, mode, 100, 0);
		new status = wait_image_decode();
		if(status == IMG_DONE) {
			break; // decoded
		} else {
			tries--;
			if(tries <= 0) {
				return;
			}
		}
	}
	SetTexture(plane, imgTexID(), 0);
	if(keep_aspect) {
		new Float:aspect = 1.0 * imgTexOrgWidth() / imgTexOrgHeight(); // of the image
		new Float:scale[3];
		GetLocalScale(plane, scale[0], scale[1], scale[2]);
		if(aspect > 1.0) {
			SetLocalScale(plane, scale[0], scale[1] / aspect, scale[2]);
		} else {
			SetLocalScale(plane, scale[0] * aspect, scale[1], scale[2]);
		}
	}
}

// The help of the buttons: the TEXT elements help_r, help_d, help_u and help_l
/* @line 119 */
stock set_pad_help(help)
{
	new text[256];
	new flags = GetSystemParam(SYS_PADHELP); // L1 and R1 stay
	flags = flags & ~(PADHELP_CIRCLE | PADHELP_CROSS | PADHELP_TRIANGLE | PADHELP_SQUARE);

	if(help & PADHELP_CIRCLE) {
		get_tag_attr("TEXT", "help_r", "value", text, 256);
		SetSystemParamStr(SYS_STR_PADHELP_RR, text);
		flags = flags | PADHELP_CIRCLE;
	}
	if(help & PADHELP_CROSS) {
		get_tag_attr("TEXT", "help_d", "value", text, 256);
		SetSystemParamStr(SYS_STR_PADHELP_RD, text);
		flags = flags | PADHELP_CROSS;
	}

	if(help & PADHELP_TRIANGLE) {
		get_tag_attr("TEXT", "help_u", "value", text, 256);
		SetSystemParamStr(SYS_STR_PADHELP_RU, text);
		flags = flags | PADHELP_TRIANGLE;
	}
	if(help & PADHELP_SQUARE) {
		get_tag_attr("TEXT", "help_l", "value", text, 256);
		SetSystemParamStr(SYS_STR_PADHELP_RL, text);
		flags = flags | PADHELP_SQUARE;
	}
	SetSystemParam(SYS_PADHELP, flags);
}

// Goes to the page of a LINK element and ends this one
/* @line 155 */
stock open_link(id[], param[])
{
	new url[64];
	new arg[64];

	get_tag_attr("LINK", id, "href", url, 64);
	// Arguments of the page
	sprintf(arg, "from=%s&amp;param=%s", "biglobe", param);

	xmlLoadStart(url, _, arg, XMLLOAD_MAIN);
	wait_xml_load();
	// The new page is there
	wait_frames(30);
	Destroy(Self());
}

// Sleeps until the message arrives; the ones before it are lost
/* @line 218 */
stock read_until(wanted, &a=0, &b=0, &c=0, &d=0)
{
	new msg, msg_a, msg_b, msg_c, msg_d;

	for(;;) {
		while(RecvMessage(msg, msg_a, msg_b, msg_c, msg_d)) {
			if(msg == wanted) { // this one
				a = msg_a;
				b = msg_b;
				c = msg_c;
				d = msg_d;
				return;
			}
		}
		sleep;
	}
}

/* @line 240 */
stock wait_frames(frames)
{
	for(new i; i < frames; i++) { sleep; }
}

// The TEXT element of the menu goes to the script winhelp
/* @line 252 */
stock show_help(help, index)
{
	new text[256];

	get_group_tag_attr("TEXT", "menu", index, "value", text, 256);
	SendMessageStr(help, TAG("MSGC"), text);
}

// The two sticks as the direction buttons, which repeat when held
/* @line 267 */
stock read_sticks(&buttons)
{
	static frames[8]; // how long each direction is held
	new value;
	buttons = 0;

	// Left stick, up and down
	PadAnalog(value);
	if(value <= -50) {
		if(0 == frames[0]) { // just pushed
			buttons = buttons | PAD_UP;
		}
		frames[0]++;
		if(frames[0] >= 16) { // then every 4 frames
			frames[0] -= 4;
			buttons = buttons | PAD_UP;
		}
	} else {
		frames[0] = 0;
	}
	if(value >= 50) {
		if(0 == frames[1]) {
			buttons = buttons | PAD_DOWN;
		}
		frames[1]++;
		if(frames[1] >= 16) {
			frames[1] -= 4;
			buttons = buttons | PAD_DOWN;
		}
	} else {
		frames[1] = 0;
	}
	// Left and right
	PadAnalog(_, value);
	if(value <= -50) {
		if(0 == frames[2]) {
			buttons = buttons | PAD_LEFT;
		}
		frames[2]++;
		if(frames[2] >= 16) {
			frames[2] -= 4;
			buttons = buttons | PAD_LEFT;
		}
	} else {
		frames[2] = 0;
	}
	if(value >= 50) {
		if(0 == frames[3]) {
			buttons = buttons | PAD_RIGHT;
		}
		frames[3]++;
		if(frames[3] >= 16) {
			frames[3] -= 4;
			buttons = buttons | PAD_RIGHT;
		}
	} else {
		frames[3] = 0;
	}
	// Right stick
	PadAnalog(_, _, value);
	if(value <= -50) {
		if(0 == frames[4]) {
			buttons = buttons | PAD_UP;
		}
		frames[4]++;
		if(frames[4] >= 16) {
			frames[4] -= 4;
			buttons = buttons | PAD_UP;
		}
	} else {
		frames[4] = 0;
	}
	if(value >= 50) {
		if(0 == frames[5]) {
			buttons = buttons | PAD_DOWN;
		}
		frames[5]++;
		if(frames[5] >= 16) {
			frames[5] -= 4;
			buttons = buttons | PAD_DOWN;
		}
	} else {
		frames[5] = 0;
	}
	// Left and right
	PadAnalog(_, _, _, value);
	if(value <= -50) {
		if(0 == frames[6]) {
			buttons = buttons | PAD_LEFT;
		}
		frames[6]++;
		if(frames[6] >= 16) {
			frames[6] -= 4;
			buttons = buttons | PAD_LEFT;
		}
	} else {
		frames[6] = 0;
	}
	if(value >= 50) {
		if(0 == frames[7]) {
			buttons = buttons | PAD_RIGHT;
		}
		frames[7]++;
		if(frames[7] >= 16) {
			frames[7] -= 4;
			buttons = buttons | PAD_RIGHT;
		}
	} else {
		frames[7] = 0;
	}
}
