#ifndef CDR_H
#define CDR_H

#include <stdio.h>
#include <stdint.h>
#include <time.h>
#include <stdbool.h>
 
 
typedef struct CDR_Context CDR_Context;

typedef struct tm CDR_Time;

typedef enum
{
    CDR_VER_UNKNOWN = 0,

    /* Original DOS/early Windows series */
    CDR_VER_100 = 100, /* CorelDRAW 1.0  (1989) */
    CDR_VER_200 = 200, /* CorelDRAW 2.0  (1991) */
    CDR_VER_300 = 300, /* CorelDRAW 3.0  (1992) */
    CDR_VER_400 = 400, /* CorelDRAW 4.0  (1993) */
    CDR_VER_500 = 500, /* CorelDRAW 5.0  (1994) */
    CDR_VER_600 = 600, /* CorelDRAW 6.0  (1996) */
    CDR_VER_700 = 700, /* CorelDRAW 7.0  (1997) */
    CDR_VER_800 = 800, /* CorelDRAW 8.0  (1998) */
    CDR_VER_900 = 900, /* CorelDRAW 9.0  (1999) */

    /* Windows modern integer versions */
    CDR_VER_1000 = 1000, /* CorelDRAW 10   (2000) */
    CDR_VER_1100 = 1100, /* CorelDRAW 11   (2002) */
    CDR_VER_1200 = 1200, /* CorelDRAW 12   (2003) */

    /* X-series (13–18) mapped to 1300–1800 */
    CDR_VER_1300 = 1300, /* CorelDRAW X3   (2005) */
    CDR_VER_1400 = 1400, /* CorelDRAW X4   (2008) */
    CDR_VER_1500 = 1500, /* CorelDRAW X5   (2010) */
    CDR_VER_1600 = 1600, /* CorelDRAW X6   (2012) */
    CDR_VER_1700 = 1700, /* CorelDRAW X7   (2014) */
    CDR_VER_1800 = 1800, /* CorelDRAW X8   (2016) */

    /* Year-based versions (19.x → 1900 … 27.x → 2700) */
    CDR_VER_1900 = 1900, /* CorelDRAW 2017 */
    CDR_VER_2000 = 2000, /* CorelDRAW 2018 */
    CDR_VER_2100 = 2100, /* CorelDRAW 2019 */
    CDR_VER_2200 = 2200, /* CorelDRAW 2020 */
    CDR_VER_2300 = 2300, /* CorelDRAW 2021 */
    CDR_VER_2400 = 2400, /* CorelDRAW 2022 */
    CDR_VER_2500 = 2500, /* CorelDRAW 2023 */
    CDR_VER_2600 = 2600, /* CorelDRAW 2024 */
    CDR_VER_2700 = 2700  /* CorelDRAW 2025 */
} CDR_Version;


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

typedef struct
{
    uint8_t *data;
    size_t size;
} CDR_Buffer;

typedef struct
{
    FILE *fp;             // file pointer
    const char *path;     // full path (immutable)
    const char *filename; // filename only (immutable)
    CDR_Buffer raw;       // raw file
} CDR_File;

typedef enum
{
    // 0x04 = On-Curve Start Point
    CDR_NODE_START = 0x04,

    // 0x0C = On-Curve Start + Close Flag
    CDR_NODE_START_CLOSE_DIRECT = 0x0C,

    // 0x0D = On-Curve Start + Close Flag + Duplicate First Point
    CDR_NODE_START_CLOSE_DUPLICATE = 0x0D,

    // 0x44 = On-Curve Smooth Point
    CDR_NODE_SMOOTH = 0x44,

    // 0x48 = Smooth End Point + Close Flag
    CDR_NODE_END_CLOSE_DIRECT = 0x48,

    // 0x49 = Smooth End Point + Close Flag + Duplicate First Point
    CDR_NODE_END_CLOSE_DUPLICATE = 0x49,

    // 0x84 = On-Curve Anchor with Handle Info
    CDR_NODE_ANCHOR_WITH_HANDLE = 0x84,

    // 0x85 = Same as above + Duplicate Flag
    CDR_NODE_ANCHOR_WITH_HANDLE_DUP = 0x85,

    // 0x94 = On-Curve Cusp Anchor with Handles
    CDR_NODE_CUSP_WITH_HANDLE = 0x94,

    // 0xC0 = Off-Curve Bezier Handle
    CDR_NODE_HANDLE = 0xC0,

    // 0xC5 = Off-Curve Handle + Duplicate Flag
    CDR_NODE_HANDLE_DUP = 0xC5

} CDR_Node_Type;

