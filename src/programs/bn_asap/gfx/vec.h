/*
 * Vectors, matrices and quaternions (vec2, vec3, vec4, mat4) of the scene and graphics code, with their operations, all
 * inline. Matrices act on column vectors stored as rows: m0..m2 are the axes and m3 is the translation.
 */

#ifndef BN_VEC_H
#define BN_VEC_H

#include <iostream.h>
#include <math.h>
#include "gfx/gmtrig.h"

#define QUAT_EPSILON 0.0005f  /* a quaternion component below this counts as 0 */

/* A quadword aligned to 16 bytes, like a VU0 vector. */
struct vec4 {
	float x, y, z, w;
	vec4() {}
	vec4(float px, float py, float pz, float pw) : x(px), y(py), z(pz), w(pw) {}
	void Set(float px, float py, float pz, float pw)
	{
		x = px;
		y = py;
		z = pz;
		w = pw;
	}
} __attribute__((aligned(16)));

/* Like vec2/vec3/vec4, the default constructor leaves the matrix uninitialized. */
struct mat4 {
	vec4 m0, m1, m2, m3;
	void Set(float m00, float m01, float m02, float m03, float m10, float m11, float m12, float m13, float m20,
	    float m21, float m22, float m23, float m30, float m31, float m32, float m33)
	{
		m0.Set(m00, m01, m02, m03);
		m1.Set(m10, m11, m12, m13);
		m2.Set(m20, m21, m22, m23);
		m3.Set(m30, m31, m32, m33);
	}
	mat4() {}
	mat4(const vec4 &a, const vec4 &b, const vec4 &c, const vec4 &d)
	{
		m0 = a;
		m1 = b;
		m2 = c;
		m3 = d;
	}
	mat4(float m00, float m01, float m02, float m03, float m10, float m11, float m12, float m13, float m20,
	    float m21, float m22, float m23, float m30, float m31, float m32, float m33)
	{
		Set(m00, m01, m02, m03, m10, m11, m12, m13, m20, m21, m22, m23, m30, m31, m32, m33);
	}
};

struct vec2 {
	float x, y;
	vec2() {}
};

struct vec3 {
	float x, y, z;
	vec3() {}
};

inline ostream &operator<<(ostream &os, const vec2 &v)
{
	return os << v.x << " " << v.y;
}

inline ostream &operator<<(ostream &os, const vec3 &v)
{
	return os << v.x << " " << v.y << " " << v.z;
}

inline ostream &operator<<(ostream &os, const vec4 &v)
{
	return os << v.x << " " << v.y << " " << v.z << " " << v.w;
}

inline ostream &operator<<(ostream &os, const mat4 &m)
{
	return os << m.m0 << "\n" << m.m1 << "\n" << m.m2 << "\n" << m.m3;
}

inline vec4 operator+(const vec4 &a, const vec4 &b)
{
	return vec4(a.x + b.x, a.y + b.y, a.z + b.z, a.w + b.w);
}

inline vec4 operator-(const vec4 &a, const vec4 &b)
{
	return vec4(a.x - b.x, a.y - b.y, a.z - b.z, a.w - b.w);
}

inline vec4 operator-(const vec4 &v)
{
	return vec4(-v.x, -v.y, -v.z, -v.w);
}

inline vec4 operator*(const vec4 &a, const vec4 &b)
{
	return vec4(a.x * b.x, a.y * b.y, a.z * b.z, a.w * b.w);
}

inline vec4 operator*(const vec4 &v, float s)
{
	return vec4(v.x * s, v.y * s, v.z * s, v.w * s);
}

inline vec4 operator*(float s, const vec4 &v)
{
	return vec4(v.x * s, v.y * s, v.z * s, v.w * s);
}

inline float dot(const vec4 &a, const vec4 &b)
{
	return a.x * b.x + a.y * b.y + a.z * b.z;
}

inline vec4 cross(const vec4 &a, const vec4 &b)
{
	return vec4(a.y * b.z - b.y * a.z, a.z * b.x - b.z * a.x, a.x * b.y - b.x * a.y, a.w);
}

