
#ifndef CDR_CODEC_H
#define CDR_CODEC_H

#include <stdio.h>
#include <stdint.h>
#include <stddef.h>

#include "zip.h"
#include "json.h"
#include "riff.h"
#include "ustring.h"
#include "icc.h"

/* =========================
 * FORMAT / GENERATION
 * ========================= */

typedef enum
{
    CDR_FORMAT_UNKNOWN = 0,
    CDR_FORMAT_ZIP,
    CDR_FORMAT_RIFF,
    CDR_FORMAT_WL
} CDR_Format;

typedef enum
{
    CDR_FORMAT_GEN_1 = 0, // v1 - v2  WL old format
    CDR_FORMAT_GEN_2,     // v3 - v13 RIFF format
    CDR_FORMAT_GEN_3,     // v14 - v15 RIFF + ZIP
    CDR_FORMAT_GEN_4      // v16+ RIFF + ZIP + extract content data
} CDR_Format_Generation;

/* =========================
 * Table (Binary Structure)
 * ========================= */

typedef struct
{
    size_t offset;
    size_t size;
    uint8_t *data;
} CDR_Codec_Table;

typedef struct
{
    char magic[2];
    uint16_t version;
    size_t table_size;

    // size_t *table_offsets;

} CDR_Codec_WL;

/* =========================
 * LAYOUT LAYER (Binary Structure)
 * ========================= */

typedef enum
{
    CDR_LODA_RECT = 1,
    CDR_LODA_ELLIPSE = 2,
    CDR_LODA_CURVE = 3,
    CDR_LODA_TEXT = 4,
    CDR_LODA_BITMAP = 5,
    CDR_LODA_TABLE = 6,
    CDR_LODA_POLYGON = 20,
    CDR_LODA_COMMON_SHAPE = 37

} CDR_Layout_Shape_Type;

typedef struct
{
    double width;
    double height;
    double param1;
    double param2;

    int32_t param3;
    int32_t param4;
    double corneradius1;
    int32_t cornermode1;
    int32_t param6;

    int32_t param7;
    int32_t param8;
    double corneradius2;
    int32_t cornermode2;
    int32_t param9;

    int32_t param10;
    int32_t param11;
    double corneradius3;
    int32_t cornermode3;
    int32_t param12;

    int32_t param13;
    int32_t param14;
    double corneradius4;
    int32_t cornermode4;
    int32_t param15;

} CDR_Layout_Loda_Geometry_Rect;

typedef struct
{

    CDR_Layout_Loda_Geometry_Rect geometry;

    CDR_JSON *styles;

} CDR_Layout_Loda_Rect;

typedef struct
{
    int32_t width;
    int32_t height;

    int32_t start_angle;
    int32_t end_angle;

    int32_t num1;

} CDR_Layout_Loda_Geometry_Ellipse;

typedef struct
{

    CDR_Layout_Loda_Geometry_Ellipse geometry;

    CDR_JSON *styles;

} CDR_Layout_Loda_Ellipse;

typedef struct
{
    int32_t x;
    int32_t y;
    uint8_t type;
} CDR_Point;

typedef enum
{
    // 0x04 = On-Curve Start Point
    CDR_Codec_NODE_START = 0x04,

    // 0x0C = On-Curve Start + Close Flag
    CDR_Codec_NODE_START_CLOSE_DIRECT = 0x0C,

    // 0x0D = On-Curve Start + Close Flag + Duplicate First Point
    CDR_Codec_NODE_START_CLOSE_DUPLICATE = 0x0D,

    // 0x44 = On-Curve Smooth Point
    CDR_Codec_NODE_SMOOTH = 0x44,

    // 0x48 = Smooth End Point + Close Flag
    CDR_Codec_NODE_END_CLOSE_DIRECT = 0x48,

    // 0x49 = Smooth End Point + Close Flag + Duplicate First Point
    CDR_Codec_NODE_END_CLOSE_DUPLICATE = 0x49,

    // 0x84 = On-Curve Anchor with Handle Info
    CDR_Codec_NODE_ANCHOR_WITH_HANDLE = 0x84,

    // 0x85 = Same as above + Duplicate Flag
    CDR_Codec_NODE_ANCHOR_WITH_HANDLE_DUP = 0x85,

    // 0x94 = On-Curve Cusp Anchor with Handles
    CDR_Codec_NODE_CUSP_WITH_HANDLE = 0x94,

    // 0xC0 = Off-Curve Bezier Handle
    CDR_Codec_NODE_HANDLE = 0xC0,

    // 0xC5 = Off-Curve Handle + Duplicate Flag
    CDR_Codec_NODE_HANDLE_DUP = 0xC5

} CDR_Layout_Loda_Geometry_Curve_Type;

