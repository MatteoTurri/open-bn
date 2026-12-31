/*
 * Photon2 methods: the photons fly in, follow the hands of the clock and fly off.
 */

#include "programs/bn_asap/gfx/gm_graph.h"
#include "programs/bn_asap/gfx/tm.h"
#include "programs/bn_asap/scene/photon2.h"
#include "programs/bn_asap/scene/optid_asap.h"
#include <math.h>
#include <stdlib.h>

#define TWO_PI 6.2831855f

#define USEC_PER_SEC 1000000
#define FRAME_USEC 16666  /* a frame at 60 Hz */

#define FULL_TURN 65536  /* of the angles of gmtrig.h */

/* The flight of a photon: its frames, those between a photon and the next, and the steps of time. */
#define FLIGHT_FRAMES 64.0
#define FLIGHT_DELAY 20.0f
#define ENTER_STEP 1.0f
#define LEAVE_STEP 0.7f

/* Distance from the place on the clock at frame 0, in units of OFFSET_SCALE; within ARRIVED the flight ends. */
#define FAR_X 320.0f
#define FAR_Y 240.0f
#define OFFSET_SCALE 0.002f
#define ARRIVED 0.001f

/* Fraction of the way to s_lastColor that the glow covers in a frame. */
#define GLOW_FADE_RATE 0.01f

#define PHOTON_ALPHA 192.0f  /* of s_photonQuad, when the object is opaque */

/* First color of the glow of each photon, RGBA. */
static unsigned char s_firstColor[PHOTON_MAX][4] = {
	{ 0, 0, 128, 60 },
	{ 0, 128, 0, 60 },
	{ 0, 128, 128, 60 },
	{ 128, 0, 0, 60 },
	{ 128, 0, 68, 60 },
	{ 128, 68, 0, 60 },
	{ 128, 128, 128, 60 },
};
static unsigned char s_trailColor[4] = { 100, 200, 255, 255 };
/* The color that every glow fades to. */
static float s_lastColor[4] = { 128.0f, 192.0f, 255.0f, 96.0f };

/* Sprites of a photon and of its glow: two corners each. */
static gmVertexPCT s_photonQuad[2] = {
	{ -0.009625f, 0.009625f, 0.0f, 0xC0FFFFFFu, 0.0f, 0.0f },
	{ 0.009625f, -0.009625f, 0.0f, 0xC0FFFFFFu, 1.0f, 1.0f },
};
static gmVertexPCT s_glowQuad[2] = {
	{ -0.15f, 0.15f, 0.0f, 0x60FFC080u, 0.0f, 0.0f },
	{ 0.15f, -0.15f, 0.0f, 0x60FFC080u, 1.0f, 1.0f },
};

/* Speed of the rotations of a photon: about the hour hand (Y) and about X. */
static float s_spinY = 1100.0f;
static float s_spinX = 21.0f;

/* Fills the sine table at startup. */
class SinTableInit {
public:
	SinTableInit();
};

SinTableInit::SinTableInit()
{
	gmInitSinTable();
}

static SinTableInit s_sinTableInit;

static gmVertexPC s_trailLine[PHOTON_MAX_TRAIL];

