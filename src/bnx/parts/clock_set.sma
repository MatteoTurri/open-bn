// /opt0/bn/script/parts/clock_set.bnx: Small 2.1.0, sc -d0 -t0 -\ -C+ -P+ -;+ -iinclude
// The date and time setting: left and right pick a field, up and down change it

#include <core>
#include <bn>
#include <float>

#pragma dynamic 1280

#include "wait.inc"

#include "tag.inc"

// The years of the clock
const YEAR_MIN = 2000;
const YEAR_MAX = 2030;

// The step of normalize_date_time
const STEP_NONE = 0; // keeps the year in range
const STEP_UP = 1;   // wraps the year, as the next
const STEP_DOWN = 2;

// The fields of cursor, in display order
const FIELD_DATE1 = 0; // the date
const FIELD_DATE2 = 1;
const FIELD_DATE3 = 2;
const FIELD_HOUR = 3;  // the time
const FIELD_MINUTE = 4;
const FIELD_SECOND = 5;
const FIELD_AM_PM = 6; // a label only

new Float:g_pi = 3.141592;

send_focus(obj, target, z_offset, Float:sharp, Float:extra_w, Float:extra_h, Float:move_time, smoothing, blinking)
{
	if(!obj) {
		return;
	}
	SendMessage(obj, TAG("FOC0"), target, TAG(""), z_offset, sharp); // TAG(""): no class
	SendMessage(obj, TAG("FOC1"), extra_w, extra_h, move_time, smoothing);
	SendMessage(obj, TAG("FOC2"), blinking, 0, 0, 0);
}

#include "misc.inc"

new g_shadow_colors[4] = {0x5F000000, 0x5F000000, 0x5F000000, 0x5F000000}; // the shadow of the labels
public manager; // not read
public focus;
public cursor; // FIELD_*

// The result, all -1 when cancelled
public year;
public month;
public day;
public hour;
public minute;
public second;
new g_field_labels[7];
new g_separator_labels[4];
new g_arrows[2];
new g_arrow_blinks[2]; // frames left of a blink
new g_first_setup; // cannot be cancelled
new Float:g_field_x[3][7] = { // by DATE_* and FIELD_*
	{-80.0, -25.0, 10.0, 50.0, 85.0, 120.0, 150.0},
	{-90.0, -50.0, 0.0, 50.0, 85.0, 120.0, 150.0},
	{-90.0, -50.0, 0.0, 50.0, 85.0, 120.0, 150.0}
};
new Float:g_separator_x[3][4] = {{-45.0, -7.5, 67.5, 102.5}, {-68.0, -29.0, 67.5, 102.5}, {-68.0, -29.0, 67.5, 102.5}};
new g_date_order[3] = {FIELD_DATE1, FIELD_DATE2, FIELD_DATE3}; // the fields of year, month and day
new g_date_notation; // DATE_*
new g_time_12h;

