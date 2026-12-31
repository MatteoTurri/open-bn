/*
 * Object: node of the scene graph. Children, transforms (local and world matrices, position, rotation,
 * scale), color, z-sort, user data, callbacks and the generic option interface.
 */

#include "programs/bn_asap/scene/object.h"
#include "scene/optid.h"

int Object::instance_count = 0;
int Object::upmat_count_L = 0;
int Object::upmat_count_W = 0;

/* Debug report of the instance count; unused. */
static inline void PrintInstanceCount(const string &msg)
{
	cout << msg.c_str() << "Object::instance_count = " << Object::instance_count << endl;
}

Object::Object(Object *p)
        : parent(p), suicide_timer(-1), visible(1), children_visible(1), zsort_mode(ZSORT_NONE), zsort_offset(0.0f),
          zsort_value(0.0f), flip(0), debug(0), pos(0.0f, 0.0f, 0.0f, 1.0f), prepos(0.0f, 0.0f, 0.0f, 1.0f),
          scale(1.0f, 1.0f, 1.0f, 1.0f), local_scale(1.0f, 1.0f, 1.0f, 1.0f),
          local_rot(1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f),
          world_rot(1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f),
          local_mat(1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f),
          world_mat(1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f),
          world_inv(1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f),
          color(1.0f, 1.0f, 1.0f, 1.0f), blend_mode(1), lighting(1), local_dirty(1), world_dirty(1)
{
	if (p) {
		p->children.push_back(this);
		scene = p->scene;
		flip = p->flip;
	} else {
		scene = this;
		local_dirty = 0;
		world_dirty = 0;
	}
	instance_count++;
}

Object::~Object()
{
	while (children.size())
		delete children[0];
	DoCallback(CALLBACK_DELETE, 0);
	if (parent) {
		Object **i = parent->children.begin();
		while (i != parent->children.end()) {
			if (*i == this)
				parent->children.erase(i);
			else
				i++;
		}
	}
	instance_count--;
}

Object *Object::GetParent() const
{
	return parent;
}

Object *Object::GetScene() const
{
	return scene;
}

int Object::GetNumChildren() const
{
	return children.size();
}

Object *Object::GetChild(int no) const
{
	return children[no];
}

const mat4 &Object::GetWorldMatrix() const
{
	return world_mat;
}

void Object::Show()
{
	visible = 1;
}

void Object::Hide()
{
	visible = 0;
}

void Object::ShowChildren()
{
	children_visible = 1;
}

void Object::HideChildren()
{
	children_visible = 0;
}

int Object::IsVisible() const
{
	return visible;
}

int Object::IsChildrenVisible() const
{
	return children_visible;
}

int Object::clamp(int val, int min, int max)
{
	int v = (val < min) ? min : val;
	return (max < v) ? max : v;
}

void Object::SetLocalDirty()
{
	local_dirty = 1;
	SetWorldDirty();
}

void Object::SetWorldDirty()
{
	if (world_dirty)
		return;
	world_dirty = 1;
	for (Object **p = children.begin(); p != children.end(); p++)
		(*p)->SetWorldDirty();
}

/* Rebuilds local_mat (scale, rotation, translation) and world_mat / world_inv from the parent when they
   are dirty. */
mat4 &Object::UpdateMatrix()
{
	if (local_dirty) {
		upmat_count_L++;
		prepos = local_mat.m3;
		vec4 t(pos.x * ((flip & FLIP_X) ? -1.0 : 1.0), pos.y * ((flip & FLIP_Y) ? -1.0 : 1.0),
		    pos.z * ((flip & FLIP_Z) ? -1.0 : 1.0), 1.0f);
		local_mat = mat4_translate(t);
		local_mat = local_mat * local_rot;
		mat4 sm = mat4_scale(scale);
		local_mat = local_mat * sm;
		local_dirty = 0;
	}
	if (world_dirty) {
		upmat_count_W++;
		/* Identity for the root (the scene), otherwise the parent matrices */
		mat4 pw(1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f);
		mat4 prot(1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f,
		    1.0f);
		if (this != scene) {
			pw = parent->UpdateMatrix();
			prot = parent->world_rot;
		}
		world_mat = pw * local_mat;
		world_inv = inverse_trs(world_mat);
		world_rot = prot * local_rot;
		world_dirty = 0;
	}
	return world_mat;
}

