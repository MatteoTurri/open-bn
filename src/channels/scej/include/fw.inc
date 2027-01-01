// What the first page of July 2003 is made of; golf.inc has versions of its own

#if defined _fw_included
	#endinput
#endif
#define _fw_included

#include "key.inc"

// The frame, with its script
stock create_focus(script[])
{
	new frame = CreatePlane3x3(Scene(0));
	SetTexture(frame, imgGetResource(RES_FOCUS), 0);
	SetOptionI(frame, TAG("ALPH"), BLEND_ADD);
	AttachScript(frame, _, script);
	return frame;
}

// One at a time, -1 for none
stock get_key()
{
	new pressed;
	PadState(_, pressed);

	if(pressed & PAD_UP) { return KEY_UP; }
	if(pressed & PAD_DOWN) { return KEY_DOWN; }
	if(pressed & PAD_LEFT) { return KEY_LEFT; }
	if(pressed & PAD_RIGHT) { return KEY_RIGHT; }
	if(pressed & PAD_TRIANGLE) { return KEY_TRIANGLE; }
	if(pressed & PAD_CROSS) { return KEY_CROSS; }
	if(pressed & PAD_SQUARE) { return KEY_SQUARE; }
	if(pressed & PAD_CIRCLE) { return KEY_CIRCLE; }
	if(pressed & PAD_L1) { return KEY_L1; }
	if(pressed & PAD_L2) { return KEY_L2; }
	if(pressed & PAD_R1) { return KEY_R1; }
	if(pressed & PAD_R2) { return KEY_R2; }
	if(pressed & PAD_START) { return KEY_START; }
	if(pressed & PAD_SELECT) { return KEY_SELECT; }
	return -1;
}

// 5 seconds at most
stock wait_image()
{
	new start = tickcount();
	while(tickcount() - start < 5000.0) {
		new status = imgDecSync();
		if(IMG_BUSY != status) { return status; }
		sleep;
	}
	printf("timeout imgDecSync in FwDecWait()\n");
	return IMG_FAILED;
}

// From an IMG element; 0: it has failed
stock load_texture(&texture, id[], &width, &height, tries)
{
	new status;
	new url[64];
	get_tag_attr("IMG", id, "src", url, 64);
	if(0 == strlen(url)) { return 0; }

	for(new i; i < tries; i++) {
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

// A number of the page, only from low to high
stock get_float_attr(tag[], id[], attr[], &Float:value, Float:low, Float:high)
{
	new text[8];
	if(get_tag_attr(tag, id, attr, text, 8)) {
		new Float:number = atof(text);
		if(low <= number && number <= high) {
			value = number;
			return 1;
		}
		printf("Invalid tag value for tag:%s, attr1:%s, attr2:%s = %s\n", tag, id, attr, text);
		return 0;
	}
	return 0;
}

// A text of the page, from a TEXT element
stock set_label(label, id[], Float:x, Float:y, Float:z, size, Float:r, Float:g, Float:b, Float:a, align)
{
	new text[64];
	if(!get_tag_attr("TEXT", id, "value", text, 64)) { return 0; }

	SetPos(label, x, y, z, 0);
	SetColor(label, r, g, b, a);
	SetOptionI(label, TAG("ALPH"), BLEND_ALPHA);
	SetOptionI(label, TAG("HALN"), align);
	SetOptionI(label, TAG("VALN"), 0); // as ALIGN_BASELINE
	SetOptionI(label, TAG("FSIZ"), size);
	SetOptionS(label, TAG("UTF8"), text);
	return 1;
}

new g_bg_name[] = "SCEJ:CommonBG";

// From a LINK element, unless it is there already
stock load_bg(id[])
{
	{
		new name[256];
		if(wndGetName(WND_BG, name, 256) && 0 == strcmp(name, g_bg_name)) {
			printf("bg already loaded\n");
			return;
		}
	}
	new url[256];
	get_tag_attr("LINK", id, "href", url, 256);
	xmlLoadStart(url, g_bg_name, _, XMLLOAD_BG);
	wait_xml_load();
}

// Waits until it knows this page
stock connect_bg(bg)
{
	new answer;
	printf("main: self = %x\n", Self());
	printf("main: send MYID\n");
	SendMessage(bg, TAG("MYID"), Self(), 0, 0, 0);
	for(;;) {
		wait_message(TAG("SCRN"), answer);
		if(answer == TAG("REDY")) { break; }
	}
}
