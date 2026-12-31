/*
 * Defocus: depth of field (screen blur) effect of the scene.
 */

#ifndef ASAP_DEFOCUS_H
#define ASAP_DEFOCUS_H

#include "programs/bn_asap/scene/object.h"

#define DEFOCUS_MAX_LEVEL 16

/* Blurs the screen with `level` ping-pong passes through an offscreen color buffer. */
class Defocus : public Object {
public:
	/* 0x210 */ int *render_target;  /* the accumulation buffers; only the first, 320 x 224, is used */
	/* 0x214 */ int level;  /* option 'LEVL': number of blur passes */
	/* 0x220 */ vec4 kernel[DEFOCUS_MAX_LEVEL];  /* color weight of each pass */

	Defocus(Object *parent);
	virtual ~Defocus();

	virtual int SetOption(int option, int value);
	virtual int SetOption(int option, float value);
	virtual int SetOption(int option, const string &value);
	virtual int GetOption(int option, int &value) const;
	virtual int GetOption(int option, float &value) const;
	virtual int GetOption(int option, string &value) const;
	virtual void DrawThis(gm_graph &g);
}; /* size = 0x320 */

#endif
