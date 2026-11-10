

#include "cdr.h"
#include "context/context.h"

int cdr_builder_get_bbox(const CDR_Context_Object *o, float *x, float *y, float *w, float *h)
{
    if (!o || !x || !y || !w || !h)
        return -1;

    float x0 = o->bbox.xmin;
    float y0 = o->bbox.ymin;
    float x1 = o->bbox.xmax;
    float y1 = o->bbox.ymax;

    *x = x0;
    *y = y0;
    *w = (x1 - x0);
    *h = (y1 - y0);

    if (*w < 0)
        *w = -*w;
    if (*h < 0)
        *h = -*h;

    return 0;
}

CDR_ObjectType cdr_builder_map_shape_type(CDR_Context_Shape_Type shape_type)
{
    switch (shape_type)
    {
    case CDR_LODA_RECT:
        return CDR_OBJ_RECT;

    case CDR_LODA_ELLIPSE:
        return CDR_OBJ_ELLIPSE;

    case CDR_LODA_CURVE:
        return CDR_OBJ_CURVE;
    case CDR_LODA_TEXT:
        return CDR_OBJ_TEXT;
    case CDR_LODA_BITMAP:
        return CDR_OBJ_BITMAP;
    case CDR_LODA_POLYGON:
        return CDR_OBJ_POLYGON;
    case CDR_LODA_COMMON_SHAPE:
        return CDR_OBJ_COMMON_SHAPE;

    default:
        return CDR_OBJ_UNKNOWN;
    }
}