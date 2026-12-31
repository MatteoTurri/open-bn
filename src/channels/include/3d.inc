/*
 * The objects of a page: how they are created, placed, drawn and animated.
 */

#include <core>

// Curves of the Anim* natives
const ANIM_FUNC_LINEAR = 1;
const ANIM_FUNC_SLOWER = 2;      // square root
const ANIM_FUNC_FASTER = 3;      // square
const ANIM_FUNC_INTERPOLATE = 4; // cubic Hermite
const ANIM_FUNC_ANGULER = 5;     // half a sine: slow at both ends
const ANIM_FUNC_EXPONENT = 6;    // exponential approach

// Animations of an object
const ANIM_MOVE = 0;   // AnimMoveLine, AnimMoveHermite
const ANIM_ROTATE = 1; // AnimRotate, AnimQuat
const ANIM_SCALE = 2;  // AnimScale
const ANIM_COLOR = 3;  // AnimColor
const ANIM_TIMER = 4;  // AnimTimerManager

// Results of AnimGetState
const ANIM_DONE = 0; // or no such animation
const ANIM_DELAY = 1;
const ANIM_RUN = 2;

// "HALN" and "VALN" of a text
const ALIGN_LEFT = 0;
const ALIGN_CENTER = 1;
const ALIGN_RIGHT = 2;
const ALIGN_BASELINE = 3;
const ALIGN_TOP = 4;
const ALIGN_BOTTOM = 5;

// "ZSRT": the layer of an object
const ZSORT_NONE = 0;       // the layer of its parent
const ZSORT_OVERLAY = 3;    // after the others
const ZSORT_BACKGROUND = 4; // before the others

// "TYPE" of a solid; "FACE" of a solid, a mesh or a model
const PRIM_CUBE = 0;
const PRIM_BALL = 1;
const PRIM_CONE = 7;
const FACE_FRONT = 1;
const FACE_BOTH = 3;

// "TYPE" of a mesh and of particles
const MESH_BILINEAR = 17; // flat between its points
const MESH_BICUBIC = 51;  // smooth
const PARTICLE_QUADS = 0; // a square for each
const PARTICLE_POINTS = 1;

// Options named with 64 ("TW64", "LM64", "LS64", ...) are in 1/64 pixel: pixels * 64

// "FSIZ" in pixels; "ZOFS" added to the depth; "LEVL" blur, 0 to 16; "FDEG" fading edge

// "PIXT" alpha test + 16 * depth test; "PIXW" what is written, 31 all

// "ALPH": blend modes
const BLEND_COPY = 0;
const BLEND_ALPHA = 1;
const BLEND_ADD = 2;
const BLEND_SUB = 3;
const BLEND_KEEP = 4; // draws nothing
const BLEND_MODULATE = 5; // the screen times alpha
const BLEND_DARKEN = 6; // the screen times 1 - alpha
const BLEND_BRIGHTEN = 7; // the screen times 1 + alpha
const BLEND_DIFFERENCE = 8; // the screen minus the object, times alpha
const BLEND_CONTRAST = 9; // the same, added to the screen
const BLEND_DEST_ALPHA = 0x100; // flag: alpha of the screen
const BLEND_FIX_ALPHA = 0x200; // flag: alpha 1.0
const BLEND_SWAP = 0x1000; // flag: the screen over the object

// Results of ScriptState
const SCRIPT_NONE = 0;     // no script
const SCRIPT_RUNNING = 1;
const SCRIPT_FINISHED = 2;

stock Float:g_pi = 3.141592;

native Self();
// Parent, scene, camera and 2D display of obj (0: this object)
native Parent(obj);
native Scene(obj);
native Camera(obj);
native SetScreen(obj, Float:width, Float:height, Float:distance); // of the camera of its scene
native Disp2D(obj);
native IsValidObject(obj);
native Destroy(obj);

native CreateNull(parent);
native CreatePlane(parent);
native CreatePlane3x3(parent);
native CreateLabel(parent);
native CreateTextbox(parent);
native CreateEdit(parent);
native CreateCrystal(parent);
native CreateDefocus(parent);
native CreateParticle(parent);
native CreateModel(parent);
native CreatePrim(parent);
native CreateStar(parent);
native CreateCloud(parent);
// A path: the curve through its nodes
native CreateHermite(parent);
// Value of "FONT" of a text
native FontID(font);

native Show(obj);
native Hide(obj);
native ShowChildren(obj);
native HideChildren(obj);
native SetPos(obj, Float:x, Float:y, Float:z, ref);
native GetPos(obj, &Float:x=0.0, &Float:y=0.0, &Float:z=0.0, ref);
// A point of obj, seen from ref
native GetOffPos(obj, &Float:x, &Float:y, &Float:z, Float:off_x, Float:off_y, Float:off_z, ref);
// order: 0 rotates in the order Y, X, Z, 1 in the order Z, Y, X
native SetRot(obj, Float:x, Float:y, Float:z, ref, order);
// order: 0 rotates in the order Y, X, Z, 1 in the order Z, Y, X
native GetRot(obj, &Float:x=0.0, &Float:y=0.0, &Float:z=0.0, ref, order);
// The same, as a quaternion
native SetQuat(obj, Float:x, Float:y, Float:z, Float:w, ref);
native GetQuat(obj, &Float:x, &Float:y, &Float:z, &Float:w, ref);
// Between a and b: t from 0.0 to 1.0
native QuatInterp(&Float:x, &Float:y, &Float:z, &Float:w, Float:ax, Float:ay, Float:az, Float:aw,
		Float:bx, Float:by, Float:bz, Float:bw, Float:t);
