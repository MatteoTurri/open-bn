/*
 * Scene: root object of the scene. Every frame it sorts the object tree by depth into layers and draws it.
 */

#include "programs/bn_asap/scene/scene.h"
#include <algorithm>
#include <list>
#include "programs/bn_asap/gfx/gm_graph.h"
#include "programs/bn_asap/scene/camera.h"

const Camera *Scene::GetCamera() const
{
	return camera;
}

Scene::Scene() : Object(0)
{
	camera = 0;
}

Scene::~Scene()
{}

int Scene::SetOption(int option, int value)
{
	return Object::SetOption(option, value);
}

int Scene::SetOption(int option, float value)
{
	return Object::SetOption(option, value);
}

int Scene::SetOption(int option, const string &value)
{
	return Object::SetOption(option, value);
}

int Scene::GetOption(int option, int &value) const
{
	return Object::GetOption(option, value);
}

int Scene::GetOption(int option, float &value) const
{
	return Object::GetOption(option, value);
}

int Scene::GetOption(int option, string &value) const
{
	return Object::GetOption(option, value);
}

void Scene::RefCamera(Camera *camera)
{
	this->camera = camera;
}

/* The sorter of one frame: the objects of the tree by layer, each layer drawn from the farthest. */
class zsorter {
public:
	/* Drawable node: object and depth key. */
	struct node {
		/* 0x00 */ Object *obj;
		/* 0x04 */ float key;

		node(Object *o, float k)
		{
			obj = o;
			key = k;
		}
	};
	friend bool operator<(const node &a, const node &b) { return a.key < b.key; }

	zsorter(gm_graph &g, Object *root) { draw(g, root); }

private:
	void draw(gm_graph &g, Object *root);
	void sort_objs(Object *root, vector<node> &out);
	void draw_objs(gm_graph &g);

	/* 0x00 */ mat4 view_matrix;
	/* 0x40 */ list<vector<node> > layers;  /* one vector of nodes per layer */
	/* 0x44 */ list<vector<node> >::iterator base_layer;  /* the layer that ZSORT_BACKGROUND ones go before */
	/* 0x48 */ vector<node> empty_layer;  /* copied into every new layer */
}; /* size = 0x60 */

void zsorter::draw(gm_graph &g, Object *root)
{
	view_matrix = g.GetMatrix(GM_MATRIX_VIEW);

	layers.clear();
	layers.push_front(empty_layer);
	base_layer = layers.begin();

	sort_objs(root, *layers.begin());
	draw_objs(g);
}

/* Recursive walk of the object tree that fills the layers. ZSORT_OVERLAY opens a new layer after the others,
   ZSORT_BACKGROUND one before the base layer; children go into the layer of their parent. */
void zsorter::sort_objs(Object *root, vector<node> &out)
{
	const mat4 &world = root->world_mat;
	vec4 p = view_matrix * world.m3;
	vector<node> *target = &out;
	root->zsort_value = p.z;

	if (root->zsort_mode != ZSORT_NONE) {
		switch (root->zsort_mode) {
		case ZSORT_OVERLAY:
			layers.push_back(empty_layer);
			target = &layers.back();
			break;
		case ZSORT_BACKGROUND:
			list<vector<node> >::iterator layer = layers.insert(base_layer, empty_layer);
			target = &*layer;
			break;
		}
	}

	target->push_back(node(root, p.z + root->zsort_offset));

	if (root->children_visible) {
		int count = root->children.size();
		if (count)
			for (int i = 0; i < count; i++)
				sort_objs(root->children[i], *target);
	}
}

void zsorter::draw_objs(gm_graph &g)
{
	for (list<vector<node> >::iterator layer = layers.begin(); layer != layers.end(); layer++) {
		vector<node> &nodes = *layer;
		sort(nodes.begin(), nodes.end());
		for (vector<node>::iterator it = nodes.begin(); it != nodes.end(); ++it) {
			Object *obj = it->obj;
			g.LoadMatrix(GM_MATRIX_MODEL, obj->world_mat);
			g.Scale(obj->GetLocalScale());
			obj->DrawThis(g);
		}
	}
}

void Scene::DrawScene(gm_graph &g)
{
	g.Start();
	g.ShadeModel(GM_SHADE_SMOOTH);
	g.Enable(GM_DITHER, false);
	g.Enable(GM_ANTIALIAS, false);
	g.Enable(GM_CULL_FACE, false);
	g.FrontFace(GM_FACE_FRONT);
	g.Enable(GM_ALPHA_TEST, false);
	g.AlphaFunc(GM_GREATER, 0);
	g.Enable(GM_BLEND, true);
	g.BlendFunc(GM_BLEND_ALPHA);
	g.Enable(GM_DEPTH_TEST, false);
	g.DepthFunc(GM_LEQUAL);
	g.DepthMask(true);
	g.Enable(GM_STENCIL_TEST, false);
	g.StencilFunc(GM_ALWAYS, 0);
	g.StencilOp(GM_STENCIL_KEEP, GM_STENCIL_KEEP, GM_STENCIL_SET);
	g.Enable(GM_FOG, false);
	g.Enable(GM_LIGHTING, false);
	g.Enable(GM_NORMALIZE, false);
	g.Fog(0, vec4(0.0f, 0.0f, 0.5f, 1.0f), 20.0f, 60.0f);
	g.Ambient(0.0f, 0.0f, 0.0f, 1.0f);
	g.Enable(GM_LIGHT0, true);
	g.Light(0, GM_LIGHT_DIRECTIONAL, vec4(1.0f, 1.0f, 1.0f, 1.0f), vec4(1.0f, -1.0f, -1.0f, 1.0f));
	g.Enable(GM_LIGHT0 + 1, true);
	g.Light(1, GM_LIGHT_DIRECTIONAL, vec4(1.0f, 1.0f, 1.0f, 1.0f), vec4(-1.0f, 1.0f, 1.0f, 1.0f));
	g.Diffuse(1.0f, 1.0f, 1.0f, 1.0f);
	g.Specular(1.0f, 1.0f, 1.0f, 1.0f, 0.0f);
	g.Emission(0.0f, 0.0f, 0.0f, 1.0f);
	g.Enable(GM_TEXTURE, true);
	g.TexFunc(GM_TEXFUNC_MODULATE, GM_TEXFUNC_RGBA);
	g.TexFilter(GM_FILTER_LINEAR, GM_FILTER_LINEAR_MIPMAP_LINEAR);
	g.TexWrap(GM_WRAP_CLAMP, GM_WRAP_CLAMP);
	Camera *cam = camera;
	cam->ViewSetup(g);
	g.MatrixMode(GM_MATRIX_MODEL);
	g.LoadIdentity();
	g.SetColorBuffer(GM_DISPLAY_BUFFER);

	zsorter sorter(g, this);
	g.Finish();
}

void Scene::UpdateScene(gm_graph &g)
{
	g.MatrixMode(GM_MATRIX_MODEL);
	g.LoadIdentity();
	DrawChildren(g);
}
