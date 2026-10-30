#ifndef CDR_STYLE_H
#define CDR_STYLE_H

#include <stddef.h>
#include <stdint.h>

typedef struct CDR_Object CDR_Object;

typedef enum
{
    CDR_PAINT_NONE = 0,
    CDR_PAINT_UNIFORM,
    CDR_PAINT_GRADIENT,
    CDR_PAINT_UNKNOWN
} CDR_Color_Type;

typedef enum
{
    CDR_COLOR_MODE_UNKNOWN = -1,
    CDR_COLOR_MODE_CMYK,
    CDR_COLOR_MODE_CMY,
    CDR_COLOR_MODE_RGB,
    CDR_COLOR_MODE_HSB,
    CDR_COLOR_MODE_HLS,
    CDR_COLOR_MODE_BW,
    CDR_COLOR_MODE_GRAY,
    CDR_COLOR_MODE_LAB,
    CDR_COLOR_MODE_YIQ
} CDR_Color_Uniform_Mode;

typedef struct CDR_Color_Uniform
{

    CDR_Color_Uniform_Mode mode;

    /* Converted/renderable color (SVG exporter uses these). */
    unsigned char r, g, b, a;

    /* Original CMYK, normally 0..100 */
    float c, m, y, k;

    /* Original RGB */
    float src_r, src_g, src_b;

    /* Original grayscale, normally 0..100 */
    float gray;

    /* Tint/shade factor from Corel color string */
    float tint;

    char source[16]; /* e.g. "USER" */
    char id[64];     /* GUID */
    char name[64];   /* spot/named color if available */

} CDR_Color_Uniform;

/* ---------------- Gradient ---------------- */

typedef enum
{
    CDR_GRAD_KIND_NONE = 0,
    CDR_GRAD_KIND_LINEAR,
    CDR_GRAD_KIND_ELLIPTICAL,
    CDR_GRAD_KIND_CONICAL,
    CDR_GRAD_KIND_RECTANGULAR
} CDR_GradientKind;

typedef enum
{
    CDR_STYLE_SPREAD_PAD = 0,
    CDR_STYLE_SPREAD_MIRROR = 1, /* SVG: reflect */
    CDR_STYLE_SPREAD_REPEAT = 3, /* SVG: repeat  */
    CDR_STYLE_SPREAD_REVERSE = 5 /* no SVG equivalent: reverse stops */
} CDR_GradientSpread;

typedef struct
{
    CDR_Color_Uniform color; /* color.gradient is always NULL here */
    float offset;            /* 0..1 */
} CDR_GradientStop;

struct CDR_Color_Gradient
{
    CDR_GradientKind kind;
    float angle;    /* degrees */
    float midpoint; /* 0..1, default 0.5 */
    CDR_GradientSpread spread;
    size_t count;
    CDR_GradientStop *stops;
};

typedef struct CDR_Color
{
    CDR_Color_Type type;

    CDR_Color_Uniform *uniform;
    CDR_Color_Gradient *gradient;

} CDR_Color;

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

typedef struct
{
    CDR_Color fill;
    CDR_Color stroke;
    CDR_Transform transform;

    float stroke_width;

    float opacity;
    float fill_opacity;
    float stroke_opacity;
} CDR_Style;

/* Gradient memory management */
CDR_Color_Gradient *cdr_gradient_clone(const CDR_Color_Gradient *src);
void cdr_gradient_free(CDR_Color_Gradient *g);

/*
 * Empty color
 */
CDR_Color cdr_color_none();

/*
 * RGB color
 */
CDR_Color cdr_color_rgb(
    unsigned char r,
    unsigned char g,
    unsigned char b,
    unsigned char a);

/*
 * CMYK color
 */
CDR_Color cdr_color_cmyk(
    float c,
    float m,
    float y,
    float k);

/*
 * Gray color
 */
CDR_Color cdr_color_gray(
    float gray);

/*
 * HEX parser
 */
int cdr_color_from_hex(
    const char *hex,
    CDR_Color *color);

static CDR_Style cdr_style_default(void);

void cdr_set_fill(
    CDR_Object *obj,
    const CDR_Color *color);

void cdr_set_no_fill(CDR_Object *obj);

void cdr_set_stroke(
    CDR_Object *obj,
    const CDR_Color *color,
    float width);

void cdr_set_no_stroke(CDR_Object *obj);

static float cdr_clamp01(float v);

void cdr_set_opacity(CDR_Object *obj, float opacity);

void cdr_set_fill_opacity(CDR_Object *obj, float opacity);

void cdr_set_stroke_opacity(CDR_Object *obj, float opacity);

CDR_Color_Uniform_Mode cdr_color_mode_from_raw(int raw);

const char *cdr_color_mode_name(CDR_Color_Uniform_Mode mode);

void cdr_color_print(const CDR_Color *color);

#endif
