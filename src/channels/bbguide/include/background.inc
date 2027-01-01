// The window behind the guide

#if defined _background_included
	#endinput
#endif
#define _background_included

new g_bg_name[] = "BB_GUIDE:CommonBG";

// From a LINK element, unless it is there already
/* @line 8 */
stock load_bg(id[])
{
	{
		new name[256];
		if(wndGetName(WND_BG, name, 256) && 0 == strcmp(name, g_bg_name)) {
			return;
		}
	}
	new url[256];
	get_tag_attr("LINK", id, "href", url, 256);

	xmlLoadStart(url, g_bg_name, _, XMLLOAD_BG);
	wait_xml_load();
}

// It appears in this time
/* @line 22 */
stock start_bg(Float:duration)
{
	new scene = wndGetScene(WND_BG);
	if(scene)
	{
		SendMessage(scene, TAG("STRT"), duration, 0, 0, 0);
	}
}
