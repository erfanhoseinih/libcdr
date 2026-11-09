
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

CDR_Object *cdr_builder_ellipse(CDR_Context_Object *src_obj, CDR_Layer *dst_layer, CDR_Context *context)
{

    float x = 0.0f, y = 0.0f, w = 0.0f, h = 0.0f;
    int has_bbox = (cdr_builder_get_bbox(src_obj, &x, &y, &w, &h) == 0);

    CDR_Context_Loda_Ellipse *el = &src_obj->loda.data.ellipse;

    if (context->version < CDR_VER_600)
    {
        el->geometry.width = cdr_in_to_cm(abs(el->geometry.width * 100));
        el->geometry.height = cdr_in_to_cm(abs(el->geometry.height * 100));
    }

    CDR_Object *ellipse = cdr_ellipse(dst_layer, el->geometry.width, el->geometry.height, el->geometry.start_angle, el->geometry.end_angle);

    if (!ellipse)
        return NULL;

    return ellipse;
}