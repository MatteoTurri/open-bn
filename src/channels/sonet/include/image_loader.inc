// A script that loads the images of a group one after the other and keeps their textures

#if defined _image_loader_included
	#endinput
#endif
#define _image_loader_included

#include <bn>

// parent gets a "DCDE" for each image; count -1 is all of them, first is not read
stock create_image_loader(parent, group[], first, count)
{
	if(count == -1) { count = count_group_tags("IMG", group); }
	new loader = CreateNull(parent);
	AttachScript(loader, "image_loader");
	SendMessage(loader, TAG("MNGR"), parent, 0, 0, 0);
	for(new i; i < count; i++) {
		new url[64];
		new len = get_group_tag_attr("IMG", group, i, "src", url, 64); // not read
		SendMessageStr(loader, TAG("DCDE"), url);
	}
	return loader;
}

public image_loader()
{
	new loader = Self();
	new decoding;
	new url[64];
	new a, b, manager, count;
	for(;;) {
		if(FindMessage(TAG("MNGR"), a)) {
			manager = a; // who gets the answers
		} else if(FindMessage(TAG("GTTX"), a, b)) {
			new index = a; // one of the images loaded
			new to = b;
			if(index >= 0 && index < count) {
				new cell = index * 3; // three for each image
				SendMessage(to, TAG("GTTX"), listGetAt(cell), listGetAt(cell + 1), listGetAt(cell + 2), loader);
			} else {
				SendMessage(to, TAG("GTTX"), 0, 0, 0, loader);
			}
		}

		// One image at a time
		if(decoding) {
			new status = imgDecSync();
			if(status == IMG_DONE) {
				new texture = imgTexID();
				new width = imgTexOrgWidth();
				new height = imgTexOrgHeight();
				listAddLast(texture);
				listAddLast(width);
				listAddLast(height);
				count++;
				imgKeepTex(texture);
				SendMessage(manager, TAG("DCDE"), texture, width, height, loader);
				decoding = 0;
			} else if(IMG_BUSY != status) { // without this image
				SendMessage(manager, TAG("DCDE"), 0, 0, 0, loader);
				decoding = 0;
			}
		} else if(FindMessageStr(TAG("DCDE"), url, 64)) {
			imgDecStart(url, 0, 0, -1, 100, 0);
			decoding = 1;
		}
		sleep;
	}
}