inline float length(const vec4 &v)
{
	return sqrtf(v.x * v.x + v.y * v.y + v.z * v.z);
}

inline vec4 operator/(const vec4 &v, float s)
{
	if (s == 0.0f)
		return v;
	s = 1.0 / s;
	return vec4(v.x * s, v.y * s, v.z * s, v.w * s);
}

inline vec4 &operator+=(vec4 &a, const vec4 &b)
{
	a.x += b.x;
	a.y += b.y;
	a.z += b.z;
	a.w += b.w;
	return a;
}

inline vec4 &operator-=(vec4 &a, const vec4 &b)
{
	a.x -= b.x;
	a.y -= b.y;
	a.z -= b.z;
	a.w -= b.w;
	return a;
}

inline vec4 &operator*=(vec4 &a, const vec4 &b)
{
	a.x *= b.x;
	a.y *= b.y;
	a.z *= b.z;
	a.w *= b.w;
	return a;
}

inline vec4 &operator*=(vec4 &a, float s)
{
	a.x *= s;
	a.y *= s;
	a.z *= s;
	a.w *= s;
	return a;
}

inline vec4 &operator/=(vec4 &a, float s)
{
	if (s == 0.0f)
		return a;
	s = 1.0 / s;
	a.x *= s;
	a.y *= s;
	a.z *= s;
	a.w *= s;
	return a;
}

inline vec4 normalize(const vec4 &v)
{
	float len = sqrtf(v.x * v.x + v.y * v.y + v.z * v.z);
	if (len == 0.0f)
		return v;
	len = 1.0 / len;
	return vec4(v.x * len, v.y * len, v.z * len, v.w);
}

inline vec4 interp(const vec4 &a, const vec4 &b, float t)
{
	return vec4((b.x - a.x) * t + a.x, (b.y - a.y) * t + a.y, (b.z - a.z) * t + a.z, a.w);
}

inline vec4 clamp(const vec4 &v, float lo, float hi)
{
	return vec4(v.x < lo ? lo : (hi < v.x ? hi : v.x), v.y < lo ? lo : (hi < v.y ? hi : v.y),
	    v.z < lo ? lo : (hi < v.z ? hi : v.z), v.w);
}

inline vec4 min(const vec4 &v, float s)
{
	return vec4(s < v.x ? s : v.x, s < v.y ? s : v.y, s < v.z ? s : v.z, v.w);
}

inline vec4 max(const vec4 &v, float s)
{
	return vec4(v.x < s ? s : v.x, v.y < s ? s : v.y, v.z < s ? s : v.z, v.w);
}

inline float dot4(const vec4 &a, const vec4 &b)
{
	return a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w;
}

inline float length4(const vec4 &v)
{
	return sqrtf(v.x * v.x + v.y * v.y + v.z * v.z + v.w * v.w);
}

inline vec4 normalize4(const vec4 &v)
{
	float len = sqrtf(v.x * v.x + v.y * v.y + v.z * v.z + v.w * v.w);
	if (len == 0.0f)
		return v;
	len = 1.0 / len;
	return vec4(v.x * len, v.y * len, v.z * len, v.w * len);
}

inline vec4 interp4(const vec4 &a, const vec4 &b, float t)
{
	return vec4((b.x - a.x) * t + a.x, (b.y - a.y) * t + a.y, (b.z - a.z) * t + a.z, (b.w - a.w) * t + a.w);
}

inline vec4 clamp4(const vec4 &v, float lo, float hi)
{
	return vec4(v.x < lo ? lo : (hi < v.x ? hi : v.x), v.y < lo ? lo : (hi < v.y ? hi : v.y),
	    v.z < lo ? lo : (hi < v.z ? hi : v.z), v.w < lo ? lo : (hi < v.w ? hi : v.w));
}

inline vec4 min4(const vec4 &v, float s)
{
	return vec4(s < v.x ? s : v.x, s < v.y ? s : v.y, s < v.z ? s : v.z, s < v.w ? s : v.w);
}

