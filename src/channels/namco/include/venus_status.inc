// The state of the servers, over the menu

#if defined _venus_status_included
	#endinput
#endif
#define _venus_status_included

const STATE_MAX = 5;

new g_bg_name[] = "NAMCO_BGS"; // of the window

// The page of a LINK element; with status -1 only when the window is not there
/* @line 12 */
stock load_background(id[], status)
{
	if(status == -1)
	{
		new name[8];
		if(wndGetName(WND_BG, name, 8) && 0 == strcmp(name, g_bg_name)) {
			return;
		}
	}

	new url[128];
	get_tag_attr("LINK", id, "href", url, 128);

	new arg[6];
	sprintf(arg, "server_status=%d", status);
	xmlLoadStart(url, g_bg_name, arg, XMLLOAD_BG);

	wait_xml_load();
}

new g_panels[STATE_MAX];
new g_states[STATE_MAX];

// A plane for each OBJ element
/* @line 39 */
stock create_panels(parent)
{
	new text[64];
	new x_text[8], y_text[8];

	new count = count_group_tags("OBJ", "plane");

	for(new i; i < count; i++) {
		if(get_group_tag_attr("OBJ", "plane", i, "sx", text, 64)) {
			g_panels[i] = CreatePlane(parent);
			SetColor(g_panels[i], 0.0, 0.0, 0.0, 0.0);

			if(get_group_tag_attr("OBJ", "plane", i, "src", text, 64)) {
				imgDecStart(text, 0, 0, -1, 100, 0);
				wait_image_decode();
				SetTexture(g_panels[i], imgTexID(), 0);
			}

			get_group_tag_attr("OBJ", "plane", i, "sx", x_text, 8);
			get_group_tag_attr("OBJ", "plane", i, "sy", y_text, 8);
			SetScale(g_panels[i], atof(x_text), atof(y_text), 1.0);

			get_group_tag_attr("OBJ", "plane", i, "px", x_text, 8);
			get_group_tag_attr("OBJ", "plane", i, "py", y_text, 8);
			SetPos(g_panels[i], atof(x_text), atof(y_text), 0.0, 0);

			new Float:r, Float:g, Float:b, Float:a;
			get_group_tag_attr("OBJ", "plane", i, "r", text, 64);
			r = atof(text);
			get_group_tag_attr("OBJ", "plane", i, "g", text, 64);
			g = atof(text);
			get_group_tag_attr("OBJ", "plane", i, "b", text, 64);
			b = atof(text);
			get_group_tag_attr("OBJ", "plane", i, "a", text, 64);
			a = atof(text);

			SetOptionF(g_panels[i], TAG("ZOFS"), 10.0);
			AnimColor(g_panels[i], r, g, b, a, 500.0, 0.0, ANIM_FUNC_LINEAR);
		}
	}
}

// A label for each TEXT element
/* @line 82 */
stock create_states(parent)
{
	new text[128];

	new count = count_group_tags("TEXT", "server");

	for(new i; i < count; i++)
	{
		if(get_group_tag_attr("TEXT", "server", i, "text", text, 128)) {
			create_state(parent, i, text);
		}
	}
}

/* @line 97 */
stock create_state(parent, index, text[])
{
	new color_text[16];
	new x_text[8], y_text[8];

	g_states[index] = CreateLabel(parent);

	SetColor(g_states[index], 0.0, 0.0, 0.0, 0.0);
	get_group_tag_attr("TEXT", "server", index, "px", x_text, 8);
	get_group_tag_attr("TEXT", "server", index, "py", y_text, 8);
	SetPos(g_states[index], atof(x_text), atof(y_text), 0.0, 0);
	SetOptionF(g_states[index], TAG("ZOFS"), 11.0);
	SetOptionI(g_states[index], TAG("FSIZ"), 14);
	SetLocalScale(g_states[index], 0.933, 0.784, 1.0);

	SetOptionS(g_states[index], TAG("UTF8"), text);

	new Float:r, Float:g, Float:b;
	get_group_tag_attr("TEXT", "server", index, "r", color_text, 16);
	r = atof(color_text);
	get_group_tag_attr("TEXT", "server", index, "g", color_text, 16);
	g = atof(color_text);
	get_group_tag_attr("TEXT", "server", index, "b", color_text, 16);
	b = atof(color_text);

	AnimColor(g_states[index], r, g, b, 1.0, 500.0, 0.0, ANIM_FUNC_LINEAR);
}

// The states that the background window has read from the server
/* @line 126 */
stock update_states()
{
	new text[128];
	new i;
	new count = count_group_tags("TEXT", "server");
	new parent = Parent(g_states[0]);

	while(0 == wndGetScene(WND_BG)) {
		sleep;
	}

	for(i = 0; i < count; i++) {
		if(FindMessageStr(i, text, 512) == 1)
		{



			Destroy(g_states[i]);
			create_state(parent, i, text);
		}
	}
}
