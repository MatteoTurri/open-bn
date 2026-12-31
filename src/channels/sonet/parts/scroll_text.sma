// parts/scroll_text.bnx: Small 1.8.4, sc -d0 -t0 -\ -C+ -P+ -;+ KIT=2
// The text of a piece of news (TEXTAREA elements textarea1, textarea2, ...), split into lines that scroll

#include <bn>
#include "image_manager.inc"
#include "plane.inc"

const LINE_MAX = 32;
const Float:LINE_HEIGHT = 20.0;

new g_arrow_up;
new g_arrow_down;
new g_text_index;
new g_can_up;
new g_can_down;
new g_labels[LINE_MAX];
new g_lines[LINE_MAX][16];
public print_line = 11; // in sight
public max_str_num = 12; // width of a line, in kanji
new g_scroll; // minus the first line in sight, or one more: see g_was_up
new g_line_count;
new g_was_up; // the last move
public font_created; // the first text is laid out

main()
{
	new active;
	create_parts();
	for(;;) {
		new held, pressed, released, repeated;
		PadState(held, pressed, released, repeated);
		new msg, a;
		while(RecvMessage(msg, a)) {
			if(msg == TAG("DRPI") && 0 == active) { // it has the buttons
				active = 1;
				fade_lines(1.0, 100.0);
				fade_arrows(1.0, 100.0);
			} else if(msg == TAG("CHTX") && 0 == active) { // another text
				g_was_up = 0;
				g_scroll = 0;
				g_line_count = 0;
				g_text_index = a;
				load_text();
			}
		}
		if(active == 1) {
			// Up and down, a line at a time
			if(g_line_count > print_line) {
				if(pressed & PAD_UP) {
					if(0 == g_was_up) { g_scroll++; } // from the line at the other end
					g_was_up = 1;
					if(g_scroll <= 0) {
						// One goes, one comes
						AnimColor(g_labels[g_scroll * -1 + print_line], 0.0, 0.0, 0.0, 0.0, 100.0, 0.0,
								ANIM_FUNC_LINEAR);
						AnimColor(g_labels[g_scroll * -1], 0.0, 0.0, 0.0, 1.0, 200.0, 100.0, ANIM_FUNC_LINEAR);
						g_scroll++;
						for(new i; i < g_line_count; i++) {
							AnimMoveLine(g_labels[i], -150.0, -LINE_HEIGHT * float(i + g_scroll - 1), 0.0, 50.0,
									0.0, ANIM_FUNC_EXPONENT);
						}
					}
					if(g_scroll <= 0) {
						g_can_up = 1;
						g_can_down = 1;
					} else {
						g_can_up = 0;
						g_can_down = 1;
					}
				} else if(pressed & PAD_DOWN) {
					if(g_was_up == 1) { g_scroll--; }
					g_was_up = 0;
					if(g_scroll - print_line - 1 >= g_line_count * -1) {
						AnimColor(g_labels[g_scroll * -1], 0.0, 0.0, 0.0, 0.0, 100.0, 0.0, ANIM_FUNC_LINEAR);
						AnimColor(g_labels[g_scroll * -1 + print_line], 0.0, 0.0, 0.0, 1.0, 200.0, 100.0,
								ANIM_FUNC_LINEAR);
						g_scroll--;
						for(new i; i < g_line_count; i++) {
							AnimMoveLine(g_labels[i], -150.0, LINE_HEIGHT * -float(i + g_scroll), 0.0, 50.0, 0.0,
									ANIM_FUNC_EXPONENT);
						}
					}
					if(g_scroll - print_line - 1 >= g_line_count * -1) {
						g_can_up = 1;
						g_can_down = 1;
					} else {
						g_can_up = 1;
						g_can_down = 0;
					}
				}
			}

			// Back to the menu
			if(pressed & PAD_CROSS) {
				SendMessage(Scene(0), TAG("DRPO"), 0, 0, 0, 0);
				active = 0;
				fade_arrows(0.3, 100.0);
				fade_lines(0.3, 100.0);
			}
		}
		if(active == 1) { fade_arrows(1.0, 100.0); }
		sleep;
	}
}

create_parts()
{
	g_arrow_up = create_plane(Self(), "arrow_up", 20.0, 0, 0);
	SetPos(g_arrow_up, 90.0, 0.0, 0.02, 0);
	g_arrow_down = create_plane(Self(), "arrow_down", 20.0, 0, 0);
	SetPos(g_arrow_down, 90.0, -150.0, 0.02, 0);

	// A label for each line, hidden
	for(new i; i < LINE_MAX; i++) {
		g_labels[i] = CreateLabel(Self());
		SetPos(g_labels[i], -150.0, -(20 * float(i)), 0.0, 0);
		SetScale(g_labels[i], 0.7, 0.7, 0.7);
		SetColor(g_labels[i], 0.0, 0.0, 0.0, 0.0);
		SetOptionI(g_labels[i], TAG("FONT"), FontID(0));
		SetOptionI(g_labels[i], TAG("HALN"), ALIGN_LEFT);
		SetOptionI(g_labels[i], TAG("FSIZ"), 24);
		SetOptionI(g_labels[i], TAG("ZSRT"), ZSORT_OVERLAY);
	}
}