inline vec4 max4(const vec4 &v, float s)
{
	return vec4(v.x < s ? s : v.x, v.y < s ? s : v.y, v.z < s ? s : v.z, v.w < s ? s : v.w);
}

inline vec4 apply(const mat4 &m, const vec4 &v, float w);
inline mat4 multiply(const mat4 &a, const mat4 &b);

inline vec4 operator*(const mat4 &m, const vec4 &v)
{
	return apply(m, v, 1.0f);
}

inline mat4 operator*(const mat4 &a, const mat4 &b)
{
	return multiply(a, b);
}

inline mat4 &operator*=(mat4 &a, const mat4 &b)
{
	a = a * b;
	return a;
}

inline vec4 apply(const mat4 &m, const vec4 &v, float w)
{
	return m.m0 * v.x + m.m1 * v.y + m.m2 * v.z + m.m3 * w;
}

inline vec4 apply4(const mat4 &m, const vec4 &v)
{
	return apply(m, v, v.w);
}

inline mat4 multiply(const mat4 &a, const mat4 &b)
{
	const vec4 &r0 = apply4(a, b.m0);
	return mat4(r0, apply4(a, b.m1), apply4(a, b.m2), apply4(a, b.m3));
}

inline mat4 transpose(const mat4 &m)
{
	return mat4(m.m0.x, m.m1.x, m.m2.x, m.m3.x, m.m0.y, m.m1.y, m.m2.y, m.m3.y, m.m0.z, m.m1.z, m.m2.z, m.m3.z,
	    m.m0.w, m.m1.w, m.m2.w, m.m3.w);
}

/* Inverse of a translate-rotate-scale matrix: transposed rotation scaled by
   1/|row|^2, translation = -t projected on the rows. */
inline mat4 inverse_trs(const mat4 &m)
{
	float ix = 1.0f / dot(m.m0, m.m0);
	float iy = 1.0f / dot(m.m1, m.m1);
	float iz = 1.0f / dot(m.m2, m.m2);
	float tx = -m.m3.x;
	float ty = -m.m3.y;
	float tz = -m.m3.z;
	return mat4(m.m0.x * ix, m.m1.x * iy, m.m2.x * iz, 0.0f, m.m0.y * ix, m.m1.y * iy, m.m2.y * iz, 0.0f,
	    m.m0.z * ix, m.m1.z * iy, m.m2.z * iz, 0.0f, (m.m0.x * tx + m.m0.y * ty + m.m0.z * tz) * ix,
	    (m.m1.x * tx + m.m1.y * ty + m.m1.z * tz) * iy, (m.m2.x * tx + m.m2.y * ty + m.m2.z * tz) * iz, 1.0f);
}

/* Inverse of a translate-rotate matrix (orthonormal rotation): transposed
   rotation and projected translation, no rescaling. */
inline mat4 inverse_tr(const mat4 &m)
{
	float tx = -m.m3.x;
	float ty = -m.m3.y;
	float tz = -m.m3.z;
	return mat4(m.m0.x, m.m1.x, m.m2.x, 0.0f, m.m0.y, m.m1.y, m.m2.y, 0.0f, m.m0.z, m.m1.z, m.m2.z, 0.0f,
	    m.m0.x * tx + m.m0.y * ty + m.m0.z * tz, m.m1.x * tx + m.m1.y * ty + m.m1.z * tz,
	    m.m2.x * tx + m.m2.y * ty + m.m2.z * tz, 1.0f);
}

inline const mat4 &mat4_identity();

