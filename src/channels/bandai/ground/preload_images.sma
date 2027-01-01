// ground/preload_images.bnx: Small 1.8.4, sc -d1 -t0 -\ -C+ -P+ -;+ KIT=5
// Decodes images before they are needed: those of the menus or, with title_key, a list of games

#include <bn>

new g_images[10][] = { // of the menus
	"bt_info", "bt_newsoft", "bt_gundam", "bt_softlib", "bt_movie", "bt_playstation2", "bt_playstation",
	"bt_kids", "bt_2000", "bt_best"
};

/* @line 17 */
main()
{
	new i;
	new url[64];
	new key[64];
	// The prefix of the elements of a list
	if(GetArg("title_key", key, 64)) {
		new id[64];
		for(i = 2; ; i++) {
			sprintf(id, "%s%d", key, i);
			if(!get_tag_attr("IMG", id, "src", url, 64)) {
				break;
			}
			decode_image(url);
		}
	} else {
		for(i = 0; i < 10; i++) { // the logos of the menus
			get_tag_attr("IMG", g_images[i], "src", url, 64);
			decode_image(url);
		}
	}
}

/* @line 40 */
decode_image(url[])
{
	new path[64];
	sprintf(path, url); // NOTE: bug: url is the format: the copy ends at a %


	imgDecStart(path, 0, 0, -1, 100, 0);


	new status = imgDecSync(); // one image at a time
	while(IMG_BUSY == status)
	{
		status = imgDecSync();
		sleep;
	}
}
