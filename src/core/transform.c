#include "transform.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#ifndef CDR_PI
#define CDR_PI 3.14159265358979323846
#endif

static float cdr_deg_to_rad(float degrees)
{
    return degrees * (float)CDR_PI / 180.0f;
}

static float cdr_rad_to_deg(float radians)
{
    return radians * 180.0f / (float)CDR_PI;
}

void cdr_transform_identity(CDR_Transform *t)
{
    if (!t)
        return;

    memset(t, 0, sizeof(*t));

    t->m[0] = 1.0f;
    t->m[1] = 0.0f;
    t->m[2] = 0.0f;
    t->m[3] = 1.0f;
    t->m[4] = 0.0f;
    t->m[5] = 0.0f;

    t->x = 0.0f;
    t->y = 0.0f;

    t->scale_x = 1.0f;
    t->scale_y = 1.0f;

    t->rotation = 0.0f;

    t->skew_x = 0.0f;
    t->skew_y = 0.0f;

    t->origin_x = 0.0f;
    t->origin_y = 0.0f;

    t->has_matrix = 1;
    t->has_decomposed = 1;
    t->has_origin = 0;

    t->is_identity = 1;
    t->is_flipped_x = 0;
    t->is_flipped_y = 0;
}

void cdr_transform_translate(CDR_Transform *t, float x, float y)
{
    if (!t)
        return;

    cdr_transform_identity(t);

    t->m[4] = x;
    t->m[5] = y;

    t->x = x;
    t->y = y;

    t->is_identity = (x == 0.0f && y == 0.0f);
}

void cdr_transform_scale(CDR_Transform *t, float sx, float sy)
{
    if (!t)
        return;

    cdr_transform_identity(t);

    t->m[0] = sx;
    t->m[3] = sy;

    t->scale_x = sx;
    t->scale_y = sy;

    t->is_identity = (sx == 1.0f && sy == 1.0f);
    t->is_flipped_x = (sx < 0.0f);
    t->is_flipped_y = (sy < 0.0f);
}

void cdr_transform_rotate(CDR_Transform *t, float degrees)
{
    if (!t)
        return;

    float r = cdr_deg_to_rad(degrees);
    float c = cosf(r);
    float s = sinf(r);

    cdr_transform_identity(t);

    t->m[0] = c;
    t->m[1] = s;
    t->m[2] = -s;
    t->m[3] = c;

    t->rotation = degrees;

    t->is_identity = (degrees == 0.0f);
}

void cdr_transform_skew(CDR_Transform *t, float skew_x_degrees, float skew_y_degrees)
{
    if (!t)
        return;

    cdr_transform_identity(t);

    float kx = tanf(cdr_deg_to_rad(skew_x_degrees));
    float ky = tanf(cdr_deg_to_rad(skew_y_degrees));

    /*
     * Skew matrix:
     *
     * | 1  kx 0 |
     * | ky 1  0 |
     * | 0  0  1 |
     */
    t->m[0] = 1.0f;
    t->m[1] = ky;
    t->m[2] = kx;
    t->m[3] = 1.0f;
    t->m[4] = 0.0f;
    t->m[5] = 0.0f;

    t->skew_x = skew_x_degrees;
    t->skew_y = skew_y_degrees;

    t->is_identity = (skew_x_degrees == 0.0f && skew_y_degrees == 0.0f);
}

