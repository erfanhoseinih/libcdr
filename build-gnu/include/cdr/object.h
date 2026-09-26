#ifndef CDR_OBJECT_H
#define CDR_OBJECT_H

#include <stdio.h>
#include <stdint.h>
#include <time.h>
#include <stdbool.h>

#include "style.h"

typedef struct CDR_Layer CDR_Layer;
typedef struct CDR_Font CDR_Font;


typedef enum
{
    CDR_NODE_START = 0x04,

    CDR_NODE_START_CLOSE_DIRECT = 0x0C,

    CDR_NODE_START_CLOSE_DUPLICATE = 0x0D,

    // 0x1C = شروع زیرمسیر + close + cusp
    // معمولاً شروع یک contour / counter داخلی
    CDR_NODE_START_CLOSE_CUSP = 0x1C,

    // 0x44 = On-Curve Smooth Point
    CDR_NODE_SMOOTH = 0x44,

    // 0x54 = On-Curve Cusp Point بدون handle جدا
    CDR_NODE_CUSP_DIRECT = 0x54,

    // 0x64 = Bezier anchor / segment marker
    CDR_NODE_BEZIER_ANCHOR = 0x64,

    // 0x48 = Smooth End Point + Close
    CDR_NODE_END_CLOSE_DIRECT = 0x48,

    // 0x49 = Smooth End Point + Close + Duplicate
    CDR_NODE_END_CLOSE_DUPLICATE = 0x49,

    // 0x84 = On-Curve Anchor with Handle Info
    CDR_NODE_ANCHOR_WITH_HANDLE = 0x84,

    // 0x85 = Anchor with Handle Info + Duplicate
    CDR_NODE_ANCHOR_WITH_HANDLE_DUP = 0x85,

    // 0x88 = End Point + Close از خانواده‌ی Anchor
    CDR_NODE_END_CLOSE_ANCHOR = 0x88,

    // 0x94 = On-Curve Cusp Anchor with Handles
    CDR_NODE_CUSP_WITH_HANDLE = 0x94,

    // 0x98 = End Point + Close از خانواده‌ی Cusp
    CDR_NODE_END_CLOSE_CUSP = 0x98,

    // 0xA4 = Bezier anchor / segment marker
    CDR_NODE_BEZIER_SEGMENT  = 0xA4,

    // 0xC0 = Off-Curve Bezier Handle
    CDR_NODE_HANDLE = 0xC0,

    // 0xC5 = Off-Curve Bezier Handle + Duplicate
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

typedef enum
{
    CDR_STYLE_BOLD = 1 << 0,
    CDR_STYLE_ITALIC = 1 << 1,
    CDR_STYLE_UNDERLINE = 1 << 2,
    CDR_STYLE_STRIKEOUT = 1 << 3,
    CDR_STYLE_OVERLINE = 1 << 4,
    CDR_STYLE_WEIGHT = 1 << 5,
    CDR_STYLE_FONT_SIZE = 1 << 6,
    CDR_STYLE_FONT_NAME = 1 << 7,
    CDR_STYLE_FILL_COLOR = 1 << 8,
    CDR_STYLE_H_SHIFT = 1 << 9,
    CDR_STYLE_V_SHIFT = 1 << 10,
} CDR_Text_Style_Mask;

typedef struct
{
    unsigned int mask; // ترکیبی از CDR_Text_Style_Mask

    int bold, italic, underline, strikeout, overline;
    int weight;
    float font_size;
    const char *font_name;
    CDR_Color fill_color;
    float h_shift, v_shift;
} CDR_Text_Style;

typedef struct CDR_Text_Axis
{
    uint32_t tag;    // مثلاً 0x77676874 = 'wght'
    char tag_str[5]; // "wght\0" - برای خوانایی و استفاده مستقیم با FreeType
    int flag;
    double current_value;
    double min_value;
    double max_value;
    double default_value;
} CDR_Text_Axis;

typedef struct
{
    char *text;         // فقط بخشی از متن که این run پوشش می‌ده
    size_t start_index; // موقعیت این run در متن کامل
    size_t length;

    char *font_name;
    float font_size;

    int bold;
    int italic;
    int underline;
    int strikeout;
    int overline;
    int weight;  // از axis wght مشتق می‌شه (یا mask استاتیک)
    int stretch; // از axis wdth مشتق می‌شه، به‌صورت درصد (مثلاً 100.0 = normal)

    float h_shift;
    float v_shift;

    CDR_Color fill_color;

    CDR_Text_Axis *text_axes;
    size_t text_axis_count;

    CDR_Font *font;

} CDR_Text_Run;

typedef struct CDR_Text
{
    char *text; // کل متن، برای دسترسی سریع بدون نیاز به concat کردن runها

    CDR_Text_Run *runs;
    size_t run_count; // برای متن یک‌دست همیشه 1

    float x;
    float y;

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

    int display_width;
    int display_height;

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

CDR_Object *cdr_object_add(CDR_Layer *layer, CDR_ObjectType type);

CDR_Object *cdr_rect(CDR_Layer *layer, float x, float y, float w, float h);

CDR_Object *cdr_ellipse(CDR_Layer *layer, float cx, float cy, float rx, float ry);

CDR_Object *cdr_text(CDR_Layer *layer, const char *text, float x, float y);

int cdr_text_set_style_range(CDR_Text *t, size_t start, size_t length,
                             const CDR_Text_Style *style);

void cdr_text_free(CDR_Text *t);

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

#endif