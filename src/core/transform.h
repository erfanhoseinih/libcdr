#ifndef CDR_TRANSFORM_H
#define CDR_TRANSFORM_H

#include "cdr.h"

#ifdef __cplusplus
extern "C" {
#endif

void cdr_transform_identity(CDR_Transform *t);

void cdr_transform_translate(CDR_Transform *t, float x, float y);
void cdr_transform_scale(CDR_Transform *t, float sx, float sy);
void cdr_transform_rotate(CDR_Transform *t, float degrees);
void cdr_transform_skew(CDR_Transform *t, float skew_x_degrees, float skew_y_degrees);

void cdr_transform_multiply(
    CDR_Transform *out,
    const CDR_Transform *a,
    const CDR_Transform *b
);

void cdr_transform_apply_point(
    const CDR_Transform *t,
    float x,
    float y,
    float *out_x,
    float *out_y
);

int cdr_transform_is_identity(const CDR_Transform *t);

void cdr_transform_decompose(CDR_Transform *t);

void cdr_transform_print(const CDR_Transform *t);
 


void cdr_object_transform_identity(CDR_Object *obj);

void cdr_object_translate(CDR_Object *obj, float x, float y);
void cdr_object_scale(CDR_Object *obj, float sx, float sy);
void cdr_object_rotate(CDR_Object *obj, float degrees);
void cdr_object_skew(CDR_Object *obj, float skew_x_degrees, float skew_y_degrees);

void cdr_object_transform_multiply(
    CDR_Object *out,
    const CDR_Object *a,
    const CDR_Object *b
);

void cdr_object_apply_point(
    const CDR_Object *obj,
    float x,
    float y,
    float *out_x,
    float *out_y
);

int cdr_object_transform_is_identity(const CDR_Object *obj);

void cdr_object_transform_decompose(CDR_Object *obj);

void cdr_object_transform_print(const CDR_Object *obj);





#ifdef __cplusplus
}
#endif

#endif
