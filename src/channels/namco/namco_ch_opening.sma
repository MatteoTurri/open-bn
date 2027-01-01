// namco_ch_opening.bnx: Small 2.1.0, sc -d1 -t0 -\ -C+ -P+ -;+ KIT=7
// The opening: the big logo turns and shrinks, then goes to its place in the page

#include <bn>

const CURVE_SLOW_START = 0; // never set
const CURVE_SLOW_END = 16;
const CURVE_SLOW_BOTH = 32;
const CURVE_DOWN = 1; // flag: from 1 to 0, never set

public root; // object of the page

// From 0 to 1, or back
/* @line 26 */
Float:curve(time, total, type)
{
	new Float:value;

	switch(type) {
		case CURVE_SLOW_START: { value = 1.0 + cos((180.0 + 90.0 * time / total) * g_pi / 180.0); }
		case CURVE_SLOW_END: { value = cos((270.0 + 90.0 * time / total) * g_pi / 180.0); }
		case CURVE_SLOW_BOTH: { value = 0.5 + cos((180.0 + 180.0 * time / total) * g_pi / 180.0) / 2.0; }

		case CURVE_SLOW_START | CURVE_DOWN: { value = cos((0.0 + 90.0 * time / total) * g_pi / 180.0); }
		case CURVE_SLOW_END | CURVE_DOWN: { value = 1.0 + cos((90.0 + 90.0 * time / total) * g_pi / 180.0); }
		case CURVE_SLOW_BOTH | CURVE_DOWN: { value = 0.5 + cos((0.0 + 180.0 * time / total) * g_pi / 180.0) / 2.0; }
	}

	return value;
}

