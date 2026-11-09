

#include <stdlib.h>
#include <math.h>
#include "cdr.h"
#include "builder.h"
#include "utils.h"
#include "context/context.h"
#include "parser.h"
#include "riff/riff.h"
#include "zip.h"
#include "tokens.h"
#include "deflate/deflate.h"
#include "io.h"
#include "color.h"
#include "transform.h"

#include "builder_common.h"

CDR_Object *cdr_builder_polygon(CDR_Context_Object *src_obj, CDR_Layer *dst_layer, CDR_Context *context)
{

    float x = 0.0f, y = 0.0f, w = 0.0f, h = 0.0f;
    int has_bbox = (cdr_builder_get_bbox(src_obj, &x, &y, &w, &h) == 0);
    CDR_Context_Loda_Polygon *pl = &src_obj->loda.data.polygon;

    CDR_Object *polygon = cdr_polygon(dst_layer, pl->setting.sides_count, pl->setting.sharpness);
    polygon->data.polygon.scale_x = pl->setting.scale_x;
    polygon->data.polygon.scale_y = pl->setting.scale_y;
    polygon->data.polygon.param3 = pl->setting.param6;
    polygon->data.polygon.param4 = pl->setting.param7;
    if (!polygon)
        return NULL;

    if (pl->geometry.points)
    {
        for (uint32_t i = 0; i < pl->geometry.point_count; i++)
        {
            cdr_polygon_add_node(polygon, pl->geometry.points[i].x, pl->geometry.points[i].y, pl->geometry.points[i].type);
        }
    }

    if (!polygon)
        return NULL;

    return polygon;
}