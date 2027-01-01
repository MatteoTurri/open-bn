// Images on the screen: planes with a part of a texture, turned and scaled around a center

#if defined _ikuneko_object_included
	#endinput
#endif
#define _ikuneko_object_included

const OBJECT_MAX = 64;

const OBJECT_USED = 1;
const OBJECT_LOADING = 2;      // its texture is not ready; the next three are what waits
const OBJECT_TEXTURE_SIZE = 4;
const OBJECT_TEXTURE_AREA = 8; // the whole texture
const OBJECT_TEXTURE_CENTER = 16;
const OBJECT_SHOWN = 0x1000;

const Float:PI = 3.1415927;

new g_object_flags[OBJECT_MAX]; // OBJECT_*
new g_object_plane[OBJECT_MAX];
new g_object_x[OBJECT_MAX];
new g_object_y[OBJECT_MAX];
new g_object_w[OBJECT_MAX];
new g_object_h[OBJECT_MAX];
new g_object_color[OBJECT_MAX]; // ARGB
new g_object_texture[OBJECT_MAX];
new Float:g_object_area[OBJECT_MAX][4]; // left, right, top, bottom margins
new Float:g_object_center_x[OBJECT_MAX];
new Float:g_object_center_y[OBJECT_MAX];
new Float:g_object_angle[OBJECT_MAX];
new Float:g_object_scale_x[OBJECT_MAX];
new Float:g_object_scale_y[OBJECT_MAX];

stock init_objects()
{
	new i;
	for(i = 0; i < OBJECT_MAX; i++) {
		g_object_flags[i] = 0;
		g_object_plane[i] = 0;
	}
}

// Gives their textures to the objects that wait for one
stock update_objects()
{
	new i, texture;
	for(i = 0; i < OBJECT_MAX; i++) {
		if(0 != g_object_flags[i] & OBJECT_LOADING) {
			texture = g_object_texture[i];
			if(0 != g_texture_id[texture]) {
				SetTexture(g_object_plane[i], g_texture_id[texture], 0);
				if(0 != g_object_flags[i] & OBJECT_TEXTURE_SIZE) { // scale of another object; place_object sets it right
					SetLocalScale(g_object_plane[i], g_texture_w[texture] * g_object_scale_x[texture],
							g_texture_h[texture] * g_object_scale_y[texture], 1.0);
					g_object_w[i] = floatround(g_texture_w[texture], 0);
					g_object_h[i] = floatround(g_texture_h[texture], 0);
				}
				if(0 != g_object_flags[i] & OBJECT_TEXTURE_CENTER) {
					g_object_center_x[i] = g_texture_w[texture] / 2;
					g_object_center_y[i] = g_texture_h[texture] / 2;
				}
				set_object_color(i, g_object_color[i]);
				place_object(i);
				if(0 != g_object_flags[i] & OBJECT_TEXTURE_AREA) {
					g_object_area[i][0] = -0.5 / g_texture_w[texture];
					g_object_area[i][1] = -g_object_area[i][0];
					g_object_area[i][2] = 0.5 / g_texture_h[texture];
					g_object_area[i][3] = -g_object_area[i][2];
					SetOptionP(g_object_plane[i], TAG("MGNT"), g_object_area[i]);
				} else {
					g_object_area[i][3] = (g_texture_h[texture] - (g_object_area[i][2] + g_object_area[i][3]) -
							0.5) / g_texture_h[texture];
					g_object_area[i][2] = (0.5 + g_object_area[i][2]) / g_texture_h[texture];
					g_object_area[i][1] = (0.5 + (g_texture_w[texture] -
							(g_object_area[i][0] + g_object_area[i][1]))) / g_texture_w[texture];
					g_object_area[i][0] = (g_object_area[i][0] - 0.5) / g_texture_w[texture];
					SetOptionP(g_object_plane[i], TAG("MGNT"), g_object_area[i]);
				}
				if(0 != g_object_flags[i] & OBJECT_SHOWN) {
					Show(g_object_plane[i]);
				}
				g_object_flags[i] &= 0xF001; // only OBJECT_USED and OBJECT_SHOWN stay
			}
		}
	}
}