main()
{
	g_first_setup = 0;
	new value[4];
	if(GetArg("ps2init", value, 4)) { // set at the first setup
		if(atoi(value) == 1) {
			g_first_setup = 1;
		}
	}

	g_date_notation = GetSystemParam(SYS_DATE_NOTATION);
	g_time_12h = GetSystemParam(SYS_TIME_NOTATION);
	switch(g_date_notation) {
		case DATE_YYYYMMDD: {
			g_date_order = {FIELD_DATE1, FIELD_DATE2, FIELD_DATE3};
		}
		case DATE_MMDDYYYY: {
			g_date_order = {FIELD_DATE3, FIELD_DATE1, FIELD_DATE2};
		}
		case DATE_DDMMYYYY: {
			g_date_order = {FIELD_DATE3, FIELD_DATE2, FIELD_DATE1};
		}
	}

	// The numbers and AM or PM
	for(new i; i < 7; i++) {
		g_field_labels[i] = CreateLabelShadow(Self());
		SetOptionP(g_field_labels[i], TAG("SCL4"), g_shadow_colors, 4);
		SetOptionI(g_field_labels[i], TAG("SX64"), 2 * 64);
		SetOptionI(g_field_labels[i], TAG("SY64"), 2 * 64);
		SetPos(g_field_labels[i], g_field_x[g_date_notation][i], 0.0, 0.0, 0);
		SetColor(g_field_labels[i], 0.215, 0.708, 0.999, 0.0);
		SetOptionI(g_field_labels[i], TAG("ALPH"), BLEND_ADD);
		SetOptionI(g_field_labels[i], TAG("HALN"), ALIGN_CENTER);
		SetOptionI(g_field_labels[i], TAG("VALN"), ALIGN_CENTER);
		SetOptionI(g_field_labels[i], TAG("FSIZ"), i == FIELD_AM_PM ? 12 : 15);
	}

	// The separators
	for(new i; i < 4; i++) {
		g_separator_labels[i] = CreateLabelShadow(Self());
		static separators[4][1] = {"/", "/", ":", ":"};
		SetOptionP(g_separator_labels[i], TAG("SCL4"), g_shadow_colors, 4);
		SetOptionI(g_separator_labels[i], TAG("SX64"), 2 * 64);
		SetOptionI(g_separator_labels[i], TAG("SY64"), 2 * 64);
		SetPos(g_separator_labels[i], g_separator_x[g_date_notation][i], 0.0, 0.0, 0);
		SetColor(g_separator_labels[i], 0.7843, 0.7843, 0.7843, 0.0);
		SetOptionI(g_separator_labels[i], TAG("ALPH"), BLEND_ADD);
		SetOptionI(g_separator_labels[i], TAG("HALN"), ALIGN_CENTER);
		SetOptionI(g_separator_labels[i], TAG("VALN"), ALIGN_CENTER);
		SetOptionI(g_separator_labels[i], TAG("FSIZ"), 15);
		SetOptionS(g_separator_labels[i], TAG("UTF8"), separators[i]);
	}

	normalize_date_time(STEP_NONE);
	send_label_focus2(focus, g_field_labels[cursor], 0, 0.5, 60.0, 60.0, 150.0, 1, 1);
	show_date_time();
	show_pad_help();
	update_arrows();

	// Fade in
	fade_fields(1.0, 400.0, 0.0);
	wait_ms(400);
	for(;;) {
		{
			new repeated;
			new pressed;
			PadState(_, pressed, _, repeated, -1);

			// Left and right pick the field
			if(repeated & PAD_LEFT && cursor - 1 >= 0) {
				cursor--;
				sndSePlay(SE_CURSOR);
				send_label_focus2(focus, g_field_labels[cursor], 0, 0.5, 60.0, 60.0, 150.0, 1, 1);
				show_date_time();
				update_arrows();
			} else if(repeated & PAD_RIGHT && cursor + 1 < FIELD_AM_PM) {
				cursor++;
				sndSePlay(SE_CURSOR);
				send_label_focus2(focus, g_field_labels[cursor], 0, 0.5, 60.0, 60.0, 150.0, 1, 1);
				show_date_time();
				update_arrows();
			} else if(repeated & PAD_UP) { // change the field
				increase_field();
				blink_arrow(0);
			} else if(repeated & PAD_DOWN) {
				decrease_field();
				blink_arrow(1);
			}
			if(pressed & PAD_CIRCLE) {
				sndSePlay(SE_DECIDE);
				send_focus(focus, 0, 0, 0.5, 60.0, 60.0, 150.0, 1, 1);
				break;
			}

			if(!g_first_setup) {
				if(pressed & PAD_CROSS) {
					year = -1;
					month = -1;
					day = -1;
					hour = -1;
					minute = -1;
					second = -1;
					sndSePlay(SE_CANCEL);
					send_focus(focus, 0, 0, 0.5, 60.0, 60.0, 150.0, 1, 1);
					break;
				}
			}
		}

		update_arrow_blinks();
		sleep;
	}

	// Fade out
	fade_fields(0.0, 300.0, 0.0);
	fade_out_arrows();
	return;
}

// Fades the numbers and the separators
fade_fields(Float:alpha, Float:duration, Float:delay)
{
	for(new i; i < 7; i++) {
		AnimColor(g_field_labels[i], 0.215, 0.708, 0.999, alpha, duration, delay, ANIM_FUNC_LINEAR);
	}
	for(new i; i < 4; i++) {
		AnimColor(g_separator_labels[i], 0.7843, 0.7843, 0.7843, alpha, duration, delay, ANIM_FUNC_LINEAR);
	}
}

// Writes the date and time into their labels
show_date_time()
{
	new text[8];

	sprintf(text, "%04d", year);
	SetOptionS(g_field_labels[g_date_order[0]], TAG("UTF8"), text);
	sprintf(text, "%02d", month);
	SetOptionS(g_field_labels[g_date_order[1]], TAG("UTF8"), text);
	sprintf(text, "%02d", day);
	SetOptionS(g_field_labels[g_date_order[2]], TAG("UTF8"), text);
	if(g_time_12h) {
		sprintf(text, "%02d", (hour - 1) % 12 + 1); // 0 and 12 show as 12
	} else {
		sprintf(text, "%02d", hour);
	}
	SetOptionS(g_field_labels[FIELD_HOUR], TAG("UTF8"), text);
	sprintf(text, "%02d", minute);
	SetOptionS(g_field_labels[FIELD_MINUTE], TAG("UTF8"), text);
	sprintf(text, "%02d", second);
	SetOptionS(g_field_labels[FIELD_SECOND], TAG("UTF8"), text);
	if(g_time_12h) {
		if(hour >= 12 && hour < 24) {
			sprintf(text, "PM");
		} else {
			sprintf(text, "AM");
		}
	} else {
		sprintf(text, "");
	}
	SetOptionS(g_field_labels[FIELD_AM_PM], TAG("UTF8"), text);
}

