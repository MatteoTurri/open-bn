/*
 * Object: node of the scene graph, base of every object of the animation.
 */

#ifndef ASAP_OBJECT_H
#define ASAP_OBJECT_H

#include <map>
#include <string>
#include <vector>
#include "programs/bn_asap/gfx/vec.h"

class Object;
class gm_graph;

typedef vector<Object *> ObjVec;

/* Values of zsort_mode (option 'ZSRT', 0..5) that zsorter::sort_objs acts on; with the others the object
   goes into the layer of its parent. */
#define ZSORT_NONE       0
#define ZSORT_OVERLAY    3  /* a new layer drawn after the others */
#define ZSORT_BACKGROUND 4  /* a new layer drawn before the first one */
#define ZSORT_MAX        5

/* Orders of the rotations about the axes, for SetRot and GetRot. */
#define ROT_YXZ 0
#define ROT_ZYX 1

/* Bits of the option 'FLIP': the coordinates of the position to negate. */
#define FLIP_X 1
#define FLIP_Y 2
#define FLIP_Z 4

/* As up.w, LookAt(target, up) takes the Y axis instead of the direction to `up`. */
#define LOOKAT_GLOBAL_Y -10.0f

/*
 * A node with its children, its local and world transforms, color, z-sort, callbacks, user data by id
 * and the generic option interface (options are four-character ids).
 */
class Object {
public:
	enum CallbackType {
		CALLBACK_ANIM,  /* at each step of the animation */
		CALLBACK_DELETE,  /* from the destructor */
		NUM_CALLBACKS
	};
	typedef void (*Callback)(Object *obj, void *data, void *arg);

	struct CallbackData {
		Callback fn;
		void *data;
		CallbackData() {}
		CallbackData(Callback f, void *d) : fn(f), data(d) {}
	};

	/* 0x00 */ Object *parent;
	/* 0x04 */ Object *scene;  /* the root of the graph, a Scene */
	/* 0x08 */ ObjVec children;
	/* 0x14 */ int suicide_timer;  /* steps before the deletion; not positive: none */
	/* 0x18 */ int visible;
	/* 0x1C */ int children_visible;
	/* 0x20 */ int zsort_mode;  /* layer of zsorter::sort_objs: ZSORT_* */
	/* 0x24 */ float zsort_offset;  /* added to the depth key */
	/* 0x28 */ float zsort_value;  /* camera-space depth, written by zsorter::sort_objs */
	/* 0x2C */ int flip;  /* option 'FLIP': FLIP_* */
	/* 0x30 */ int debug;  /* option 'DEBG', 0 or 1 */
	/* 0x40 */ vec4 pos;
	/* 0x50 */ vec4 prepos;  /* previous position */
	/* 0x60 */ vec4 scale;
	/* 0x70 */ vec4 local_scale;  /* not inherited by the children */
	/* 0x80 */ mat4 local_rot;
	/* 0xC0 */ mat4 world_rot;
	/* 0x100 */ mat4 local_mat;
	/* 0x140 */ mat4 world_mat;
	/* 0x180 */ mat4 world_inv;
	/* 0x1C0 */ vec4 color;
	/* 0x1D0 */ int blend_mode;  /* option 'ALPH': GM_BLEND_*, by default GM_BLEND_ALPHA */
	/* 0x1D4 */ int lighting;  /* option 'LIGT', 0 or 1 */
	/* 0x1D8 */ int local_dirty;
	/* 0x1DC */ int world_dirty;
	/* 0x1E0 */ map<unsigned int, void *> user_data;
	/* 0x1EC */ vector<CallbackData> callbacks[NUM_CALLBACKS];

	/* 0x204: vptr */
	Object(Object *parent);

	virtual ~Object();
	virtual int SetOption(int option, int value);
	virtual int SetOption(int option, float value);
	virtual int SetOption(int option, const string &value);
	virtual int SetOption(int option, const void *data);
	virtual int GetOption(int option, int &value) const;
	virtual int GetOption(int option, float &value) const;
	virtual int GetOption(int option, string &value) const;
	virtual int GetOption(int option, void *data, unsigned int size) const;
	virtual void Draw(gm_graph &g);
	virtual void DrawThis(gm_graph &g);
	virtual void Anim();

	Object *GetParent() const;
	Object *GetScene() const;
	int GetNumChildren() const;
	Object *GetChild(int no) const;
	const mat4 &GetWorldMatrix() const;
	void Show();
	void Hide();
	void ShowChildren();
	void HideChildren();
	int IsVisible() const;
	int IsChildrenVisible() const;
	int clamp(int val, int min, int max);
	mat4 &UpdateMatrix();
	void DrawChildren(gm_graph &g);
	void AnimChildren();
	vec4 GetPos(Object *o, const vec4 &v);
	vec4 GetPrePos(Object *o, const vec4 &v);
	void SetPos(float x, float y, float z, Object *o);
	void SetPos(const vec4 &v, Object *o);
	void SetPrePos(float x, float y, float z, Object *o);
	void SetPrePos(const vec4 &v, Object *o);
	void SetScale(float x, float y, float z);
	void SetScale(const vec4 &s);
	const vec4 &GetScale();
	void SetLocalScale(float x, float y, float z);
	void SetLocalScale(const vec4 &s);
	const vec4 &GetLocalScale();
	void SetRot(float x, float y, float z, Object *o, int mode);
	void SetRot(const vec4 &v, Object *o, int mode);
	void SetQuat(float x, float y, float z, float w, Object *o);
	void SetQuat(const vec4 &q, Object *o);
	vec4 GetRot(Object *o, const vec4 &v, int mode);
	vec4 GetQuat(Object *o, const vec4 &q);
	void LookAt(const vec4 &target, const vec4 &up);
	void LookAt(Object *targetObj, const vec4 &target, Object *upObj, const vec4 &up);
	void SetPosture(const vec4 &dir, const vec4 &up, Object *o);
	void SetColor(float r, float g, float b, float a);
	void SetColor(const vec4 &c);
	const vec4 &GetColor() const;
	void SetLocalDirty();
	void SetWorldDirty();
	void *GetUserData(unsigned int id);
	/* Sets user data `id` and returns its previous value (0 if none). */
	void *SetUserData(unsigned int id, void *data);
	void *DelUserData(unsigned int id);
	void SetCallback(CallbackType type, Callback fn, void *data);
	void DoCallback(CallbackType type, void *arg);
	void SetSuicideTimer(int time);
	int CountDownSuicide();

	static int instance_count;
	static int upmat_count_L;
	static int upmat_count_W;
}; /* size = 0x210 */

#endif
