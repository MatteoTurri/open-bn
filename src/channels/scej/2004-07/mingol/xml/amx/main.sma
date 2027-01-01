// 2004-07/mingol/xml/amx/main.bnx: Small 1.8.4, sc -d1 -t0 -\ -C+ -P+ -;+ KIT=5
// The golf games, as holes of a course: flags, a ball, a caption, and a character that speaks

#include <bn>
/* @files 1 */
#include "golf_bg.inc"
/* @files 1 */
#include "golf.inc"

// The number of an entry, argument "LnkNum" too
const ENTRY_INFO = 1;
const ENTRY_KAISETSU = 2;
const ENTRY_GENBA = 3;
const ENTRY_NEWS = 4;
const ENTRY_MAX = 5;

const SPRITE_LOGO = 0;
const SPRITE_KEYS = 1;
const SPRITE_INFO1 = 2;
const SPRITE_INFO3 = 4;
const SPRITE_BALL1 = 5;
const SPRITE_BALL3 = 7;
const SPRITE_FLAG1 = 8; // three of each flag, moving
const SPRITE_FLAG1_LAST = 10;
const SPRITE_FLAG2 = 11;
const SPRITE_FLAG2_LAST = 13;
const SPRITE_FLAG3 = 14;
const SPRITE_FLAG3_LAST = 16;
const SPRITE_FLAG1_STILL = 17;
const SPRITE_FLAG2_STILL = 18;
const SPRITE_FLAG3_STILL = 19;
const SPRITE_CAPTION1 = 20;
const SPRITE_CAPTION2 = 21;
const SPRITE_CAPTION3 = 22;
const SPRITE_SUZUKI1 = 23;
const SPRITE_SUZUKI2 = 24; // speaking
const SPRITE_BACK = 25;
const SPRITE_MAX = 26;

new g_sprite_images[SPRITE_MAX][] = { // the IMG elements
	"scej_image", "key_info", "info0_image", "info1_image", "info2_image", "ball-anim1", "ball-anim2",
	"ball-anim3", "flag1-001", "flag1-002", "flag1-003", "flag2-001", "flag2-002", "flag2-003", "flag3-001",
	"flag3-002", "flag3-003", "flag1-default", "flag2-default", "flag3-default", "moji1", "moji2", "moji3",
	"suzuki1_image", "suzuki2_image", "bg_image"
};
new Float:g_sprite_pos[SPRITE_MAX][3] = {
	{96.0, 80.5, 1.0},
	{163.5, 369.0, 1.0},
	{55.0, 358.0, 1.0},
	{55.0, 358.0, 1.0},
	{55.0, 358.0, 1.0},
	{170.0, 312.0, 1.0},
	{170.0, 312.0, 1.0},
	{170.0, 312.0, 1.0},
	{180.5, 285.0, 1.0},
	{180.5, 285.0, 1.0},
	{180.5, 285.0, 1.0},
	{334.0, 317.0, 1.0},
	{334.0, 317.0, 1.0},
	{334.0, 317.0, 1.0},
	{504.0, 229.0, 1.0},
	{504.0, 229.0, 1.0},
	{504.0, 229.0, 1.0},
	{150.0, 237.0, 1.0},
	{357.0, 271.0, 1.0},
	{502.0, 181.0, 1.0},
	{218.0, 278.0, 1.0},
	{382.0, 311.0, 1.0},
	{539.0, 220.0, 1.0},
	{533.0, 348.0, 1.0},
	{533.0, 348.0, 1.0},
	{320.0, 224.0, 1.0}
};
new g_entry = ENTRY_INFO; // ENTRY_*
new g_last_entry;
new Float:g_fade_time = 400.0; // in ms
new Float:g_bg_fade_time = 1000.0;
new g_leaving;
new g_leave_count = 26; // frames before the end
new g_sprites[SPRITE_MAX];
new g_links[ENTRY_MAX][64];

