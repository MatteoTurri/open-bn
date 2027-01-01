// The node of the page and the curtain over it

#if defined _yumeria_page_included
	#endinput
#endif
#define _yumeria_page_included

/* @files 2 */

new g_curtain;
new g_back;
new Float:g_black[4] = {0.0, 0.0, 0.0, 1.0};
new Float:g_clear[4]; // always 0

// The node of the page, a black plane behind it and the curtain
/* @line 17 */
stock create_page()
{
	new node = CreateNull(Disp2D(0));
	SetPos(node, 0.0, 0.0, 0.0, 0);
	SetScale(node, 1.0, 1.0, 1.0);

	g_back = CreatePlane(Disp2D(0));
	SetColor(g_back, g_black[0], g_black[1], g_black[2], g_black[3]);
	SetPos(g_back, 320.0, 224.0, 0.0, 0);
	SetScale(g_back, 640.0, 448.0, 0.0);
	SetOptionI(g_back, TAG("ZSRT"), ZSORT_BACKGROUND);

	g_curtain = CreatePlane(Disp2D(0));
	SetColor(g_curtain, g_black[0], g_black[1], g_black[2], g_black[3]);
	SetPos(g_curtain, 320.0, 240.0, 0.0, 0);
	SetScale(g_curtain, 640.0, 480.0, 0.0);
	SetOptionI(g_curtain, TAG("ZSRT"), ZSORT_OVERLAY);

	return node;
}

/* @line 43 */
stock fade_in()
{
	AnimColor(g_curtain, g_clear[0], g_clear[1], g_clear[2], g_clear[3], 900.0, 0.0, ANIM_FUNC_LINEAR);
	wait_ms(900);
}

/* @line 53 */
stock fade_out()
{
	AnimColor(g_curtain, g_black[0], g_black[1], g_black[2], g_black[3], 900.0, 0.0, ANIM_FUNC_LINEAR);
	wait_ms(900);
}

/* @line 63 */
stock open_page(url[], arg[])
{
	xmlLoadStart(url, _, arg, XMLLOAD_MAIN);
	wait_xml_load();
}
