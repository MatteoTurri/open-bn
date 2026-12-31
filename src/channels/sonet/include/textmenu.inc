// A menu of texts: the script button_list and a text box for each TEXTAREA of a group

#if defined _textmenu_included
	#endinput
#endif
#define _textmenu_included

#include <bn>

// lines: of each item; rows: items in sight; size: of the font
stock create_menu(parent, group[], Float:x, Float:y, Float:zoffs, Float:width, lines, rows, size)
{
	new menu;
	new text[64];
	printf("create_menu() : group_name=%s\n", group);
	menu = CreateNull(parent);
	SetPos(menu, x, y, 0.0, 0);
	AttachScript(menu, _, "button_list");
	SetPubVar(menu, "manager", Self());
	SetPubVar(menu, "item_height", lines * size);
	SetPubVar(menu, "menu_height_limit", rows);
	new count = count_group_tags("TEXTAREA", group);

	// The texts: elements group_list1, group_list2, ...
	for(new i; i < count; i++) {
		new id[64];
		sprintf(id, "%s_list%d", group, i + 1);
		new len = xmlGetText("TEXTAREA", id, text, 64); // not read
		new box = CreateTextbox(menu);
		SetPos(box, 0.0, -float(lines * size) * i, 0.0, 0); // one under the other
		SetColor(box, 0.0, 0.0, 0.0, 1.0);
		SetOptionF(box, TAG("ZOFS"), zoffs);
		SetOptionI(box, TAG("FONT"), FontID(0));
		SetOptionI(box, TAG("TW64"), floatround(64.0 * width, 0));
		SetOptionI(box, TAG("TH64"), floatround(64.0 * float(lines * size), 0));
		SetOptionI(box, TAG("LS64"), 0);
		SetOptionI(box, TAG("FSIZ"), size);
		SetOptionS(box, TAG("UTF8"), text);
		SendMessage(menu, TAG("ITEM"), box, 0, 0, 0);
	}
	SendMessage(menu, TAG("STRT"), 0, 0, 0, 0);
	return menu;
}
