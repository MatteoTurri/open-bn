// parts/menu_item.bnx: Small 1.8.4, sc -d1 -t0 -\ -C+ -P+ -;+ KIT=2
// An item of the menu: a plane that moves, fades and takes the focus

#include <bn>
#include "page.inc"
#include "listitem.inc"
#include "misc.inc"
#include "anim.inc"
#include "tags.inc"
#include "image.inc"
#include "focus.inc"

public Float:image_scale = 256.0; // the longer side of the image
public decoding; // an image
new g_self;
new g_star; // marks the item, for debug
new g_last_focus = -1;

/* @line 22 */
public main()
{
	g_self = Self();


	new index = init_item(g_self);
	if(debug && index >= 0) { // a star behind it
		g_star = CreateStar(g_self);
		SetLocalScale(g_star, 5.0, 5.0, 5.0);
		SetTexture(g_star, imgGetResource(RES_DOT), 0);
	}

	for(;;)
	{
		new url[64];
		new texture, width, height;

		// A texture
		if(FindMessage(TAG("STTX"), texture, width, height)) { // never sent
			if(0 != texture) { set_image(texture, width, height); }

		}
		// Or an image
		if(decoding) {
			new status = imgDecSync();
			if(status == IMG_DONE) {
				set_image(imgTexID(), imgTexOrgWidth(), imgTexOrgHeight());
				decoding = 0;
			} else if(IMG_BUSY != status) {
				decoding = 0;
			}
		} else if(FindMessageStr(TAG("DCDE"), url, 64)) // never sent
		{
			imgDecStart(url, 0, 0, -1, 100, 0);
			decoding = 1;
		}

		// Moves and fades
		update_item(index);

		// The focus is here now
		if(index == focus_index && g_last_focus != focus_index) {
			if(focus) { set_focus(focus, g_self, 0, 0.5, 60.0, 60.0, 1); }
		}
		g_last_focus = focus_index;

		sleep;
	}

	return;
}

// Keeps the shape of the image
/* @line 76 */
set_image(texture, width, height)
{
	new Float:aspect = 1.0 * width / height;


	SetTexture(g_self, texture, 0);

	// image_scale is the longer side
	if(aspect > 1.0) {
		SetLocalScale(g_self, image_scale, image_scale / aspect, image_scale);
	} else {
		SetLocalScale(g_self, image_scale * aspect, image_scale, image_scale);
	}

	// No need of it now
	if(g_star) { Destroy(g_star); }
}
