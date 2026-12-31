/*
 * Scene: root node of the scene graph; it draws the tree in depth-sorted layers.
 */

#ifndef ASAP_SCENE_H
#define ASAP_SCENE_H

#include "programs/bn_asap/scene/object.h"

class Camera;

class Scene : public Object {
public:
	/* 0x210 */ Camera *camera;

	Scene();
	virtual ~Scene();

	virtual int SetOption(int option, int value);
	virtual int SetOption(int option, float value);
	virtual int SetOption(int option, const string &value);
	virtual int GetOption(int option, int &value) const;
	virtual int GetOption(int option, float &value) const;
	virtual int GetOption(int option, string &value) const;

	const Camera *GetCamera() const;
	void RefCamera(Camera *camera);
	void UpdateScene(gm_graph &g);
	void DrawScene(gm_graph &g);
}; /* size = 0x220 */

#endif