/* General inverse by Gauss-Jordan elimination; the identity if the matrix is singular. */
inline mat4 inverse(const mat4 &m)
{
	float a[4][4], b[4][4];
	float piv = 0.0f;
	int i, j, k;
	for (i = 0; i < 4; i++)
		for (j = 0; j < 4; j++) {
			a[i][j] = ((const float *)((const char *)&m + (i << 4)))[j];
			b[i][j] = (i == j) ? 1.0f : 0.0f;
		}
	for (i = 0; i < 4; i++) {
		for (j = i; j < 4; j++) {
			piv = a[j][i];
			if (piv != 0.0)
				break;
		}
		if (j == 4)
			return mat4_identity();
		if (j != i)
			for (k = 0; k < 4; k++) {
				float t;
				t = a[i][k];
				a[i][k] = a[j][k];
				a[j][k] = t;
				t = b[i][k];
				b[i][k] = b[j][k];
				b[j][k] = t;
			}
		for (j = 0; j < 4; j++) {
			if (j == i)
				a[i][j] = 1.0f;
			if (i < j)
				a[i][j] /= piv;
			b[i][j] /= piv;
		}
		for (j = 0; j < 4; j++)
			if (j != i) {
				piv = a[j][i];
				for (k = 0; k < 4; k++) {
					if (k == i)
						a[j][k] = 0.0f;
					if (i < k)
						a[j][k] -= a[i][k] * piv;
					b[j][k] -= b[i][k] * piv;
				}
			}
	}
	mat4 r;
	for (i = 0; i < 4; i++)
		for (j = 0; j < 4; j++) {
			float *rp = (float *)&r;
			((float *)((char *)rp + (i << 4)))[j] = b[i][j];
		}
	return r;
}

static mat4 identity_matrix(1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f,
    1.0f);

inline const mat4 &mat4_identity()
{
	return identity_matrix;
}

inline mat4 mat4_translate(float x, float y, float z);
inline mat4 mat4_scale(float x, float y, float z);
inline mat4 mat4_quat(float x, float y, float z, float w);

inline mat4 mat4_translate(const vec4 &v)
{
	return mat4_translate(v.x, v.y, v.z);
}

inline mat4 mat4_translate(float x, float y, float z)
{
	return mat4(1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, x, y, z, 1.0f);
}

inline mat4 mat4_scale(const vec4 &v)
{
	return mat4_scale(v.x, v.y, v.z);
}

inline mat4 mat4_scale(float x, float y, float z)
{
	return mat4(x, 0.0f, 0.0f, 0.0f, 0.0f, y, 0.0f, 0.0f, 0.0f, 0.0f, z, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f);
}

inline mat4 mat4_quat(const vec4 &q)
{
	return mat4_quat(q.x, q.y, q.z, q.w);
}

inline mat4 mat4_quat(float x, float y, float z, float w)
{
	float x2 = x + x;
	float w2 = w + w;
	float z2 = z + z;
	float y2 = y + y;
	return mat4(1.0f - y2 * y - z2 * z, x2 * y + w2 * z, z2 * x - w2 * y, 0.0f, x2 * y - w2 * z,
	    1.0f - x2 * x - z2 * z, y2 * z + w2 * x, 0.0f, z2 * x + w2 * y, y2 * z - w2 * x, 1.0f - x2 * x - y2 * y,
	    0.0f, 0.0f, 0.0f, 0.0f, 1.0f);
}

/* Sine and cosine from the tables of gfx/gmtrig.h; the angles are in radians. */
inline float table_sin(float angle)
{
	return gmGetTableSin((int)(angle * 32768.0f / 3.14159274f));
}

inline float table_cos(float angle)
{
	return gmGetTableCos((int)(angle * 32768.0f / 3.14159274f));
}

inline mat4 mat4_rotate(float angle, const vec4 &axis)
{
	float half = angle * 0.5f;
	vec4 q = normalize(axis) * table_sin(half);
	return mat4_quat(q.x, q.y, q.z, table_cos(half));
}

inline mat4 mat4_rotate(float angle, float x, float y, float z)
{
	return mat4_rotate(angle, vec4(x, y, z, 1.0f));
}

inline mat4 mat4_rotate_x(float angle)
{
	float c = table_cos(angle);
	float s = table_sin(angle);
	return mat4(1.0f, 0.0f, 0.0f, 0.0f, 0.0f, c, s, 0.0f, 0.0f, -s, c, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f);
}

inline mat4 mat4_rotate_y(float angle)
{
	float c = table_cos(angle);
	float s = table_sin(angle);
	return mat4(c, 0.0f, -s, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, s, 0.0f, c, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f);
}