new Float:g_arrow_dx[6]; // always 0
new Float:g_arrow_y[2] = {-14.0, 14.0}; // above and below

// Brings every field back into its range
normalize_date_time(step)
{
	if(second > 59) {
		minute++;
		second = 0;
	} else if(second < 0) {
		minute--;
		second = 59;
	}
	if(minute > 59) {
		hour++;
		minute = 0;
	} else if(minute < 0) {
		hour--;
		minute = 59;
	}
	if(hour > 23) { // the day stays the same
		hour = 0;
	} else if(hour < 0) {
		hour = 23;
	}

	// NOTE: bug: month 13 and 0 count 30 days, losing the 31st
	if(day > get_days_in_month()) {
		if(cursor != g_date_order[2]) {
			day = get_days_in_month();
		} else { // the day itself has moved: wrap it
			day = 1;
		}
	} else if(day < 1) {
		day = get_days_in_month();
	}
	if(month > 12) {
		month = 1;
	} else if(month < 1) {
		month = 12;
	}
	switch(step) {
		case STEP_NONE: {
			if(year > YEAR_MAX) {
				year = YEAR_MAX;
			} else if(year < YEAR_MIN) {
				year = YEAR_MIN;
			}
		}
		case STEP_UP, STEP_DOWN: {
			if(year > YEAR_MAX) {
				year = YEAR_MIN;
			} else if(year < YEAR_MIN) {
				year = YEAR_MAX;
			}
		}
	}

	// Not before 1 January 2000, 0:00 in Japan
	if(year == YEAR_MIN && month == 1 && day == 1) {
		new minutes = hour * 60 + minute;
		new earliest = GetSystemParam(SYS_TIME_ZONE) - 540; // in minutes; Japan is 540
		if(minutes - earliest < 0) {
			switch(step) {
				case STEP_NONE, STEP_UP: {
					hour = earliest / 60;
					if(earliest % 60) {
						minute = earliest % 60;
					}
				}
				case STEP_DOWN: {
					hour = 23;
				}
			}
		}
	}

	// Again, with the final month and year
	if(day > get_days_in_month()) {
		day = get_days_in_month();
	}
}

is_leap_year()
{
	if(0 == year % 400) {
		return 1;
	}
	if(0 == year % 4 && 0 != year % 100) {
		return 1;
	}
	return 0;
}

get_days_in_month()
{
	if(month == 2) {
		if(is_leap_year()) {
			return 29;
		} else {
			return 28;
		}
	} else if(month <= 7) { // January to July
		if(0 == month % 2) {
			return 30;
		} else {
			return 31;
		}
	} else { // August to December
		if(0 == month % 2) {
			return 31;
		}
		return 30;
	}

	return 0; // never reached
}

// Adds delta to the date field in that position
add_to_date(field, delta)
{
	switch(g_date_notation) {
		case DATE_YYYYMMDD: {
			switch(field) {
				case FIELD_DATE1: {
					year = year + delta;
				}
				case FIELD_DATE2: {
					month = month + delta;
				}
				case FIELD_DATE3: {
					day = day + delta;
				}
			}
		}
		case DATE_MMDDYYYY: {
			switch(field) {
				case FIELD_DATE1: {
					month = month + delta;
				}
				case FIELD_DATE2: {
					day = day + delta;
				}
				case FIELD_DATE3: {
					year = year + delta;
				}
			}
		}
		case DATE_DDMMYYYY: {
			switch(field) {
				case FIELD_DATE1: {
					day = day + delta;
				}
				case FIELD_DATE2: {
					month = month + delta;
				}
				case FIELD_DATE3: {
					year = year + delta;
				}
			}
		}
	}
}

// Moves the field under the cursor one up
increase_field()
{
	new old_year = year;
	new old_month = month;
	new old_day = day;
	new old_hour = hour;
	new old_minute = minute;
	new old_second = second;

	switch(cursor) {
		case FIELD_DATE1 .. FIELD_DATE3: {
			add_to_date(cursor, 1);
		}
		case FIELD_HOUR: {
			hour++;
		}
		case FIELD_MINUTE: {
			minute++;
		}
		case FIELD_SECOND: {
			second++;
		}
	}

	normalize_date_time(STEP_UP);
	show_date_time();

	// A sound if anything has changed
	if(old_year != year || old_month != month || old_day != day || old_hour != hour || old_minute != minute
			|| old_second != second) {
		sndSePlay(SE_CURSOR);
	}
}

