// The window behind the pages (bgfg/bg.xml)

#if defined _bg_included
	#endinput
#endif
#define _bg_included

#include <bn>

new g_bg_name[] = "SO-NET:CommonBG";

// From a LINK element, unless it is there already
stock load_bg(id[])
{
	{
		new name[256];
		if(wndGetName(WND_BG, name, 256) && 0 == strcmp(name, g_bg_name)) { return; }
	}
	new url[256];
	get_tag_attr("LINK", id, "href", url, 256);
	xmlLoadStart(url, g_bg_name, _, XMLLOAD_BG);
	wait_xml_load();
}

// Another swirl; kind: 0 for the first page, else the section
stock set_bg(kind)
{
	new scene = wndGetScene(WND_BG);
	if(scene) { SendMessage(scene, TAG("FDBG"), kind, 0, 0, 0); }
}

// Color of the swirl of the first page: element index of the group "bg_color"
stock set_bg_color(kind, index)
{
	new scene = wndGetScene(WND_BG);
	if(scene) { SendMessage(scene, TAG("CHGC"), kind, index, 0, 0); }
}

// At the start of a page
stock open_bg(kind)
{
	SetSystemParam(SYS_FGBAR_ALPHA, 180);
	SetSystemParam(SYS_FG_ALPHA, 255);
	load_bg("bg");
	set_bg(kind);
}