void cdr_transform_multiply(
    CDR_Transform *out,
    const CDR_Transform *a,
    const CDR_Transform *b)
{
    if (!out || !a || !b)
        return;

    CDR_Transform r;
    cdr_transform_identity(&r);

    /*
     * Matrix multiplication:
     *
     * out = a * b
     *
     * Using:
     * | a0 a2 a4 |   | b0 b2 b4 |
     * | a1 a3 a5 | * | b1 b3 b5 |
     * | 0  0  1  |   | 0  0  1  |
     */
    r.m[0] = a->m[0] * b->m[0] + a->m[2] * b->m[1];
    r.m[1] = a->m[1] * b->m[0] + a->m[3] * b->m[1];

    r.m[2] = a->m[0] * b->m[2] + a->m[2] * b->m[3];
    r.m[3] = a->m[1] * b->m[2] + a->m[3] * b->m[3];

    r.m[4] = a->m[0] * b->m[4] + a->m[2] * b->m[5] + a->m[4];
    r.m[5] = a->m[1] * b->m[4] + a->m[3] * b->m[5] + a->m[5];

    r.has_matrix = 1;
    r.has_decomposed = 0;
    r.is_identity = cdr_transform_is_identity(&r);

    cdr_transform_decompose(&r);

    *out = r;
}

void cdr_transform_apply_point(
    const CDR_Transform *t,
    float x,
    float y,
    float *out_x,
    float *out_y)
{
    if (!t)
        return;

    float tx = t->m[0] * x + t->m[2] * y + t->m[4];
    float ty = t->m[1] * x + t->m[3] * y + t->m[5];

    if (out_x)
        *out_x = tx;

    if (out_y)
        *out_y = ty;
}

int cdr_transform_is_identity(const CDR_Transform *t)
{
    if (!t)
        return 1;

    return t->m[0] == 1.0f &&
           t->m[1] == 0.0f &&
           t->m[2] == 0.0f &&
           t->m[3] == 1.0f &&
           t->m[4] == 0.0f &&
           t->m[5] == 0.0f;
}

void cdr_transform_decompose(CDR_Transform *t)
{
    if (!t)
        return;

    float a = t->m[0];
    float b = t->m[1];
    float c = t->m[2];
    float d = t->m[3];

    t->x = t->m[4];
    t->y = t->m[5];

    /*
     * Basic affine decomposition.
     *
     * scale_x = length of first column.
     * rotation = atan2(b, a).
     */
    t->scale_x = sqrtf(a * a + b * b);

    if (t->scale_x != 0.0f)
    {
        t->rotation = cdr_rad_to_deg(atan2f(b, a));
    }
    else
    {
        t->rotation = 0.0f;
    }

    /*
     * determinant helps detect flips and compute scale_y.
     */
    float det = a * d - b * c;

    if (t->scale_x != 0.0f)
        t->scale_y = det / t->scale_x;
    else
        t->scale_y = sqrtf(c * c + d * d);

    /*
     * Basic skew estimation.
     * Full decomposition can be more complex.
     */
    float dot = a * c + b * d;

    if (t->scale_x != 0.0f && t->scale_y != 0.0f)
    {
        float skew = dot / (t->scale_x * t->scale_y);
        t->skew_x = cdr_rad_to_deg(atanf(skew));
    }
    else
    {
        t->skew_x = 0.0f;
    }

    t->skew_y = 0.0f;

    t->is_identity = cdr_transform_is_identity(t);
    t->is_flipped_x = t->scale_x < 0.0f;
    t->is_flipped_y = t->scale_y < 0.0f;

    t->has_matrix = 1;
    t->has_decomposed = 1;
}

void cdr_transform_print(const CDR_Transform *t)
{
    if (!t)
    {
        printf("Transform: NULL\n");
        return;
    }

    printf("Transform:\n");
    printf("  matrix(%g %g %g %g %g %g)\n",
           t->m[0], t->m[1], t->m[2], t->m[3], t->m[4], t->m[5]);

    if (t->has_decomposed)
    {
        printf("  translate: x=%g y=%g\n", t->x, t->y);
        printf("  scale: sx=%g sy=%g\n", t->scale_x, t->scale_y);
        printf("  rotation: %g deg\n", t->rotation);
        printf("  skew: x=%g deg y=%g deg\n", t->skew_x, t->skew_y);
    }

    if (t->has_origin)
    {
        printf("  origin: x=%g y=%g\n", t->origin_x, t->origin_y);
    }

    printf("  identity=%d flipped_x=%d flipped_y=%d\n",
           t->is_identity,
           t->is_flipped_x,
           t->is_flipped_y);
}