// A size of 0 is that of the texture, u -1 all of it; hidden until show_object
stock create_object(parent, w, h, color, texture, u, v, area_w, area_h)
{
	new i;
	for(i = 0; i < OBJECT_MAX; i++) {
		if(0 == g_object_flags[i]) break;
	}
	if(i >= OBJECT_MAX) {
		printf("Error(object): Out of object buffer.\n");
		return -1;
	}
	g_object_flags[i] = OBJECT_USED;
	g_object_color[i] = color;
	g_object_texture[i] = texture;
	g_object_angle[i] = 0.0;
	g_object_scale_x[i] = 1.0;
	g_object_scale_y[i] = 1.0;
	g_object_plane[i] = CreatePlane3x3(parent);
	Hide(g_object_plane[i]);
	if(-1 != texture) {
		set_object_texture(i, w, h, color, 1, texture, u, v, area_w, area_h);
	} else {
		set_object_color(i, color);
		SetLocalScale(g_object_plane[i], w * g_object_scale_x[i], h * g_object_scale_y[i], 1.0);
		g_object_w[i] = w;
		g_object_h[i] = h;
		g_object_center_x[i] = float(w) / 2.0;
		g_object_center_y[i] = float(h) / 2.0;
	}
	return i;
}

stock destroy_object(object)
{
	if(0 != g_object_flags[object]) {
		Destroy(g_object_plane[object]);
		g_object_plane[object] = 0;
		g_object_flags[object] = 0;
	}
}

stock get_object_plane(object)
{
	return g_object_plane[object];
}

stock resize_object(object, w, h)
{
	SetLocalScale(g_object_plane[object], w * g_object_scale_x[object], h * g_object_scale_y[object], 1.0);
	g_object_w[object] = w;
	g_object_h[object] = h;
	g_object_center_x[object] = float(w) / 2.0;
	g_object_center_y[object] = float(h) / 2.0;
}

stock set_object_texture(object, w, h, color, is_new, texture, u, v, area_w, area_h)
{
	g_object_color[object] = color;
	set_object_color(object, color);
	g_object_texture[object] = texture;

	if(0 != g_texture_id[texture]) {
		SetTexture(g_object_plane[object], g_texture_id[texture], 0);
		if(0 != w) {
			SetLocalScale(g_object_plane[object], w * g_object_scale_x[object], h * g_object_scale_y[object], 1.0);
			g_object_w[object] = w;
			g_object_h[object] = h;
			g_object_center_x[object] = float(w) / 2.0;
			g_object_center_y[object] = float(h) / 2.0;
		} else {
			SetLocalScale(g_object_plane[object], g_texture_w[texture] * g_object_scale_x[object],
					g_texture_h[texture] * g_object_scale_y[object], 1.0);
			g_object_w[object] = floatround(g_texture_w[texture], 0);
			g_object_h[object] = floatround(g_texture_h[texture], 0);
		}
		if(u == -1) {
			g_object_area[object][0] = -0.5 / g_texture_w[texture];
			g_object_area[object][1] = -g_object_area[object][0];
			g_object_area[object][2] = 0.5 / g_texture_h[texture];
			g_object_area[object][3] = -g_object_area[object][2];
			SetOptionP(g_object_plane[object], TAG("MGNT"), g_object_area[object]);
		} else {
			set_object_area(object, u, v, area_w, area_h);
		}
	} else {
		g_object_flags[object] |= OBJECT_LOADING;
		if(0 != w) {
			SetLocalScale(g_object_plane[object], w * g_object_scale_x[object], h * g_object_scale_y[object], 1.0);
			SetColor(g_object_plane[object], 0.5, 0.5, 0.5, 0.5);
			g_object_w[object] = w;
			g_object_h[object] = h;
			g_object_center_x[object] = float(w) / 2.0;
			g_object_center_y[object] = float(h) / 2.0;
		} else if(is_new == 1 && 0.0 != g_texture_w[texture]) { // the page has the size
			SetLocalScale(g_object_plane[object], g_texture_w[texture] * g_object_scale_x[object],
					g_texture_h[texture] * g_object_scale_y[object], 1.0);
			SetColor(g_object_plane[object], 0.5, 0.5, 0.5, 0.5);
			g_object_w[object] = floatround(g_texture_w[texture], 0);
			g_object_h[object] = floatround(g_texture_h[texture], 0);
			g_object_center_x[object] = g_texture_w[texture] / 2;
			g_object_center_y[object] = g_texture_h[texture] / 2;
		} else {
			g_object_flags[object] |= OBJECT_TEXTURE_SIZE;
			g_object_flags[object] |= OBJECT_TEXTURE_CENTER;
		}
		if(u == -1) {
			g_object_flags[object] |= OBJECT_TEXTURE_AREA;
		} else {
			g_object_area[object][0] = float(u);
			g_object_area[object][1] = float(area_w);
			g_object_area[object][2] = float(v);
			g_object_area[object][3] = float(area_h);
		}
	}
	place_object(object);
}

