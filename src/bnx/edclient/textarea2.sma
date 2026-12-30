// /opt0/bn/script/edclient/textarea2.bnx: Small 2.1.0, sc -d0 -t0 -\ -C+ -P+ -;+ -iinclude
// A read-only text box, scrolled a line at a time beside a scroll bar

#include <core>
#include <bn>

#pragma dynamic 1280

#include "edpage.inc"

#include "tag.inc"

#include <float>

send_focus(obj, target, z_offset, Float:sharp, Float:extra_w, Float:extra_h, Float:move_time, smoothing, blinking)
{
	if(!obj) {
		return;
	}
	SendMessage(obj, TAG("FOC0"), target, TAG(""), z_offset, sharp); // TAG(""): no class
	SendMessage(obj, TAG("FOC1"), extra_w, extra_h, move_time, smoothing);
	SendMessage(obj, TAG("FOC2"), blinking, 0, 0, 0);
}

#include "background.inc"

public g_objManager; // the page, told "PUSH" and "FOCS"
public g_objFocus; // hidden while the box has the focus
public g_iFontSize = 15;
public g_iWidth;
public g_iHeight;
public g_iPadHelp = PADHELP_CIRCLE | PADHELP_CROSS;
new g_bActive;
new g_iTopLine; // the first line shown
new g_iLineCount;
new g_iPageLines; // lines shown
new g_objText;
new g_szText[12288];
new g_iBoxLines; // lines that the box has room for
new g_objScrollBar;

main()
{
	Init();
	for(;;) {
		Update();
		sleep;
	}
}

Init()
{
	new text_id[64];
	new found;

	found = GetArg("text_id", text_id, 64);
	if(found == 1) {
		new node = domFindTag(domRoot(), "TEXT", text_id, 0);
		domGetData(node, "", g_szText, 12288);
	}
	g_objText = CreateText();
	g_objScrollBar = CreateScrollBar();
}

Update()
{
	ProcessMessages();
	if(0 == g_bActive) {
		return;
	}
	new repeated;
	new pressed;
	PadState(_, pressed, _, repeated, -1);
	if(pressed & PAD_CIRCLE) {
		SendMessage(g_objManager, TAG("PUSH"), 0, TAG("RRGT"), 0, 0);
		g_bActive = 0;
	} else if(pressed & PAD_CROSS) {
		SendMessage(g_objManager, TAG("PUSH"), 0, TAG("RDWN"), 0, 0);
		g_bActive = 0;
	} else if(pressed & PAD_RIGHT) {
		SendMessage(g_objManager, TAG("FOCS"), TAG("RIGT"), 0, 0, 0);
		g_bActive = 0;
	} else if(pressed & PAD_LEFT) {
		SendMessage(g_objManager, TAG("FOCS"), TAG("LEFT"), 0, 0, 0);
		g_bActive = 0;
	} else if(repeated & PAD_UP) {
		if(g_iTopLine > 0) {
			g_iTopLine = g_iTopLine > 0 ? --g_iTopLine : g_iTopLine; // redundant as written
			SetOptionI(g_objText, TAG("SCLY"), -1);
			UpdateScrollBar();
			play_se(ED_SE_CURSOR);
		}
	} else if(repeated & PAD_DOWN) {
		if(g_iTopLine < g_iLineCount - g_iPageLines) {
			g_iTopLine = g_iTopLine < g_iLineCount - g_iPageLines ? ++g_iTopLine : g_iTopLine; // redundant as written
			SetOptionI(g_objText, TAG("SCLY"), 1);
			UpdateScrollBar();
			play_se(ED_SE_CURSOR);
		}
	}
}

ProcessMessages()
{
	new msg;
	new a;
	new Float:b;

	// "FOCS" direction; "FADE" alpha, duration
	while(RecvMessage(msg, a, b)) {
		if(msg == TAG("FOCS")) {
			HandleFocus(a);
		} else if(msg == TAG("FADE")) {
			new Float:alpha = a;
			new Float:duration = b;
			AnimColor(g_objText, 1.0, 1.0, 1.0, 1.0 * alpha, duration, 0.0, ANIM_FUNC_LINEAR);
			SendMessage(g_objScrollBar, TAG("FADE"), a, b, 0, 0);
		} else if(msg == TAG("PUSH")) {
			g_bActive = 1;
		} else if(msg == TAG("CHNG")) {
		} else if(msg == TAG("GTXT")) {
		}
	}
}

