#ifndef CDR_STYLE_H
#define CDR_STYLE_H

typedef struct CDR_Object CDR_Object;

typedef enum
{
    CDR_PAINT_NONE = 0,
    CDR_PAINT_SOLID,
    CDR_PAINT_LINEAR_GRADIENT,
    CDR_PAINT_RADIAL_GRADIENT,
    CDR_PAINT_PATTERN,
    CDR_PAINT_UNKNOWN
} CDR_PaintType;

typedef struct
{
    CDR_PaintType type;

    /*
     * Converted/renderable color.
     * SVG/exporter should use these values.
     */
    unsigned char r;
    unsigned char g;
    unsigned char b;
    unsigned char a;

    /*
     * Original/source color model from CDR.
     */
    // CDR_ColorModel source_model;

    /*
     * Original CMYK values, normally 0..100.
     */
    float c;
    float m;
    float y;
    float k;

    /*
     * Original RGB values, normally 0..255 or normalized depending on parser.
     */
    float src_r;
    float src_g;
    float src_b;

    /*
     * Original grayscale value, normally 0..100.
     */
    float gray;

    /*
     * Tint/shade/extra factor from Corel color string.
     * For strings like:
     * CMYK,USER,0,0,0,100,100,...
     * this is usually 100.
     */
    float tint;

    /*
     * Metadata from original color definition.
     */
    char source[16]; /* e.g. "USER" */
    char id[64];     /* GUID */
    char name[64];   /* spot/named color if available */

} CDR_Color;

typedef enum
{
    CDR_COLOR_MODE_UNKNOWN = -1,

    CDR_COLOR_MODE_CMYK = 0x00,
    CDR_COLOR_MODE_CMYK255 = 0x01, /* CMYK with 0-255 component range instead of 0-100 */
    CDR_COLOR_MODE_CMY = 0x02,
    CDR_COLOR_MODE_RGB = 0x03,
    CDR_COLOR_MODE_HSB = 0x04,
    CDR_COLOR_MODE_HLS = 0x05,
    CDR_COLOR_MODE_BW = 0x06, /* 1-bit black & white */
    CDR_COLOR_MODE_GRAY = 0x07,
    CDR_COLOR_MODE_YIQ255 = 0x08,
    CDR_COLOR_MODE_LAB = 0x09,
    CDR_COLOR_MODE_LAB600 = 0x0A, /* Lab with an extended/scaled range */
    CDR_COLOR_MODE_YIQ = 0x0C,
    CDR_COLOR_MODE_XYZ = 0x12,
    CDR_COLOR_MODE_SPOT = 0x13

} CDR_Color_Mode;

typedef struct
{
    CDR_Color fill;
    CDR_Color stroke;

    float stroke_width;

    float opacity;
    float fill_opacity;
    float stroke_opacity;
} CDR_Style;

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

CDR_Color_Mode cdr_color_mode_from_raw(int raw);

const char *cdr_color_mode_name(CDR_Color_Mode mode);


void cdr_color_print(const CDR_Color *color);

#endif