Photon2::Photon2(Object *parent, int num, int trail_length) : Object(parent)
{
	if (num > PHOTON_MAX)
		num = PHOTON_MAX;
	if (trail_length > PHOTON_MAX_TRAIL)
		trail_length = PHOTON_MAX_TRAIL;
	color_dirty = 1;
	hour = 0;
	minute = 0;
	second = 0;
	usec = 0;
	this->num = num;
	this->trail_length = trail_length;
	radius = 0.25f;

	photons = new photon_info[num];
	trails = new trail_info;

	for (int i = 0; i < this->num; i++) {
		for (int j = 0; j < this->trail_length; j++) {
			(trails->points[i] + j)->x = 0.0f;
			(trails->points[i] + j)->y = 0.0f;
			(trails->points[i] + j)->z = 0.0f;
		}
		trails->count[i] = 0;
	}

	for (int i = 0; i < this->num; i++) {
		photons[i].phase = PHOTON_ENTER;
		photons[i].x = photons[i].y = 0.0f;
		photons[i].time = i * -FLIGHT_DELAY + FLIGHT_DELAY;
		photons[i].stopped = 0;
	}
	photons[0].angle = rand() % FULL_TURN;
	for (int i = 1; i < this->num; i++)
		photons[i].angle = (photons[i - 1].angle + FULL_TURN / this->num) % FULL_TURN;

	for (int i = 0; i < this->num; i++)
		for (int j = 0; j < 4; j++)
			colors[i][j] = s_firstColor[i % PHOTON_MAX][j];
	/* The assignment of whole arrays is a g++ extension. */
	trail_color = s_trailColor;
	for (int i = 0; i < this->trail_length; i++)
		s_trailLine[i].color.c = trail_color;

	flags = PHOTON_TEX_DIRTY;
	blur_flags = PHOTON_TEX_DIRTY;
	texture = 0;
	blur_texture = 0;
	unk_218 = 10000;
	display_list = 0;
}

/* NOTE: bug: trails is never freed */
Photon2::~Photon2()
{
	if (blur_texture)
		tmRelease(blur_texture);
	if (texture)
		tmRelease(texture);
	delete[] photons;
}

int Photon2::SetTime(int hour, int minute, int second, int usec)
{
	this->hour = hour;
	this->minute = minute;
	this->second = second;
	this->usec = usec;
	return 1;
}

/* The name notwithstanding, sets the distance of the photons from the center. */
int Photon2::SetSpeed(float speed)
{
	radius = speed;
	return 1;
}

