// The window behind the page

#if defined _yumeria_background_included
	#endinput
#endif
#define _yumeria_background_included

/* @files 2 */

// The page of a LINK element, unless the window is already there
/* @line 11 */
stock load_background(id[], name[])
{
	new old_name[8];
	if(wndGetName(WND_BG, old_name, 8) && 0 == strcmp(old_name, name)) { return; }

	new url[128];
	get_tag_attr("LINK", id, "href", url, 128);
	xmlLoadStart(url, name, "", XMLLOAD_BG);
	wait_xml_load();
}
