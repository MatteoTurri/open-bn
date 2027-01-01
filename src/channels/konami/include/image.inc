// Loading images, each tried again up to 10 times

#if defined _image_included
	#endinput
#endif
#define _image_included

#if KIT >= 7
#include "tm2.inc"
#endif
/* @line 13 */
stock open_error_page()
{
	new url[64];



	get_tag_attr("LINK", "error", "href", url, 64);





	xmlLoadStart(url, _, "LnkNum=2;LnkData=10;LnkData2=30", XMLLOAD_MAIN);
	wait_xml_load();
}

// Only decodes it, for keep_image_part; 0, or -1 after the error page
/* @line 88 */
stock decode_image(url[], &width, &height)
{
	new status;
	imgDecStart(url, 0, 0, -1, 100, 1);
	status = wait_image_decode();
	// A retry when it fails
	for(new i; i < 10; i++)
	{
		if(status == IMG_DONE) { break; }
		printf("********** img load retry(%d)\n", i + 1);
		imgDecStart(url, 0, 0, -1, 100, 1);
		status = wait_image_decode();
	}
	if(IMG_DONE != status) {
		open_error_page(); // no more

		return -1;
	}

	width = imgOrgWidth();
	height = imgOrgHeight();

	return 0;
}

// A texture of a part of the image decoded
/* @line 112 */
stock keep_image_part(x, y, width, height, &texture)
{
	imgTrimStart(x, y, width, height);
	wait_image_trim();
	imgKeepTex(imgTexID());
	texture = imgTexID();

	return;
}

// The same, with its texture in imgTexID
/* @line 122 */
stock load_image(url[], &width, &height)
{
	new status;
	imgDecStart(url, 0, 0, -1, 100, 1);
	status = wait_image_decode();
	// A retry when it fails
	for(new i; i < 10; i++)
	{
		if(status == IMG_DONE) { break; }
		printf("********** img load retry(%d)\n", i + 1);
		imgDecStart(url, 0, 0, -1, 100, 1);
		status = wait_image_decode();
	}
	if(IMG_DONE != status) {
		open_error_page(); // no more

		return -1;
	}

	width = imgOrgWidth();
	height = imgOrgHeight();
	imgTrimStart(0, 0, width, height);
	wait_image_trim();

	return 0;
}

// The same for a TM2 image, whose texture is kept
/* @line 149 */
stock load_tm2(url[], &width, &height, &texture)
{
	new status;
	start_tm2_decode(url);
	status = wait_tm2_decode();
	// A retry when it fails
	for(new i; i < 10; i++)
	{
		if(status == IMG_DONE) { break; }
		printf("********** img load retry(%d)\n", i + 1);
		start_tm2_decode(url);
		status = wait_tm2_decode();
	}
	if(IMG_DONE != status) {
		open_error_page(); // no more

		return -1;
	}

	width = imgTexWidth();
	height = imgTexHeight();
	imgKeepTex(imgTexID());
	texture = imgTexID();

	return 0;
}