typedef struct
{
    uint32_t point_count;
    CDR_Point *points;

} CDR_Layout_Loda_Geometry_Curve;

typedef struct
{

    CDR_Layout_Loda_Geometry_Curve geometry;

    CDR_JSON *styles;

} CDR_Layout_Loda_Curve;

typedef struct
{
    uint32_t sides_count;

    uint32_t param1;
    uint32_t param2;
    uint32_t param3;
    double param4; // 8 bytes
    double param5; // 8 bytes
    int param6;    // 4 bytes
    int param7;    // 4 bytes
    // int param8;    // 4 bytes
    // int param9;    // 4 bytes

    uint32_t sharpness;
    uint32_t param11;

} CDR_Layout_Loda_Setting_Polygon;

typedef struct
{
    uint32_t point_count;
    CDR_Point *points;

} CDR_Layout_Loda_Geometry_Polygon;

typedef struct
{
    CDR_Layout_Loda_Setting_Polygon setting;

    CDR_Layout_Loda_Geometry_Polygon geometry;

    CDR_JSON *styles;
} CDR_Layout_Loda_Polygon;
typedef struct
{
    uint32_t param1;
    uint32_t param2;
    uint32_t param3;
    uint32_t param4;
    uint32_t param5;
} CDR_Layout_Loda_Setting_Text;
typedef struct
{
    CDR_Layout_Loda_Setting_Text setting;
    CDR_JSON *styles;

} CDR_Layout_Loda_Text;

typedef struct
{

    CDR_JSON *styles;

} CDR_Layout_Loda_Table;

typedef struct
{
    uint32_t param1;
    uint32_t param2;
    uint32_t param3;
    uint32_t param4;
    uint32_t param5;
    uint32_t param6;
    uint32_t param7;
    uint32_t param8;
    uint32_t param9;
    uint32_t width;
    uint32_t height;
    uint32_t param12;
    uint32_t id;
    uint32_t param14;
    uint32_t param15;
    uint32_t param16;
    uint32_t param17;
    uint32_t param18;
    uint32_t param19;
    uint32_t param20;
    uint32_t param21;
    uint32_t param22;
    uint32_t param23;
    uint32_t param24;
    uint32_t param25;
    uint32_t param26;
    uint32_t param27;
    uint32_t param28;
    uint32_t param29;
    uint32_t param30;

} CDR_Layout_Loda_Geometry_Bitmap;

typedef struct
{

    CDR_JSON *styles;

    CDR_Layout_Loda_Geometry_Bitmap geometry;

} CDR_Layout_Loda_Bitmap;

typedef struct
{
    CDR_JSON *styles;

} CDR_Layout_Loda_Common_Shape;

typedef union

{
    CDR_Layout_Loda_Rect rect;
    CDR_Layout_Loda_Ellipse ellipse;
    CDR_Layout_Loda_Curve curve;
    CDR_Layout_Loda_Text text;
    CDR_Layout_Loda_Bitmap bitmap;
    CDR_Layout_Loda_Table table;
    CDR_Layout_Loda_Polygon polygon;
    CDR_Layout_Loda_Common_Shape common_shape;
} CDR_Layout_Loda_Shape;

typedef struct CDR_Layout_Loda
{
    uint32_t size;
    uint32_t offset;

    int32_t data_file_id;
    uint32_t data_offset;
    uint32_t data_size;

    uint32_t table_count;
    uint32_t table_offset;
    uint32_t table_size;
    CDR_Layout_Shape_Type shape_type;
    CDR_Codec_Table *tables;

    uint32_t shape_index;

    CDR_Layout_Loda_Shape data;

} CDR_Layout_Loda;

