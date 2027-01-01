// The window behind the page

#if defined _venus_background_included
	#endinput
#endif
#define _venus_background_included

new g_bg_name[] = "SCEI:CommonBG"; // of the window

// The page of a LINK element, unless the window is already there
/* @line 14 */
stock load_background(id[], Float:time)
{
	{
		new name[256];
		if(wndGetName(WND_BG, name, 256) && 0 == strcmp(name, g_bg_name)) {
			return;
		}
	}
	new url[256];
	get_tag_attr("LINK", id, "href", url, 256);

	xmlLoadStart(url, g_bg_name, "", XMLLOAD_BG);
	wait_xml_load();

	start_bg(time);
}

// It appears in this time
/* @line 31 */
stock start_bg(Float:duration)
{
	new scene = wndGetScene(WND_BG);
	if(scene)
	{
		SendMessage(scene, TAG("STRT"), duration, 0, 0, 0);
	}
}
