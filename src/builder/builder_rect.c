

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

CDR_Object *cdr_builder_rect(CDR_Context_Object *src_obj, CDR_Layer *dst_layer)
{
  
    
    float x = 0.0f, y = 0.0f, w = 0.0f, h = 0.0f;
    int has_bbox = (cdr_builder_get_bbox(src_obj, &x, &y, &w, &h) == 0);

    CDR_Context_Loda_Rect *rl = &src_obj->loda.data.rect;

    CDR_Object *rect = cdr_rect(dst_layer, x, y,
                                rl->geometry.width,
                                rl->geometry.height);

    if (!rect)
        return NULL;

    return rect;
}