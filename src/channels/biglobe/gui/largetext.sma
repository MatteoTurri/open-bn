// gui/largetext.bnx: Small 1.8.4, sc -d1 -t0 -\ -C+ -P+ -;+ KIT=5
// A long text: the TEXT elements of a group, one under the other

#include <bn>
#pragma dynamic 512

const PARAGRAPH_MAX = 128;

public manager; // the script that started this one
new g_root;
new g_boxes[PARAGRAPH_MAX];
new Float:g_tops[PARAGRAPH_MAX]; // of each paragraph
new g_group[128];
new g_count;
new g_done; // paragraphs laid out
new g_first;
new g_limit = -1;
public Float:width = 400.0;
public Float:height = 250.0;
public Float:meta_alpha = 1.0; // of all of it
new g_text[2048];
new g_decoded[2048];
new g_chars[512]; // unpacked
new g_out[512];
public silent = 1; // not read
public wh_w; // not used, as the next
public wh_h;
public Float:roll_w; // how far it is scrolled
public Float:roll_h;
new g_waiting; // for the layout of one

#include "common.inc"

/* @line 58 */
public main()
{
	new rect[5];
	new n;

	new text[256];
	new Float:value;
	GetArg("wid", text, 256); value = atof(text); // size of the window
	if(value > 100.0) {
		width = value;
	}
	GetArg("hei", text, 256); value = atof(text);
	if(value > 100.0) {
		height = value;
	}
	GetArg("ofs", text, 256); n = atoi(text); // first paragraph
	if(n >= 0) {
		g_first = n;
	} else {
		g_first = 0;
	}

	GetArg("group", g_group, 128);
	g_count = count_group_tags("TEXT", g_group);
	// How many at most
	GetArg("limit", text, 256); n = atoi(text);
	if(n <= 0) {
		g_limit = -1;
	} else {
		g_limit = n;
		if(g_count > g_first + n)
		{
			g_count = g_limit;
		} else {
			g_count = g_count - g_first;
		}
	}
	printf("@@@@ paragraph expands %d to %d(%d)\n", g_first + 1, g_first + g_count, g_count);



	g_done = 0;
	g_waiting = 0;
	g_tops[0] = 0.0;

	// Parent of the paragraphs, not seen
	g_root = CreatePlane(Self());
	SetPos(g_root, 0.0, 0.0, 0.0, 0);
	SetLocalScale(g_root, 1.0, 1.0, 1.0);
	SetColor(g_root, 0.0, 0.0, 0.0, 0.0);
	SetOptionI(g_root, TAG("ALPH"), BLEND_SUB);
	SetOptionI(g_root, TAG("ZSRT"), 2); // as ZSORT_NONE
	SetOptionF(g_root, TAG("ZOFS"), 0.0);
	SetOptionI(g_root, TAG("FDEG"), 1);


	read_until(TAG("FRST"));

	for(;;)
	{
		if(!g_waiting) { // the next paragraph
			if(g_done < g_count)
			{
				g_boxes[g_done] = CreateTextbox(g_root);
				SetColor(g_boxes[g_done], 1.0, 1.0, 1.0, 0.0);
				SetPos(g_boxes[g_done], roll_w, roll_h + g_tops[g_done], 0.0, 0);

				SetOptionI(g_boxes[g_done], TAG("ZSRT"), 1); // as ZSORT_NONE
				SetOptionI(g_boxes[g_done], TAG("HALN"), ALIGN_LEFT);
				SetOptionI(g_boxes[g_done], TAG("VALN"), ALIGN_BASELINE);
				SetOptionI(g_boxes[g_done], TAG("TW64"), floatround(64.0 * width, 0));
				SetOptionI(g_boxes[g_done], TAG("TH64"), floatround(64.0 * height, 0));
				SetOptionI(g_boxes[g_done], TAG("LS64"), 4 * 64);
				SetOptionI(g_boxes[g_done], TAG("FSIZ"), 15);

				get_group_tag_attr("TEXT", g_group, g_first + g_done, "value", g_text, 2048);



				decode_text();
				SetOptionS(g_boxes[g_done], TAG("UTF8"), g_decoded);
				g_waiting = 1;
				printf("@@@@ LargeText #%d begin.\n", g_first + 1 + g_done);
			}
		} else {
			GetOptionP(g_boxes[g_done], TAG("RECT"), rect, 5);
			if(rect[0]) // laid out: the next one goes under it
			{
				g_tops[g_done + 1] = 4.0 + (g_tops[g_done] + rect[4] / 64.0); // 4 pixels between them

				fade_paragraph(g_boxes[g_done], g_done, 500.0);

				printf("@@@@ LargeText #%d end.\n", g_first + 1 + g_done);
				g_done++;
				g_waiting = 0;
			}
		}

		new msg, Float:a, Float:b;
		while(RecvMessage(msg, a, b)) {
			if(msg == TAG("FADE")) {
				meta_alpha = a;
				fade(b);
			}
			else if(msg == TAG("RSET")) { // scrolls to there; never sent
				roll_w = a;
				roll_h = b;
				for(n = 0; n < g_done; n++) {
					AnimMoveLine(g_boxes[n], roll_w, roll_h + g_tops[n], 0.0, 60.0, 0.0, ANIM_FUNC_LINEAR);
				}




				fade(60.0);
			}
			else if(msg == TAG("ROLL")) { // scrolls by that much; never sent
				roll_w = roll_w + a;
				roll_h = roll_h + b;

				for(n = 0; n < g_done; n++) {
					AnimMoveLine(g_boxes[n], roll_w, roll_h + g_tops[n], 0.0, 60.0, 0.0, ANIM_FUNC_LINEAR);
				}




				fade(60.0);
			}
			else if(msg == TAG("RPRG")) { // scrolls to a paragraph; never sent
				roll_w = 0.0;
				roll_h = -g_tops[a];
				for(n = 0; n < g_done; n++) {
					AnimMoveLine(g_boxes[n], roll_w, roll_h + g_tops[n], 0.0, 60.0, 0.0, ANIM_FUNC_LINEAR);
				}
			}




			else if(msg == TAG("YSIZ")) { // height of all of it, 0 while it is not known
				if(g_done != g_count)
				{
					SendMessage(manager, TAG("YSIZ"), 0, 0, 0, 0);
				} else {
					SendMessage(manager, TAG("YSIZ"), g_tops[g_count], 0, 0, 0);
				}
			}
		}

		sleep;
	}
}

