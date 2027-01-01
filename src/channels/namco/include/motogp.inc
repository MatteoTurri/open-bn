// What the pages of MotoGP have in common: curtain, background, links

#if defined _motogp_included
	#endinput
#endif
#define _motogp_included

const TILE_MAX = 48;

new g_background[TILE_MAX];
new g_curtain;

/* @line 19 */
stock hide_pad_help()
{
	SetSystemParam(SYS_PADHELP, 0);
}

/* @line 29 */
stock clear_messages()
{
	new msg, a, b, c;
	while(0 != RecvMessage(msg, a, b, c))
	{
	}
}

// Black, over everything
/* @line 41 */
stock create_curtain()
{
	g_curtain = CreatePlane(Disp2D(0));

	SetPos(g_curtain, 320.0, 224.0, 0.0, 0);
	SetColor(g_curtain, 0.0, 0.0, 0.0, 1.0);
	SetScale(g_curtain, 640.0, 448.0, 1.0);
	SetOptionI(g_curtain, TAG("ZSRT"), ZSORT_OVERLAY);
}

/* @line 56 */
stock open_curtain()
{
	new frames = 30;


	for(new i = frames; i >= 0; i--) {
		SetColor(g_curtain, 0.0, 0.0, 0.0, float(i) / frames);
		clear_messages();
		sleep;
	}
}

/* @line 73 */
stock close_curtain()
{
	new frames = 30;


	for(new i; i <= frames; i++) {
		SetColor(g_curtain, 0.0, 0.0, 0.0, float(i) / frames);
		clear_messages();
		sleep;
	}
}

// A pattern, eight by six
/* @line 90 */
stock create_background(parent)
{
	new url[256];


	if(get_tag_attr("IMG", "background", "src", url, 256)) {
		imgDecStart(url, 0, 0, -1, 100, 0);
		wait_image_decode();

		for(new i; i < TILE_MAX; i++) {
			g_background[i] = CreatePlane(parent);
			SetPos(g_background[i], float(i % 8 * 80 + 40), float(i / 8 * 80 + 40), 0.0, 0);
			SetColor(g_background[i], 0.0, 0.0, 0.1, 1.0);
			SetOptionI(g_background[i], TAG("ZSRT"), ZSORT_BACKGROUND);
			SetTexture(g_background[i], imgTexID(), 0);
			SetScale(g_background[i], 80.0, 80.0, 1.0);
		}
	}
}

// The LINK element with this number
/* @line 115 */
stock open_link(number)
{
	new url[256];
	new arg[256];
	new id[2];


	sprintf(id, "%d", number);
	if(get_tag_attr("LINK", id, "href", url, 256)) {
		if(get_tag_attr("LINK", id, "arg", arg, 256)) {
			xmlLoadStart(url, _, arg, XMLLOAD_MAIN);
		} else {
			xmlLoadStart(url, _, "", XMLLOAD_MAIN);
		}
		wait_xml_load();
	}
	else
	{
	}
}
