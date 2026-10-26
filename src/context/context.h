
#ifndef CDR_CONTEXT_H
#define CDR_CONTEXT_H

#include <stdio.h>
#include <stdint.h>
#include <stddef.h>
#include <uchar.h>

#include "zip/zip.h"
#include "json/json.h"
#include "riff/riff.h"
#include "xml/xml.h"
#include "utils/ustring.h"
#include "color/icc.h"

/* =========================
 * FORMAT / GENERATION
 * ========================= */

typedef enum
{
    CDR_FORMAT_UNKNOWN = 0,
    CDR_FORMAT_ZIP,
    CDR_FORMAT_RIFF,
    CDR_FORMAT_RIFF_COMPRESSED,
    CDR_FORMAT_WL
} CDR_Context_Format;

typedef enum
{
    CDR_FORMAT_GEN_1 = 0, // v1 - v2  WL old format
    CDR_FORMAT_GEN_2,     // v3 - v13 RIFF format
    CDR_FORMAT_GEN_3,     // v14 - v15 RIFF + ZIP
    CDR_FORMAT_GEN_4      // v16+ RIFF + ZIP + extract content data
} CDR_Context_Generation;

/* =========================
 * Table (Binary Structure)
 * ========================= */

typedef struct
{
    size_t offset;
    size_t size;
    uint8_t *data;
} CDR_Context_Table;

typedef struct
{
    char magic[2];
    uint16_t version;
    size_t table_size;

    // size_t *table_offsets;

} CDR_Context_WL;