inline mat4 mat4_rotate_z(float angle)
{
	float c = table_cos(angle);
	float s = table_sin(angle);
	return mat4(c, s, 0.0f, 0.0f, -s, c, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f);
}

inline mat4 mat4_rotate_yxz(const vec4 &v)
{
	return mat4_rotate_y(v.y) * mat4_rotate_x(v.x) * mat4_rotate_z(v.z);
}

inline mat4 mat4_rotate_yxz(float x, float y, float z)
{
	return mat4_rotate_y(y) * mat4_rotate_x(x) * mat4_rotate_z(z);
}

inline mat4 mat4_rotate_zyx(const vec4 &v)
{
	return mat4_rotate_z(v.z) * mat4_rotate_y(v.y) * mat4_rotate_x(v.x);
}

inline mat4 mat4_rotate_zyx(float x, float y, float z)
{
	return mat4_rotate_z(z) * mat4_rotate_y(y) * mat4_rotate_x(x);
}

/* The unit quaternion of a rotation matrix, from the squares of its components (Shepperd's method).
   When w is near 0 the signs of x, y and z come from the off-diagonal elements. */
inline vec4 quat_from_mat4(const mat4 &m)
{
	float xx = (m.m0.x - m.m1.y - m.m2.z + 1.0f) * 0.25f;
	float yy = (m.m1.y - m.m2.z - m.m0.x + 1.0f) * 0.25f;
	float zz = (m.m2.z - m.m0.x - m.m1.y + 1.0f) * 0.25f;
	float w = sqrtf(1.0f - xx - yy - zz);
	if (w >= QUAT_EPSILON) {
		float s = 0.25f / w;
		return vec4((m.m1.z - m.m2.y) * s, (m.m2.x - m.m0.z) * s, (m.m0.y - m.m1.x) * s, w);
	}
	float x = sqrtf(xx);
	float y = sqrtf(yy);
	float z = sqrtf(zz);
	if (z >= QUAT_EPSILON) {
		if (m.m0.y < 0.0f) {
			if (m.m1.z < 0.0f)
				y = -y;
			else
				x = -x;
		} else if (m.m1.z < 0.0f) {
			z = -z;
		}
	} else if (m.m0.y < 0.0f) {
		x = -x;
	}
	return vec4(x, y, z, 0.0f);
}

/* The three angles of a quaternion, for a rotation composed as Z * Y * X. */
inline vec4 quat_to_rotzyx(const vec4 &q)
{
	float qx = q.x, qy = q.y, qz = q.z, qw = q.w;
	float sp = 2.0f * qw * qy - 2.0f * qz * qx;
	float ey, rn, rd, yn, yd;
	if (sp <= 0.99995 && sp >= -0.99995) {
		yn = 2.0f * qx * qy + 2.0f * qw * qz;
		yd = 1.0f - 2.0f * qy * qy - 2.0f * qz * qz;
		rd = 1.0f - 2.0f * qx * qx - 2.0f * qy * qy;
		rn = 2.0f * qy * qz + 2.0f * qw * qx;
		ey = asinf(sp);
	} else {
		rn = 0.0f;
		yd = 1.0f - 2.0f * qx * qx - 2.0f * qz * qz;
		rd = 1.0f;
		yn = 2.0f * qw * qz - 2.0f * qx * qy;
		ey = atan2f(sp, 1.0f - 2.0f * qx * qx - 2.0f * qy * qy);
	}
	float ex = atan2f(rn, rd);
	return vec4(ex, ey, atan2f(yn, yd), 1.0f);
}