HandleFocus(dir)
{
	if(dir == TAG("FOUT")) {
		g_bActive = 0;
		return;
	}
	if(dir == TAG("FRST")) {
	} else if(dir == TAG("RTRN")) {
	}
	send_focus(g_objFocus, 0, 0, 0.5, 60.0, 60.0, 150.0, 1, 1);
	ShowPadHelp();
	g_bActive = 1;
}

ShowPadHelp()
{
	SetSystemParam(SYS_PADHELP, g_iPadHelp);
}

CreateText()
{
	new text;

	text = CreateEditML(Self());
	SetPos(text, 0.0, 0.0, 0.0, 0);
	SetColor(text, 1.0, 1.0, 1.0, 0.0);
	SetOptionI(text, TAG("FSIZ"), g_iFontSize);
	SetOptionI(text, TAG("W64 "), g_iWidth * 64); // 64ths of a pixel
	SetOptionI(text, TAG("H64 "), g_iHeight * 64);
	SetOptionI(text, TAG("CRSW"), 0); // no cursor
	SetOptionI(text, TAG("EDTE"), 0); // read-only
	SetOptionI(text, TAG("SDWE"), 1); // a shadow of 1 pixel
	SetOptionI(text, TAG("CSPC"), 0);
	SetOptionI(text, TAG("LSPC"), 0);
	SetOptionI(text, TAG("CPDY"), g_iTopLine);
	SetOptionS(text, TAG("UTF8"), g_szText);
	{
		new packed[4];
		static bg_bytes[16]; // all 0: no background
		pack_color_bytes(packed, bg_bytes);
		SetOptionP(text, TAG("BGC4"), packed, 4);

		// White
		static color_bytes[16] = {255, 255, 255, 200, 255, 255, 255, 200, 255, 255, 255, 200, 255, 255, 255, 200};
		pack_color_bytes(packed, color_bytes);
		SetOptionP(text, TAG("COLR"), packed, 4);
	}

	GetOptionI(text, TAG("CPDM"), g_iLineCount); // lines of the text
	GetOptionI(text, TAG("CPDL"), g_iPageLines);
	g_iBoxLines = g_iPageLines;
	g_iPageLines = g_iPageLines > g_iLineCount ? g_iLineCount : g_iPageLines;
	AnimColor(text, 1.0, 1.0, 1.0, 1.0, 200.0, 0.0, ANIM_FUNC_LINEAR);
	return text;
}

CreateScrollBar()
{
	new bar;
	new Float:bar_h;
	new Float:length;
	new Float:top;

	bar_h = float(g_iHeight);

	bar = CreateNull(Self());
	SetPos(bar, -16.0, 0.5 * bar_h, 0.0, 0);
	AttachScript(bar, _, "scroll_bar");
	SetPubVar(bar, "manager", Self());
	SetPubVar(bar, "focus", g_objFocus);
	SetPubVar(bar, "height", bar_h);
	length = float(g_iBoxLines) / float(g_iLineCount);
	length = length > 1.0 ? 1.0 : length;
	length = length < 0.0 ? 0.0 : length;
	length = length < 0.1 ? 0.1 : length; // at least a tenth
	top = float(g_iTopLine) / float(g_iLineCount - g_iBoxLines) * (1.0 - length);
	SetPubVar(bar, "top", top);
	SetPubVar(bar, "length", length);
	return bar;
}

UpdateScrollBar()
{
	new Float:length;
	new Float:top;

	length = float(g_iBoxLines) / float(g_iLineCount);
	length = length > 1.0 ? 1.0 : length;
	length = length < 0.0 ? 0.0 : length;
	length = length < 0.1 ? 0.1 : length;
	top = float(g_iTopLine) / float(g_iLineCount - g_iBoxLines) * (1.0 - length);
	SetPubVar(g_objScrollBar, "top", top);
}