load_text()
{
	for(new i; i < LINE_MAX; i++) {
		SetPos(g_labels[i], -150.0, -(20 * float(i)), 0.0, 0);
		AnimColor(g_labels[i], 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, ANIM_FUNC_LINEAR);
	}
	new text[256];
	new id[64];
	sprintf(id, "textarea%d", g_text_index + 1);
	new len = xmlGetText("TEXTAREA", id, text, 256); // not read
	g_line_count = split_lines(text);
	for(new i; i < LINE_MAX; i++) { SetOptionS(g_labels[i], TAG("UTF8"), g_lines[i]); }

	// Until the labels are laid out
	for(new i; i < LINE_MAX;) {
		new rect[5];
		GetOptionP(g_labels[i], TAG("RECT"), rect, 5);
		if(rect[0]) {
			i++;
			continue;
		}
		sleep;
	}
	font_created = 1;

	// The first lines
	for(new i; i < print_line; i++) { AnimColor(g_labels[i], 0.0, 0.0, 0.0, 0.3, 0.0, 0.0, ANIM_FUNC_LINEAR); }
	g_scroll = 0;
	if(g_line_count <= print_line) {
		g_can_up = 0;
		g_can_down = 0;
	} else {
		g_can_up = 0;
		g_can_down = 1;
	}
	fade_arrows(0.3, 100.0);
}

fade_arrows(Float:alpha, Float:duration)
{
	if(g_can_up) {
		AnimColor(g_arrow_up, 1.0, 1.0, 1.0, 1.0 * alpha, duration, 0.0, ANIM_FUNC_LINEAR);
	} else {
		AnimColor(g_arrow_up, 1.0, 1.0, 1.0, 0.0, duration, 0.0, ANIM_FUNC_LINEAR);
	}
	if(g_can_down) {
		AnimColor(g_arrow_down, 1.0, 1.0, 1.0, 1.0 * alpha, duration, 0.0, ANIM_FUNC_LINEAR);
	} else {
		AnimColor(g_arrow_down, 1.0, 1.0, 1.0, 0.0, duration, 0.0, ANIM_FUNC_LINEAR);
	}
}

// Those in sight
fade_lines(Float:alpha, Float:duration)
{
	new Float:r, Float:g, Float:b, Float:a;
	for(new i; i < LINE_MAX; i++) {
		GetColor(g_labels[i], r, g, b, a);
		if(0.0 != a) { AnimColor(g_labels[i], 0.0, 0.0, 0.0, 1.0 * alpha, duration, 0.0, ANIM_FUNC_LINEAR); }
	}
}

// Into g_lines; gives how many
split_lines(text[])
{
	new pos, len, line;
	new Float:width;
	pos = 0;
	for(; pos < LINE_MAX; pos++) { g_lines[pos]{0} = 0; }
	pos = 0;
	len = 0;
	for(; 0 != text{pos};) {
		// The line is full
		if(width >= float(max_str_num)) {
			new marks[6][1] = {"。", "、", "」", "）", "｝", "”"}; // not at the start of a line
			new next, keep;
			next = pos;
			keep = 0;
			if(0 != text{next}) {
				for(new i; i < 6; i++) {
					if(text{next} == marks[i]{0} && text{next + 1} == marks[i]{1} && text{next + 2} == marks[i]{2}) {
						keep = 1;
						break;
					}
				}
			}
			if(!keep) {
				g_lines[line]{len} = 0;
				line++;
				len = 0;
				width = 0.0;
			}
		}

		// A new line, or a character of 1 to 3 bytes (UTF-8)
		if(text{pos} == '\n') {
			g_lines[line]{len} = 0;
			line++;
			pos++;
			width = 0.0;
			len = 0;
			if(line >= LINE_MAX) { break; }
		} else {
			if(line >= LINE_MAX) { break; }
			if(text{pos} >= 0 && text{pos} <= 127) {
				g_lines[line]{len} = text{pos};
				pos++;
				len++;
				width = 0.7 + width; // narrower
			} else if(text{pos} >= 207 && text{pos} <= 223) { // NOTE: bug: not from 194, some are lost
				g_lines[line]{len} = text{pos};
				g_lines[line]{len + 1} = text{pos + 1};
				pos = pos + 2;
				len = len + 2;
				width = 1.0 + width;
			} else if(text{pos} >= 224 && text{pos} <= 239) {
				g_lines[line]{len} = text{pos};
				g_lines[line]{len + 1} = text{pos + 1};
				g_lines[line]{len + 2} = text{pos + 2};
				pos = pos + 3;
				len = len + 3;
				width = 1.0 + width;
			} else {
				pos++;
			}
		}
		g_lines[line]{len} = 0;
		if(strlen(text) <= pos) { break; }
	}
	return line + 1;
}