typedef struct CDR_Layout_Trfd_Data
{

    uint32_t param1;
    uint32_t param2;
    uint32_t param3;
    uint32_t param4;
    uint32_t param5;
    uint32_t param6;
    uint32_t param7;
    uint32_t param8;

    double param9;
    double param10;
    double param11;
    double param12;
    double param13;
    double param14;
    double param15;
    double param16;

} CDR_Layout_Trfd_Data;

typedef struct CDR_Layout_Trfd
{

    uint32_t size;
    uint32_t offset;

    int32_t data_file_id;
    uint32_t data_offset; // offset inside content file
    uint32_t data_size;   // actual internal chunk size

    CDR_Layout_Trfd_Data data;

} CDR_Layout_Trfd;

typedef struct CDR_Layout_Ftil_Data
{

    double param1;
    double param2;
    double param3;
    double param4;
    double param5;
    double param6;

} CDR_Layout_Ftil_Data;

typedef struct CDR_Layout_Ftil
{
    uint32_t size;
    uint32_t offset;

    int32_t data_file_id;
    uint32_t data_offset;
    uint32_t data_size;

    CDR_Layout_Ftil_Data data;
} CDR_Layout_Ftil;

typedef struct CDR_Layout_Usdn
{
    uint32_t size;
    uint32_t offset;

    int32_t data_file_id;
    uint32_t data_offset;
    uint32_t data_size;
} CDR_Layout_Usdn;

typedef struct CDR_Layout_Spid
{
    uint32_t size;
    uint32_t offset;

    int32_t data_file_id;
    uint32_t data_offset;
    uint32_t data_size;

    // GUID store in here
    uint8_t guid[16];
} CDR_Layout_Spid;

typedef struct CDR_Layout_OBBX
{
    uint32_t size;
    uint32_t offset;

    int32_t data_file_id;
    uint32_t data_offset;
    uint32_t data_size;

    // ???

    double xmin;
    double xmax;
    double ymin;
    double ymax;

    double param1;
    double param2;
    double param3;
    double param4;

} CDR_Layout_OBBX;

typedef struct CDR_Layout_Bbox
{
    uint32_t size;
    uint32_t offset;

    int32_t data_file_id;
    uint32_t data_offset;
    uint32_t data_size;

    double xmin;
    double xmax;
    double ymin;
    double ymax;

} CDR_Layout_Bbox;

typedef struct CDR_Layout_Txsm
{
    uint32_t size;
    uint32_t offset;

    int32_t data_file_id;
    uint32_t data_offset;
    uint32_t data_size;

    uint32_t param1;

    CDR_JSON **styles;
    size_t style_count;
    char *text;

} CDR_Layout_Txsm;

typedef struct CDR_Layout_Txtj
{
    uint32_t size;
    uint32_t offset;

    int32_t data_file_id;
    uint32_t data_offset;
    uint32_t data_size;

} CDR_Layout_Txtj;

typedef struct CDR_Layout_Flags
{
    uint32_t size;
    uint32_t offset;

    uint8_t locked;
    uint8_t visible;

} CDR_Layout_Flags;

typedef struct CDR_Layout_Object
{
    uint32_t size;
    uint32_t offset;

    int32_t data_file_id;
    uint32_t data_offset;
    uint32_t data_size;

    CDR_Layout_Flags flags;
    CDR_Layout_Spid spid;
    CDR_Layout_Bbox bbox;
    CDR_Layout_OBBX obbx;
    CDR_Layout_Usdn usdn;

    CDR_Layout_Loda loda;
    CDR_Layout_Ftil ftil;
    CDR_Layout_Trfd trfd;
    bool has_txsm;
    CDR_Layout_Txsm txsm;
    bool has_txtj;
    CDR_Layout_Txtj txtj;

} CDR_Layout_Object;

typedef struct CDR_Layout_Layer
{
    CDR_Layout_Flags flags;
    uint32_t layer_id;
    size_t object_count;
    CDR_Layout_Object **objects;
} CDR_Layout_Layer;

typedef struct CDR_Layout_Page
{
    uint32_t page_id;
    uint32_t flags;

    uint32_t bbox_offset;
    uint32_t obbox_offset;

    size_t layer_count;
    CDR_Layout_Layer **layers;
} CDR_Layout_Page;

