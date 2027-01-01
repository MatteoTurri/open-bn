// The window behind the pages of the golf games

#if defined _golf_bg_included
	#endinput
#endif
#define _golf_bg_included

new g_bg_name[] = "SCEJ:CommonBG";

// From a LINK element, unless it is there already
/* @line 7 */
stock load_bg(id[]) {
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