void cdr_object_transform_identity(CDR_Object *obj)
{
    if (!obj)
        return;

    CDR_Transform *t = &obj->transform;

    t->m[0] = 1.0f;
    t->m[1] = 0.0f;
    t->m[2] = 0.0f;
    t->m[3] = 1.0f;
    t->m[4] = 0.0f;
    t->m[5] = 0.0f;

    t->x = 0;
    t->y = 0;

    t->scale_x = 1;
    t->scale_y = 1;

    t->rotation = 0;

    t->skew_x = 0;
    t->skew_y = 0;

    t->is_identity = 1;
}
void cdr_object_translate(CDR_Object *obj, float x, float y)
{
    if (!obj)
        return;

    CDR_Transform *t = &obj->transform;

    t->m[4] += x;
    t->m[5] += y;

    t->x += x;
    t->y += y;

    t->is_identity = 0;
}
void cdr_object_scale(CDR_Object *obj, float sx, float sy)
{
    if (!obj)
        return;

    CDR_Transform *t = &obj->transform;

    t->m[0] *= sx;
    t->m[3] *= sy;

    t->scale_x *= sx;
    t->scale_y *= sy;

    t->is_identity = 0;
}
#include <math.h>

void cdr_object_rotate(CDR_Object *obj, float degrees)
{
    if (!obj)
        return;

    float r = degrees * M_PI / 180.0f;

    float c = cosf(r);
    float s = sinf(r);

    CDR_Transform *t = &obj->transform;

    float a = t->m[0];
    float b = t->m[1];
    float c2 = t->m[2];
    float d = t->m[3];

    t->m[0] = a * c + c2 * s;
    t->m[1] = b * c + d * s;
    t->m[2] = c2 * c - a * s;
    t->m[3] = d * c - b * s;

    t->rotation += degrees;
    t->is_identity = 0;
}
void cdr_object_skew(CDR_Object *obj, float skew_x, float skew_y)
{
    if (!obj)
        return;

    CDR_Transform *t = &obj->transform;

    float kx = tanf(skew_x * M_PI / 180.0f);
    float ky = tanf(skew_y * M_PI / 180.0f);

    t->m[2] += kx;
    t->m[1] += ky;

    t->skew_x += skew_x;
    t->skew_y += skew_y;

    t->is_identity = 0;
}
void cdr_object_apply_point(
    const CDR_Object *obj,
    float x,
    float y,
    float *out_x,
    float *out_y)
{
    if (!obj)
        return;

    const CDR_Transform *t = &obj->transform;

    float tx = t->m[0] * x + t->m[2] * y + t->m[4];
    float ty = t->m[1] * x + t->m[3] * y + t->m[5];

    if (out_x)
        *out_x = tx;
    if (out_y)
        *out_y = ty;
}
int cdr_object_transform_is_identity(const CDR_Object *obj)
{
    if (!obj)
        return 1;

    const CDR_Transform *t = &obj->transform;

    return t->m[0] == 1 && t->m[1] == 0 &&
           t->m[2] == 0 && t->m[3] == 1 &&
           t->m[4] == 0 && t->m[5] == 0;
}

void cdr_object_transform_print(const CDR_Object *obj)
{
    if (!obj)
        return;

    const CDR_Transform *t = &obj->transform;

    printf(
        "matrix(%f %f %f %f %f %f)\n",
        t->m[0], t->m[1],
        t->m[2], t->m[3],
        t->m[4], t->m[5]);

    printf(
        "translate(%f,%f) scale(%f,%f) rotate(%f)\n",
        t->x,
        t->y,
        t->scale_x,
        t->scale_y,
        t->rotation);
}
