// The scripts for the attribute func of the elements

#if defined _dialog_scripts_included
	#endinput
#endif
#define _dialog_scripts_included

#include <bn>

// To the place, size and color of an ANIME element, each in its time
public FUNC_Anim()
{
	new id[4];
	new speed[2];
	if(0 == GetArg("moduleID", id, 4)) {
		Abort(Self());
		return;
	}
	new tag = domFindTag(domRoot(), "ANIME", id, 1);
	if(0 == tag) {
		Abort(Self());
		return;
	}

	// The place
	if(domGetData(tag, "mspeed", speed, 2) == 1) {
		new x[2];
		new y[2];
		new z[2];
		new delay[2];
		if(0 == domGetData(tag, "x", x, 2)) { x = "0.0"; }
		if(0 == domGetData(tag, "y", y, 2)) { y = "0.0"; }
		if(0 == domGetData(tag, "z", z, 2)) { z = "0.0"; }
		if(0 == domGetData(tag, "delay", delay, 2)) { delay = "0.0"; }
		AnimMoveLine(Self(), atof(x), atof(y), atof(z), atof(speed), atof(delay), ANIM_FUNC_LINEAR);
	}

	// The size
	if(domGetData(tag, "sspeed", speed, 2) == 1) {
		new w[2];
		new h[2];
		new d[2];
		if(0 == domGetData(tag, "w", w, 2)) { w = "1.0"; }
		if(0 == domGetData(tag, "h", h, 2)) { h = "1.0"; }
		if(0 == domGetData(tag, "d", d, 2)) { d = "1.0"; }
		AnimScale(Self(), atof(w), atof(h), atof(d), atof(speed), 0.0, ANIM_FUNC_LINEAR);
	}

	// The color
	if(domGetData(tag, "cspeed", speed, 2) == 1) {
		new r[2];
		new g[2];
		new b[2];
		new a[2];
		if(0 == domGetData(tag, "r", r, 2)) { r = "1.0"; }
		if(0 == domGetData(tag, "g", g, 2)) { g = "1.0"; }
		if(0 == domGetData(tag, "b", b, 2)) { b = "1.0"; }
		if(0 == domGetData(tag, "a", a, 2)) { a = "1.0"; }
		AnimColor(Self(), atof(r), atof(g), atof(b), atof(a), atof(speed), 0.0, ANIM_FUNC_LINEAR);
	}

	// Only the time
	if(domGetData(tag, "timer", speed, 2) == 1) { AnimTimerManager(Self(), atof(speed), 0.0, ANIM_FUNC_LINEAR); }

	// Until one of them is almost done
	for(;;) {
		if(Float:AnimGetCurrTime(Self(), ANIM_MOVE) >= 0.8) {
			break;
		} else if(Float:AnimGetCurrTime(Self(), ANIM_ROTATE) >= 0.8) {
			break;
		} else if(Float:AnimGetCurrTime(Self(), ANIM_SCALE) >= 0.8) {
			break;
		} else if(Float:AnimGetCurrTime(Self(), ANIM_COLOR) >= 0.8) {
			break;
		} else if(Float:AnimGetCurrTime(Self(), ANIM_TIMER) >= 0.8) {
			break;
		}
		sleep;
	}
}

new g_anim_frame;
new g_anim_index;
new g_anim_textures[32];

// The textures of a TEXTURE_LIST element, one after the other
public FUNC_TextureAnim()
{
	new id[8];
	new period[32]; // of each, in frames
	new count, width, height;
	if(0 == GetArg("texlistID", id, 8)) {
		Abort(Self());
		return;
	}
	if(0 == GetArg("frame", period, 32)) { period = "1"; }
	new list = domFindTag(domRoot(), "TEXTURE_LIST", id, 1);
	new part;
	if(0 == list) { return; }
	for(count = 0, part = domFirstChild(list); part; count++, part = domNext(part)) {
		new texture_id[8];
		if(0 == domGetData(part, "id", texture_id, 8)) { break; }
		g_anim_textures[count] = load_texture(texture_id, width, height);
	}
	SetLocalScale(Self(), float(width), float(height), 0.0);
	for(;;) {
		next_texture(Self(), g_anim_textures, atoi(period), g_anim_frame, g_anim_index);
		sleep;
	}
}

new g_script_part = 1; // not read