/* @line 49 */
public NamcoChDemo()
{
	new value[256];
	new glow;
	const LAYER_MAX = 10;
	new node;
	new spin;
	new layers[LAYER_MAX];
	new covers[2];

	new Float:from_rx = -70.0, Float:to_rx;
	new Float:from_ry, Float:to_ry;
	new Float:from_rz = 360.0, Float:to_rz;
	new Float:from_sx = 4.0, Float:to_sx = 0.5;
	new Float:from_sy = 4.0, Float:to_sy = 0.5;
	new Float:from_sz = 4.0, Float:to_sz = 0.5;

	new total = 200;



	// The logo at the end, and its glow
	if(get_tag_attr("IMG", "logo_fix", "src", value, 256)) {
		imgDecStart(value, 0, 0, -1, 100, 1);
		wait_image_decode();

		imgTrimStart(0, 0, 260, 120);
		wait_image_trim();
		glow = CreatePlane(root);
		SetTexture(glow, imgTexID(), 0);
		SetColor(glow, 1.0, 1.0, 1.0, 0.0);
		SetPos(glow, 320.0, 224.0, 0.0, 0);
		SetScale(glow, 260.0, 120.0, 1.0);
		SetOptionF(glow, TAG("ZOFS"), 1000.0);
		SetOptionI(glow, TAG("ALPH"), BLEND_ADD);

		imgTrimStart(0, 120, 260, 120);
		wait_image_trim();
		SetTexture(Self(), imgTexID(), 0); // this object is the logo
		SetColor(Self(), 1.0, 1.0, 1.0, 0.0);
		SetPos(Self(), 320.0, 224.0, 0.0, 0);
		SetScale(Self(), 260.0, 120.0, 1.0);
		SetOptionF(Self(), TAG("ZOFS"), 1000.0);
		SetOptionI(Self(), TAG("ALPH"), BLEND_ADD);
	}

	node = CreateNull(root);
	SetPos(node, 320.0, 224.0, 0.0, 0);

	spin = CreateNull(node);
	SetPos(spin, 0.0, 0.0, 0.0, 0); // the big logo, which turns
	SetScale(spin, from_sx, from_sy, from_sz);
	SetRot(spin, from_rx * g_pi / 180.0, from_ry * g_pi / 180.0, from_rz * g_pi / 180.0, 0, 0);
	// Ten images of it, one over the other
	if(get_tag_attr("IMG", "logo1", "src", value, 256)) {
		imgDecStart(value, 0, 0, -1, 100, 1);
		wait_image_decode();
		for(new i; i < LAYER_MAX; i++) {
			imgTrimStart(0, i * 220, 540, 220);
			wait_image_trim();

			layers[i] = CreatePlane(spin);
			SetTexture(layers[i], imgTexID(), 0);
			SetColor(layers[i], 1.0, 1.0, 1.0, i < 2 ? 1.0 : 0.0);
			SetPos(layers[i], 0.0, 0.0, i < 2 ? 0.0 : 100.0, 0);
			SetScale(layers[i], float(imgTexWidth()), float(imgTexHeight()), 1.0);
			SetOptionF(layers[i], TAG("ZOFS"), 0 == i ? 3000.0 : 1000.0);
			SetOptionI(layers[i], TAG("ALPH"), BLEND_ADD);
		}
	}


	for(new i; i < 2; i++) {
		covers[i] = CreatePlane(spin); // two black planes hide it, then open
		SetColor(covers[i], 0.0, 0.0, 0.0, 1.0);
		SetPos(covers[i], 0.0, 0.0, 0.0, 0);
		SetScale(covers[i], 510.0, 220.0, 1.0);
		SetOptionF(covers[i], TAG("ZOFS"), 4000.0 - 2000.0 * i);
	}


	// The jingle
	SendMessage(root, TAG("SND"), TAG("JIN"), 0, 0, 0);




	AnimMoveLine(covers[0], 510.0, 0.0, 0.0, 1000.0, 0.0, ANIM_FUNC_LINEAR);
	AnimMoveLine(covers[1], -510.0, 0.0, 0.0, 1000.0, 900.0, ANIM_FUNC_LINEAR);

	for(new i = 2; i < LAYER_MAX; i++) {
		AnimMoveLine(layers[i], 0.0, 0.0, 0.0, 200.0, 1800.0 + 100.0 * (i - 2), ANIM_FUNC_LINEAR);
		AnimColor(layers[i], 1.0, 1.0, 1.0, 1.0, 200.0, 1800.0 + 100.0 * (i - 2), ANIM_FUNC_LINEAR);
	}

	for(new frame; frame <= total; frame++) {
		new Float:t = curve(frame, total, CURVE_SLOW_END); // it shrinks turning
		new Float:tilt = frame >= 100 ? curve(frame - 100, total - 100, CURVE_SLOW_BOTH) : 0.0; // the second half

		new Float:rx = (from_rx + (to_rx - from_rx) * tilt) * g_pi / 180.0;
		new Float:ry = (from_ry + (to_ry - from_ry) * t) * g_pi / 180.0;
		new Float:rz = (from_rz + (to_rz - from_rz) * t) * g_pi / 180.0;

		new Float:sx = from_sx + (to_sx - from_sx) * t;
		new Float:sy = from_sy + (to_sy - from_sy) * t;
		new Float:sz = from_sz + (to_sz - from_sz) * t;

		SetRot(spin, rx, ry, rz, 0, 0);
		SetScale(spin, sx, sy, sz);

		sleep;
	}


	for(new i; i < LAYER_MAX; i++) {
		AnimColor(layers[i], 1.0, 1.0, 1.0, 0.0, 250.0, 0.0, ANIM_FUNC_LINEAR); // then the small one, in a flash
	}
	AnimColor(glow, 1.0, 1.0, 1.0, 1.0, 250.0, 0.0, ANIM_FUNC_LINEAR);
	while(AnimGetState(glow, ANIM_COLOR) == ANIM_RUN) {
		sleep;
	}

	AnimColor(glow, 1.0, 1.0, 1.0, 0.0, 400.0, 0.0, ANIM_FUNC_LINEAR);
	AnimColor(Self(), 1.0, 1.0, 1.0, 1.0, 400.0, 0.0, ANIM_FUNC_LINEAR);
	while(AnimGetState(glow, ANIM_COLOR) == ANIM_RUN) {
		sleep;
	}

	Destroy(node);
	Destroy(glow);



	// To its place in the page
	new Float:end_x = get_tag_attr("IMG", "namco_ch", "posX", value, 256) ? atof(value) : 0.0;
	new Float:end_y = get_tag_attr("IMG", "namco_ch", "posY", value, 256) ? atof(value) : 0.0;

	AnimMoveLine(Self(), end_x, end_y, 0.0, 600.0, 500.0, ANIM_FUNC_ANGULER);
	AnimScale(Self(), 260.0 * 0.53, 120.0 * 0.53, 1.0, 600.0, 500.0, ANIM_FUNC_ANGULER);
	while(ANIM_DONE != AnimGetState(Self(), ANIM_SCALE)) {
		sleep;
	}

	Abort(Self());
}