// The LINK element of each entry
/* @line 142 */
init_links()
{
	g_links[ENTRY_INFO] = "info";
	g_links[ENTRY_KAISETSU] = "kaisetsu";
	g_links[ENTRY_GENBA] = "genba";
	g_links[ENTRY_NEWS] = "news";
}

/* @line 153 */
main()
{
	new chosen;
	new msg, a, b, c;
	new key;
	new url[64];
	new unused[8];
	new texture;
	new size[2];
	new unused2;
	new unused3[2];
	new unused4[32];
	new me = Self();

	new bg;

	// The window behind the page
	load_bg("bg");


	bg = wndGetScene(WND_BG);
	connect_bg(bg);


	new root = CreateNull(me);
	SetPos(root, 0.0, 0.0, 0.0, 0);
	SetScale(root, 1.0, 1.0, 1.0);

	// The usual camera
	new camera = Camera(0);
	SetPos(camera, 0.0, 0.0, 300.0, 0);
	LookAt(camera, Scene(0), 0.0, 0.0, 0.0, 0, 0.0, 0.0, 0.0);

	// The page we come from
	new link_num[16];
	if(GetArg("LnkNum", link_num, 16)) {
		g_entry = atoi(link_num);
		printf("state_pos=%d\n", _:g_entry);
	}


	init_links();







	bg = wndGetScene(WND_BG);
	SendMessage(bg, TAG("BGSC"), TAG("ON"), 0, 0, 0); // its color appears


	for(new i; i <= SPRITE_BACK; i++) {
		g_sprites[i] = CreatePlane(Disp2D(0));
		if(!load_texture(texture, g_sprite_images[i], size[0], size[1], 3))
		{
			open_error_page();
			return;
		}
		SetTexture(g_sprites[i], texture, 0);
		SetLocalScale(g_sprites[i], float(size[0]), float(size[1]), 1.0);
		SetPos(g_sprites[i], g_sprite_pos[i][0], g_sprite_pos[i][1], g_sprite_pos[i][2], 0);
		SetScale(g_sprites[i], 1.0, 1.0, 1.0);
		SetColor(g_sprites[i], 1.0, 1.0, 1.0, 0.0);
	}

	AttachScript(g_sprites[SPRITE_LOGO], "anim_ScejObjects", "", ""); // it turns by itself


	// In front of the back
	SetOptionF(g_sprites[SPRITE_SUZUKI1], TAG("ZOFS"), 2.0);
	SetOptionF(g_sprites[SPRITE_SUZUKI2], TAG("ZOFS"), 3.0);

	// These are always there
	AnimColor(g_sprites[SPRITE_BACK], 1.0, 1.0, 1.0, 1.0, g_fade_time, 0.0, ANIM_FUNC_LINEAR);
	AnimColor(g_sprites[SPRITE_KEYS], 1.0, 1.0, 1.0, 1.0, g_fade_time, 0.0, ANIM_FUNC_LINEAR);
	AnimColor(g_sprites[SPRITE_LOGO], 1.0, 1.0, 1.0, 1.0, g_fade_time, 0.0, ANIM_FUNC_LINEAR);
	AnimColor(g_sprites[SPRITE_SUZUKI1], 1.0, 1.0, 1.0, 1.0, g_fade_time, 0.0, ANIM_FUNC_LINEAR);





	SetSystemParam(SYS_PADHELP, PADHELP_CIRCLE | PADHELP_CROSS);

	for(;;)
	{
		// The fades have to end
		if(g_leaving == 1) {
			g_leave_count = g_leave_count - 1;
			if(g_leave_count < 0)
			{
				Destroy(Self());
				for(;;) { sleep; }

			}
			sleep;
			continue;
		}

		draw_sprites();

		// The pad
		key = get_key();
		g_last_entry = g_entry;


		switch(key) {
			case KEY_LEFT: { if(ENTRY_INFO != g_entry) { g_entry--; } }
			case KEY_RIGHT: { if(ENTRY_NEWS != g_entry) { g_entry++; } }
		}


		if(key == KEY_CIRCLE) {
			chosen = g_entry;
		}


		// Out of the channel
		if(key == KEY_CROSS)
		{
			sndSePlay(SE_CANCEL);
			fade_out_all();

			g_leaving = 1;


			SendMessage(bg, TAG("BGSC"), TAG("EXIT"), floatround(g_bg_fade_time, 0), 0, 0); // it opens the top menu
		}

		// Another entry
		if(g_entry != g_last_entry)
		{


			sndSePlay(SE_CURSOR);
			SetSystemParam(SYS_PADHELP, PADHELP_CIRCLE | PADHELP_CROSS);
		}

		while(RecvMessage(msg, a, b, c)) { // throw away the messages
		}
		if(0 != chosen)
		{
			if(get_tag_attr("LINK", g_links[chosen], "href", url, 64))
			{
				sndSePlay(SE_OPEN);




				for(new i = 25; i <= 4; i++) { // never reached: 25 is over 4 from the start
					AnimColor(g_sprites[i], 1.0, 1.0, 1.0, 0.0, g_fade_time, 0.0, ANIM_FUNC_LINEAR);
				}
				xmlLoadStart(url, _, _, XMLLOAD_MAIN);
				wait_xml_load();
				Destroy(Self());
				return;
			}



			chosen = 0;
		}


		sleep;
	}

	return;
}