typedef struct
{
    float x;
    float y;
    CDR_Node_Type type; // 0=corner, 1=smooth, 2=symmetrical
} CDR_Node;

typedef struct
{
    int start_node;
    int end_node;
} CDR_Segment;

typedef struct
{
    size_t node_count;
    CDR_Node *nodes;

    size_t segment_count;
    CDR_Segment *segments;

    int closed;

} CDR_Curve;

typedef struct
{

    float width;
    float height;

    float rx; // corner radius x
    float ry; // corner radius y

} CDR_Rect;

typedef struct
{
    char *text;
    char *font_name;
    float font_size;

    float x;
    float y;

    int bold;
    int italic;
    int underline;

} CDR_Text;

typedef enum
{
    CDR_BITMAP_CHANNEL_UNKNOWN = 0,

    CDR_BITMAP_CHANNEL_GRAY = 1,  // 8-bit Grayscale
    CDR_BITMAP_CHANNEL_GRAYA = 2, // Grayscale + Alpha

    CDR_BITMAP_CHANNEL_RGB = 3,  // Red, Green, Blue
    CDR_BITMAP_CHANNEL_RGBA = 4, // Red, Green, Blue, Alpha

    CDR_BITMAP_CHANNEL_CMYK = 5,  // Cyan, Magenta, Yellow, Black
    CDR_BITMAP_CHANNEL_CMYKA = 6, // CMYK + Alpha (rare)

    CDR_BITMAP_CHANNEL_LAB = 7,  // CIE Lab
    CDR_BITMAP_CHANNEL_LABA = 8, // Lab + Alpha

    CDR_BITMAP_CHANNEL_INDEXED = 9 // Indexed / Palette image

} CDR_Bitmap_Channel;

typedef struct
{
    unsigned char *pixels;
    size_t pixel_count;

    unsigned char *alphas;
    size_t alpha_count;

    bool has_alpha;

    float x;
    float y;

    int width;
    int height;

    CDR_Bitmap_Channel channel;

} CDR_Bitmap;

typedef struct
{

    int32_t width;
    int32_t height;

    int32_t start_angle;
    int32_t end_angle;
} CDR_Ellipse;

typedef struct
{
    float num;
} CDR_Table;

typedef struct
{
    int sides_count;
    int sharpness;

    double param1;
    double param2;

    int param3;
    int param4;

    size_t node_count;
    CDR_Node *nodes;

} CDR_Polygon;

typedef enum
{
    CDR_OBJ_UNKNOWN = 0,
    CDR_OBJ_RECT,
    CDR_OBJ_ELLIPSE,
    CDR_OBJ_CURVE,
    CDR_OBJ_TEXT,
    CDR_OBJ_BITMAP,
    CDR_OBJ_TABLE,
    CDR_OBJ_POLYGON,
    CDR_OBJ_COMMON_SHAPE

} CDR_ObjectType;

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

typedef struct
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

typedef struct CDR_Object
{
    CDR_ObjectType type;
    CDR_Transform transform;
    CDR_Style style;
    union
    {
        CDR_Rect rect;
        CDR_Ellipse ellipse;
        CDR_Curve curve;
        CDR_Text text;
        CDR_Bitmap bitmap;
        CDR_Table table;
        CDR_Polygon polygon;

    } data;

} CDR_Object;

typedef struct CDR_Layer
{
    char *name;

    int visible;
    int locked;

    size_t object_count;
    CDR_Object *objects;

} CDR_Layer;

typedef struct
{
    int index;

    float width;
    float height;

    size_t layer_count;
    CDR_Layer *layers;

} CDR_Page;