// A by b
native QuatMultiply(&Float:x, &Float:y, &Float:z, &Float:w, Float:ax, Float:ay, Float:az, Float:aw,
		Float:bx, Float:by, Float:bz, Float:bw);
native SetScale(obj, Float:x, Float:y, Float:z);
native GetScale(obj, &Float:x=0.0, &Float:y=0.0, &Float:z=0.0);
// The scale of obj without its children
native SetLocalScale(obj, Float:x, Float:y, Float:z);
native GetLocalScale(obj, &Float:x=0.0, &Float:y=0.0, &Float:z=0.0);
// Turns obj towards a point of target; its top towards one of up_obj (0: Y axis)
native LookAt(obj, target, Float:at_x, Float:at_y, Float:at_z, up_obj, Float:up_x, Float:up_y, Float:up_z);
// Turns obj along (x, y, z), a vector in the frame of ref
native SetDir(obj, Float:x, Float:y, Float:z, Float:up_x, Float:up_y, Float:up_z, ref);
native SetClipRange(obj, Float:near, Float:far);
// The virtual screen of the camera of its scene
native GetScreen(obj, &Float:width, &Float:height, &Float:depth);

native SetColor(obj, Float:r, Float:g, Float:b, Float:a);
#if KIT < 7 || KIT == 8
native GetColor(obj, &Float:r=0.0, &Float:g=0.0, &Float:b=0.0, &Float:a=0.0);
#else
native GetColor(obj, &Float:r=0.0, &Float:g=0.0, &Float:b=0.0, &Float:a);
#endif
#if KIT < 7 // Small 1.8.4 has no {Float,_}
native SetTexture(obj, texture, option);
native SetOptionP(obj, option, const data[]);
native SetOptionI(obj, option, value, ...);
native SetOptionF(obj, option, Float:value, ...);
native SetPubVar(obj, const name[], value);
#else
native SetOptionI(obj, option, {Float,_}:value, {Float,_}:...);
native SetOptionF(obj, option, Float:value, {Float,_}:...);
native SetPubVar(obj, const name[], {Float,_}:value);
#if KIT < 8
native SetTexture(obj, {Float,_}:texture, option);
native SetOptionP(obj, option, const {Float,_}:data[]);
#else
native SetTexture(obj, {Float,_}:texture, option, tex_mode = -1);
native SetOptionP(obj, option, const {Float,_}:data[], cells);
#endif
#endif
native SetModel(obj, model);
// Nodes of a path; loop closes it
native InitNodeArray(obj, count, loop);
native SetNodePos(obj, Float:x, Float:y, Float:z, node);
// The point at t of the path, from 0.0 to 1.0
native GetPosHermite(obj, &Float:x, &Float:y, &Float:z, Float:t, count);
native GetOptionI(obj, option, &value);
#if KIT < 7
native GetOptionF(obj, option, &Float:value, ...);
#else
native GetOptionF(obj, option, &Float:value, {Float,_}:...);
#endif
native SetOptionS(obj, option, const str[]);
// "RECT" of a text: valid, x, y, width, height in 1/64 pixel
native GetOptionP(obj, option, const data[], cells);
native GetOptionS(obj, option, value[], maxlength);
native SetItemOptionI(obj, item, option, value);
native SetItemOptionF(obj, item, option, Float:value, ...);

// duration and delay in milliseconds
native AnimMoveLine(obj, Float:x, Float:y, Float:z, Float:duration, Float:delay, curve);
// Starts from the velocity of the move under way, times velocity_scale
native AnimMoveHermite(obj, Float:x, Float:y, Float:z, Float:duration, Float:delay, curve, Float:velocity_scale);
// AnimMod*: another end for the animation under way; without one, at once
native AnimModMove(obj, Float:x, Float:y, Float:z);
native AnimRotate(obj, Float:x, Float:y, Float:z, Float:duration, Float:delay, curve, order);
native AnimQuat(obj, Float:x, Float:y, Float:z, Float:w, Float:duration, Float:delay, curve);
native AnimModQuat(obj, Float:x, Float:y, Float:z, Float:w);
native AnimScale(obj, Float:x, Float:y, Float:z, Float:duration, Float:delay, curve);
native AnimModScale(obj, Float:x, Float:y, Float:z);
native AnimColor(obj, Float:r, Float:g, Float:b, Float:a, Float:duration, Float:delay, curve);
native AnimModColor(obj, Float:r, Float:g, Float:b, Float:a);
// A bare timer (ANIM_TIMER)
native AnimTimerManager(obj, Float:duration, Float:delay, curve);
#if KIT < 7
// Advances the animation by one frame and gives its value
native Float:AnimDoTimer(obj, anim);
#endif
native AnimGetState(obj, anim);
// From 0.0 to 1.0, as float bits
native AnimGetCurrTime(obj, anim);

// Without a file, a function of this one
native AttachScript(obj, const func[] = "", const file[] = "", const arg[] = "");
// Ends the script of obj
native Abort(obj);
native ScriptState(obj);
// An argument of this script; 1 when it exists
native GetArg(const name[], value[], maxlength);
native GetPubVar(obj, const name[]);

// The first four characters, as a number
/* @line 1:224 2:225 3:230 4:226 5:233 6a:232 6:222 8:551 */
stock TAG(fourcc[])
{
	return swapchars(fourcc[0]);
}

// 16 bytes in 4 cells, lowest byte first
/* @line 5:238 6a:237 6:227 8:556 */
stock pack_color_bytes(packed[4], bytes[16])
{
	for(new i; i < 4; i++) {
		for(new j; j < 4; j++)
		{
			packed{i * 4 + 3 - j} = bytes[i * 4 + j];
		}
	}
}