// Only those entirely in the window are shown
/* @line 212 */
fade_paragraph(box, index, Float:duration)
{
	new Float:r, Float:g, Float:b, Float:a;
	new Float:top, Float:bottom;

	GetColor(box, r, g, b, a);
	a = meta_alpha;
	top = roll_h + g_tops[index];
	bottom = roll_h + g_tops[index + 1];
	if(top < 0 || bottom >= height) {
		a = 0.0;
	}
	AnimColor(box, r, g, b, a, duration, 0.0, ANIM_FUNC_LINEAR);
}

/* @line 227 */
fade(Float:duration)
{
	new i;

	for(i = 0; i < g_done; i++) {
		fade_paragraph(g_boxes[i], i, duration);
	}
}

/* @line 236 */
hex_digit(c)
{
	if(c >= '0' && c <= '9') {
		return c - '0';
	}
	if(c >= 'a' && c <= 'f') {
		return c - 'a' + 10;
	}
	if(c >= 'A' && c <= 'F') {
		return c - 'A' + 10;
	}
	return 0;
}

// "%41" is a character: g_text into g_decoded
/* @line 250 */
decode_text()
{
	new i, len, c;

	len = 0;
	strunpack(g_chars, g_text);
	for(i = 0; i < strlen(g_chars); i++) {
		c = g_chars[i];
		if(c == '%') {
			c = hex_digit(g_chars[i + 1]) * 16 + hex_digit(g_chars[i + 2]);
			i = i + 2; // the two digits
		}
		g_out[len++] = c;
	}
	g_out[len] = 0;
	strpack(g_decoded, g_out);
}
