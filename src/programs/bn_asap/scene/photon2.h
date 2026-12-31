/*
 * Photon2: a clock of light, whose photons with a trail circle the hands of the time.
 */

#ifndef ASAP_PHOTON2_H
#define ASAP_PHOTON2_H

#include "programs/bn_asap/scene/object.h"

#define PHOTON_MAX       7  /* photons of a Photon2 */
#define PHOTON_MAX_TRAIL 100  /* points of the trail of a photon */

/* Photon2::flags and blur_flags. */
#define PHOTON_TEX_DIRTY   0x00000001  /* set by every change of the texture; nothing reads it */
#define PHOTON_TEX_NONPOW2 0x00000100  /* the texture is not a power of two */

/* What a photon is doing (SetPhase). */
enum {
	PHOTON_ENTER,  /* flies in to its place on the clock */
	PHOTON_ORBIT,  /* stays on the clock */
	PHOTON_LEAVE  /* flies off */
};

/* Draws `num` photons, each a sprite with a glow and a trail, and advances its own time by a frame per draw. */
class Photon2 : public Object {
public:
	/* The offset of a photon from its place on the clock. */
	struct photon_info {
		/* 0x00 */ vec4 reserved;  /* unused, but part of the layout */
		/* 0x10 */ int phase;  /* PHOTON_* */
		/* 0x14 */ int stopped;  /* 1: PHOTON_LEAVE does not move it; always 0 */
		/* 0x18 */ float time; /* frame of the flight: 64 on the clock, 0 or less away from it */
		/* 0x1C */ int angle; /* direction it comes from, 65536 per turn */
		/* 0x20 */ float x;
		/* 0x24 */ float y;
	}; /* size = 0x30 */

	/* The last positions of every photon, the newest first. */
	struct trail_info {
		/* 0x0000 */ vec4 points[PHOTON_MAX][PHOTON_MAX_TRAIL];
		/* 0x2BC0 */ int count[PHOTON_MAX];
	}; /* size = 0x2BE0 */

	/* 0x210 */ int flags; /* PHOTON_TEX_* of texture */
	/* 0x214 */ int blur_flags; /* PHOTON_TEX_* of blur_texture */
	/* 0x218 */ int unk_218; /* only set to 10000 */
	/* 0x21C */ int display_list; /* always 0: the photons are drawn directly */
	/* 0x220 */ int texture; /* tm handle, option 'TEX' */
	/* 0x224 */ int blur_texture; /* the glow, option 'BTEX' */
	/* 0x228 */ photon_info *photons;
	/* 0x22C */ trail_info *trails;
	/* 0x230 */ int trail_length;
	/* 0x234 */ int color_dirty; /* the vertex colors need UpdateColor */
	/* 0x238 */ int hour;
	/* 0x23C */ int minute;
	/* 0x240 */ int second;
	/* 0x244 */ int usec;
	/* 0x248 */ float radius; /* distance from the center of the clock */
	/* 0x24C */ float colors[PHOTON_MAX][4]; /* RGBA of the glow, 0..255 */
	/* 0x2BC */ unsigned char trail_color[4];
	/* 0x2C0 */ int num;

	Photon2(Object *parent, int num, int trail_length);
	virtual ~Photon2();

	virtual int SetOption(int option, int value);
	virtual int SetOption(int option, const void *data);
	virtual int GetOption(int option, int &value) const;
	virtual void DrawThis(gm_graph &g);
	virtual int SetColor(float r, float g, float b, float a);
	virtual int SetTime(int hour, int minute, int second, int usec);
	virtual int SetSpeed(float speed);

	int GetNumInAnimationPhoton();
	void SetPhase(int phase, int count);

private:
	void UpdateColor();
	void FadeColors();
	void MovePhotons();
}; /* size = 0x2D0 */

#endif