void Photon2::DrawThis(gm_graph &g)
{
	float seconds = second + usec / (float)USEC_PER_SEC;
	float minutes = minute + seconds / 60.0f;
	float hours = hour + minutes / 60.0f;
	float hourAngle = hours * TWO_PI / 12.0f;
	float secondAngle = seconds * TWO_PI / 60.0f;

	FadeColors();
	if (color_dirty)
		UpdateColor();

	usec += FRAME_USEC;
	if (usec >= USEC_PER_SEC) {
		usec -= USEC_PER_SEC;
		second++;
		if (second >= 60) {
			second -= 60;
			minute++;
			if (minute >= 60) {
				minute -= 60;
				hour++;
				if (hour >= 12)
					hour %= 12;
			}
		}
	}
	MovePhotons();

	float spinX = seconds * FULL_TURN / 60.0f;
	float spinY = minutes * (FULL_TURN / 2) / 60.0f;

	if (!visible || !blur_texture || !texture)
		return;

	g.Diffuse(1.0f, 1.0f, 1.0f, 1.0f);
	const mat4 &viewMat = g.GetMatrix(GM_MATRIX_VIEW);
	const mat4 &modelMat = g.GetMatrix(GM_MATRIX_MODEL);

	mat4 m, hand, sprite, trailMat;

	/* A matrix that faces the camera: the inverse of the view rotation. */
	mat4 billboard(viewMat.m0.x, viewMat.m1.x, viewMat.m2.x, 0.0f, viewMat.m0.y, viewMat.m1.y, viewMat.m2.y, 0.0f,
	    viewMat.m0.z, viewMat.m1.z, viewMat.m2.z, 0.0f, modelMat.m3.x, modelMat.m3.y, modelMat.m3.z, 1.0f);

	hand = mat4_identity();
	hand *= mat4_rotate_z(-hourAngle);
	hand *= mat4_rotate_y(secondAngle);

	g.AlphaFunc(GM_ALWAYS, 1);
	for (int i = 0; i < num; i++) {
		g.BlendFunc(GM_BLEND_ADD);
		g.Enable(GM_TEXTURE, true);
		g.Enable(GM_ALPHA_TEST, true);

		m = hand * mat4_rotate_y((int)(s_spinY * spinY) % FULL_TURN * TWO_PI / FULL_TURN);
		m *= mat4_rotate_x((int)((i + s_spinX) * spinX) % FULL_TURN * TWO_PI / FULL_TURN);
		m *= mat4_translate(0.0f, radius, 0.0f);
		m.m3.x += photons[i].x * OFFSET_SCALE;
		m.m3.y += photons[i].y * OFFSET_SCALE;

		sprite = billboard;
		sprite.m3 = m.m3;

		for (int j = trail_length - 1; j > 0; j--)
			*(trails->points[i] + j) = *(trails->points[i] + j - 1);
		trails->count[i]++;
		if (trails->count[i] > trail_length)
			trails->count[i] = trail_length;
		trails->points[i]->x = sprite.m3.x;
		trails->points[i]->y = sprite.m3.y;
		trails->points[i]->z = sprite.m3.z;
		for (int j = 0; j < trail_length; j++) {
			s_trailLine[j].x = (trails->points[i] + j)->x;
			s_trailLine[j].y = (trails->points[i] + j)->y;
			s_trailLine[j].z = (trails->points[i] + j)->z;
		}

		g.LoadMatrix(GM_MATRIX_MODEL, sprite);
		g.Scale(local_scale);
		g.SetTexture(blur_texture);
		for (int j = 0; j < 3; j++) {
			s_glowQuad[0].color.c[j] = (int)(colors[i][j] + 0.5f);
			s_glowQuad[1].color.c[j] = (int)(colors[i][j] + 0.5f);
		}
		g.SetArrays(s_glowQuad, GM_VERTEX_PCT, 2, 1, 0);
		g.DrawArrays(GM_PRIM_SPRITE, 0, 2, 1);

		g.SetTexture(texture);
		g.SetArrays(s_photonQuad, GM_VERTEX_PCT, 2, 1, 0);
		g.DrawArrays(GM_PRIM_SPRITE, 0, 2, 1);

		/* The points of the trail are already in the space of the clock */
		trailMat = sprite;
		trailMat.m3.x = 0.0f;
		trailMat.m3.y = 0.0f;
		trailMat.m3.z = 0.0f;
		g.LoadMatrix(GM_MATRIX_MODEL, trailMat);
		g.Enable(GM_ALPHA_TEST, false);
		g.Enable(GM_TEXTURE, false);
		g.Enable(GM_ANTIALIAS, true);
		g.Enable(GM_CULL_FACE, false);
		g.BlendFunc(GM_BLEND_ALPHA); /* redundant as written */
		g.BlendFunc(GM_BLEND_ADD);
		g.SetArrays(s_trailLine, GM_VERTEX_PC, trail_length, 1, 0);
		g.DrawArrays(GM_PRIM_LINE_STRIP, 0, trails->count[i], 1);
	}

	g.LoadMatrix(GM_MATRIX_MODEL, modelMat);
	g.TexGen(GM_TEXGEN_COPY, GM_TEXGEN_TEXCOORD);
	g.Enable(GM_ALPHA_TEST, true);
	g.Enable(GM_TEXTURE, true);
	g.Enable(GM_ANTIALIAS, false);
	g.Enable(GM_CULL_FACE, true);
	g.Enable(GM_TEXTURE_PERSPECTIVE, true);
	g.TexGen(GM_TEXGEN_COPY, GM_TEXGEN_TEXCOORD); /* redundant as written */
	g.BlendFunc(GM_BLEND_ALPHA);
	g.Enable(GM_TEXTURE_FIT, false);
}

int Photon2::SetOption(int option, int value)
{
	switch (option) {
	case OPT_TEX:
		if (value == texture)
			return 1;
		flags &= ~PHOTON_TEX_NONPOW2;
		if (texture)
			tmRelease(texture);
		if (value) {
			tmDuplicate(value);
			if (tmIsNonPow2(value))
				flags |= PHOTON_TEX_NONPOW2;
		}
		texture = value;
		flags |= PHOTON_TEX_DIRTY;
		return 1;
	case OPT_BTEX:
		if (value == blur_texture)
			return 1;
		blur_flags &= ~PHOTON_TEX_NONPOW2;
		if (blur_texture)
			tmRelease(blur_texture);
		if (value) {
			tmDuplicate(value);
			if (tmIsNonPow2(value))
				blur_flags |= PHOTON_TEX_NONPOW2;
		}
		blur_texture = value;
		blur_flags |= PHOTON_TEX_DIRTY;
		return 1;
	}
	return Object::SetOption(option, value);
}