/* =========================
 * Context LAYER (Binary Structure)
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
    CDR_LODA_COMMON_SHAPE = 37,
    CDR_LODA_B_SPLINE = 38

} CDR_Context_Shape_Type;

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

} CDR_Context_Loda_Geometry_Rect;

typedef struct
{

    CDR_Context_Loda_Geometry_Rect geometry;

    CDR_JSON *styles;

    int32_t fill_id;
    int32_t outline_id;

} CDR_Context_Loda_Rect;

typedef struct
{
    int32_t width;
    int32_t height;

    int32_t start_angle;
    int32_t end_angle;

    int32_t num1;

} CDR_Context_Loda_Geometry_Ellipse;

typedef struct
{

    CDR_Context_Loda_Geometry_Ellipse geometry;

    CDR_JSON *styles;

    int32_t fill_id;
    int32_t outline_id;

} CDR_Context_Loda_Ellipse;

typedef struct
{
    int32_t x;
    int32_t y;
    uint8_t type;
} CDR_Context_Point;

typedef enum
{
    // 0x04 = On-Curve Start Point
    CDR_CONTEXT_NODE_START = 0x04,

    // 0x0C = On-Curve Start + Close Flag
    CDR_CONTEXT_NODE_START_CLOSE_DIRECT = 0x0C,

    // 0x0D = On-Curve Start + Close Flag + Duplicate First Point
    CDR_CONTEXT_NODE_START_CLOSE_DUPLICATE = 0x0D,

    // 0x64 = Anchor/segment marker associated with Bezier handles
    CDR_CONTEXT_NODE_BEZIER_ANCHOR = 0x64,

    // 0xA4 = Anchor/segment marker associated with Bezier handles
    CDR_CONTEXT_NODE_BEZIER_ANCHOR_END = 0xA4,

    // 0x44 = On-Curve Smooth Point
    CDR_CONTEXT_NODE_SMOOTH = 0x44,

    // 0x48 = Smooth End Point + Close Flag
    CDR_CONTEXT_NODE_END_CLOSE_DIRECT = 0x48,

    // 0x49 = Smooth End Point + Close Flag + Duplicate First Point
    CDR_CONTEXT_NODE_END_CLOSE_DUPLICATE = 0x49,

    // 0x84 = On-Curve Anchor with Handle Info
    CDR_CONTEXT_NODE_ANCHOR_WITH_HANDLE = 0x84,

    // 0x85 = Same as above + Duplicate Flag
    CDR_CONTEXT_NODE_ANCHOR_WITH_HANDLE_DUP = 0x85,

    // 0x94 = On-Curve Cusp Anchor with Handles
    CDR_CONTEXT_NODE_CUSP_WITH_HANDLE = 0x94,

    // 0xC0 = Off-Curve Bezier Handle
    CDR_CONTEXT_NODE_HANDLE = 0xC0,

    // 0xC5 = Off-Curve Handle + Duplicate Flag
    CDR_CONTEXT_NODE_HANDLE_DUP = 0xC5

} CDR_Context_Loda_Geometry_Curve_Type;

typedef struct
{
    uint32_t point_count;
    CDR_Context_Point *points;

} CDR_Context_Loda_Geometry_Curve;

typedef struct
{

    CDR_Context_Loda_Geometry_Curve geometry;

    CDR_JSON *styles;

    int32_t fill_id;
    int32_t outline_id;

} CDR_Context_Loda_Curve;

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

} CDR_Context_Loda_Setting_Polygon;

typedef struct
{
    uint32_t point_count;
    CDR_Context_Point *points;

} CDR_Context_Loda_Geometry_Polygon;

typedef struct
{
    CDR_Context_Loda_Setting_Polygon setting;

    CDR_Context_Loda_Geometry_Polygon geometry;

    CDR_JSON *styles;

    int32_t fill_id;
    int32_t outline_id;
} CDR_Context_Loda_Polygon;

typedef struct
{
    uint32_t param1;
    uint32_t param2;
    uint32_t param3;
    uint32_t param4;
    uint32_t param5;
} CDR_Context_Loda_Setting_Text;

typedef struct
{
    CDR_Context_Loda_Setting_Text setting;
    CDR_JSON *styles;

    int32_t fill_id;
    int32_t outline_id;
} CDR_Context_Loda_Text;

typedef struct
{

    CDR_JSON *styles;

    int32_t fill_id;
    int32_t outline_id;
} CDR_Context_Loda_Table;

typedef struct
{
    uint32_t param1;
    uint32_t display_width;
    uint32_t display_height;
    uint32_t param4;
    uint32_t param5;
    uint32_t param6;
    uint32_t param7;
    uint32_t param8;
    uint32_t param9;
    uint32_t pixel_width;
    uint32_t pixel_height;
    uint32_t param12;
    uint32_t id;
    uint32_t param14;
    uint32_t param15;
    uint32_t param16;
    uint32_t param17;
    uint32_t param18;

} CDR_Context_Loda_Setting_Bitmap;

typedef struct
{

    uint32_t point_count;
    CDR_Context_Point *points;

} CDR_Context_Loda_Geometry_Bitmap;

typedef struct
{

    CDR_JSON *styles;

    CDR_Context_Loda_Setting_Bitmap setting;
    CDR_Context_Loda_Geometry_Bitmap geometry;

    int32_t fill_id;
    int32_t outline_id;
} CDR_Context_Loda_Bitmap;

typedef struct
{
    CDR_JSON *styles;

    int32_t fill_id;
    int32_t outline_id;
} CDR_Context_Loda_Common_Shape;

typedef union

{
    CDR_Context_Loda_Rect rect;
    CDR_Context_Loda_Ellipse ellipse;
    CDR_Context_Loda_Curve curve;
    CDR_Context_Loda_Text text;
    CDR_Context_Loda_Bitmap bitmap;
    CDR_Context_Loda_Table table;
    CDR_Context_Loda_Polygon polygon;
    CDR_Context_Loda_Common_Shape common_shape;
} CDR_Context_Loda_Shape;

typedef struct CDR_Context_Loda
{
    uint32_t size;
    uint32_t offset;

    int32_t file_id;
    uint32_t root_offset;
    uint32_t root_size;

    uint32_t table_count;
    uint32_t table_offset;
    uint32_t table_size;
    CDR_Context_Shape_Type shape_type;
    CDR_Context_Table *tables;

    uint32_t shape_index;

    CDR_Context_Loda_Shape data;

} CDR_Context_Loda;

typedef struct CDR_Context_Trfd_Data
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

    double matrix_a;
    double matrix_c;
    double translate_x;
    double matrix_b;
    double matrix_d;
    double translate_y;

    double param16;

} CDR_Context_Trfd_Data;

typedef struct CDR_Context_Trfd
{

    uint32_t size;
    uint32_t offset;

    int32_t file_id;
    uint32_t root_offset;
    uint32_t root_size;

    CDR_Context_Trfd_Data data;

} CDR_Context_Trfd;

typedef struct CDR_Context_Ftil_Data
{

    double param1;
    double param2;
    double param3;
    double param4;
    double param5;
    double param6;

} CDR_Context_Ftil_Data;

typedef struct CDR_Context_Ftil
{
    uint32_t size;
    uint32_t offset;

    int32_t file_id;
    uint32_t root_offset;
    uint32_t root_size;

    CDR_Context_Ftil_Data data;
} CDR_Context_Ftil;

typedef struct CDR_Context_Usdn
{
    uint32_t size;
    uint32_t offset;

    int32_t file_id;
    uint32_t root_offset;
    uint32_t root_size;

} CDR_Context_Usdn;

typedef struct CDR_Context_Spid
{
    uint32_t size;
    uint32_t offset;

    int32_t file_id;
    uint32_t root_offset;
    uint32_t root_size;

    // GUID store in here
    uint8_t guid[16];
} CDR_Context_Spid;

typedef struct CDR_Context_OBBX
{
    uint32_t size;
    uint32_t offset;

    int32_t file_id;
    uint32_t root_offset;
    uint32_t root_size;

    // ???

    double xmin;
    double xmax;
    double ymin;
    double ymax;

    double param1;
    double param2;
    double param3;
    double param4;

} CDR_Context_OBBX;

typedef struct CDR_Context_Bbox
{
    uint32_t size;
    uint32_t offset;

    int32_t file_id;
    uint32_t root_offset;
    uint32_t root_size;

    double xmin;
    double xmax;
    double ymin;
    double ymax;

} CDR_Context_Bbox;

typedef struct CDR_Context_Txsm
{
    uint32_t size;
    uint32_t offset;

    int32_t file_id;
    uint32_t root_offset;
    uint32_t root_size;

    uint32_t param1;

    CDR_JSON **styles;
    size_t style_count;
    char *text;

} CDR_Context_Txsm;

typedef struct CDR_Context_Txtj
{
    uint32_t size;
    uint32_t offset;

    int32_t file_id;
    uint32_t root_offset;
    uint32_t root_size;

} CDR_Context_Txtj;

typedef struct CDR_Context_Flgs
{
    uint32_t size;
    uint32_t offset;

    uint8_t locked;
    uint8_t visible;

} CDR_Context_Flgs;

typedef struct CDR_Context_Object
{
    uint32_t size;
    uint32_t offset;

    int32_t file_id;
    uint32_t root_offset;
    uint32_t root_size;

    CDR_Context_Flgs flags;
    CDR_Context_Spid spid;
    CDR_Context_Bbox bbox;
    CDR_Context_OBBX obbx;
    CDR_Context_Usdn usdn;

    CDR_Context_Loda loda;
    CDR_Context_Ftil ftil;
    CDR_Context_Trfd trfd;
    bool has_txsm;
    CDR_Context_Txsm txsm;
    bool has_txtj;
    CDR_Context_Txtj txtj;

} CDR_Context_Object;

typedef struct CDR_Context_Layer
{
    CDR_Context_Flgs flags;
    uint32_t layer_id;
    size_t object_count;
    CDR_Context_Object **objects;
} CDR_Context_Layer;

typedef struct CDR_Context_Page
{
    uint32_t page_id;
    uint32_t flags;

    uint32_t bbox_offset;
    uint32_t obbox_offset;

    size_t layer_count;
    CDR_Context_Layer **layers;
} CDR_Context_Page;

typedef struct CDR_Context_Ptrt
{
    uint32_t size;
    uint32_t offset;

    int32_t file_id;
    uint32_t root_offset;
    uint32_t root_size;
} CDR_Context_Ptrt;

typedef struct CDR_Context_Pref
{
    uint32_t size;
    uint32_t offset;

    int32_t file_id;
    uint32_t root_offset;
    uint32_t root_size;
} CDR_Context_Pref;

typedef struct CDR_Context_Mcfg
{
    uint32_t size;
    uint32_t offset;

    int32_t file_id;
    uint32_t root_offset;
    uint32_t root_size;

    uint32_t width;
    uint32_t height;
} CDR_Context_Mcfg;

typedef struct CDR_Context_Stlt
{
    uint32_t size;
    uint32_t offset;

    int32_t file_id;
    uint32_t root_offset;
    uint32_t root_size;

} CDR_Context_Stlt;

typedef struct CDR_Context_Outl
{
    uint32_t size;
    uint32_t offset;

    int32_t file_id;
    uint32_t root_offset;
    uint32_t root_size;

    uint32_t id;
    uint32_t param2;
    uint32_t param3;
    uint32_t param4;
    uint32_t param5;

    uint8_t c;
    uint8_t m;
    uint8_t y;
    uint8_t k;

    int32_t width;

} CDR_Context_Outl;

typedef struct CDR_Context_Otlt
{
    uint32_t size;
    uint32_t offset;

    int32_t file_id;
    uint32_t root_offset;
    uint32_t root_size;

    CDR_Context_Outl *outl;
    size_t outl_count;
} CDR_Context_Otlt;

typedef struct CDR_Context_Fild
{
    uint32_t size;
    uint32_t offset;

    int32_t file_id;
    uint32_t root_offset;
    uint32_t root_size;

    uint32_t id;
    uint32_t param2;
    uint32_t param3;
    uint32_t param4;
    uint32_t param5;

    uint32_t mode;
    uint32_t uniform_fill_mode;
 
    uint32_t palette_id;
    uint32_t palette_color_id;
    uint32_t palette_color_id2;
    uint32_t palette_color_tint;
    uint8_t  * palette_guid ;
    int      palette_has_guid;

    uint8_t c;
    uint8_t m;
    uint8_t y;
    uint8_t k;

} CDR_Context_Fild;

typedef struct CDR_Context_Filc
{
    uint32_t size;
    uint32_t offset;

    int32_t file_id;
    uint32_t root_offset;
    uint32_t root_size;

    CDR_Context_Fild fild;

} CDR_Context_Filc;

typedef struct CDR_Context_Fill
{
    uint32_t size;
    uint32_t offset;

    int32_t file_id;
    uint32_t root_offset;
    uint32_t root_size;

    uint32_t id;
    uint32_t param2;
    uint32_t param3;
    uint32_t param4;
    uint32_t param5;

    uint8_t c;
    uint8_t m;
    uint8_t y;
    uint8_t k;

} CDR_Context_Fill;

typedef struct CDR_Context_Filt
{
    uint32_t size;
    uint32_t offset;

    int32_t file_id;
    uint32_t root_offset;
    uint32_t root_size;

    CDR_Context_Filc *filc;
    size_t filc_count;

    CDR_Context_Fill *fill;
    size_t fill_count;

} CDR_Context_Filt;

typedef struct CDR_Context_Iccd
{
    uint32_t size;
    uint32_t offset;

    int32_t file_id;
    uint32_t root_offset;
    uint32_t root_size;

    uint8_t *data;
    size_t data_size;
} CDR_Context_Iccd;


typedef struct CDR_Context_Iccp
{
    uint32_t size;
    uint32_t offset;

    int32_t file_id;
    uint32_t root_offset;
    uint32_t root_size;

    CDR_Context_Iccd *iccd;
    size_t iccd_count;
 
} CDR_Context_Iccp;

typedef struct CDR_Context_Doc
{
    CDR_Context_Mcfg mcfg;
    CDR_Context_Pref pref;
    CDR_Context_Ptrt ptrt;

    CDR_Context_Otlt otlt;

    CDR_Context_Filt filt;

    CDR_Context_Stlt stlt;

} CDR_Context_Doc;

typedef struct CDR_Context_Root
{
    char format[4];

    CDR_Context_Iccp iccp;
    CDR_Context_Doc doc;

    size_t page_count;
    CDR_Context_Page **pages;
} CDR_Context_Root;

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

} CDR_Context_Bitmap;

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
} CDR_Context_ParsedColor;

typedef struct
{
    int valid;
    CDR_Context_ParsedColor color;
    float width;
} CDR_Context_ParsedOutline;

typedef struct CDR_Context_Color_Setting
{
    CDR_ColorEngine *rgb_icc;
    CDR_ColorEngine *cmyk_icc;
    CDR_ColorEngine *gray_icc;

} CDR_Context_Color_Setting;

typedef struct
{
    CDR_Context_Page *current_page;
    CDR_Context_Layer *current_layer;
    CDR_Context_Object *current_object;
    CDR_Context_Shape_Type current_shape_type;
    CDR_TokenType node_parent;
} CDR_Context_State;

typedef struct
{
    uint32_t id;

    uint32_t size;

    uint32_t charset;

    uint8_t flags[11];

    char16_t family_name;

    char16_t script_name;

    uint32_t embed_index;

    uint32_t unknown;

    char16_t postscript_name;

    char16_t version;

    char16_t style;

} CDR_Context_FontTable;

typedef struct CDR_Embed_Segment
{
    uint32_t size;
    uint32_t offset;
    uint8_t *data;
} CDR_Embed_Segment;

typedef enum
{
    CDR_FONT_TYPE_UNKNOWN = 0,
    CDR_FONT_TYPE_TRUETYPE,   // 00 01 00 00
    CDR_FONT_TYPE_OPENTYPE,   // 'OTTO'
    CDR_FONT_TYPE_TRUE,       // 'true'
    CDR_FONT_TYPE_COLLECTION, // 'ttcf'
} CDR_Font_Type;

typedef struct CDR_Context_Embed
{
    char *filename;

    uint8_t *data;
    size_t size;

    CDR_Embed_Segment *segments;
    size_t segment_count;
    size_t segment_capacity;

    uint32_t font_binary_size;

    uint8_t *font_data;
    size_t font_size;
    CDR_Font_Type font_type;

} CDR_Context_Embed;

typedef struct CDR_Context_Styles
{
    char *filename;

    uint8_t *data;
    size_t size;

    CDR_JSON *json;
} CDR_Context_Styles;

typedef struct CDR_Context_Meta
{
    char *filename;

    uint8_t *data;
    size_t size;

    CDR_XML *xml;
} CDR_Context_Meta;

/* =========================
 * CONTEXT ENGINE (CORE)
 * ========================= */