void Object::Draw(gm_graph &g)
{
	UpdateMatrix();
	DrawChildren(g);
}

void Object::DrawThis(gm_graph &g)
{}

void Object::DrawChildren(gm_graph &g)
{
	if (!children_visible)
		return;
	for (Object **p = children.begin(); p != children.end(); p++)
		(*p)->Draw(g);
}

void Object::Anim()
{
	DoCallback(CALLBACK_ANIM, 0);
	AnimChildren();
}

void Object::AnimChildren()
{
	ObjVec dead;
	for (Object **p = children.begin(); p != children.end(); p++) {
		if ((*p)->CountDownSuicide())
			dead.push_back(*p);
		else
			(*p)->Anim();
	}
	for (Object **p = dead.begin(); p != dead.end(); p++)
		delete *p;
}

vec4 Object::GetPos(Object *o, const vec4 &v)
{
	if (o) {
		UpdateMatrix();
		o->UpdateMatrix();
		return apply(o->world_inv * world_mat, v, 1.0f);
	}
	return pos;
}

vec4 Object::GetPrePos(Object *o, const vec4 &v)
{
	if (o) {
		UpdateMatrix();
		o->UpdateMatrix();
		return apply(o->world_inv * parent->world_mat, prepos + local_mat * v, 1.0f);
	}
	return prepos;
}

void Object::SetPos(float x, float y, float z, Object *o)
{
	if (o) {
		vec4 t(x, y, z, 1.0f);
		pos = o->GetPos(parent, t);
	} else {
		pos.Set(x, y, z, 1.0f);
	}
	SetLocalDirty();
}

void Object::SetPos(const vec4 &v, Object *o)
{
	if (o)
		pos = o->GetPos(parent, v);
	else
		pos = v;
	SetLocalDirty();
}

void Object::SetPrePos(float x, float y, float z, Object *o)
{
	if (o) {
		vec4 t(x, y, z, 1.0f);
		prepos = o->GetPos(parent, t);
	} else {
		prepos.Set(x, y, z, 1.0f);
	}
}

void Object::SetPrePos(const vec4 &v, Object *o)
{
	if (o)
		prepos = o->GetPos(parent, v);
	else
		prepos = v;
}

void Object::SetScale(float x, float y, float z)
{
	vec4 *s = &scale;
	s->x = x;
	s->y = y;
	s->z = z;
	s->w = 1.0f;
	SetLocalDirty();
}

void Object::SetScale(const vec4 &s)
{
	scale = s;
	SetLocalDirty();
}

const vec4 &Object::GetScale()
{
	return scale;
}

void Object::SetLocalScale(float x, float y, float z)
{
	vec4 *s = &local_scale;
	s->x = x;
	s->y = y;
	s->z = z;
	s->w = 1.0f;
}

void Object::SetLocalScale(const vec4 &s)
{
	local_scale = s;
}

const vec4 &Object::GetLocalScale()
{
	return local_scale;
}

/* Builds local_rot from three angles; mode is their composition order, ROT_*. With `o` the angles are given in the
   frame of o and first converted into the parent frame. */
void Object::SetRot(float x, float y, float z, Object *o, int mode)
{
	if (o) {
		vec4 t(x, y, z, 1.0f);
		switch (mode) {
		case ROT_YXZ:
			local_rot = mat4_rotate_yxz(o->GetRot(parent, t, ROT_YXZ));
			break;
		case ROT_ZYX:
			local_rot = mat4_rotate_zyx(o->GetRot(parent, t, ROT_ZYX));
			break;
		}
	} else {
		switch (mode) {
		case ROT_YXZ:
			local_rot = mat4_rotate_yxz(vec4(x, y, z, 1.0f));
			break;
		case ROT_ZYX:
			local_rot = mat4_rotate_zyx(vec4(x, y, z, 1.0f));
			break;
		}
	}
	SetLocalDirty();
}