/* @line 328 */
fade_out_all()
{
	for(new i; i <= SPRITE_BACK; i++) {
		AnimColor(g_sprites[i], 0.0, 0.0, 0.0, 0.0, g_fade_time, 0.0, ANIM_FUNC_LINEAR);
	}
}

// All that depends on the entry
/* @line 338 */
hide_sprites()
{
	for(new i = SPRITE_INFO1; i <= SPRITE_CAPTION3; i++) {
		SetColor(g_sprites[i], 0.0, 0.0, 0.0, 0.0);
	}
}

/* @line 348 */
draw_sprites()
{
	draw_suzuki();

	hide_sprites();
	draw_flags();
	draw_captions();

	if(g_entry == ENTRY_INFO) {
		draw_info();
	} else {
		draw_moving_flag();
		draw_ball();
	}
}

/* @line 367 */
draw_captions()
{
	new current = 2; // no caption

	switch(g_entry) {
		case ENTRY_KAISETSU: { current = SPRITE_CAPTION1; }
		case ENTRY_GENBA: { current = SPRITE_CAPTION2; }
		case ENTRY_NEWS: { current = SPRITE_CAPTION3; }
	}

	for(new i = SPRITE_CAPTION1; i <= SPRITE_CAPTION3; i++) {
		if(i == current) { SetColor(g_sprites[i], 1.0, 1.0, 1.0, 1.0); }
		else { SetColor(g_sprites[i], 1.0, 1.0, 1.0, 0.5); }
	}
}

// It rolls near the flag of the entry
/* @line 386 */
draw_ball()
{
	static Float:places[3][3] = {{170.0, 312.0, 1.0}, {380.0, 334.0, 1.0}, {534.0, 250.0, 1.0}};




	static ball = SPRITE_BALL1;
	static frame;
	static frame_max = 6;

	new place;

	frame++;
	if(frame > frame_max) {
		frame = 0;
		ball++;
		if(ball > SPRITE_BALL3) {
			ball = SPRITE_BALL1;
		}
	}

	switch(g_entry) {
		case ENTRY_KAISETSU: { place = 0; }
		case ENTRY_GENBA: { place = 1; }
		case ENTRY_NEWS: { place = 2; }
	}

	for(new i = SPRITE_BALL1; i <= SPRITE_BALL3; i++) {
		SetPos(g_sprites[i], places[place][0], places[place][1], places[place][2], 0);
		if(i == ball) { SetColor(g_sprites[i], 1.0, 1.0, 1.0, 1.0); }
		else { SetColor(g_sprites[i], 0.0, 0.0, 0.0, 0.0); }
	}
}

