// The poor mode of the background and the device of a menu item

// Changes to a poor background; times in ms
stock set_background_poor(Float:fade_in_time, fade_out_time)
{
	new scene = wndGetScene(WND_BG);
	if(scene) {
		SendMessage(scene, TAG("POOR"), fade_in_time, fade_out_time, 0, 0); // fades out first
	}
}

stock get_item_device(menu, index)
{
	new device;
	new text[64];
	new node;
	sprintf(text, "%d", index);
	node = domFindTag(menu, "item", text, 0); // index is the id of the item
	domGetData(node, "device", text, 64);
	device = atoi(text);
	return device;
}