void Object::SetRot(const vec4 &v, Object *o, int mode)
{
	if (o) {
		switch (mode) {
		case ROT_YXZ:
			local_rot = mat4_rotate_yxz(o->GetRot(parent, v, ROT_YXZ));
			break;
		case ROT_ZYX:
			local_rot = mat4_rotate_zyx(o->GetRot(parent, v, ROT_ZYX));
			break;
		}
	} else {
		switch (mode) {
		case ROT_YXZ:
			local_rot = mat4_rotate_yxz(v);
			break;
		case ROT_ZYX:
			local_rot = mat4_rotate_zyx(v);
			break;
		}
	}
	SetLocalDirty();
}

void Object::SetQuat(float x, float y, float z, float w, Object *o)
{
	if (o) {
		vec4 t(x, y, z, w);
		local_rot = mat4_quat(o->GetQuat(parent, t));
	} else {
		local_rot = mat4_quat(x, y, z, w);
	}
	SetLocalDirty();
}

void Object::SetQuat(const vec4 &q, Object *o)
{
	if (o)
		local_rot = mat4_quat(o->GetQuat(parent, q));
	else
		local_rot = mat4_quat(q);
	SetLocalDirty();
}

/* Converts rotation `v` (angles in this object's frame) into angles in the
   frame of `o`, composed in the order given by mode; when `o` is 0 returns
   the angles of local_rot. */
vec4 Object::GetRot(Object *o, const vec4 &v, int mode)
{
	if (o) {
		UpdateMatrix();
		o->UpdateMatrix();
		mat4 m;
		switch (mode) {
		case ROT_ZYX:
			m = multiply(transpose(o->world_rot) * world_rot, mat4_rotate_zyx(v));
			return quat_to_rotzyx(quat_from_mat4(m));
		case ROT_YXZ:
		default:
			m = multiply(transpose(o->world_rot) * world_rot, mat4_rotate_yxz(v));
			return quat_to_rotyxz(quat_from_mat4(m));
		}
	}
	switch (mode) {
	case ROT_ZYX:
		return quat_to_rotzyx(quat_from_mat4(local_rot));
	case ROT_YXZ:
	default:
		return quat_to_rotyxz(quat_from_mat4(local_rot));
	}
}

/* Converts quaternion `q` from this object's frame into the frame of `o`;
   when `o` is 0 returns the quaternion of local_rot. */
vec4 Object::GetQuat(Object *o, const vec4 &q)
{
	if (o) {
		UpdateMatrix();
		o->UpdateMatrix();
		return quat_from_mat4(multiply(transpose(o->world_rot) * world_rot, mat4_quat(q)));
	}
	return quat_from_mat4(local_rot);
}

/* Builds local_rot as an orthonormal basis pointing from pos towards
   target. */
void Object::LookAt(const vec4 &target, const vec4 &up)
{
	vec4 f = target - pos;
	vec4 u = up - pos;
	if (up.w == LOOKAT_GLOBAL_Y)
		u.Set(0.0f, 1.0f, 0.0f, 0.0f);
	local_rot.m0.Set(1.0f, 0.0f, 0.0f, 0.0f);
	local_rot.m1.Set(0.0f, 1.0f, 0.0f, 0.0f);
	local_rot.m2.Set(0.0f, 0.0f, 1.0f, 0.0f);
	local_rot.m3.Set(0.0f, 0.0f, 0.0f, 1.0f);
	f.w = 0.0f;
	u.w = 0.0f;
	vec4 z = normalize(f);
	vec4 x = normalize(cross(u, z));
	local_rot = mat4(x, cross(z, x), z, local_rot.m3);
	SetLocalDirty();
}

void Object::LookAt(Object *targetObj, const vec4 &target, Object *upObj, const vec4 &up)
{
	if (!targetObj)
		return;
	vec4 f = targetObj->GetPos(parent, target) - pos;
	vec4 u(0.0f, 1.0f, 0.0f, 0.0f);
	if (upObj)
		u = upObj->GetPos(parent, up) - pos;
	local_rot.m0.Set(1.0f, 0.0f, 0.0f, 0.0f);
	local_rot.m1.Set(0.0f, 1.0f, 0.0f, 0.0f);
	local_rot.m2.Set(0.0f, 0.0f, 1.0f, 0.0f);
	local_rot.m3.Set(0.0f, 0.0f, 0.0f, 1.0f);
	f.w = 0.0f;
	u.w = 0.0f;
	vec4 z = normalize(f);
	vec4 x = normalize(cross(u, z));
	local_rot = mat4(x, cross(z, x), z, local_rot.m3);
	SetLocalDirty();
}

