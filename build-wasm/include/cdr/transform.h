#ifndef CDR_TRANSFORM_H
#define CDR_TRANSFORM_H

typedef struct CDR_Layer CDR_Layer;
typedef struct CDR_Object CDR_Object;

typedef enum
{
    CDR_TRANSFORM_ORDER_TRS = 0, /* translate -> rotate -> scale */
    CDR_TRANSFORM_ORDER_TSR,
    CDR_TRANSFORM_ORDER_RTS,
    CDR_TRANSFORM_ORDER_RST,
    CDR_TRANSFORM_ORDER_STR,
    CDR_TRANSFORM_ORDER_SRT,
    CDR_TRANSFORM_ORDER_MATRIX /* unknown/custom matrix */
} CDR_TransformOrder;

typedef struct CDR_Transform
{
    /*
     * 2D affine transform matrix.
     *
     * Stored in SVG-compatible order:
     *
     *   m[0] = a
     *   m[1] = b
     *   m[2] = c
     *   m[3] = d
     *   m[4] = e / tx
     *   m[5] = f / ty
     *
     * Matrix form:
     *
     *   | a c e |
     *   | b d f |
     *   | 0 0 1 |
     *
     * Point transform:
     *
     *   x' = a*x + c*y + e
     *   y' = b*x + d*y + f
     *
     * SVG:
     *
     *   matrix(a b c d e f)
     */
    float m[6];

    /*
     * Decomposed/readable values.
     * These fields are useful for debugging, printing and exporters.
     *
     * They should be treated as cached/decomposed data.
     * The matrix above should remain the authoritative value.
     */

    /* Translation / position */
    double x;
    double y;

    float w;
    float h;

    /*
     * Scale.
     * scale_x = 1.0 and scale_y = 1.0 means no scale.
     * Negative scale can represent mirror/flip.
     */
    float scale_x;
    float scale_y;

    /*
     * Rotation angle in degrees.
     * Positive direction depends on coordinate system.
     * In SVG/math coordinate system it is usually counter-clockwise.
     */
    float rotation;

    /*
     * Skew/shear angles in degrees.
     * Useful for italic text, slanted objects, transformed shapes, etc.
     */
    float skew_x;
    float skew_y;

    /*
     * Pivot/origin point for rotation/scale.
     * Many editors rotate/scale objects around their center or custom origin.
     */
    float origin_x;
    float origin_y;

    /*
     * Optional object bounds after transform.
     * Useful if parser already knows transformed bbox.
     * Not always available.
     */
    float bbox_x;
    float bbox_y;
    float bbox_width;
    float bbox_height;

    /*
     * Flags.
     */
    int has_matrix;     /* matrix data is valid */
    int has_decomposed; /* x/y/scale/rotation/skew fields are valid */
    int has_origin;     /* origin_x/origin_y are valid */
    int has_bbox;       /* bbox fields are valid */

    /*
     * Convenience flags.
     */
    int is_identity;  /* no transform */
    int is_flipped_x; /* mirrored horizontally */
    int is_flipped_y; /* mirrored vertically */

    /*
     * Transform composition order if known.
     * If data came only as matrix from CDR, use CDR_TRANSFORM_ORDER_MATRIX.
     */
    CDR_TransformOrder order;

} CDR_Transform;

void cdr_transform_identity(CDR_Transform *t);

void cdr_transform_translate(CDR_Transform *t, float x, float y);
void cdr_transform_scale(CDR_Transform *t, float sx, float sy);
void cdr_transform_rotate(CDR_Transform *t, float degrees);
void cdr_transform_skew(CDR_Transform *t, float skew_x_degrees, float skew_y_degrees);

void cdr_transform_multiply(
    CDR_Transform *out,
    const CDR_Transform *a,
    const CDR_Transform *b);

void cdr_transform_apply_point(
    const CDR_Transform *t,
    float x,
    float y,
    float *out_x,
    float *out_y);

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
    const CDR_Object *b);

void cdr_object_apply_point(
    const CDR_Object *obj,
    float x,
    float y,
    float *out_x,
    float *out_y);

int cdr_object_transform_is_identity(const CDR_Object *obj);

void cdr_object_transform_decompose(CDR_Object *obj);

void cdr_object_transform_print(const CDR_Object *obj);

#endif
