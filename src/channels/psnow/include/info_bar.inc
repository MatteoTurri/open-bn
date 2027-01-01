// A text between two brackets that open

#if defined _info_bar_included
	#endinput
#endif
#define _info_bar_included

public objWakuR; // the bracket at the right
public objWakuL;
public Float:flBarWidth; // from the center to a bracket
public bFadeOutInfo; // 1: the opening stops
public texWakuR;
public texWakuL;
public Float:flWakuScaleX;
public Float:flWakuScaleY;

// A text between two brackets (waku)
/* @line 39 */
stock create_info_bar(parent, texture_r, texture_l, scale_x, scale_y)
{
	new label = CreateLabel(parent);
	SetOptionI(label, TAG("FONT"), FontID(0));

	SetOptionI(label, TAG("FSIZ"), 20);
	SetOptionI(label, TAG("VALN"), ALIGN_CENTER);
	SetOptionI(label, TAG("HALN"), ALIGN_CENTER);
	AttachScript(label, "InfoBarMain");
	SetPubVar(label, "flBarWidth", 100.0);
	SetPubVar(label, "flWakuScaleX", scale_x);
	SetPubVar(label, "flWakuScaleY", scale_y);
	SetPubVar(label, "flBarWidth", 100.0); // redundant as written
	set_info_bar_textures(label, texture_r, texture_l);
	SendMessage(label, TAG("ACTV"), 0, 0, 0, 0);
	return label;
}

/* @line 65 */
stock set_info_bar_textures(bar, texture_r, texture_l)
{
	SetPubVar(bar, "texWakuR", texture_r);
	SetPubVar(bar, "texWakuL", texture_l);
}

/* @line 79 */
stock set_info_bar_text(bar, text[])
{
	SendMessageStr(bar, TAG("STXT"), text);
}

/* @line 91 */
stock set_info_bar_font_size(bar, size)
{
	SendMessage(bar, TAG("FTSZ"), size, 0, 0, 0);
}

/* @line 106 */
stock set_info_bar_scale(bar, scale_x, scale_y)
{
	SetPubVar(bar, "flWakuScaleX", scale_x);
	SetPubVar(bar, "flWakuScaleY", scale_y);
	SendMessage(bar, TAG("SCAL"), 0, 0, 0, 0);
}

// From the center to a bracket
/* @line 120 */
stock set_info_bar_width(bar, width)
{
	SendMessage(bar, TAG("WIDTH"), width, 0, 0, 0);
}

/* @line 131 */
stock hide_info_bar(bar)
{
	SendMessage(bar, TAG("HIDE"), 0, 0, 0, 0);
}

/* @line 142 */
stock show_info_bar(bar)
{
	SendMessage(bar, TAG("SHOW"), 0, 0, 0, 0);
}

/* @line 153 */
stock fade_in_info_bar(bar)
{
	SendMessage(bar, TAG("FIN"), 0, 0, 0, 0);
}

/* @line 164 */
stock fade_out_info_bar(bar)
{
	SetPubVar(bar, "bFadeOutInfo", 1);
	SendMessage(bar, TAG("FOUT"), 0, 0, 0, 0);
}

// Towards the camera
/* @line 176 */
stock fade_out_info_bar2(bar)
{
	SetPubVar(bar, "bFadeOutInfo", 1);
	SendMessage(bar, TAG("FOT2"), 0, 0, 0, 0);
}

// delay: in ms
/* @line 210 */
stock open_info_bar(bar, delay)
{
	SendMessage(bar, TAG("ANIM"), delay, 0, 0, 0);
}