void Object::SetPosture(const vec4 &dir, const vec4 &up, Object *o)
{
	vec4 f, u;
	if (o) {
		UpdateMatrix();
		mat4 m = transpose(world_rot) * o->world_rot;
		f = m * dir;
		u = m * up;
	} else {
		f = dir;
		u = up;
	}
	local_rot.m0.Set(1.0f, 0.0f, 0.0f, 0.0f);
	local_rot.m1.Set(0.0f, 1.0f, 0.0f, 0.0f);
	local_rot.m2.Set(0.0f, 0.0f, 1.0f, 0.0f);
	local_rot.m3.Set(0.0f, 0.0f, 0.0f, 1.0f);
	f.w = 0.0f;
	u.w = 0.0f;
	vec4 z = normalize(f);
	vec4 x = normalize(cross(u, z));
	vec4 y = cross(z, x);
	local_rot = mat4(x, y, z, local_rot.m3);
	SetLocalDirty();
}

void Object::SetColor(float r, float g, float b, float a)
{
	color.Set(r, g, b, a);
}

void Object::SetColor(const vec4 &c)
{
	color = c;
}

const vec4 &Object::GetColor() const
{
	return color;
}

int Object::SetOption(int option, int value)
{
	switch (option) {
	case OPT_ALPH:
		blend_mode = value;
		return 1;
	case OPT_LIGT:
		lighting = value != 0;
		return 1;
	case OPT_ZSRT:
		zsort_mode = clamp(value, ZSORT_NONE, ZSORT_MAX);
		return 1;
	case OPT_DEBG:
		debug = value != 0;
		return 1;
	case OPT_FLIP:
		flip = value;
		return 1;
	}
	return 0;
}

int Object::SetOption(int option, float value)
{
	switch (option) {
	case OPT_ZOFS:
		zsort_offset = value;
		return 1;
	}
	return 0;
}

int Object::SetOption(int option, const string &value)
{
	return 0;
}

int Object::SetOption(int option, const void *data)
{
	return 0;
}

int Object::GetOption(int option, int &value) const
{
	switch (option) {
	case OPT_ALPH:
		value = blend_mode;
		return 1;
	case OPT_LIGT:
		value = lighting;
		return 1;
	case OPT_ZSRT:
		value = zsort_mode;
		return 1;
	case OPT_DEBG:
		value = debug;
		return 1;
	}
	return 0;
}

int Object::GetOption(int option, float &value) const
{
	switch (option) {
	case OPT_ZOFS:
		value = zsort_offset;
		return 1;
	}
	return 0;
}

int Object::GetOption(int option, string &value) const
{
	return 0;
}

int Object::GetOption(int option, void *data, unsigned int size) const
{
	return 0;
}

void *Object::GetUserData(unsigned int id)
{
	map<unsigned int, void *>::const_iterator it = user_data.find(id);
	if (it != user_data.end())
		return it->second;
	return 0;
}

void *Object::SetUserData(unsigned int id, void *data)
{
	map<unsigned int, void *>::const_iterator it = user_data.find(id);
	void *old = (it != user_data.end()) ? it->second : 0;

	user_data[id] = data;
	return old;
}

void *Object::DelUserData(unsigned int id)
{
	map<unsigned int, void *>::iterator it = user_data.find(id);
	if (it != user_data.end()) {
		void *old = (*it).second;
		user_data.erase(it);
		return old;
	}
	return 0;
}

void Object::SetCallback(CallbackType type, Callback fn, void *data)
{
	callbacks[type].push_back(CallbackData(fn, data));
}

void Object::DoCallback(CallbackType type, void *arg)
{
	for (CallbackData *it = callbacks[type].begin(); it != callbacks[type].end(); it++)
		it->fn(this, it->data, arg);
}

void Object::SetSuicideTimer(int time)
{
	if (time > 0)
		suicide_timer = time;
	else
		suicide_timer = 1;
}

int Object::CountDownSuicide()
{
	if (suicide_timer <= 0)
		return 0;
	suicide_timer--;
	return suicide_timer <= 0;
}
