
 #include <stdlib.h>
#include <string.h>
#include "cdr.h"
#include "context.h"
#include "color.h"
#include "utils/utils.h"
/* ----------------------------- object ------------------------------- */

CDR_Object *cdr_object_add(CDR_Layer *layer, CDR_ObjectType type)
{
    if (!layer)
        return NULL;

    size_t new_count = layer->object_count + 1;

    CDR_Object *objects = cdr_realloc_array(
        layer->objects,
        new_count,
        sizeof(CDR_Object));

    if (!objects)
        return NULL;

    layer->objects = objects;

    CDR_Object *obj = &layer->objects[layer->object_count];

    memset(obj, 0, sizeof(CDR_Object));

    obj->type = type;

    layer->object_count = new_count;

    return obj;
}

/* ----------------------------- rectangle ---------------------------- */

CDR_Object *cdr_rect(
    CDR_Layer *layer,
    float x,
    float y,
    float width,
    float height)
{
    CDR_Object *obj = cdr_object_add(layer, CDR_OBJ_RECT);

    if (!obj)
        return NULL;

    obj->transform.x = x;
    obj->transform.y = y;
    obj->data.rect.width = width;
    obj->data.rect.height = height;

    obj->data.rect.rx = 0;
    obj->data.rect.ry = 0;

    return obj;
}

/* ----------------------------- ellipse ------------------------------ */

CDR_Object *cdr_ellipse(
    CDR_Layer *layer,
    float width,
    float height,
    float start_angle,
    float end_angle)
{
    CDR_Object *obj = cdr_object_add(layer, CDR_OBJ_ELLIPSE);

    if (!obj)
        return NULL;

    obj->data.ellipse.width = width;
    obj->data.ellipse.height = height;
    obj->data.ellipse.start_angle = start_angle;
    obj->data.ellipse.end_angle = end_angle;

    return obj;
}

/* ----------------------------- text -------------------------------- */

CDR_Object *cdr_text(
    CDR_Layer *layer,
    const char *text,
    float x,
    float y)
{
    CDR_Object *obj = cdr_object_add(layer, CDR_OBJ_TEXT);

    if (!obj)
        return NULL;

    obj->data.text.text = cdr_strdup(text);
    obj->data.text.x = x;
    obj->data.text.y = y;

    obj->data.text.font_name = NULL;
    obj->data.text.font_size = 12.0f;

    obj->data.text.bold = 0;
    obj->data.text.italic = 0;
    obj->data.text.underline = 0;

    return obj;
}

/* ----------------------------- bitmap ------------------------------- */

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
    CDR_Bitmap_Channel channel)
{
    CDR_Object *obj = cdr_object_add(layer, CDR_OBJ_BITMAP);

    if (!obj)
        return NULL;

    obj->data.bitmap.pixels = malloc(pixel_count);

    if (!obj->data.bitmap.pixels)
        return NULL;

    memcpy(obj->data.bitmap.pixels, pixels, pixel_count);

    obj->data.bitmap.pixel_count = pixel_count;



    obj->data.bitmap.alphas = malloc(alpha_count);

    if (!obj->data.bitmap.alphas)
        return NULL;

    memcpy(obj->data.bitmap.alphas, alphas, alpha_count);

    obj->data.bitmap.alpha_count = alpha_count;

    obj->data.bitmap.x = x;
    obj->data.bitmap.y = y;

    obj->data.bitmap.width = width;
    obj->data.bitmap.height = height;

    obj->data.bitmap.channel = channel;

    return obj;
}

/* ----------------------------- polygon ------------------------------- */

CDR_Object *cdr_polygon(
    CDR_Layer *layer,
    int sides_count, int sharpness)
{
    CDR_Object *obj = cdr_object_add(layer, CDR_OBJ_POLYGON);
    if (!obj)
        return NULL;

    obj->data.polygon.sides_count = sides_count;
    obj->data.polygon.sharpness = sharpness;
    obj->data.polygon.node_count = 0;

    return obj;
}

int cdr_polygon_add_node(CDR_Object *obj, float x, float y, int type)
{
    if (!obj || obj->type != CDR_OBJ_POLYGON)
        return -1;

    CDR_Polygon *polygon = &obj->data.polygon;
    size_t new_count = polygon->node_count + 1;

    CDR_Node *new_nodes = (CDR_Node *)cdr_realloc_array(
        polygon->nodes,
        new_count,
        sizeof(CDR_Node));

    if (!new_nodes)
        return -1;

    polygon->nodes = new_nodes;
    polygon->nodes[polygon->node_count].x = x;
    polygon->nodes[polygon->node_count].y = y;
    polygon->nodes[polygon->node_count].type = type;
    polygon->node_count = new_count;

    return 0;
}

/* ----------------------------- curve ------------------------------- */

CDR_Object *cdr_curve(CDR_Layer *layer)
{
    CDR_Object *obj = cdr_object_add(layer, CDR_OBJ_CURVE);
    if (!obj)
        return NULL;

    obj->data.curve.nodes = NULL;
    obj->data.curve.node_count = 0;
    obj->data.curve.segments = NULL;
    obj->data.curve.segment_count = 0;
    obj->data.curve.closed = 0;

    return obj;
}

int cdr_curve_add_node(CDR_Object *obj, float x, float y, int type)
{
    if (!obj || obj->type != CDR_OBJ_CURVE)
        return -1;

    CDR_Curve *curve = &obj->data.curve;
    size_t new_count = curve->node_count + 1;

    CDR_Node *new_nodes = (CDR_Node *)cdr_realloc_array(
        curve->nodes,
        new_count,
        sizeof(CDR_Node));

    if (!new_nodes)
        return -1;

    curve->nodes = new_nodes;
    curve->nodes[curve->node_count].x = x;
    curve->nodes[curve->node_count].y = y;
    curve->nodes[curve->node_count].type = type;
    curve->node_count = new_count;

    return 0;
}

/* ----------------------------- table ------------------------------- */

CDR_Object *cdr_table(
    CDR_Layer *layer,
    float cx)
{
    CDR_Object *obj = cdr_object_add(layer, CDR_OBJ_TABLE);
    if (!obj)
        return NULL;

    obj->data.table.num = cx;
    return obj;
}