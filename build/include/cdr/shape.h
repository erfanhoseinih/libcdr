#ifndef CDR_SHAPE_H
#define CDR_SHAPE_H

#include <stddef.h>
#include <stdint.h>
#include "curve.h"
#include "layer.h"

typedef struct CDR_Layer CDR_Layer;
typedef struct CDR_Object CDR_Object;

typedef enum
{
    CDR_RECT_CORNER_ROUNDED = 0,
    CDR_RECT_CORNER_SCALLOPED,
    CDR_RECT_CORNER_CHAMFERED
} CDR_Rect_Corner_Type;

typedef struct
{
    float width, height;

    float tl;
    float tr;
    float br;
    float bl;

    CDR_Rect_Corner_Type corner;

} CDR_Rect;

typedef struct
{
    int32_t width, height;
    int32_t start_angle, end_angle;
} CDR_Ellipse;

typedef struct
{
    float num;
} CDR_Table;

typedef struct
{
    int sides_count;
    int sharpness;
    double scale_x, scale_y;
    int param3, param4;
    size_t node_count;
    CDR_Node *nodes;
} CDR_Polygon;

CDR_Object *cdr_rect(CDR_Layer *layer, float x, float y, float w, float h);
CDR_Object *cdr_ellipse(CDR_Layer *layer, float cx, float cy, float rx, float ry);
CDR_Object *cdr_polygon(CDR_Layer *layer, int sides_count, int sharpness);
int cdr_polygon_add_node(CDR_Object *obj, float x, float y, int type);
CDR_Object *cdr_table(CDR_Layer *layer, float cx);

#endif