// The ones that stand still
/* @line 424 */
draw_flags()
{
	SetColor(g_sprites[SPRITE_FLAG1_STILL], 1.0, 1.0, 1.0, 1.0);
	SetColor(g_sprites[SPRITE_FLAG2_STILL], 1.0, 1.0, 1.0, 1.0);
	SetColor(g_sprites[SPRITE_FLAG3_STILL], 1.0, 1.0, 1.0, 1.0);
}

// In the place of the one of the entry
/* @line 431 */
draw_moving_flag()
{
	static step;
	static frame;
	static frame_max = 6;
	static first;
	static last;

	if(g_entry == ENTRY_KAISETSU) {
		SetColor(g_sprites[SPRITE_FLAG1_STILL], 1.0, 1.0, 1.0, 0.0);
		first = SPRITE_FLAG1;
		last = SPRITE_FLAG1_LAST;
	} else if(g_entry == ENTRY_GENBA) {
		SetColor(g_sprites[SPRITE_FLAG2_STILL], 1.0, 1.0, 1.0, 0.0);
		first = SPRITE_FLAG2;
		last = SPRITE_FLAG2_LAST;
	} else if(g_entry == ENTRY_NEWS) {
		SetColor(g_sprites[SPRITE_FLAG3_STILL], 1.0, 1.0, 1.0, 0.0);
		first = SPRITE_FLAG3;
		last = SPRITE_FLAG3_LAST;
	}

	frame++;
	if(frame > frame_max) {
		frame = 0;
		step++;
		if(step == 3) {
			step = 0;
		}
	}

	for(new i = first; i <= last; i++) {
		if(i == first + step) { SetColor(g_sprites[i], 1.0, 1.0, 1.0, 1.0); }
		else { SetColor(g_sprites[i], 0.0, 0.0, 0.0, 0.0); }

	}
}

/* @line 471 */
draw_info()
{
	static info = SPRITE_INFO1;
	static frame;
	static frame_max = 6;

	frame++;
	if(frame > frame_max) {
		frame = 0;
		info++;
		if(info > SPRITE_INFO3) {
			info = SPRITE_INFO1;
		}
	}

	for(new i = SPRITE_INFO1; i <= SPRITE_INFO3; i++) {
		if(i == info) { SetColor(g_sprites[i], 1.0, 1.0, 1.0, 1.0); }
		else { SetColor(g_sprites[i], 0.0, 0.0, 0.0, 0.0); }
	}
}


// The logo turns around now and then
/* @line 496 */
public anim_ScejObjects()
{
	static turning;
	static wait; // frames
	static wait_max = 480;


	static back; // is the back seen?

	for(;;) {
		if(0 == turning) {
			wait++;
			if(wait > wait_max) {
				turning = 1;
				wait = 0;
			}
		}

		else if(ANIM_DONE == AnimGetState(Self(), ANIM_ROTATE))
		{
			if(0 == back) {
				back = 1;
				AnimRotate(Self(), 0.0, 180 * (g_pi / 180.0), 0.0, 1000.0, 0.0, ANIM_FUNC_LINEAR, 0);
			} else {
				back = 0;
				turning = 0;
				AnimRotate(Self(), 0.0, 360.0 * (g_pi / 180.0), 0.0, 1000.0, 0.0, ANIM_FUNC_LINEAR, 0);
			}
		}


		sleep;
	}
}

// Silent, then speaking
/* @line 534 */
draw_suzuki()
{
	static which;
	static times[2] = {180, 180}; // frames
	static count;

	count++;
	if(count > times[which]) {
		count = 0;
		which++;
		which = which % 2;
	}

	if(0 == which) {
		SetColor(g_sprites[SPRITE_SUZUKI1], 1.0, 1.0, 1.0, 1.0);
		SetColor(g_sprites[SPRITE_SUZUKI2], 1.0, 1.0, 1.0, 0.0);
	} else {
		SetColor(g_sprites[SPRITE_SUZUKI1], 1.0, 1.0, 1.0, 0.0);
		SetColor(g_sprites[SPRITE_SUZUKI2], 1.0, 1.0, 1.0, 1.0);
	}
}