/* The same for a rotation composed as Y * X * Z. */
inline vec4 quat_to_rotyxz(const vec4 &q)
{
	float qx = q.x, qy = q.y, qz = q.z, qw = q.w;
	float sp = 2.0f * qw * qx - 2.0f * qy * qz;
	float ex, zn, zd, yn, yd;
	if (sp <= 0.99995 && sp >= -0.99995) {
		zd = 1.0f - 2.0f * qx * qx - 2.0f * qz * qz;
		zn = 2.0f * qx * qy + 2.0f * qw * qz;
		yn = 2.0f * qz * qx + 2.0f * qw * qy;
		yd = 1.0f - 2.0f * qx * qx - 2.0f * qy * qy;
		ex = asinf(sp);
	} else {
		zn = 0.0f;
		yd = 1.0f - 2.0f * qy * qy - 2.0f * qz * qz;
		zd = 1.0f;
		yn = 2.0f * qw * qy - 2.0f * qz * qx;
		ex = atan2f(sp, 1.0f - 2.0f * qx * qx - 2.0f * qz * qz);
	}
	return vec4(ex, atan2f(yn, yd), atan2f(zn, zd), 1.0f);
}

inline mat4 mat4_viewport(float x, float y, float w, float h, float n, float f)
{
	w *= 0.5f;
	h *= -0.5f;
	x += w;
	y -= h;
	float d = f - n;
	float z = f + n;
	return mat4(w, 0.0f, 0.0f, 0.0f, 0.0f, h, 0.0f, 0.0f, 0.0f, 0.0f, d * 0.5f, 0.0f, x, y, z * 0.5f, 1.0f);
}

inline mat4 mat4_perspective(float fov, float aspect, float n, float f)
{
	float cot = 1.0f / tanf(fov * 0.5f);
	float a = (f + n) / (n - f);
	float b = 2.0f * f * n / (n - f);
	return mat4(cot / aspect, 0.0f, 0.0f, 0.0f, 0.0f, cot, 0.0f, 0.0f, 0.0f, 0.0f, a, -1.0f, 0.0f, 0.0f, b, 0.0f);
}

/* mat4_perspective from the tangent of half the vertical field of view. */
inline mat4 mat4_perspective_tan(float t, float aspect, float n, float f)
{
	float cot = 1.0f / t;
	return mat4(cot / aspect, 0.0f, 0.0f, 0.0f, 0.0f, cot, 0.0f, 0.0f, 0.0f, 0.0f, (f + n) / (n - f), -1.0f, 0.0f,
	    0.0f, 2.0f * f * n / (n - f), 0.0f);
}

inline mat4 mat4_frustum(float l, float r, float b, float t, float n, float f)
{
	float ix = 1.0f / (r - l);
	float iy = 1.0f / (t - b);
	float n2 = 2.0f * n;
	float iz = 1.0f / (f - n);
	return mat4(n2 * ix, 0.0f, 0.0f, 0.0f, 0.0f, n2 * iy, 0.0f, 0.0f, (r + l) * ix, (t + b) * iy, -(f + n) * iz,
	    -1.0f, 0.0f, 0.0f, -2.0f * f * n * iz, 0.0f);
}

inline mat4 mat4_ortho(float l, float r, float b, float t, float n, float f)
{
	float ix = 1.0f / (r - l);
	float iy = 1.0f / (t - b);
	float iz = 1.0f / (f - n);
	return mat4(2.0f * ix, 0.0f, 0.0f, 0.0f, 0.0f, 2.0f * iy, 0.0f, 0.0f, 0.0f, 0.0f, -2.0f * iz, 0.0f,
	    -(r + l) * ix, -(t + b) * iy, -(f + n) * iz, 1.0f);
}

inline mat4 mat4_look_at(const vec4 &eye, const vec4 &center, const vec4 &up)
{
	vec4 f = normalize(center - eye);
	vec4 u = normalize(up);
	vec4 s = normalize(cross(f, u));
	u = cross(s, f);
	return mat4(s.x, u.x, -f.x, 0.0f, s.y, u.y, -f.y, 0.0f, s.z, u.z, -f.z, 0.0f, -dot(eye, s), -dot(eye, u),
	    dot(eye, f), 1.0f);
}

inline mat4 mat4_look_at(float ex, float ey, float ez, float cx, float cy, float cz, float ux, float uy, float uz)
{
	return mat4_look_at(vec4(ex, ey, ez, 1.0f), vec4(cx, cy, cz, 1.0f), vec4(ux, uy, uz, 1.0f));
}

#endif
