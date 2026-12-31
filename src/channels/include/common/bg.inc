// The window behind the page: loading its script and writing to it

#if defined _bg_included
	#endinput
#endif
#define _bg_included

#include <bn>

stock g_bg_name[64]; // of the window

// Loads the page of a BG element into the window, unless its name says it is there, and sends the BGINFO element to it
/* @line 28 */
stock load_bg(id[], name[], info_id[], a, b, Float:c)
{
	new current[64];

	if(strlen(name)) { copy_string(g_bg_name, name, 64); }
	else { copy_string(g_bg_name, "BG_SAMPLE", 64); }

	if(!wndGetName(WND_BG, current, 64) || 0 != strcmp(current, g_bg_name))
	{
		new url[64];
		get_tag_attr("BG", id, "href", url, 64);
		xmlLoadStart(url, g_bg_name, _, XMLLOAD_BG);
		wait_xml_load();
	}
	new node;
	if(strlen(info_id))
		node = domFindTag(domRoot(), "BGINFO", info_id, 0);
	else
		node = domFirstChild(domRoot(), "BGINFO"); // the first one

	if(node) { send_bg_items(node, a, b, c); }
}

// Sends the items of a BGINFO, then how many they are
/* @line 54 */
stock send_bg_items(node, a, b, Float:c)
{
	if(!node) { return; }
	new count;
	new info[64];
	for(new item = domFirstChild(node, "ITEM"); item; item = domNext(item, "ITEM")) {
		domGetData(item, "info", info, 64);
		send_bg_info(info);
		count++;
	}
	send_bg_params(count, a, b, c);
}

/* @line 70 */
stock send_bg_params(count, a, b, Float:c)
{
	new scene = wndGetScene(WND_BG);
	if(scene)
	{
		SendMessage(scene, TAG("PARM"), count, a, b, c);
	}
}

/* @line 82 */
stock send_bg_info(info[])
{
	new scene = wndGetScene(WND_BG);
	if(scene)
	{
		SendMessageStr(scene, TAG("INFO"), info);
	}
}

// Any message with a string
/* @line 95 */
stock send_bg_message_str(msg, text[])
{
	new scene = wndGetScene(WND_BG);
	if(scene)
	{
		SendMessageStr(scene, msg, text);
	}
}

// Any message
/* @line 107 */
stock send_bg_message(msg, a, b, c, d)
{
	new scene = wndGetScene(WND_BG);
	if(scene)
	{
		SendMessage(scene, msg, a, b, c, d);
	}
}