//  typedef struct
// {
//

//     CDR_Buffer raw;
//     CDR_Zip_Archive archive;
//     CDR_Riff *riff;
//     CDR_Context_WL *wl;

// } CDR_Context_Source;

// typedef struct
// {
//     CDR_File *content_files;
//     size_t content_file_count;

//     CDR_FontTable *font_table;

//     CDR_Embed *embeds;
//     size_t embed_count;
//     size_t embed_capacity;

//     CDR_ColorSettings *color;
//     CDR_Styles *styles;

//     CDR_Metadata *metadatas;
//     size_t metadata_count;

//     CDR_Bitmap *bitmaps;
//     size_t bitmap_count;

// } CDR_Context_Resources;

// typedef struct CDR_Context
// {
//     CDR_Context_Format format;
//     CDR_Context_Generation generation;

//     CDR_Context_Source source;
//     CDR_Context_Resources resources;

//     CDR_Context_Root *root;
//     CDR_Context_State *state;

// } CDR_Context;

typedef struct CDR_Context
{
    /* format detection */ // ZIP, RIFF, WL
    CDR_Context_Format format;

    /* version detection */
    int version;

    CDR_Context_Generation generation;

    /* raw input */ // when format is raw file data RIFF or WL
    CDR_Buffer raw;

    /* archive layer */ // when format is ZIP, this is the zip archive handle
    CDR_Zip_Archive archive;

    // this storage content dir content/data/data1.dat content/data/page1.dat  content/data/masterpage.dat
    CDR_File *content_files;
    size_t content_file_count;

    // font dir font/fontTable.dat
    CDR_Context_FontTable *font_table;

    // embed dir embed/embedding0 embed/embedding1 ...
    CDR_Context_Embed *embeds;
    size_t embed_count;
    size_t embed_capacity;

    // color dir color/profiles/cmyk/uswebcoatedswop.icc
    CDR_Context_Color_Setting *color;

    // styles dir styles/document.cdss
    CDR_Context_Styles *styles;

    // META-INF dir  META-INF/metadata.xml META-INF/container.xml META-INF/links.xml META-INF/xtinfo.xml
    CDR_Context_Meta *metadatas;
    size_t metadata_count;

    /* RIFF parser state */
    CDR_Riff *riff;

    /* RIFF Compressed Parser state */
    CDR_Riff **riffs_cmpr;

    size_t riff_cmpr_count;

    /* storage bitmaps and images */
    CDR_Context_Bitmap *bitmaps;
    size_t bitmap_count;

    /* for old version */
    CDR_Context_WL *wl;

    /* parsed binary structure */
    CDR_Context_Root *root;

    /* state structure */
    CDR_Context_State *state;

} CDR_Context;