/*
 * CDR_Color_Mode
 * --------------
 * Document-level color mode, as stored in the CDR file header (the
 * "color model" setting that applies to the whole document / proofing
 * setup — not the per-object fill/stroke color, which stays plain RGB
 * in CDR_Style).
 *
 * Raw values below match the layout used by the (unrelated, coincidentally
 * same-named) open-source libcdr project from the Document Liberation
 * Project. Treat them as a well-informed starting point, NOT a verified
 * fact — validate against a handful of real .cdr files the same way you
 * validated the coordinate system and matrix pipeline before trusting it.
 */

typedef struct
{
    CDR_Version version;

    bool has_create_date;
    CDR_Time create_date;
    bool has_modify_date;
    CDR_Time modify_date;

    char *identifier;
    char *instance_id;
    char *document_id;

    int width;
    int height;

    char *title;
    bool has_author;
    char *author;

    CDR_Color_Mode color_mode;

    CDR_File *file;

    CDR_Context *context;

    size_t page_count;
    CDR_Page *pages;

    bool has_master_page;
    CDR_Page master_page;

} CDR;

void cdr_debug_print(CDR *cdr);
void cdr_close(CDR *cdr);

int cdr_load(CDR *cdr, const char *path);

int cdr_open(CDR *cdr, const char *path);

void cdr_destroy(CDR *cdr);

void cdr_print(CDR *cdr);

int cdr_export_svg(CDR *cdr, const char *filename);

int cdr_export_pdf(CDR *cdr, const char *filename);

CDR *cdr_create(void);

CDR_Page *cdr_master_page_set(CDR *cdr, float width, float height);

CDR_Page *cdr_page_add(CDR *cdr, float width, float height);

CDR_Layer *cdr_layer_add(CDR_Page *page, const char *name);

CDR_Object *cdr_object_add(CDR_Layer *layer, CDR_ObjectType type);

CDR_Object *cdr_rect(CDR_Layer *layer, float x, float y, float w, float h);

CDR_Object *cdr_ellipse(CDR_Layer *layer, float cx, float cy, float rx, float ry);

CDR_Object *cdr_text(CDR_Layer *layer, const char *text, float x, float y);

CDR_Object *cdr_bitmap(
    CDR_Layer *layer,
    const uint8_t *pixels,
    size_t pixel_count,
    const uint8_t *alphas,
    size_t alpha_count,
    float x,
    float y,
    int width,
    int height,
    CDR_Bitmap_Channel channel);

CDR_Object *cdr_polygon(CDR_Layer *layer, int sides_count, int sharpness);

int cdr_polygon_add_node(CDR_Object *obj, float x, float y, int type);

CDR_Object *cdr_curve(CDR_Layer *layer);

int cdr_curve_add_node(CDR_Object *obj, float x, float y, int type);

CDR_Object *cdr_table(CDR_Layer *layer, float cx);

static CDR_Color cdr_color_none(void);

static CDR_Color cdr_color_rgba(unsigned char r, unsigned char g, unsigned char b, unsigned char a);

static CDR_Style cdr_style_default(void);

void cdr_object_set_fill(CDR_Object *obj, const char *hex);

void cdr_object_set_no_fill(CDR_Object *obj);

void cdr_object_set_stroke(CDR_Object *obj, const char *hex, float width);

void cdr_object_set_no_stroke(CDR_Object *obj);

static float cdr_clamp01(float v);

void cdr_object_set_opacity(CDR_Object *obj, float opacity);

void cdr_object_set_fill_opacity(CDR_Object *obj, float opacity);

void cdr_object_set_stroke_opacity(CDR_Object *obj, float opacity);

char *cdr_path_without_ext(const char *path);

int cdr_debug_unzip(const char *input, const char *outdir);

/* Maps a raw value read from the file header to CDR_Color_Mode.
 * Returns CDR_COLOR_MODE_UNKNOWN for anything unrecognized, so callers
 * can fail gracefully instead of crashing on a malformed/unsupported file. */
CDR_Color_Mode cdr_color_mode_from_raw(int raw);

/* Human-readable name, mainly for debug logging / CLI tools like folder2cdr. */
const char *cdr_color_mode_name(CDR_Color_Mode mode);

#endif