int Photon2::SetOption(int option, const void *data)
{
	return Object::SetOption(option, data);
}

int Photon2::GetOption(int option, int &value) const
{
	return Object::GetOption(option, value);
}

int Photon2::SetColor(float r, float g, float b, float a)
{
	Object::SetColor(r, g, b, a);
	color_dirty = 1;
	return 1;
}

/* Writes the colors, faded by the alpha of the object, into the shared vertices. */
void Photon2::UpdateColor()
{
	color_dirty = 0;
	s_photonQuad[0].color.c[3] = (int)(color.w * PHOTON_ALPHA);
	s_photonQuad[1].color.c[3] = (int)(color.w * PHOTON_ALPHA);
	s_glowQuad[0].color.c[3] = (int)(color.w * colors[0][3]);
	s_glowQuad[1].color.c[3] = (int)(color.w * colors[0][3]);

	for (int i = 0; i < trail_length; i++) {
		for (int j = 0; j < 3; j++)
			s_trailLine[i].color.c[j] =
			    (int)(color.w * ((255 - i * 255 / (trail_length - 1)) * trail_color[j]) / 255.0f);
		s_trailLine[i].color.c[3] = 255;
	}
}

/* Moves the color of every glow towards s_lastColor. */
void Photon2::FadeColors()
{
	int changed = 0;

	for (int i = 0; i < num; i++) {
		for (int j = 0; j < 4; j++) {
			if (fabs(colors[i][j] - s_lastColor[j]) > 0.5) {
				colors[i][j] += (s_lastColor[j] - colors[i][j]) * GLOW_FADE_RATE;
				changed++;
			} else {
				colors[i][j] = s_lastColor[j];
			}
		}
	}
	if (changed)
		color_dirty = 1;
}

/* Moves the photons that enter or leave, along a line in the direction `angle`. */
void Photon2::MovePhotons()
{
	for (int i = 0; i < num; i++) {
		photon_info *p = &photons[i];

		switch (p->phase) {
		case PHOTON_ENTER: {
			int turn = (int)(p->time / FLIGHT_FRAMES * FULL_TURN * 0.25);
			int angle = p->angle;
			float scale = 1.0f - gmGetTableSin(turn);
			p->x = gmGetTableCos(angle) * FAR_X * scale;
			p->y = gmGetTableSin(angle) * FAR_Y * scale;
			p->time += ENTER_STEP;
			if (p->time > FLIGHT_FRAMES)
				p->time = FLIGHT_FRAMES;
			if (fabs(p->x) <= ARRIVED && fabs(p->y) <= ARRIVED)
				p->phase = PHOTON_ORBIT;
			break;
		}
		case PHOTON_ORBIT:
			break;
		case PHOTON_LEAVE:
			if (!p->stopped) {
				int turn = (int)(p->time / FLIGHT_FRAMES * FULL_TURN * 0.25);
				int angle = p->angle;
				float scale = 1.0f - gmGetTableSin(turn);
				p->x = gmGetTableCos(angle) * FAR_X * scale;
				p->y = gmGetTableSin(angle) * FAR_Y * scale;
				p->time -= LEAVE_STEP;
				if (p->time < -FLIGHT_FRAMES)
					p->time = -FLIGHT_FRAMES;
			}
			break;
		}
	}
}

/* Always 0: it does not count the photons that enter or leave. */
int Photon2::GetNumInAnimationPhoton()
{
	return 0;
}

/* Starts a phase for the first `count` photons. */
void Photon2::SetPhase(int phase, int count)
{
	int n = num < count ? num : count;

	for (int i = 0; i < num; i++) {
		photon_info *p = &photons[i];
		if (i < n) {
			p->stopped = 0;
			p->phase = phase;
		}
	}
}