// Writes the text of a TEXTSCRIPT element one character at a time
public COMP_MoveTextScript()
{
	new pressed;
	new shown[256] = {0};
	new id[8];
	new text[256];
	new step, pos, frame; // step 0 writes, 1 waits for circle but is never set
	if(0 == GetArg("id", id, 8)) { return; }
	new speed = 20; // frames of a character
	if(get_tag_attr("TEXTSCRIPT", id, "speed", shown, 256) == 1) {
		speed = atoi(shown);
		if(speed < 1) { speed = 1; }
	}
	if(xmlGetText("TEXTSCRIPT", id, shown, 256) == 1) {
		strpack(text, shown);
		shown = "";
	}
	for(;;) {
		PadState(_, pressed, _, _, -1);
		switch(step) {
			case 0:
			{
				if(0 == frame % speed) {
					new letter[1];
					copy_substring(letter, 0, text, pos, 3, 1); // the characters are of 3 bytes
					append_string(shown, letter, 256);
					SetOptionS(Self(), TAG("UTF8"), shown);
					pos = pos + 3;
				}
				if(pos > strlen(text)) { break; } // the end
				frame++;
			}
			case 1:
			{
				if(pressed & PAD_CIRCLE) {
					g_script_part++;
					step = 0;
				}
			}
		}
		sleep;
	}
	Abort(Self());
	printf("COMP_MoveTextScript Abort\n");
}

// Steps of FUNC_FadeInOut
const FADE_WAIT = 0;
const FADE_IN = 1;
const FADE_OUT = 2;
const FADE_END = 3;

new g_fade_step;

public FUNC_FadeInOut()
{
	new speed = 4096; // of each fade, in ms
	new wait;
	new loop[2]; // "on" or "off"
	new max_alpha[2];
	new min_alpha[2];
	new value[8];
	if(GetArg("speed", value, 8) == 1) { speed = atoi(value); }
	if(GetArg("wait", value, 8) == 1) { wait = atoi(value); }
	if(0 == GetArg("roop", loop, 2)) { loop = "off"; }
	if(0 == GetArg("amax", max_alpha, 2)) { max_alpha = "1.0"; }
	if(0 == GetArg("amin", min_alpha, 2)) { min_alpha = "0.0"; }
	for(;;) {
		switch(g_fade_step) {
			case FADE_WAIT:
			{
				AnimTimerManager(Self(), float(wait), 0.0, ANIM_FUNC_LINEAR);
				g_fade_step++;
			}
			case FADE_IN:
			{
				if(ANIM_DONE == AnimGetState(Self(), ANIM_TIMER)) {
					AnimColor(Self(), 1.0, 1.0, 1.0, atof(max_alpha), float(speed), 0.0, ANIM_FUNC_LINEAR);
					g_fade_step++;
				}
			}
			case FADE_OUT:
			{
				if(ANIM_DONE == AnimGetState(Self(), ANIM_COLOR)) {
					AnimColor(Self(), 1.0, 1.0, 1.0, atof(min_alpha), float(speed), 0.0, ANIM_FUNC_LINEAR);
					g_fade_step++;
				}
			}
			case FADE_END:
			{
				if(ANIM_DONE == AnimGetState(Self(), ANIM_COLOR)) {
					g_fade_step = FADE_WAIT;
					if(0 == strcmp(loop, "off")) { break; }
				}
			}
		}
		sleep;
	}
}

// A point of a circle; not used
public FUNC_MoveCircle(&Float:x, &Float:y, Float:center_x, Float:center_y, Float:radius, Float:angle)
{
	x = radius * cos(angle) + center_x;
	y = radius * sin(angle) + center_y;
	return 1;
}

// For debugging: free memory, time and frames per second
public FUNC_BaseInfoPrint()
{
	new heap_label, time_label, rate_label;
	new text[32];
	heap_label = create_line("", 20, 80, 16, 0);
	time_label = create_line("", 20, 100, 16, 0);
	rate_label = create_line("", 20, 120, 16, 0);
	for(;;) {
		sprintf(text, "H = %d", heapspace());
		SetOptionS(heap_label, TAG("UTF8"), text);
		sprintf(text, "T = %d", tickcount());
		SetOptionS(time_label, TAG("UTF8"), text);
		sprintf(text, "F = %f", FrameRateF());
		SetOptionS(rate_label, TAG("UTF8"), text);
		sleep;
	}
}