stock set_object_area(object, u, v, w, h)
{
	new Float:tex_w, Float:tex_h;
	tex_w = g_texture_w[g_object_texture[object]];
	tex_h = g_texture_h[g_object_texture[object]];
	g_object_area[object][0] = (float(u) - 0.5) / tex_w;
	g_object_area[object][1] = (0.5 + (tex_w - float(u + w))) / tex_w;
	g_object_area[object][2] = (0.5 + float(v)) / tex_h;
	g_object_area[object][3] = (tex_h - float(v + h) - 0.5) / tex_h;
	SetOptionP(g_object_plane[object], TAG("MGNT"), g_object_area[object]);
}

stock set_object_area_f(object, Float:u, Float:v, w, h)
{
	new Float:tex_w, Float:tex_h;
	tex_w = g_texture_w[g_object_texture[object]];
	tex_h = g_texture_h[g_object_texture[object]];
	g_object_area[object][0] = (u - 0.5) / tex_w;
	g_object_area[object][1] = (0.5 + (tex_w - (u + float(w)))) / tex_w;
	g_object_area[object][2] = (0.5 + v) / tex_h;
	g_object_area[object][3] = (tex_h - (v + float(h)) - 0.5) / tex_h;
	SetOptionP(g_object_plane[object], TAG("MGNT"), g_object_area[object]);
}

stock set_object_color(object, color)
{
	new Float:a, Float:r, Float:g, Float:b;
	a = float(color >>> 24 & 255) / 255.0;
	r = float(color >>> 16 & 255) / 255.0;
	g = float(color >>> 8 & 255) / 255.0;
	b = float(color & 255) / 255.0;
	SetColor(g_object_plane[object], r, g, b, a);
}

stock set_object_argb(object, Float:a, Float:r, Float:g, Float:b)
{
	SetColor(g_object_plane[object], r, g, b, a);
}

stock show_object(object, shown)
{
	new texture;
	texture = g_object_texture[object];
	if(shown == 1) {
		g_object_flags[object] |= OBJECT_SHOWN;
	} else {
		g_object_flags[object] &= 0xEFFF; // without OBJECT_SHOWN
	}

	// The others wait for update_objects
	if(texture == -1 || 0 != g_texture_id[texture] || 0.0 != g_texture_w[texture]) {
		if(shown == 1) {
			Show(g_object_plane[object]);
			ShowChildren(g_object_plane[object]);
		} else {
			HideChildren(g_object_plane[object]);
			Hide(g_object_plane[object]);
		}
	}
}

stock set_object_order(object, order, update)
{
	SetOptionF(g_object_plane[object], TAG("ZOFS"), 1000.0 * order);
	if(update == 1) {
		place_object(object);
	}
}

stock set_object_center(object, Float:x, Float:y, update)
{
	g_object_flags[object] &= 0xFFEF; // without OBJECT_TEXTURE_CENTER
	g_object_center_x[object] = x;
	g_object_center_y[object] = y;
	if(update == 1) {
		place_object(object);
	}
}

stock rotate_object(object, Float:degrees, update)
{
	g_object_angle[object] = PI * degrees / 180.0;
	if(update == 1) {
		place_object(object);
	}
}

stock move_object(object, x, y, update)
{
	g_object_x[object] = x;
	g_object_y[object] = y;
	if(update == 1) {
		place_object(object);
	}
}

stock scale_object(object, Float:x, Float:y, update)
{
	g_object_scale_x[object] = x;
	g_object_scale_y[object] = y;
	if(update == 1) {
		place_object(object);
	}
}

// Moves the plane so that the center of the object is at its place
stock place_object(object)
{
	new Float:cosine, Float:sine, Float:dx, Float:dy, Float:x, Float:y;
	dx = (g_object_w[object] / 2.0 - g_object_center_x[object]) * g_object_scale_x[object];
	dy = -(g_object_h[object] / 2.0 - g_object_center_y[object]) * g_object_scale_y[object];
	x = float(g_object_x[object]) + (cosine = cos(g_object_angle[object])) * dx -
			(sine = -sin(g_object_angle[object])) * dy - 0.5;
	y = 0.5 + (float(g_object_y[object]) - sine * dx - cosine * dy);
	SetLocalScale(g_object_plane[object], g_object_w[object] * g_object_scale_x[object],
			g_object_h[object] * g_object_scale_y[object], 1.0);
	SetRot(g_object_plane[object], 0.0, 0.0, -g_object_angle[object], 0, 0);
	SetPos(g_object_plane[object], x, y, 0.0, 0);
}
