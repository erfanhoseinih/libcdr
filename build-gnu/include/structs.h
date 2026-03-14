#ifndef CDR_TYPES_H
#define CDR_TYPES_H

#include <stdio.h>
#include <stdint.h>
#include <zip.h>

/**
 * Represents a chunk of RIFF file.
 */
typedef struct
{
    char id[4];
    uint32_t size;
    long offset;
    int layer_num;
    uint8_t *data;
} CDR_Riff_Chunk;

/**
 * Represents a LIST section in a RIFF file.
 */
typedef struct
{
    char id[4];
    uint32_t size;
    char name[4];
    long offset;
    int layer_num;
} CDR_Riff_List;

typedef struct
{
    char riff_id[4];
    uint32_t file_size;
    char format[4];
} CDR_Riff_Header;

/**
 * Holds decoded RIFF data from a CDR RIFF file.
 * 
 * Start with WL: Old Format - used before 1992
 * Start with RIFF: RIFF Format - used after 1992
 */

typedef struct
{
    FILE *data;
    CDR_Riff_Header header;
    int size;
    int chunk_count;
    int list_count;
    int chunk_layer_max;
    int list_layer_max;
    CDR_Riff_Chunk *chunks;
    CDR_Riff_List *lists;
} CDR_Root;

typedef struct
{
    float x;
    float y;
    int type; // 0=corner, 1=smooth, 2=symmetrical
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

    int closed; // مسیر بسته یا باز

} CDR_Path;

typedef struct
{
    float x;
    float y; // upper-left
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

typedef struct
{
    unsigned char *data; // raw bytes یا buffer
    size_t size;         // طول buffer

    float x;
    float y;

    float width;
    float height;

    char *mime_type; // image/png, image/jpeg, ...

} CDR_Image;

typedef struct
{
    float cx;
    float cy; // center
    float rx; // radius x
    float ry; // radius y

} CDR_Ellipse;

typedef struct
{
    unsigned char *buffer;
    size_t file_size;
    zip_t *zip;
    int num_entries;

} CDR_File;

typedef enum
{
    CDR_OBJ_PATH,
    CDR_OBJ_RECT,
    CDR_OBJ_ELLIPSE,
    CDR_OBJ_TEXT,
    CDR_OBJ_IMAGE
} CDR_ObjectType;

typedef struct
{
    float m[6];
} CDR_Transform;

typedef struct CDR_Object
{
    CDR_ObjectType type;
    CDR_Transform transform;
    union
    {
        CDR_Path path;
        CDR_Rect rect;
        CDR_Ellipse ellipse;
        CDR_Text text;
        CDR_Image image;
    };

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

typedef struct
{
    int version;

    size_t page_count;
    CDR_Page *pages;

    float width;
    float height;

    char *title;
    char *author;

    const char *path;
    CDR_File file;

    CDR_Root *root;

} CDR;

#endif
