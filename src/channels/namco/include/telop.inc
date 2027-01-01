// The text that runs over the page

#if defined _telop_included
	#endinput
#endif
#define _telop_included

// -1 when it is not one
/* @line 11 */
stock hex_digit(ch)
{
	new digit = -1;
	if(ch >= 'a') { ch = ch & 0x5F; } // to upper case
	if('0' <= ch && ch <= '9') { digit = ch - '0'; }
	else if('A' <= ch && ch <= 'F') { digit = ch - 'A' + 10; }
	return digit;
}

// "#rrggbbaa", where an alpha of 80 is 1.0; 0 when it is not one
/* @line 23 */
stock parse_color(text[], &Float:red, &Float:green, &Float:blue, &Float:alpha)
{
	new high, low;
	if('#' != text{0} || 9 != strlen(text)) { return 0; }
	high = hex_digit(text{1}); low = hex_digit(text{2});
	if(high < 0 || low < 0) { return 0; }
	red = ((high << 4) + low) / 255.0;
	high = hex_digit(text{3}); low = hex_digit(text{4});
	if(high < 0 || low < 0) { return 0; }
	green = ((high << 4) + low) / 255.0;
	high = hex_digit(text{5}); low = hex_digit(text{6});
	if(high < 0 || low < 0) { return 0; }
	blue = ((high << 4) + low) / 255.0;
	high = hex_digit(text{7}); low = hex_digit(text{8});
	if(high < 0 || low < 0) { return 0; }
	alpha = ((high << 4) + low) / 128.0;

	return 1;
}

/* @line 46 */
stock read_telop_attrs(node, &Float:x_in, &Float:x_out, &Float:y, &Float:z, &Float:z_offset, &Float:w, &Float:h, &size)
{
	new text[64];

	if(domGetData(node, "XI", text, 64)) { x_in = atof(text); }
	if(domGetData(node, "XO", text, 64)) { x_out = atof(text); }
	if(domGetData(node, "Y", text, 64)) { y = atof(text); }
	if(domGetData(node, "Z", text, 64)) { z = atof(text); }
	if(domGetData(node, "ZO", text, 64)) { z_offset = atof(text); }
	if(domGetData(node, "W", text, 64)) { w = atof(text); }
	if(domGetData(node, "H", text, 64)) { h = atof(text); }
	if(domGetData(node, "FS", text, 64)) { size = atoi(text); }
}

// The children of a TELOP element: a TEXT runs, or waits when empty; FONT is a color, SET a cookie,
// JUMP goes to the MARK "ref", or with $ to the one that a cookie says
/* @line 63 */
public telop()
{
	new node;
	{
		new id[16];
		GetArg("id", id, 16);
		node = domFindTag(domRoot(), "TELOP", id, 0);
		if(!node) { Abort(Self()); }
	}
	new me = Self();

	new text[256];


	new Float:x_in = 640.0, Float:x_out, Float:y = 224.0, Float:z, Float:z_offset;
	new Float:w = 1.0, Float:h = 1.0, size = 16;
	read_telop_attrs(node, x_in, x_out, y, z, z_offset, w, h, size);

	new Float:time = 5333.33;
	if(domGetData(node, "time", text, 256)) { time = atof(text); }
	new Float:red, Float:green, Float:blue, Float:alpha;
	if(domGetData(node, "color", text, 256)) { parse_color(text, red, green, blue, alpha); }

	node = domFirstChild(node);

	new last;

	new tag[8];



	while(node)
	{
		domGetTagName(node, tag, 8);

		if(0 == strcmp(tag, "TEXT"))
		{
			if(domGetData(node, _, text, 256))
			{

				new label = CreateLabel(me);
				SetOptionS(label, TAG("UTF8"), text);
				SetOptionI(label, TAG("FSIZ"), size);
				SetOptionI(label, TAG("HALN"), ALIGN_LEFT);
				SetOptionI(label, TAG("VALN"), ALIGN_TOP);
				SetOptionI(label, TAG("AP64"), 0);
				SetOptionI(label, TAG("KP64"), 0);
				SetOptionF(label, TAG("ZOFS"), z_offset);
				SetPos(label, x_in, y, z, 0);
				SetColor(label, 0.0, 0.0, 0.0, 0.0);
				SetLocalScale(label, w, h, 1.0);


				new rect[5];
				do {
					sleep;
					GetOptionP(label, TAG("RECT"), rect, 5);
				} while(0 == rect[0]);


				Hide(label);
				while(IsValidObject(last) && AnimGetState(last, ANIM_TIMER)) {
					sleep;
				}
				sleep;
				Show(label);


				new Float:width = float(rect[3]) * w / 64.0;

				new Float:run = time * width / (x_in - x_out);



				new Float:margin = -float(rect[1]) * w / 64.0;
				SetPos(label, x_in + margin, y, z, 0);


				SetColor(label, red, green, blue, alpha);
				AnimTimerManager(label, run, 0.0, ANIM_FUNC_LINEAR);
				AnimMoveLine(label, x_out - width + margin, y, z, time + run, 0.0, ANIM_FUNC_LINEAR);
				TimerDie(label, ms_to_frames(floatround(time + run, 0)));

				last = label;
			}
			else
			{


				new Float:wait = 1.0;
				if(domGetData(node, "wait", text, 256)) { wait = atof(text); }

				new timer = CreateNull(me);

				while(IsValidObject(last) && AnimGetState(last, ANIM_TIMER)) {
					sleep;
				}

				AnimTimerManager(timer, time * wait, 0.0, ANIM_FUNC_LINEAR);
				TimerDie(timer, ms_to_frames(floatround(time * wait, 0)));

				last = timer;
			}
		}


		else if(0 == strcmp(tag, "FONT")) {
			if(domGetData(node, "color", text, 256)) { parse_color(text, red, green, blue, alpha); }
		}
		else if(0 == strcmp(tag, "SET")) {
			if(domGetData(node, "cookie", text, 256)) { SetCookie(text); }
		}
		else if(0 == strcmp(tag, "JUMP")) {
			if(domGetData(node, "ref", text, 256)) {
				if(text{0} == '$')
				{
					new cookie[64];
					copy_substring(cookie, 0, text, 1, -1, 64);
					if(GetCookie(cookie, text, 256)) {
						node = domFindTag(domParent(node), "MARK", text, 0);
					}
				}
				else {
					node = domFindTag(domParent(node), "MARK", text, 0);
				}

				sleep;
			}
		}

		node = domNext(node, "");
	}









	Abort(Self());
}

/* @line 210 */
stock start_telop(obj, id[])
{
	new arg[16];
	sprintf(arg, "id=%s", id);
	AttachScript(obj, "telop", "", arg);
}
