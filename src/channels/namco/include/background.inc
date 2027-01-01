// The window behind the page

#if defined _background_included
	#endinput
#endif
#define _background_included

new g_bg_name[] = "NAMCO_BG_SIMPLE"; // of the window

// The page of a LINK element, unless the window is already there
/* @line 10 */
stock load_background(id[])
{
	SetSystemParam(SYS_FGBAR_ALPHA, 100); // it can take long
	{


		new name[8];
		if(wndGetName(WND_BG, name, 8) && 0 == strcmp(name, g_bg_name)) {
			return;
		}
	}

	new url[128];
	get_tag_attr("LINK", id, "href", url, 128);

	xmlLoadStart(url, g_bg_name, _, XMLLOAD_BG);

	wait_xml_load();
}
