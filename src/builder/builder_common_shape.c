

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
#include "measure.h"
#include "builder_common.h"

CDR_Object *cdr_builder_common_shape(CDR_Context_Object *src_obj, CDR_Layer *dst_layer, CDR_Context *context)
{

    float x = 0.0f, y = 0.0f, w = 0.0f, h = 0.0f;
    int has_bbox = (cdr_builder_get_bbox(src_obj, &x, &y, &w, &h) == 0);

    CDR_Context_Loda_Common_Shape *cl = &src_obj->loda.data.common_shape;
    CDR_Object *curve = cdr_curve(dst_layer);
   
    if (!curve)
        return NULL;

    if (cl->geometry.points)
    {
        for (uint32_t i = 0; i < cl->geometry.point_count; i++)
        {
            if (context->version < CDR_VER_600)
            {
                cdr_curve_add_node(curve, cdr_in_to_cm(cl->geometry.points[i].x * 100), cdr_in_to_cm(cl->geometry.points[i].y * 100), cl->geometry.points[i].type);
            }
            else
            {
                cdr_curve_add_node(curve, cl->geometry.points[i].x, cl->geometry.points[i].y, cl->geometry.points[i].type);
            }
        }
    }

    if (!curve)
        return NULL;

    return curve;
}