decrease_field()
{
	new old_year = year;
	new old_month = month;
	new old_day = day;
	new old_hour = hour;
	new old_minute = minute;
	new old_second = second;

	switch(cursor) {
		case FIELD_DATE1 .. FIELD_DATE3: {
			add_to_date(cursor, -1);
		}
		case FIELD_HOUR: {
			hour--;
		}
		case FIELD_MINUTE: {
			minute--;
		}
		case FIELD_SECOND: {
			second--;
		}
	}

	normalize_date_time(STEP_DOWN);
	show_date_time();

	// A sound if anything has changed
	if(old_year != year || old_month != month || old_day != day || old_hour != hour || old_minute != minute
			|| old_second != second) {
		sndSePlay(SE_CURSOR);
	}
}

show_pad_help()
{
	new buttons;
	buttons = buttons | PADHELP_CIRCLE;
	if(!g_first_setup) {
		buttons = buttons | PADHELP_CROSS;
	}
	SetSystemParam(SYS_PADHELP, buttons);
}

// Moves the arrows to the field under the cursor
update_arrows()
{
	if(!g_arrows[0]) { // created at the first call
		g_arrows[0] = CreatePlane(Self());
		SetPos(g_arrows[0], g_field_x[g_date_notation][cursor] + g_arrow_dx[cursor], g_arrow_y[0], 0.0, 0);
		SetScale(g_arrows[0], 17.0, 8.0, 1.0);
		SetColor(g_arrows[0], 1.0, 1.0, 1.0, 0.0);
		SetRot(g_arrows[0], 0.0, 0.0, g_pi, 0, 0); // upside down
		SetTexture(g_arrows[0], imgGetResource(RES_SPIN), 0, -1);
	}

	if(!g_arrows[1]) {
		g_arrows[1] = CreatePlane(Self());
		SetPos(g_arrows[1], g_field_x[g_date_notation][cursor] + g_arrow_dx[cursor], g_arrow_y[1], 0.0, 0);
		SetScale(g_arrows[1], 17.0, 8.0, 1.0);
		SetColor(g_arrows[1], 1.0, 1.0, 1.0, 0.0);
		SetTexture(g_arrows[1], imgGetResource(RES_SPIN), 0, -1);
	}

	// Slide them to the field
	AnimMoveLine(g_arrows[0], g_field_x[g_date_notation][cursor] + g_arrow_dx[cursor], g_arrow_y[0], 0.0, 100.0, 0.0,
			ANIM_FUNC_LINEAR);
	AnimMoveLine(g_arrows[1], g_field_x[g_date_notation][cursor] + g_arrow_dx[cursor], g_arrow_y[1], 0.0, 100.0, 0.0,
			ANIM_FUNC_LINEAR);
	AnimColor(g_arrows[0], 1.0, 1.0, 1.0, 1.0, 1000.0, 0.0, ANIM_FUNC_LINEAR);
	AnimColor(g_arrows[1], 1.0, 1.0, 1.0, 1.0, 1000.0, 0.0, ANIM_FUNC_LINEAR);
}

fade_out_arrows()
{
	if(g_arrows[0]) {
		AnimColor(g_arrows[0], 1.0, 1.0, 1.0, 0.0, 300.0, 0.0, ANIM_FUNC_LINEAR);
	}
	if(g_arrows[1]) {
		AnimColor(g_arrows[1], 1.0, 1.0, 1.0, 0.0, 300.0, 0.0, ANIM_FUNC_LINEAR);
	}
}

// Blinks an arrow: 0 up, 1 down
blink_arrow(index)
{
	if(!g_arrow_blinks[index]) {
		index = clamp(index, 0, 1);
		g_arrow_blinks[index] = ms_to_frames(100) * 2; // out and back in
		AnimColor(g_arrows[index], 1.0, 1.0, 1.0, 0.0, float(100), 0.0, ANIM_FUNC_LINEAR);
	}
}

update_arrow_blinks()
{
	for(new i; i < 2; i++) {
		if(g_arrows[i] && g_arrow_blinks[i]) {
			g_arrow_blinks[i]--;
			if(g_arrow_blinks[i] == ms_to_frames(100)) {
				AnimColor(g_arrows[i], 1.0, 1.0, 1.0, 1.0, float(100), 0.0, ANIM_FUNC_LINEAR);
			}
		}
	}
}
