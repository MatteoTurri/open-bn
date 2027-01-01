// The window behind the channel

#if defined _bg_window_included
	#endinput
#endif
#define _bg_window_included

new g_bg_name[] = "BANDAI:CommonBG";

// The page of a LINK element
/* @line 13 */
stock load_bg(id[])
{
	new url[256];
	get_tag_attr("LINK", id, "href", url, 256);

	xmlLoadStart(url, g_bg_name, "", XMLLOAD_BG);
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
