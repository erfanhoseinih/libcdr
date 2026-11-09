#ifndef CDR_OBJECT_H
#define CDR_OBJECT_H

#include <stdint.h>

#include "fill.h"
#include "outline.h"
#include "transform.h"
#include "curve.h"
#include "shape.h"
#include "text.h"
#include "bitmap.h"

typedef struct CDR_Layer CDR_Layer;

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

    CDR_Fill fill;
    CDR_Outline outline;
    CDR_Transform transform;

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

#endif