// The script of the bar
/* @line 221 */
public InfoBarMain()
{
	new msg, a;
	new text[256];
	// "ACTV"
	while(!RecvMessage(msg)) {
		sleep;
	}
	objWakuR = CreatePlane(Self());
	objWakuL = CreatePlane(Self());
	SetTexture(objWakuR, texWakuR, 0);
	SetTexture(objWakuL, texWakuL, 0);
	SetScale(objWakuR, flWakuScaleX, flWakuScaleY, 1.0);
	SetScale(objWakuL, flWakuScaleX, flWakuScaleY, 1.0);

	SetPos(objWakuL, -flBarWidth, 0.0, 0.0, 0);
	SetPos(objWakuR, flBarWidth, 0.0, 0.0, 0);

	for(;;)
	{
		// The text
		while(RecvMessageStr(msg, text, 256))
		{
			if(msg == TAG("STXT"))
			{

				SetOptionS(Self(), TAG("UTF8"), text);
			}
		}


		while(RecvMessage(msg, a))
		{
			if(msg == TAG("FTSZ")) {
				SetOptionI(Self(), TAG("FSIZ"), a);
			} else if(msg == TAG("WIDTH"))
			{
				flBarWidth = 0.0 + float(a);
				SetPos(objWakuL, -flBarWidth, 0.0, 0.0, 0);
				SetPos(objWakuR, flBarWidth, 0.0, 0.0, 0);
			} else if(msg == TAG("HIDE"))
			{
				Hide(Self());
				Hide(objWakuL);
				Hide(objWakuR);
			} else if(msg == TAG("SHOW"))
			{
				Show(Self());
				Show(objWakuL);
				Show(objWakuR);
			} else if(msg == TAG("FIN")) {
				new Float:color[4];
				GetColor(Self(), color[0], color[1], color[2], color[3]);
				SetColor(Self(), color[0], color[1], color[2], 0.0);
				SetColor(objWakuL, 1.0, 1.0, 1.0, 0.0);
				SetColor(objWakuR, 1.0, 1.0, 1.0, 0.0);
				AnimColor(Self(), 1.0, 1.0, 1.0, 1.0, 1000.0, 0.0, ANIM_FUNC_LINEAR);
				AnimColor(objWakuL, 1.0, 1.0, 1.0, 1.0, 1000.0, 0.0, ANIM_FUNC_LINEAR);
				AnimColor(objWakuR, 1.0, 1.0, 1.0, 1.0, 1000.0, 0.0, ANIM_FUNC_LINEAR);
			} else if(msg == TAG("FOUT")) {
				fade_out_bar();
			} else if(msg == TAG("FOT2")) {
				fade_out_bar_forward();
			} else if(msg == TAG("ALPZ")) { // hidden at once; never sent
				new Float:color[4];
				GetColor(Self(), color[0], color[1], color[2], color[3]);
				SetColor(Self(), color[0], color[1], color[2], 0.0);
				SetColor(objWakuL, 1.0, 1.0, 1.0, 0.0);
				SetColor(objWakuR, 1.0, 1.0, 1.0, 0.0);
			} else if(msg == TAG("ALPO")) { // seen at once; never sent
				new Float:color[4];
				GetColor(Self(), color[0], color[1], color[2], color[3]);
				SetColor(Self(), color[0], color[1], color[2], 1.0);
				SetColor(objWakuL, 1.0, 1.0, 1.0, 1.0);
				SetColor(objWakuR, 1.0, 1.0, 1.0, 1.0);
			} else if(msg == TAG("ANIM")) {
				open_bar(a);
			} else if(msg == TAG("SCAL")) {
				SetScale(objWakuR, flWakuScaleX, flWakuScaleY, 1.0);
				SetScale(objWakuL, flWakuScaleX, flWakuScaleY, 1.0);
			}
		}
		sleep;
	}
}

/* @line 313 */
stock fade_out_bar()
{
	new Float:color[4];
	GetColor(Self(), color[0], color[1], color[2], color[3]);
	SetColor(Self(), color[0], color[1], color[2], 1.0);
	SetColor(objWakuL, 1.0, 1.0, 1.0, 1.0);
	SetColor(objWakuR, 1.0, 1.0, 1.0, 1.0);
	AnimColor(Self(), 1.0, 1.0, 1.0, 0.0, 500.0, 0.0, ANIM_FUNC_LINEAR);
	AnimColor(objWakuL, 1.0, 1.0, 1.0, 0.0, 500.0, 0.0, ANIM_FUNC_LINEAR);
	AnimColor(objWakuR, 1.0, 1.0, 1.0, 0.0, 500.0, 0.0, ANIM_FUNC_LINEAR);
	bFadeOutInfo = 0;
}

