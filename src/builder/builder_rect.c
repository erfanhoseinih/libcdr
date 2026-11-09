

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

CDR_Object *cdr_builder_rect(CDR_Context_Object *src_obj, CDR_Layer *dst_layer, CDR_Context *context)
{
    (void)context;

    float x = 0.0f, y = 0.0f, w = 0.0f, h = 0.0f;
    cdr_builder_get_bbox(src_obj, &x, &y, &w, &h);

    const CDR_Context_Loda_Geometry_Rect *g = &src_obj->loda.data.rect.geometry;
    float width = (float)fabs(g->width);
    float height = (float)fabs(g->height);
    if (context->version < CDR_VER_600)
    {
        width = cdr_in_to_cm(width * 100);
        height = cdr_in_to_cm(height * 100);
    }

    CDR_Object *obj = cdr_rect(dst_layer, x, y, width, height);
    if (!obj)
        return NULL;

    CDR_Rect *r = &obj->data.rect;

    if (context->version > CDR_VER_1400)
    {
        r->tl = (float)g->corneradius2 * (float)fabs(g->width) / 2;
        r->tr = (float)g->corneradius3 * (float)fabs(g->width) / 2;
        r->br = (float)g->corneradius4 * (float)fabs(g->width) / 2;
        r->bl = (float)g->corneradius1 * (float)fabs(g->width) / 2;
    }
    else
    {
        r->tl = (float)g->corneradius2;
        r->tr = (float)g->corneradius3;
        r->br = (float)g->corneradius4;
        r->bl = (float)g->corneradius1;
    }

    r->corner = (CDR_Rect_Corner_Type)g->cornermode1;
    if (g->corneradius1 <= 0)
    {
        if (g->corneradius2 > 0)
            r->corner = (CDR_Rect_Corner_Type)g->cornermode2;
        else if (g->corneradius3 > 0)
            r->corner = (CDR_Rect_Corner_Type)g->cornermode3;
        else if (g->corneradius4 > 0)
            r->corner = (CDR_Rect_Corner_Type)g->cornermode4;
    }

    return obj;
}