int cdr_context_zlib_decompress(const uint8_t *input, size_t input_size,
                                uint8_t *output, size_t *output_size);

CDR_Context *cdr_init_context();

CDR_Context_Page *cdr_create_context_page();

int cdr_add_context_page(CDR_Context *context, CDR_Context_Page *page);

CDR_Context_Layer *cdr_create_context_layer();

int cdr_add_context_layer(CDR_Context_Page *page, CDR_Context_Layer *layer);

CDR_Context_Object *cdr_create_context_object();

int cdr_add_context_object(CDR_Context_Layer *layer, CDR_Context_Object *obj);

int cdr_set_context_gen(CDR_Context *context, CDR_Context_Generation gen);

int cdr_context_bitmap_get_by_id(CDR_Context *context, int id, CDR_Context_Bitmap **out_bitmap);

int cdr_context_add_file(CDR_Context *context, CDR_File file);

CDR_Context_Filc *cdr_init_context_filc();

CDR_Context_Filc *cdr_realloc_context_filc(CDR_Context_Filc *filc, size_t old_count, size_t count);

int cdr_add_context_filc(CDR_Context *context, CDR_Context_Filc page);

CDR_Context_Outl *cdr_init_context_outl(void);

CDR_Context_Outl *cdr_realloc_context_outl(CDR_Context_Outl *outl, size_t old_count, size_t count);

CDR_Context_Fill *cdr_realloc_context_fill(CDR_Context_Fill *fill, size_t old_count, size_t count);

CDR_Context_Fill *cdr_init_context_fill(void);

CDR_Context_Iccd *cdr_realloc_context_iccd(CDR_Context_Iccd *iccd, size_t old_count, size_t count);

CDR_Context_Iccd *cdr_init_context_iccd(void);

#endif /* CDR_CONTEXT_H */