/* @line 332 */
stock fade_out_bar_forward()
{
	new Float:pos[3];
	GetPos(Self(), pos[0], pos[1], pos[2], 0);
	AnimMoveLine(Self(), pos[0], pos[1], 300.0 + pos[2], 500.0, 0.0, ANIM_FUNC_LINEAR);

	new Float:color[4];
	GetColor(Self(), color[0], color[1], color[2], color[3]);
	SetColor(Self(), color[0], color[1], color[2], 1.0);
	SetColor(objWakuL, 1.0, 1.0, 1.0, 1.0);
	SetColor(objWakuR, 1.0, 1.0, 1.0, 1.0);
	AnimColor(Self(), 1.0, 1.0, 1.0, 0.0, 500.0, 0.0, ANIM_FUNC_LINEAR);
	AnimColor(objWakuL, 1.0, 1.0, 1.0, 0.0, 500.0, 0.0, ANIM_FUNC_LINEAR);
	AnimColor(objWakuR, 1.0, 1.0, 1.0, 0.0, 500.0, 0.0, ANIM_FUNC_LINEAR);
	bFadeOutInfo = 0;
}

// The right bracket goes back and forth, then it opens and the text blinks
/* @line 356 */
stock open_bar(delay)
{
	wait_ms(delay);

	Hide(Self());
	Show(objWakuL);
	Show(objWakuR);
	new Float:color[4];
	GetColor(Self(), color[0], color[1], color[2], color[3]);
	SetColor(Self(), color[0], color[1], color[2], 1.0);
	SetColor(objWakuL, 1.0, 1.0, 1.0, 1.0);
	SetColor(objWakuR, 1.0, 1.0, 1.0, 1.0);

	AnimMoveLine(objWakuR, -flBarWidth + 0.1 * flBarWidth, 0.0, 0.0, 100.0, 0.0, ANIM_FUNC_LINEAR);
	while(ANIM_DONE != AnimGetState(objWakuR, ANIM_MOVE))
	{
		if(bFadeOutInfo)
		{
			fade_out_bar();
			return;
		}
		sleep;
	}

	AnimMoveLine(objWakuR, -flBarWidth + 0.8 * flBarWidth, 0.0, 0.0, 100.0, 0.0, ANIM_FUNC_LINEAR);
	while(ANIM_DONE != AnimGetState(objWakuR, ANIM_MOVE))
	{
		if(bFadeOutInfo)
		{
			fade_out_bar();
			return;
		}
		sleep;
	}

	AnimMoveLine(objWakuR, -flBarWidth + 0.1 * flBarWidth, 0.0, 0.0, 100.0, 0.0, ANIM_FUNC_LINEAR);
	while(ANIM_DONE != AnimGetState(objWakuR, ANIM_MOVE))
	{
		if(bFadeOutInfo)
		{
			fade_out_bar();
			return;
		}
		sleep;
	}

	AnimMoveLine(objWakuR, -flBarWidth + 0.8 * flBarWidth, 0.0, 0.0, 100.0, 0.0, ANIM_FUNC_LINEAR);
	while(ANIM_DONE != AnimGetState(objWakuR, ANIM_MOVE))
	{
		if(bFadeOutInfo)
		{
			fade_out_bar();
			return;
		}
		sleep;
	}

	AnimMoveLine(objWakuR, -flBarWidth + 0.1 * flBarWidth, 0.0, 0.0, 100.0, 0.0, ANIM_FUNC_LINEAR);
	while(ANIM_DONE != AnimGetState(objWakuR, ANIM_MOVE))
	{
		if(bFadeOutInfo)
		{
			fade_out_bar();
			return;
		}
		sleep;
	}
	// Now it opens
	AnimMoveLine(objWakuR, flBarWidth, 0.0, 0.0, 100.0, 0.0, ANIM_FUNC_LINEAR);
	while(ANIM_DONE != AnimGetState(objWakuR, ANIM_MOVE))
	{
		if(bFadeOutInfo)
		{
			fade_out_bar();
			return;
		}
		sleep;
	}

	Show(Self());
	for(new i; i < 5; i++) // the text blinks
	{
		AnimColor(Self(), color[0], color[1], color[2], 0.0, 40.0, 0.0, ANIM_FUNC_LINEAR);
		while(ANIM_DONE != AnimGetState(Self(), ANIM_COLOR))
		{
			if(bFadeOutInfo)
			{
				fade_out_bar();
				return;
			}
			sleep;
		}
		AnimColor(Self(), color[0], color[1], color[2], 1.0, 40.0, 0.0, ANIM_FUNC_LINEAR);
		while(ANIM_DONE != AnimGetState(Self(), ANIM_COLOR))
		{
			if(bFadeOutInfo)
			{
				fade_out_bar();
				return;
			}
			sleep;
		}
	}
	Show(Self());
}