typedef struct CDR_Layout_Ptrt
{
    uint32_t size;
    uint32_t offset;

    int32_t data_file_id;
    uint32_t data_offset;
    uint32_t data_size;
} CDR_Layout_Ptrt;

typedef struct CDR_Layout_Pref
{
    uint32_t size;
    uint32_t offset;

    int32_t data_file_id;
    uint32_t data_offset;
    uint32_t data_size;
} CDR_Layout_Pref;

typedef struct CDR_Layout_Mcfg
{
    uint32_t size;
    uint32_t offset;

    int32_t data_file_id;
    uint32_t data_offset;
    uint32_t data_size;

    uint32_t width;
    uint32_t height;
} CDR_Layout_Mcfg;

typedef struct CDR_Layout_Doc
{
    CDR_Layout_Mcfg mcfg;
    CDR_Layout_Pref pref;
    CDR_Layout_Ptrt ptrt;
} CDR_Layout_Doc;

typedef struct CDR_Layout_Root
{
    char format[4];
    int version;

    CDR_Layout_Doc doc;

    size_t page_count;
    CDR_Layout_Page **pages;
} CDR_Layout_Root;

typedef struct
{
    CDR_Layout_Page *current_page;
    CDR_Layout_Layer *current_layer;
    CDR_Layout_Object *current_object;
    CDR_Layout_Shape_Type current_shape_type;
    CDR_TokenType node_parent;
} CDR_Codec_Context;

typedef struct
{
    uint32_t id;

    uint32_t param1;
    uint32_t param2;
    uint32_t param3;
    uint32_t param4;

    uint32_t size;

    uint32_t width;
    uint32_t height;

    uint8_t *raw_image;
    uint32_t raw_image_size;

    uint8_t *pixels;
    uint32_t pixel_count;

    uint8_t *alphas;
    uint32_t alpha_count;
    bool has_alpha;

    uint8_t *data; // raw or decoded buffer

} CDR_Codec_Bitmap;



// typedef struct
// {
//     uint32 size;

//     uint32 id;

//     uint32 charset;

//     uint8 flags[11];

//     UTF16 family_name;

//     UTF16 script_name;

//     uint32 embed_index;

//     uint32 unknown;

//     UTF16 postscript_name;

//     UTF16 version;

//     UTF16 style;

// } CDR_Codec_FontTableEntry;

/* =========================
 * CODEC ENGINE (CORE)
 * ========================= */

typedef struct CDR_Codec
{
    CDR_Format format;

    CDR_ColorContext *color_ctx;

    /* version detection */
    CDR_Format_Generation generation;

    /* raw input */
    CDR_Buffer raw;

    /* optional archive layer */
    CDR_Zip_Archive archive;

    /* RIFF parser state */
    CDR_Riff *riff;

    CDR_Codec_WL *wl;

    CDR_File *files;
    size_t file_count;

    CDR_Codec_Bitmap *bitmaps;
    size_t bitmap_count;

    /* parsed binary structure */
    CDR_Layout_Root *layout;

    CDR_Codec_Context *ctx;

} CDR_Codec;

typedef struct
{
    int valid;
    char model[16];
    char source[16];

    float c;
    float m;
    float y;
    float k;

    float extra;
    char id[64];
} CDR_ParsedColor;

typedef struct
{
    int valid;
    CDR_ParsedColor color;
    float width;
} CDR_ParsedOutline;

int cdr_codec_zlib_decompress(const uint8_t *input, size_t input_size,
                              uint8_t *output, size_t *output_size);

CDR_Codec *cdr_init_codec();

CDR_Layout_Page *cdr_create_codec_page();

int cdr_add_codec_page(CDR_Codec *codec, CDR_Layout_Page *page);

CDR_Layout_Layer *cdr_create_codec_layer();

int cdr_add_codec_layer(CDR_Layout_Page *page, CDR_Layout_Layer *layer);

CDR_Layout_Object *cdr_create_codec_object();

int cdr_add_codec_object(CDR_Layout_Layer *layer, CDR_Layout_Object *obj);

int cdr_set_codec_gen(CDR_Codec *codec, CDR_Format_Generation gen);

int cdr_codec_bitmap_get_by_id(CDR_Codec *codec, int id, CDR_Codec_Bitmap **out_bitmap);

#endif /* CDR_CODEC_H */
