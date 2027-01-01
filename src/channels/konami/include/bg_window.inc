// The window behind the channel

#if defined _bg_window_included
	#endinput
#endif
#define _bg_window_included

// The page of the LINK element bg
/* @line 10 */
stock load_bg_window()
{
	new url[256];
	get_tag_attr("LINK", "bg", "href", url, 256);
	xmlLoadStart(url, "KONAMI", _, XMLLOAD_BG);
	wait_xml_load();
}
